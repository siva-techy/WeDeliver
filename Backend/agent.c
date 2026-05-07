/* agent.c — v2 Agent portal: pickups, OTP confirm, hub handoff, deliveries */
#include "parcel.h"

/* ───────── List agent's assigned pickups ───────── */
int cmdAgentPickups(const char *agentID) {
    int count = 0;
    PickupRequest *all = loadAllPickups(&count);
    printf("SUCCESS\n");

    int matched = 0;
    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].assignedAgentID, agentID) == 0 &&
                strcmp(all[i].pickupStatus, "Collected") != 0) matched++;
        }
    }
    printf("COUNT=%d\n", matched);

    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].assignedAgentID, agentID) == 0 &&
                strcmp(all[i].pickupStatus, "Collected") != 0) {
                printf("PICKUP|%s|%s|%s|%s|%s|%s|%s\n",
                    all[i].pickupID, all[i].trackingID,
                    all[i].pickupAddress, all[i].city,
                    all[i].scheduledDate, all[i].preferredSlot,
                    all[i].pickupStatus);
            }
        }
        free(all);
    }
    return 0;
}

/* ───────── List agent's delivery assignments ───────── */
int cmdAgentDeliveries(const char *agentID) {
    int count = 0;
    AgentAssignment *all = loadAllAssignments(&count);
    printf("SUCCESS\n");

    int matched = 0;
    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].agentID, agentID) == 0 &&
                strcmp(all[i].assignmentType, "Delivery") == 0 &&
                strcmp(all[i].status, "Completed") != 0) matched++;
        }
    }
    printf("COUNT=%d\n", matched);

    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].agentID, agentID) == 0 &&
                strcmp(all[i].assignmentType, "Delivery") == 0 &&
                strcmp(all[i].status, "Completed") != 0) {
                /* Get parcel info */
                Parcel *p = searchParcelByID(all[i].trackingID);
                if (p) {
                    printf("DELIVERY|%s|%s|%s|%s|%s|%s\n",
                        all[i].assignmentID, all[i].trackingID,
                        p->receiverName, p->receiverAddress,
                        p->receiverPhone, p->status);
                    free(p);
                }
            }
        }
        free(all);
    }
    return 0;
}

/* ───────── Confirm pickup with OTP ───────── */
int cmdConfirmPickupOTP(const char *pickupID, const char *agentID, const char *otp) {
    PickupRequest *pk = findPickupByID(pickupID);
    if (!pk) {
        fprintf(stderr, "ERROR|Pickup not found\n");
        return 1;
    }

    /* Phase 8: Check if pickup is locked due to too many OTP attempts */
    if (strcmp(pk->pickupStatus, "OTP Failed") == 0) {
        fprintf(stderr, "ERROR|Pickup locked after 3 wrong OTP attempts. Contact staff to reset.\n");
        free(pk);
        return 1;
    }

    /* Verify agent is assigned */
    if (strcmp(pk->assignedAgentID, agentID) != 0) {
        fprintf(stderr, "ERROR|You are not assigned to this pickup\n");
        free(pk);
        return 1;
    }

    /* Phase 8: Track OTP attempts — read counter from file */
    int otpAttempts = 0;
    char attemptFile[] = "data/otp_attempts.txt";
    ensureFileExists(attemptFile);
    FILE *af = fopen(attemptFile, "r");
    if (af) {
        char line[MAX_LINE];
        while (fgets(line, MAX_LINE, af)) {
            char id[MAX_FIELD]; int cnt;
            if (sscanf(line, "%[^|]|%d", id, &cnt) == 2 &&
                strcmp(id, pickupID) == 0) {
                otpAttempts = cnt;
            }
        }
        fclose(af);
    }

    /* Verify OTP */
    if (strcmp(pk->pickupOTP, otp) != 0) {
        otpAttempts++;
        /* Update attempt file */
        FILE *wf = fopen(attemptFile, "a");
        if (wf) { fprintf(wf, "%s|%d\n", pickupID, otpAttempts); fclose(wf); }

        if (otpAttempts >= 3) {
            strncpy(pk->pickupStatus, "OTP Failed", MAX_FIELD-1);
            updatePickup(pk);
            fprintf(stderr, "ERROR|OTP locked after 3 wrong attempts. Contact staff.\n");
        } else {
            fprintf(stderr, "ERROR|Invalid OTP. %d attempt(s) remaining.\n", 3 - otpAttempts);
        }
        free(pk);
        return 1;
    }

    /* Update pickup status */
    strncpy(pk->pickupStatus, "Collected", MAX_FIELD-1);
    getCurrentTime(pk->pickedUpTime);
    updatePickup(pk);

    /* Update parcel status */
    char date[MAX_FIELD], tstr[MAX_FIELD];
    getCurrentDate(date);
    getCurrentTime(tstr);
    updateParcelStatus(pk->trackingID, STATUS_COLLECTED, pk->city, date, tstr);

    /* Update parcel's assignedAgentID */
    Parcel *p = searchParcelByID(pk->trackingID);
    if (p) {
        strncpy(p->assignedAgentID, agentID, MAX_FIELD-1);
        updateParcelInFile(p);
        /* Notification */
        createStatusNotification(p, STATUS_COLLECTED);
        free(p);
    }

    printf("SUCCESS\n");
    printf("PICKUP_ID=%s\n", pk->pickupID);
    printf("TRACKING_ID=%s\n", pk->trackingID);
    printf("STATUS=Collected\n");
    printf("SMS|%s|Your parcel has been collected by our agent. Tracking: %s\n",
           pk->customerID, pk->trackingID);

    free(pk);
    return 0;
}

