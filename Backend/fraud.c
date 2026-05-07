/* fraud.c — Suspicious sender detection */
#include "parcel.h"

/* Command: fraud-check <senderPhone> */
int cmdFraudCheck(const char *senderPhone) {
    ParcelNode *list = loadAllParcels();
    if (!list) {
        printf("SUCCESS\nSUSPICION=Low Suspicion\nREASON=No parcels found\n");
        return 0;
    }

    char today[MAX_FIELD];
    getCurrentDate(today);

    int todayCount = 0;            /* parcels sent today by this phone */
    int totalFromSender = 0;
    int failedFromSender = 0;
    int highRiskFromSender = 0;

    /* Track unique receivers */
    char receivers[50][MAX_FIELD];
    int receiverCount = 0;

    /* Track addresses used with different sender names */
    char senderNames[20][MAX_FIELD];
    int nameCount = 0;

    ParcelNode *cur = list;
    while (cur) {
        Parcel *p = &cur->data;
        if (strcmp(p->senderPhone, senderPhone) == 0) {
            totalFromSender++;

            /* Count today's parcels */
            if (strcmp(p->bookingDate, today) == 0) todayCount++;

            /* Count failed */
            if (strcmp(p->status, "Failed Delivery") == 0 ||
                strcmp(p->status, "Returned to Sender") == 0)
                failedFromSender++;

            /* Count high risk */
            if (strcmp(p->riskScore, "High") == 0) highRiskFromSender++;

            /* Track unique receivers */
            int found = 0;
            for (int i = 0; i < receiverCount; i++) {
                if (strcmp(receivers[i], p->receiverPhone) == 0) { found = 1; break; }
            }
            if (!found && receiverCount < 50) {
                strncpy(receivers[receiverCount], p->receiverPhone, MAX_FIELD - 1);
                receiverCount++;
            }

            /* Track sender names */
            found = 0;
            for (int i = 0; i < nameCount; i++) {
                if (strcmp(senderNames[i], p->senderName) == 0) { found = 1; break; }
            }
            if (!found && nameCount < 20) {
                strncpy(senderNames[nameCount], p->senderName, MAX_FIELD - 1);
                nameCount++;
            }
        }
        cur = cur->next;
    }

    /* Evaluate suspicion */
    const char *level = "Low Suspicion";
    char reason[MAX_LINE] = {0};
    int suspScore = 0;

    if (todayCount >= 10) {
        suspScore += 3;
        strcat(reason, "10+ parcels sent today; ");
    }
    if (receiverCount >= 5) {
        suspScore += 2;
        strcat(reason, "5+ different receivers; ");
    }
    if (failedFromSender >= 3) {
        suspScore += 3;
        strcat(reason, "3+ failed deliveries; ");
    }
    if (highRiskFromSender >= 3) {
        suspScore += 2;
        strcat(reason, "3+ high-risk parcels; ");
    }
    if (nameCount >= 3) {
        suspScore += 2;
        strcat(reason, "3+ different sender names; ");
    }
    /* Check fake phone pattern */
    int allSame = 1;
    for (int i = 1; senderPhone[i]; i++) {
        if (senderPhone[i] != senderPhone[0]) { allSame = 0; break; }
    }
    if (allSame || strlen(senderPhone) != 10) {
        suspScore += 3;
        strcat(reason, "Invalid/fake phone pattern; ");
    }

    if (suspScore >= 5) level = "High Suspicion";
    else if (suspScore >= 2) level = "Medium Suspicion";

    /* Write alert if suspicious */
    if (suspScore >= 2) {
        ensureFileExists(FRAUD_FILE);
        FILE *f = fopen(FRAUD_FILE, "a");
        if (f) {
            static int alertCounter = 0;
            alertCounter++;
            fprintf(f, "FA%04d|%s|%s|%s|%s|%s|Review required\n",
                alertCounter,
                totalFromSender > 0 ? list->data.trackingID : "N/A",
                senderPhone,
                strlen(reason) > 0 ? reason : "Suspicious pattern",
                level, today);
            fclose(f);
        }
    }

    printf("SUCCESS\n");
    printf("PHONE=%s\n", senderPhone);
    printf("SUSPICION=%s\n", level);
    printf("SCORE=%d\n", suspScore);
    printf("TOTAL_SENT=%d\n", totalFromSender);
    printf("TODAY_COUNT=%d\n", todayCount);
    printf("UNIQUE_RECEIVERS=%d\n", receiverCount);
    printf("FAILED=%d\n", failedFromSender);
    printf("REASON=%s\n", strlen(reason) > 0 ? reason : "No suspicious patterns");

    freeParcelList(list);
    return 0;
}

/* Command: fraud-alerts — list all fraud alerts */
int cmdFraudAlerts(void) {
    ensureFileExists(FRAUD_FILE);
    FILE *f = fopen(FRAUD_FILE, "r");
    printf("SUCCESS\n");
    if (!f) { printf("COUNT=0\n"); return 0; }

    char line[MAX_LINE];
    int count = 0;
    /* First count */
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) > 0) count++;
    }
    rewind(f);

    printf("COUNT=%d\n", count);
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        printf("ALERT|%s\n", line);
    }
    fclose(f);
    return 0;
}
