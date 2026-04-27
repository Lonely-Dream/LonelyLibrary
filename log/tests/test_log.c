#include "log/log.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>

/* ------------------------------------------------------------------ */
/* Helpers: redirect stdout to a temp file, capture, restore.          */
/* ------------------------------------------------------------------ */

static char g_capture_path[] = "/tmp/log_tests_XXXXXX";
static int  g_saved_stdout_fd = -1;

static int CaptureStdoutBegin(void)
{
    /* mkstemp avoids the TOCTOU window of tmpnam and the linker warning. */
    strcpy(g_capture_path, "/tmp/log_tests_XXXXXX");
    int fd = mkstemp(g_capture_path);
    if (fd < 0) {
        return -1;
    }
    close(fd);

    fflush(stdout);
    g_saved_stdout_fd = dup(fileno(stdout));
    if (g_saved_stdout_fd < 0) {
        return -1;
    }
    if (freopen(g_capture_path, "w+", stdout) == NULL) {
        return -1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    return 0;
}

static long CaptureStdoutEnd(char* out_buf, size_t out_buf_size)
{
    fflush(stdout);

    long n = 0;
    FILE* rf = fopen(g_capture_path, "rb");
    if (rf != NULL) {
        n = (long)fread(out_buf, 1U, (out_buf_size > 0U) ? out_buf_size - 1U : 0U, rf);
        if (n < 0) {
            n = 0;
        }
        out_buf[n] = '\0';
        fclose(rf);
    } else if (out_buf_size > 0U) {
        out_buf[0] = '\0';
    }

    if (g_saved_stdout_fd >= 0) {
        fflush(stdout);
        dup2(g_saved_stdout_fd, fileno(stdout));
        close(g_saved_stdout_fd);
        g_saved_stdout_fd = -1;
    }
    remove(g_capture_path);
    return n;
}

/* ------------------------------------------------------------------ */

#define EXPECT(cond) \
    do { \
        if (!(cond)) { \
            (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return 1; \
        } \
    } while (0)

static int TestInitAndDefaultLevel(void)
{
    InitLog("log_tests", LOG_INFO);
    EXPECT(GetLogLevel() == LOG_INFO);
    DeinitLog();
    return 0;
}

static int TestSetLogLevel(void)
{
    InitLog("log_tests", LOG_INFO);

    SetLogLevel(LOG_DEBUG);
    EXPECT(GetLogLevel() == LOG_DEBUG);

    SetLogLevel(-1);
    EXPECT(GetLogLevel() == LOG_EMERG);

    SetLogLevel(LOG_PRIMASK + 1);
    EXPECT(GetLogLevel() == LOG_LEVEL_MAX);

    DeinitLog();
    return 0;
}

static int TestMemoryLogApis(void)
{
    InitLog("log_tests", LOG_INFO);
    SetLogLevel(LOG_DEBUG);

    uint8_t bytes[] = {0x01, 0x02, 0x41, 0x7f};
    const char text[] = "ab\ncd";

    LogMemoryHex(LOG_INFO, "bytes=", bytes, sizeof(bytes));
    LogMemoryHex(LOG_INFO, "empty=", NULL, 0U);
    LogMemoryStr(LOG_INFO, "text=", text, sizeof(text) - 1U);
    LogMemoryStr(LOG_INFO, "empty=", NULL, 0U);

    DeinitLog();
    return 0;
}

static int TestLogMacroFiltering(void)
{
    InitLog("log_tests", LOG_WARNING);
    char buf[1024];

    /* Above threshold + out-of-range priorities -> silent. */
    EXPECT(CaptureStdoutBegin() == 0);
    LOG(LOG_INFO, "should not appear\n");
    LOG(LOG_DEBUG, "should not appear\n");
    LOG(-1, "negative\n");
    LOG(LOG_LEVEL_MAX + 1, "too big\n");
    long n = CaptureStdoutEnd(buf, sizeof(buf));
    EXPECT(n == 0);

    /* At or below threshold -> visible. */
    EXPECT(CaptureStdoutBegin() == 0);
    LOG(LOG_WARNING, "warn-visible\n");
    n = CaptureStdoutEnd(buf, sizeof(buf));
    EXPECT(n > 0);
    EXPECT(strstr(buf, "warn-visible") != NULL);

    DeinitLog();
    return 0;
}

static int TestLogSysError(void)
{
    InitLog("log_tests", LOG_DEBUG);
    char buf[1024];

    EXPECT(CaptureStdoutBegin() == 0);
    errno = EINVAL;
    LOG_SYS_ERROR(LOG_ERR, "syscall failed\n");
    long n = CaptureStdoutEnd(buf, sizeof(buf));
    EXPECT(n > 0);
    EXPECT(strstr(buf, "syscall failed") != NULL);
    EXPECT(strstr(buf, strerror(EINVAL)) != NULL);

    DeinitLog();
    return 0;
}

static int TestLogMemoryHexTruncation(void)
{
    InitLog("log_tests", LOG_DEBUG);
    char buf[4096];

    /* Each byte renders as "XX " (3 chars). With LOG_MEM_BUF_SIZE=1024, ~340
     * bytes saturate the line buffer. Pass 600 to force the "..." truncation
     * branch. */
    uint8_t big[600];
    for (size_t i = 0; i < sizeof(big); ++i) {
        big[i] = (uint8_t)i;
    }

    EXPECT(CaptureStdoutBegin() == 0);
    LogMemoryHex(LOG_INFO, "big=", big, sizeof(big));
    long n = CaptureStdoutEnd(buf, sizeof(buf));
    EXPECT(n > 0);
    EXPECT(strstr(buf, "big=") != NULL);
    EXPECT(strstr(buf, "...") != NULL);

    DeinitLog();
    return 0;
}

static int TestLogPreservesErrno(void)
{
    /* LOG must not leak any errno changes from the internal printf/syslog
     * calls back to the caller. */
    InitLog("log_tests", LOG_DEBUG);

    errno = EINVAL;
    LOG(LOG_INFO, "noisy\n");
    EXPECT(errno == EINVAL);

    /* Even when filtered out, errno must not be touched (the early-break
     * paths take care of this implicitly). */
    SetLogLevel(LOG_EMERG);
    errno = EAGAIN;
    LOG(LOG_DEBUG, "filtered\n");
    EXPECT(errno == EAGAIN);

    DeinitLog();
    return 0;
}

static int TestLogSysErrorAfterIntermediateLog(void)
{
    /* Regression: a LOG(...) between the syscall and LOG_SYS_ERROR(...) used
     * to overwrite errno via internal printf, which made LOG_SYS_ERROR print
     * the wrong strerror. After the fix, errno is preserved. */
    InitLog("log_tests", LOG_DEBUG);
    char buf[2048];

    EXPECT(CaptureStdoutBegin() == 0);
    errno = EINVAL;
    LOG(LOG_INFO, "intervening\n");
    LOG_SYS_ERROR(LOG_ERR, "after intervening\n");
    long n = CaptureStdoutEnd(buf, sizeof(buf));
    EXPECT(n > 0);
    EXPECT(strstr(buf, strerror(EINVAL)) != NULL);

    DeinitLog();
    return 0;
}

static int TestDeprecatedAliases(void)
{
    /* Smoke test: the legacy SetDebugLevel / GetDebugLevel / LOG_PRI_MAX /
     * PRIORITY_NAMES symbols must still compile and behave as the new names.
     * We disable -Wdeprecated-declarations locally so this file still builds
     * under -Werror. */
    InitLog("log_tests", LOG_INFO);

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    SetDebugLevel(LOG_DEBUG);
    EXPECT(GetDebugLevel() == LOG_DEBUG);
#pragma GCC diagnostic pop

    EXPECT(LOG_PRI_MAX == LOG_LEVEL_MAX);
    EXPECT(PRIORITY_NAMES[0] == LOG_LEVEL_NAMES[0]);

    DeinitLog();
    return 0;
}

int main(void)
{
    if (TestInitAndDefaultLevel())             return 1;
    if (TestSetLogLevel())                     return 1;
    if (TestMemoryLogApis())                   return 1;
    if (TestLogMacroFiltering())               return 1;
    if (TestLogSysError())                     return 1;
    if (TestLogMemoryHexTruncation())          return 1;
    if (TestLogPreservesErrno())               return 1;
    if (TestLogSysErrorAfterIntermediateLog()) return 1;
    if (TestDeprecatedAliases())               return 1;
    return 0;
}
