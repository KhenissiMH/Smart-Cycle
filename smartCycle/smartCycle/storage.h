#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include "common.h"

extern float check_capacity(float current_kg, float max_kg);
extern void update_stock(StorageState* storage, const CenterRegistry* registry);
extern void alert_full(const StorageState* storage);

#endif
