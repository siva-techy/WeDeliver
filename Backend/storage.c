/* storage.c — All TXT file read/write operations */
#include "parcel.h"

#ifdef _WIN32
#include <direct.h>
#define MKDIR(d) _mkdir(d)
#else
#include <sys/stat.h>
#define MKDIR(d) mkdir(d, 0755)
#endif

/* ───────── Utility helpers ───────── */

void ensureDataDir(void) {
    MKDIR("data");
}

void ensureFileExists(const char *filepath) {
    FILE *f = fopen(filepath, "r");
    if (f) { fclose(f); return; }
    f = fopen(filepath, "w");
    if (f) fclose(f);
}

char *trimWhitespace(char *str) {
    if (!str) return str;
    while (*str == ' ' || *str == '\t') str++;
    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r'))
        *end-- = '\0';
    return str;
}

void getCurrentDate(char *buf) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, MAX_FIELD, "%Y-%m-%d", tm);
}

void getCurrentTime(char *buf) {
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(buf, MAX_FIELD, "%H:%M:%S", tm);
}

unsigned long simpleHash(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c;
    return hash;
}

/* Split line by pipe '|', handling empty fields correctly */
int splitByPipe(const char *line, char fields[][MAX_FIELD], int maxFields) {
    int count = 0;
    const char *start = line;
    const char *end;

    while (count < maxFields) {
        end = strchr(start, '|');
        if (end == NULL) {
            /* Last field */
            int len = (int)strlen(start);
            if (len >= MAX_FIELD) len = MAX_FIELD - 1;
            strncpy(fields[count], start, len);
            fields[count][len] = '\0';
            /* Remove trailing newline/carriage return */
            char *nl = strchr(fields[count], '\n');
            if (nl) *nl = '\0';
            nl = strchr(fields[count], '\r');
            if (nl) *nl = '\0';
            count++;
            break;
        }
        int len = (int)(end - start);
        if (len >= MAX_FIELD) len = MAX_FIELD - 1;
        strncpy(fields[count], start, len);
        fields[count][len] = '\0';
        count++;
        start = end + 1;
    }
    return count;
}

/* ───────── Parcel file operations ───────── */

static int parseParcelLine(const char *line, Parcel *p) {
    char fields[25][MAX_FIELD];
    memset(fields, 0, sizeof(fields));
    int n = splitByPipe(line, fields, 25);
    if (n < 22) return 0;  /* backward compat: 22 min, 25 for v2 */

    strncpy(p->trackingID,       fields[0],  MAX_FIELD-1);
    strncpy(p->senderName,       fields[1],  MAX_FIELD-1);
    strncpy(p->senderAddress,    fields[2],  MAX_FIELD-1);
    strncpy(p->senderPhone,      fields[3],  MAX_FIELD-1);
    strncpy(p->receiverName,     fields[4],  MAX_FIELD-1);
    strncpy(p->receiverAddress,  fields[5],  MAX_FIELD-1);
    strncpy(p->receiverPhone,    fields[6],  MAX_FIELD-1);
    strncpy(p->sourceOffice,     fields[7],  MAX_FIELD-1);
    strncpy(p->destinationOffice,fields[8],  MAX_FIELD-1);
    strncpy(p->currentHub,       fields[9],  MAX_FIELD-1);
    strncpy(p->nextHub,          fields[10], MAX_FIELD-1);
    strncpy(p->parcelType,       fields[11], MAX_FIELD-1);
    strncpy(p->weight,           fields[12], MAX_FIELD-1);
    strncpy(p->priority,         fields[13], MAX_FIELD-1);
    strncpy(p->bookingDate,      fields[14], MAX_FIELD-1);
    strncpy(p->expectedDate,     fields[15], MAX_FIELD-1);
    strncpy(p->deliveryDate,     fields[16], MAX_FIELD-1);
    strncpy(p->status,           fields[17], MAX_FIELD-1);
    strncpy(p->failedAttempts,   fields[18], MAX_FIELD-1);
    strncpy(p->riskScore,        fields[19], MAX_FIELD-1);
    strncpy(p->paymentStatus,    fields[20], MAX_FIELD-1);
    strncpy(p->qrText,           fields[21], MAX_FIELD-1);
    /* v2 fields (default to backward-compatible values if missing) */
    if (n >= 23) strncpy(p->bookingType,     fields[22], MAX_FIELD-1);
    else         strncpy(p->bookingType,     "Counter",   MAX_FIELD-1);
    if (n >= 24) strncpy(p->customerID,      fields[23], MAX_FIELD-1);
    else         strncpy(p->customerID,      "NONE",      MAX_FIELD-1);
    if (n >= 25) strncpy(p->assignedAgentID, fields[24], MAX_FIELD-1);
    else         strncpy(p->assignedAgentID, "NONE",      MAX_FIELD-1);
    return 1;
}

