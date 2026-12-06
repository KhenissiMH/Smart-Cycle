#include <stdio.h>
#include <string.h>
#include "sorting.h"
#include "queue.h"

void update_registry_item(CenterRegistry* registry, Waste updated) {
    if (registry == NULL) {
        return;
    }
    for (int i = 0; i < registry->count; i++) {
        if (registry->items[i].id == updated.id) {
            registry->items[i] = updated;
            return;
        }
    }
    if (registry->count < MAX_DELIVERIES) {
        registry->items[registry->count++] = updated;
    }
}

ToxicityLevel check_toxicity(Waste w) {
    if (w.toxic_score >= QUARANTINE_THRESHOLD) {
        return TOXICITY_HAZARDOUS;
    } else if (w.toxic_score >= DECONTAM_THRESHOLD) {
        return TOXICITY_MEDIUM;
    }
    return TOXICITY_SAFE;
}

void quarantine_item(Queue* quarantineQueue, Waste w, CenterRegistry* registry) {
    strcpy(w.status, "quarantined");
    update_registry_item(registry, w);
    if (quarantineQueue != NULL) {
        enQueue(quarantineQueue, w);
    }
    printf("  [SORT -> QUARANTINE] Waste #%d (%s, %.2f kg, score %d) isolated for hazardous handling.\n",
           w.id, w.type, w.weight, w.toxic_score);
}

void sort_item(Waste w, Queue* batchQueue, Queue* quarantineQueue, CenterRegistry* registry) {
    ToxicityLevel level = check_toxicity(w);

    if (level == TOXICITY_HAZARDOUS) {
        quarantine_item(quarantineQueue, w, registry);
    } else if (level == TOXICITY_MEDIUM) {
        strcpy(w.status, "waiting");
        update_registry_item(registry, w);
        if (batchQueue != NULL) {
            enQueueUrgent(batchQueue, w);
        }
        printf("  [SORT -> URGENT BATCH] Waste #%d (%s, %.2f kg, score %d) queued with priority for decontamination.\n",
               w.id, w.type, w.weight, w.toxic_score);
    } else {
        strcpy(w.status, "waiting");
        update_registry_item(registry, w);
        if (batchQueue != NULL) {
            enQueue(batchQueue, w);
        }
        printf("  [SORT -> FIFO BATCH] Waste #%d (%s, %.2f kg, score %d) added to standard treatment queue.\n",
               w.id, w.type, w.weight, w.toxic_score);
    }
}
