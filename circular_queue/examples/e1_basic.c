/* Minimal usage example for the circular_queue single-header module. */
#define CQ_MAX_SIZE  (1 << 3)    /* must be power of 2; effective capacity = 7 */
#define CQ_ITEM_TYPE int
#include "circular_queue/circular_queue.h"

#include <stdio.h>

static void dump(const char* tag, CircularQueue* cq)
{
    printf("[%s] length=%d empty=%d full=%d\n",
           tag,
           CircularQueueLength(cq),
           CircularQueueIsEmpty(cq),
           CircularQueueIsFull(cq));
}

int main(void)
{
    CircularQueue cq;
    CircularQueueInit(&cq);
    dump("init", &cq);

    /* Push values 1..5 */
    for (int i = 1; i <= 5; ++i) {
        CircularQueuePush(&cq, &i);
    }
    dump("push 1..5", &cq);

    /* Drain via Head/Pop */
    while (!CircularQueueIsEmpty(&cq)) {
        int* p = CircularQueueHead(&cq);
        printf("  pop -> %d\n", *p);
        CircularQueuePop(&cq);
    }
    dump("drained", &cq);

    /* Demonstrate overwrite-on-full: push 1..10 into a queue whose effective
     * capacity is 7 -> the oldest values (1..3) are overwritten. */
    for (int i = 1; i <= 10; ++i) {
        CircularQueuePush(&cq, &i);
    }
    dump("push 1..10 (overwrite)", &cq);

    while (!CircularQueueIsEmpty(&cq)) {
        int* p = CircularQueueHead(&cq);
        printf("  remaining -> %d\n", *p);
        CircularQueuePop(&cq);
    }
    return 0;
}
