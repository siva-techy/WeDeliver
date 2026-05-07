/* parcel.c — Parcel creation, linked list, display */
#include "parcel.h"

/* Find a parcel in a linked list by tracking ID */
ParcelNode *findParcelInList(ParcelNode *head, const char *trackingID) {
    ParcelNode *cur = head;
    while (cur) {
        if (strcmp(cur->data.trackingID, trackingID) == 0)
            return cur;
        cur = cur->next;
    }
    return NULL;
}

/* Generate a unique tracking ID: start at 100001, increment from max existing */
void generateTrackingID(ParcelNode *head, char *out) {
    long maxID = 100000;
    ParcelNode *cur = head;
    while (cur) {
        long id = atol(cur->data.trackingID);
        if (id > maxID) maxID = id;
        cur = cur->next;
    }
    sprintf(out, "%ld", maxID + 1);
}

/* Calculate expected delivery date by adding days to today */
static void calcExpectedDate(int extraDays, char *out) {
    time_t t = time(NULL);
    t += extraDays * 86400;
    struct tm *tm = localtime(&t);
    strftime(out, MAX_FIELD, "%Y-%m-%d", tm);
}

/* Compute a basic risk score based on address and phone quality */
static void computeBasicRisk(Parcel *p) {
    int score = 0;
    /* Check phone validity */
    if (strlen(p->senderPhone) != 10) score += 3;
    if (strlen(p->receiverPhone) != 10) score += 3;
    /* Check address length */
    if (strlen(p->senderAddress) < 15) score += 2;
    if (strlen(p->receiverAddress) < 15) score += 2;
    /* Fragile parcel */
    if (strcmp(p->parcelType, "Fragile") == 0) score += 1;
    /* Heavy weight */
    if (atof(p->weight) > 20.0) score += 1;

    if (score >= 5) strncpy(p->riskScore, "High", MAX_FIELD-1);
    else if (score >= 2) strncpy(p->riskScore, "Medium", MAX_FIELD-1);
    else strncpy(p->riskScore, "Low", MAX_FIELD-1);
}

/*
 * addParcel — called by main.c for the "add" command
 * argv layout (starting from argv[2]):
 *   senderName senderAddress senderPhone
 *   receiverName receiverAddress receiverPhone
 *   sourceOffice destinationOffice
 *   parcelType weight priority
 */
int addParcel(int argc, char *argv[]) {
    if (argc < 13) {
        fprintf(stderr, "ERROR|Not enough arguments for add command\n");
        return 1;
    }

    /* Load existing parcels to generate unique ID */
    ParcelNode *list = loadAllParcels();

    Parcel p;
    memset(&p, 0, sizeof(p));

    /* Generate tracking ID */
    generateTrackingID(list, p.trackingID);

    /* Copy fields from arguments */
    strncpy(p.senderName,        argv[2],  MAX_FIELD-1);
    strncpy(p.senderAddress,     argv[3],  MAX_FIELD-1);
    strncpy(p.senderPhone,       argv[4],  MAX_FIELD-1);
    strncpy(p.receiverName,      argv[5],  MAX_FIELD-1);
    strncpy(p.receiverAddress,   argv[6],  MAX_FIELD-1);
    strncpy(p.receiverPhone,     argv[7],  MAX_FIELD-1);
    strncpy(p.sourceOffice,      argv[8],  MAX_FIELD-1);
    strncpy(p.destinationOffice, argv[9],  MAX_FIELD-1);
    strncpy(p.parcelType,        argv[10], MAX_FIELD-1);
    strncpy(p.weight,            argv[11], MAX_FIELD-1);
    strncpy(p.priority,          argv[12], MAX_FIELD-1);

    /* Auto-populated fields */
    strncpy(p.currentHub, p.sourceOffice, MAX_FIELD-1);
    strncpy(p.status, "Booked", MAX_FIELD-1);
    strncpy(p.failedAttempts, "0", MAX_FIELD-1);
    strncpy(p.paymentStatus, "Pending", MAX_FIELD-1);

    /* v2 fields — default for counter booking */
    strncpy(p.bookingType, "Counter", MAX_FIELD-1);
    strncpy(p.customerID, "NONE", MAX_FIELD-1);
    strncpy(p.assignedAgentID, "NONE", MAX_FIELD-1);

    getCurrentDate(p.bookingDate);
    strncpy(p.deliveryDate, "", MAX_FIELD-1);

    /* Assign route and expected date */
    Route *route = findRouteForParcel(p.sourceOffice, p.destinationOffice);
    if (route) {
        strncpy(p.nextHub, route->hub1, MAX_FIELD-1);
        int days = atoi(route->estimatedDays);
        if (strcmp(p.priority, "Express") == 0 || strcmp(p.priority, "Emergency") == 0)
            days = days > 2 ? days - 1 : days;
        calcExpectedDate(days, p.expectedDate);
    } else {
        strncpy(p.nextHub, "", MAX_FIELD-1);
        calcExpectedDate(5, p.expectedDate); /* Default 5 days */
    }

    /* Risk score */
    computeBasicRisk(&p);

    /* QR text */
    sprintf(p.qrText, "https://wedeliver.local/track/%s", p.trackingID);

    /* Save to file */
    if (!appendParcelToFile(&p)) {
        fprintf(stderr, "ERROR|Failed to save parcel\n");
        freeParcelList(list);
        return 1;
    }

    /* Create initial timeline entry */
    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, p.trackingID, MAX_FIELD-1);
    strncpy(te.status, "Booked", MAX_FIELD-1);
    strncpy(te.location, p.sourceOffice, MAX_FIELD-1);
    getCurrentDate(te.date);
    getCurrentTime(te.time_str);
    appendTimelineEntry(&te);

    /* Create booking notification */
    createBookingNotification(&p);

    /* Print success output for Flask to parse */
    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", p.trackingID);
    printf("EXPECTED_DATE=%s\n", p.expectedDate);
    printf("RISK=%s\n", p.riskScore);

    freeParcelList(list);
    return 0;
}

/*
 * trackParcel — called by main.c for the "track" command
 * Prints parcel data line + timeline entries to stdout
 */
int trackParcel(const char *trackingID) {
    ParcelNode *list = loadAllParcels();
    ParcelNode *found = findParcelInList(list, trackingID);

    if (!found) {
        fprintf(stderr, "ERROR|Parcel not found for tracking ID: %s\n", trackingID);
        freeParcelList(list);
        return 1;
    }

    /* Print SUCCESS + parcel data as pipe-delimited line */
    printf("SUCCESS\n");
    char line[MAX_LINE];
    parcelToLine(&found->data, line);
    printf("%s\n", line);

    /* Load and print timeline (stack — latest first) */
    TimelineNode *timeline = loadTimelineForParcel(trackingID);
    printf("TIMELINE\n");
    TimelineNode *cur = timeline;
    while (cur) {
        printf("%s|%s|%s|%s|%s\n",
            cur->data.trackingID, cur->data.status,
            cur->data.location, cur->data.date, cur->data.time_str);
        cur = cur->next;
    }
    printf("TIMELINE_END\n");

    freeTimelineStack(timeline);
    freeParcelList(list);
    return 0;
}
