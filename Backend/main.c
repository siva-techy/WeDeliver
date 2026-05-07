/* main.c — Command router: receives argv from Flask subprocess, dispatches to modules */
#include "parcel.h"

/* ─── Filter helpers (Phase 3) ─── */

static int filterByLocation(const char *location) {
    ParcelNode *list = loadAllParcels();
    printf("SUCCESS\n");
    int count = 0;
    ParcelNode *cur = list;
    while (cur) {
        if (strstr(cur->data.destinationOffice, location) != NULL ||
            strstr(cur->data.currentHub, location) != NULL ||
            strstr(cur->data.receiverAddress, location) != NULL) {
            count++;
        }
        cur = cur->next;
    }
    printf("COUNT=%d\n", count);
    cur = list;
    while (cur) {
        if (strstr(cur->data.destinationOffice, location) != NULL ||
            strstr(cur->data.currentHub, location) != NULL ||
            strstr(cur->data.receiverAddress, location) != NULL) {
            char line[MAX_LINE];
            parcelToLine(&cur->data, line);
            printf("PARCEL|%s\n", line);
        }
        cur = cur->next;
    }
    freeParcelList(list);
    return 0;
}

static int filterByDate(const char *date) {
    ParcelNode *list = loadAllParcels();
    printf("SUCCESS\n");
    int count = 0;
    ParcelNode *cur = list;
    while (cur) {
        if (strcmp(cur->data.bookingDate, date) == 0 ||
            strcmp(cur->data.deliveryDate, date) == 0) {
            count++;
        }
        cur = cur->next;
    }
    printf("COUNT=%d\n", count);
    cur = list;
    while (cur) {
        if (strcmp(cur->data.bookingDate, date) == 0 ||
            strcmp(cur->data.deliveryDate, date) == 0) {
            char line[MAX_LINE];
            parcelToLine(&cur->data, line);
            printf("PARCEL|%s\n", line);
        }
        cur = cur->next;
    }
    freeParcelList(list);
    return 0;
}

static int filterByLocationDate(const char *location, const char *date) {
    ParcelNode *list = loadAllParcels();
    printf("SUCCESS\n");
    int count = 0;
    ParcelNode *cur = list;
    while (cur) {
        int locMatch = (strstr(cur->data.destinationOffice, location) != NULL ||
                        strstr(cur->data.currentHub, location) != NULL ||
                        strstr(cur->data.receiverAddress, location) != NULL);
        int dateMatch = (strcmp(cur->data.bookingDate, date) == 0 ||
                         strcmp(cur->data.deliveryDate, date) == 0);
        if (locMatch && dateMatch) count++;
        cur = cur->next;
    }
    printf("COUNT=%d\n", count);
    cur = list;
    while (cur) {
        int locMatch = (strstr(cur->data.destinationOffice, location) != NULL ||
                        strstr(cur->data.currentHub, location) != NULL ||
                        strstr(cur->data.receiverAddress, location) != NULL);
        int dateMatch = (strcmp(cur->data.bookingDate, date) == 0 ||
                         strcmp(cur->data.deliveryDate, date) == 0);
        if (locMatch && dateMatch) {
            char line[MAX_LINE];
            parcelToLine(&cur->data, line);
            printf("PARCEL|%s\n", line);
        }
        cur = cur->next;
    }
    freeParcelList(list);
    return 0;
}

