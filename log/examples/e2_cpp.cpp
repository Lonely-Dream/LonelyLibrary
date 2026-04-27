#include "log/log.h"

#include <vector>
#include <string>
#include <cstdlib>
#include <unistd.h>

int main()
{
    InitLog("CPP log test", LOG_INFO);
    LOG(LOG_INFO, "C++ example started\n");
    SetDebugLevel(LOG_DEBUG);

    // 使用 std::vector 演示 LogMemoryHex
    std::vector<uint8_t> raw_data = {0xDE, 0xAD, 0xBE, 0xEF, 0xCA, 0xFE, 0x00, 0xFF};
    LogMemoryHex(LOG_INFO, "vector data: ", raw_data.data(), raw_data.size());

    // 使用 std::string 演示 LogMemoryStr
    std::string message = "Hello from C++!";
    LogMemoryStr(LOG_INFO, "string data: ", message.c_str(), message.size());

    // 演示各级别日志
    LOG(LOG_ERR, "error level log, code=%d\n", 42);
    LOG(LOG_WARNING, "warning level log\n");
    LOG(LOG_NOTICE, "notice level log\n");
    LOG(LOG_INFO, "info level log\n");
    LOG(LOG_DEBUG, "debug level log\n");

    // 演示 LOG_SYS_ERROR
    (void)read(-1, nullptr, 0);
    LOG_SYS_ERROR(LOG_ERR, " read failed.\n");

    LOG(LOG_INFO, "C++ example finished\n");
    DeinitLog();
    return 0;
}