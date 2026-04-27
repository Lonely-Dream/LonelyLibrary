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

static char g_capture_path[L_tmpnam];
static int  g_saved_stdout_fd = -1;

static int CaptureStdoutBegin(void)
{
    if (tmpnam(g_capture_path) == NULL) {
        return -1;
    }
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
    EXPECT(GetDebugLevel() == LOG_INFO);
    DeinitLog();
    return 0;
}

static int TestSetDebugLevel(void)
{
    InitLog("log_tests", LOG_INFO);

    SetDebugLevel(LOG_DEBUG);
    EXPECT(GetDebugLevel() == LOG_DEBUG);

    SetDebugLevel(-1);
    EXPECT(GetDebugLevel() == LOG_EMERG);

    SetDebugLevel(LOG_PRIMASK + 1);
    EXPECT(GetDebugLevel() == LOG_PRI_MAX);

    DeinitLog();
    return 0;
}

static int TestMemoryLogApis(void)
{
    InitLog("log_tests", LOG_INFO);
    SetDebugLevel(LOG_DEBUG);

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
    LOG(LOG_PRI_MAX + 1, "too big\n");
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

int main(void)
{
    if (TestInitAndDefaultLevel())     return 1;
    if (TestSetDebugLevel())           return 1;
    if (TestMemoryLogApis())           return 1;
    if (TestLogMacroFiltering())       return 1;
    if (TestLogSysError())             return 1;
    if (TestLogMemoryHexTruncation())  return 1;
    return 0;
}
