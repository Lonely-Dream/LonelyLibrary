#include "log/log.h"

#include <stdint.h>
#include <unistd.h>

int main(void)
{
    InitLog("C log test", LOG_INFO);

    LOG(LOG_INFO, "example started\n");
    SetDebugLevel(LOG_DEBUG);

    uint8_t raw_data[24];
    for(size_t i = 0U; i < sizeof(raw_data); ++i) {
        raw_data[i] = (uint8_t)i;
    }
    char text_data[24];
    for(size_t i = 0U; i < sizeof(text_data) - 1U; ++i) {
        text_data[i] = (char)('A' + (i % 26U));
    }
    text_data[sizeof(text_data) - 1U] = '\0';

    LogMemoryHex(LOG_INFO, "raw_data: ", raw_data, sizeof(raw_data));
    LogMemoryStr(LOG_INFO, "text_data: ", text_data, sizeof(text_data) - 1U);

    (void)read(-1,NULL,0);
    LOG_SYS_ERROR(LOG_ERR, "test sys_error.\n");

    LOG(LOG_DEBUG, "example finished\n");
    DeinitLog();
    return 0;
}