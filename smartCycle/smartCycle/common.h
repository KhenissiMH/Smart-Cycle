#ifndef COMMON_H
#define COMMON_H

#include <stdbool.h>

#define QUARANTINE_THRESHOLD 8
#define DECONTAM_THRESHOLD 4
#define MAX_STATIONS 6
#define MAX_DELIVERIES 500
#define MAX_STORAGE_KG 1000.0f
#define MAX_QUARANTINE_KG 250.0f

typedef struct Waste {
    int id;
    float weight;
    char type[30];
    int toxic_score;
    char status[20]; /* "waiting", "decontaminating", "processing", "quarantined", "treated" */
} Waste;

typedef struct TreeNode {
    Waste data;
    struct TreeNode* left;
    struct TreeNode* right;
} TreeNode;

typedef struct QueueNode {
    Waste val;
    struct QueueNode* suiv;
} QueueNode;

typedef struct Queue {
    QueueNode* front;
    QueueNode* rear;
} Queue;

typedef struct Station {
    int id;
    char name[40];
    char supported_type[30];
    char process_name[30];
    float max_capacity_kg;
    bool is_occupied;
    int current_waste_id;
    int ticks_remaining;
    float total_processed_kg;
} Station;

typedef struct CenterRegistry {
    Waste items[MAX_DELIVERIES];
    int count;
    float total_recycled_kg;
    float total_residue_kg;
} CenterRegistry;

typedef struct StorageState {
    float raw_waiting_kg;
    float quarantine_kg;
    float recycled_stock_kg;
    float residue_stock_kg;
} StorageState;

static const Waste NULLWASTE = {0, -1.0f, "NOT DEFINED", -1, "NO STATUS"};

#endif