static int recordFailedDelivery(const char *trackingID, const char *reason, const char *date) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found: %s\n", trackingID);
        return 1;
    }

    int attempts = atoi(p->failedAttempts) + 1;
    sprintf(p->failedAttempts, "%d", attempts);

    char suggestedAction[MAX_FIELD] = {0};
    if (attempts >= MAX_DELIVERY_ATTEMPTS) {
        strncpy(p->status, "Returned to Sender", MAX_FIELD-1);
        strncpy(suggestedAction, "Return to sender", MAX_FIELD-1);
    } else {
        strncpy(p->status, "Failed Delivery", MAX_FIELD-1);
        if (attempts == 1)
            strncpy(suggestedAction, "Reattempt delivery", MAX_FIELD-1);
        else
            strncpy(suggestedAction, "Contact receiver before reattempt", MAX_FIELD-1);
    }

    updateParcelInFile(p);

    FailedDelivery fd;
    memset(&fd, 0, sizeof(fd));
    strncpy(fd.trackingID, trackingID, MAX_FIELD-1);
    strncpy(fd.reason, reason, MAX_FIELD-1);
    sprintf(fd.attemptNo, "%d", attempts);
    strncpy(fd.date, date, MAX_FIELD-1);
    strncpy(fd.suggestedAction, suggestedAction, MAX_FIELD-1);
    appendFailedDelivery(&fd);

    /* Timeline entry */
    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, trackingID, MAX_FIELD-1);
    strncpy(te.status, p->status, MAX_FIELD-1);
    strncpy(te.location, p->currentHub, MAX_FIELD-1);
    strncpy(te.date, date, MAX_FIELD-1);
    getCurrentTime(te.time_str);
    appendTimelineEntry(&te);

    createStatusNotification(p, p->status);

    printf("SUCCESS\n");
    printf("FAILED_ATTEMPT=%d\n", attempts);
    printf("ACTION=%s\n", suggestedAction);
    printf("STATUS=%s\n", p->status);

    free(p);
    return 0;
}

/* ─── Dashboard stats helper ─── */
static int getDashboardStats(void) {
    ParcelNode *list = loadAllParcels();
    int total = 0, delivered = 0, pending = 0, failed = 0, highRisk = 0;
    ParcelNode *cur = list;
    while (cur) {
        total++;
        if (strcmp(cur->data.status, "Delivered") == 0) delivered++;
        else if (strcmp(cur->data.status, "Failed Delivery") == 0) failed++;
        else pending++;
        if (strcmp(cur->data.riskScore, "High") == 0) highRisk++;
        cur = cur->next;
    }
    printf("SUCCESS\n");
    printf("TOTAL=%d\n", total);
    printf("DELIVERED=%d\n", delivered);
    printf("PENDING=%d\n", pending);
    printf("FAILED=%d\n", failed);
    printf("HIGH_RISK=%d\n", highRisk);
    freeParcelList(list);
    return 0;
}

/* ─── List all hubs ─── */
static int listHubs(void) {
    int count = 0;
    Hub *hubs = loadHubs(&count);
    printf("SUCCESS\n");
    printf("COUNT=%d\n", count);
    for (int i = 0; i < count; i++) {
        printf("HUB|%s|%s|%s|%s\n",
            hubs[i].hubID, hubs[i].hubName, hubs[i].city, hubs[i].hubType);
    }
    if (hubs) free(hubs);
    return 0;
}

