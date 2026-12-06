#ifndef QUEUE_H
#define QUEUE_H

#include <stdbool.h>
#include "common.h"

extern QueueNode* createQueueNode(Waste waste);
extern Queue* createQueue(void);
extern bool isempty(Queue* Q);
extern void enQueue(Queue* q, Waste data);
extern void enQueueUrgent(Queue* q, Waste data);
extern Waste deQueue(Queue* q);
extern Waste peek_next(Queue* Q);
extern void displayQueue(Queue* Q);
extern TreeNode* makeQueueTree(Queue* Q);
extern int queueSize(const Queue* Q);
extern void freeQueue(Queue* Q);

#endif
