/* payment.c — Charge calculation and payment record management */
#include "parcel.h"

/*
 * calculateCharge — Compute delivery charge based on:
 *   Base charge (50), weight (10/kg above 1kg), priority premium,
 *   hub/distance charge (20 per hub), fragile surcharge (30).
 */
double calculateCharge(Parcel *p) {
    double charge = 50.0; /* base charge */

    /* Weight charge: Rs 10 per kg above 1kg */
    double wt = atof(p->weight);
    if (wt > 1.0) charge += (wt - 1.0) * 10.0;

    /* Priority premium */
    if (strcmp(p->priority, "Emergency") == 0) charge += 100.0;
    else if (strcmp(p->priority, "Express") == 0) charge += 50.0;

    /* Hub/distance charge: count hubs in route */
    Route *r = findRouteForParcel(p->sourceOffice, p->destinationOffice);
    if (r) {
        int hubs = 0;
        if (strlen(r->hub1) > 0) hubs++;
        if (strlen(r->hub2) > 0) hubs++;
        if (strlen(r->hub3) > 0) hubs++;
        charge += hubs * 20.0;
    }

    /* Fragile handling surcharge */
    if (strcmp(p->parcelType, "Fragile") == 0) charge += 30.0;
    if (strcmp(p->parcelType, "Medical") == 0) charge += 40.0;

    return charge;
}

/* Command: calculate-charge <trackingID> */
int cmdCalculateCharge(const char *trackingID) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }
    double charge = calculateCharge(p);
    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", trackingID);
    printf("CHARGE=%.2f\n", charge);
    printf("SENDER=%s\n", p->senderName);
    printf("RECEIVER=%s\n", p->receiverName);
    printf("SOURCE=%s\n", p->sourceOffice);
    printf("DEST=%s\n", p->destinationOffice);
    printf("TYPE=%s\n", p->parcelType);
    printf("WEIGHT=%s\n", p->weight);
    printf("PRIORITY=%s\n", p->priority);
    free(p);
    return 0;
}

/* Command: payment-success <trackingID> <paymentID> <amount> <mode> <date> <time> <razorpayOrderID> <razorpayPaymentID> */
int cmdPaymentSuccess(int argc, char *argv[]) {
    if (argc < 10) {
        fprintf(stderr, "ERROR|Not enough arguments for payment-success\n");
        return 1;
    }
    const char *trackingID = argv[2];
    const char *paymentID  = argv[3];
    const char *amount     = argv[4];
    const char *mode       = argv[5];
    const char *date       = argv[6];
    const char *tstr       = argv[7];
    const char *rzpOrderID = argv[8];
    const char *rzpPayID   = argv[9];

    /* Update parcel payment status */
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }
    strncpy(p->paymentStatus, "Completed", MAX_FIELD - 1);
    strncpy(p->status, "Payment Completed", MAX_FIELD - 1);
    updateParcelInFile(p);

    /* Append payment record to payments.txt */
    ensureFileExists(PAYMENTS_FILE);
    FILE *f = fopen(PAYMENTS_FILE, "a");
    if (f) {
        fprintf(f, "%s|%s|%s|%s|Completed|%s|%s|%s|%s\n",
            paymentID, trackingID, amount, mode, date, tstr, rzpOrderID, rzpPayID);
        fclose(f);
    }

    /* Timeline entry */
    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, trackingID, MAX_FIELD - 1);
    strncpy(te.status, "Payment Completed", MAX_FIELD - 1);
    strncpy(te.location, p->sourceOffice, MAX_FIELD - 1);
    strncpy(te.date, date, MAX_FIELD - 1);
    strncpy(te.time_str, tstr, MAX_FIELD - 1);
    appendTimelineEntry(&te);

    /* Notification */
    createStatusNotification(p, "Payment Completed");

    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", trackingID);
    printf("PAYMENT_ID=%s\n", paymentID);
    printf("AMOUNT=%s\n", amount);
    printf("STATUS=Payment Completed\n");

    free(p);
    return 0;
}
