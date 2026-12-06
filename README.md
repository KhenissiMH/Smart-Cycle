**SEGMENTATION FAULT TEAM (Mohamed Kanzari, Mohamed Habib Khennisi, Moomen Ferchichi)**
            **Project : smart recycling unit application (smartCycle)**

**OVERVIEW**
    -**smartCycle** is a recycling station monitoring and command application that is purely written in the C programming language and compiled with the C11 standard,**smartCycle** provides an intutive CLI user interface with various utilities, automation and simulation features, **smartCycle** aims to offload time consuming operations from human operators and intelligently make descisions based on a sound score&priority system.

**CODEBASE ARCHITECTURE**
    -the dependencies and functionalities of **smartCycle** are segmented across different .c/.h files:
##    ./smartCycle:
#              ./common  /*headerfile*/ ---> /*encapsulates all the necessary types and default values*/
#              ./decontamination  /*headerfile*/ 
#              ./decontamination.c ---> /*handles decontamination logic*/
#              ./deliveries  /*headerfile*/
#              ./deliveries.c ---> /*handles deliveries file I/O, alongside parsing and syntax checking algorithms*/
#              ./queue  /*headerfile*/
#              ./queue.c ---> /*implements queue(FIFO) type*/
#              ./search  /*headerfile*/
#              ./search.c ---> /*implements tree type and search functionalities*/
#              ./sorting  /*headerfile*/
#              ./sorting.c ---> /*handles queue sorting algorithms for different criterias*/
#              ./stations  /*headerfile*/
#              ./stations.c ---> /*implements the station type and functionalities*/
#              ./stats  /*headerfile*/
#              ./stats.c ---> /*handles statistics & measurments for the whole unit and station specific*/
#              ./storage  /*headerfile*/
#              ./storage.c ---> /*implements the storage type and functionalities*/
#              ./waste_types  /*headerfile*/
#              ./waste_types.c ---> /*implements waste types and waste processing functionalities*/
#              ./main.c ---> /*program main entry and CLI rendering */

**TYPES&CONSTANTS**
#    -seven specific structs are declared in the common.h file namely : Waste, TreeNode, QueueNode, Queue, Station, CenterRegistry and StorageState

# Waste type
| Field | C type | Rule |
|---    |---     |---   |
| id    | int    | unique, positive |
| weight | float | greater than 0 (kg) |
| type | char[30] | must be in the hardcoded list of types |
| toxic_score | int | 0 to 10 |
| status | char[20] | waiting, quarantined, treated, decontaminating, processing |

# TreeNode
| Field | C type | Rule |
|---    |---     |---   |
| data  | Waste  | must be a valid waste |
| left  | TreeNode* | gets recursively defined within the struct|
| right  | TreeNode* | gets recursively defined within the struct|

# QueueNode
| Field | C type | Rule |
|---    |---     |---   |
| val   | Waste  | must be a valid waste |
| suiv  | QueueNode* | gets recursively defined within the struct|

# Queue
| Field | C type | Rule |
|---    |---     |---   |
| front | QueueNode*  | - |
| rear  | QueueNode*  | - |

# Station
| Field | C type | Rule |
|---    |---     |---   |
| id   | int  | unique, positive |
| name | char[40] | - |
| supported_type | char[30] | must match one of the specified types |
| process_name | char[30] | must match one of the specified station processes |
| max_capacity_kg | float | must be positive |
| is_occupied  | bool | - |
| current_waste_id | int | must match one of the available waste ids |
| ticks_remaining | int | simulation ticks left |
| total_processed_kg | float | must not exceed total deliveries weight |

# CenterRegistry
| Field | C type | Rule |
|---    |---     |---   |
| items | Waste[MAX_DELIVERIES]  | contains valid Wastes |
| count | int | must not exceed MAX_DELIVERIES |
| total_recycled_kg | float | - |
| total_residue_kg  | float | - |

# StorageState
| Field | C type | Rule |
|---    |---     |---   |
| raw_waiting_kg | float  | - |
| quarantine_kg | float | - |
| recycled_stock_kg | float | - |
| residue_stock_kg  | float | - |

