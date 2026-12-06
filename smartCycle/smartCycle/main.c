#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>

#include "common.h"
#include "waste_types.h"
#include "queue.h"
#include "sorting.h"
#include "decontamination.h"
#include "stations.h"
#include "deliveries.h"
#include "search.h"
#include "stats.h"
#include "storage.h"

#define DATA_FILE "deliveries.txt"

/* Helper to safely read an integer from stdin */
static int readInt(const char* prompt, int fallback) {
    char buf[64];
    int val;
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
        return fallback;
    }
    if (sscanf(buf, "%d", &val) != 1) {
        return fallback;
    }
    return val;
}

/* Helper to safely read a float from stdin */
static float readFloat(const char* prompt, float fallback) {
    char buf[64];
    float val;
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
        return fallback;
    }
    if (sscanf(buf, "%f", &val) != 1) {
        return fallback;
    }
    return val;
}

/* Generates a random incoming waste delivery for simulation testing */
static Waste random_delivery(const CenterRegistry* registry) {
    Waste w;
    w.id = getNextAvailableId(registry);
    w.weight = (float)((rand() % 85) + 5) + ((rand() % 10) / 10.0f);
    int typeIdx = rand() % get_type_count();
    strncpy(w.type, get_type_name_by_index(typeIdx), sizeof(w.type) - 1);
    w.type[sizeof(w.type) - 1] = '\0';
    w.toxic_score = rand() % 11;
    strcpy(w.status, "waiting");
    return w;
}

/* Executes one discrete simulation tick across all center subsystems:
   1. Advance active treatment stations (release finished batches)
   2. Process decontamination chamber (re-evaluate & route clean back or escalate to quarantine)
   3. Dispatch items from batchQueue (urgent first, then FIFO) to decontamination or free stations */
static void run_simulation_tick(int tickNum,
                                Queue* batchQueue,
                                Queue* decontamQueue,
                                Queue* quarantineQueue,
                                Station stations[],
                                int stationCount,
                                CenterRegistry* registry,
                                StorageState* storage) {
    printf("\n--- [SIMULATION TICK #%d] ---\n", tickNum);

    /* Step 1: Progress ongoing station treatments */
    update_stations(stations, stationCount, registry);

    /* Step 2: Process one batch in decontamination */
    process_decontamination_step(decontamQueue, batchQueue, quarantineQueue, registry);

    /* Step 3: Dispatch items from batchQueue */
    int pending = queueSize(batchQueue);
    for (int i = 0; i < pending; i++) {
        Waste next = peek_next(batchQueue);
        if (next.id == 0) {
            break;
        }

        if (check_toxicity(next) == TOXICITY_MEDIUM) {
            /* Medium toxicity (4-7) must go through decontamination first */
            Waste item = deQueue(batchQueue);
            decontaminate(decontamQueue, item, registry);
        } else {
            /* Safe toxicity (0-3): try assigning a compatible free station */
            int assigned = assign_station(stations, stationCount, next, registry);
            if (assigned > 0) {
                deQueue(batchQueue);
            } else {
                /* Compatible station is busy; rotate item to back of queue */
                Waste deferred = deQueue(batchQueue);
                enQueue(batchQueue, deferred);
            }
        }
    }

    update_stock(storage, registry);
}

/* Runs a multi-tick simulated day with optional random incoming deliveries */
static void simulate_day(int ticks,
                         bool spawnArrivals,
                         int* globalTick,
                         Queue* batchQueue,
                         Queue* decontamQueue,
                         Queue* quarantineQueue,
                         Station stations[],
                         int stationCount,
                         CenterRegistry* registry,
                         StorageState* storage) {
    printf("\n======================================================\n");
    printf("  STARTING SIMULATION LOOP (%d ticks, arrivals=%s)\n",
           ticks, spawnArrivals ? "ON" : "OFF");
    printf("======================================================\n");

    for (int t = 0; t < ticks; t++) {
        (*globalTick)++;

        if (spawnArrivals && (rand() % 100 < 65)) {
            Waste incoming = random_delivery(registry);
            printf("\n[NEW ARRIVAL] Truck delivered Waste #%d: %.2f kg of %s (toxic=%d)\n",
                   incoming.id, incoming.weight, incoming.type, incoming.toxic_score);
            registerDelivery(registry, batchQueue, quarantineQueue, incoming);
        }

        run_simulation_tick(*globalTick, batchQueue, decontamQueue, quarantineQueue,
                            stations, stationCount, registry, storage);
    }

    printf("\n======================================================\n");
    printf("  SIMULATION LOOP COMPLETE (Current Tick: %d)\n", *globalTick);
    printf("======================================================\n");
    alert_full(storage);
}

static void handleManualDelivery(CenterRegistry* registry, Queue* batchQueue, Queue* quarantineQueue) {
    Waste w;
    char buf[64];

    int suggestedId = getNextAvailableId(registry);
    printf("\n=== REGISTER NEW WASTE DELIVERY ===\n");
    printf("Suggested next ID: %d\n", suggestedId);
    w.id = readInt("Enter ID: ", suggestedId);
    w.weight = readFloat("Enter Weight (kg): ", -1.0f);

    display_types();
    printf("Enter Waste Type: ");
    if (fgets(buf, sizeof(buf), stdin) != NULL) {
        sscanf(buf, "%29s", w.type);
    } else {
        strcpy(w.type, "");
    }

    w.toxic_score = readInt("Enter Toxic Score (0-10): ", -1);
    strcpy(w.status, "waiting");

    if (registerDelivery(registry, batchQueue, quarantineQueue, w)) {
        printf("Delivery #%d successfully registered and sorted!\n", w.id);
    }
}