/* ───────── Agent hub handoff ───────── */
int cmdAgentHubHandoff(const char *trackingID, const char *agentID, const char *hubName) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found\n");
        return 1;
    }

    /* Update parcel: currentHub, status */
    strncpy(p->currentHub, hubName, MAX_FIELD-1);
    strncpy(p->status, "Moved to Source Hub", MAX_FIELD-1);
    updateParcelInFile(p);

    /* Timeline */
    char date[MAX_FIELD], tstr[MAX_FIELD];
    getCurrentDate(date);
    getCurrentTime(tstr);

    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, trackingID, MAX_FIELD-1);
    strncpy(te.status, "Moved to Source Hub", MAX_FIELD-1);
    strncpy(te.location, hubName, MAX_FIELD-1);
    strncpy(te.date, date, MAX_FIELD-1);
    strncpy(te.time_str, tstr, MAX_FIELD-1);
    appendTimelineEntry(&te);

    /* Assign route if not already done */
    assignRouteToParcel(p);

    createStatusNotification(p, "Moved to Source Hub");

    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", trackingID);
    printf("HUB=%s\n", hubName);
    printf("STATUS=Moved to Source Hub\n");

    free(p);
    return 0;
}

/* ───────── Mark delivery complete ───────── */
int cmdAgentDelivered(const char *trackingID, const char *agentID) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found\n");
        return 1;
    }

    strncpy(p->status, "Delivered", MAX_FIELD-1);
    getCurrentDate(p->deliveryDate);
    updateParcelInFile(p);

    /* Timeline */
    char date[MAX_FIELD], tstr[MAX_FIELD];
    getCurrentDate(date);
    getCurrentTime(tstr);

    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, trackingID, MAX_FIELD-1);
    strncpy(te.status, "Delivered", MAX_FIELD-1);
    strncpy(te.location, p->destinationOffice, MAX_FIELD-1);
    strncpy(te.date, date, MAX_FIELD-1);
    strncpy(te.time_str, tstr, MAX_FIELD-1);
    appendTimelineEntry(&te);

    /* Increment agent delivery count */
    Agent *a = findAgentByID(agentID);
    if (a) {
        int cnt = atoi(a->totalDeliveries) + 1;
        sprintf(a->totalDeliveries, "%d", cnt);
        updateAgent(a);
        free(a);
    }

    createStatusNotification(p, "Delivered");

    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", trackingID);
    printf("STATUS=Delivered\n");

    free(p);
    return 0;
}

/* ───────── Mark delivery failed ───────── */
int cmdAgentFailed(const char *trackingID, const char *agentID, const char *reason) {
    Parcel *p = searchParcelByID(trackingID);
    if (!p) {
        fprintf(stderr, "ERROR|Parcel not found\n");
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
        strncpy(suggestedAction, "Reattempt delivery", MAX_FIELD-1);
    }
    updateParcelInFile(p);

    /* Failed delivery record */
    FailedDelivery fd;
    memset(&fd, 0, sizeof(fd));
    strncpy(fd.trackingID, trackingID, MAX_FIELD-1);
    strncpy(fd.reason, reason, MAX_FIELD-1);
    sprintf(fd.attemptNo, "%d", attempts);
    getCurrentDate(fd.date);
    strncpy(fd.suggestedAction, suggestedAction, MAX_FIELD-1);
    appendFailedDelivery(&fd);

    /* Timeline */
    char date[MAX_FIELD], tstr[MAX_FIELD];
    getCurrentDate(date);
    getCurrentTime(tstr);

    TimelineEntry te;
    memset(&te, 0, sizeof(te));
    strncpy(te.trackingID, trackingID, MAX_FIELD-1);
    strncpy(te.status, p->status, MAX_FIELD-1);
    strncpy(te.location, p->currentHub, MAX_FIELD-1);
    strncpy(te.date, date, MAX_FIELD-1);
    strncpy(te.time_str, tstr, MAX_FIELD-1);
    appendTimelineEntry(&te);

    createStatusNotification(p, p->status);

    printf("SUCCESS\n");
    printf("TRACKING_ID=%s\n", trackingID);
    printf("ATTEMPTS=%d\n", attempts);
    printf("ACTION=%s\n", suggestedAction);
    printf("STATUS=%s\n", p->status);

    free(p);
    return 0;
}

