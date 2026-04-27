/* Unit tests for circular_queue.h
 *
 * Style: plain C, hand-rolled assertions, integrated with CTest via the parent
 * CMakeLists.txt. Aligned with log/tests/test_log.c.
 */

/* Pick a small, easy-to-reason-about size for the tests. Must be power of 2. */
#define CQ_MAX_SIZE  (1 << 3)    /* 8 slots, effective capacity = 7 */
#define CQ_ITEM_TYPE int
#include "circular_queue/circular_queue.h"

#include <stdio.h>

#define EXPECT(cond) \
    do { \
        if (!(cond)) { \
            (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            return 1; \
        } \
    } while (0)

#define CAPACITY  ((int)CQ_MAX_SIZE - 1)

static int TestInitState(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);

    EXPECT(CircularQueueIsEmpty(&cq) == 1);
    EXPECT(CircularQueueIsFull(&cq) == 0);
    EXPECT(CircularQueueLength(&cq) == 0);
    EXPECT(CircularQueueHead(&cq) == NULL);
    EXPECT(CircularQueueTail(&cq) == NULL);
    return 0;
}

static int TestPushPopSingle(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);

    int v = 42;
    CircularQueuePush(&cq, &v);

    EXPECT(CircularQueueIsEmpty(&cq) == 0);
    EXPECT(CircularQueueLength(&cq) == 1);
    EXPECT(*CircularQueueHead(&cq) == 42);
    EXPECT(*CircularQueueTail(&cq) == 42);

    CircularQueuePop(&cq);
    EXPECT(CircularQueueIsEmpty(&cq) == 1);
    EXPECT(CircularQueueLength(&cq) == 0);
    return 0;
}

static int TestFillToCapacity(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);

    for (int i = 0; i < CAPACITY; ++i) {
        CircularQueuePush(&cq, &i);
    }
    EXPECT(CircularQueueIsFull(&cq) == 1);
    EXPECT(CircularQueueLength(&cq) == CAPACITY);
    EXPECT(*CircularQueueHead(&cq) == 0);
    EXPECT(*CircularQueueTail(&cq) == CAPACITY - 1);
    return 0;
}

static int TestOverwriteOnFull(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);

    /* Push 0..CAPACITY-1 -> queue is now full with [0,1,..,CAPACITY-1]. */
    for (int i = 0; i < CAPACITY; ++i) {
        CircularQueuePush(&cq, &i);
    }

    /* One more push: oldest (0) should be evicted, new value appended. */
    int x = 99;
    CircularQueuePush(&cq, &x);
    EXPECT(CircularQueueLength(&cq) == CAPACITY);
    EXPECT(CircularQueueIsFull(&cq) == 1);
    EXPECT(*CircularQueueHead(&cq) == 1);
    EXPECT(*CircularQueueTail(&cq) == 99);

    /* Drain and check FIFO order is [1,2,..,CAPACITY-1, 99]. */
    int expected[CAPACITY];
    for (int i = 0; i < CAPACITY - 1; ++i) {
        expected[i] = i + 1;
    }
    expected[CAPACITY - 1] = 99;

    for (int i = 0; i < CAPACITY; ++i) {
        EXPECT(*CircularQueueHead(&cq) == expected[i]);
        CircularQueuePop(&cq);
    }
    EXPECT(CircularQueueIsEmpty(&cq) == 1);
    return 0;
}

static int TestTailWrapsToZero(void)
{
    /* Drive tail to 0 by pushing CQ_MAX_SIZE items into a freshly-init queue.
     * After CQ_MAX_SIZE pushes, tail = CQ_MAX_SIZE & mask = 0, with overwrite
     * having advanced head to 1. CircularQueueTail must therefore return the
     * element at index CQ_MAX_SIZE-1, not data[-1]. */
    CircularQueue cq;
    CircularQueueInit(&cq);

    for (int i = 0; i < (int)CQ_MAX_SIZE; ++i) {
        CircularQueuePush(&cq, &i);
    }
    EXPECT(cq.tail == 0);
    EXPECT(*CircularQueueTail(&cq) == (int)CQ_MAX_SIZE - 1);
    return 0;
}

