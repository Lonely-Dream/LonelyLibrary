# circular_queue

仅适用于 C 语言的单头文件**有界覆盖式环形 FIFO**。

## 特性

- 单头文件，纯 C99，零运行时依赖
- 固定容量、无堆分配；存储嵌入在 `CircularQueue` 结构体内
- 有效容量为 `CQ_MAX_SIZE - 1`（`tail` 始终指向下一个可写位置）
- `Push` 覆盖语义：队列满时自动覆盖最旧元素，避免阻塞；如需"满时丢弃新元素"，调用方在 `Push` 前先用 `IsFull` 判断
- 全部 API 为 `static inline`，可被编译器内联

> 注意：本模块不提供线程安全保护，多线程访问需自行加锁；元素类型 `CQ_ITEM_TYPE` 是按值 `memcpy` 传递的 POD。
>
> `CircularQueue` 对象按 `CQ_MAX_SIZE * sizeof(CQ_ITEM_TYPE) + 8` 字节占用存储；默认配置下约 4 KB，大容量时建议使用 `static` 或堆分配，避免栈帧爆炸。
>
> 多个翻译单元（TU）同时 `#include` 本头文件时，必须保证 `CQ_MAX_SIZE` / `CQ_ITEM_TYPE` 在每个 TU 完全一致，否则会触发 ODR 风险。

## 项目结构

```
├── CMakeLists.txt
├── cmake/
│   └── circular_queueConfig.cmake.in
├── include/
│   └── circular_queue/
│       └── circular_queue.h        # 单头实现
├── examples/
│   ├── CMakeLists.txt
│   └── e1_basic.c
└── tests/
    ├── CMakeLists.txt
    └── test_circular_queue.c
```

## 配置宏

在 `#include` 之前定义，或通过 `target_compile_definitions(... PRIVATE CQ_MAX_SIZE=... CQ_ITEM_TYPE=...)` 注入：

| 宏 | 默认值 | 说明 |
|----|--------|------|
| `CQ_MAX_SIZE` | `(1<<10)` | 环形缓冲槽位数，**必须是 2 的整数幂**；有效容量为该值减 1 |
| `CQ_ITEM_TYPE` | `int` | 队列元素类型，需为可 `memcpy` 复制的 POD |

```c
#define CQ_MAX_SIZE  (1 << 8)
#define CQ_ITEM_TYPE my_item_t
#include "circular_queue/circular_queue.h"
```

## 最小用例

```c
#include "circular_queue/circular_queue.h"

CircularQueue cq;
CircularQueueInit(&cq);

int v = 42;
CircularQueuePush(&cq, &v);

while (!CircularQueueIsEmpty(&cq)) {
    int* p = CircularQueueHead(&cq);
    /* use *p ... */
    CircularQueuePop(&cq);
}
```

## API 速览

| 函数 | 作用 |
|------|------|
| `CircularQueueInit(cq)` | 初始化（清零 head / tail） |
| `CircularQueueIsEmpty(cq)` | 是否为空（1/0） |
| `CircularQueueIsFull(cq)` | 是否为满（1/0） |
| `CircularQueueLength(cq)` | 当前元素个数 |
| `CircularQueueHead(cq)` | 队首元素指针；空队列返回 `NULL` |
| `CircularQueueTail(cq)` | 队尾元素指针；空队列返回 `NULL` |
| `CircularQueuePush(cq, item)` | 入队；`item==NULL` 时无操作；满时覆盖最旧元素 |
| `CircularQueuePushByPointer(cq)` | 入队并返回新槽指针，便于原地构造；**调用即消费一个槽位**，满时覆盖最旧元素 |
| `CircularQueuePop(cq)` | 出队；空队列时无操作 |

## 构建与测试

```bash
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

构建选项：

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `BUILD_EXAMPLES` | `ON` | 构建示例 |
| `BUILD_TESTS` | `OFF` | 构建并注册单元测试 |

## 在其他项目中集成

CMake 链接目标：`circular_queue::circular_queue`（`INTERFACE` 库，仅传递头文件搜索路径）。

### 方式一：FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    circular_queue
    GIT_REPOSITORY https://github.com/Lonely-Dream/LonelyLibrary.git
    GIT_TAG        v1.0.0
    SOURCE_SUBDIR  circular_queue
)
FetchContent_MakeAvailable(circular_queue)

target_link_libraries(my_app PRIVATE circular_queue::circular_queue)
```

### 方式二：add_subdirectory（git submodule）

```cmake
add_subdirectory(third_party/LonelyLibrary/circular_queue)
target_link_libraries(my_app PRIVATE circular_queue::circular_queue)
```

### 方式三：find_package（系统安装）

```bash
cmake -S /path/to/circular_queue -B /path/to/circular_queue/build
cmake --build /path/to/circular_queue/build --target install
```

```cmake
find_package(circular_queue 1.0 REQUIRED)
target_link_libraries(my_app PRIVATE circular_queue::circular_queue)
```

## 自定义容量与元素类型

由于本库是 `INTERFACE` 库，配置宏需通过 `target_compile_definitions` 注入到**使用者**目标上：

```cmake
target_link_libraries(my_app PRIVATE circular_queue::circular_queue)
target_compile_definitions(my_app PRIVATE
    CQ_MAX_SIZE=64           # 必须是 2 的整数幂
    CQ_ITEM_TYPE=my_item_t   # 需为可 memcpy 的 POD
)
```

> 同一构建中所有引用本头文件的源文件都必须使用相同的 `CQ_MAX_SIZE` / `CQ_ITEM_TYPE`，否则 `struct CircularQueue` 的尺寸/布局会因 TU 而异，违反 ODR。

## License

Apache-2.0
