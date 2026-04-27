#include "log/log.h"

#include <stdint.h>

static int TestInitAndDefaultLevel(void)
{
    InitLog("log_tests", LOG_INFO);
    if (GetDebugLevel() != LOG_INFO) {
        DeinitLog();
        return 1;
    }
    DeinitLog();
    return 0;
}

static int TestSetDebugLevel(void)
{
    InitLog("log_tests", LOG_INFO);

    SetDebugLevel(LOG_DEBUG);
    if (GetDebugLevel() != LOG_DEBUG) {
        DeinitLog();
        return 1;
    }

    SetDebugLevel(-1);
    if (GetDebugLevel() != LOG_EMERG) {
        DeinitLog();
        return 1;
    }

    SetDebugLevel(LOG_PRIMASK + 1);
    if (GetDebugLevel() != LOG_PRI_MAX) {
        DeinitLog();
        return 1;
    }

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

int main(void)
{
    if (TestInitAndDefaultLevel() != 0) {
        return 1;
    }

    if (TestSetDebugLevel() != 0) {
        return 1;
    }

    if (TestMemoryLogApis() != 0) {
        return 1;
    }

    return 0;
}
