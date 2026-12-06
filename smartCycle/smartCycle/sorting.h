#ifndef SORTING_H
#define SORTING_H

#include "common.h"

typedef enum {
    TOXICITY_SAFE = 0,      /* 0 to 3: direct treatment */
    TOXICITY_MEDIUM = 1,    /* 4 to 7: urgent batch -> decontamination */
    TOXICITY_HAZARDOUS = 2  /* 8 to 10: immediate quarantine */
} ToxicityLevel;

extern ToxicityLevel check_toxicity(Waste w);
extern void quarantine_item(Queue* quarantineQueue, Waste w, CenterRegistry* registry);
extern void sort_item(Waste w, Queue* batchQueue, Queue* quarantineQueue, CenterRegistry* registry);
extern void update_registry_item(CenterRegistry* registry, Waste updated);

#endif
