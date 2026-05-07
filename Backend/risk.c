/* risk.c — Risk scoring and address quality checker */
#include "parcel.h"

static int isValidPhone(const char *phone) {
    if (strlen(phone) != 10) return 0;
    for (int i = 0; i < 10; i++) {
        if (phone[i] < '0' || phone[i] > '9') return 0;
    }
    /* Check fake patterns: all same digit, sequential */
    int allSame = 1;
    for (int i = 1; i < 10; i++) {
        if (phone[i] != phone[0]) { allSame = 0; break; }
    }
    if (allSame) return 0;
    return 1;
}

static int checkAddressQuality(const char *address) {
    int score = 0;
    if (strlen(address) < 15) score += 3;
    /* Check for pincode (6 consecutive digits) */
    int digitRun = 0, hasPincode = 0;
    for (int i = 0; address[i]; i++) {
        if (address[i] >= '0' && address[i] <= '9') {
            digitRun++;
            if (digitRun >= 6) hasPincode = 1;
        } else {
            digitRun = 0;
        }
    }
    if (!hasPincode) score += 2;
    if (strlen(address) < 25) score += 1;
    return score; /* higher = worse quality */
}

/* Command: risk <trackingID> — compute and return risk score */
int cmdRiskScore(const char *trackingID) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }

    int score = 0;
    char details[MAX_LINE] = {0};

    /* Phone validity */
    if (!isValidPhone(p->senderPhone)) {
        score += 3;
        strcat(details, "Invalid sender phone; ");
    }
    if (!isValidPhone(p->receiverPhone)) {
        score += 3;
        strcat(details, "Invalid receiver phone; ");
    }

    /* Address quality */
    int sAddrScore = checkAddressQuality(p->senderAddress);
    int rAddrScore = checkAddressQuality(p->receiverAddress);
    score += sAddrScore + rAddrScore;
    if (sAddrScore > 2) strcat(details, "Poor sender address; ");
    if (rAddrScore > 2) strcat(details, "Poor receiver address; ");

    /* Fragile parcel */
    if (strcmp(p->parcelType, "Fragile") == 0) {
        score += 1;
        strcat(details, "Fragile parcel; ");
    }

    /* Heavy weight */
    if (atof(p->weight) > 20.0) {
        score += 1;
        strcat(details, "Heavy parcel; ");
    }

    /* Previous failed attempts */
    if (atoi(p->failedAttempts) > 0) {
        score += atoi(p->failedAttempts) * 2;
        strcat(details, "Previous failed deliveries; ");
    }

    /* Payment pending */
    if (strcmp(p->paymentStatus, "Pending") == 0) {
        score += 1;
        strcat(details, "Payment pending; ");
    }

    /* Determine level */
    const char *level;
    if (score >= 6) level = "High";
    else if (score >= 3) level = "Medium";
    else level = "Low";

    /* Update parcel risk score if changed */
    if (strcmp(p->riskScore, level) != 0) {
        strncpy(p->riskScore, level, MAX_FIELD - 1);
        updateParcelInFile(p);
    }

    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", trackingID);
    printf("RISK=%s\n", level);
    printf("SCORE=%d\n", score);
    printf("DETAILS=%s\n", strlen(details) > 0 ? details : "No risk factors");

    free(p);
    return 0;
}
