/* tracking.c — Status updates, timeline stack, transition validation */
#include "parcel.h"

/*
 * Allowed transitions table.
 * Each row: {current_status, allowed_next_status}
 */
typedef struct { const char *from; const char *to; } Transition;

static const Transition ALLOWED[] = {
    {"Booked",                     "Payment Completed"},
    {"Booked",                     "Moved to Source Hub"},
    {"Payment Pending",            "Payment Completed"},
    {"Payment Completed",          "Moved to Source Hub"},
    {"Moved to Source Hub",        "Reached Regional Hub"},
    {"Reached Regional Hub",      "Reached Sorting Hub"},
    {"Reached Sorting Hub",       "Reached Destination Hub"},
    {"Reached Destination Hub",   "Reached Destination Office"},
    {"Reached Destination Office", "Out for Delivery"},
    {"Out for Delivery",           "Delivered"},
    /* Any active → Failed */
    {"Booked",                     "Failed Delivery"},
    {"Payment Completed",          "Failed Delivery"},
    {"Moved to Source Hub",        "Failed Delivery"},
    {"Reached Regional Hub",      "Failed Delivery"},
    {"Reached Sorting Hub",       "Failed Delivery"},
    {"Reached Destination Hub",   "Failed Delivery"},
    {"Reached Destination Office", "Failed Delivery"},
    {"Out for Delivery",           "Failed Delivery"},
    /* Failed → reattempt or return */
    {"Failed Delivery",            "Out for Delivery"},
    {"Failed Delivery",            "Returned to Sender"},
    /* v2 — Pickup flow transitions */
    {"Pickup Requested",           "Pickup Assigned"},
    {"Pickup Assigned",            "Pickup In Progress"},
    {"Pickup Assigned",            "Collected from Customer"},
    {"Pickup In Progress",         "Collected from Customer"},
    {"Collected from Customer",    "Moved to Source Hub"},
    {"Pickup Requested",           "Failed Delivery"},
    {"Pickup Assigned",            "Failed Delivery"},
    {"Collected from Customer",    "Failed Delivery"},
    {NULL, NULL}
};

int isValidTransition(const char *currentStatus, const char *newStatus) {
    int i = 0;
    while (ALLOWED[i].from != NULL) {
        if (strcmp(ALLOWED[i].from, currentStatus) == 0 &&
            strcmp(ALLOWED[i].to, newStatus) == 0)
            return 1;
        i++;
    }
    return 0;
}

/*
 * updateParcelStatus — validates transition, updates parcel, appends timeline,
 * triggers notifications for key events.
 */
int updateParcelStatus(const char *trackingID, const char *newStatus,
                       const char *location, const char *date, const char *tstr) {
    /* Load the parcel */
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }

    /* Block editing delivered parcels */
    if (strcmp(p->status, "Delivered") == 0) {
        fprintf(stderr, "ERROR|Cannot modify delivered parcel without admin override\n");
        free(p);
        return 1;
    }

    /* Validate transition */
    if (!isValidTransition(p->status, newStatus)) {
        fprintf(stderr, "ERROR|Invalid status transition: %s -> %s\n", p->status, newStatus);
        free(p);
        return 1;
    }

    /* Use a local buffer for the effective status */
    char effectiveStatus[MAX_FIELD];
    strncpy(effectiveStatus, newStatus, MAX_FIELD - 1);
    effectiveStatus[MAX_FIELD - 1] = '\0';

    /* Check max failed attempts */
    if (strcmp(effectiveStatus, "Failed Delivery") == 0) {
        int attempts = atoi(p->failedAttempts) + 1;
        sprintf(p->failedAttempts, "%d", attempts);
        if (attempts >= MAX_DELIVERY_ATTEMPTS) {
            strncpy(effectiveStatus, "Returned to Sender", MAX_FIELD - 1);
        }
    }

    /* Update parcel fields */
    strncpy(p->status, effectiveStatus, MAX_FIELD - 1);
    if (strlen(location) > 0) {
        strncpy(p->currentHub, location, MAX_FIELD - 1);
    }

    /* Set delivery date if delivered */
    if (strcmp(effectiveStatus, "Delivered") == 0) {
        strncpy(p->deliveryDate, date, MAX_FIELD - 1);
    }

    /* Save updated parcel */
    updateParcelInFile(p);

    /* Append timeline entry */
    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, trackingID, MAX_FIELD - 1);
    strncpy(te.status, effectiveStatus, MAX_FIELD - 1);
    strncpy(te.location, location, MAX_FIELD - 1);
    strncpy(te.date, date, MAX_FIELD - 1);
    strncpy(te.time_str, tstr, MAX_FIELD - 1);
    appendTimelineEntry(&te);

    /* Create status notification */
    createStatusNotification(p, effectiveStatus);

    /* Print result */
    printf("SUCCESS\n");
    printf("STATUS_UPDATED=%s\n", effectiveStatus);
    printf("TRACKING_ID=%s\n", trackingID);

    free(p);
    return 0;
}
