#include <stdio.h>
#include <string.h>
#include "stations.h"
#include "waste_types.h"
#include "sorting.h"

void init_stations(Station stations[], int count) {
    const struct {
        const char* name;
        const char* type;
        float cap;
    } defaults[MAX_STATIONS] = {
        {"Station-A (Shredder)",   "plastic",    150.0f},
        {"Station-B (Smelter)",    "metal",      250.0f},
        {"Station-C (Crusher)",    "glass",      200.0f},
        {"Station-D (Pulper)",     "paper",      180.0f},
        {"Station-E (Dismantler)", "electronic", 100.0f},
        {"Station-F (Composter)",  "organic",    220.0f}
    };

    for (int i = 0; i < count && i < MAX_STATIONS; i++) {
        stations[i].id = i + 1;
        strncpy(stations[i].name, defaults[i].name, sizeof(stations[i].name) - 1);
        stations[i].name[sizeof(stations[i].name) - 1] = '\0';
        strncpy(stations[i].supported_type, defaults[i].type, sizeof(stations[i].supported_type) - 1);
        stations[i].supported_type[sizeof(stations[i].supported_type) - 1] = '\0';
        strncpy(stations[i].process_name, get_treatment_method(defaults[i].type), sizeof(stations[i].process_name) - 1);
        stations[i].process_name[sizeof(stations[i].process_name) - 1] = '\0';
        stations[i].max_capacity_kg = defaults[i].cap;
        stations[i].is_occupied = false;
        stations[i].current_waste_id = 0;
        stations[i].ticks_remaining = 0;
        stations[i].total_processed_kg = 0.0f;
    }
}

int assign_station(Station stations[], int count, Waste w, CenterRegistry* registry) {
    for (int i = 0; i < count; i++) {
        if (!stations[i].is_occupied &&
            strcmp(stations[i].supported_type, w.type) == 0 &&
            w.weight <= stations[i].max_capacity_kg) {

            stations[i].is_occupied = true;
            stations[i].current_waste_id = w.id;
            stations[i].ticks_remaining = (w.weight > 50.0f) ? 2 : 1;

            strcpy(w.status, "processing");
            update_registry_item(registry, w);

            printf("  [STATION ASSIGNED] Waste #%d (%.2f kg %s) -> %s [%s, %d tick(s)]\n",
                   w.id, w.weight, w.type, stations[i].name,
                   stations[i].process_name, stations[i].ticks_remaining);
            return stations[i].id;
        }
    }
    return -1; /* No matching free station available right now */
}

void release_station(Station* st, CenterRegistry* registry) {
    if (st == NULL || !st->is_occupied) {
        return;
    }

    int wid = st->current_waste_id;
    float weight = 0.0f;
    char type[30] = "";

    if (registry != NULL) {
        for (int i = 0; i < registry->count; i++) {
            if (registry->items[i].id == wid) {
                weight = registry->items[i].weight;
                strcpy(type, registry->items[i].type);
                strcpy(registry->items[i].status, "treated");
                break;
            }
        }
    }

    float yield = get_type_yield(type);
    float recycled = weight * yield;
    float residue = weight - recycled;

    if (registry != NULL) {
        registry->total_recycled_kg += recycled;
        registry->total_residue_kg += residue;
    }

    st->total_processed_kg += weight;
    st->is_occupied = false;
    st->current_waste_id = 0;
    st->ticks_remaining = 0;

    printf("  [TREATED & RELEASED] %s finished Waste #%d (%s): %.2f kg recycled, %.2f kg residue.\n",
           st->name, wid, type, recycled, residue);
}

void display_stations(const Station stations[], int count) {
    printf("\n=== TREATMENT STATIONS ===\n");
    printf("%-3s | %-23s | %-10s | %-8s | %-10s | %-12s\n",
           "ID", "Station Name", "Type", "Max Cap", "Status", "Active Waste");
    printf("--------------------------------------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        char active_buf[20];
        if (stations[i].is_occupied) {
            snprintf(active_buf, sizeof(active_buf), "#%d (%dt)",
                     stations[i].current_waste_id, stations[i].ticks_remaining);
        } else {
            snprintf(active_buf, sizeof(active_buf), "-");
        }
        printf("%-3d | %-23s | %-10s | %6.1fkg | %-10s | %-12s\n",
               stations[i].id,
               stations[i].name,
               stations[i].supported_type,
               stations[i].max_capacity_kg,
               stations[i].is_occupied ? "BUSY" : "FREE",
               active_buf);
    }
    printf("--------------------------------------------------------------------------------\n");
}

void update_stations(Station stations[], int count, CenterRegistry* registry) {
    for (int i = 0; i < count; i++) {
        if (stations[i].is_occupied) {
            stations[i].ticks_remaining--;
            if (stations[i].ticks_remaining <= 0) {
                release_station(&stations[i], registry);
            }
        }
    }
}