ParcelNode *loadAllParcels(void) {
    ensureDataDir();
    ensureFileExists(PARCELS_FILE);
    FILE *f = fopen(PARCELS_FILE, "r");
    if (!f) return NULL;

    ParcelNode *head = NULL, *tail = NULL;
    char line[MAX_LINE];

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        Parcel p;
        memset(&p, 0, sizeof(p));
        if (!parseParcelLine(line, &p)) continue;

        ParcelNode *node = (ParcelNode *)malloc(sizeof(ParcelNode));
        if (!node) continue;
        node->data = p;
        node->next = NULL;

        if (!head) { head = tail = node; }
        else { tail->next = node; tail = node; }
    }
    fclose(f);
    return head;
}

void parcelToLine(Parcel *p, char *line) {
    sprintf(line,
        "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s",
        p->trackingID, p->senderName, p->senderAddress, p->senderPhone,
        p->receiverName, p->receiverAddress, p->receiverPhone,
        p->sourceOffice, p->destinationOffice, p->currentHub, p->nextHub,
        p->parcelType, p->weight, p->priority,
        p->bookingDate, p->expectedDate, p->deliveryDate,
        p->status, p->failedAttempts, p->riskScore,
        p->paymentStatus, p->qrText,
        p->bookingType, p->customerID, p->assignedAgentID);
}

int appendParcelToFile(Parcel *p) {
    ensureDataDir();
    ensureFileExists(PARCELS_FILE);
    FILE *f = fopen(PARCELS_FILE, "a");
    if (!f) return 0;
    char line[MAX_LINE];
    parcelToLine(p, line);
    fprintf(f, "%s\n", line);
    fclose(f);
    return 1;
}

int updateParcelInFile(Parcel *p) {
    ensureDataDir();
    FILE *f = fopen(PARCELS_FILE, "r");
    if (!f) return 0;

    FILE *tmp = fopen("data/parcels_tmp.txt", "w");
    if (!tmp) { fclose(f); return 0; }

    char line[MAX_LINE];
    int updated = 0;

    while (fgets(line, MAX_LINE, f)) {
        char fields[25][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        /* Check if this line matches the tracking ID */
        char lineCopy[MAX_LINE];
        strncpy(lineCopy, line, MAX_LINE-1);
        int n = splitByPipe(lineCopy, fields, 25);
        if (n >= 1 && strcmp(fields[0], p->trackingID) == 0) {
            char newLine[MAX_LINE];
            parcelToLine(p, newLine);
            fprintf(tmp, "%s\n", newLine);
            updated = 1;
        } else {
            /* Preserve original line including any newline */
            char *nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            if (strlen(trimWhitespace(line)) > 0)
                fprintf(tmp, "%s\n", line);
        }
    }
    fclose(f);
    fclose(tmp);

    remove(PARCELS_FILE);
    rename("data/parcels_tmp.txt", PARCELS_FILE);
    return updated;
}

void freeParcelList(ParcelNode *head) {
    while (head) {
        ParcelNode *tmp = head;
        head = head->next;
        free(tmp);
    }
}

/* ───────── Timeline file operations ───────── */

TimelineNode *loadTimelineForParcel(const char *trackingID) {
    ensureFileExists(TIMELINE_FILE);
    FILE *f = fopen(TIMELINE_FILE, "r");
    if (!f) return NULL;

    /* Build stack (LIFO): push each matching entry so latest is on top */
    TimelineNode *stack = NULL;
    char line[MAX_LINE];

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[5][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 5);
        if (n < 5) continue;
        if (strcmp(fields[0], trackingID) != 0) continue;

        TimelineNode *node = (TimelineNode *)malloc(sizeof(TimelineNode));
        if (!node) continue;
        strncpy(node->data.trackingID, fields[0], MAX_FIELD-1);
        strncpy(node->data.status,     fields[1], MAX_FIELD-1);
        strncpy(node->data.location,   fields[2], MAX_FIELD-1);
        strncpy(node->data.date,       fields[3], MAX_FIELD-1);
        strncpy(node->data.time_str,   fields[4], MAX_FIELD-1);
        /* Push onto stack */
        node->next = stack;
        stack = node;
    }
    fclose(f);
    return stack;
}

