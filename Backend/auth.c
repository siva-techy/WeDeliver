/* auth.c — v2 unified role authentication and customer registration */
#include "parcel.h"

/* ───────── Staff/Admin Login ───────── */

int validateStaffLogin(const char *username, const char *password,
                       char *roleOut, char *nameOut) {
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
                strncpy(roleOut, fields[2], MAX_FIELD - 1);
                /* Use username as name for staff/admin */
                strncpy(nameOut, fields[0], MAX_FIELD - 1);
                fclose(f);
                return 1;
            }
        }
    }
    fclose(f);
    return 0;
}

/* ───────── Customer Login ───────── */

int validateCustomerLogin(const char *email, const char *password,
                          char *customerIDOut, char *nameOut) {
    Customer *c = findCustomerByEmail(email);
    if (!c) return 0;

    /* Check account is active */
    if (strcmp(c->isActive, "1") != 0) {
        free(c);
        return 0;
    }

    unsigned long pwHash = simpleHash(password);
    unsigned long storedHash = strtoul(c->passwordHash, NULL, 10);

    if (storedHash == pwHash) {
        strncpy(customerIDOut, c->customerID, MAX_FIELD - 1);
        strncpy(nameOut, c->fullName, MAX_FIELD - 1);
        free(c);
        return 1;
    }

    free(c);
    return 0;
}

/* ───────── Agent Login ───────── */

int validateAgentLogin(const char *phone, const char *password,
                       char *agentIDOut, char *nameOut) {
    Agent *a = findAgentByPhone(phone);
    if (!a) return 0;

    /* Check agent is active */
    if (strcmp(a->isActive, "1") != 0) {
        free(a);
        return 0;
    }

    unsigned long pwHash = simpleHash(password);
    unsigned long storedHash = strtoul(a->passwordHash, NULL, 10);

    if (storedHash == pwHash) {
        strncpy(agentIDOut, a->agentID, MAX_FIELD - 1);
        strncpy(nameOut, a->fullName, MAX_FIELD - 1);
        free(a);
        return 1;
    }

    free(a);
    return 0;
}

/* ───────── Customer Registration ───────── */

int cmdRegisterCustomer(int argc, char *argv[]) {
    /* argv: cmd fullName email phone password address1 address2 city pincode */
    if (argc < 10) {
        fprintf(stderr, "ERROR|Usage: customer-register <fullName> <email> <phone> <password> <address1> <address2> <city> <pincode>\n");
        return 1;
    }

    const char *fullName = argv[2];
    const char *email    = argv[3];
    const char *phone    = argv[4];
    const char *password = argv[5];
    const char *address1 = argv[6];
    const char *address2 = argv[7];
    const char *city     = argv[8];
    const char *pincode  = argv[9];

    /* Validate email: must contain @ and . */
    if (!strchr(email, '@') || !strchr(email, '.')) {
        fprintf(stderr, "ERROR|Invalid email format\n");
        return 1;
    }
    if (strlen(email) > 100) {
        fprintf(stderr, "ERROR|Email too long (max 100 chars)\n");
        return 1;
    }

    /* Validate phone: exactly 10 digits */
    if (strlen(phone) != 10) {
        fprintf(stderr, "ERROR|Phone must be exactly 10 digits\n");
        return 1;
    }
    for (int i = 0; i < 10; i++) {
        if (phone[i] < '0' || phone[i] > '9') {
            fprintf(stderr, "ERROR|Phone must contain only digits\n");
            return 1;
        }
    }

    /* Validate password: min 6 chars */
    if (strlen(password) < 6) {
        fprintf(stderr, "ERROR|Password must be at least 6 characters\n");
        return 1;
    }

    /* Validate pincode: exactly 6 digits */
    if (strlen(pincode) != 6) {
        fprintf(stderr, "ERROR|Pincode must be exactly 6 digits\n");
        return 1;
    }
    for (int i = 0; i < 6; i++) {
        if (pincode[i] < '0' || pincode[i] > '9') {
            fprintf(stderr, "ERROR|Pincode must contain only digits\n");
            return 1;
        }
    }

    /* Check email uniqueness */
    Customer *existing = findCustomerByEmail(email);
    if (existing) {
        free(existing);
        fprintf(stderr, "ERROR|Email already registered\n");
        return 1;
    }

    /* Generate customer ID: CUST<timestamp> */
    Customer c;
    memset(&c, 0, sizeof(c));
    sprintf(c.customerID, "CUST%lu", (unsigned long)time(NULL));
    strncpy(c.fullName,  fullName,  MAX_FIELD - 1);
    strncpy(c.email,     email,     MAX_FIELD - 1);
    strncpy(c.phone,     phone,     MAX_FIELD - 1);

    /* Hash password */
    unsigned long hash = simpleHash(password);
    sprintf(c.passwordHash, "%lu", hash);

    strncpy(c.address1, address1, MAX_FIELD - 1);
    strncpy(c.address2, address2, MAX_FIELD - 1);
    strncpy(c.city,     city,     MAX_FIELD - 1);
    strncpy(c.pincode,  pincode,  MAX_FIELD - 1);

    getCurrentDate(c.registeredDate);
    strncpy(c.isActive, "1", MAX_FIELD - 1);

    if (!appendCustomer(&c)) {
        fprintf(stderr, "ERROR|Failed to save customer record\n");
        return 1;
    }

    printf("SUCCESS\n");
    printf("CUSTOMER_ID=%s\n", c.customerID);
    printf("NAME=%s\n", c.fullName);
    return 0;
}
