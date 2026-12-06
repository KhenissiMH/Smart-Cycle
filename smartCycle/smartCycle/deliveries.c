#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "deliveries.h"
#include "queue.h"
#include "waste_types.h"
#include "sorting.h"

#define BUFFERSIZE 256

static bool isIdDuplicate(const CenterRegistry* registry, int id) {
    if (registry == NULL) {
        return false;
    }
    for (int i = 0; i < registry->count; i++) {
        if (registry->items[i].id == id) {
            return true;
        }
    }
    return false;
}

static bool isValidStatus(const char* status) {
    return (strcmp(status, "waiting") == 0 ||
            strcmp(status, "quarantined") == 0 ||
            strcmp(status, "treated") == 0 ||
            strcmp(status, "decontaminating") == 0 ||
            strcmp(status, "processing") == 0);
}

static void trimNewline(char* str) {
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r' || str[len - 1] == ' ')) {
        str[--len] = '\0';
    }
}

float totalWeightbyType(char* type, Queue Q) {
    float total = 0.0f;
    QueueNode* current = Q.front;
    while (current != NULL) {
        if (strcmp(current->val.type, type) == 0) {
            total += current->val.weight;
        }
        current = current->suiv;
    }
    return total;
}

void listDeliveries(const char* filePath) {
    FILE* inputdeliveries = fopen(filePath, "r");
    char buf[BUFFERSIZE];

    if (inputdeliveries != NULL) {
        printf("\n=== FILE CONTENTS (%s) ===\n", filePath);
        while (fgets(buf, BUFFERSIZE, inputdeliveries)) {
            printf("  %s", buf);
        }
        printf("\n");
        fclose(inputdeliveries);
    } else {
        fprintf(stderr, "Unable to open file: %s\n", filePath);
    }
}

void listRegistryDeliveries(const CenterRegistry* registry) {
    if (registry == NULL || registry->count == 0) {
        printf("\n  No deliveries registered in the center.\n");
        return;
    }
    printf("\n=== ALL CENTER DELIVERIES (%d records) ===\n", registry->count);
    printf("%-4s | %-10s | %-12s | %-7s | %-15s\n",
           "ID", "Weight(kg)", "Type", "Toxic", "Status");
    printf("-----------------------------------------------------------\n");
    for (int i = 0; i < registry->count; i++) {
        printf("%-4d | %10.2f | %-12s | %4d/10 | %-15s\n",
               registry->items[i].id,
               registry->items[i].weight,
               registry->items[i].type,
               registry->items[i].toxic_score,
               registry->items[i].status);
    }
    printf("-----------------------------------------------------------\n");
}

FILE* loadFile(const char* filePath) {
    FILE* inputdeliveries = fopen(filePath, "r");
    if (inputdeliveries != NULL) {
        return inputdeliveries;
    }
    fprintf(stderr, "Unable to open file: %s\n", filePath);
    return NULL;
}

/* Updated to parse semicolon-delimited lines and skip invalid records */
void registerDeliverytoQueue(FILE* inputFile, Queue* Q) {
    if (inputFile == NULL || Q == NULL) {
        printf("Unable to parse file to queue\n");
        return;
    }

    char line[BUFFERSIZE] = {0};
    Waste temp;
    int lineNum = 0;

    while (fgets(line, BUFFERSIZE, inputFile)) {
        lineNum++;
        trimNewline(line);
        if (line[0] == '\0') {
            continue;
        }

        int parsed = sscanf(line, "%d;%f;%29[^;];%d;%19s",
                            &temp.id, &temp.weight, temp.type,
                            &temp.toxic_score, temp.status);

        if (parsed != 5) {
            printf("Line %d ignored: malformed format (expected id;weight;type;toxic_score;status)\n", lineNum);
            continue;
        }
        if (temp.id <= 0) {
            printf("Line %d ignored: invalid id (%d)\n", lineNum, temp.id);
            continue;
        }
        if (temp.weight <= 0.0f) {
            printf("Line %d ignored: invalid weight (%.2f)\n", lineNum, temp.weight);
            continue;
        }
        if (!is_valid_type(temp.type)) {
            printf("Line %d ignored: unknown waste type '%s'\n", lineNum, temp.type);
            continue;
        }
        if (temp.toxic_score < 0 || temp.toxic_score > 10) {
            printf("Line %d ignored: toxic_score out of range (%d)\n", lineNum, temp.toxic_score);
            continue;
        }
        if (!isValidStatus(temp.status)) {
            printf("Line %d ignored: invalid status '%s'\n", lineNum, temp.status);
            continue;
        }

        enQueue(Q, temp);
    }
}

/* Startup loader: parses deliveries.txt, validates every field, rebuilds registry,
   batchQueue, and quarantineQueue based on status. */
