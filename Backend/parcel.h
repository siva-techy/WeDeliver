#ifndef PARCEL_H
#define PARCEL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ───────── Constants ───────── */
#define MAX_FIELD 256
#define MAX_LINE  4096
#define MAX_HUBS_IN_ROUTE 3
#define MAX_DELIVERY_ATTEMPTS 3

/* File paths (relative to project root where Flask runs) */
#define PARCELS_FILE       "data/parcels.txt"
#define TIMELINE_FILE      "data/timeline.txt"
#define NOTIFICATIONS_FILE "data/notifications.txt"
#define FAILED_FILE        "data/failed_deliveries.txt"
#define DISPATCH_FILE      "data/dispatch_queue.txt"
#define ADMINS_FILE        "data/admins.txt"
#define HUBS_FILE          "data/hubs.txt"
#define ROUTES_FILE        "data/routes.txt"
#define PAYMENTS_FILE      "data/payments.txt"
#define FRAUD_FILE         "data/fraud_alerts.txt"

/* v2 new file paths */
#define CUSTOMERS_FILE         "data/customers.txt"
#define AGENTS_FILE            "data/agents.txt"
#define PICKUPS_FILE           "data/pickups.txt"
#define AGENT_ASSIGNMENTS_FILE "data/agent_assignments.txt"

/* v2 Status additions */
#define STATUS_PICKUP_REQUESTED    "Pickup Requested"
#define STATUS_PICKUP_ASSIGNED     "Pickup Assigned"
#define STATUS_PICKUP_IN_PROGRESS  "Pickup In Progress"
#define STATUS_COLLECTED           "Collected from Customer"
#define STATUS_REACHED_HUB         "Reached Hub"

/* ───────── Structures ───────── */

/* 25-field parcel record matching parcels.txt v2 schema */
typedef struct {
    char trackingID[MAX_FIELD];
    char senderName[MAX_FIELD];
    char senderAddress[MAX_FIELD];
    char senderPhone[MAX_FIELD];
    char receiverName[MAX_FIELD];
    char receiverAddress[MAX_FIELD];
    char receiverPhone[MAX_FIELD];
    char sourceOffice[MAX_FIELD];
    char destinationOffice[MAX_FIELD];
    char currentHub[MAX_FIELD];
    char nextHub[MAX_FIELD];
    char parcelType[MAX_FIELD];
    char weight[MAX_FIELD];
    char priority[MAX_FIELD];
    char bookingDate[MAX_FIELD];
    char expectedDate[MAX_FIELD];
    char deliveryDate[MAX_FIELD];
    char status[MAX_FIELD];
    char failedAttempts[MAX_FIELD];
    char riskScore[MAX_FIELD];
    char paymentStatus[MAX_FIELD];
    char qrText[MAX_FIELD];
    /* v2 new fields */
    char bookingType[MAX_FIELD];     /* Counter | Pickup */
    char customerID[MAX_FIELD];      /* CUST... or NONE */
    char assignedAgentID[MAX_FIELD]; /* AGT... or NONE */
} Parcel;

/* Linked list node for parcels */
typedef struct ParcelNode {
    Parcel data;
    struct ParcelNode *next;
} ParcelNode;

/* Timeline entry matching timeline.txt schema */
typedef struct {
    char trackingID[MAX_FIELD];
    char status[MAX_FIELD];
    char location[MAX_FIELD];
    char date[MAX_FIELD];
    char time_str[MAX_FIELD];
} TimelineEntry;

/* Stack node for timeline (LIFO) */
typedef struct TimelineNode {
    TimelineEntry data;
    struct TimelineNode *next;
} TimelineNode;

/* Notification matching notifications.txt schema */
typedef struct {
    char trackingID[MAX_FIELD];
    char senderPhone[MAX_FIELD];
    char receiverPhone[MAX_FIELD];
    char message[MAX_LINE];
    char date[MAX_FIELD];
    char time_str[MAX_FIELD];
    char smsStatus[MAX_FIELD];
} Notification;

/* Dispatch queue node */
typedef struct DispatchNode {
    char trackingID[MAX_FIELD];
    int  priorityVal;            /* 1=Emergency 2=Express 3=Fragile 4=Normal */
    char currentHub[MAX_FIELD];
    char nextHub[MAX_FIELD];
    char queuedDate[MAX_FIELD];
    char queueStatus[MAX_FIELD]; /* Queued / Processing / Done */
    struct DispatchNode *next;
} DispatchNode;