# CONSTANTS (generic and don't reference real data)
QUARANTINE_THRESHOLD = 8
DECONTAM_THRESHOLD = 4
MAX_STATIONS = 6
MAX_DELIVERIES = 500
MAX_STORAGE_KG = 1000.0f
MAX_QUARANTINE_KG = 250.0f

**DATA PERSISTENCE & INPUT FORMAT**
#    -all delivery records are persisted in a single semicolon-delimited file (`deliveries.txt`):
```text
1;12.50;plastic;2;waiting
2;40.00;metal;1;treated
3;7.30;electronic;9;quarantined
```
    -lines are read safely via `fgets()` and parsed with `sscanf()`.
    -malformed lines, duplicate IDs, non-positive weights, unsupported types, or out-of-range toxicity scores are skipped and reported with their exact line number.
    -on startup, `loadDeliveriesStartup()` reconstructs the `batchQueue`, `quarantineQueue`, and `CenterRegistry` yield totals directly from each record's `status` field.
    -on exit (or manual save), `saveRegistryToFile()` overwrites `deliveries.txt` with the latest state of all deliveries.

**HARDCODED WASTE TYPES & YIELDS**
| Type | Treatment Process | Yield Rate | Residue Rate |
|---   |---                |---         |---           |
| plastic | Shredding & Extrusion | 75.0% | 25.0% |
| metal | Smelting & Refining | 90.0% | 10.0% |
| glass | Crushing & Cullet | 85.0% | 15.0% |
| paper | Pulping & De-inking | 80.0% | 20.0% |
| electronic | Dismantling & Recovery | 65.0% | 35.0% |
| organic | Biocomposting | 70.0% | 30.0% |

**PROGRAM FLOW & DECISION PIPELINE**
#    1. Startup & Validation ---> parses `deliveries.txt`, filters invalid rows, and restores operational queues.
#    2. Reception & Triage ---> new deliveries are validated and routed by `sort_item()` based on `toxic_score`:
        - `toxic_score >= 8` (`QUARANTINE_THRESHOLD`) : immediately isolated in `quarantineQueue` (`status = "quarantined"`).
        - `4 <= toxic_score <= 7` (`DECONTAM_THRESHOLD`) : inserted at the front of `batchQueue` via `enQueueUrgent()` for priority decontamination.
        - `0 <= toxic_score <= 3` : appended to `batchQueue` in standard FIFO order via `enQueue()`.
#    3. Decontamination Loop ---> medium-toxicity items enter `decontamQueue`, undergo scrubbing, and are re-evaluated:
        - if reduced below `DECONTAM_THRESHOLD` (< 4), they return to `batchQueue` as urgent ready-to-treat items.
        - if stubborn contamination keeps `toxic_score >= 4`, they are escalated to `quarantineQueue`.
#    4. Station Assignment & Treatment ---> safe items (`0..3`) are matched by type and weight capacity to a free `Station`:
        - items `<= 50.0 kg` take `1` simulation tick; items `> 50.0 kg` take `2` ticks.
        - upon completion, `release_station()` calculates recycled weight and residue using the type's yield rate and marks the item `treated`.
#    5. Monitoring & Shutdown ---> operators inspect statistics, storage alerts, and BST search/sort views before saving back to `deliveries.txt`.

**CORE & BONUS MODULES OVERVIEW**
| Module | Key Functions | Purpose |
|---     |---            |---      |
| `waste_types` | `display_types()`, `is_valid_type()`, `get_type_yield()` | Manages the hardcoded catalog of 6 recyclable materials and recovery rates |
| `deliveries` | `loadDeliveriesStartup()`, `registerDelivery()`, `listDeliveries()`, `saveRegistryToFile()` | Handles file I/O, strict line validation, and registry synchronization |
| `sorting` | `sort_item()`, `check_toxicity()`, `quarantine_item()` | Classifies incoming waste by toxicity score and enforces threshold routing |
| `queue` | `enQueue()`, `enQueueUrgent()`, `deQueue()`, `peek_next()`, `displayQueue()` | Linked-list queue supporting both FIFO order and urgent priority insertion |
| `stats` | `weight_per_type()`, `recycled_percent()`, `toxic_count()`, `display_statistics()` | Computes center-wide valorisation efficiency, residue totals, and tier counts |
| `search` (Bonus) | `buildRegistryTree()`, `searchByWasteId()`, `searchAllByWasteType()`, `sort_by_weight()`, `sort_by_score()` | Builds a Binary Search Tree (BST) by ID for fast lookups and provides descending weight/toxicity sorts |
| `storage` (Bonus) | `check_capacity()`, `update_stock()`, `alert_full()` | Tracks buffer (`1000 kg`) and quarantine vault (`250 kg`) loads, issuing `80%` warnings and `100%` critical alerts |

