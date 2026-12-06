#ifndef STATIONS_H
#define STATIONS_H

#include <stdbool.h>
#include "common.h"

extern void init_stations(Station stations[], int count);
extern int assign_station(Station stations[], int count, Waste w, CenterRegistry* registry);
extern void release_station(Station* st, CenterRegistry* registry);
extern void display_stations(const Station stations[], int count);
extern void update_stations(Station stations[], int count, CenterRegistry* registry);

#endif
