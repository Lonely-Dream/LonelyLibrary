#ifndef CIRCULAR_QUEUE_H_
#define CIRCULAR_QUEUE_H_

#include <stdint.h>
#include <string.h>

/*
 * Bounded, **overwrite-on-full**, single-producer single-consumer style ring FIFO.
 *
 *  - Single instance per translation-unit configuration: `CQ_MAX_SIZE` and
 *    `CQ_ITEM_TYPE` are macros, so a given build sees one queue type.
 *  - `CircularQueuePush` / `CircularQueuePushByPointer` overwrite the oldest
 *    element when the queue is full (head is advanced). Callers that need
 *    drop-new semantics should check `CircularQueueIsFull` first.
 *  - No heap allocation; storage is part of the struct.
 *  - **Not thread-safe**; protect with external synchronization when shared.
 *
 * Configuration (define BEFORE including this header, or via -D... on the
 * compiler command line):
 *
 *      #define CQ_MAX_SIZE   (1 << 8)    // must be a power of 2
 *      #define CQ_ITEM_TYPE  my_item_t
 *      #include "circular_queue/circular_queue.h"
 */

/* ----------------------------配置信息---------------------------- */
#ifndef CQ_MAX_SIZE
/// @brief 队列最大长度
/// @note 必须是 2 的整数幂，以便于通过位与计算循环索引
#define CQ_MAX_SIZE (1<<10)
#endif

#ifndef CQ_ITEM_TYPE
/// @brief 队列存储的数据类型
#define CQ_ITEM_TYPE int
#endif
/* ----------------------------配置信息---------------------------- */

#if (CQ_MAX_SIZE & (CQ_MAX_SIZE - 1)) != 0
#error "CQ_MAX_SIZE must be a power of 2!"
#endif

#if (CQ_MAX_SIZE < 2)
#error "CQ_MAX_SIZE must be at least 2 (effective capacity is CQ_MAX_SIZE - 1)!"
#endif

struct CircularQueue {
    CQ_ITEM_TYPE data[CQ_MAX_SIZE];
    int head;

    /// @brief 队尾指针
    /// @note 永远指向下一个可以存放的位置
    int tail;
};
typedef struct CircularQueue CircularQueue;


/// @brief 初始化队列
/// @param cq 队列指针
static inline void CircularQueueInit(CircularQueue* cq)
{
    cq->head = 0;
    cq->tail = 0;
}

/// @brief 判断队列是否为空
/// @param cq 队列指针
/// @return 1: 空 0: 非空
static inline int CircularQueueIsEmpty(const CircularQueue* cq)
{
    return cq->head == cq->tail;
}

/// @brief 判断队列是否已满
/// @param cq 队列指针
/// @return 1: 满 0: 未满
static inline int CircularQueueIsFull(const CircularQueue* cq)
{
    return ((cq->tail + 1) & (CQ_MAX_SIZE - 1)) == cq->head;
}

/// @brief 获取队列中的有效元素个数
/// @param cq 队列指针
/// @return 当前队列中的元素个数
/// @note 由于 tail 永远指向下一个可写位置，
///       队列的有效容量为 CQ_MAX_SIZE-1（即 Length 的最大值）
static inline int CircularQueueLength(const CircularQueue* cq)
{
    return (cq->tail - cq->head + CQ_MAX_SIZE) & (CQ_MAX_SIZE - 1);
}

/// @brief 获取队首元素指针
/// @param cq 队列指针
/// @return 队列为空返回空指针
static inline CQ_ITEM_TYPE* CircularQueueHead(CircularQueue* cq)
{
    return CircularQueueIsEmpty(cq) ? NULL : &cq->data[cq->head];
}

/// @brief 获取环形队列中队尾元素的指针(cq->tail 的前一个位置)
/// @param cq 队列指针
/// @return 队列为空返回空指针
static inline CQ_ITEM_TYPE* CircularQueueTail(CircularQueue* cq)
{
    if (CircularQueueIsEmpty(cq)) {
        return NULL;
    }
    if (cq->tail == 0) {
        return cq->data + CQ_MAX_SIZE - 1;
    }
    return cq->data + cq->tail - 1;
}

/// @brief 入队
/// @param cq 循环队列指针
/// @param item 待入队元素指针；为 NULL 时立即返回（不修改队列）
/// @note **覆盖语义**：如果队列已满，会覆盖队首元素，head 向后移动一位。
///       若需要"满时丢弃新元素"，调用方应先 `CircularQueueIsFull` 判断。
static inline void CircularQueuePush(CircularQueue* cq, const CQ_ITEM_TYPE* item)
{
    if (item == NULL) {
        return;
    }
    memcpy(cq->data + cq->tail, item, sizeof(CQ_ITEM_TYPE));
    cq->tail = (cq->tail + 1) & (CQ_MAX_SIZE - 1);
    if (cq->head == cq->tail) {
        cq->head = (cq->head + 1) & (CQ_MAX_SIZE - 1);
    }
}

/// @brief 入队（指针版本，便于原地构造）
/// @param cq 循环队列指针
/// @return 指向新插入位置的指针；调用者负责立即写入有效内容
/// @note **覆盖语义**：如果队列已满，会覆盖队首元素，head 向后移动一位。
/// @warning 调用即消费一个槽位（tail 已前移），无法回滚；若不打算写入，请勿调用。
static inline CQ_ITEM_TYPE* CircularQueuePushByPointer(CircularQueue* cq)
{
    CQ_ITEM_TYPE* p = cq->data + cq->tail;
    cq->tail = (cq->tail + 1) & (CQ_MAX_SIZE - 1);
    if (cq->head == cq->tail) {
        cq->head = (cq->head + 1) & (CQ_MAX_SIZE - 1);
    }
    return p;
}

/// @brief 出队
/// @param cq 循环队列指针
/// @note 队列为空时为安全无操作
static inline void CircularQueuePop(CircularQueue* cq)
{
    if (CircularQueueIsEmpty(cq)) {
        return;
    }
    cq->head = (cq->head + 1) & (CQ_MAX_SIZE - 1);
}

#endif // ! CIRCULAR_QUEUE_H_
