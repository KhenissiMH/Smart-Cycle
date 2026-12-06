#ifndef DELIVERIES_H
#define DELIVERIES_H

#include <stdio.h>
#include <stdbool.h>
#include "common.h"

extern float totalWeightbyType(char* type, Queue Q);
extern void listDeliveries(const char* filePath);
extern void listRegistryDeliveries(const CenterRegistry* registry);
extern FILE* loadFile(const char* filePath);
extern void registerDeliverytoQueue(FILE* inputFile, Queue* Q);
extern void loadDeliveriesStartup(const char* filePath, Queue* batchQueue,
                                  Queue* quarantineQueue, CenterRegistry* registry);
extern bool registerDelivery(CenterRegistry* registry, Queue* batchQueue,
                             Queue* quarantineQueue, Waste newWaste);
extern void saveFile(const Queue* Q, const char* targetFilePath);
extern void saveRegistryToFile(const CenterRegistry* registry, const char* targetFilePath);
extern int getNextAvailableId(const CenterRegistry* registry);

#endif
