#include <stdio.h>
#include <string.h>
#include "waste_types.h"

static const WasteTypeInfo SUPPORTED_TYPES[] = {
    {"plastic",    "Shredding & Extrusion",  0.75f},
    {"metal",      "Smelting & Refining",    0.90f},
    {"glass",      "Crushing & Cullet",      0.85f},
    {"paper",      "Pulping & De-inking",    0.80f},
    {"electronic", "Dismantling & Recovery", 0.65f},
    {"organic",    "Biocomposting",          0.70f}
};

#define NUM_SUPPORTED_TYPES (int)(sizeof(SUPPORTED_TYPES) / sizeof(SUPPORTED_TYPES[0]))

void display_types(void) {
    printf("\n=== SUPPORTED WASTE TYPES (HARDCODED) ===\n");
    printf("%-14s | %-24s | %-10s\n", "Type", "Treatment Process", "Yield Rate");
    printf("--------------------------------------------------------\n");
    for (int i = 0; i < NUM_SUPPORTED_TYPES; i++) {
        printf("%-14s | %-24s | %6.1f%%\n",
               SUPPORTED_TYPES[i].name,
               SUPPORTED_TYPES[i].treatment_method,
               SUPPORTED_TYPES[i].yield_rate * 100.0f);
    }
    printf("--------------------------------------------------------\n");
}

bool is_valid_type(const char* type) {
    if (type == NULL) {
        return false;
    }
    for (int i = 0; i < NUM_SUPPORTED_TYPES; i++) {
        if (strcmp(SUPPORTED_TYPES[i].name, type) == 0) {
            return true;
        }
    }
    return false;
}

float get_type_yield(const char* type) {
    if (type == NULL) {
        return 0.0f;
    }
    for (int i = 0; i < NUM_SUPPORTED_TYPES; i++) {
        if (strcmp(SUPPORTED_TYPES[i].name, type) == 0) {
            return SUPPORTED_TYPES[i].yield_rate;
        }
    }
    return 0.0f;
}

const char* get_treatment_method(const char* type) {
    if (type == NULL) {
        return "Unknown";
    }
    for (int i = 0; i < NUM_SUPPORTED_TYPES; i++) {
        if (strcmp(SUPPORTED_TYPES[i].name, type) == 0) {
            return SUPPORTED_TYPES[i].treatment_method;
        }
    }
    return "Unknown";
}

int get_type_count(void) {
    return NUM_SUPPORTED_TYPES;
}

const char* get_type_name_by_index(int index) {
    if (index < 0 || index >= NUM_SUPPORTED_TYPES) {
        return "plastic";
    }
    return SUPPORTED_TYPES[index].name;
}
