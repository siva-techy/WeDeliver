/* qr.c — QR tracking string/URL generation */
#include "parcel.h"

/* Command: qr <trackingID> — returns the QR tracking URL */
int cmdGetQR(const char *trackingID) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }
    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", trackingID);
    printf("QR_TEXT=%s\n", p->qrText);
    free(p);
    return 0;
}
