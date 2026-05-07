/* notification.c — Notification message creation, writes to notifications.txt, prints SMS to stdout */
#include "parcel.h"

static void sendNotification(Parcel *p, const char *message) {
    Notification notif;
    memset(&notif, 0, sizeof(notif));

    strncpy(notif.trackingID, p->trackingID, MAX_FIELD-1);
    strncpy(notif.senderPhone, p->senderPhone, MAX_FIELD-1);
    strncpy(notif.receiverPhone, p->receiverPhone, MAX_FIELD-1);
    strncpy(notif.message, message, MAX_LINE-1);
    getCurrentDate(notif.date);
    getCurrentTime(notif.time_str);
    strncpy(notif.smsStatus, "Pending", MAX_FIELD-1);

    appendNotification(&notif);

    /* Print SMS text to stdout so Flask can capture it */
    printf("SMS|%s|%s\n", p->senderPhone, message);
    printf("SMS|%s|%s\n", p->receiverPhone, message);
}

void createBookingNotification(Parcel *p) {
    char msg[MAX_LINE];
    sprintf(msg, "Dear %s, your parcel %s to %s has been booked successfully. "
                 "Tracking ID: %s. Expected delivery: %s.",
            p->senderName, p->trackingID, p->destinationOffice,
            p->trackingID, p->expectedDate);
    sendNotification(p, msg);
}

void createStatusNotification(Parcel *p, const char *newStatus) {
    char msg[MAX_LINE];

    if (strcmp(newStatus, "Reached Destination Office") == 0) {
        sprintf(msg, "Parcel %s has reached the destination office at %s. "
                     "It will be out for delivery soon.",
                p->trackingID, p->destinationOffice);
    } else if (strcmp(newStatus, "Out for Delivery") == 0) {
        sprintf(msg, "Parcel %s is now out for delivery to %s.",
                p->trackingID, p->receiverAddress);
    } else if (strcmp(newStatus, "Delivered") == 0) {
        sprintf(msg, "Parcel %s has been delivered successfully to %s.",
                p->trackingID, p->receiverName);
    } else if (strcmp(newStatus, "Failed Delivery") == 0) {
        sprintf(msg, "Delivery of parcel %s has failed. Attempt %s. "
                     "We will reattempt delivery.",
                p->trackingID, p->failedAttempts);
    } else if (strcmp(newStatus, "Returned to Sender") == 0) {
        sprintf(msg, "Parcel %s could not be delivered and is being returned to sender %s.",
                p->trackingID, p->senderName);
    } else {
        sprintf(msg, "Parcel %s status updated to: %s. Current location: %s.",
                p->trackingID, newStatus, p->currentHub);
    }

    sendNotification(p, msg);
}
