# fmt_log

基于 [{fmt}](https://github.com/fmtlib/fmt) 的 C++17 分级日志库。日志格式与级别语义对齐 [`log/`](../log/README.md)，参数格式化、API 风格、内部实现全部由现代 C++ 完成。

## 特性

- **C++17 only**（不向下兼容 C / C++11）
- 8 级日志优先级（`Level::Emerg`…`Level::Debug`，数值与 `<syslog.h>` 一致）
- 强类型 `enum class Level`，编译期防止级别误用
- `fmt::format` 风格的参数格式化（支持 `{}`、`{:#x}`、`{:.3f}`、`fmt::join`、自定义类型 `format_as` 等）
- 自动附加级别短名 / 墙钟时间戳 / 单调运行时长 / 源文件名 / 行号
- `LogMemoryHex` / `LogMemoryStr` 内存转储，缓冲上限可通过 `FMT_LOG_MEM_BUF_SIZE` 调整
- `LOG_SYS_ERROR` 自动附加 `strerror(errno)`
- 同时输出到 stdout 与 syslog；输出阶段使用互斥锁，避免多线程行交错
- 级别阈值用 `std::atomic<int>`，跨线程读写安全

## 输出格式

```
[INF][2026-04-28 20:57:53.678813][+0.000331][e1_base.cpp:14]C++ fmt_log example started
 │   │                          │           │
 │   │                          │           └─ basename(__FILE__):__LINE__
 │   │                          └──────────── 自 Init() 起的单调时长 +sec.usec
 │   └────────────────────────────────────── 墙钟 YYYY-MM-DD HH:MM:SS.uuuuuu
 └────────────────────────────────────────── 级别短名 EMG/ALT/CRT/ERR/WRN/NTC/INF/DBG
```

syslog 行省略墙钟时间戳（由 syslog 自身提供）：`[+sec.usec][file:line] message`。

## 项目结构

```
├── CMakeLists.txt
├── cmake/
│   └── fmt_logConfig.cmake.in    # CMake 包配置模板
├── include/fmt_log/fmt_log.hpp   # 公开头：API + LOG / LOG_SYS_ERROR 宏
├── src/fmt_log.cpp               # 库实现
├── examples/
│   ├── CMakeLists.txt
│   └── e1_base.cpp               # 各级别 / 内存转储 / 自定义类型 / fmt::join
└── tests/
    ├── CMakeLists.txt
    └── test_fmt_log.cpp          # CTest 单元测试（fd 重定向断言 stdout）
```

## 构建

可在 `fmt_log/` 目录内独立构建，也可通过仓库根的 [umbrella CMakeLists](../README.md) 一并构建。

```bash
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

构建选项：

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `BUILD_EXAMPLES` | `ON` | 构建示例程序 |
| `BUILD_TESTS` | `OFF` | 构建并注册测试 |
| `FMT_LOG_BUILD_SHARED` | `${BUILD_SHARED_LIBS}` | 将 `fmt_log` 构建为共享库（`libfmt_log.so`，带 SOVERSION）。默认跟随全局 `BUILD_SHARED_LIBS`，未设置即为 `OFF`，行为与历史版本一致 |

构建为共享库（Linux）：

```bash
cmake -S . -B build -DFMT_LOG_BUILD_SHARED=ON
cmake --build build
# 产物：build/libfmt_log.so -> libfmt_log.so.1 -> libfmt_log.so.1.0.0
```

> 共享库构建当前仅在 Linux 验证。vendored 的 fmt 仍以静态形式 + `-fPIC` 链入 `libfmt_log.so`，下游运行时只需 `libfmt_log.so` 一个动态库。如未来需要支持 Windows DLL，需引入 `FMT_LOG_API` 导出宏。

仓库已内置 `fmt 12.1.0` 源码到 `third_party/fmt/`，构建不依赖网络；`cmake --install` 会同时把 fmt 安装到目标前缀，方便下游 `find_package(fmt)` 直接命中。

```bash
# 安装到指定目录
cmake --install build --prefix /usr/local
```

## 在其他项目中集成

头文件引用方式：

```cpp
#include "fmt_log/fmt_log.hpp"
```

CMake 链接目标：`fmt_log::fmt_log`（已 `PUBLIC` 链接 `fmt::fmt`，下游无需手动再链 fmt）。

---

### 方式一：CMake FetchContent（推荐）

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(
    fmt_log
    GIT_REPOSITORY https://github.com/Lonely-Dream/LonelyLibrary.git  
    GIT_TAG        v1.0.0
    SOURCE_SUBDIR  fmt_log
)
FetchContent_MakeAvailable(fmt_log)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE fmt_log::fmt_log)
```

### 方式二：add_subdirectory（git submodule）

```bash
git submodule add https://github.com/Lonely-Dream/LonelyLibrary.git third_party/LonelyLibrary
```

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)

add_subdirectory(third_party/LonelyLibrary/fmt_log)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE fmt_log::fmt_log)
```

### 方式三：find_package（系统安装）

先将库与 fmt 一并安装到自定义路径：

```bash
cmake -S /path/to/LonelyLibrary/fmt_log -B build_install -DCMAKE_INSTALL_PREFIX="/your_path"
cmake --build build_install --target install
```

然后在你的项目中：

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)

find_package(fmt_log 1.0 REQUIRED)   # 内部会 find_dependency(fmt)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE fmt_log::fmt_log)
```

