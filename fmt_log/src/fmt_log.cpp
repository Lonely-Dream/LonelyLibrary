#include "fmt_log/fmt_log.hpp"

#include <syslog.h>

#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <iterator>
#include <mutex>
#include <string>

#include <fmt/chrono.h>
#include <fmt/format.h>

namespace fmt_log {

namespace {

constexpr const char* kLevelNames[] = {
    "EMG", "ALT", "CRT", "ERR", "WRN", "NTC", "INF", "DBG",
};

static_assert(sizeof(kLevelNames) / sizeof(kLevelNames[0])
                  == static_cast<std::size_t>(kLevelMax) + 1U,
              "kLevelNames size must match kLevelMax + 1");

std::atomic<int> g_level{static_cast<int>(Level::Info)};
std::mutex g_emit_mutex;
std::once_flag g_origin_once;
std::chrono::steady_clock::time_point g_origin;
std::string g_app_name;

void EnsureOrigin() noexcept
{
    std::call_once(g_origin_once,
                   []() noexcept { g_origin = std::chrono::steady_clock::now(); });
}

int ClampLevelValue(int v) noexcept
{
    if (v < 0) {
        return 0;
    }
    if (v > kLevelMax) {
        return kLevelMax;
    }
    return v;
}

}  // namespace

const char* LevelName(Level level) noexcept
{
    const int v = ClampLevelValue(static_cast<int>(level));
    return kLevelNames[v];
}

void SetLevel(Level level) noexcept
{
    const int v = ClampLevelValue(static_cast<int>(level));
    g_level.store(v, std::memory_order_relaxed);
    LOG(static_cast<Level>(v), "log_level={}[{}]", v, kLevelNames[v]);
}

Level GetLevel() noexcept
{
    return static_cast<Level>(g_level.load(std::memory_order_relaxed));
}

void Init(std::string_view app_name, Level level)
{
    EnsureOrigin();
    // openlog requires a stable C-string; cache the name in a static.
    g_app_name.assign(app_name.data(), app_name.size());
    openlog(g_app_name.c_str(), LOG_PID, LOG_USER);
    SetLevel(level);
}

void Deinit() noexcept
{
    closelog();
}

namespace detail {

bool ShouldLog(Level level) noexcept
{
    const int v = static_cast<int>(level);
    if (v < 0) {
        return false;
    }
    if (v > kLevelMax) {
        return false;
    }
    return v <= g_level.load(std::memory_order_relaxed);
}

void GetTimeInfo(struct tm& tm_buf, int64_t& now_us, int64_t& mono_sec, int64_t& mono_us) noexcept
{
    EnsureOrigin();

    // Wall-clock timestamp.
    const auto now = std::chrono::system_clock::now();
    const auto now_t = std::chrono::system_clock::to_time_t(now);
    now_us = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count() % 1000000;
    (void)localtime_r(&now_t, &tm_buf);

    // Monotonic offset since origin.
    const auto mono = std::chrono::steady_clock::now() - g_origin;
    mono_sec = std::chrono::duration_cast<std::chrono::seconds>(mono).count();
    mono_us = std::chrono::duration_cast<std::chrono::microseconds>(mono).count() % 1000000;
}

void Emit(Level level, const char* file, int line, std::string message)
{
    struct tm tm_buf;
    int64_t now_us = 0;
    int64_t mono_sec = 0;
    int64_t mono_us = 0;
    GetTimeInfo(tm_buf, now_us, mono_sec, mono_us);

    const char* basename = Basename(file);
    const int level_idx = ClampLevelValue(static_cast<int>(level));

    std::string console_line = fmt::format(
        "[{}][{:04d}-{:02d}-{:02d} {:02d}:{:02d}:{:02d}.{:06d}]"
        "[+{}.{:06d}][{}:{}]{}\n",
        kLevelNames[level_idx],
        tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday,
        tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec, static_cast<int>(now_us),
        static_cast<long long>(mono_sec), static_cast<int>(mono_us),
        basename, line, message);

    std::string syslog_line = fmt::format("[+{}.{:06d}][{}:{}] {}",
                                          static_cast<long long>(mono_sec),
                                          static_cast<int>(mono_us),
                                          basename, line, message);

    std::scoped_lock lock(g_emit_mutex);
    std::fputs(console_line.c_str(), stdout);
    std::fflush(stdout);
    syslog(level_idx, "%s", syslog_line.c_str());
}

}  // namespace detail

void LogMemoryHex(Level level, std::string_view description,
                  const void* addr, std::size_t size)
{
    if (!detail::ShouldLog(level)) {
        return;
    }
    if ((addr == nullptr) || (size == 0U)) {
        LOG(level, "{}<empty>", description);
        return;
    }

    const auto* data = static_cast<const std::uint8_t*>(addr);
    fmt::memory_buffer buf;
    fmt::format_to(std::back_inserter(buf), "{}", description);

    std::size_t i = 0U;
    bool truncated = false;
    for (; i < size; ++i) {
        // Reserve room for "XX " (3 chars) and possible "..." marker.
        if (buf.size() + 3U + 3U > FMT_LOG_MEM_BUF_SIZE) {
            truncated = true;
            break;
        }
        fmt::format_to(std::back_inserter(buf), "{:02X} ", data[i]);
    }

    LOG(level, "{}{}", std::string_view(buf.data(), buf.size()),
        truncated ? "..." : "");
}

void LogMemoryStr(Level level, std::string_view description,
                  const void* addr, std::size_t size)
{
    if (!detail::ShouldLog(level)) {
        return;
    }
    if ((addr == nullptr) || (size == 0U)) {
        LOG(level, "{}<empty>", description);
        return;
    }

    const auto* data = static_cast<const std::uint8_t*>(addr);
    constexpr std::size_t kCap = FMT_LOG_MEM_BUF_SIZE - 1U;
    std::size_t max_copy = (size > kCap) ? kCap : size;

    std::string str;
    str.reserve(max_copy);
    for (std::size_t i = 0U; i < max_copy; ++i) {
        const std::uint8_t ch = data[i];
        str.push_back((std::isprint(static_cast<int>(ch)) != 0)
                          ? static_cast<char>(ch)
                          : '.');
    }

    LOG(level, "{}{}{}", description, str,
        (size > max_copy) ? "..." : "");
}

}  // namespace fmt_log