/* Hub record matching hubs.txt */
typedef struct {
    char hubID[MAX_FIELD];
    char hubName[MAX_FIELD];
    char city[MAX_FIELD];
    char hubType[MAX_FIELD];
} Hub;

/* Route record matching routes.txt */
typedef struct {
    char routeID[MAX_FIELD];
    char sourceOffice[MAX_FIELD];
    char destinationOffice[MAX_FIELD];
    char hub1[MAX_FIELD];
    char hub2[MAX_FIELD];
    char hub3[MAX_FIELD];
    char estimatedDays[MAX_FIELD];
} Route;

/* Failed delivery record */
typedef struct {
    char trackingID[MAX_FIELD];
    char reason[MAX_FIELD];
    char attemptNo[MAX_FIELD];
    char date[MAX_FIELD];
    char suggestedAction[MAX_FIELD];
} FailedDelivery;

/* BST node for search (Phase 5) */
typedef struct BSTNode {
    char trackingID[MAX_FIELD];
    Parcel data;
    struct BSTNode *left;
    struct BSTNode *right;
} BSTNode;

/* v2 — Customer record */
typedef struct {
    char customerID[MAX_FIELD];
    char fullName[MAX_FIELD];
    char email[MAX_FIELD];
    char phone[MAX_FIELD];
    char passwordHash[MAX_FIELD];
    char address1[MAX_FIELD];
    char address2[MAX_FIELD];
    char city[MAX_FIELD];
    char pincode[MAX_FIELD];
    char registeredDate[MAX_FIELD];
    char isActive[MAX_FIELD];
} Customer;

/* v2 — Delivery agent record */
typedef struct {
    char agentID[MAX_FIELD];
    char fullName[MAX_FIELD];
    char phone[MAX_FIELD];
    char passwordHash[MAX_FIELD];
    char assignedHub[MAX_FIELD];
    char vehicleType[MAX_FIELD];
    char isActive[MAX_FIELD];
    char totalDeliveries[MAX_FIELD];
    char joinDate[MAX_FIELD];
} Agent;

/* v2 — Pickup request record */
typedef struct {
    char pickupID[MAX_FIELD];
    char trackingID[MAX_FIELD];
    char customerID[MAX_FIELD];
    char pickupAddress[MAX_FIELD];
    char city[MAX_FIELD];
    char pincode[MAX_FIELD];
    char preferredSlot[MAX_FIELD];
    char scheduledDate[MAX_FIELD];
    char pickupOTP[MAX_FIELD];
    char pickupStatus[MAX_FIELD];
    char assignedAgentID[MAX_FIELD];
    char scheduledTime[MAX_FIELD];
    char pickedUpTime[MAX_FIELD];
} PickupRequest;

/* v2 — Agent assignment record */
typedef struct {
    char assignmentID[MAX_FIELD];
    char agentID[MAX_FIELD];
    char trackingID[MAX_FIELD];
    char assignmentType[MAX_FIELD];
    char assignedDate[MAX_FIELD];
    char assignedTime[MAX_FIELD];
    char status[MAX_FIELD];
    char completedTime[MAX_FIELD];
} AgentAssignment;

/* ───────── Utility (storage.c) ───────── */
void  ensureFileExists(const char *filepath);
void  ensureDataDir(void);
int   splitByPipe(const char *line, char fields[][MAX_FIELD], int maxFields);
char *trimWhitespace(char *str);
void  getCurrentDate(char *buf);
void  getCurrentTime(char *buf);
unsigned long simpleHash(const char *str);

/* ───────── Storage I/O (storage.c) ───────── */
ParcelNode   *loadAllParcels(void);
int           appendParcelToFile(Parcel *p);
int           updateParcelInFile(Parcel *p);
void          freeParcelList(ParcelNode *head);

TimelineNode *loadTimelineForParcel(const char *trackingID);
int           appendTimelineEntry(TimelineEntry *entry);
void          freeTimelineStack(TimelineNode *head);

int           appendNotification(Notification *notif);

DispatchNode *loadDispatchQueue(void);
int           saveDispatchQueue(DispatchNode *head);
int           appendToDispatchQueue(DispatchNode *node);
void          freeDispatchQueue(DispatchNode *head);
int           removeFromDispatchQueue(const char *trackingID);

Hub          *loadHubs(int *count);
Route        *loadRoutes(int *count);

