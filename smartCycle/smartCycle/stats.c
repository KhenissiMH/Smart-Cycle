#include <stdio.h>
#include <string.h>
#include "stats.h"
#include "waste_types.h"

void weight_per_type(const CenterRegistry* registry) {
    if (registry == NULL) {
        return;
    }
    int numTypes = get_type_count();
    printf("\n--- Weight Breakdown by Waste Type ---\n");
    for (int t = 0; t < numTypes; t++) {
        const char* typeName = get_type_name_by_index(t);
        float totalW = 0.0f;
        int count = 0;
        for (int i = 0; i < registry->count; i++) {
            if (strcmp(registry->items[i].type, typeName) == 0) {
                totalW += registry->items[i].weight;
                count++;
            }
        }
        printf("  %-12s : %8.2f kg (%d items)\n", typeName, totalW, count);
    }
}

float recycled_percent(const CenterRegistry* registry) {
    if (registry == NULL || registry->count == 0) {
        return 0.0f;
    }
    float totalWeight = 0.0f;
    for (int i = 0; i < registry->count; i++) {
        totalWeight += registry->items[i].weight;
    }
    if (totalWeight <= 0.0f) {
        return 0.0f;
    }
    return (registry->total_recycled_kg / totalWeight) * 100.0f;
}

void toxic_count(const CenterRegistry* registry) {
    if (registry == NULL) {
        return;
    }
    int safe = 0, medium = 0, hazardous = 0;
    for (int i = 0; i < registry->count; i++) {
        int s = registry->items[i].toxic_score;
        if (s >= QUARANTINE_THRESHOLD) {
            hazardous++;
        } else if (s >= DECONTAM_THRESHOLD) {
            medium++;
        } else {
            safe++;
        }
    }
    printf("\n--- Toxicity Classification Counts ---\n");
    printf("  Safe (0-3)      : %d\n", safe);
    printf("  Medium (4-7)    : %d\n", medium);
    printf("  Hazardous (8-10): %d\n", hazardous);
}

void display_statistics(const CenterRegistry* registry) {
    if (registry == NULL) {
        return;
    }
    float totalWeight = 0.0f;
    int waiting = 0, treated = 0, quarantined = 0, active = 0;

    for (int i = 0; i < registry->count; i++) {
        totalWeight += registry->items[i].weight;
        if (strcmp(registry->items[i].status, "treated") == 0) {
            treated++;
        } else if (strcmp(registry->items[i].status, "quarantined") == 0) {
            quarantined++;
        } else if (strcmp(registry->items[i].status, "waiting") == 0) {
            waiting++;
        } else {
            active++;
        }
    }

    printf("\n==============================================\n");
    printf("       SMART RECYCLING CENTER STATISTICS      \n");
    printf("==============================================\n");
    printf("Total Deliveries   : %d (%.2f kg total)\n", registry->count, totalWeight);
    printf("Status Breakdown   : %d Treated | %d Waiting | %d In-Process | %d Quarantined\n",
           treated, waiting, active, quarantined);
    printf("Recycled Output    : %.2f kg (%.1f%% of total incoming weight)\n",
           registry->total_recycled_kg, recycled_percent(registry));
    printf("Treatment Residue  : %.2f kg\n", registry->total_residue_kg);

    weight_per_type(registry);
    toxic_count(registry);
    printf("==============================================\n");
}