static int TestPopOnEmptyIsSafe(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);

    /* Should be a no-op; touching head/tail is undefined-behavior-free. */
    CircularQueuePop(&cq);
    CircularQueuePop(&cq);
    EXPECT(CircularQueueIsEmpty(&cq) == 1);
    EXPECT(cq.head == 0);
    EXPECT(cq.tail == 0);
    return 0;
}

static int TestPushNullIsNoop(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);

    CircularQueuePush(&cq, NULL);
    EXPECT(CircularQueueIsEmpty(&cq) == 1);
    EXPECT(CircularQueueLength(&cq) == 0);
    return 0;
}

static int TestPushByPointer(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);

    int* slot = CircularQueuePushByPointer(&cq);
    EXPECT(slot != NULL);
    *slot = 1234;

    EXPECT(CircularQueueLength(&cq) == 1);
    EXPECT(*CircularQueueHead(&cq) == 1234);
    EXPECT(*CircularQueueTail(&cq) == 1234);
    return 0;
}

static int TestLengthAcrossWrap(void)
{
    /* Drive the queue into a state where head > tail (the indices wrap),
     * exercising the (tail - head + CQ_MAX_SIZE) & mask branch of Length(). */
    CircularQueue cq;
    CircularQueueInit(&cq);

    /* CQ_MAX_SIZE = 8, capacity = 7. Push 8 ints -> overwrite once.
     * After 8 pushes: tail = 0, head = 1 (overwrite advanced it once). */
    for (int i = 0; i < (int)CQ_MAX_SIZE; ++i) {
        CircularQueuePush(&cq, &i);
    }
    EXPECT(cq.tail == 0);
    EXPECT(cq.head == 1);
    EXPECT(CircularQueueLength(&cq) == CAPACITY);

    /* Pop 3 -> head = 4, tail = 0. Now head > tail. */
    CircularQueuePop(&cq);
    CircularQueuePop(&cq);
    CircularQueuePop(&cq);
    EXPECT(cq.head == 4);
    EXPECT(cq.tail == 0);
    EXPECT(CircularQueueLength(&cq) == 4);

    /* Push 2 more -> head = 4, tail = 2. Still head > tail; expect Length=6. */
    int v1 = 100, v2 = 200;
    CircularQueuePush(&cq, &v1);
    CircularQueuePush(&cq, &v2);
    EXPECT(cq.head == 4);
    EXPECT(cq.tail == 2);
    EXPECT(CircularQueueLength(&cq) == 6);
    EXPECT(*CircularQueueTail(&cq) == 200);
    return 0;
}

static int TestLongFifoOrdering(void){
    /* Repeatedly push then pop chunks; verify FIFO order across many wraps
     * without ever filling the queue (so no overwrite happens). */
    CircularQueue cq;
    CircularQueueInit(&cq);

    int next_to_push = 0;
    int next_to_pop = 0;
    const int chunk = 4;          /* < CAPACITY */
    const int rounds = 100;

    for (int r = 0; r < rounds; ++r) {
        for (int i = 0; i < chunk; ++i) {
            CircularQueuePush(&cq, &next_to_push);
            ++next_to_push;
        }
        for (int i = 0; i < chunk; ++i) {
            int* p = CircularQueueHead(&cq);
            EXPECT(p != NULL);
            EXPECT(*p == next_to_pop);
            CircularQueuePop(&cq);
            ++next_to_pop;
        }
    }
    EXPECT(CircularQueueIsEmpty(&cq) == 1);
    EXPECT(next_to_push == rounds * chunk);
    EXPECT(next_to_pop == rounds * chunk);
    return 0;
}

int main(void)
{
    if (TestInitState())          return 1;
    if (TestPushPopSingle())      return 1;
    if (TestFillToCapacity())     return 1;
    if (TestOverwriteOnFull())    return 1;
    if (TestTailWrapsToZero())    return 1;
    if (TestPopOnEmptyIsSafe())   return 1;
    if (TestPushNullIsNoop())     return 1;
    if (TestPushByPointer())      return 1;
    if (TestLengthAcrossWrap())   return 1;
    if (TestLongFifoOrdering())   return 1;
    return 0;
}