**EXTRA MODULES (TEAM EXTENSIONS)**
# 1. Decontamination Module (`decontamination.h` / `decontamination.c`)
    - **Problem Solved:** Medium-toxicity waste (`toxic_score` 4 to 7) is too hazardous for direct mechanical processing without risking station contamination, yet does not warrant permanent hazardous disposal if treatable.
    - **Features:** Isolates borderline deliveries in a dedicated chamber queue, simulates chemical/thermal scrubbing (`reevaluate()`), and dynamically routes items based on post-treatment toxicity readings.
    - **Data Structure:** Dedicated FIFO `Queue` (`decontamQueue`) operating alongside `batchQueue` and `quarantineQueue`.
    - **Functions & Justification:**
        - `decontaminate()` : transitions waste status to `"decontaminating"` and enqueues it into the chamber.
        - `reevaluate()` : reduces `toxic_score` by 4–5 points (with a realistic 25% chance of stubborn contamination on score 7 items) and verifies if `toxic_score < DECONTAM_THRESHOLD`.
        - `send_back_to_queue()` : restores cleaned waste to `"waiting"` and priority-queues it into `batchQueue` so it does not wait behind newly arrived deliveries.
        - `process_decontamination_step()` : advances one batch per simulation tick, either returning clean waste to treatment or escalating failed batches to `quarantine_item()`.
    - **Integration:** Invoked automatically during every simulation tick in `main.c` right after station updates and before dispatching new batches from `batchQueue`.

# 2. Treatment Stations Module (`stations.h` / `stations.c`)
    - **Problem Solved:** A real recycling facility has finite machinery, type-specific processing lines, and maximum load limits per batch; items cannot be treated instantaneously or on incompatible equipment.
    - **Features:** Models 6 specialized processing stations (`Station-A` Shredder for plastic, `Station-B` Smelter for metal, `Station-C` Crusher for glass, `Station-D` Pulper for paper, `Station-E` Dismantler for electronic, `Station-F` Composter for organic) with multi-tick job durations and yield tracking.
    - **Data Structure:** Fixed-size array `Station stations[MAX_STATIONS]` storing occupancy flags, active waste IDs, remaining ticks, capacity ceilings, and cumulative processed tonnage.
    - **Functions & Justification:**
        - `init_stations()` : initializes the 6 specialized stations, their supported waste types, process names, and weight limits.
        - `assign_station()` : scans for an unoccupied station matching both `waste.type` and `waste.weight <= max_capacity_kg`, locking the station for 1–2 ticks.
        - `release_station()` : computes recycled vs. residue output via `get_type_yield()`, updates `CenterRegistry` totals, marks waste `"treated"`, and frees the station.
        - `update_stations()` : decrements `ticks_remaining` on busy stations each tick and triggers `release_station()` when a job finishes.
        - `display_stations()` : renders a live CLI table of station availability, capacity, and active jobs.
    - **Integration:** Driven by `run_simulation_tick()` in `main.c`, deferring queue items cleanly when their matching station is busy.

**BUILD & EXECUTION**
#    - Prerequisites: `gcc` (with C11 support) and `make`
#    - Compile using Makefile:
```bash
make
./recycling_center
```
#    - Or compile manually without `make`:
```bash
gcc -Wall -Wextra -std=c11 main.c waste_types.c queue.c sorting.c decontamination.c stations.c deliveries.c search.c stats.c storage.c -o recycling_center
./recycling_center
```
