#ifndef LOG_LOG_H_
#define LOG_LOG_H_

#define LOG_VERSION_MAJOR (1)
#define LOG_VERSION_MINOR (0)
#define LOG_VERSION_PATCH (0)

#include <errno.h>
#include <syslog.h>

#ifdef __cplusplus
#include <cstdio>
#include <cstdint>
#include <cstring>
#ifndef __USE_POSIX199309
#define __USE_POSIX199309 1
#endif
#include <ctime>
#include <string> // for std::char_traits

#define C_CPP_FALSE false
#define C_CPP_NULL nullptr
#define DIR_SEPARATOR std::char_traits<char>::to_int_type('/')
#else
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#ifndef __USE_POSIX199309
#define __USE_POSIX199309 1
#endif
#include <time.h>

#define C_CPP_FALSE 0
#define C_CPP_NULL NULL
#define DIR_SEPARATOR (int)('/')
#endif

#define LOG_MEM_BUF_SIZE (1024)

/// @brief 日志级别上限（与 syslog 优先级语义一致：取值 0..LOG_LEVEL_MAX）
#define LOG_LEVEL_MAX LOG_PRIMASK

#ifdef __cplusplus
extern "C" {
#endif

    /// @brief 设置当前日志级别阈值
    /// @param level 取值范围 [0, LOG_LEVEL_MAX]，越界值会被 clamp
    void SetLogLevel(int level);

    /// @brief 读取当前日志级别阈值
    int GetLogLevel(void);

    /// @brief 打印一段内存区域到日志
    /// @param level 日志级别
    /// @param description 描述前缀
    /// @param addr 内存起始地址
    /// @param size 字节数
    /// @example var1 00 11 ff 00\n
    void LogMemoryHex(int level, const char* description, const void* addr, size_t size);

    void LogMemoryStr(int level, const char* description, const void* addr, size_t size);

    void InitLog(const char* app_name, int level);

    void DeinitLog(void);

    /// @brief 各级别名字表
    extern const char* LOG_LEVEL_NAMES[];

    const struct timespec* GetStartTimespec(void);

#ifdef __cplusplus
}
#endif


/// @brief 日志
/// @note 宏会保存并恢复 errno，避免内部的 printf/snprintf/syslog 等
///       污染调用者的 errno（典型场景：紧随系统调用之后的 LOG）。
#define LOG(level,fmt,...) \
do{ \
    if ((level) < 0) { break; } \
    if ((level) > LOG_LEVEL_MAX) { break; } \
    if ((level) > GetLogLevel()) { break; } \
    int log_saved_errno = errno; \
    struct timespec log_ts; \
    struct tm log_tm; \
    (void)clock_gettime(CLOCK_REALTIME, &log_ts); \
    (void)localtime_r(&log_ts.tv_sec, &log_tm); \
    char log_tbuf[64]; \
    (void)snprintf(&log_tbuf[0], sizeof(log_tbuf), "%04d-%02d-%02d %02d:%02d:%02d.%06ld", \
        log_tm.tm_year + 1900, log_tm.tm_mon + 1, log_tm.tm_mday, \
        log_tm.tm_hour, log_tm.tm_min, log_tm.tm_sec, log_ts.tv_nsec / 1000); \
    const char* log_fname = strrchr(__FILE__, DIR_SEPARATOR); \
    log_fname = (log_fname!=C_CPP_NULL) ? log_fname + 1 : __FILE__; \
    const struct timespec* log_start = GetStartTimespec(); \
    (void)clock_gettime(CLOCK_MONOTONIC, &log_ts); \
    log_ts.tv_sec -= log_start->tv_sec; \
    log_ts.tv_nsec -= log_start->tv_nsec; \
    if (log_ts.tv_nsec < 0) { log_ts.tv_sec -= 1; log_ts.tv_nsec += 1000000000L;} \
    long log_usec = log_ts.tv_nsec / 1000; \
    (void)printf("[%s][%s][+%ld.%06ld][%s:%d]" fmt, \
        LOG_LEVEL_NAMES[(level)], \
        &log_tbuf[0], \
        log_ts.tv_sec, log_usec, \
        log_fname, __LINE__, \
        ##__VA_ARGS__ \
    ); \
    syslog((level), "[+%ld.%06ld][%s:%d] " fmt, log_ts.tv_sec, log_usec, log_fname, __LINE__, ##__VA_ARGS__); \
    errno = log_saved_errno; \
} while (C_CPP_FALSE)

/// @brief 日志
/// @note 即将废弃，请使用 LOG 代替
#define Log LOG

/// @brief 打印 strerror 的日志
/// @note 调用库接口错误后使用，用于代替 perror。
///       会先快照 errno 再交给 LOG，避免在 printf 与 syslog 之间被覆盖。
#define LOG_SYS_ERROR(level,fmt,...) \
do{ \
    int _log_sys_errno = errno; \
    LOG((level), "[%s]" fmt, strerror(_log_sys_errno), ##__VA_ARGS__); \
} while (C_CPP_FALSE)

/// @brief 打印 strerror 的日志
/// @note 调用库接口错误后使用，用于代替perror
/// @note 即将废弃，请使用 LOG_SYS_ERROR 代替
#define LogSysError LOG_SYS_ERROR

#endif
