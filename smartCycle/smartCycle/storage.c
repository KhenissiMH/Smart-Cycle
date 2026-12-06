#include <stdio.h>
#include <string.h>
#include "storage.h"

float check_capacity(float current_kg, float max_kg) {
    if (max_kg <= 0.0f) {
        return 100.0f;
    }
    return (current_kg / max_kg) * 100.0f;
}

void update_stock(StorageState* storage, const CenterRegistry* registry) {
    if (storage == NULL || registry == NULL) {
        return;
    }
    storage->raw_waiting_kg = 0.0f;
    storage->quarantine_kg = 0.0f;

    for (int i = 0; i < registry->count; i++) {
        if (strcmp(registry->items[i].status, "quarantined") == 0) {
            storage->quarantine_kg += registry->items[i].weight;
        } else if (strcmp(registry->items[i].status, "treated") != 0) {
            storage->raw_waiting_kg += registry->items[i].weight;
        }
    }
    storage->recycled_stock_kg = registry->total_recycled_kg;
    storage->residue_stock_kg = registry->total_residue_kg;
}

void alert_full(const StorageState* storage) {
    if (storage == NULL) {
        return;
    }
    float rawPct = check_capacity(storage->raw_waiting_kg, MAX_STORAGE_KG);
    float quarPct = check_capacity(storage->quarantine_kg, MAX_QUARANTINE_KG);

    printf("\n--- Storage Capacity Monitor ---\n");
    printf("  Buffer Storage    : %.2f / %.2f kg (%.1f%%)\n",
           storage->raw_waiting_kg, MAX_STORAGE_KG, rawPct);
    printf("  Quarantine Vault  : %.2f / %.2f kg (%.1f%%)\n",
           storage->quarantine_kg, MAX_QUARANTINE_KG, quarPct);
    printf("  Valorised Stock   : %.2f kg | Residue Stock: %.2f kg\n",
           storage->recycled_stock_kg, storage->residue_stock_kg);

    if (rawPct >= 100.0f) {
        printf("  [CRITICAL ALERT] Buffer storage is FULL! Pause incoming deliveries.\n");
    } else if (rawPct >= 80.0f) {
        printf("  [WARNING] Buffer storage : %f above 80%% capacity.\n",rawPct);
    }

    if (quarPct >= 100.0f) {
        printf("  [CRITICAL ALERT] Hazardous quarantine vault is FULL! Dispatch hazmat team.\n");
    } else if (quarPct >= 80.0f) {
        printf("  [WARNING] Quarantine vault : %f above 80%% capacity.\n",quarPct);
    }
}