void loadDeliveriesStartup(const char* filePath, Queue* batchQueue,
                           Queue* quarantineQueue, CenterRegistry* registry) {
    FILE* f = loadFile(filePath);
    if (f == NULL) {
        return;
    }

    char line[BUFFERSIZE];
    int lineNum = 0;
    int loadedCount = 0;

    printf("\nLoading deliveries from '%s'...\n", filePath);
    while (fgets(line, BUFFERSIZE, f)) {
        lineNum++;
        trimNewline(line);
        if (line[0] == '\0') {
            continue;
        }

        Waste temp;
        int parsed = sscanf(line, "%d;%f;%29[^;];%d;%19s",
                            &temp.id, &temp.weight, temp.type,
                            &temp.toxic_score, temp.status);

        if (parsed != 5) {
            printf("  Line %d ignored: malformed record\n", lineNum);
            continue;
        }
        if (temp.id <= 0 || isIdDuplicate(registry, temp.id)) {
            printf("  Line %d ignored: invalid or duplicate id (%d)\n", lineNum, temp.id);
            continue;
        }
        if (temp.weight <= 0.0f) {
            printf("  Line %d ignored: invalid weight (%.2f)\n", lineNum, temp.weight);
            continue;
        }
        if (!is_valid_type(temp.type)) {
            printf("  Line %d ignored: unsupported type '%s'\n", lineNum, temp.type);
            continue;
        }
        if (temp.toxic_score < 0 || temp.toxic_score > 10) {
            printf("  Line %d ignored: invalid toxic_score (%d)\n", lineNum, temp.toxic_score);
            continue;
        }
        if (!isValidStatus(temp.status)) {
            printf("  Line %d ignored: invalid status '%s'\n", lineNum, temp.status);
            continue;
        }

        if (registry->count < MAX_DELIVERIES) {
            registry->items[registry->count++] = temp;
        }
        loadedCount++;

        /* Rebuild operational queues based on status field */
        if (strcmp(temp.status, "quarantined") == 0) {
            enQueue(quarantineQueue, temp);
        } else if (strcmp(temp.status, "treated") == 0) {
            float yield = get_type_yield(temp.type);
            registry->total_recycled_kg += temp.weight * yield;
            registry->total_residue_kg += temp.weight * (1.0f - yield);
        } else {
            /* "waiting" or interrupted mid-cycle -> sort into batch or quarantine */
            sort_item(temp, batchQueue, quarantineQueue, registry);
        }
    }

    fclose(f);
    printf("Startup load complete: %d valid deliveries loaded.\n", loadedCount);
}

bool registerDelivery(CenterRegistry* registry, Queue* batchQueue,
                      Queue* quarantineQueue, Waste newWaste) {
    if (registry == NULL) {
        return false;
    }
    if (newWaste.id <= 0 || isIdDuplicate(registry, newWaste.id)) {
        printf("  [ERROR] Delivery rejected: ID %d is invalid or already exists.\n", newWaste.id);
        return false;
    }
    if (newWaste.weight <= 0.0f) {
        printf("  [ERROR] Delivery rejected: weight must be > 0.\n");
        return false;
    }
    if (!is_valid_type(newWaste.type)) {
        printf("  [ERROR] Delivery rejected: '%s' is not a supported waste type.\n", newWaste.type);
        return false;
    }
    if (newWaste.toxic_score < 0 || newWaste.toxic_score > 10) {
        printf("  [ERROR] Delivery rejected: toxic_score must be between 0 and 10.\n");
        return false;
    }

    strcpy(newWaste.status, "waiting");
    sort_item(newWaste, batchQueue, quarantineQueue, registry);
    return true;
}

/* Rewrites targetFilePath ("w") with semicolon-separated entries from a queue */
/*void saveFile(const Queue* Q, const char* targetFilePath) {
    if (Q == NULL || targetFilePath == NULL) {
        return;
    }

    FILE* targetFile = fopen(targetFilePath, "w");
    if (targetFile != NULL) {
        QueueNode* current = Q->front;
        while (current != NULL) {
            fprintf(targetFile, "%d;%.2f;%s;%d;%s\n",
                    current->val.id, current->val.weight,
                    current->val.type, current->val.toxic_score,
                    current->val.status);
            current = current->suiv;
        }
        fclose(targetFile);
    } else {
        fprintf(stderr, "Unable to save file: %s\n", targetFilePath);
    }
}

/* Rewrites deliveries.txt with ALL deliveries in the center registry */
void saveRegistryToFile(const CenterRegistry* registry, const char* targetFilePath) {
    if (registry == NULL || targetFilePath == NULL) {
        return;
    }

    FILE* targetFile = fopen(targetFilePath, "w");
    if (targetFile != NULL) {
        for (int i = 0; i < registry->count; i++) {
            const char* statusToSave = registry->items[i].status;
            if (strcmp(statusToSave, "processing") == 0 ||
                strcmp(statusToSave, "decontaminating") == 0) {
                statusToSave = "waiting";
            }
            fprintf(targetFile, "%d;%.2f;%s;%d;%s\n",
                    registry->items[i].id,
                    registry->items[i].weight,
                    registry->items[i].type,
                    registry->items[i].toxic_score,
                    statusToSave);
        }
        fclose(targetFile);
        printf("Saved %d deliveries to '%s'.\n", registry->count, targetFilePath);
    } else {
        fprintf(stderr, "Unable to save file: %s\n", targetFilePath);
    }
}

int getNextAvailableId(const CenterRegistry* registry) {
    int maxId = 0;
    if (registry != NULL) {
        for (int i = 0; i < registry->count; i++) {
            if (registry->items[i].id > maxId) {
                maxId = registry->items[i].id;
            }
        }
    }
    return maxId + 1;
}
