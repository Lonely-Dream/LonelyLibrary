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
#define LOG_PRI_MAX LOG_PRIMASK
/* Preferred name; LOG_PRI_MAX is kept for backward compatibility. */
#define LOG_LEVEL_MAX LOG_PRI_MAX

#ifdef __cplusplus
extern "C" {
#endif

    void SetDebugLevel(int debug_level);

    int GetDebugLevel(void);

    /// @brief 打印一段内存区域到日志
    /// @param description 
    /// @param addr 
    /// @param size 
    /// @example var1 00 11 ff 00\n
    void LogMemoryHex(int pri, const char* description, const void* addr, size_t size);

    void LogMemoryStr(int pri, const char* description, const void* addr, size_t size);

    void InitLog(const char* app_name, int debug_level);

    void DeinitLog(void);

    extern const char* PRIORITY_NAMES[];
    const struct timespec* GetStartTimespec(void);


/// @brief 日志
/// @note 宏会保存并恢复 errno，避免内部的 printf/snprintf/syslog 等
///       污染调用者的 errno（典型场景：紧随系统调用之后的 LOG）。
#define LOG(pri,fmt,...) \
do{ \
    if ((pri) < 0) { break; } \
    if ((pri) > LOG_PRI_MAX) { break; } \
    if ((pri) > GetDebugLevel()) { break; } \
    int _log_saved_errno = errno; \
    struct timespec _log_ts; \
    struct tm _log_tm; \
    (void)clock_gettime(CLOCK_REALTIME, &_log_ts); \
    (void)localtime_r(&_log_ts.tv_sec, &_log_tm); \
    char _log_tbuf[64]; \
    (void)snprintf(&_log_tbuf[0], sizeof(_log_tbuf), "%04d-%02d-%02d %02d:%02d:%02d.%06ld", \
        _log_tm.tm_year + 1900, _log_tm.tm_mon + 1, _log_tm.tm_mday, \
        _log_tm.tm_hour, _log_tm.tm_min, _log_tm.tm_sec, _log_ts.tv_nsec / 1000); \
    const char* _log_fname = strrchr(__FILE__, DIR_SEPARATOR); \
    _log_fname = (_log_fname!=C_CPP_NULL) ? _log_fname + 1 : __FILE__; \
    const struct timespec* _log_start = GetStartTimespec(); \
    (void)clock_gettime(CLOCK_MONOTONIC, &_log_ts); \
    _log_ts.tv_sec -= _log_start->tv_sec; \
    _log_ts.tv_nsec -= _log_start->tv_nsec; \
    if (_log_ts.tv_nsec < 0) { _log_ts.tv_sec -= 1; _log_ts.tv_nsec += 1000000000L;} \
    long _log_usec = _log_ts.tv_nsec / 1000; \
    (void)printf("[%s][%s][+%ld.%06ld][%s:%d]" fmt, \
        PRIORITY_NAMES[(pri)], \
        &_log_tbuf[0], \
        _log_ts.tv_sec, _log_usec, \
        _log_fname, __LINE__, \
        ##__VA_ARGS__ \
    ); \
    syslog((pri), "[+%ld.%06ld][%s:%d] " fmt, _log_ts.tv_sec, _log_usec, _log_fname, __LINE__, ##__VA_ARGS__); \
    errno = _log_saved_errno; \
} while (C_CPP_FALSE)

/// @brief 打印 strerror 的日志
/// @note 调用库接口错误后使用，用于代替 perror。
///       会先快照 errno 再交给 LOG，避免在 printf 与 syslog 之间被覆盖。
#define LOG_SYS_ERROR(pri,fmt,...) \
do{ \
    int _log_sys_errno = errno; \
    LOG((pri), "[%s]" fmt, strerror(_log_sys_errno), ##__VA_ARGS__); \
} while (C_CPP_FALSE)

#ifdef __cplusplus
}
#endif

#endif