int appendTimelineEntry(TimelineEntry *entry) {
    ensureFileExists(TIMELINE_FILE);
    FILE *f = fopen(TIMELINE_FILE, "a");
    if (!f) return 0;
    fprintf(f, "%s|%s|%s|%s|%s\n",
        entry->trackingID, entry->status, entry->location,
        entry->date, entry->time_str);
    fclose(f);
    return 1;
}

void freeTimelineStack(TimelineNode *head) {
    while (head) {
        TimelineNode *tmp = head;
        head = head->next;
        free(tmp);
    }
}

/* ───────── Notification file operations ───────── */

int appendNotification(Notification *notif) {
    ensureFileExists(NOTIFICATIONS_FILE);
    FILE *f = fopen(NOTIFICATIONS_FILE, "a");
    if (!f) return 0;
    fprintf(f, "%s|%s|%s|%s|%s|%s|%s\n",
        notif->trackingID, notif->senderPhone, notif->receiverPhone,
        notif->message, notif->date, notif->time_str, notif->smsStatus);
    fclose(f);
    return 1;
}

/* ───────── Dispatch queue file operations ───────── */

DispatchNode *loadDispatchQueue(void) {
    ensureFileExists(DISPATCH_FILE);
    FILE *f = fopen(DISPATCH_FILE, "r");
    if (!f) return NULL;

    DispatchNode *head = NULL, *tail = NULL;
    char line[MAX_LINE];

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[6][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 6);
        if (n < 6) continue;

        DispatchNode *node = (DispatchNode *)malloc(sizeof(DispatchNode));
        if (!node) continue;
        strncpy(node->trackingID, fields[0], MAX_FIELD-1);
        node->priorityVal = atoi(fields[1]);
        strncpy(node->currentHub, fields[2], MAX_FIELD-1);
        strncpy(node->nextHub,    fields[3], MAX_FIELD-1);
        strncpy(node->queuedDate, fields[4], MAX_FIELD-1);
        strncpy(node->queueStatus, fields[5], MAX_FIELD-1);
        node->next = NULL;

        if (!head) { head = tail = node; }
        else { tail->next = node; tail = node; }
    }
    fclose(f);
    return head;
}

int saveDispatchQueue(DispatchNode *head) {
    FILE *f = fopen(DISPATCH_FILE, "w");
    if (!f) return 0;
    DispatchNode *cur = head;
    while (cur) {
        if (strcmp(cur->queueStatus, "Done") != 0) {
            fprintf(f, "%s|%d|%s|%s|%s|%s\n",
                cur->trackingID, cur->priorityVal,
                cur->currentHub, cur->nextHub,
                cur->queuedDate, cur->queueStatus);
        }
        cur = cur->next;
    }
    fclose(f);
    return 1;
}

int appendToDispatchQueue(DispatchNode *node) {
    ensureFileExists(DISPATCH_FILE);
    FILE *f = fopen(DISPATCH_FILE, "a");
    if (!f) return 0;
    fprintf(f, "%s|%d|%s|%s|%s|%s\n",
        node->trackingID, node->priorityVal,
        node->currentHub, node->nextHub,
        node->queuedDate, node->queueStatus);
    fclose(f);
    return 1;
}

