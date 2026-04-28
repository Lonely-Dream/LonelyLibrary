#include "fmt_log/fmt_log.hpp"
#include "fmt/ranges.h"
#include "fmt/format.h"

#include <unistd.h>

#include <cstdint>
#include <string>
#include <vector>

namespace Test::AAA
{
    enum class Color : uint8_t
    {
        Red = 0,
        Green,
        Blue,
        MAX
    };

    auto format_as(const Color &obj)
    {
        switch (obj)
        {
        case Color::Red:
            return fmt::format("{}[Red]", fmt::underlying(obj));
        case Color::Green:
            return fmt::format("{}[Green]", fmt::underlying(obj));
        case Color::Blue:
            return fmt::format("{}[Blue]", fmt::underlying(obj));
        default:
            return fmt::format("[unknown]");
        }
    }
}

int main()
{
    using fmt_log::Level;

    fmt_log::Init("fmt_log_example", Level::Info);
    LOG(Level::Info, "C++ fmt_log example started");

    fmt_log::SetLevel(Level::Debug);

    // 演示各级别
    LOG(Level::Err, "error level log, code={}", 42);
    LOG(Level::Warning, "warning level log");
    LOG(Level::Notice, "notice level log {}", Test::AAA::Color::Red);
    LOG(Level::Info, "info level log, user={} id={:#x}", "alice", 0xCAFEU);
    LOG(Level::Debug, "debug level log, pi~={:.3f}", 3.14159);

    // 内存 dump
    std::vector<std::uint8_t> raw_data = {0xDE, 0xAD, 0xBE, 0xEF, 0xCA, 0xFE, 0x00, 0xFF};
    fmt_log::LogMemoryHex(Level::Info, "vector data: ", raw_data.data(),
                          raw_data.size());

    LOG(Level::Info, "test vector range:{:02X}", fmt::join(raw_data, ","));

    std::string message = "Hello from C++!";
    fmt_log::LogMemoryStr(Level::Info, "string data: ", message.c_str(),
                          message.size());
    LOG(Level::Info, "test string range:{}", fmt::join(message, ","));

    // 系统错误
    (void)read(-1, nullptr, 0);
    LOG_SYS_ERROR(Level::Err, " read failed.");

    LOG(Level::Info, "C++ fmt_log example finished");
    fmt_log::Deinit();
    return 0;
}
