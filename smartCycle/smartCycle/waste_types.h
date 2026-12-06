#ifndef WASTE_TYPES_H
#define WASTE_TYPES_H

#include <stdbool.h>

typedef struct WasteTypeInfo {
    const char* name;
    const char* treatment_method;
    float yield_rate; /* Fraction of weight recovered as recycled material (0.0 to 1.0) */
} WasteTypeInfo;

extern void display_types(void);
extern bool is_valid_type(const char* type);
extern float get_type_yield(const char* type);
extern const char* get_treatment_method(const char* type);
extern int get_type_count(void);
extern const char* get_type_name_by_index(int index);

#endif
