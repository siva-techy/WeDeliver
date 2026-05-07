# WeDeliver v2 — Multi-Role Parcel Dispatch & Customer Delivery Platform

> **From your doorstep to theirs. Tracked, secured, delivered.**

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Deep Market Analysis](#2-deep-market-analysis)
3. [Customer Convenience Analysis — Pain Points & Solutions](#3-customer-convenience-analysis--pain-points--solutions)
4. [Product Vision v2](#4-product-vision-v2)
5. [Role System & Access Matrix](#5-role-system--access-matrix)
6. [System Architecture v2](#6-system-architecture-v2)
7. [Folder Structure v2](#7-folder-structure-v2)
8. [Data File Schema v2](#8-data-file-schema-v2)
9. [C Module Design v2](#9-c-module-design-v2)
10. [New C Modules — Auth, Customer, Agent](#10-new-c-modules--auth-customer-agent)
11. [Data Structures Mapping v2](#11-data-structures-mapping-v2)
12. [Subprocess Command Design v2](#12-subprocess-command-design-v2)
13. [Flask Route Design v2](#13-flask-route-design-v2)
14. [Frontend Pages & Dashboard Design v2](#14-frontend-pages--dashboard-design-v2)
15. [UI/UX Design System v2](#15-uiux-design-system-v2)
16. [Complete Delivery Flow — Customer-Initiated](#16-complete-delivery-flow--customer-initiated)
17. [Security & Validation v2](#17-security--validation-v2)
18. [Environment File v2](#18-environment-file-v2)
19. [Loopholes & Solutions v2](#19-loopholes--solutions-v2)
20. [Implementation Roadmap v2](#20-implementation-roadmap-v2)
21. [Viva Explanation Points v2](#21-viva-explanation-points-v2)

---

## 1. Project Overview

**WeDeliver v2** is a full-featured parcel dispatch and customer delivery platform. This version upgrades the original staff-only internal system into a complete multi-role platform with separate, secured logins for customers, delivery agents, staff, and admins — each with their own dashboard, features, and workflows.

### What Changed from v1

| Feature | v1 | v2 |
|---|---|---|
| Login system | Single admin/staff shared file | Three separate login pools: staff/admin, customers, delivery agents |
| Customer access | Public tracking only, no login | Full customer portal: register, login, book pickup, track, pay |
| Delivery agents | Not modeled | Separate agent login, pickup assignment, handoff to hub, status updates |
| Parcel initiation | Staff creates parcel at office | Customer can initiate from home (pickup request) OR staff books at counter |
| Dashboard | One admin dashboard | Role-specific dashboards with same colour palette, different feature panels |
| Security | Simple hash in admins.txt | Role-separated credential files, session tokens, TOTP for admin |
| UI | Functional management style | Premium delivery-app grade UI (inspired by Delhivery/DTDC enterprise portals) |

### Technical Stack (unchanged philosophy, expanded scope)

| Layer | Technology | Purpose |
|---|---|---|
| Core Backend | C (parcel.exe) | All business logic, data ops, validations, queue management |
| Web Layer | Flask (Python) | Controller only — routes, sessions, API calls, subprocess bridge |
| Storage | Plain `.txt` files | All persistent data (no database) |
| Frontend | HTML5, CSS3, Vanilla JS | Premium UI, real-time status, QR, charts |
| Payment | Razorpay | Order creation, payment capture, signature verification |
| SMS | Fast2SMS | Customer and agent SMS alerts |
| Secrets | `.env` file | Keys never hardcoded |

---

## 2. Deep Market Analysis

### How Top Delivery Platforms Work (Delhivery, DTDC, FedEx, Amazon Logistics)

Modern delivery platforms split their user base into three completely separate experience layers:

**Customer Layer (B2C):**
- Self-service booking from app or web
- Real-time GPS tracking map
- OTP-based doorstep pickup confirmation
- Instant payment options (UPI, card, COD)
- Delivery preference settings (preferred time slot, safe drop)
- Push + SMS + WhatsApp notifications at every milestone
- Claim and dispute portal for lost/damaged parcels
- Digital proof of delivery (photo + signature)

**Delivery Agent Layer (Last-Mile Ops):**
- Daily assignment list auto-assigned by system
- Navigation to pickup and drop locations
- QR scan or OTP to confirm pickup at customer doorstep
- Photo upload as proof of collection
- Status update: Collected → At Hub → In Transit → Delivered
- Escalation for failed pickups (customer not home, wrong address)
- Earnings and performance dashboard

**Staff/Operations Layer (Internal):**
- Hub queue management and sorting console
- Parcel movement between hubs
- Exception handling (damaged, stuck, returned)
- Analytics, route efficiency, SLA tracking
- Fraud and suspicious booking alerts

### Market Pain Points Identified

| Pain Point | Which Apps Fail | Impact |
|---|---|---|
| No self-service booking — customer must visit branch | DTDC, local courier | High friction, low adoption |
| No real-time agent tracking — customer waits blindly | Most small couriers | Customer calls office repeatedly |
| Agent has no structured pickup flow — relies on paper | Local courier agents | Missed pickups, no proof |
| Hub handoff not recorded properly | Internal courier ops | Parcel lost between hubs |
| Customer cannot reschedule failed delivery | Many platforms | Parcel returned unnecessarily |
| No ETA for pickup — only for delivery | Most platforms | Customer has to be home all day |
| Staff dashboard mixes booking + analytics — cluttered | Poorly designed systems | Operational confusion |
| Password security weak or shared | Small teams | Unauthorized access |

### What WeDeliver v2 Implements

| Market Practice | WeDeliver v2 Implementation |
|---|---|
| Self-service customer booking | Customer portal with login, address book, order initiation |
| Agent pickup flow | Agent dashboard: assigned pickups → scan → collect → hub handoff |
| Hub-to-hub handoff tracking | C hub.c records every handoff with agent ID and timestamp |
| OTP-based pickup confirmation | C generates OTP stored in customer record; agent enters to confirm collection |
| Real-time status SMS | Fast2SMS triggered at every status change for customer and agent |
| Role-specific dashboards | Separate dashboard templates per role, same colour palette |
| Secure logins per role | Separate credential files per role, session-based access |

---

## 3. Customer Convenience Analysis — Pain Points & Solutions

This section documents every friction point a customer faces from booking to delivery, and how WeDeliver v2 solves it.

### 3.1 Booking Friction

| Pain Point | Root Cause | WeDeliver v2 Solution |
|---|---|---|
| Customer must travel to office to book | No self-service portal | Customer logs in, books pickup from home; agent comes to collect |
| Re-entering address every order | No address memory | Customer address book stored in `customers.txt`; pre-fill on booking |
| No cost estimate before booking | Charge shown only after booking | Charge calculator on booking form — C computes before submission |
| Confusing parcel type options | Poor labelling | Illustrated type selector: Normal / Fragile / Document / Medical with icon and description |
| No preferred pickup time slot | System picks time | Customer selects morning / afternoon / evening slot during booking |

### 3.2 Waiting & Visibility Friction

| Pain Point | Root Cause | WeDeliver v2 Solution |
|---|---|---|
| Customer doesn't know when agent will arrive | No pickup ETA | Pickup ETA generated by C (based on agent assignment + distance estimation) shown on customer dashboard |
| Customer has to call to know status | No notifications | SMS at every status milestone; customer dashboard shows live status |
| No way to know if parcel left their city | Hub updates not surfaced | Every hub transition visible in customer timeline |
| Tracking ID hard to remember | Long numeric ID | Customer sees their orders by label (e.g. "Order #5 - To Coimbatore") not raw ID |

### 3.3 Delivery Friction

| Pain Point | Root Cause | WeDeliver v2 Solution |
|---|---|---|
| Failed delivery — customer not informed | No advance notice | SMS sent day before expected delivery with OTP for door delivery confirmation |
| No rescheduling option — parcel returned | Single attempt treated as final | Customer portal allows rescheduling up to max attempts |
| Customer doesn't know why delivery failed | Generic "failed" status | Agent records reason (not home / locked / wrong address / refused); shown to customer |
| No proof delivery happened | Trust issue | Agent uploads delivery confirmation; status shown as Delivered with timestamp |
| Damaged parcel — no claim flow | No dispute mechanism | Customer can mark "Received Damaged" from portal; triggers flag in `fraud_alerts.txt` |

### 3.4 Payment Friction

| Pain Point | Root Cause | WeDeliver v2 Solution |
|---|---|---|
| Forced to pay before pickup confirmed | Pre-payment anxiety | Pay at booking (with Razorpay) OR select COD; COD marked pending until delivery |
| No payment receipt | Digital gap | Payment success page shows receipt with tracking ID, QR, and amount; SMS sent |
| No refund status visibility | Opaque refund process | Refund status field in customer order view (admin updates; customer sees it) |

### 3.5 Trust & Security Friction

| Pain Point | Root Cause | WeDeliver v2 Solution |
|---|---|---|
| Customer shares tracking ID publicly; full details exposed | No privacy filtering | Public track page shows status + ETA + hub only; personal data hidden |
| Agent at door not verified | No credential check | OTP system: customer receives OTP at booking; agent must enter OTP to confirm pickup |
| Customer unsure if app is legitimate | Generic UI | Premium UI, role-specific branding header, WeDeliver identity consistent |

---

## 4. Product Vision v2

| Field | Detail |
|---|---|
| Product Name | WeDeliver v2 |
| Tagline | From your doorstep to theirs. Tracked, secured, delivered. |
| Main Goal | Multi-role delivery platform with customer self-service booking, delivery agent pickup flow, hub-to-hub routing, and full staff/admin operations — all powered by C backend, Flask web layer, TXT file storage |
| Inspired By | Delhivery Business Portal, DTDC Enterprise, Amazon Logistics Agent App UX |

### User Roles v2

| Role | Who They Are | How They Access |
|---|---|---|
| Customer | Sender / person booking parcel pickup | Registers and logs in at `/customer/login` |
| Delivery Agent | Field agent who picks up and drops parcels between points | Logs in at `/agent/login` |
| Staff | Hub/office operator: updates status, processes queues | Logs in at `/login` with role=staff |
| Admin | Full system access — analytics, users, fraud, payments | Logs in at `/login` with role=admin |
| Public | Anyone with a tracking ID | No login — public `/track/<id>` page |

---

## 5. Role System & Access Matrix

### Feature Access by Role

| Feature | Public | Customer | Agent | Staff | Admin |
|---|---|---|---|---|---|
| Track parcel (limited view) | ✅ | ✅ | ✅ | ✅ | ✅ |
| View own orders | ❌ | ✅ | ❌ | ❌ | ✅ |
| Book pickup from home | ❌ | ✅ | ❌ | ❌ | ❌ |
| Pay online | ❌ | ✅ | ❌ | ❌ | ❌ |
| Reschedule failed delivery | ❌ | ✅ | ❌ | ❌ | ✅ |
| View assigned pickups | ❌ | ❌ | ✅ | ❌ | ✅ |
| Confirm pickup (OTP scan) | ❌ | ❌ | ✅ | ❌ | ❌ |
| Update parcel status | ❌ | ❌ | ✅ (limited) | ✅ | ✅ |
| Hub handoff / move next hub | ❌ | ❌ | ✅ | ✅ | ✅ |
| Book parcel at counter | ❌ | ❌ | ❌ | ✅ | ✅ |
| View dispatch queue | ❌ | ❌ | ❌ | ✅ | ✅ |
| Process dispatch queue | ❌ | ❌ | ❌ | ✅ | ✅ |
| View all parcels | ❌ | ❌ | ❌ | ✅ | ✅ |
| Analytics dashboard | ❌ | ❌ | ❌ | ✅ (limited) | ✅ (full) |
| Fraud alerts | ❌ | ❌ | ❌ | ❌ | ✅ |
| View all payments | ❌ | ❌ | ❌ | ❌ | ✅ |
| Manage staff accounts | ❌ | ❌ | ❌ | ❌ | ✅ |
| Override delivered parcel | ❌ | ❌ | ❌ | ❌ | ✅ |

### Agent Status Update Permissions (Limited)

Agents can only update to statuses relevant to their role:
- `Pickup Assigned` → `Pickup In Progress` → `Collected from Customer` → `Reached Hub`
- `Out for Delivery` → `Delivered` → `Failed Delivery`

Agents **cannot** set: `Returned to Sender`, `Override Delivered`, or any hub transit status.

### Staff Status Update Permissions

Staff can update any status **except**: Override Delivered, Returned to Sender without admin approval, or any fraud action.

---

## 6. System Architecture v2

### Architecture Diagram

```
[Browser / Customer App / Agent App]
           ↓
    Flask app.py  (routes, sessions, Razorpay, Fast2SMS)
           ↓
    subprocess.run()  [shell=False always]
           ↓
    parcel.exe  (C executable — main.c command router)
           ↓
  ┌────────────────────────────────────────────────────┐
  │  C Modules                                         │
  │  parcel.c    dispatch.c   tracking.c   search.c   │
  │  analytics.c risk.c       notification.c           │
  │  storage.c   hub.c        payment.c    fraud.c     │
  │  qr.c        auth.c (NEW) customer.c (NEW)         │
  │              agent.c (NEW)                          │
  └────────────────────────────────────────────────────┘
           ↓
  ┌─────────────────────────────────────────────────┐
  │  TXT Data Files                                  │
  │  parcels.txt      timeline.txt   notifications.txt│
  │  dispatch_queue.txt failed_deliveries.txt         │
  │  admins.txt (staff/admin)  customers.txt (NEW)   │
  │  agents.txt (NEW)          pickups.txt (NEW)      │
  │  hubs.txt   routes.txt     payments.txt           │
  │  fraud_alerts.txt          agent_assignments.txt  │
  └─────────────────────────────────────────────────┘
```

### Layer Responsibilities

| Layer | Responsibility |
|---|---|
| Flask (app.py) | Web routing, session management, Razorpay, Fast2SMS, subprocess calls, OTP generation for web layer |
| C (parcel.exe) | All core logic: parcel ops, authentication validation, agent assignment, hub queue, analytics, fraud |
| TXT Files | All persistent state |
| Frontend | Premium UI, QR rendering, status badge, Chart.js analytics |
| .env | All secrets |

### Critical Architecture Rules (Unchanged from v1, reinforced for v2)

- `app.py` must **never** directly read or write TXT data files
- All business logic stays in C
- `shell=True` is **never** used in subprocess
- All secrets live in `.env`
- No secrets in C source, HTML, or JS files
- Customer passwords are hashed in C using `simpleHash()` (same as admin)
- Agent passwords are hashed in C using `simpleHash()`
- Session stores: `user_id`, `role`, `name` — never plaintext password

---

## 7. Folder Structure v2

```
WeDeliver/
│
├── app.py                            # Flask web layer
├── .env                              # All secrets (never commit)
├── .gitignore
├── requirements.txt
│
├── Backend/
│   ├── parcel.h                      # All structs, enums, constants, declarations (UPDATED)
│   ├── main.c                        # Command router (UPDATED — new commands)
│   ├── parcel.c                      # Parcel creation and management (unchanged)
│   ├── dispatch.c                    # Dispatch queue, priority queue (unchanged)
│   ├── tracking.c                    # Status stack, timeline (UPDATED — new statuses)
│   ├── search.c                      # BST search (unchanged)
│   ├── analytics.c                   # Reports, heatmap (UPDATED — per-agent stats)
│   ├── risk.c                        # Risk scoring (unchanged)
│   ├── notification.c                # SMS messages, notification log (UPDATED)
│   ├── storage.c                     # TXT file handler (UPDATED — new files)
│   ├── hub.c                         # Hub list, routing, movement (unchanged)
│   ├── payment.c                     # Charge calc, payments.txt (unchanged)
│   ├── fraud.c                       # Fraud detection (unchanged)
│   ├── qr.c                          # QR string gen (unchanged)
│   ├── auth.c                        # NEW — unified auth validator across all roles
│   ├── customer.c                    # NEW — customer registration, address book, order history
│   ├── agent.c                       # NEW — agent assignment, pickup flow, handoff
│   └── parcel.exe                    # Compiled binary
│
├── data/
│   ├── parcels.txt                   # All parcel records (UPDATED schema)
│   ├── timeline.txt                  # Status history per parcel
│   ├── notifications.txt             # Notification log
│   ├── failed_deliveries.txt         # Failed delivery records
│   ├── dispatch_queue.txt            # Dispatch queue state
│   ├── admins.txt                    # Staff and admin credentials (unchanged format)
│   ├── customers.txt                 # NEW — customer accounts
│   ├── agents.txt                    # NEW — delivery agent accounts
│   ├── pickups.txt                   # NEW — pickup requests from customers
│   ├── agent_assignments.txt         # NEW — which agent is assigned to which parcel
│   ├── hubs.txt                      # Hub definitions
│   ├── routes.txt                    # Source-destination routes
│   ├── payments.txt                  # Payment records
│   └── fraud_alerts.txt              # Fraud alerts
│
├── templates/
│   │
│   ├── base.html                     # Common layout (UPDATED — role-aware navbar)
│   ├── error.html                    # Error page
│   │
│   │── [PUBLIC]
│   ├── index.html                    # Landing page — track + login options
│   ├── track.html                    # Public tracking result (limited info)
│   │
│   ├── [AUTH]
│   ├── login.html                    # Staff/Admin login
│   ├── customer_register.html        # Customer registration
│   ├── customer_login.html           # Customer login
│   ├── agent_login.html              # Delivery agent login
│   │
│   ├── [CUSTOMER PORTAL]
│   ├── customer_dashboard.html       # Customer home — my orders, quick actions
│   ├── customer_book_pickup.html     # Book a pickup from home
│   ├── customer_address_book.html    # Saved addresses
│   ├── customer_track_order.html     # Track my order (rich view with timeline)
│   ├── customer_payment.html         # Razorpay payment page
│   ├── customer_payment_success.html # Booking confirmed + QR
│   ├── customer_reschedule.html      # Reschedule failed delivery
│   │
│   ├── [AGENT PORTAL]
│   ├── agent_dashboard.html          # Agent home — today's pickups, deliveries
│   ├── agent_pickup_confirm.html     # OTP entry to confirm pickup at customer site
│   ├── agent_hub_handoff.html        # Mark parcel as handed to hub
│   ├── agent_delivery_confirm.html   # Mark out for delivery → delivered / failed
│   │
│   ├── [STAFF PORTAL]
│   ├── staff_dashboard.html          # Staff home — pending, dispatch, hub queue
│   ├── staff_add_parcel.html         # Counter booking form
│   ├── staff_update_status.html      # Status update form
│   ├── staff_dispatch.html           # Dispatch queue management
│   ├── staff_hubs.html               # Hub list, queue, next hub move
│   ├── staff_filters.html            # Filter by location/date
│   │
│   ├── [ADMIN PORTAL]
│   ├── admin_dashboard.html          # Admin overview — all stats, alerts
│   ├── admin_analytics.html          # Full analytics dashboard
│   ├── admin_heatmap.html            # Delivery heatmap
│   ├── admin_fraud_alerts.html       # Fraud and suspicious activity
│   ├── admin_payments.html           # All payment records
│   ├── admin_manage_staff.html       # View staff accounts
│   ├── admin_manage_agents.html      # View and assign agents
│   └── admin_add_staff.html          # Add new staff/agent account
│
└── static/
    ├── style.css                     # Global styles + role-specific overrides
    ├── script.js                     # QR generation, status polling, form logic
    └── icons/                        # SVG icons for parcel types, roles, status
```

---

## 8. Data File Schema v2

All files use pipe `|` delimiter. One record per line. Same rules as v1 apply.

### `admins.txt` (unchanged)

```
username|passwordHash|role
admin|<hash>|admin
staff1|<hash>|staff
```

`role` values: `admin` | `staff`

### `customers.txt` (NEW)

```
customerID|fullName|email|phone|passwordHash|address1|address2|city|pincode|registeredDate|isActive
```

| Field | Description |
|---|---|
| `customerID` | Auto-generated: `CUST<timestamp>` |
| `fullName` | Customer's full name |
| `email` | Login identifier |
| `phone` | 10-digit mobile number |
| `passwordHash` | `simpleHash()` from C |
| `address1` | Default address line 1 |
| `address2` | Address line 2 / landmark |
| `city` | City |
| `pincode` | 6-digit pincode |
| `registeredDate` | `YYYY-MM-DD` |
| `isActive` | `1` = active, `0` = deactivated |

### `agents.txt` (NEW)

```
agentID|fullName|phone|passwordHash|assignedHub|vehicleType|isActive|totalDeliveries|joinDate
```

| Field | Description |
|---|---|
| `agentID` | Auto-generated: `AGT<timestamp>` |
| `fullName` | Agent's full name |
| `phone` | 10-digit mobile number (login identifier) |
| `passwordHash` | `simpleHash()` from C |
| `assignedHub` | Hub name the agent operates from |
| `vehicleType` | Bike / Van / Cycle |
| `isActive` | `1` = active |
| `totalDeliveries` | Running count, updated after each delivery |
| `joinDate` | `YYYY-MM-DD` |

### `pickups.txt` (NEW)

```
pickupID|trackingID|customerID|pickupAddress|city|pincode|preferredSlot|scheduledDate|pickupOTP|pickupStatus|assignedAgentID|scheduledTime|pickedUpTime
```

| Field | Description |
|---|---|
| `pickupID` | Auto-generated: `PKP<timestamp>` |
| `trackingID` | Links to `parcels.txt` |
| `customerID` | Links to `customers.txt` |
| `pickupAddress` | Full address string for pickup |
| `city` | City of pickup |
| `pincode` | 6-digit pincode |
| `preferredSlot` | `Morning` / `Afternoon` / `Evening` |
| `scheduledDate` | `YYYY-MM-DD` |
| `pickupOTP` | 6-digit OTP generated by C; sent to customer via SMS |
| `pickupStatus` | `Pending` / `Assigned` / `In Progress` / `Collected` / `Failed` |
| `assignedAgentID` | Agent assigned to this pickup |
| `scheduledTime` | `HH:MM` estimated pickup time |
| `pickedUpTime` | Actual pickup timestamp |

### `agent_assignments.txt` (NEW)

```
assignmentID|agentID|trackingID|assignmentType|assignedDate|assignedTime|status|completedTime
```

| Field | Description |
|---|---|
| `assignmentType` | `Pickup` (from customer) / `Delivery` (last-mile) / `HubTransfer` |
| `status` | `Assigned` / `InProgress` / `Completed` / `Failed` |

### `parcels.txt` (UPDATED — 3 new fields)

```
trackingID|senderName|senderAddress|senderPhone|receiverName|receiverAddress|receiverPhone|sourceOffice|destinationOffice|currentHub|nextHub|parcelType|weight|priority|bookingDate|expectedDate|deliveryDate|status|failedAttempts|riskScore|paymentStatus|qrText|bookingType|customerID|assignedAgentID
```

New fields added at end:

| Field | Description |
|---|---|
| `bookingType` | `Counter` (staff books at office) / `Pickup` (customer books from home) |
| `customerID` | Links to `customers.txt` if booking type is Pickup; `NONE` for counter bookings |
| `assignedAgentID` | Current agent handling this parcel; `NONE` if not assigned |

### All Other Files (Unchanged from v1)

`timeline.txt`, `notifications.txt`, `failed_deliveries.txt`, `dispatch_queue.txt`, `hubs.txt`, `routes.txt`, `payments.txt`, `fraud_alerts.txt` — same schema as v1.

---

## 9. C Module Design v2

### Modules Unchanged from v1

These modules require **no changes** — their logic and function signatures remain identical:

- `parcel.c` — core parcel struct and linked list
- `search.c` — BST search
- `dispatch.c` — queue and priority queue
- `hub.c` — hub list, routing, movement
- `payment.c` — charge calculation and payment record
- `fraud.c` — fraud detection patterns
- `qr.c` — QR string generation
- `risk.c` — risk scoring

### Modules with Minor Updates

#### `parcel.h` — Add New Structs and Constants

Add the following to `parcel.h`:

```c
/* New file paths */
#define CUSTOMERS_FILE         "data/customers.txt"
#define AGENTS_FILE            "data/agents.txt"
#define PICKUPS_FILE           "data/pickups.txt"
#define AGENT_ASSIGNMENTS_FILE "data/agent_assignments.txt"

/* Customer record */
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

/* Agent record */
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

/* Pickup request record */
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

/* Agent assignment record */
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
```

Add new status values for `tracking.c`:

```c
/* v2 Status additions */
#define STATUS_PICKUP_REQUESTED    "Pickup Requested"
#define STATUS_PICKUP_ASSIGNED     "Pickup Assigned"
#define STATUS_PICKUP_IN_PROGRESS  "Pickup In Progress"
#define STATUS_COLLECTED           "Collected from Customer"
#define STATUS_REACHED_HUB         "Reached Hub"
/* All v1 statuses retained */
```

#### `tracking.c` — Updated Status Transition Table

Add v2 statuses to `isValidTransition()`:

```
Pickup Requested → Pickup Assigned
Pickup Assigned → Pickup In Progress
Pickup In Progress → Collected from Customer
Collected from Customer → Reached Hub (= Moved to Source Hub in v1 flow)
[rest of v1 flow continues unchanged]
```

#### `storage.c` — Add New File Handlers

New functions to add:
```c
Customer        *loadAllCustomers(int *count);
int              appendCustomer(Customer *c);
int              updateCustomer(Customer *c);
Customer        *findCustomerByEmail(const char *email);
Customer        *findCustomerByID(const char *customerID);

Agent           *loadAllAgents(int *count);
int              appendAgent(Agent *a);
int              updateAgent(Agent *a);
Agent           *findAgentByPhone(const char *phone);
Agent           *findAgentByID(const char *agentID);

PickupRequest   *loadAllPickups(int *count);
int              appendPickup(PickupRequest *p);
int              updatePickup(PickupRequest *p);

AgentAssignment *loadAllAssignments(int *count);
int              appendAssignment(AgentAssignment *a);
int              updateAssignment(AgentAssignment *a);
```

#### `notification.c` — New Notification Events

Add notification triggers for:
- Customer registration confirmation
- Pickup request received (with OTP)
- Agent assigned for pickup
- Parcel collected from customer
- Delivery attempt notification (day before)
- Failed delivery with reschedule link

#### `analytics.c` — New Stats

Add outputs for:
- Total customer accounts registered
- Total delivery agents active
- Pickups today (requested / collected)
- Per-agent delivery performance count
- Customer orders by city

---

## 10. New C Modules — Auth, Customer, Agent

### `auth.c` — Unified Role Authentication

**Purpose:** Single C module that validates credentials for all three login pools.

**Functions:**

```c
/* Validate staff or admin login — reads admins.txt */
int validateStaffLogin(const char *username, const char *password, char *roleOut);

/* Validate customer login — reads customers.txt by email */
int validateCustomerLogin(const char *email, const char *password, char *customerIDOut, char *nameOut);

/* Validate agent login — reads agents.txt by phone */
int validateAgentLogin(const char *phone, const char *password, char *agentIDOut, char *nameOut);
```

**Password Hashing:**
- Uses existing `simpleHash()` from `storage.c`
- Hash computed in C, compared against stored hash in TXT file
- **Never** store or compare plaintext passwords

**Subprocess Commands:**
```
parcel.exe staff-login   <username> <password>
parcel.exe customer-login <email> <password>
parcel.exe agent-login   <phone> <password>
```

**Output format (stdout):**
```
SUCCESS
ROLE=admin
NAME=Shaahir Admin
ID=admin1
```
Or on failure:
```
FAIL
REASON=Invalid credentials
```

### `customer.c` — Customer Account Management

**Purpose:** Customer registration, address book, order history.

**Functions:**

```c
/* Register new customer — validates fields, hashes password, writes customers.txt */
int registerCustomer(int argc, char *argv[]);

/* Get customer profile by ID */
int getCustomerProfile(const char *customerID);

/* List all orders for a customer (reads parcels.txt filtering by customerID) */
int listCustomerOrders(const char *customerID);

/* Book a pickup request from customer side */
int customerBookPickup(int argc, char *argv[]);

/* Generate and send pickup OTP */
int generatePickupOTP(const char *pickupID, char *otpOut);

/* Get customer's pickup requests */
int listCustomerPickups(const char *customerID);

/* Reschedule a failed delivery */
int rescheduleDelivery(const char *trackingID, const char *newDate, const char *newSlot);
```

**Key Logic in `customerBookPickup()`:**
1. Validate all fields (address, phone, pincode)
2. Call `addParcel()` to create the parcel record with `bookingType=Pickup`
3. Create `PickupRequest` record and write to `pickups.txt`
4. Generate 6-digit OTP: `sprintf(otp, "%06d", (int)(simpleHash(pickupID) % 1000000))`
5. Write OTP to `pickups.txt` in `pickupOTP` field
6. Create notification with OTP: "Your pickup OTP is XXXXXX. Share only with the WeDeliver agent."
7. Print OTP notification to stdout (Flask sends SMS)

### `agent.c` — Agent Assignment & Pickup Flow

**Purpose:** Assigns agents to pickups, manages pickup confirmation, hub handoff.

**Functions:**

```c
/* List all pickups assigned to an agent for today */
int listAgentPickups(const char *agentID);

/* List all delivery assignments for an agent for today */
int listAgentDeliveries(const char *agentID);

/* Confirm pickup by OTP — validates OTP against pickups.txt */
int confirmPickupOTP(const char *pickupID, const char *agentID, const char *enteredOTP);

/* Record hub handoff — agent marks parcel as reached hub */
int agentHubHandoff(const char *trackingID, const char *agentID, const char *hubName);

/* Mark delivery complete */
int agentMarkDelivered(const char *trackingID, const char *agentID);

/* Mark delivery failed with reason */
int agentMarkFailed(const char *trackingID, const char *agentID, const char *reason);

/* Assign agent to pickup (called by staff/admin or auto-assigned) */
int assignAgentToPickup(const char *pickupID, const char *agentID);

/* Get agent profile and stats */
int getAgentProfile(const char *agentID);

/* Update agent's total delivery count */
int incrementAgentDeliveryCount(const char *agentID);
```

**Key Logic in `confirmPickupOTP()`:**
1. Load `pickups.txt`, find record by `pickupID`
2. Compare `enteredOTP` with stored `pickupOTP` (plain compare — OTP is short-lived)
3. If match: update `pickupStatus` to `Collected`, write `pickedUpTime`
4. Update parcel status to `Collected from Customer` via `updateParcelStatus()`
5. Write timeline entry
6. Create notification: "Your parcel has been collected by our agent. Tracking ID: XXXXX"
7. Update assignment status to `Completed`

---

## 11. Data Structures Mapping v2

| Feature | Data Structure | C Module | Reason |
|---|---|---|---|
| Parcel records | Linked List | `parcel.c` | Dynamic count, insertion-order traversal |
| Dispatch queue | Queue (FIFO) | `dispatch.c` | First-booked dispatched first |
| Hub queue | Queue (FIFO) | `dispatch.c` / `hub.c` | Arrival-order processing |
| Urgent parcel ordering | Priority Queue | `dispatch.c` | Emergency before Normal |
| Tracking number search | BST | `search.c` | O(log n) lookup by numeric ID |
| Status history | Stack (LIFO) | `tracking.c` | Latest status shown first |
| Analytics computation | File traversal + arrays | `analytics.c` | Sequential scan over all records |
| Customer records | Array (in-memory) | `customer.c` / `storage.c` | Fixed-size batch load for search |
| Agent records | Array (in-memory) | `agent.c` / `storage.c` | Small count, batch load acceptable |
| Pickup OTP | Plain field in struct | `customer.c` | Short-lived, single-use, compare and invalidate |
| Agent assignments | Array (in-memory) | `agent.c` / `storage.c` | Filter by agentID and date |
| Notifications | Append-only file | `notification.c` | Sequential log |
| Fraud detection | File traversal + counters | `fraud.c` | Pattern match across all records |

---

## 12. Subprocess Command Design v2

All commands called from `app.py`:

```python
result = subprocess.run(
    ["./Backend/parcel.exe", "command", "arg1", "arg2", ...],
    capture_output=True, text=True, timeout=10
)
```

**`shell=True` is never used.**

### Auth Commands (NEW)

| Command | Arguments | Output |
|---|---|---|
| `staff-login` | `username password` | `SUCCESS\nROLE=admin\nNAME=...\nID=...` or `FAIL\nREASON=...` |
| `customer-login` | `email password` | `SUCCESS\nCUSTOMER_ID=...\nNAME=...` or `FAIL\nREASON=...` |
| `agent-login` | `phone password` | `SUCCESS\nAGENT_ID=...\nNAME=...` or `FAIL\nREASON=...` |

### Customer Commands (NEW)

| Command | Arguments | Description |
|---|---|---|
| `customer-register` | `fullName email phone password address1 address2 city pincode` | Register new customer |
| `customer-profile` | `customerID` | Get customer profile |
| `customer-orders` | `customerID` | List all orders for customer |
| `customer-pickups` | `customerID` | List all pickup requests |
| `customer-book-pickup` | `customerID senderName senderPhone pickupAddress city pincode receiverName receiverAddress receiverPhone destinationOffice parcelType weight priority preferredSlot scheduledDate` | Book pickup from home |
| `reschedule-delivery` | `trackingID newDate newSlot` | Reschedule failed delivery |

### Agent Commands (NEW)

| Command | Arguments | Description |
|---|---|---|
| `agent-pickups` | `agentID` | List today's pickup assignments |
| `agent-deliveries` | `agentID` | List today's delivery assignments |
| `confirm-pickup-otp` | `pickupID agentID otp` | Validate OTP and confirm pickup |
| `agent-hub-handoff` | `trackingID agentID hubName` | Mark parcel handed to hub |
| `agent-delivered` | `trackingID agentID` | Mark delivery complete |
| `agent-failed` | `trackingID agentID reason` | Mark delivery failed |
| `agent-profile` | `agentID` | Get agent stats |

### Staff/Admin Commands (NEW)

| Command | Arguments | Description |
|---|---|---|
| `assign-agent` | `pickupID agentID` | Assign agent to pickup request |
| `list-pickups` | — | All pending pickup requests |
| `add-staff` | `username password role` | Add new staff/agent account |
| `list-staff` | — | All staff accounts |
| `list-agents` | — | All agent accounts |
| `agent-analytics` | — | Per-agent delivery performance |

### All v1 Commands Retained (Unchanged)

`add`, `track`, `update-status`, `dispatch-add`, `dispatch-list`, `dispatch-process`, `hub-route`, `hub-queue`, `move-next-hub`, `filter-location`, `filter-date`, `filter-location-date`, `analytics`, `heatmap`, `risk`, `failed`, `notifications`, `payment-success`, `fraud-check`, `qr`, `fraud-alerts`

---

## 13. Flask Route Design v2

### Public Routes

| Method | Route | Description |
|---|---|---|
| GET | `/` | Landing page — hero, track input, login options |
| POST | `/track` | Submit tracking ID |
| GET | `/track/<tracking_id>` | Public tracking result (limited info) |
| GET | `/qr/<tracking_id>` | QR tracking page |

### Staff/Admin Auth Routes

| Method | Route | Description |
|---|---|---|
| GET/POST | `/login` | Staff/Admin login — subprocess `staff-login` |
| GET | `/logout` | Clear session |

### Customer Auth Routes

| Method | Route | Description |
|---|---|---|
| GET | `/customer/register` | Registration form |
| POST | `/customer/register` | Call `customer-register` subprocess |
| GET/POST | `/customer/login` | Customer login — subprocess `customer-login` |
| GET | `/customer/logout` | Clear customer session |

### Agent Auth Routes

| Method | Route | Description |
|---|---|---|
| GET/POST | `/agent/login` | Agent login — subprocess `agent-login` |
| GET | `/agent/logout` | Clear agent session |

### Customer Portal Routes

| Method | Route | Description |
|---|---|---|
| GET | `/customer/dashboard` | Customer home — orders, quick actions |
| GET | `/customer/book-pickup` | Booking form |
| POST | `/customer/book-pickup` | Call `customer-book-pickup`, get tracking ID, redirect to payment |
| GET | `/customer/payment/<tracking_id>` | Razorpay payment page |
| POST | `/customer/create-order` | Flask creates Razorpay order |
| POST | `/customer/payment-success` | Verify signature, call `payment-success` |
| GET | `/customer/orders` | All orders list |
| GET | `/customer/order/<tracking_id>` | Rich order detail with timeline |
| GET | `/customer/reschedule/<tracking_id>` | Reschedule form |
| POST | `/customer/reschedule/<tracking_id>` | Call `reschedule-delivery` |
| GET | `/customer/addresses` | Address book |

### Agent Portal Routes

| Method | Route | Description |
|---|---|---|
| GET | `/agent/dashboard` | Agent home — today's pickups and deliveries |
| GET | `/agent/pickups` | Today's pickup list |
| POST | `/agent/confirm-pickup` | Submit OTP — calls `confirm-pickup-otp` |
| POST | `/agent/hub-handoff` | Record hub handoff — calls `agent-hub-handoff` |
| GET | `/agent/deliveries` | Today's delivery assignments |
| POST | `/agent/mark-delivered` | Mark delivered — calls `agent-delivered` |
| POST | `/agent/mark-failed` | Mark failed — calls `agent-failed` |
| GET | `/agent/profile` | Agent performance stats |

### Staff Portal Routes

| Method | Route | Description |
|---|---|---|
| GET | `/staff/dashboard` | Staff home |
| GET/POST | `/staff/add-parcel` | Counter booking form |
| GET/POST | `/staff/update-status` | Status update |
| GET | `/staff/dispatch` | Dispatch queue |
| POST | `/staff/dispatch-add` | Add to dispatch queue |
| POST | `/staff/dispatch-process` | Process next in queue |
| GET | `/staff/hubs` | Hub queue and move |
| POST | `/staff/move-next-hub` | Move parcel to next hub |
| GET | `/staff/filters` | Filter parcels |
| POST | `/staff/filter-location` | Filter by location |
| POST | `/staff/filter-date` | Filter by date |
| GET | `/staff/pickups` | View pending pickup requests |
| POST | `/staff/assign-agent` | Assign agent to pickup |

### Admin Portal Routes

| Method | Route | Description |
|---|---|---|
| GET | `/admin/dashboard` | Full admin overview |
| GET | `/admin/analytics` | Full analytics |
| GET | `/admin/heatmap` | Delivery heatmap |
| GET | `/admin/fraud-alerts` | Fraud alerts |
| GET | `/admin/payments` | All payments |
| GET | `/admin/staff` | Staff accounts list |
| GET | `/admin/agents` | Agent accounts list |
| GET/POST | `/admin/add-staff` | Add staff or agent account |
| GET | `/admin/pickups` | All pickup requests |

### Flask Session Rules

- **Customer session keys:** `customer_id`, `customer_name`, `role=customer`
- **Agent session keys:** `agent_id`, `agent_name`, `role=agent`
- **Staff/Admin session keys:** `username`, `staff_name`, `role=staff` or `role=admin`
- All portals check `session.get('role')` at route entry using a decorator
- Session keys never store passwords or hashes
- `PERMANENT_SESSION_LIFETIME` set to 2 hours

### Route Protection Decorators in `app.py`

```python
def customer_required(f):
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') != 'customer':
            return redirect(url_for('customer_login'))
        return f(*args, **kwargs)
    return decorated

def agent_required(f):
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') != 'agent':
            return redirect(url_for('agent_login'))
        return f(*args, **kwargs)
    return decorated

def staff_required(f):
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') not in ('staff', 'admin'):
            return redirect(url_for('login'))
        return f(*args, **kwargs)
    return decorated

def admin_required(f):
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') != 'admin':
            return redirect(url_for('login'))
        return f(*args, **kwargs)
    return decorated
```

---

## 14. Frontend Pages & Dashboard Design v2

### Design Philosophy

> "Same visual identity. Different mission per role."

All four portals use the **identical colour palette, typography, card style, and spacing system**. What changes per role:
- The sidebar/nav items (only show features relevant to that role)
- The dashboard panels (widgets differ — agent sees pickup list, customer sees order cards, admin sees analytics)
- The page header role badge ("Customer Portal" / "Agent Dashboard" / "Staff Console" / "Admin Control")

### `base.html` — Role-Aware Layout

```html
<!-- Role badge in top navbar -->
<span class="role-badge role-{{ session.role }}">
  {% if session.role == 'customer' %}Customer Portal
  {% elif session.role == 'agent' %}Agent Dashboard
  {% elif session.role == 'staff' %}Staff Console
  {% elif session.role == 'admin' %}Admin Control
  {% else %}WeDeliver
  {% endif %}
</span>

<!-- Sidebar nav items injected by role from Flask context variable -->
```

Flask passes `nav_items` list to every template. `base.html` renders them. Nav items are set per role in each route decorator.

### Landing Page — `index.html`

- Hero: WeDeliver logo, tagline "From your doorstep to theirs"
- Large tracking input box front and center
- Three login cards below: Customer / Agent / Staff+Admin — each links to respective login
- Feature highlights: "Book from home" / "Live tracking" / "Secure delivery"
- No login required to track

### Customer Dashboard — `customer_dashboard.html`

Panels:
1. **Welcome bar** — "Good morning, [name]. You have [N] active orders."
2. **Active Orders** — Card grid, each showing: tracking ID label, status badge, next milestone, ETA
3. **Quick Actions** — "Book a Pickup" button, "Track a Parcel" input
4. **Recent Notifications** — last 3 SMS events for this customer's parcels
5. **Pickup Requests** — any pending pickups with OTP display (blurred until tapped/hovered)

### Customer Book Pickup — `customer_book_pickup.html`

Form sections:
1. **Parcel Details** — type selector (illustrated icons), weight slider, priority selector
2. **Receiver Details** — name, phone, full address, city, pincode, destination office
3. **Pickup Address** — pre-filled from address book or enter new; slot selector (Morning / Afternoon / Evening), date picker
4. **Cost Estimate** — live charge preview (calls charge endpoint on weight/priority change)
5. **Payment Option** — Online (Razorpay) or COD selector
6. **Submit** — "Book Pickup" button

### Customer Order Detail — `customer_track_order.html`

Sections:
1. **Status Hero** — large coloured status card: "Your parcel is Out for Delivery"
2. **Progress Stepper** — horizontal or vertical step: Booked → Collected → In Transit → Delivered (active step highlighted)
3. **Timeline** — full event history, newest at top
4. **Parcel Info** — type, weight, destination, ETA
5. **Agent Info** — assigned agent name (no phone exposed), expected pickup time
6. **QR Code** — generate from qrText field
7. **Reschedule** — shown only if status is `Failed Delivery`

### Agent Dashboard — `agent_dashboard.html`

Panels:
1. **Today's Summary** — "3 pickups / 5 deliveries / 2 completed"
2. **Pickups Pending** — card list: customer name (no full address shown in list), slot, OTP entry button
3. **Deliveries Pending** — card list: receiver name, destination address, status badge
4. **Completed Today** — collapsible list
5. **Performance** — total deliveries (lifetime), today's count

### Agent Pickup Confirm — `agent_pickup_confirm.html`

- Pickup address shown
- OTP input field (6-digit keypad-style input)
- Submit button → calls `/agent/confirm-pickup`
- On success: shows "Parcel Collected ✓" + next step instruction

### Agent Hub Handoff — `agent_hub_handoff.html`

- Tracking ID display
- Hub name selector (pre-filled from parcel's nextHub)
- "Mark as Handed to Hub" button
- Confirmation page with timestamp

### Staff Dashboard — `staff_dashboard.html`

Panels:
1. **Queue Alert** — "Dispatch Queue: 4 parcels waiting"
2. **Pending Pickups** — requests needing agent assignment
3. **Hub Queue Status** — count per hub, busiest highlighted
4. **Recent Activity** — last 5 status updates
5. **Quick Actions** — "Add Counter Parcel", "Process Dispatch", "Move to Next Hub"

### Admin Dashboard — `admin_dashboard.html`

Panels:
1. **KPI Row** — 6 stat cards: Total Parcels / Delivered / Failed / Active Customers / Active Agents / Revenue Collected
2. **Alert Strip** — fraud alerts count, high-risk parcel count (red if > 0)
3. **Analytics Preview** — mini chart (deliveries this week)
4. **Pending Pickups** — count with link to full list
5. **Agent Performance** — top 3 agents by deliveries today
6. **Quick Actions** — all admin functions

### All Other Pages

Follow the same card-based layout:
- `staff_add_parcel.html` — same as v1 `add_parcel.html`, staff role only
- `admin_analytics.html` — full Chart.js charts, same as v1 `analytics.html`
- `admin_fraud_alerts.html` — same as v1 `fraud_alerts.html`
- `admin_payments.html` — full payment table
- Login pages — single-column centered card, logo top, form below, error flash

---

## 15. UI/UX Design System v2

### Colour Palette (Same as v1 — applies to all roles)

| Token | Name | Hex | Usage |
|---|---|---|---|
| `--color-primary` | Dark Navy | `#0F172A` | Navbar, headings, primary text |
| `--color-accent` | Electric Blue | `#2563EB` | Primary buttons, links, highlights |
| `--color-accent-hover` | Bright Blue | `#1D4ED8` | Button hover state |
| `--color-amber` | Amber | `#F59E0B` | Warning badges, in-transit status |
| `--color-bg` | Light Gray | `#F8FAFC` | Page background |
| `--color-card` | White | `#FFFFFF` | All cards, modals |
| `--color-success` | Green | `#16A34A` | Delivered, payment success |
| `--color-warning` | Orange | `#EA580C` | Pending, out for delivery |
| `--color-danger` | Red | `#DC2626` | Failed, high risk, fraud alerts |
| `--color-muted` | Slate | `#64748B` | Secondary text, subheadings |
| `--color-border` | Light Border | `#E2E8F0` | Card borders, dividers |

### Role Accent Strip (Only distinguishing colour per role)

Each role portal shows a **1-line coloured top strip** on the navbar to visually differentiate — everything else stays identical:

| Role | Strip Colour | Label |
|---|---|---|
| Customer | `#2563EB` (Blue) | Customer Portal |
| Agent | `#059669` (Emerald) | Agent Dashboard |
| Staff | `#7C3AED` (Violet) | Staff Console |
| Admin | `#0F172A` (Navy, slightly thicker) | Admin Control |

### Typography

| Element | Font | Size | Weight |
|---|---|---|---|
| Page title | Inter / System | 24px | 700 |
| Section heading | Inter / System | 18px | 600 |
| Body text | Inter / System | 14px | 400 |
| Badge / label | Inter / System | 12px | 600 uppercase |
| KPI number | Inter / System | 32px | 700 |

### Card System

All cards follow:
- White background, `border-radius: 12px`
- `box-shadow: 0 1px 3px rgba(0,0,0,0.08)`
- `padding: 20px 24px`
- Border: `1px solid var(--color-border)`

### Status Badge Colours (Same as v1, extended for v2)

| Status | Background | Text |
|---|---|---|
| Pickup Requested | `#EFF6FF` | `#1D4ED8` |
| Pickup Assigned | `#F0FDF4` | `#15803D` |
| Pickup In Progress | `#FFFBEB` | `#B45309` |
| Collected from Customer | `#F0FDF4` | `#15803D` |
| Booked | `#EFF6FF` | `#1D4ED8` |
| Payment Pending | `#FFF7ED` | `#C2410C` |
| Payment Completed | `#F0FDF4` | `#15803D` |
| In Transit / At Hub | `#F5F3FF` | `#6D28D9` |
| Out for Delivery | `#FFF7ED` | `#C2410C` |
| Delivered | `#F0FDF4` | `#15803D` |
| Failed Delivery | `#FFF1F2` | `#BE123C` |
| Returned to Sender | `#F8FAFC` | `#475569` |

### Progress Stepper Component

Used in customer order detail view. Steps: Booked → Collected → In Transit → Out for Delivery → Delivered. CSS-only, no JS dependency. Active step shown with filled circle and blue color. Completed steps show green check.

### OTP Display Component

On customer dashboard for pending pickups:
- OTP shown blurred by default (`filter: blur(5px)`)
- "Reveal OTP" button removes blur for 30 seconds, then re-blurs
- Instruction: "Share this with the WeDeliver agent only"

### Form Input Standards

- All inputs: `border: 1.5px solid var(--color-border)`, `border-radius: 8px`, `padding: 10px 14px`
- Focus: `border-color: var(--color-accent)`, `outline: none`, `box-shadow: 0 0 0 3px rgba(37,99,235,0.1)`
- Error state: `border-color: var(--color-danger)`, red helper text below
- Disabled state: `background: #F8FAFC`, `color: var(--color-muted)`

---

## 16. Complete Delivery Flow — Customer-Initiated

This is the primary new flow introduced in v2. This does **not** replace counter booking — both flows co-exist.

### Flow A — Customer Books Pickup from Home

```
1. Customer opens WeDeliver → clicks "Customer Portal"
2. Customer logs in (email + password) → Flask calls `customer-login`
3. C validates against customers.txt → returns CUSTOMER_ID + NAME
4. Flask sets session: role=customer, customer_id, customer_name
5. Customer redirected to /customer/dashboard

6. Customer clicks "Book a Pickup"
7. Fills form: parcel details, receiver address, pickup address, preferred slot, date
8. Frontend shows live charge estimate (Flask calls `calculate-charge` subprocess)
9. Customer clicks "Book Pickup"
10. Flask calls: parcel.exe customer-book-pickup <all fields>
11. C (customer.c):
    a. Validates all fields
    b. Calls addParcel() → creates parcel record with bookingType=Pickup, customerID
    c. Creates PickupRequest record → writes to pickups.txt
    d. Generates 6-digit OTP → writes to pickupOTP field in pickups.txt
    e. Creates notification: "Pickup booked. OTP: XXXXXX. Do not share except with agent."
    f. Prints tracking ID, charge, OTP notification to stdout
12. Flask captures stdout
13. Flask sends OTP SMS to customer via Fast2SMS
14. Flask redirects to /customer/payment/<tracking_id>

15. Customer pays via Razorpay (or selects COD)
16. On payment: Flask calls `payment-success` subprocess
17. C updates payments.txt and parcel paymentStatus
18. Flask renders customer_payment_success.html with QR + tracking ID

19. OTP shown on customer dashboard (blurred by default)
```

### Flow B — Staff Assigns Agent to Pickup

```
20. Staff logs in → /staff/dashboard shows "Pending Pickups: N"
21. Staff opens /staff/pickups → sees customer pickup requests with details
22. Staff selects an agent from dropdown → clicks "Assign Agent"
23. Flask calls: parcel.exe assign-agent <pickupID> <agentID>
24. C (agent.c):
    a. Updates pickups.txt: pickupStatus=Assigned, assignedAgentID
    b. Creates AgentAssignment record in agent_assignments.txt
    c. Updates parcel status to "Pickup Assigned"
    d. Creates notification for agent: "New pickup assigned. Customer: [name], Slot: [slot], Address: [address]"
    e. Prints agent notification to stdout
25. Flask sends SMS to agent via Fast2SMS
26. Parcel status updated in customer's dashboard
```

### Flow C — Agent Confirms Pickup at Customer's Door

```
27. Agent logs in → /agent/dashboard shows today's pickups
28. Agent travels to customer address
29. Agent opens /agent/pickups → taps "Confirm Pickup" for the assignment
30. Agent enters OTP from customer (customer shows OTP from dashboard)
31. Flask calls: parcel.exe confirm-pickup-otp <pickupID> <agentID> <otp>
32. C (agent.c):
    a. Loads pickups.txt, finds record by pickupID
    b. Compares enteredOTP with stored pickupOTP
    c. If match: updates pickupStatus=Collected, writes pickedUpTime
    d. Updates parcel status to "Collected from Customer"
    e. Writes timeline entry
    f. Creates notification for customer: "Parcel collected by agent. TrackingID: XXXXX"
    g. Prints notification to stdout
33. Flask sends SMS to customer
34. Agent's dashboard updates: pickup marked ✓
35. Customer's dashboard: status updated to "Collected from Customer"
```

### Flow D — Agent Hands Off to Hub

```
36. Agent arrives at source hub with parcel
37. Agent opens /agent/hub-handoff → selects parcel, hub pre-filled
38. Flask calls: parcel.exe agent-hub-handoff <trackingID> <agentID> <hubName>
39. C:
    a. Updates parcel status to "Reached Hub" (= Moved to Source Hub)
    b. Writes timeline entry with hubName and agent
    c. Adds parcel to hub's dispatch queue via dispatch.c
    d. Creates notification: "Parcel reached [HubName]. Next stop: [nextHub]"
40. Staff console now shows parcel in hub queue
```

### Flow E — Hub-to-Hub Transit (Unchanged from v1)

```
41. Staff processes dispatch queue at hub
42. Parcel moves through intermediate hubs as per route
43. Status updates at each hub: Reached Regional Hub → Reached Sorting Hub → Reached Destination Hub
44. SMS at each hub transition to customer
```

### Flow F — Last-Mile Delivery by Agent

```
45. When parcel reaches Destination Hub, system creates delivery assignment
46. Admin/staff assigns delivery agent for last-mile
47. Agent sees delivery in /agent/deliveries
48. Agent picks up from hub, delivers to receiver
49. On delivery: Agent opens /agent/mark-delivered → submits
50. Flask calls: parcel.exe agent-delivered <trackingID> <agentID>
51. C:
    a. Updates parcel status to "Delivered"
    b. Records deliveryDate
    c. Increments agent's totalDeliveries counter
    d. Creates SMS for customer: "Your parcel has been delivered. Tracking: XXXXX"
52. Customer dashboard shows: "Delivered ✓"

On Failed Delivery:
53. Agent submits: parcel.exe agent-failed <trackingID> <agentID> <reason>
54. C records failure, updates failedAttempts count
55. If failedAttempts < MAX: customer gets rescheduling SMS
56. Customer opens /customer/reschedule/<trackingID> → picks new date/slot
57. System reassigns to agent for next attempt
58. If failedAttempts >= MAX: status → Returned to Sender
```

---

## 17. Security & Validation v2

### New Authentication Rules

| Rule | Detail |
|---|---|
| Customer login by email | `customers.txt` searched by email field; hash compared |
| Agent login by phone number | `agents.txt` searched by phone field; hash compared |
| Staff/Admin login by username | `admins.txt` searched by username; hash compared |
| No cross-role login sharing | Each login endpoint only calls its corresponding C function |
| Session role check on every route | Decorator pattern — no route skips role check |
| Customer cannot access agent routes | `session.role == 'customer'` check; redirect if wrong role |
| OTP single-use concept | After pickup confirmed, OTP field in pickups.txt can be cleared or marked used |
| OTP exposure limited | OTP only shown on customer's own logged-in dashboard; never in public tracking |

### Input Validation Rules (Extended from v1)

| Field | Rule |
|---|---|
| Email (customer login) | Must contain `@` and `.`, max 100 chars |
| Phone (agent login) | Must be exactly 10 digits, no letters |
| Password (all roles) | Min 6 chars; validated length in C before hashing |
| Pincode | Must be exactly 6 digits |
| Preferred slot | Must be one of: `Morning`, `Afternoon`, `Evening` |
| Scheduled date | Must be today or future, format `YYYY-MM-DD` |
| OTP (agent entry) | Must be exactly 6 digits |
| CustomerID in request | Must match session `customer_id`; prevents accessing another customer's data |
| AgentID in request | Must match session `agent_id`; prevents agent impersonation |

### Privacy Rules

| Data | Public Track Page | Customer View | Agent View | Staff View | Admin View |
|---|---|---|---|---|---|
| Tracking status | ✅ | ✅ | ✅ | ✅ | ✅ |
| Current hub | ✅ | ✅ | ✅ | ✅ | ✅ |
| Expected delivery date | ✅ | ✅ | ✅ | ✅ | ✅ |
| Sender full name | ❌ | ✅ (own orders) | ❌ | ✅ | ✅ |
| Sender phone | ❌ | ✅ (own orders) | ❌ | ✅ | ✅ |
| Receiver address | ❌ | ✅ (own orders) | ✅ (assigned only) | ✅ | ✅ |
| Receiver phone | ❌ | ✅ (own orders) | ✅ (assigned only) | ✅ | ✅ |
| OTP | ❌ | ✅ (own, blurred) | Agent gets it verbally | ❌ | ✅ |
| Payment amount | ❌ | ✅ (own orders) | ❌ | ❌ | ✅ |

### Subprocess Security (Same as v1, now with 3 login commands)

- All 3 login commands pass credentials as list arguments — never shell-interpolated
- C `validateCustomerLogin()` and `validateAgentLogin()` do not print passwords to stdout
- Agent ID and Customer ID passed in requests validated against session before subprocess call

---

## 18. Environment File v2

### `.env` Format

```
FLASK_SECRET_KEY=replace_with_your_long_random_secret

RAZORPAY_KEY_ID=replace_with_razorpay_key_id
RAZORPAY_KEY_SECRET=replace_with_razorpay_key_secret

FAST2SMS_API_KEY=replace_with_fast2sms_api_key
ENABLE_REAL_SMS=false

# Session lifetime in seconds (7200 = 2 hours)
SESSION_LIFETIME_SECONDS=7200
```

### Loading in `app.py`

```python
from dotenv import load_dotenv
import os
from datetime import timedelta

load_dotenv()

app.secret_key = os.getenv("FLASK_SECRET_KEY", "dev-secret-key")
app.permanent_session_lifetime = timedelta(
    seconds=int(os.getenv("SESSION_LIFETIME_SECONDS", 7200))
)

RZP_KEY_ID     = os.getenv("RAZORPAY_KEY_ID", "")
RZP_KEY_SECRET = os.getenv("RAZORPAY_KEY_SECRET", "")
FAST2SMS_API   = os.getenv("FAST2SMS_API_KEY", "")
SMS_ENABLED    = os.getenv("ENABLE_REAL_SMS", "false").lower() == "true"
```

---

## 19. Loopholes & Solutions v2

All v1 loopholes and solutions remain. New ones added for v2:

| Loophole | Risk | Solution |
|---|---|---|
| Customer accesses another customer's order | Data privacy breach | All customer routes verify `session.customer_id == requested customerID` |
| Agent enters random OTP guessing loop | Brute force pickup confirmation | After 3 wrong OTP attempts, pickupStatus set to `OTP Failed`; requires staff reset |
| Customer books pickup but never pays (COD) | Revenue risk | COD flagged as `paymentStatus=COD Pending`; parcel not dispatched to delivery until COD confirmed by agent at doorstep |
| Agent marks delivery as done without actually delivering | Fake delivery | Fraud.c tracks agent with 3+ same-day "delivered" without matching OTP | flags alert |
| Customer registers fake email | No verification | Email format validated in C; email uniqueness checked against customers.txt |
| Two agents assigned to same pickup | Duplicate pickup | `assignAgentToPickup()` checks existing assignment before writing; rejects if already assigned |
| Agent sees all customers' personal data | Privacy | `agent-pickups` command only returns assigned pickups for that agentID; no bulk customer data |
| Cross-role session reuse | Security bypass | Session includes `role` field; every decorator checks exact role match, not just existence |
| Customer reschedules beyond max attempts | Infinite rescheduling | `rescheduleDelivery()` in C reads `failedAttempts`; rejects if >= MAX_DELIVERY_ATTEMPTS |
| Staff adds agent account with admin role | Privilege escalation | `add-staff` command: only `admin` session role can set role=admin; staff session can only add role=staff or role=agent |
| OTP visible on shared screen | Social engineering | OTP blurred by default in HTML; CSS blur, not hidden |
| COD parcel status manipulated by agent | Revenue bypass | COD confirmation is a separate C command `agent-confirm-cod`; updates payment record independently |

---

## 20. Implementation Roadmap v2

Build order preserves the Phase 1–6 foundation from v1, then adds v2 layers.

### Phase 1 — Foundation (From v1, unchanged)

Build and verify:
- `parcel.h`, `storage.c`, `parcel.c`, `main.c`
- `add` and `track` subprocess commands
- `add_parcel` and `track` templates
- Counter booking flow end-to-end

### Phase 2 — Status, Dispatch, Hub (From v1, unchanged)

Build and verify:
- `tracking.c`, `dispatch.c`, `hub.c`, `notification.c`
- Status update, dispatch queue, hub movement
- SMS terminal print

### Phase 3 — Payment, QR, Analytics, Risk (From v1, unchanged)

Build and verify:
- `payment.c`, `qr.c`, `analytics.c`, `risk.c`, `fraud.c`, `search.c`
- Razorpay integration, QR display, analytics dashboard, heatmap

### Phase 4 — Multi-Role Auth (NEW v2 Phase)

**Target: Separate login for all three role pools**

- [ ] Add `Customer`, `Agent`, `PickupRequest`, `AgentAssignment` structs to `parcel.h`
- [ ] Write `customers.txt` and `agents.txt` with sample records
- [ ] Write `auth.c` with `validateCustomerLogin()` and `validateAgentLogin()`
- [ ] Add `staff-login`, `customer-login`, `agent-login` commands to `main.c`
- [ ] Write `customer_login.html` and `agent_login.html` templates
- [ ] Add `/customer/login` and `/agent/login` routes to `app.py`
- [ ] Add `customer_required`, `agent_required`, `admin_required` decorators
- [ ] Test all three logins independently; verify session isolation

### Phase 5 — Customer Portal (NEW v2 Phase)

**Target: Customer self-service booking and tracking**

- [ ] Write `customer.c` with `registerCustomer()`, `customerBookPickup()`, `listCustomerOrders()`
- [ ] Add `customer-register`, `customer-book-pickup`, `customer-orders` commands to `main.c`
- [ ] Update `storage.c` to handle `customers.txt` and `pickups.txt`
- [ ] Build `customer_register.html`, `customer_dashboard.html`, `customer_book_pickup.html`
- [ ] Build `customer_track_order.html` with progress stepper
- [ ] Integrate Razorpay for customer payment (copy v1 payment flow to customer routes)
- [ ] Add OTP reveal component to `customer_dashboard.html`
- [ ] Test: register → login → book pickup → pay → see order on dashboard

### Phase 6 — Agent Portal (NEW v2 Phase)

**Target: Agent pickup confirmation, hub handoff, delivery marking**

- [ ] Write `agent.c` with `confirmPickupOTP()`, `agentHubHandoff()`, `agentMarkDelivered()`, `agentMarkFailed()`
- [ ] Update `storage.c` to handle `agents.txt` and `agent_assignments.txt`
- [ ] Add all agent subprocess commands to `main.c`
- [ ] Build `agent_dashboard.html`, `agent_pickup_confirm.html`, `agent_hub_handoff.html`, `agent_delivery_confirm.html`
- [ ] Add staff route `/staff/pickups` and `/staff/assign-agent`
- [ ] Test full Customer-initiated flow (Phases 4–6 combined):
  - Customer books → Staff assigns agent → Agent confirms OTP → Agent hands to hub → Hub transit → Agent delivers → Customer sees Delivered

### Phase 7 — Role Dashboards & UI Polish (NEW v2 Phase)

**Target: Premium UI, role-specific dashboards, consistent design**

- [ ] Implement CSS design system in `style.css`: colour tokens, card system, badge variants, form inputs
- [ ] Implement role accent strip in `base.html`
- [ ] Build `staff_dashboard.html` with pending pickups panel
- [ ] Build `admin_dashboard.html` with KPI cards, agent performance, alert strip
- [ ] Add OTP blur/reveal component in `style.css` and `script.js`
- [ ] Add progress stepper component for customer order view
- [ ] Ensure all pages use consistent card, badge, button, and form standards
- [ ] Test on desktop and basic mobile view (responsive CSS)

### Phase 8 — Security, Validation & Edge Cases

- [ ] Add OTP attempt counter to `agent.c` (3 wrong attempts → lock pickup)
- [ ] Add cross-role session validation (test customer trying to access `/agent/` route)
- [ ] Add agent assignment uniqueness check in `agent.c`
- [ ] Add reschedule limit check in `customer.c`
- [ ] Validate all new form inputs (email, pincode, slot, OTP)
- [ ] Test fraud detection still works for customer-initiated bookings
- [ ] End-to-end integration test: all 4 logins, full delivery lifecycle

---

## 21. Viva Explanation Points v2

### Why Three Separate Login Pools?

In production systems, different user types have completely different risk profiles and access needs. A customer should never see another customer's data. An agent should only see their assigned work. A staff member should process queues. An admin has full access. Mixing them in one login pool is a security risk and a UX failure. WeDeliver v2 enforces strict role boundaries at three levels: the C authentication function, the Flask session, and the route decorator.

### Why C for Customer and Agent Logic (not Python)?

All business logic — including OTP generation, customer registration, agent assignment, and pickup confirmation — stays in C. Flask is only a web controller. Moving even one business operation to Python would break the architecture's core rule: Flask must never directly handle data. This also demonstrates that C can effectively model complex domain operations beyond just data structures.

### How OTP Works (Without a Database)

The pickup OTP is a 6-digit number generated by `simpleHash(pickupID) % 1000000`. It is stored as a plain field in `pickups.txt` alongside the pickup record. When the agent enters the OTP, `confirmPickupOTP()` in C reads the file, finds the record, and compares directly. This models a simple, stateless OTP system without any external service — appropriate for a TXT-file-based project.

### Why Not Store Passwords in Plain Text?

Even in a college project, plain text passwords are never acceptable. `simpleHash()` from `storage.c` produces a deterministic numeric hash. The hash is compared — the password is never stored. This teaches the concept of one-way hashing even without using cryptographic libraries.

### What Data Structures Were Added in v2?

- **Arrays** (in-memory) for Customer and Agent records: Customer and Agent counts are small and bounded, so loading all records into a fixed-size array and doing linear search is simple and effective for TXT-based storage.
- **Plain struct field** for OTP: OTPs don't need a complex structure — they are a single value per pickup record, stored and compared directly.
- **All v1 data structures unchanged**: Linked list (parcels), Queue (dispatch), Priority Queue (urgent parcels), BST (tracking search), Stack (timeline) — all retained.

### How Does the Same UI Work for Four Different Roles?

The HTML structure is identical across all portals — same CSS variables, same card system, same badge styles, same input standards. What differs is the data shown and the navigation items. `base.html` renders a sidebar from a `nav_items` list passed by Flask. Each route handler passes the correct nav items for its role. The role badge in the header changes. The dashboard template selects panels based on role. This approach means a single CSS file serves all roles, and design changes apply universally.

### Data Structure Justifications (v1 points remain valid)

- **Linked List** — parcels are dynamic and unbounded
- **Queue** — FIFO dispatch preserves booking order
- **Priority Queue** — Emergency/Medical bypass FIFO ordering
- **BST** — O(log n) tracking ID search
- **Stack** — LIFO timeline shows latest status first
- **Arrays for Customers/Agents** — bounded, known-small set; linear scan acceptable; no reallocation complexity needed

---

## Requirements

### Python Dependencies (`requirements.txt`)

```
flask
python-dotenv
razorpay
requests
```

### C Build Command

```bash
cd Backend
gcc main.c parcel.c dispatch.c tracking.c search.c analytics.c risk.c \
    notification.c storage.c hub.c payment.c fraud.c qr.c \
    auth.c customer.c agent.c \
    -o parcel.exe
```

### Run

```bash
# Set up environment
cp .env.example .env
# Edit .env with your Razorpay and Fast2SMS keys

# Run Flask
python app.py
```

### Sample Data Setup

```bash
# Add a test customer to customers.txt
# Format: customerID|fullName|email|phone|passwordHash|address1|address2|city|pincode|registeredDate|isActive
# Hash is generated by C simpleHash() — use the register endpoint instead

# Add a test agent to agents.txt
# Format: agentID|fullName|phone|passwordHash|assignedHub|vehicleType|isActive|totalDeliveries|joinDate

# admins.txt already has: admin|<hash>|admin and staff|<hash>|staff
```

---

## Acknowledgement

WeDeliver v2 is a college project by a first-year CS student demonstrating multi-role system design, C-based business logic, Flask web integration, and production-grade UX thinking without any database or framework dependency.

*WeDeliver v2 — From your doorstep to theirs. Tracked, secured, delivered.*