/* ─── MAIN ─── */
int main(int argc, char *argv[]) {
    ensureDataDir();

    if (argc < 2) {
        fprintf(stderr, "ERROR|No command provided\n");
        return 1;
    }

    const char *cmd = argv[1];

    /* Phase 1 commands */
    if (strcmp(cmd, "add") == 0) {
        return addParcel(argc, argv);
    }
    if (strcmp(cmd, "track") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        return trackParcel(argv[2]);
    }
    if (strcmp(cmd, "login") == 0 || strcmp(cmd, "staff-login") == 0) {
        if (argc < 4) { fprintf(stderr, "ERROR|Username and password required\n"); return 1; }
        char role[MAX_FIELD] = {0};
        char name[MAX_FIELD] = {0};
        if (validateStaffLogin(argv[2], argv[3], role, name)) {
            printf("SUCCESS\n");
            printf("ROLE=%s\n", role);
            printf("NAME=%s\n", name);
            printf("ID=%s\n", argv[2]);
        } else {
            fprintf(stderr, "ERROR|Invalid credentials\n");
            return 1;
        }
        return 0;
    }
    if (strcmp(cmd, "customer-login") == 0) {
        if (argc < 4) { fprintf(stderr, "ERROR|Email and password required\n"); return 1; }
        char customerID[MAX_FIELD] = {0};
        char name[MAX_FIELD] = {0};
        if (validateCustomerLogin(argv[2], argv[3], customerID, name)) {
            printf("SUCCESS\n");
            printf("CUSTOMER_ID=%s\n", customerID);
            printf("NAME=%s\n", name);
        } else {
            fprintf(stderr, "ERROR|Invalid credentials\n");
            return 1;
        }
        return 0;
    }
    if (strcmp(cmd, "agent-login") == 0) {
        if (argc < 4) { fprintf(stderr, "ERROR|Phone and password required\n"); return 1; }
        char agentID[MAX_FIELD] = {0};
        char name[MAX_FIELD] = {0};
        if (validateAgentLogin(argv[2], argv[3], agentID, name)) {
            printf("SUCCESS\n");
            printf("AGENT_ID=%s\n", agentID);
            printf("NAME=%s\n", name);
        } else {
            fprintf(stderr, "ERROR|Invalid credentials\n");
            return 1;
        }
        return 0;
    }
    if (strcmp(cmd, "customer-register") == 0) {
        return cmdRegisterCustomer(argc, argv);
    }

    /* Phase 5 — Customer portal commands */
    if (strcmp(cmd, "customer-book-pickup") == 0) {
        return cmdCustomerBookPickup(argc, argv);
    }
    if (strcmp(cmd, "customer-orders") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Customer ID required\n"); return 1; }
        return cmdCustomerOrders(argv[2]);
    }
    if (strcmp(cmd, "customer-pickups") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Customer ID required\n"); return 1; }
        return cmdCustomerPickups(argv[2]);
    }

    /* Phase 6 — Agent portal commands */
    if (strcmp(cmd, "agent-pickups") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Agent ID required\n"); return 1; }
        return cmdAgentPickups(argv[2]);
    }
    if (strcmp(cmd, "agent-deliveries") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Agent ID required\n"); return 1; }
        return cmdAgentDeliveries(argv[2]);
    }
    if (strcmp(cmd, "confirm-pickup-otp") == 0) {
        if (argc < 5) { fprintf(stderr, "ERROR|Usage: confirm-pickup-otp <pickupID> <agentID> <otp>\n"); return 1; }
        return cmdConfirmPickupOTP(argv[2], argv[3], argv[4]);
    }
    if (strcmp(cmd, "agent-hub-handoff") == 0) {
        if (argc < 5) { fprintf(stderr, "ERROR|Usage: agent-hub-handoff <trackingID> <agentID> <hubName>\n"); return 1; }
        return cmdAgentHubHandoff(argv[2], argv[3], argv[4]);
    }
    if (strcmp(cmd, "agent-delivered") == 0) {
        if (argc < 4) { fprintf(stderr, "ERROR|Usage: agent-delivered <trackingID> <agentID>\n"); return 1; }
        return cmdAgentDelivered(argv[2], argv[3]);
    }
    if (strcmp(cmd, "agent-failed") == 0) {
        if (argc < 5) { fprintf(stderr, "ERROR|Usage: agent-failed <trackingID> <agentID> <reason>\n"); return 1; }
        return cmdAgentFailed(argv[2], argv[3], argv[4]);
    }
    if (strcmp(cmd, "assign-agent") == 0) {
        if (argc < 4) { fprintf(stderr, "ERROR|Usage: assign-agent <pickupID> <agentID>\n"); return 1; }
        return cmdAssignAgent(argv[2], argv[3]);
    }
    if (strcmp(cmd, "list-pickups") == 0) {
        return cmdListPendingPickups();
    }
    if (strcmp(cmd, "list-agents") == 0) {
        return cmdListAgents();
    }

    if (strcmp(cmd, "dashboard") == 0) {
        return getDashboardStats();
    }

    /* Phase 2 commands */
    if (strcmp(cmd, "update-status") == 0) {
        if (argc < 7) {
            fprintf(stderr, "ERROR|Usage: update-status <trackingID> <status> <location> <date> <time>\n");
            return 1;
        }
        return updateParcelStatus(argv[2], argv[3], argv[4], argv[5], argv[6]);
    }

    /* Phase 3 commands */
    if (strcmp(cmd, "dispatch-add") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        return addToDispatch(argv[2]);
    }
    if (strcmp(cmd, "dispatch-list") == 0) {
        return displayDispatch();
    }
    if (strcmp(cmd, "dispatch-process") == 0) {
        return processNextDispatch();
    }
    if (strcmp(cmd, "hub-list") == 0) {
        return listHubs();
    }
    if (strcmp(cmd, "hub-queue") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Hub name required\n"); return 1; }
        return displayHubQueue(argv[2]);
    }
    if (strcmp(cmd, "move-next-hub") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        return moveParcelToNextHub(argv[2]);
    }
    if (strcmp(cmd, "filter-location") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Location required\n"); return 1; }
        return filterByLocation(argv[2]);
    }
    if (strcmp(cmd, "filter-date") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Date required\n"); return 1; }
        return filterByDate(argv[2]);
    }
    if (strcmp(cmd, "filter-location-date") == 0) {
        if (argc < 4) { fprintf(stderr, "ERROR|Location and date required\n"); return 1; }
        return filterByLocationDate(argv[2], argv[3]);
    }
    if (strcmp(cmd, "failed") == 0) {
        if (argc < 5) { fprintf(stderr, "ERROR|Usage: failed <trackingID> <reason> <date>\n"); return 1; }
        return recordFailedDelivery(argv[2], argv[3], argv[4]);
    }
    if (strcmp(cmd, "hub-route") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        Parcel *p = searchParcelByID(argv[2]);
        if (!p) { fprintf(stderr, "ERROR|Parcel not found\n"); return 1; }
        Route *r = findRouteForParcel(p->sourceOffice, p->destinationOffice);
        if (!r) { fprintf(stderr, "ERROR|No route found\n"); free(p); return 1; }
        printf("SUCCESS\n");
        printf("ROUTE=%s|%s|%s|%s|%s|%s|%s\n",
            r->routeID, r->sourceOffice, r->destinationOffice,
            r->hub1, r->hub2, r->hub3, r->estimatedDays);
        free(p);
        return 0;
    }

    /* Phase 4 commands — Payment and QR */
    if (strcmp(cmd, "calculate-charge") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        return cmdCalculateCharge(argv[2]);
    }
    if (strcmp(cmd, "payment-success") == 0) {
        return cmdPaymentSuccess(argc, argv);
    }
    if (strcmp(cmd, "qr") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        return cmdGetQR(argv[2]);
    }

    /* Phase 5 commands — Analytics, Risk, Fraud */
    if (strcmp(cmd, "analytics") == 0) {
        return cmdAnalytics();
    }
    if (strcmp(cmd, "heatmap") == 0) {
        return cmdHeatmap();
    }
    if (strcmp(cmd, "risk") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        return cmdRiskScore(argv[2]);
    }
    if (strcmp(cmd, "fraud-check") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Sender phone required\n"); return 1; }
        return cmdFraudCheck(argv[2]);
    }
    if (strcmp(cmd, "fraud-alerts") == 0) {
        return cmdFraudAlerts();
    }

    /* Notifications */
    if (strcmp(cmd, "notifications") == 0) {
        if (argc < 3) { fprintf(stderr, "ERROR|Tracking ID required\n"); return 1; }
        ensureFileExists(NOTIFICATIONS_FILE);
        FILE *nf = fopen(NOTIFICATIONS_FILE, "r");
        printf("SUCCESS\n");
        if (!nf) { printf("COUNT=0\n"); return 0; }
        char line[MAX_LINE];
        int ct = 0;
        while (fgets(line, MAX_LINE, nf)) {
            if (strstr(line, argv[2]) != NULL) ct++;
        }
        rewind(nf);
        printf("COUNT=%d\n", ct);
        while (fgets(line, MAX_LINE, nf)) {
            if (strstr(line, argv[2]) != NULL) {
                char *nl = strchr(line, '\n'); if (nl) *nl = '\0';
                printf("NOTIF|%s\n", line);
            }
        }
        fclose(nf);
        return 0;
    }

    fprintf(stderr, "ERROR|Unknown command: %s\n", cmd);
    return 1;
}