int removeFromDispatchQueue(const char *trackingID) {
    DispatchNode *queue = loadDispatchQueue();
    if (!queue) return 0;

    /* Mark matching node as Done */
    DispatchNode *cur = queue;
    int found = 0;
    while (cur) {
        if (strcmp(cur->trackingID, trackingID) == 0) {
            strncpy(cur->queueStatus, "Done", MAX_FIELD-1);
            found = 1;
            break;
        }
        cur = cur->next;
    }
    saveDispatchQueue(queue);
    freeDispatchQueue(queue);
    return found;
}

void freeDispatchQueue(DispatchNode *head) {
    while (head) {
        DispatchNode *tmp = head;
        head = head->next;
        free(tmp);
    }
}

/* ───────── Hub and Route file operations ───────── */

Hub *loadHubs(int *count) {
    ensureFileExists(HUBS_FILE);
    *count = 0;
    FILE *f = fopen(HUBS_FILE, "r");
    if (!f) return NULL;

    /* First pass: count lines */
    char line[MAX_LINE];
    int total = 0;
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) > 0) total++;
    }
    rewind(f);

    Hub *hubs = (Hub *)malloc(sizeof(Hub) * (total + 1));
    if (!hubs) { fclose(f); return NULL; }

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[4][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 4);
        if (n < 4) continue;
        strncpy(hubs[*count].hubID,   fields[0], MAX_FIELD-1);
        strncpy(hubs[*count].hubName, fields[1], MAX_FIELD-1);
        strncpy(hubs[*count].city,    fields[2], MAX_FIELD-1);
        strncpy(hubs[*count].hubType, fields[3], MAX_FIELD-1);
        (*count)++;
    }
    fclose(f);
    return hubs;
}

Route *loadRoutes(int *count) {
    ensureFileExists(ROUTES_FILE);
    *count = 0;
    FILE *f = fopen(ROUTES_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    int total = 0;
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) > 0) total++;
    }
    rewind(f);

    Route *routes = (Route *)malloc(sizeof(Route) * (total + 1));
    if (!routes) { fclose(f); return NULL; }

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[7][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 7);
        if (n < 7) continue;
        strncpy(routes[*count].routeID,          fields[0], MAX_FIELD-1);
        strncpy(routes[*count].sourceOffice,     fields[1], MAX_FIELD-1);
        strncpy(routes[*count].destinationOffice,fields[2], MAX_FIELD-1);
        strncpy(routes[*count].hub1,             fields[3], MAX_FIELD-1);
        strncpy(routes[*count].hub2,             fields[4], MAX_FIELD-1);
        strncpy(routes[*count].hub3,             fields[5], MAX_FIELD-1);
        strncpy(routes[*count].estimatedDays,    fields[6], MAX_FIELD-1);
        (*count)++;
    }
    fclose(f);
    return routes;
}

/* ───────── Failed delivery ───────── */

int appendFailedDelivery(FailedDelivery *fd) {
    ensureFileExists(FAILED_FILE);
    FILE *f = fopen(FAILED_FILE, "a");
    if (!f) return 0;
    fprintf(f, "%s|%s|%s|%s|%s\n",
        fd->trackingID, fd->reason, fd->attemptNo,
        fd->date, fd->suggestedAction);
    fclose(f);
    return 1;
}

/* ───────── Login validation ───────── */

int validateLogin(const char *username, const char *password, char *role) {
    ensureFileExists(ADMINS_FILE);
    FILE *f = fopen(ADMINS_FILE, "r");
    if (!f) return 0;

    unsigned long pwHash = simpleHash(password);
    char line[MAX_LINE];

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[3][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 3);
        if (n < 3) continue;

        if (strcmp(fields[0], username) == 0) {
            unsigned long storedHash = strtoul(fields[1], NULL, 10);
            if (storedHash == pwHash) {
                strncpy(role, fields[2], MAX_FIELD-1);
                fclose(f);
                return 1;
            }
        }
    }
    fclose(f);
    return 0;
}

/* ───────── v2 — Customer file operations ───────── */

