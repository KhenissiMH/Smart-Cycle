#ifndef DECONTAMINATION_H
#define DECONTAMINATION_H

#include <stdbool.h>
#include "common.h"

extern void decontaminate(Queue* decontamQueue, Waste w, CenterRegistry* registry);
extern bool reevaluate(Waste* w);
extern void send_back_to_queue(Queue* batchQueue, Waste w, CenterRegistry* registry);
extern void process_decontamination_step(Queue* decontamQueue, Queue* batchQueue,Queue* quarantineQueue, CenterRegistry* registry);

#endif
