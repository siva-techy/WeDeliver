/* customer.c — v2 Customer portal: book pickup, list orders, list pickups */
#include "parcel.h"

/* ───────── Book a pickup from customer's home ───────── */
int cmdCustomerBookPickup(int argc, char *argv[]) {
    /* argv: cmd customerID senderName senderPhone pickupAddress city pincode
             receiverName receiverAddress receiverPhone destinationOffice
             parcelType weight priority preferredSlot scheduledDate */
    if (argc < 17) {
        fprintf(stderr, "ERROR|Not enough arguments for customer-book-pickup\n");
        return 1;
    }

    const char *customerID      = argv[2];
    const char *senderName      = argv[3];
    const char *senderPhone     = argv[4];
    const char *pickupAddress   = argv[5];
    const char *city            = argv[6];
    const char *pincode         = argv[7];
    const char *receiverName    = argv[8];
    const char *receiverAddress = argv[9];
    const char *receiverPhone   = argv[10];
    const char *destOffice      = argv[11];
    const char *parcelType      = argv[12];
    const char *weight          = argv[13];
    const char *priority        = argv[14];
    const char *preferredSlot   = argv[15];
    const char *scheduledDate   = argv[16];

    /* Validate customer exists */
    Customer *cust = findCustomerByID(customerID);
    if (!cust) {
        fprintf(stderr, "ERROR|Customer not found\n");
        return 1;
    }
    free(cust);

    /* Step 1: Create the parcel record */
    ParcelNode *list = loadAllParcels();
    Parcel p;
    memset(&p, 0, sizeof(p));

    generateTrackingID(list, p.trackingID);
    strncpy(p.senderName,        senderName,      MAX_FIELD-1);
    strncpy(p.senderAddress,     pickupAddress,    MAX_FIELD-1);
    strncpy(p.senderPhone,       senderPhone,     MAX_FIELD-1);
    strncpy(p.receiverName,      receiverName,    MAX_FIELD-1);
    strncpy(p.receiverAddress,   receiverAddress, MAX_FIELD-1);
    strncpy(p.receiverPhone,     receiverPhone,   MAX_FIELD-1);
    strncpy(p.sourceOffice,      city,            MAX_FIELD-1);
    strncpy(p.destinationOffice, destOffice,      MAX_FIELD-1);
    strncpy(p.currentHub,        "",              MAX_FIELD-1);
    strncpy(p.nextHub,           "",              MAX_FIELD-1);
    strncpy(p.parcelType,        parcelType,      MAX_FIELD-1);
    strncpy(p.weight,            weight,          MAX_FIELD-1);
    strncpy(p.priority,          priority,        MAX_FIELD-1);

    getCurrentDate(p.bookingDate);
    strncpy(p.deliveryDate, "", MAX_FIELD-1);

    /* Expected date: route-based or default */
    Route *route = findRouteForParcel(p.sourceOffice, p.destinationOffice);
    if (route) {
        strncpy(p.nextHub, route->hub1, MAX_FIELD-1);
        int days = atoi(route->estimatedDays);
        if (strcmp(p.priority, "Express") == 0 || strcmp(p.priority, "Emergency") == 0)
            days = days > 2 ? days - 1 : days;
        time_t t = time(NULL); t += days * 86400;
        struct tm *tm = localtime(&t);
        strftime(p.expectedDate, MAX_FIELD, "%Y-%m-%d", tm);
    } else {
        time_t t = time(NULL); t += 5 * 86400;
        struct tm *tm = localtime(&t);
        strftime(p.expectedDate, MAX_FIELD, "%Y-%m-%d", tm);
    }

    strncpy(p.status,           STATUS_PICKUP_REQUESTED, MAX_FIELD-1);
    strncpy(p.failedAttempts,   "0",        MAX_FIELD-1);
    strncpy(p.riskScore,        "Low",      MAX_FIELD-1);
    strncpy(p.paymentStatus,    "Pending",  MAX_FIELD-1);
    sprintf(p.qrText, "https://wedeliver.local/track/%s", p.trackingID);

    /* v2 fields */
    strncpy(p.bookingType,      "Pickup",   MAX_FIELD-1);
    strncpy(p.customerID,       customerID, MAX_FIELD-1);
    strncpy(p.assignedAgentID,  "NONE",     MAX_FIELD-1);

    if (!appendParcelToFile(&p)) {
        fprintf(stderr, "ERROR|Failed to save parcel\n");
        freeParcelList(list);
        return 1;
    }

    /* Step 2: Create pickup request with OTP */
    PickupRequest pk;
    memset(&pk, 0, sizeof(pk));
    sprintf(pk.pickupID, "PK%lu", (unsigned long)time(NULL));
    strncpy(pk.trackingID,      p.trackingID, MAX_FIELD-1);
    strncpy(pk.customerID,      customerID,   MAX_FIELD-1);
    strncpy(pk.pickupAddress,   pickupAddress,MAX_FIELD-1);
    strncpy(pk.city,            city,         MAX_FIELD-1);
    strncpy(pk.pincode,         pincode,      MAX_FIELD-1);
    strncpy(pk.preferredSlot,   preferredSlot,MAX_FIELD-1);
    strncpy(pk.scheduledDate,   scheduledDate,MAX_FIELD-1);

    /* Generate 6-digit OTP: simpleHash(pickupID) % 1000000 */
    unsigned long otpVal = simpleHash(pk.pickupID) % 1000000;
    sprintf(pk.pickupOTP, "%06lu", otpVal);

    strncpy(pk.pickupStatus,    "Requested", MAX_FIELD-1);
    strncpy(pk.assignedAgentID, "NONE",      MAX_FIELD-1);
    getCurrentTime(pk.scheduledTime);
    strncpy(pk.pickedUpTime,    "",          MAX_FIELD-1);

    if (!appendPickup(&pk)) {
        fprintf(stderr, "ERROR|Failed to save pickup request\n");
        freeParcelList(list);
        return 1;
    }

    /* Step 3: Timeline entry */
    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, p.trackingID, MAX_FIELD-1);
    strncpy(te.status, STATUS_PICKUP_REQUESTED, MAX_FIELD-1);
    strncpy(te.location, city, MAX_FIELD-1);
    getCurrentDate(te.date);
    getCurrentTime(te.time_str);
    appendTimelineEntry(&te);

    /* Step 4: Create notification with OTP */
    Notification notif;
    memset(&notif, 0, sizeof(notif));
    strncpy(notif.trackingID, p.trackingID, MAX_FIELD-1);
    strncpy(notif.senderPhone, senderPhone, MAX_FIELD-1);
    strncpy(notif.receiverPhone, receiverPhone, MAX_FIELD-1);
    sprintf(notif.message, "Pickup booked! OTP: %s. Share only with WeDeliver agent. Tracking: %s",
            pk.pickupOTP, p.trackingID);
    getCurrentDate(notif.date);
    getCurrentTime(notif.time_str);
    strncpy(notif.smsStatus, "Pending", MAX_FIELD-1);
    appendNotification(&notif);

    /* Output */
    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", p.trackingID);
    printf("PICKUP_ID=%s\n", pk.pickupID);
    printf("OTP=%s\n", pk.pickupOTP);
    printf("EXPECTED_DATE=%s\n", p.expectedDate);
    printf("SMS|%s|Your pickup has been booked! OTP: %s. Tracking ID: %s\n",
           senderPhone, pk.pickupOTP, p.trackingID);

    freeParcelList(list);
    return 0;
}

