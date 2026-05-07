/* dispatch.c — Dispatch queue (FIFO) and Priority queue management */
#include "parcel.h"

/* Convert priority string to numeric value (lower = higher priority) */
int getPriorityValue(const char *priority) {
    if (strcmp(priority, "Emergency") == 0) return 1;
    if (strcmp(priority, "Express") == 0)   return 2;
    if (strcmp(priority, "Fragile") == 0)   return 3;
    return 4; /* Normal */
}

/*
 * addToDispatch — Add a parcel to dispatch queue with priority ordering.
 * Checks that parcel exists and is in a dispatchable state.
 */
int addToDispatch(const char *trackingID) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }

    /* Only booked or payment-completed parcels can be dispatched */
    if (strcmp(p->status, "Booked") != 0 &&
        strcmp(p->status, "Payment Completed") != 0) {
        fprintf(stderr, "ERROR|Parcel %s is not in a dispatchable state (current: %s)\n",
                trackingID, p->status);
        free(p);
        return 1;
    }

    /* Check if already in queue */
    DispatchNode *queue = loadDispatchQueue();
    DispatchNode *cur = queue;
    while (cur) {
        if (strcmp(cur->trackingID, trackingID) == 0 &&
            strcmp(cur->queueStatus, "Queued") == 0) {
            fprintf(stderr, "ERROR|Parcel %s is already in dispatch queue\n", trackingID);
            freeDispatchQueue(queue);
            free(p);
            return 1;
        }
        cur = cur->next;
    }
    freeDispatchQueue(queue);

    /* Create dispatch node */
    DispatchNode node;
    memset(&node, 0, sizeof(node));
    strncpy(node.trackingID, trackingID, MAX_FIELD-1);
    node.priorityVal = getPriorityValue(p->priority);
    strncpy(node.currentHub, p->currentHub, MAX_FIELD-1);
    strncpy(node.nextHub, p->nextHub, MAX_FIELD-1);
    getCurrentDate(node.queuedDate);
    strncpy(node.queueStatus, "Queued", MAX_FIELD-1);

    appendToDispatchQueue(&node);

    printf("SUCCESS\n");
    printf("DISPATCH_ADDED=%s\n", trackingID);
    printf("PRIORITY=%d\n", node.priorityVal);

    free(p);
    return 0;
}

/*
 * displayDispatch — Print all parcels currently in the dispatch queue.
 */
int displayDispatch(void) {
    DispatchNode *queue = loadDispatchQueue();

    printf("SUCCESS\n");
    int count = 0;
    DispatchNode *cur = queue;
    while (cur) {
        if (strcmp(cur->queueStatus, "Queued") == 0) count++;
        cur = cur->next;
    }
    printf("COUNT=%d\n", count);

    /* Sort by priority (print in priority order) */
    for (int pri = 1; pri <= 4; pri++) {
        cur = queue;
        while (cur) {
            if (cur->priorityVal == pri && strcmp(cur->queueStatus, "Queued") == 0) {
                printf("DISPATCH|%s|%d|%s|%s|%s|%s\n",
                    cur->trackingID, cur->priorityVal,
                    cur->currentHub, cur->nextHub,
                    cur->queuedDate, cur->queueStatus);
            }
            cur = cur->next;
        }
    }

    freeDispatchQueue(queue);
    return 0;
}

/*
 * processNextDispatch — Dequeue highest-priority parcel, update its status
 * to "Moved to Source Hub", and update timeline.
 */
int processNextDispatch(void) {
    DispatchNode *queue = loadDispatchQueue();
    if (!queue) {
        fprintf(stderr, "ERROR|Dispatch queue is empty\n");
        return 1;
    }

    /* Find highest priority (lowest number) queued item */
    DispatchNode *best = NULL;
    DispatchNode *cur = queue;
    while (cur) {
        if (strcmp(cur->queueStatus, "Queued") == 0) {
            if (!best || cur->priorityVal < best->priorityVal) {
                best = cur;
            }
        }
        cur = cur->next;
    }

    if (!best) {
        fprintf(stderr, "ERROR|No parcels in dispatch queue\n");
        freeDispatchQueue(queue);
        return 1;
    }

    char processedID[MAX_FIELD];
    strncpy(processedID, best->trackingID, MAX_FIELD-1);

    /* Mark as Done in queue */
    strncpy(best->queueStatus, "Done", MAX_FIELD-1);
    saveDispatchQueue(queue);
    freeDispatchQueue(queue);

    /* Update parcel status to "Moved to Source Hub" */
    char dateStr[MAX_FIELD], timeStr[MAX_FIELD];
    getCurrentDate(dateStr);
    getCurrentTime(timeStr);

    Parcel *p = searchParcelByID(processedID);
    if (p) {
        strncpy(p->status, "Moved to Source Hub", MAX_FIELD-1);
        /* currentHub stays as source; nextHub is first hub in route */
        updateParcelInFile(p);

        /* Append timeline */
        TimelineEntry te;
        memset(&te, 0, sizeof(te));
        strncpy(te.trackingID, processedID, MAX_FIELD-1);
        strncpy(te.status, "Moved to Source Hub", MAX_FIELD-1);
        strncpy(te.location, p->currentHub, MAX_FIELD-1);
        strncpy(te.date, dateStr, MAX_FIELD-1);
        strncpy(te.time_str, timeStr, MAX_FIELD-1);
        appendTimelineEntry(&te);

        createStatusNotification(p, "Moved to Source Hub");

        printf("SUCCESS\n");
        printf("PROCESSED=%s\n", processedID);
        printf("STATUS=Moved to Source Hub\n");
        free(p);
    } else {
        fprintf(stderr, "ERROR|Could not load parcel %s for processing\n", processedID);
        return 1;
    }

    return 0;
}
