#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "queue.h"
#include "search.h"

QueueNode* createQueueNode(Waste waste) {
    QueueNode* n = (QueueNode*)malloc(sizeof(QueueNode));
    if (n == NULL) {
        return NULL;
    }
    n->val = waste;
    n->suiv = NULL;
    return n;
}

Queue* createQueue(void) {
    Queue* q = (Queue*)malloc(sizeof(Queue));
    if (q == NULL) {
        return NULL;
    }
    q->front = NULL;
    q->rear = NULL;
    return q;
}

bool isempty(Queue* Q) {
    return (Q == NULL || Q->front == NULL);
}

void enQueue(Queue* q, Waste data) {
    if (q == NULL) {
        return;
    }
    QueueNode* n = createQueueNode(data);
    if (n == NULL) {
        return;
    }
    if (q->rear == NULL) {
        q->rear = n;
        q->front = n;
        return;
    }
    q->rear->suiv = n;
    q->rear = n;
}

/* Inserts urgent items (toxic_score >= DECONTAM_THRESHOLD) ahead of standard FIFO items
   while preserving relative FIFO order among urgent items themselves. */
void enQueueUrgent(Queue* q, Waste data) {
    if (q == NULL) {
        return;
    }
    if (isempty(q) || q->front->val.toxic_score < DECONTAM_THRESHOLD) {
        QueueNode* n = createQueueNode(data);
        if (n == NULL) {
            return;
        }
        n->suiv = q->front;
        q->front = n;
        if (q->rear == NULL) {
            q->rear = n;
        }
        return;
    }

    QueueNode* curr = q->front;
    while (curr->suiv != NULL && curr->suiv->val.toxic_score >= DECONTAM_THRESHOLD) {
        curr = curr->suiv;
    }

    QueueNode* n = createQueueNode(data);
    if (n == NULL) {
        return;
    }
    n->suiv = curr->suiv;
    curr->suiv = n;
    if (n->suiv == NULL) {
        q->rear = n;
    }
}

Waste deQueue(Queue* q) {
    if (isempty(q)) {
        return NULLWASTE;
    }
    QueueNode* temp = q->front;
    q->front = q->front->suiv;

    if (q->front == NULL) {
        q->rear = NULL;
    }

    Waste waste = temp->val;
    free(temp);
    return waste;
}

/* Fixed: returns front->val (the next item to be dequeued), not rear->val */
Waste peek_next(Queue* Q) {
    if (isempty(Q)) {
        return NULLWASTE;
    }
    return Q->front->val;
}

void displayQueue(Queue* Q) {
    if (isempty(Q)) {
        printf("  [Empty]\n");
        return;
    }
    QueueNode* temp = Q->front;
    while (temp != NULL) {
        const char* tag = (temp->val.toxic_score >= DECONTAM_THRESHOLD &&
                           temp->val.toxic_score < QUARANTINE_THRESHOLD)
                          ? " [URGENT]" : "";
        printf("  ID: %-3d | Weight: %6.2f kg | Type: %-10s | Toxic: %2d/10 | Status: %-15s%s\n",
               temp->val.id, temp->val.weight, temp->val.type,
               temp->val.toxic_score, temp->val.status, tag);
        temp = temp->suiv;
    }
}

TreeNode* makeQueueTree(Queue* Q) {
    if (Q == NULL) {
        return NULL;
    }
    return transformQueueToTree(Q->front);
}

int queueSize(const Queue* Q) {
    if (Q == NULL) {
        return 0;
    }
    int count = 0;
    QueueNode* curr = Q->front;
    while (curr != NULL) {
        count++;
        curr = curr->suiv;
    }
    return count;
}

void freeQueue(Queue* Q) {
    if (Q == NULL) {
        return;
    }
    while (!isempty(Q)) {
        deQueue(Q);
    }
    free(Q);
}