static void handleSearchMenu(const CenterRegistry* registry) {
    TreeNode* bst = buildRegistryTree(registry);
    printf("\n=== SEARCH & SORT MENU ===\n");
    printf("1. Search by Waste ID (BST)\n");
    printf("2. Search all by Waste Type (BST)\n");
    printf("3. Sort Deliveries by Weight (Descending)\n");
    printf("4. Sort Deliveries by Toxic Score (Descending)\n");
    int choice = readInt("Select option: ", 0);

    if (choice == 1) {
        int id = readInt("Enter Waste ID to find: ", -1);
        TreeNode* found = searchByWasteId(bst, id);
        if (found != NULL) {
            printf("  [FOUND] ID: %d | Weight: %.2f kg | Type: %s | Toxic: %d/10 | Status: %s\n",
                   found->data.id, found->data.weight, found->data.type,
                   found->data.toxic_score, found->data.status);
        } else {
            printf("  Waste ID %d not found.\n", id);
        }
    } else if (choice == 2) {
        char typeBuf[30] = {0};
        printf("Enter Waste Type to find: ");
        char line[64];
        if (fgets(line, sizeof(line), stdin) != NULL) {
            sscanf(line, "%29s", typeBuf);
        }
        int matches = 0;
        printf("\nMatching deliveries for type '%s':\n", typeBuf);
        searchAllByWasteType(bst, typeBuf, &matches);
        if (matches == 0) {
            printf("  No deliveries found for type '%s'.\n", typeBuf);
        }
    } else if (choice == 3) {
        sort_by_weight(registry);
    } else if (choice == 4) {
        sort_by_score(registry);
    } else {
        printf("Invalid search option.\n");
    }

    freeTree(bst);
}

static void printMenu(int globalTick) {
    printf("\n======================================================\n");
    printf("   SMART RECYCLING CENTER - TEST & SIMULATION UI      \n");
    printf("   Current Simulation Tick: %-4d                      \n", globalTick);
    printf("======================================================\n");
    printf(" 1. View Queues (Batch, Decontamination, Quarantine)\n");
    printf(" 2. View Treatment Stations & Storage Capacity\n");
    printf(" 3. List All Deliveries (Master Registry)\n");
    printf(" 4. Display Supported Waste Types\n");
    printf(" 5. Register a New Delivery Manually\n");
    printf(" 6. Step Simulation (+1 Tick)\n");
    printf(" 7. Run Day Simulation Loop (Multiple Ticks + Arrivals)\n");
    printf(" 8. Search & Sort Deliveries (BST / Weight / Score)\n");
    printf(" 9. View Center Statistics\n");
    printf("10. Save to '%s' Now\n", DATA_FILE);
    printf(" 0. Save & Exit\n");
    printf("------------------------------------------------------\n");
}

int main(void) {
    srand((unsigned int)time(NULL));

    CenterRegistry registry;
    memset(&registry, 0, sizeof(CenterRegistry));

    StorageState storage;
    memset(&storage, 0, sizeof(StorageState));

    Queue* batchQueue = createQueue();
    Queue* decontamQueue = createQueue();
    Queue* quarantineQueue = createQueue();

    Station stations[MAX_STATIONS];
    init_stations(stations, MAX_STATIONS);

    /* Load deliveries.txt, validate lines, and rebuild queues */
    loadDeliveriesStartup(DATA_FILE, batchQueue, quarantineQueue, &registry);
    update_stock(&storage, &registry);

    int globalTick = 0;
    bool running = true;

    while (running) {
        printMenu(globalTick);
        int choice = readInt("Choose an action: ", -1);

        switch (choice) {
            case 1:
                printf("\n=== OPERATIONAL QUEUES ===\n");
                printf("[1] Batch Queue (Urgent 4-7 first, then FIFO 0-3):\n");
                displayQueue(batchQueue);
                printf("\n[2] Decontamination Chamber Queue:\n");
                displayQueue(decontamQueue);
                printf("\n[3] Hazardous Quarantine List (Score >= %d):\n", QUARANTINE_THRESHOLD);
                displayQueue(quarantineQueue);
                break;

            case 2:
                display_stations(stations, MAX_STATIONS);
                update_stock(&storage, &registry);
                alert_full(&storage);
                break;

            case 3:
                listRegistryDeliveries(&registry);
                break;

            case 4:
                display_types();
                break;

            case 5:
                handleManualDelivery(&registry, batchQueue, quarantineQueue);
                update_stock(&storage, &registry);
                break;

            case 6:
                globalTick++;
                run_simulation_tick(globalTick, batchQueue, decontamQueue, quarantineQueue,
                                    stations, MAX_STATIONS, &registry, &storage);
                break;

            case 7: {
                int ticks = readInt("How many ticks to simulate (e.g., 5): ", 5);
                if (ticks <= 0) ticks = 1;
                int spawnChoice = readInt("Generate random incoming deliveries? (1=Yes, 0=No): ", 1);
                simulate_day(ticks, (spawnChoice == 1), &globalTick,
                             batchQueue, decontamQueue, quarantineQueue,
                             stations, MAX_STATIONS, &registry, &storage);
                break;
            }

            case 8:
                handleSearchMenu(&registry);
                break;

            case 9:
                display_statistics(&registry);
                break;

            case 10:
                saveRegistryToFile(&registry, DATA_FILE);
                break;

            case 0:
                saveRegistryToFile(&registry, DATA_FILE);
                printf("Exiting Smart Recycling Center simulation. Goodbye!\n");
                running = false;
                break;

            default:
                printf("Invalid option. Please enter a number from 0 to 10.\n");
                break;
        }
    }

    freeQueue(batchQueue);
    freeQueue(decontamQueue);
    freeQueue(quarantineQueue);

    return 0;
}
