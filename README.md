# smartCycle: Smart Recycling Center

**Team:** Segmentation Fault Team (Mohamed Kanzari, Mohamed Habib Khenissi, Moomen Ferchichi)

**Institution:** École Nationale des Sciences de l'Informatique (ENSI)

**Academic year:** 2026/2027

## Overview

smartCycle is a console application, written in C11, that simulates the daily
operation of a recycling center. Each incoming waste delivery is validated,
triaged by toxicity score, decontaminated if necessary, and processed by a
type-specific treatment station. The program also tracks storage capacity,
computes statistics, and saves its state to a text file.

## Build and run

Requirements: `gcc` with C11 support.

```bash
gcc -Wall -Wextra -std=c11 main.c waste_types.c queue.c sorting.c \
    decontamination.c stations.c deliveries.c search.c stats.c storage.c \
    -o smartCycle
./smartCycle
```

On Windows, a prebuilt `smartCycle.exe` is included. Run it from the folder
that contains `deliveries.txt`, because the program loads it from the working
directory.

## Requirements coverage

| Requirement | Module | Key functions |
|---|---|---|
| Waste catalog and yields | `waste_types` | `display_types()`, `is_valid_type()`, `get_type_yield()` |
| Delivery registration and file I/O | `deliveries` | `loadDeliveriesStartup()`, `registerDelivery()`, `saveRegistryToFile()` |
| Toxicity-based triage | `sorting` | `sort_item()`, `check_toxicity()`, `quarantine_item()` |
| Queue management | `queue` | `enQueue()`, `enQueueUrgent()`, `deQueue()`, `peek_next()` |
| Statistics | `stats` | `weight_per_type()`, `recycled_percent()`, `toxic_count()` |
| Search and sorting (bonus) | `search` | `buildRegistryTree()`, `searchByWasteId()`, `sort_by_weight()` |
| Storage tracking (bonus) | `storage` | `check_capacity()`, `update_stock()`, `alert_full()` |
| Decontamination (extension) | `decontamination` | `decontaminate()`, `reevaluate()`, `process_decontamination_step()` |
| Treatment stations (extension) | `stations` | `assign_station()`, `release_station()`, `update_stations()` |

## Program flow

1. **Startup:** `deliveries.txt` is parsed, invalid lines are reported, and the queues are rebuilt.
2. **Triage:** a score of 0 to 3 goes to the batch queue (FIFO), 4 to 7 goes to the front of the batch queue (urgent), and 8 to 10 goes to quarantine.
3. **Decontamination:** medium-toxicity items are scrubbed. A score below 4 sends the item back to the batch queue, otherwise it is quarantined.
4. **Treatment:** safe items are matched to a free station by type and capacity. Items up to 50 kg take 1 tick, heavier items take 2.
5. **Monitoring:** statistics, storage alerts, and search/sort views, then save.

## Data structures and justification

| Structure | Used for | Why |
|---|---|---|
| Linked-list queue | Batch, decontamination, quarantine | FIFO order with O(1) insertion and removal, plus urgent insertion at the front |
| Binary search tree | Search by waste ID | Faster lookup than scanning the whole registry |
| Fixed-size array | Registry (500 items) and stations (6) | Bounded sizes and simple indexed access |
| Structs | Waste, Station, StorageState and others | Group related fields and keep the types consistent |

## Team extensions

Two modules go beyond the base requirements. The **decontamination chamber**
handles medium-toxicity waste that is too risky for direct processing but not
worth permanent quarantine. The **treatment stations** model finite machinery,
type-specific processing, and multi-tick job durations.

## Waste types and yields

| Type | Process | Recycled | Residue |
|---|---|---|---|
| plastic | Shredding & Extrusion | 75% | 25% |
| metal | Smelting & Refining | 90% | 10% |
| glass | Crushing & Cullet | 85% | 15% |
| paper | Pulping & De-inking | 80% | 20% |
| electronic | Dismantling & Recovery | 65% | 35% |
| organic | Biocomposting | 70% | 30% |

## Constants

| Constant | Value |
|---|---|
| `QUARANTINE_THRESHOLD` | 8 |
| `DECONTAM_THRESHOLD` | 4 |
| `MAX_STATIONS` | 6 |
| `MAX_DELIVERIES` | 500 |
| `MAX_STORAGE_KG` | 1000 kg |
| `MAX_QUARANTINE_KG` | 250 kg |

Storage raises a warning at 80% and a critical alert at 100%.

## Input file and validation

Format: `id;weight_kg;type;toxic_score;status`

```text
3;7.30;electronic;9;quarantined
```

Lines that are malformed, have a duplicate ID, a non-positive weight, an
unsupported type, or a score outside 0 to 10 are skipped and reported with
their line number. The file is rewritten on save or exit.

## Testing

`deliveries.txt` contains 50 deliveries covering all 6 types and the boundary
scores 0, 3, 4, 7, 8 and 10. Scenarios checked:

| Scenario | Expected result |
|---|---|
| Startup with the sample file | All 50 rows loaded, queues rebuilt from `status` |
| Invalid lines (negative weight, unknown type, duplicate ID, score 15) | Skipped and reported with line number |
| Manual delivery with score 9 | Goes to quarantine |
| Heavy items over 50 kg | Take 2 ticks at a station |
| Storage near its limit | 80% warning, then 100% critical alert |

## Limitations and possible improvements

- Decontamination is random, so runs are not reproducible.
- One station per waste type can become a bottleneck.
- The registry is limited to 500 deliveries.

## Project structure

```
smartCycle/
├── main.c               menu and simulation loop
├── common.h             shared structs and constants
├── waste_types.c/h      waste types and yield rates
├── deliveries.c/h       reading, validating and saving deliveries.txt
├── sorting.c/h          toxicity triage
├── queue.c/h            linked-list queue (FIFO and urgent insertion)
├── decontamination.c/h  decontamination chamber
├── stations.c/h         treatment stations
├── storage.c/h          storage capacity and alerts
├── search.c/h           BST search, sort by weight and score
├── stats.c/h            statistics
├── deliveries.txt       sample data (50 deliveries)
├── smartCycle.exe       prebuilt Windows executable
└── README.md
```
