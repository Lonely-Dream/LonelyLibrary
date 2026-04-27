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

    /// @brief 各级别名字表（"EMG","ALT",...,"DBG"），下标即级别值
    extern const char* LOG_LEVEL_NAMES[];

    const struct timespec* GetStartTimespec(void);

    /* ---- 兼容旧 API：保留旧名作为弃用别名（编译时给 deprecated 警告） ---- */
    static inline __attribute__((deprecated("Use SetLogLevel")))
    void SetDebugLevel(int level) { SetLogLevel(level); }

    static inline __attribute__((deprecated("Use GetLogLevel")))
    int GetDebugLevel(void) { return GetLogLevel(); }

#ifdef __cplusplus
}
#endif

/* 旧符号保留：PRIORITY_NAMES 是宏别名，指向同一数组，避免新增 extern 符号。 */
#define PRIORITY_NAMES LOG_LEVEL_NAMES
/* 旧常量保留：LOG_PRI_MAX 是 LOG_LEVEL_MAX 的别名。新代码请使用 LOG_LEVEL_MAX。 */
#define LOG_PRI_MAX LOG_LEVEL_MAX


/// @brief 日志
/// @note 宏会保存并恢复 errno，避免内部的 printf/snprintf/syslog 等
///       污染调用者的 errno（典型场景：紧随系统调用之后的 LOG）。
#define LOG(level,fmt,...) \
do{ \
    if ((level) < 0) { break; } \
    if ((level) > LOG_LEVEL_MAX) { break; } \
    if ((level) > GetLogLevel()) { break; } \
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
        LOG_LEVEL_NAMES[(level)], \
        &_log_tbuf[0], \
        _log_ts.tv_sec, _log_usec, \
        _log_fname, __LINE__, \
        ##__VA_ARGS__ \
    ); \
    syslog((level), "[+%ld.%06ld][%s:%d] " fmt, _log_ts.tv_sec, _log_usec, _log_fname, __LINE__, ##__VA_ARGS__); \
    errno = _log_saved_errno; \
} while (C_CPP_FALSE)

/// @brief 打印 strerror 的日志
/// @note 调用库接口错误后使用，用于代替 perror。
///       会先快照 errno 再交给 LOG，避免在 printf 与 syslog 之间被覆盖。
#define LOG_SYS_ERROR(level,fmt,...) \
do{ \
    int _log_sys_errno = errno; \
    LOG((level), "[%s]" fmt, strerror(_log_sys_errno), ##__VA_ARGS__); \
} while (C_CPP_FALSE)

#endif
