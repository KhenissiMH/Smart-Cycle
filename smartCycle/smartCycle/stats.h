#ifndef STATS_H
#define STATS_H

#include "common.h"

extern void weight_per_type(const CenterRegistry* registry);
extern float recycled_percent(const CenterRegistry* registry);
extern void toxic_count(const CenterRegistry* registry);
extern void display_statistics(const CenterRegistry* registry);

#endif
