/* hub.c — Hub list, route assignment, multi-hub parcel movement */
#include "parcel.h"

/*
 * findRouteForParcel — Find route matching source and destination offices.
 * Returns pointer to a static Route (caller must NOT free).
 */
static Route routeBuffer[50];
static int routeCount = 0;
static int routesLoaded = 0;

Route *findRouteForParcel(const char *src, const char *dest) {
    if (!routesLoaded) {
        Route *r = loadRoutes(&routeCount);
        if (r && routeCount > 0) {
            for (int i = 0; i < routeCount && i < 50; i++)
                routeBuffer[i] = r[i];
            free(r);
        }
        routesLoaded = 1;
    }

    for (int i = 0; i < routeCount; i++) {
        if (strcmp(routeBuffer[i].sourceOffice, src) == 0 &&
            strcmp(routeBuffer[i].destinationOffice, dest) == 0) {
            return &routeBuffer[i];
        }
    }
    return NULL;
}

/*
 * assignRouteToParcel — Look up route and set nextHub on the parcel.
 */
int assignRouteToParcel(Parcel *p) {
    Route *r = findRouteForParcel(p->sourceOffice, p->destinationOffice);
    if (!r) return 0;
    strncpy(p->nextHub, r->hub1, MAX_FIELD-1);
    return 1;
}

/*
 * Determine what the next hub should be given the current hub and the route.
 * Route hubs: hub1 → hub2 → hub3 → destinationOffice
 * If hub2 or hub3 is empty, skip it.
 */
static int getNextHubInRoute(Route *r, const char *currentHub,
                              char *nextHub, char *nextStatus) {
    /* Build ordered list of hubs in route */
    const char *hubs[5];
    const char *statuses[5];
    int count = 0;

    if (strlen(r->hub1) > 0) {
        hubs[count] = r->hub1;
        statuses[count] = "Reached Regional Hub";
        count++;
    }
    if (strlen(r->hub2) > 0) {
        hubs[count] = r->hub2;
        statuses[count] = "Reached Sorting Hub";
        count++;
    }
    if (strlen(r->hub3) > 0) {
        hubs[count] = r->hub3;
        statuses[count] = "Reached Destination Hub";
        count++;
    }
    /* Final destination */
    hubs[count] = r->destinationOffice;
    statuses[count] = "Reached Destination Office";
    count++;

    /* Find where current hub is in the route */
    /* If current is sourceOffice, next is hubs[0] */
    if (strcmp(currentHub, r->sourceOffice) == 0) {
        strncpy(nextHub, hubs[0], MAX_FIELD-1);
        strncpy(nextStatus, statuses[0], MAX_FIELD-1);
        return 1;
    }

    for (int i = 0; i < count - 1; i++) {
        if (strcmp(currentHub, hubs[i]) == 0) {
            strncpy(nextHub, hubs[i + 1], MAX_FIELD-1);
            strncpy(nextStatus, statuses[i + 1], MAX_FIELD-1);
            return 1;
        }
    }

    return 0; /* Already at destination or unknown hub */
}

/*
 * moveParcelToNextHub — Advances parcel to the next hub in its route.
 */
int moveParcelToNextHub(const char *trackingID) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }

    /* Must be in transit */
    if (strcmp(p->status, "Delivered") == 0 ||
        strcmp(p->status, "Returned to Sender") == 0) {
        fprintf(stderr, "ERROR|Parcel %s is not in transit\n", trackingID);
        free(p);
        return 1;
    }

    Route *r = findRouteForParcel(p->sourceOffice, p->destinationOffice);
    if (!r) {
        fprintf(stderr, "ERROR|No route found for parcel %s\n", trackingID);
        free(p);
        return 1;
    }

    char nextHub[MAX_FIELD] = {0};
    char nextStatus[MAX_FIELD] = {0};

    if (!getNextHubInRoute(r, p->currentHub, nextHub, nextStatus)) {
        fprintf(stderr, "ERROR|Parcel %s is already at destination or unknown hub position\n", trackingID);
        free(p);
        return 1;
    }

    /* Update parcel */
    strncpy(p->currentHub, nextHub, MAX_FIELD-1);
    strncpy(p->status, nextStatus, MAX_FIELD-1);

    /* Determine what comes after nextHub */
    char futureHub[MAX_FIELD] = {0};
    char futureStatus[MAX_FIELD] = {0};
    if (getNextHubInRoute(r, nextHub, futureHub, futureStatus)) {
        strncpy(p->nextHub, futureHub, MAX_FIELD-1);
    } else {
        strncpy(p->nextHub, "", MAX_FIELD-1);
    }

    updateParcelInFile(p);

    /* Append timeline */
    char dateStr[MAX_FIELD], timeStr[MAX_FIELD];
    getCurrentDate(dateStr);
    getCurrentTime(timeStr);

    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, trackingID, MAX_FIELD-1);
    strncpy(te.status, nextStatus, MAX_FIELD-1);
    strncpy(te.location, nextHub, MAX_FIELD-1);
    strncpy(te.date, dateStr, MAX_FIELD-1);
    strncpy(te.time_str, timeStr, MAX_FIELD-1);
    appendTimelineEntry(&te);

    /* Notification for key events */
    createStatusNotification(p, nextStatus);

    printf("SUCCESS\n");
    printf("MOVED_TO=%s\n", nextHub);
    printf("STATUS=%s\n", nextStatus);
    printf("TRACKING_ID=%s\n", trackingID);

    free(p);
    return 0;
}

/*
 * displayHubQueue — Show all parcels currently at a specific hub.
 */
int displayHubQueue(const char *hubName) {
    ParcelNode *list = loadAllParcels();

    printf("SUCCESS\n");
    int count = 0;
    ParcelNode *cur = list;

    /* First pass: count */
    while (cur) {
        if (strcmp(cur->data.currentHub, hubName) == 0 &&
            strcmp(cur->data.status, "Delivered") != 0 &&
            strcmp(cur->data.status, "Returned to Sender") != 0) {
            count++;
        }
        cur = cur->next;
    }
    printf("HUB=%s\n", hubName);
    printf("COUNT=%d\n", count);

    /* Second pass: print */
    cur = list;
    while (cur) {
        if (strcmp(cur->data.currentHub, hubName) == 0 &&
            strcmp(cur->data.status, "Delivered") != 0 &&
            strcmp(cur->data.status, "Returned to Sender") != 0) {
            printf("PARCEL|%s|%s|%s|%s|%s|%s\n",
                cur->data.trackingID,
                cur->data.priority,
                cur->data.sourceOffice,
                cur->data.destinationOffice,
                cur->data.status,
                cur->data.nextHub);
        }
        cur = cur->next;
    }

    freeParcelList(list);
    return 0;
}