Customer *findCustomerByEmail(const char *email) {
    ensureFileExists(CUSTOMERS_FILE);
    FILE *f = fopen(CUSTOMERS_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[11][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 11);
        if (n < 11) continue;
        if (strcmp(fields[2], email) == 0) {
            Customer *c = (Customer *)malloc(sizeof(Customer));
            if (!c) { fclose(f); return NULL; }
            strncpy(c->customerID,    fields[0],  MAX_FIELD-1);
            strncpy(c->fullName,      fields[1],  MAX_FIELD-1);
            strncpy(c->email,         fields[2],  MAX_FIELD-1);
            strncpy(c->phone,         fields[3],  MAX_FIELD-1);
            strncpy(c->passwordHash,  fields[4],  MAX_FIELD-1);
            strncpy(c->address1,      fields[5],  MAX_FIELD-1);
            strncpy(c->address2,      fields[6],  MAX_FIELD-1);
            strncpy(c->city,          fields[7],  MAX_FIELD-1);
            strncpy(c->pincode,       fields[8],  MAX_FIELD-1);
            strncpy(c->registeredDate,fields[9],  MAX_FIELD-1);
            strncpy(c->isActive,      fields[10], MAX_FIELD-1);
            fclose(f);
            return c;
        }
    }
    fclose(f);
    return NULL;
}

Customer *findCustomerByID(const char *customerID) {
    ensureFileExists(CUSTOMERS_FILE);
    FILE *f = fopen(CUSTOMERS_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[11][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 11);
        if (n < 11) continue;
        if (strcmp(fields[0], customerID) == 0) {
            Customer *c = (Customer *)malloc(sizeof(Customer));
            if (!c) { fclose(f); return NULL; }
            strncpy(c->customerID,    fields[0],  MAX_FIELD-1);
            strncpy(c->fullName,      fields[1],  MAX_FIELD-1);
            strncpy(c->email,         fields[2],  MAX_FIELD-1);
            strncpy(c->phone,         fields[3],  MAX_FIELD-1);
            strncpy(c->passwordHash,  fields[4],  MAX_FIELD-1);
            strncpy(c->address1,      fields[5],  MAX_FIELD-1);
            strncpy(c->address2,      fields[6],  MAX_FIELD-1);
            strncpy(c->city,          fields[7],  MAX_FIELD-1);
            strncpy(c->pincode,       fields[8],  MAX_FIELD-1);
            strncpy(c->registeredDate,fields[9],  MAX_FIELD-1);
            strncpy(c->isActive,      fields[10], MAX_FIELD-1);
            fclose(f);
            return c;
        }
    }
    fclose(f);
    return NULL;
}

int appendCustomer(Customer *c) {
    ensureFileExists(CUSTOMERS_FILE);
    FILE *f = fopen(CUSTOMERS_FILE, "a");
    if (!f) return 0;
    fprintf(f, "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
        c->customerID, c->fullName, c->email, c->phone,
        c->passwordHash, c->address1, c->address2, c->city,
        c->pincode, c->registeredDate, c->isActive);
    fclose(f);
    return 1;
}

/* ───────── v2 — Agent file operations ───────── */

Agent *findAgentByPhone(const char *phone) {
    ensureFileExists(AGENTS_FILE);
    FILE *f = fopen(AGENTS_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[9][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 9);
        if (n < 9) continue;
        if (strcmp(fields[2], phone) == 0) {
            Agent *a = (Agent *)malloc(sizeof(Agent));
            if (!a) { fclose(f); return NULL; }
            strncpy(a->agentID,          fields[0], MAX_FIELD-1);
            strncpy(a->fullName,         fields[1], MAX_FIELD-1);
            strncpy(a->phone,            fields[2], MAX_FIELD-1);
            strncpy(a->passwordHash,     fields[3], MAX_FIELD-1);
            strncpy(a->assignedHub,      fields[4], MAX_FIELD-1);
            strncpy(a->vehicleType,      fields[5], MAX_FIELD-1);
            strncpy(a->isActive,         fields[6], MAX_FIELD-1);
            strncpy(a->totalDeliveries,  fields[7], MAX_FIELD-1);
            strncpy(a->joinDate,         fields[8], MAX_FIELD-1);
            fclose(f);
            return a;
        }
    }
    fclose(f);
    return NULL;
}

