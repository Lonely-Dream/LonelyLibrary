# log

轻量级 C/C++ 日志库，支持分级日志、时间戳、文件定位、内存转储，同时输出到 stdout 和 syslog。

## 特性

- C11 / C++11 双语言支持
- 8 级日志优先级（EMG / ALT / CRT / ERR / WRN / NTC / INF / DBG）
- 自动附加时间戳、运行时长、源文件名和行号
- 内存十六进制/字符串转储（`LogMemoryHex` / `LogMemoryStr`）
- `LOG_SYS_ERROR` 自动附加 `strerror(errno)`
- 日志级别使用 `_Atomic int`，跨线程读写安全；输出本身（stdout / syslog）的并发性由各自实现决定
- 同时输出到 stdout 和 syslog

## 项目结构

```
├── CMakeLists.txt              # 根构建脚本
├── cmake/
│   └── logConfig.cmake.in      # CMake 包配置模板
├── include/
│   └── log/
│       └── log.h               # 公开头文件
├── src/
│   └── log.c                   # 库实现
├── examples/
│   ├── CMakeLists.txt
│   ├── e1_c.c                  # C 示例
│   └── e2_cpp.cpp              # C++ 示例
└── tests/
    ├── CMakeLists.txt
    └── test_log.c              # 单元测试
```

## 构建

可在 `log/` 目录内独立构建，也可通过仓库根的 [umbrella CMakeLists](../README.md) 一并构建。

```bash
cmake -S . -B build
cmake --build build
```

构建选项：

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `BUILD_EXAMPLES` | `ON` | 构建示例程序 |
| `BUILD_TESTS` | `OFF` | 构建并注册测试 |

```bash
# 构建全部（含测试）
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build

# 运行测试
cd build && ctest --output-on-failure

# 安装到指定目录
cmake --install build --prefix /usr/local
```

## 在其他项目中集成

头文件引用方式：

```c
#include "log/log.h"
```

CMake 链接目标：`log::log`

---

### 方式一：CMake FetchContent（推荐）

无需手动下载，CMake 自动拉取：

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(
    log
    GIT_REPOSITORY https://github.com/your-username/log.git  # 替换为实际仓库地址
    GIT_TAG        v1.0.0
)
FetchContent_MakeAvailable(log)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE log::log)
```

### 方式二：add_subdirectory（Git submodule）

将本仓库作为子模块添加到你的项目中：

```bash
git submodule add https://github.com/your-username/log.git third_party/log
```

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES C CXX)

add_subdirectory(third_party/log)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE log::log)
```

### 方式三：find_package（系统安装）

先将库安装到系统或自定义路径：

```bash
cmake -S /path/to/log -B /path/to/log/build -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build /path/to/log/build --target install
```

然后在你的项目中：

```cmake
cmake_minimum_required(VERSION 3.14)
project(my_app LANGUAGES C CXX)

find_package(log 1.0 REQUIRED)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE log::log)
```

如果安装到了非标准路径，配置时指定：

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/your/install/prefix
```

## API 速览

```c
#include "log/log.h"

// 初始化 / 反初始化
void InitLog(const char* app_name, int level);
void DeinitLog(void);

// 日志级别控制
void SetLogLevel(int level);   // 越界值 clamp 到 [0, LOG_LEVEL_MAX]
int  GetLogLevel(void);

// 日志宏
LOG(level, fmt, ...);          // 分级日志输出
LOG_SYS_ERROR(level, fmt, ...);// 附加 strerror(errno)

// 内存转储
void LogMemoryHex(int level, const char* desc, const void* addr, size_t size);
void LogMemoryStr(int level, const char* desc, const void* addr, size_t size);
```

日志级别（数值越小越紧急）：

| 值 | 名称 | 宏 |
|----|------|----|
| 0 | EMG | `LOG_EMERG` |
| 1 | ALT | `LOG_ALERT` |
| 2 | CRT | `LOG_CRIT` |
| 3 | ERR | `LOG_ERR` |
| 4 | WRN | `LOG_WARNING` |
| 5 | NTC | `LOG_NOTICE` |
| 6 | INF | `LOG_INFO` |
| 7 | DBG | `LOG_DEBUG` |

## 兼容性

旧名仍可使用但已弃用，新代码请使用统一的 `level` 词汇：

| 旧 | 新 |
|----|----|
| `SetDebugLevel` / `GetDebugLevel` | `SetLogLevel` / `GetLogLevel` |
| `LOG_PRI_MAX` | `LOG_LEVEL_MAX` |
| `PRIORITY_NAMES` | `LOG_LEVEL_NAMES` |

旧符号在头文件里以 `static inline __attribute__((deprecated))` 包装或 `#define` 别名形式保留，使用旧名将产生 `-Wdeprecated-declarations` 警告。

## License

MIT
