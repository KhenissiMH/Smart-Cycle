#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "decontamination.h"
#include "queue.h"
#include "sorting.h"

/* Places medium-toxicity waste (score 4..7) into the decontamination buffer */
void decontaminate(Queue* decontamQueue, Waste w, CenterRegistry* registry) {
    strcpy(w.status, "decontaminating");
    update_registry_item(registry, w);
    if (decontamQueue != NULL) {
        enQueue(decontamQueue, w);
    }
    printf("  [DECONTAM ENTER] Waste #%d (%s, %.2f kg, toxic=%d) entered decontamination chamber.\n",
           w.id, w.type, w.weight, w.toxic_score);
}

/* Simulates chemical/thermal scrubbing and re-evaluates toxicity.
   Returns true if cleaned (toxic_score < DECONTAM_THRESHOLD), false if still unsafe. */
bool reevaluate(Waste* w) {
    if (w == NULL) {
        return false;
    }
    int reduction = 4 + (rand() % 2);
    if (w->toxic_score == 7 && (rand() % 4 == 0)) {
        reduction = 2; /* Stubborn contamination remains >= 4 */
    }

    w->toxic_score -= reduction;
    if (w->toxic_score < 0) {
        w->toxic_score = 0;
    }

    return (w->toxic_score < DECONTAM_THRESHOLD);
}

/* Sends cleaned waste back to the batch queue for station assignment */
void send_back_to_queue(Queue* batchQueue, Waste w, CenterRegistry* registry) {
    strcpy(w.status, "waiting");
    update_registry_item(registry, w);
    if (batchQueue != NULL) {
        enQueueUrgent(batchQueue, w);
    }
    printf("  [DECONTAM PASS] Waste #%d cleaned (new toxic=%d) -> returned to batch queue.\n",
           w.id, w.toxic_score);
}

void process_decontamination_step(Queue* decontamQueue, Queue* batchQueue,Queue* quarantineQueue, CenterRegistry* registry) {
    if (isempty(decontamQueue)) {
        return;
    }

    Waste w = deQueue(decontamQueue);
    bool clean = reevaluate(&w);

    if (clean) {
        send_back_to_queue(batchQueue, w, registry);
    } else {
        printf("  [DECONTAM FAIL] Waste #%d still toxic (score=%d) -> escalating to quarantine!\n",
               w.id, w.toxic_score);
        w.toxic_score = QUARANTINE_THRESHOLD;
        quarantine_item(quarantineQueue, w, registry);
    }
}