Agent *findAgentByID(const char *agentID) {
    ensureFileExists(AGENTS_FILE);
    FILE *f = fopen(AGENTS_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[9][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 9);
        if (n < 9) continue;
        if (strcmp(fields[0], agentID) == 0) {
            Agent *a = (Agent *)malloc(sizeof(Agent));
            if (!a) { fclose(f); return NULL; }
            strncpy(a->agentID,          fields[0], MAX_FIELD-1);
            strncpy(a->fullName,         fields[1], MAX_FIELD-1);
            strncpy(a->phone,            fields[2], MAX_FIELD-1);
            strncpy(a->passwordHash,     fields[3], MAX_FIELD-1);
            strncpy(a->assignedHub,      fields[4], MAX_FIELD-1);
            strncpy(a->vehicleType,      fields[5], MAX_FIELD-1);
            strncpy(a->isActive,         fields[6], MAX_FIELD-1);
            strncpy(a->totalDeliveries,  fields[7], MAX_FIELD-1);
            strncpy(a->joinDate,         fields[8], MAX_FIELD-1);
            fclose(f);
            return a;
        }
    }
    fclose(f);
    return NULL;
}

int appendAgent(Agent *a) {
    ensureFileExists(AGENTS_FILE);
    FILE *f = fopen(AGENTS_FILE, "a");
    if (!f) return 0;
    fprintf(f, "%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
        a->agentID, a->fullName, a->phone, a->passwordHash,
        a->assignedHub, a->vehicleType, a->isActive,
        a->totalDeliveries, a->joinDate);
    fclose(f);
    return 1;
}

/* ───────── v2 — Load all agents ───────── */

Agent *loadAllAgents(int *count) {
    ensureFileExists(AGENTS_FILE);
    *count = 0;
    FILE *f = fopen(AGENTS_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    int total = 0;
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) > 0) total++;
    }
    rewind(f);

    Agent *agents = (Agent *)malloc(sizeof(Agent) * (total + 1));
    if (!agents) { fclose(f); return NULL; }

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[9][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 9);
        if (n < 9) continue;
        strncpy(agents[*count].agentID,         fields[0], MAX_FIELD-1);
        strncpy(agents[*count].fullName,        fields[1], MAX_FIELD-1);
        strncpy(agents[*count].phone,           fields[2], MAX_FIELD-1);
        strncpy(agents[*count].passwordHash,    fields[3], MAX_FIELD-1);
        strncpy(agents[*count].assignedHub,     fields[4], MAX_FIELD-1);
        strncpy(agents[*count].vehicleType,     fields[5], MAX_FIELD-1);
        strncpy(agents[*count].isActive,        fields[6], MAX_FIELD-1);
        strncpy(agents[*count].totalDeliveries, fields[7], MAX_FIELD-1);
        strncpy(agents[*count].joinDate,        fields[8], MAX_FIELD-1);
        (*count)++;
    }
    fclose(f);
    return agents;
}