/* ───────── List customer's orders ───────── */
int cmdCustomerOrders(const char *customerID) {
    ParcelNode *list = loadAllParcels();
    printf("SUCCESS\n");

    int count = 0;
    ParcelNode *cur = list;
    while (cur) {
        if (strcmp(cur->data.customerID, customerID) == 0) count++;
        cur = cur->next;
    }
    printf("COUNT=%d\n", count);

    cur = list;
    while (cur) {
        if (strcmp(cur->data.customerID, customerID) == 0) {
            char line[MAX_LINE];
            parcelToLine(&cur->data, line);
            printf("PARCEL|%s\n", line);
        }
        cur = cur->next;
    }
    freeParcelList(list);
    return 0;
}

/* ───────── List customer's pickup requests ───────── */
int cmdCustomerPickups(const char *customerID) {
    int count = 0;
    PickupRequest *all = loadAllPickups(&count);
    printf("SUCCESS\n");

    int matched = 0;
    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].customerID, customerID) == 0) matched++;
        }
    }
    printf("COUNT=%d\n", matched);

    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].customerID, customerID) == 0) {
                printf("PICKUP|%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
                    all[i].pickupID, all[i].trackingID, all[i].pickupAddress,
                    all[i].city, all[i].scheduledDate, all[i].preferredSlot,
                    all[i].pickupStatus, all[i].assignedAgentID, all[i].pickupOTP);
            }
        }
        free(all);
    }
    return 0;
}