/* ───────── Assign agent to pickup (staff action) ───────── */
int cmdAssignAgent(const char *pickupID, const char *agentID) {
    PickupRequest *pk = findPickupByID(pickupID);
    if (!pk) {
        fprintf(stderr, "ERROR|Pickup not found\n");
        return 1;
    }

    /* Check not already assigned */
    if (strcmp(pk->assignedAgentID, "NONE") != 0) {
        fprintf(stderr, "ERROR|Pickup already assigned to agent %s\n", pk->assignedAgentID);
        free(pk);
        return 1;
    }

    /* Verify agent exists */
    Agent *a = findAgentByID(agentID);
    if (!a) {
        fprintf(stderr, "ERROR|Agent not found\n");
        free(pk);
        return 1;
    }
    free(a);

    /* Update pickup */
    strncpy(pk->assignedAgentID, agentID, MAX_FIELD-1);
    strncpy(pk->pickupStatus, "Assigned", MAX_FIELD-1);
    updatePickup(pk);

    /* Update parcel status */
    char date[MAX_FIELD], tstr[MAX_FIELD];
    getCurrentDate(date);
    getCurrentTime(tstr);
    updateParcelStatus(pk->trackingID, STATUS_PICKUP_ASSIGNED, pk->city, date, tstr);

    /* Create assignment record */
    AgentAssignment asgn;
    memset(&asgn, 0, sizeof(asgn));
    sprintf(asgn.assignmentID, "ASGN%lu", (unsigned long)time(NULL));
    strncpy(asgn.agentID, agentID, MAX_FIELD-1);
    strncpy(asgn.trackingID, pk->trackingID, MAX_FIELD-1);
    strncpy(asgn.assignmentType, "Pickup", MAX_FIELD-1);
    getCurrentDate(asgn.assignedDate);
    getCurrentTime(asgn.assignedTime);
    strncpy(asgn.status, "Active", MAX_FIELD-1);
    strncpy(asgn.completedTime, "", MAX_FIELD-1);
    appendAssignment(&asgn);

    printf("SUCCESS\n");
    printf("PICKUP_ID=%s\n", pickupID);
    printf("AGENT_ID=%s\n", agentID);
    printf("TRACKING_ID=%s\n", pk->trackingID);

    free(pk);
    return 0;
}

/* ───────── List all pending pickups (staff view) ───────── */
int cmdListPendingPickups(void) {
    int count = 0;
    PickupRequest *all = loadAllPickups(&count);
    printf("SUCCESS\n");

    int pending = 0;
    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].pickupStatus, "Collected") != 0) pending++;
        }
    }
    printf("COUNT=%d\n", pending);

    if (all) {
        for (int i = 0; i < count; i++) {
            if (strcmp(all[i].pickupStatus, "Collected") != 0) {
                printf("PICKUP|%s|%s|%s|%s|%s|%s|%s|%s\n",
                    all[i].pickupID, all[i].trackingID, all[i].customerID,
                    all[i].pickupAddress, all[i].city,
                    all[i].scheduledDate, all[i].pickupStatus,
                    all[i].assignedAgentID);
            }
        }
        free(all);
    }
    return 0;
}

/* ───────── List all agents (staff view) ───────── */
int cmdListAgents(void) {
    int count = 0;
    Agent *all = loadAllAgents(&count);
    printf("SUCCESS\n");
    printf("COUNT=%d\n", count);

    if (all) {
        for (int i = 0; i < count; i++) {
            printf("AGENT|%s|%s|%s|%s|%s|%s|%s\n",
                all[i].agentID, all[i].fullName, all[i].phone,
                all[i].assignedHub, all[i].vehicleType,
                all[i].isActive, all[i].totalDeliveries);
        }
        free(all);
    }
    return 0;
}