int updateAgent(Agent *a) {
    FILE *f = fopen(AGENTS_FILE, "r");
    if (!f) return 0;
    FILE *tmp = fopen("data/agents_tmp.txt", "w");
    if (!tmp) { fclose(f); return 0; }

    char line[MAX_LINE];
    int updated = 0;
    while (fgets(line, MAX_LINE, f)) {
        char fields[9][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        char lc[MAX_LINE]; strncpy(lc, line, MAX_LINE-1);
        splitByPipe(lc, fields, 9);
        if (strcmp(fields[0], a->agentID) == 0) {
            fprintf(tmp, "%s|%s|%s|%s|%s|%s|%s|%s|%s\n",
                a->agentID, a->fullName, a->phone, a->passwordHash,
                a->assignedHub, a->vehicleType, a->isActive,
                a->totalDeliveries, a->joinDate);
            updated = 1;
        } else {
            char *nl = strchr(line, '\n'); if (nl) *nl = '\0';
            if (strlen(trimWhitespace(line)) > 0) fprintf(tmp, "%s\n", line);
        }
    }
    fclose(f); fclose(tmp);
    remove(AGENTS_FILE);
    rename("data/agents_tmp.txt", AGENTS_FILE);
    return updated;
}

/* ───────── v2 — Pickup file operations ───────── */

static int parsePickupLine(const char *line, PickupRequest *p) {
    char fields[13][MAX_FIELD];
    memset(fields, 0, sizeof(fields));
    int n = splitByPipe(line, fields, 13);
    if (n < 10) return 0;
    strncpy(p->pickupID,        fields[0],  MAX_FIELD-1);
    strncpy(p->trackingID,      fields[1],  MAX_FIELD-1);
    strncpy(p->customerID,      fields[2],  MAX_FIELD-1);
    strncpy(p->pickupAddress,   fields[3],  MAX_FIELD-1);
    strncpy(p->city,            fields[4],  MAX_FIELD-1);
    strncpy(p->pincode,         fields[5],  MAX_FIELD-1);
    strncpy(p->preferredSlot,   fields[6],  MAX_FIELD-1);
    strncpy(p->scheduledDate,   fields[7],  MAX_FIELD-1);
    strncpy(p->pickupOTP,       fields[8],  MAX_FIELD-1);
    strncpy(p->pickupStatus,    fields[9],  MAX_FIELD-1);
    if (n >= 11) strncpy(p->assignedAgentID, fields[10], MAX_FIELD-1);
    else         strncpy(p->assignedAgentID, "NONE",     MAX_FIELD-1);
    if (n >= 12) strncpy(p->scheduledTime,   fields[11], MAX_FIELD-1);
    if (n >= 13) strncpy(p->pickedUpTime,    fields[12], MAX_FIELD-1);
    return 1;
}

static void pickupToLine(PickupRequest *p, char *line) {
    sprintf(line, "%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s|%s",
        p->pickupID, p->trackingID, p->customerID,
        p->pickupAddress, p->city, p->pincode,
        p->preferredSlot, p->scheduledDate, p->pickupOTP,
        p->pickupStatus, p->assignedAgentID,
        p->scheduledTime, p->pickedUpTime);
}

PickupRequest *loadAllPickups(int *count) {
    ensureFileExists(PICKUPS_FILE);
    *count = 0;
    FILE *f = fopen(PICKUPS_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    int total = 0;
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) > 0) total++;
    }
    rewind(f);
    if (total == 0) { fclose(f); return NULL; }

    PickupRequest *arr = (PickupRequest *)malloc(sizeof(PickupRequest) * (total + 1));
    if (!arr) { fclose(f); return NULL; }

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        PickupRequest p;
        memset(&p, 0, sizeof(p));
        if (!parsePickupLine(line, &p)) continue;
        arr[*count] = p;
        (*count)++;
    }
    fclose(f);
    return arr;
}

int appendPickup(PickupRequest *p) {
    ensureFileExists(PICKUPS_FILE);
    FILE *f = fopen(PICKUPS_FILE, "a");
    if (!f) return 0;
    char line[MAX_LINE];
    pickupToLine(p, line);
    fprintf(f, "%s\n", line);
    fclose(f);
    return 1;
}

