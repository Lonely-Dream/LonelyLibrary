#include "fmt_log/fmt_log.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <cassert>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace {

// Capture stdout to a temporary file by redirecting fd 1.
class StdoutCapture {
public:
    StdoutCapture()
    {
        std::fflush(stdout);
        saved_fd_ = ::dup(STDOUT_FILENO);
        assert(saved_fd_ >= 0);

        std::snprintf(path_, sizeof(path_), "/tmp/fmt_log_test_XXXXXX");
        const int tmp_fd = ::mkstemp(path_);
        assert(tmp_fd >= 0);
        const int rc = ::dup2(tmp_fd, STDOUT_FILENO);
        assert(rc != -1);
        (void)rc;
        ::close(tmp_fd);
    }

    ~StdoutCapture()
    {
        if (saved_fd_ >= 0) {
            std::fflush(stdout);
            (void)::dup2(saved_fd_, STDOUT_FILENO);
            ::close(saved_fd_);
        }
        (void)::unlink(path_);
    }

    std::string Read()
    {
        std::fflush(stdout);
        std::ifstream in(path_);
        std::ostringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }

    StdoutCapture(const StdoutCapture&) = delete;
    StdoutCapture& operator=(const StdoutCapture&) = delete;

private:
    int saved_fd_ = -1;
    char path_[64];
};

void TestLevelGetSet()
{
    fmt_log::SetLevel(fmt_log::Level::Warning);
    assert(fmt_log::GetLevel() == fmt_log::Level::Warning);
    fmt_log::SetLevel(static_cast<fmt_log::Level>(-5));
    assert(static_cast<int>(fmt_log::GetLevel()) == 0);
    fmt_log::SetLevel(static_cast<fmt_log::Level>(999));
    assert(static_cast<int>(fmt_log::GetLevel()) == fmt_log::kLevelMax);
}

void TestLevelFiltering()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Error);
    LOG(fmt_log::Level::Info, "info-should-be-filtered");
    LOG(fmt_log::Level::Error, "err-should-appear name={}", "alice");
    const std::string out = cap.Read();
    assert(out.find("info-should-be-filtered") == std::string::npos);
    assert(out.find("err-should-appear name=alice") != std::string::npos);
    assert(out.find("[ERR]") != std::string::npos);
    assert(out.find("test_fmt_log.cpp:") != std::string::npos);
}

void TestFormatArgs()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    LOG(fmt_log::Level::Info, "id={:#x} pi={:.2f}", 0xABCDU, 3.14159);
    const std::string out = cap.Read();
    assert(out.find("id=0xabcd") != std::string::npos);
    assert(out.find("pi=3.14") != std::string::npos);
}

void TestLogMemoryHex()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    const std::vector<std::uint8_t> data = {0xDE, 0xAD, 0xBE, 0xEF};
    fmt_log::LogMemoryHex(fmt_log::Level::Info, "dump:", data.data(),
                          data.size());
    const std::string out = cap.Read();
    assert(out.find("DE AD BE EF") != std::string::npos);
    assert(out.find("dump:") != std::string::npos);
}

void TestLogMemoryStr()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    const char raw[] = {'h', 'i', '\x01', '!', '\0'};
    fmt_log::LogMemoryStr(fmt_log::Level::Info, "s:", raw, 4);
    const std::string out = cap.Read();
    assert(out.find("s:hi.!") != std::string::npos);
}

void TestLogMemoryEmpty()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    fmt_log::LogMemoryHex(fmt_log::Level::Info, "x:", nullptr, 0);
    const std::string out = cap.Read();
    assert(out.find("x:<empty>") != std::string::npos);
}

void TestLogSysError()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    errno = EBADF;
    LOG_SYS_ERROR(fmt_log::Level::Error, " op={}", "read");
    const std::string out = cap.Read();
    const char* expected = std::strerror(EBADF);
    assert(out.find(expected) != std::string::npos);
    assert(out.find("op=read") != std::string::npos);
}

void TestLevelName()
{
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Emerg))   == "EMG");
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Alert))   == "ALT");
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Crit))    == "CRT");
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Error))     == "ERR");
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Warning)) == "WRN");
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Notice))  == "NTC");
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Info))    == "INF");
    assert(std::string_view(fmt_log::LevelName(fmt_log::Level::Debug))   == "DBG");
    // out-of-range values are clamped
    assert(fmt_log::LevelName(static_cast<fmt_log::Level>(-1))  != nullptr);
    assert(fmt_log::LevelName(static_cast<fmt_log::Level>(999)) != nullptr);
}

void TestCLog()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    C_LOG(static_cast<int>(fmt_log::Level::Info), "[info] n=%d\n", 7);
    C_LOG(static_cast<int>(fmt_log::Level::Warning), "[warn] s=%s\n", "hello");
    const std::string out = cap.Read();
    assert(out.find("[INF]") != std::string::npos);
    assert(out.find("n=7") != std::string::npos);
    assert(out.find("[WRN]") != std::string::npos);
    assert(out.find("s=hello") != std::string::npos);
    // filename should appear
    assert(out.find("test_fmt_log.cpp") != std::string::npos);
}

void TestCLogFiltering()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Error);
    C_LOG(static_cast<int>(fmt_log::Level::Info),  "clog-filtered\n");
    C_LOG(static_cast<int>(fmt_log::Level::Error),   "clog-visible\n");
    const std::string out = cap.Read();
    assert(out.find("clog-filtered") == std::string::npos);
    assert(out.find("clog-visible")  != std::string::npos);
}

void TestCLogSysError()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    errno = EINVAL;
    C_LOG_SYS_ERROR(static_cast<int>(fmt_log::Level::Error), " op=%s\n", "write");
    const std::string out = cap.Read();
    const char* expected = std::strerror(EINVAL);
    assert(out.find(expected) != std::string::npos);
    assert(out.find("op=write") != std::string::npos);
}

void TestMemoryHexTruncation()
{
    StdoutCapture cap;
    fmt_log::SetLevel(fmt_log::Level::Debug);
    // Create a buffer larger than FMT_LOG_MEM_BUF_SIZE so truncation kicks in.
    std::vector<std::uint8_t> large(FMT_LOG_MEM_BUF_SIZE + 64, 0xAB);
    fmt_log::LogMemoryHex(fmt_log::Level::Info, "large:", large.data(),
                          large.size());
    const std::string out = cap.Read();
    assert(out.find("large:") != std::string::npos);
    assert(out.find("...") != std::string::npos);  // truncation marker
    assert(out.find("AB") != std::string::npos);
}

void TestConcurrentLogging()
{
    // Verify no crash or deadlock when multiple threads log simultaneously.
    fmt_log::SetLevel(fmt_log::Level::Debug);
    constexpr int kThreads = 4;
    constexpr int kIter    = 50;
    std::vector<std::thread> threads;
    threads.reserve(kThreads);
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([t]() {
            for (int i = 0; i < kIter; ++i) {
                LOG(fmt_log::Level::Debug, "thread={} iter={}", t, i);
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }
}

}  // namespace

int main()
{
    fmt_log::Init("fmt_log_tests", fmt_log::Level::Debug);

    TestLevelGetSet();
    TestLevelFiltering();
    TestFormatArgs();
    TestLogMemoryHex();
    TestLogMemoryStr();
    TestLogMemoryEmpty();
    TestLogSysError();
    TestLevelName();
    TestCLog();
    TestCLogFiltering();
    TestCLogSysError();
    TestMemoryHexTruncation();
    TestConcurrentLogging();

    fmt_log::Deinit();
    std::puts("all fmt_log tests passed");
    return 0;
}