如果安装到了非标准路径，请在你的项目中配置 `CMAKE_PREFIX_PATH` 或者 `fmt_log_DIR` 示例：

```cmake
list(APPEND CMAKE_PREFIX_PATH "/your_path/fmt_log")
find_package(fmt_log 1.0 REQUIRED)
target_link_libraries(${TARGET_NAME} PRIVATE fmt_log::fmt_log)
```

```cmake
set(fmt_log_DIR "/your_path/fmt_log")
find_package(fmt_log 1.0 REQUIRED)
target_link_libraries(${TARGET_NAME} PRIVATE fmt_log::fmt_log)
```

> 提示：`fmt_log` 的 `Config.cmake` 通过 `find_dependency(fmt)` 解析 PUBLIC 依赖；上一步 `cmake --install` 会自动把仓库内置的 fmt 一并安装到同一前缀，因此通常无需额外手装 fmt。如果系统已存在 fmt，请确保 `CMAKE_PREFIX_PATH` 指向期望版本，避免冲突。

## 第三方依赖

`fmt_log` 当前 vendor 了 `fmt 12.1.0`，源码位于 `third_party/fmt/`，版本记录见 `third_party/fmt/VERSION.txt`。升级时可在联网环境准备目标版本源码后覆盖该目录，再更新版本记录。

## API 速览

```cpp
#include "fmt_log/fmt_log.hpp"

namespace fmt_log {
    enum class Level : int {
        Emerg, Alert, Crit, Error, Warning, Notice, Info, Debug,
    };

    void Init(std::string_view app_name, Level level);
    void Deinit() noexcept;

    void  SetLevel(Level level) noexcept;   // 越界自动 clamp 到 [0, kLevelMax]
    Level GetLevel() noexcept;

    const char* LevelName(Level level) noexcept;  // "EMG" / "INF" / ...

    void LogMemoryHex(Level level, std::string_view desc,
                      const void* addr, std::size_t size);
    void LogMemoryStr(Level level, std::string_view desc,
                      const void* addr, std::size_t size);
}

// 宏（由 fmt::format 完成参数格式化）
LOG(level, "...", args...);
LOG_SYS_ERROR(level, "...", args...);   // 自动附加 [strerror(errno)]
```

级别（数值越小越紧急，与 `<syslog.h>` 一致）：

| 值 | 名称 | `enum class Level` | 短名 |
|----|------|---------------------|------|
| 0 | EMERG   | `Level::Emerg`   | `EMG` |
| 1 | ALERT   | `Level::Alert`   | `ALT` |
| 2 | CRIT    | `Level::Crit`    | `CRT` |
| 3 | ERR     | `Level::Error`     | `ERR` |
| 4 | WARNING | `Level::Warning` | `WRN` |
| 5 | NOTICE  | `Level::Notice`  | `NTC` |
| 6 | INFO    | `Level::Info`    | `INF` |
| 7 | DEBUG   | `Level::Debug`   | `DBG` |

## 使用示例

```cpp
#include "fmt_log/fmt_log.hpp"
#include <fmt/ranges.h>

#include <vector>

int main() {
    using fmt_log::Level;

    fmt_log::Init("my_app", Level::Info);

    LOG(Level::Info, "user={} id={:#x}", "alice", 0xCAFEU);
    LOG(Level::Debug, "this won't appear (filtered by level)");

    fmt_log::SetLevel(Level::Debug);
    LOG(Level::Debug, "now visible, pi~={:.3f}", 3.14159);

    std::vector<std::uint8_t> buf = {0xDE, 0xAD, 0xBE, 0xEF};
    fmt_log::LogMemoryHex(Level::Info, "buf: ", buf.data(), buf.size());
    LOG(Level::Info, "join: {:02X}", fmt::join(buf, " "));

    if (::read(-1, nullptr, 0) < 0) {
        LOG_SYS_ERROR(Level::Error, " read failed (fd={})", -1);
    }

    fmt_log::Deinit();
    return 0;
}
```

完整演示（含 `enum class` 通过 `format_as` 自定义格式化）见 [examples/e1_base.cpp](examples/e1_base.cpp)。

## 与 [`log/`](../log/README.md) 的差异

| 维度 | `log/` | `fmt_log/` |
|------|--------|------------|
| 语言 | C11 + C++11 双兼容 | **仅 C++17** |
| 格式化 | `printf` 系列（`%d`、`%s` …） | `fmt::format`（`{}`、`{:#x}` …） |
| 级别 API | `int` + `LOG_INFO` 宏 | 强类型 `enum class Level` |
| 类型安全 | 运行时由 `printf` 检查 | 编译期由 `fmt` 检查 |
| 自定义类型 | 不支持 | 通过 `format_as` / `fmt::formatter` 直接格式化 |
| 依赖 | 仅 libc / `<syslog.h>` | 引入 `fmt` 12.x（FetchContent） |
| 输出格式 | 完全一致 | 完全一致 |

## 注意事项

- `LOG` / `LOG_SYS_ERROR` 宏内部会对 `level` 形参求值两次，请避免传入有副作用的表达式（一般传 `Level::Xxx` 字面量即可）。
- `Deinit()` 之后再次 `Init()` 不会重建单调时间原点；`+sec.usec` 字段始终基于进程内首次 `Init()`（或首次 `LOG` 触发的惰性初始化）。

## License

MIT，详见仓库根 [LICENSE](../LICENSE)。