int           appendFailedDelivery(FailedDelivery *fd);
int           validateLogin(const char *username, const char *password, char *role);

/* v2 — Customer/Agent storage (storage.c) */
Customer     *findCustomerByEmail(const char *email);
Customer     *findCustomerByID(const char *customerID);
int           appendCustomer(Customer *c);
Agent        *findAgentByPhone(const char *phone);
Agent        *findAgentByID(const char *agentID);
int           appendAgent(Agent *a);
Agent        *loadAllAgents(int *count);
int           updateAgent(Agent *a);

/* v2 — Pickup/Assignment storage (storage.c) */
PickupRequest      *loadAllPickups(int *count);
int                 appendPickup(PickupRequest *p);
int                 updatePickup(PickupRequest *p);
PickupRequest      *findPickupByID(const char *pickupID);
AgentAssignment    *loadAllAssignments(int *count);
int                 appendAssignment(AgentAssignment *a);
int                 updateAssignment(AgentAssignment *a);

/* ───────── Auth (auth.c — v2) ───────── */
int  validateStaffLogin(const char *username, const char *password,
                        char *roleOut, char *nameOut);
int  validateCustomerLogin(const char *email, const char *password,
                           char *customerIDOut, char *nameOut);
int  validateAgentLogin(const char *phone, const char *password,
                        char *agentIDOut, char *nameOut);
int  cmdRegisterCustomer(int argc, char *argv[]);

/* ───────── Customer (customer.c — v2) ───────── */
int  cmdCustomerBookPickup(int argc, char *argv[]);
int  cmdCustomerOrders(const char *customerID);
int  cmdCustomerPickups(const char *customerID);

/* ───────── Agent (agent.c — v2) ───────── */
int  cmdAgentPickups(const char *agentID);
int  cmdAgentDeliveries(const char *agentID);
int  cmdConfirmPickupOTP(const char *pickupID, const char *agentID, const char *otp);
int  cmdAgentHubHandoff(const char *trackingID, const char *agentID, const char *hubName);
int  cmdAgentDelivered(const char *trackingID, const char *agentID);
int  cmdAgentFailed(const char *trackingID, const char *agentID, const char *reason);
int  cmdAssignAgent(const char *pickupID, const char *agentID);
int  cmdListPendingPickups(void);
int  cmdListAgents(void);

/* ───────── Parcel (parcel.c) ───────── */
int         addParcel(int argc, char *argv[]);
int         trackParcel(const char *trackingID);
ParcelNode *findParcelInList(ParcelNode *head, const char *trackingID);
void        generateTrackingID(ParcelNode *head, char *out);
void        parcelToLine(Parcel *p, char *line);

/* ───────── Search (search.c) ───────── */
Parcel *searchParcelByID(const char *trackingID);

/* ───────── Tracking (tracking.c) ───────── */
int  updateParcelStatus(const char *trackingID, const char *newStatus,
                        const char *location, const char *date, const char *tstr);
int  isValidTransition(const char *currentStatus, const char *newStatus);

/* ───────── Notification (notification.c) ───────── */
void createBookingNotification(Parcel *p);
void createStatusNotification(Parcel *p, const char *newStatus);

/* ───────── Dispatch (dispatch.c) ───────── */
int  addToDispatch(const char *trackingID);
int  displayDispatch(void);
int  processNextDispatch(void);
int  getPriorityValue(const char *priority);

/* ───────── Hub (hub.c) ───────── */
int    assignRouteToParcel(Parcel *p);
int    moveParcelToNextHub(const char *trackingID);
int    displayHubQueue(const char *hubName);
Route *findRouteForParcel(const char *src, const char *dest);

/* ───────── Payment (payment.c) ───────── */
double calculateCharge(Parcel *p);
int    cmdCalculateCharge(const char *trackingID);
int    cmdPaymentSuccess(int argc, char *argv[]);

/* ───────── QR (qr.c) ───────── */
int    cmdGetQR(const char *trackingID);

/* ───────── Analytics (analytics.c) ───────── */
int    cmdAnalytics(void);
int    cmdHeatmap(void);

/* ───────── Risk (risk.c) ───────── */
int    cmdRiskScore(const char *trackingID);

/* ───────── Fraud (fraud.c) ───────── */
int    cmdFraudCheck(const char *senderPhone);
int    cmdFraudAlerts(void);

#endif
