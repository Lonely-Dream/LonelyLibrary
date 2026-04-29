# LonelyLibrary

个人精简 C / C++ 工具库集合。每个子库自洽，可独立构建、独立集成，也可通过仓库根 CMakeLists 一键统一构建。

## 子库

| 子库 | 语言 | 类型 | 说明 |
|------|------|------|------|
| [log](log/README.md) | C / C++ | 静态库 | 轻量级分级日志库，支持时间戳、源文件定位、内存转储，stdout + syslog 双输出 |
| [fmt_log](fmt_log/README.md) | C++17 | 静态库 | 基于 {fmt} 的 C++ 版分级日志库，格式与级别对齐 `log`，提供 `enum class Level` 与 `fmt::format` 风格参数 |
| [circular_queue](circular_queue/README.md) | C | 单头库 | 固定容量、覆盖式环形 FIFO，无堆分配 |

## 构建

仓库根目录提供 umbrella CMakeLists，可一次性构建所有子库：

```bash
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

构建选项：

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `LL_BUILD_LOG` | `ON` | 构建 `log` 子库 |
| `LL_BUILD_CIRCULAR_QUEUE` | `ON` | 构建 `circular_queue` 子库 |
| `LL_BUILD_FMT_LOG` | `ON` | 构建 `fmt_log` 子库（首次构建会通过 FetchContent 拉取 fmt） |
| `BUILD_EXAMPLES` | `ON` | 构建子库示例 |
| `BUILD_TESTS` | `OFF` | 构建子库测试 |

也可在子目录内独立构建任一子库，例如：

```bash
cmake -S log -B build_log -DBUILD_TESTS=ON
cmake --build build_log
ctest --test-dir build_log --output-on-failure
```

## 集成到其他项目

每个子库均独立提供 `XxxConfig.cmake`，支持以下三种集成方式（详见各子库 README）：

- `FetchContent_Declare` 拉取本仓库后 `add_subdirectory(log)` / `add_subdirectory(fmt_log)` / `add_subdirectory(circular_queue)`
- 作为 git submodule 后 `add_subdirectory(...)`
- 安装后 `find_package(log)` / `find_package(fmt_log)` / `find_package(circular_queue)`

链接目标分别为 `log::log`、`fmt_log::fmt_log`、`circular_queue::circular_queue`。`fmt_log` 的 `Config` 通过 `find_dependency(fmt)` 解析 PUBLIC 依赖；执行 `cmake --install` 时会一并把 FetchContent 拉取的 fmt 安装到同一前缀，下游通常无需额外手装 fmt。

## License

Apache-2.0，详见 [LICENSE](LICENSE)。
