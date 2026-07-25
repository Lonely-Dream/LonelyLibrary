#ifndef FMT_LOG_FMT_LOG_HPP_
#define FMT_LOG_FMT_LOG_HPP_

#define FMT_LOG_VERSION_MAJOR (1)
#define FMT_LOG_VERSION_MINOR (0)
#define FMT_LOG_VERSION_PATCH (0)

#include <syslog.h>

#include <cerrno>
#include <cstddef>
#include <cstring>
#include <ctime>
#include <string>
#include <string_view>
#include <utility>

#include <fmt/core.h>
#include <fmt/format.h>

#ifndef FMT_LOG_MEM_BUF_SIZE
#define FMT_LOG_MEM_BUF_SIZE (1024)
#endif

namespace fmt_log {

/// @brief 日志级别（数值与 <syslog.h> 一致）
enum class Level : int {
    Emerg   = LOG_EMERG,
    Alert   = LOG_ALERT,
    Crit    = LOG_CRIT,
    Error   = LOG_ERR,
    Warning = LOG_WARNING,
    Notice  = LOG_NOTICE,
    Info    = LOG_INFO,
    Debug   = LOG_DEBUG,
};

constexpr auto Emerg = Level::Emerg;
constexpr auto Alert = Level::Alert;
constexpr auto Crit = Level::Crit;
constexpr auto Error = Level::Error;
constexpr auto Warning = Level::Warning;
constexpr auto Notice = Level::Notice;
constexpr auto Info = Level::Info;
constexpr auto Debug = Level::Debug;

/// @brief 级别名表上限（与 syslog 优先级语义一致：取值 0..kLevelMax）
inline constexpr int kLevelMax = LOG_PRIMASK;

/// @brief 取等级短名："EMG"/"ALT"/"CRT"/"ERR"/"WRN"/"NTC"/"INF"/"DBG"
const char* LevelName(Level level) noexcept;

/// @brief 初始化日志（建立单调时钟原点 + openlog）
void Init(std::string_view app_name, Level level);

/// @brief 清理日志（closelog）
void Deinit() noexcept;

/// @brief 设置当前级别阈值，越界自动 clamp 到 [0, kLevelMax]
void SetLevel(Level level) noexcept;

/// @brief 读取当前级别阈值
Level GetLevel() noexcept;

/// @brief 以 hex 形式打印一段内存
void LogMemoryHex(Level level, std::string_view description,
                  const void* addr, std::size_t size);

/// @brief 以 ASCII（不可打印替换为 '.') 形式打印一段内存
void LogMemoryStr(Level level, std::string_view description,
                  const void* addr, std::size_t size);

namespace detail {

bool ShouldLog(Level level) noexcept;

void GetTimeInfo(struct tm& tm_buf, int64_t& now_us, int64_t& mono_sec, int64_t& mono_us) noexcept;

/// @brief 输出已格式化好的消息体（不含级别前缀/时间戳/位置）
void Emit(Level level, const char* file, int line, std::string message);

constexpr const char* Basename(const char* path) noexcept
{
    const char* last = path;
    for (const char* p = path; *p != '\0'; ++p) {
        if (*p == '/') {
            last = p + 1;
        }
    }
    return last;
}

}  // namespace detail
}  // namespace fmt_log

/// @brief 主日志宏
/// @param level fmt_log::Level 强类型枚举
/// @param ... fmt 格式串与参数
#define LOG(level, ...)                                                            \
    do {                                                                           \
        if (::fmt_log::detail::ShouldLog((level))) {                               \
            ::fmt_log::detail::Emit((level), __FILE__, __LINE__,                   \
                                    ::fmt::format(__VA_ARGS__));                   \
        }                                                                          \
    } while (false)

/// @brief 系统调用错误日志宏：自动捕获并附带 strerror(errno)
#define LOG_SYS_ERROR(level, ...)                                                  \
    do {                                                                           \
        const int log_sys_errno = errno;                                           \
        if (::fmt_log::detail::ShouldLog((level))) {                               \
            ::fmt_log::detail::Emit(                                               \
                (level), __FILE__, __LINE__,                                       \
                ::fmt::format("[{}]{}", std::strerror(log_sys_errno),              \
                              ::fmt::format(__VA_ARGS__)));                        \
        }                                                                          \
    } while (false)


/// @brief C风格日志
/// @note 宏会影响 errno 建议对于系统调用失败时使用 C_LOG_SYS_ERROR 来代替 C_LOG
#define C_LOG(level,fmt,...) \
do{ \
    if ((level) < 0) { break; } \
    if ((level) > ::fmt_log::kLevelMax) { break; } \
    if ((level) > static_cast<int>(::fmt_log::GetLevel())) { break; } \
    struct tm log_tm; \
    int64_t now_us = 0; \
    int64_t mono_sec = 0; \
    int64_t mono_us = 0; \
    ::fmt_log::detail::GetTimeInfo(log_tm, now_us, mono_sec, mono_us); \
    char log_tbuf[64]; \
    (void)snprintf(&log_tbuf[0], sizeof(log_tbuf), "%04d-%02d-%02d %02d:%02d:%02d.%06d", \
        log_tm.tm_year + 1900, log_tm.tm_mon + 1, log_tm.tm_mday, \
        log_tm.tm_hour, log_tm.tm_min, log_tm.tm_sec, static_cast<int>(now_us)); \
    const char* log_fname = strrchr(__FILE__, std::char_traits<char>::to_int_type('/')); \
    log_fname = (log_fname!=nullptr) ? (log_fname + 1) : __FILE__; \
    (void)printf("[%s][%s][+%ld.%06ld][%s:%d]" fmt, \
        ::fmt_log::LevelName(static_cast<::fmt_log::Level>(level)), \
        &log_tbuf[0], \
        mono_sec, mono_us, \
        log_fname, __LINE__, \
        ##__VA_ARGS__ \
    ); \
    syslog((level), "[+%ld.%06ld][%s:%d] " fmt, mono_sec, mono_us, log_fname, __LINE__, ##__VA_ARGS__); \
    } while (false)


/// @brief 打印 strerror 的日志
/// @note 调用库接口错误后使用，用于代替 perror。
#define C_LOG_SYS_ERROR(level,fmt,...) \
do{ \
    int log_sys_errno = errno; \
    C_LOG((level), "[%s]" fmt, strerror(log_sys_errno), ##__VA_ARGS__); \
    } while (false)

#endif  // FMT_LOG_FMT_LOG_HPP_
