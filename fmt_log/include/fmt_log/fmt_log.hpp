#ifndef FMT_LOG_FMT_LOG_HPP_
#define FMT_LOG_FMT_LOG_HPP_

#define FMT_LOG_VERSION_MAJOR (1)
#define FMT_LOG_VERSION_MINOR (0)
#define FMT_LOG_VERSION_PATCH (0)

#include <syslog.h>

#include <cerrno>
#include <cstddef>
#include <cstring>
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
    Err     = LOG_ERR,
    Warning = LOG_WARNING,
    Notice  = LOG_NOTICE,
    Info    = LOG_INFO,
    Debug   = LOG_DEBUG,
};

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

#endif  // FMT_LOG_FMT_LOG_HPP_
