/* analytics.c — Reports, counts, heatmap data */
#include "parcel.h"

/* Command: analytics — compute all stats */
int cmdAnalytics(void) {
    ParcelNode *list = loadAllParcels();
    int total = 0, delivered = 0, failed = 0, pending = 0, highRisk = 0;
    int payCompleted = 0, payPending = 0;
    double totalCollected = 0.0;

    /* Location counts (simple: track top destinations) */
    char locations[100][MAX_FIELD];
    int locCounts[100];
    int locTotal = 0;

    /* Date counts */
    char dates[100][MAX_FIELD];
    int dateCounts[100];
    int dateTotal = 0;

    /* Hub load */
    char hubNames[50][MAX_FIELD];
    int hubCounts[50];
    int hubTotal = 0;

    memset(locCounts, 0, sizeof(locCounts));
    memset(dateCounts, 0, sizeof(dateCounts));
    memset(hubCounts, 0, sizeof(hubCounts));

    ParcelNode *cur = list;
    while (cur) {
        total++;
        Parcel *p = &cur->data;

        if (strcmp(p->status, "Delivered") == 0) delivered++;
        else if (strcmp(p->status, "Failed Delivery") == 0 ||
                 strcmp(p->status, "Returned to Sender") == 0) failed++;
        else pending++;

        if (strcmp(p->riskScore, "High") == 0) highRisk++;
        if (strcmp(p->paymentStatus, "Completed") == 0) payCompleted++;
        else payPending++;

        /* Location-wise: destination office */
        int found = 0;
        for (int i = 0; i < locTotal; i++) {
            if (strcmp(locations[i], p->destinationOffice) == 0) {
                locCounts[i]++;
                found = 1;
                break;
            }
        }
        if (!found && locTotal < 100) {
            strncpy(locations[locTotal], p->destinationOffice, MAX_FIELD - 1);
            locCounts[locTotal] = 1;
            locTotal++;
        }

        /* Date-wise: booking date */
        found = 0;
        for (int i = 0; i < dateTotal; i++) {
            if (strcmp(dates[i], p->bookingDate) == 0) {
                dateCounts[i]++;
                found = 1;
                break;
            }
        }
        if (!found && dateTotal < 100) {
            strncpy(dates[dateTotal], p->bookingDate, MAX_FIELD - 1);
            dateCounts[dateTotal] = 1;
            dateTotal++;
        }

        /* Hub load: current hub */
        if (strlen(p->currentHub) > 0 && strcmp(p->status, "Delivered") != 0 &&
            strcmp(p->status, "Returned to Sender") != 0) {
            found = 0;
            for (int i = 0; i < hubTotal; i++) {
                if (strcmp(hubNames[i], p->currentHub) == 0) {
                    hubCounts[i]++;
                    found = 1;
                    break;
                }
            }
            if (!found && hubTotal < 50) {
                strncpy(hubNames[hubTotal], p->currentHub, MAX_FIELD - 1);
                hubCounts[hubTotal] = 1;
                hubTotal++;
            }
        }

        cur = cur->next;
    }

    /* Read payments.txt for total collected */
    ensureFileExists(PAYMENTS_FILE);
    FILE *pf = fopen(PAYMENTS_FILE, "r");
    if (pf) {
        char line[MAX_LINE];
        while (fgets(line, MAX_LINE, pf)) {
            char fields[9][MAX_FIELD];
            memset(fields, 0, sizeof(fields));
            if (splitByPipe(line, fields, 9) >= 3) {
                totalCollected += atof(fields[2]);
            }
        }
        fclose(pf);
    }

    /* Read fraud_alerts.txt for count */
    int fraudCount = 0;
    ensureFileExists(FRAUD_FILE);
    FILE *ff = fopen(FRAUD_FILE, "r");
    if (ff) {
        char line[MAX_LINE];
        while (fgets(line, MAX_LINE, ff)) {
            if (strlen(trimWhitespace(line)) > 0) fraudCount++;
        }
        fclose(ff);
    }

    /* Output */
    printf("SUCCESS\n");
    printf("TOTAL=%d\n", total);
    printf("DELIVERED=%d\n", delivered);
    printf("FAILED=%d\n", failed);
    printf("PENDING=%d\n", pending);
    printf("HIGH_RISK=%d\n", highRisk);
    printf("PAY_COMPLETED=%d\n", payCompleted);
    printf("PAY_PENDING=%d\n", payPending);
    printf("TOTAL_COLLECTED=%.2f\n", totalCollected);
    printf("FRAUD_ALERTS=%d\n", fraudCount);

    /* Location data */
    for (int i = 0; i < locTotal; i++) {
        printf("LOC|%s|%d\n", locations[i], locCounts[i]);
    }

    /* Date data */
    for (int i = 0; i < dateTotal; i++) {
        printf("DATE|%s|%d\n", dates[i], dateCounts[i]);
    }

    /* Hub data */
    for (int i = 0; i < hubTotal; i++) {
        printf("HUBLOAD|%s|%d\n", hubNames[i], hubCounts[i]);
    }

    freeParcelList(list);
    return 0;
}

/* Command: heatmap — delivery density per destination */
int cmdHeatmap(void) {
    ParcelNode *list = loadAllParcels();

    char locations[100][MAX_FIELD];
    int delivered[100], total_pkg[100], failedC[100];
    int locTotal = 0;
    memset(delivered, 0, sizeof(delivered));
    memset(total_pkg, 0, sizeof(total_pkg));
    memset(failedC, 0, sizeof(failedC));

    ParcelNode *cur = list;
    while (cur) {
        Parcel *p = &cur->data;
        int found = -1;
        for (int i = 0; i < locTotal; i++) {
            if (strcmp(locations[i], p->destinationOffice) == 0) { found = i; break; }
        }
        if (found < 0 && locTotal < 100) {
            found = locTotal;
            strncpy(locations[locTotal], p->destinationOffice, MAX_FIELD - 1);
            locTotal++;
        }
        if (found >= 0) {
            total_pkg[found]++;
            if (strcmp(p->status, "Delivered") == 0) delivered[found]++;
            if (strcmp(p->status, "Failed Delivery") == 0 ||
                strcmp(p->status, "Returned to Sender") == 0) failedC[found]++;
        }
        cur = cur->next;
    }

    printf("SUCCESS\n");
    printf("LOCATIONS=%d\n", locTotal);
    for (int i = 0; i < locTotal; i++) {
        printf("HEAT|%s|%d|%d|%d\n", locations[i], total_pkg[i], delivered[i], failedC[i]);
    }

    freeParcelList(list);
    return 0;
}
