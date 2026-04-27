#include "log/log.h"

#include <ctype.h>
#include <stdatomic.h>

const char* PRIORITY_NAMES[] = {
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
    sizeof(PRIORITY_NAMES) / sizeof(PRIORITY_NAMES[0]) == LOG_PRI_MAX + 1,
    "PRIORITY_NAMES size must match LOG_PRI_MAX + 1");

static struct timespec g_start_ts;
static atomic_flag     g_start_inited = ATOMIC_FLAG_INIT;

/* Default to LOG_INFO so calls to GetDebugLevel() before InitLog() return a
 * sane value rather than reading an unspecified initial state. */
static _Atomic int g_debug_level = ATOMIC_VAR_INIT(LOG_INFO);

void SetDebugLevel(int debug_level)
{
    if(debug_level < 0) {
        g_debug_level = LOG_EMERG;
    } else if (debug_level > LOG_PRI_MAX) {
        g_debug_level = LOG_PRI_MAX;
    }
    else{
        g_debug_level = debug_level;
    }
    LOG(g_debug_level, "debug_level=%d[%s]\n", g_debug_level, PRIORITY_NAMES[g_debug_level]);
}

int GetDebugLevel(void)
{
    return g_debug_level;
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
/// @param description 
/// @param addr 
/// @param size 
/// @example var1 00 11 ff 00\n
void LogMemoryHex(int pri, const char* description, const void* addr, size_t size)
{
    if (pri < 0) {
        return;
    }
    if (pri > g_debug_level){
        return;
    }
    const char* desc = (description != C_CPP_NULL) ? description : "";

    if ((addr == C_CPP_NULL) || (size == 0U)) {
        LOG(pri, "%s<empty>\n", desc);
        return;
    }

    const uint8_t* data = (const uint8_t*)addr;
    char line_buf[LOG_MEM_BUF_SIZE];
    size_t pos = 0U;

    pos = (size_t)snprintf(line_buf, sizeof(line_buf), "%s", desc);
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

    LOG(pri, "%s%s\n", line_buf, (i < size) ? "..." : "");
}

void LogMemoryStr(int pri, const char* description, const void* addr, size_t size)
{
    if (pri < 0) {
        return;
    }
    if (pri > g_debug_level){
        return;
    }
    const char* desc = (description != C_CPP_NULL) ? description : "";

    if ((addr == C_CPP_NULL) || (size == 0U)) {
        LOG(pri, "%s<empty>\n", desc);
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

    LOG(pri, "%s%s%s\n",
        desc,
        str_buf,
        (size > max_copy) ? "..." : "");
}

void InitLog(const char* app_name, int debug_level)
{
    (void)clock_gettime(CLOCK_MONOTONIC, &g_start_ts);
    /* Mark as initialised so the lazy path in GetStartTimespec() is a no-op. */
    (void)atomic_flag_test_and_set(&g_start_inited);

    openlog(app_name, LOG_PID, LOG_USER);
    SetDebugLevel(debug_level);
}

void DeinitLog(void)
{
    closelog();
    /* Allow a fresh InitLog() to re-establish the monotonic origin. */
    atomic_flag_clear(&g_start_inited);
}