int updatePickup(PickupRequest *p) {
    FILE *f = fopen(PICKUPS_FILE, "r");
    if (!f) return 0;
    FILE *tmp = fopen("data/pickups_tmp.txt", "w");
    if (!tmp) { fclose(f); return 0; }

    char line[MAX_LINE];
    int updated = 0;
    while (fgets(line, MAX_LINE, f)) {
        char fields[13][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        char lc[MAX_LINE]; strncpy(lc, line, MAX_LINE-1);
        splitByPipe(lc, fields, 13);
        if (strcmp(fields[0], p->pickupID) == 0) {
            char nl[MAX_LINE];
            pickupToLine(p, nl);
            fprintf(tmp, "%s\n", nl);
            updated = 1;
        } else {
            char *n = strchr(line, '\n'); if (n) *n = '\0';
            if (strlen(trimWhitespace(line)) > 0) fprintf(tmp, "%s\n", line);
        }
    }
    fclose(f); fclose(tmp);
    remove(PICKUPS_FILE);
    rename("data/pickups_tmp.txt", PICKUPS_FILE);
    return updated;
}

PickupRequest *findPickupByID(const char *pickupID) {
    int count = 0;
    PickupRequest *all = loadAllPickups(&count);
    if (!all) return NULL;
    for (int i = 0; i < count; i++) {
        if (strcmp(all[i].pickupID, pickupID) == 0) {
            PickupRequest *p = (PickupRequest *)malloc(sizeof(PickupRequest));
            *p = all[i];
            free(all);
            return p;
        }
    }
    free(all);
    return NULL;
}

/* ───────── v2 — Assignment file operations ───────── */

int appendAssignment(AgentAssignment *a) {
    ensureFileExists(AGENT_ASSIGNMENTS_FILE);
    FILE *f = fopen(AGENT_ASSIGNMENTS_FILE, "a");
    if (!f) return 0;
    fprintf(f, "%s|%s|%s|%s|%s|%s|%s|%s\n",
        a->assignmentID, a->agentID, a->trackingID,
        a->assignmentType, a->assignedDate, a->assignedTime,
        a->status, a->completedTime);
    fclose(f);
    return 1;
}

AgentAssignment *loadAllAssignments(int *count) {
    ensureFileExists(AGENT_ASSIGNMENTS_FILE);
    *count = 0;
    FILE *f = fopen(AGENT_ASSIGNMENTS_FILE, "r");
    if (!f) return NULL;

    char line[MAX_LINE];
    int total = 0;
    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) > 0) total++;
    }
    rewind(f);
    if (total == 0) { fclose(f); return NULL; }

    AgentAssignment *arr = (AgentAssignment *)malloc(sizeof(AgentAssignment) * (total + 1));
    if (!arr) { fclose(f); return NULL; }

    while (fgets(line, MAX_LINE, f)) {
        if (strlen(trimWhitespace(line)) == 0) continue;
        char fields[8][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        int n = splitByPipe(line, fields, 8);
        if (n < 7) continue;
        strncpy(arr[*count].assignmentID,  fields[0], MAX_FIELD-1);
        strncpy(arr[*count].agentID,       fields[1], MAX_FIELD-1);
        strncpy(arr[*count].trackingID,    fields[2], MAX_FIELD-1);
        strncpy(arr[*count].assignmentType,fields[3], MAX_FIELD-1);
        strncpy(arr[*count].assignedDate,  fields[4], MAX_FIELD-1);
        strncpy(arr[*count].assignedTime,  fields[5], MAX_FIELD-1);
        strncpy(arr[*count].status,        fields[6], MAX_FIELD-1);
        if (n >= 8) strncpy(arr[*count].completedTime, fields[7], MAX_FIELD-1);
        (*count)++;
    }
    fclose(f);
    return arr;
}

int updateAssignment(AgentAssignment *a) {
    FILE *f = fopen(AGENT_ASSIGNMENTS_FILE, "r");
    if (!f) return 0;
    FILE *tmp = fopen("data/assignments_tmp.txt", "w");
    if (!tmp) { fclose(f); return 0; }

    char line[MAX_LINE];
    int updated = 0;
    while (fgets(line, MAX_LINE, f)) {
        char fields[8][MAX_FIELD];
        memset(fields, 0, sizeof(fields));
        char lc[MAX_LINE]; strncpy(lc, line, MAX_LINE-1);
        splitByPipe(lc, fields, 8);
        if (strcmp(fields[0], a->assignmentID) == 0) {
            fprintf(tmp, "%s|%s|%s|%s|%s|%s|%s|%s\n",
                a->assignmentID, a->agentID, a->trackingID,
                a->assignmentType, a->assignedDate, a->assignedTime,
                a->status, a->completedTime);
            updated = 1;
        } else {
            char *n = strchr(line, '\n'); if (n) *n = '\0';
            if (strlen(trimWhitespace(line)) > 0) fprintf(tmp, "%s\n", line);
        }
    }
    fclose(f); fclose(tmp);
    remove(AGENT_ASSIGNMENTS_FILE);
    rename("data/assignments_tmp.txt", AGENT_ASSIGNMENTS_FILE);
    return updated;
}
