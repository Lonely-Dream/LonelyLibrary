/// @brief e2_clog.cpp — 演示 C_LOG / C_LOG_SYS_ERROR 宏（printf 风格格式串）
///
/// C_LOG 适用于已有 printf 风格代码的场合，保留 %d/%s 等格式符，
/// 同时享受 fmt_log 的时间戳、级别过滤和 syslog 转发能力。

#include "fmt_log/fmt_log.hpp"

#include <unistd.h>

#include <cstdint>
#include <cstring>

int main()
{
    fmt_log::Init("e2_clog", fmt_log::Level::Debug);

    // ── 基本用法 ─────────────────────────────────────────────────────────────
    C_LOG(static_cast<int>(fmt_log::Level::Info),
          "C_LOG started, pid=%d\n", static_cast<int>(getpid()));

    C_LOG(static_cast<int>(fmt_log::Level::Debug),
          "hex=0x%08X  dec=%d  float=%.3f\n", 0xDEADBEEFU, 42, 3.14159f);

    C_LOG(static_cast<int>(fmt_log::Level::Notice),
          "string literal: %s  char: %c\n", "hello", '!');

    // ── 级别过滤演示 ─────────────────────────────────────────────────────────
    fmt_log::SetLevel(fmt_log::Level::Warning);

    C_LOG(static_cast<int>(fmt_log::Level::Info),
          "this line should NOT appear (filtered)\n");
    C_LOG(LOG_WARNING,
          "warning: threshold crossed, value=%u\n", 99U);
    C_LOG(static_cast<int>(fmt_log::Level::Error),
          "error: code=%d msg=%s\n", -1, "something went wrong");

    fmt_log::SetLevel(fmt_log::Level::Debug);

    // ── C_LOG_SYS_ERROR：自动附加 strerror(errno) ───────────────────────────
    (void)read(-1, nullptr, 0);   // 故意触发 EBADF
    C_LOG_SYS_ERROR(static_cast<int>(fmt_log::Level::Error),
                    " syscall=read fd=%d\n", -1);

    // ── 与 LOG（fmt 风格）混用 ────────────────────────────────────────────────
    LOG(fmt_log::Level::Info,
        "back to fmt-style: value={:#010x}", 0xCAFEBABEU);

    C_LOG(static_cast<int>(fmt_log::Level::Info), "e2_clog finished\n");

    fmt_log::Deinit();
    return 0;
}
