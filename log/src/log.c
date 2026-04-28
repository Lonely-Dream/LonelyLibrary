#include "log/log.h"

#include <ctype.h>
#include <stdatomic.h>

const char* LOG_LEVEL_NAMES[] = {
    "EMG",
    "ALT",
    "CRT",
    "ERR",
    "WRN",
    "NTC",
    "INF",
    "DBG"
};

_Static_assert(
    (sizeof(LOG_LEVEL_NAMES) / sizeof(LOG_LEVEL_NAMES[0])) == ((unsigned int)LOG_LEVEL_MAX + 1u),
    "LOG_LEVEL_NAMES size must match LOG_LEVEL_MAX + 1");

static struct timespec g_start_ts;
static atomic_flag g_start_inited = ATOMIC_FLAG_INIT;
static _Atomic int g_log_level = LOG_INFO;

void SetLogLevel(int level)
{
    int local_log_level;
    if (level < 0) {
        local_log_level = LOG_EMERG;
    } else if (level > LOG_LEVEL_MAX) {
        local_log_level = LOG_LEVEL_MAX;
    } else {
        local_log_level = level;
    }
    g_log_level = local_log_level;
    LOG(local_log_level, "log_level=%d[%s]\n", local_log_level, LOG_LEVEL_NAMES[local_log_level]);
}

int GetLogLevel(void)
{
    return g_log_level;
}

const struct timespec* GetStartTimespec(void)
{
    /* Lazy init: if user calls LOG(...) before InitLog(), still get a sane
     * monotonic origin instead of "+huge_number" timestamps. */
    if (!atomic_flag_test_and_set(&g_start_inited)) {
        (void)clock_gettime(CLOCK_MONOTONIC, &g_start_ts);
    }
    return &g_start_ts;
}

/// @brief 打印一段内存区域到日志
/// @param level 日志级别
/// @param description 描述前缀
/// @param addr 内存起始地址
/// @param size 字节数
/// @example var1 00 11 ff 00\n
void LogMemoryHex(int level, const char* description, const void* addr, size_t size)
{
    if (level < 0) {
        return;
    }
    if (level > g_log_level) {
        return;
    }
    const char* desc = (description != C_CPP_NULL) ? description : "";

    if ((addr == C_CPP_NULL) || (size == 0U)) {
        LOG(level, "%s<empty>\n", desc);
        return;
    }

    const uint8_t* data = (const uint8_t*)addr;
    char line_buf[LOG_MEM_BUF_SIZE];
    size_t pos = 0U;

    pos = (size_t)snprintf(&line_buf[0], sizeof(line_buf), "%s", desc);
    if (pos >= sizeof(line_buf)) {
        pos = sizeof(line_buf) - 1U;
    }

    size_t i;
    for (i = 0U; i < size; ++i) {
        if ((sizeof(line_buf) - pos) <= 4U) {
            break;
        }
        int n = snprintf(line_buf + pos, sizeof(line_buf) - pos, "%02X ", data[i]);
        if (n > 0) {
            pos += (size_t)n;
            if (pos >= sizeof(line_buf)) {
                pos = sizeof(line_buf) - 1U;
            }
        }
    }

    LOG(level, "%s%s\n", &line_buf[0], (i < size) ? "..." : "");
}

void LogMemoryStr(int level, const char* description, const void* addr, size_t size)
{
    if (level < 0) {
        return;
    }
    if (level > g_log_level) {
        return;
    }
    const char* desc = (description != C_CPP_NULL) ? description : "";

    if ((addr == C_CPP_NULL) || (size == 0U)) {
        LOG(level, "%s<empty>\n", desc);
        return;
    }

    const uint8_t* data = (const uint8_t*)addr;
    char str_buf[LOG_MEM_BUF_SIZE];
    size_t max_copy = size;
    if (max_copy > (sizeof(str_buf) - 1U)) {
        max_copy = sizeof(str_buf) - 1U;
    }

    for (size_t i = 0U; i < max_copy; ++i) {
        uint8_t ch = data[i];
        str_buf[i] = (isprint((int)ch) != 0) ? (char)ch : '.';
    }
    str_buf[max_copy] = '\0';

    LOG(level, "%s%s%s\n",
        desc,
        &str_buf[0],
        (size > max_copy) ? "..." : "");
}

void InitLog(const char* app_name, int level)
{
    (void)clock_gettime(CLOCK_MONOTONIC, &g_start_ts);
    /* Mark as initialised so the lazy path in GetStartTimespec() is a no-op. */
    (void)atomic_flag_test_and_set(&g_start_inited);

    // LOG_USER 不满足 MISRAC2025-RULE_10_1-e
    // [MISRAC2025-RULE_10_1-e] 运算符 '<<' 的左操作数本质为有符号类型: signed char
    openlog(app_name, LOG_PID, 8);
    SetLogLevel(level);
}

void DeinitLog(void)
{
    closelog();
    /* Allow a fresh InitLog() to re-establish the monotonic origin. */
    atomic_flag_clear(&g_start_inited);
}
