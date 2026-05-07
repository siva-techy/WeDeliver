# WeDeliver — Parcel Dispatch & Tracking System

> **Smart dispatch, safer delivery, complete tracking.**

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Market Analysis](#2-market-analysis)
3. [Product Vision](#3-product-vision)
4. [System Architecture](#4-system-architecture)
5. [Folder Structure](#5-folder-structure)
6. [C Module Design](#6-c-module-design)
7. [Data Structures Mapping](#7-data-structures-mapping)
8. [Auth and Role System](#8-auth-and-role-system)
9. [Core Features](#9-core-features)
10. [TXT File Schema Design](#10-txt-file-schema-design)
11. [Subprocess Command Design](#11-subprocess-command-design)
12. [Flask Route Design](#12-flask-route-design)
13. [Environment File](#13-environment-file)
14. [Frontend Pages](#14-frontend-pages)
15. [UI/UX Design](#15-uiux-design)
16. [Security and Validation](#16-security-and-validation)
17. [Loopholes and Solutions](#17-loopholes-and-solutions)
18. [Final System Flows](#18-final-system-flows)
19. [Implementation Roadmap](#19-implementation-roadmap)
20. [Viva Explanation Points](#20-viva-explanation-points)

---

## 1. Project Overview

**WeDeliver** is a realistic parcel dispatch and tracking system built as a first-year college project.

**Problem Statement:**
> A parcel service office wants to develop a system to manage their dispatch service. The parcel should be assigned a unique tracking number using which the status of the parcel can be tracked. The sender and receiver address and contact details have to be maintained in the system. Once the parcel has reached the destination office, the sender and receiver should be notified. It should be possible to fetch a location-wise and date-wise list of deliveries from the system. Even after completion of the delivery, the system should be able to fetch the relevant details using the tracking number.

**Technical Stack:**
- **Core Backend:** C (all business logic, data structure operations, file I/O)
- **Web Layer:** Flask (Python) — only acts as controller and web interface
- **Storage:** Plain `.txt` files (no database)
- **Frontend:** HTML, CSS, JavaScript
- **Payment Gateway:** Razorpay
- **SMS Gateway:** Fast2SMS
- **Secrets Management:** `.env` file

---

## 2. Market Analysis

### How Real Parcel/Courier Software Works

Modern courier platforms like FedEx, Delhivery, DTDC, and Blue Dart operate with the following capabilities:

- Real-time GPS-based tracking with live status push notifications
- Automated dispatch management with route optimization
- Multi-hub routing with intermediate transit centers
- Proof of Delivery (POD) with digital signatures and photo upload
- SMS/email/WhatsApp customer alerts at every status milestone
- Razorpay/Stripe/COD payment collection at booking or delivery
- QR code and barcode-based parcel identification
- Delivery analytics dashboards with heatmaps
- Fraud detection rules for suspicious bulk senders
- Failed delivery exception handling with reattempt scheduling
- Address validation against postal databases

### Typical Workflow in Real Systems

```
Booking → Payment → Tracking ID / QR Generation
       → Hub Routing Assignment
       → Dispatch Queue
       → In Transit (multi-hub)
       → Destination Office
       → Out for Delivery
       → Delivery Confirmation / Proof of Delivery
       → Archive (permanent record)
```

### Common Problems in This Domain

| Problem | Impact |
|---|---|
| Failed deliveries due to wrong/incomplete address | Increased cost, poor experience |
| Inaccurate or delayed tracking updates | Customer dissatisfaction |
| Manual dispatch delays | Slow processing |
| Poor hub queue visibility | Hub bottlenecks |
| Missing notifications to sender/receiver | No awareness of delivery |
| Fake/incorrect delivery status updates | Fraud risk |
| Lack of proof of delivery | Disputes |
| Difficulty retrieving old delivery records | Audit problems |
| Suspicious bulk sending activity | Revenue loss, legal risk |
| Weak hub queue management | Delayed parcels stuck at hub |

### Features Realistically Implementable in C + Flask + TXT

- Unique tracking ID generation
- Parcel booking with sender/receiver details
- Multi-hub routing and status tracking
- Dispatch queue management with priority
- Notification log and terminal SMS output
- Real SMS via Fast2SMS API
- Real payment via Razorpay
- QR tracking string generation
- Analytics: location-wise, date-wise, hub-wise reports
- Delivery heatmap via frontend visualization
- Fraud detection using file traversal and counters
- Risk scoring for address quality and delivery prediction
- Failed delivery handling with reattempt logic
- Completed delivery archive (permanent retrieval by tracking ID)

---

## 3. Product Vision

| Field | Detail |
|---|---|
| **Product Name** | WeDeliver |
| **Tagline** | Smart dispatch, safer delivery, complete tracking. |
| **Main Goal** | Design and implement a realistic parcel dispatch and tracking system using C as the core backend, Flask as the web layer, TXT files as storage, and HTML/CSS/JavaScript as frontend. |

### Target Users

**Admin:**
- Login required
- Full system access
- Manage parcels, dispatch, analytics, fraud alerts, payments

**Staff:**
- Login required
- Update parcel status
- View and process dispatch and hub queues
- Mark delivery as failed or delivered

**Customer / Public User:**
- No login required
- Track parcel using tracking ID or QR code
- View limited parcel details (no private data exposed)
- Pay during booking if public booking is allowed

---

## 4. System Architecture

### Core Architecture Flow

```
HTML / CSS / JS Frontend
        ↓
  Flask app.py
  (Web interface, session management, Razorpay, Fast2SMS)
        ↓
  subprocess.run()
  (calls C executable with arguments)
        ↓
  C executable: parcel.exe
  (command router — main.c)
        ↓
  C Modules
  (parcel.c, dispatch.c, tracking.c, search.c, analytics.c,
   risk.c, notification.c, storage.c, hub.c, payment.c, fraud.c, qr.c)
        ↓
  TXT Files
  (parcels.txt, timeline.txt, notifications.txt, etc.)
```

### Payment Flow

```
Frontend Booking Page
        ↓
Flask creates Razorpay order (using Razorpay key from .env)
        ↓
Customer completes payment on Razorpay checkout
        ↓
Flask verifies Razorpay payment signature
        ↓
Flask calls C via subprocess:
  parcel.exe payment-success <trackingID> <paymentID> <amount> <mode> <date> <time> <razorpayOrderID> <razorpayPaymentID>
        ↓
C updates payments.txt and parcel payment status in parcels.txt
```

### SMS Notification Flow

```
C generates notification message text
        ↓
C writes notification to notifications.txt
        ↓
C prints notification text to stdout
        ↓
Flask captures stdout from subprocess
        ↓
Flask prints SMS content in terminal (always)
        ↓
If FAST2SMS_API_KEY exists in .env and ENABLE_REAL_SMS=true:
  Flask sends real SMS through Fast2SMS API
```

### Layer Responsibilities

| Layer | Responsibility |
|---|---|
| **Flask (app.py)** | Web routing, session management, Razorpay order creation and verification, Fast2SMS API request, template rendering, subprocess calls |
| **C (parcel.exe)** | All core business logic, TXT file reading and writing, data structure operations, notification message generation, fraud detection, analytics computation |
| **TXT Files** | Persistent storage for parcels, timeline, notifications, dispatch queue, payments, fraud alerts, hubs, routes |
| **Frontend** | User interface, QR code display (via JavaScript), status visualization, analytics charts |
| **.env** | Secrets — Razorpay keys, Fast2SMS API key, Flask secret key, SMS toggle |

### Important Rules

- `app.py` must **never** directly read or write core TXT data files (`parcels.txt`, `timeline.txt`, `dispatch_queue.txt`, `failed_deliveries.txt`, `fraud_alerts.txt`, `payments.txt`).
- All core business logic must be handled in C.
- Flask calls C using `subprocess.run()` with `capture_output=True`, `text=True`.
- `shell=True` must **never** be used in subprocess calls.
- Subprocess arguments must always be passed as a fixed list format.
- Secrets must never be hardcoded in `app.py`, frontend files, or C files.

---

## 5. Folder Structure

```
ParcelService/
│
├── app.py                        # Main Flask application
├── .env                          # Environment secrets (never commit)
├── .gitignore                    # Includes .env
├── requirements.txt              # Python dependencies
│
├── Backend/
│   ├── parcel.h                  # All structures, constants, enums, function declarations
│   ├── main.c                    # Command router — receives argv, calls correct module
│   ├── parcel.c                  # Parcel creation, linked list, update, display
│   ├── dispatch.c                # Dispatch queue, hub queue, priority queue
│   ├── tracking.c                # Status updates, timeline stack
│   ├── search.c                  # BST-based tracking number search
│   ├── analytics.c               # Reports, counts, heatmap data
│   ├── risk.c                    # Risk scoring, address quality checker
│   ├── notification.c            # Notification message creation, notifications.txt
│   ├── storage.c                 # All TXT file read/write/update
│   ├── hub.c                     # Hub list, route assignment, hub movement
│   ├── payment.c                 # Charge calculation, payment record, payment status
│   ├── fraud.c                   # Suspicious sender detection, fraud_alerts.txt
│   ├── qr.c                      # QR tracking string/URL generation
│   └── parcel.exe                # Compiled C executable (output of gcc)
│
├── data/
│   ├── parcels.txt               # Core parcel records
│   ├── timeline.txt              # Status timeline per parcel
│   ├── notifications.txt         # Notification log
│   ├── failed_deliveries.txt     # Failed delivery records
│   ├── dispatch_queue.txt        # Dispatch and hub queue state
│   ├── admins.txt                # Admin and staff credentials
│   ├── hubs.txt                  # Hub definitions
│   ├── routes.txt                # Source-destination routes with intermediate hubs
│   ├── payments.txt              # Payment records
│   └── fraud_alerts.txt          # Fraud and suspicious activity alerts
│
├── templates/
│   ├── base.html                 # Common layout, navbar, footer
│   ├── index.html                # Home page, tracking input, hero
│   ├── login.html                # Admin/staff login
│   ├── admin_dashboard.html      # Admin overview cards and navigation
│   ├── add_parcel.html           # Parcel booking form
│   ├── payment.html              # Razorpay payment page
│   ├── payment_success.html      # Payment confirmation and QR
│   ├── track.html                # Parcel tracking result and timeline
│   ├── update_status.html        # Status update form
│   ├── dispatch.html             # Dispatch and hub queue management
│   ├── hubs.html                 # Hub list and route movement
│   ├── analytics.html            # Analytics dashboard
│   ├── heatmap.html              # Delivery heatmap visualization
│   └── error.html                # Error page
│
└── static/
    ├── style.css                 # Global styles
    └── script.js                 # Frontend logic, QR generation
```

---

## 6. C Module Design

### `parcel.h` — Common Header

Contains:
- All `struct` definitions (Parcel, Hub, Route, Payment, FraudAlert, Notification)
- Constants (max field lengths, max attempts, status strings)
- Enums for status, priority, parcel type, risk level
- Function declarations for all modules

### `main.c` — Command Router

- Entry point for `parcel.exe`
- Receives `argv[]` from Flask subprocess call
- Parses the command (first argument)
- Routes to the correct module function
- Prints structured result to stdout
- Returns non-zero exit code for errors
- Handles unrecognized commands with error output

### `parcel.c` — Parcel Management

- Creates a new parcel record with all fields
- Generates a unique numeric tracking ID
- Inserts parcel into a **linked list** in memory
- Loads all parcels from `parcels.txt` into linked list on start
- Updates parcel fields (status, hub, payment status, etc.)
- Displays parcel details
- Validates parcel input fields before saving
- Calls `storage.c` for all file operations

### `dispatch.c` — Dispatch and Hub Queue Management

- Manages a **queue** (FIFO) for parcels waiting for dispatch
- Manages a **priority queue** for urgent parcel ordering
- Priority order: Medical/Emergency (1) → Express (2) → Fragile (3) → Normal (4)
- Adds parcel to dispatch queue (`enqueueDispatch()`)
- Removes next parcel from queue (`dequeueDispatch()`)
- Peeks at next parcel (`peekNextParcel()`)
- Displays full dispatch queue (`displayDispatchQueue()`)
- Checks if queue is empty (`isQueueEmpty()`)
- Processes next parcel (`processNextParcel()`)
- Updates `dispatch_queue.txt` through `storage.c`
- Manages per-hub queues (e.g., Chennai Hub Queue, Madurai Hub Queue)

### `tracking.c` — Status and Timeline Management

- Manages status history using a **stack** (latest status on top)
- Pushes new status update onto stack (`pushStatus()`)
- Peeks at current status (`peekStatus()`)
- Dumps timeline to output for Flask
- Validates allowed status flow (no illegal status jumps)
- Prevents editing delivered parcels without admin override
- Stores each update in `timeline.txt` via `storage.c`

### `search.c` — Parcel Search

- Builds a **Binary Search Tree (BST)** in memory from tracking IDs
- Searches by tracking number (`bstSearch()`)
- Supports retrieval of completed/archived parcels too
- Returns full parcel details if found
- Returns error if tracking ID does not exist

### `analytics.c` — Analytics and Reports

Computes and outputs:
- Total parcel count
- Delivered count
- Failed count
- Pending count
- High-risk count
- Location-wise delivery count
- Date-wise delivery count
- Hub-wise load (busiest hub)
- Payment collected total
- Pending payment count
- Suspicious activity count
- Heatmap data (delivery density per location)

All data is computed by reading TXT files through `storage.c`.

### `risk.c` — Risk Scoring

Evaluates risk based on:
- Invalid or missing phone number
- Incomplete or too-short address
- Fragile parcel type
- High weight
- Remote or unusual destination
- Previous failed delivery attempts
- Payment pending status
- Suspicious sender flag from fraud.c

Output: `Low` / `Medium` / `High`

### `notification.c` — Notification System

- Creates notification messages for sender and receiver
- Writes messages to `notifications.txt`
- Prints SMS message text to stdout (Flask captures and prints to terminal)
- Does **not** call Fast2SMS directly — Flask handles the API call
- Triggered on: booking, payment, dispatch, reached destination, out for delivery, delivered, failed

### `storage.c` — TXT File Handler

- Reads all records from TXT files into memory
- Writes new records appending to TXT files
- Updates specific records safely using temp file backup
- Creates missing TXT files automatically if not found
- Handles corrupted or malformed lines without crashing
- Rewrites files safely (write to temp → rename)
- All other C modules call `storage.c` for file access

### `hub.c` — Hub and Route Management

- Loads hub list from `hubs.txt`
- Loads route definitions from `routes.txt`
- Assigns hub route to a parcel based on source and destination
- Updates current hub and next hub for a parcel
- Supports multi-hub routing (up to 3 intermediate hubs)
- Moves parcel to next hub in route (`moveToNextHub()`)
- Updates timeline via `tracking.c`

### `payment.c` — Payment Management

- Calculates delivery charge based on:
  - Base charge
  - Weight charge
  - Priority charge
  - Hub/distance charge
  - Fragile handling surcharge
- Stores payment record in `payments.txt`
- Updates parcel payment status after Razorpay success
- Generates payment receipt summary for stdout

### `fraud.c` — Fraud Detection

Detects:
- Same sender phone sending too many parcels in one day
- Same sender sending to many different receivers
- Repeated failed deliveries from same sender
- Invalid or fake-pattern phone numbers
- Too many high-risk parcels from same sender
- Same address used with different sender names

Output: `Low Suspicion` / `Medium Suspicion` / `High Suspicion`

Writes alerts to `fraud_alerts.txt`.

### `qr.c` — QR Code Module

- Generates a QR tracking string or full tracking URL for each parcel
- Format example: `https://wedeliver.local/track/<trackingID>`
- C stores this string in the parcel record
- Frontend JavaScript library (e.g., `qrcode.js`) generates the visual QR from this string

---

## 7. Data Structures Mapping

| Feature | Data Structure | C Module | Reason |
|---|---|---|---|
| Parcel records | Linked List | `parcel.c` | Parcel count is dynamic; linked list allows flexible insertion and traversal |
| Dispatch queue | Queue (FIFO) | `dispatch.c` | Dispatch follows first-in-first-out order |
| Hub queue | Queue (FIFO) | `dispatch.c` / `hub.c` | Parcels at each hub are processed in arrival order |
| Urgent parcel ordering | Priority Queue | `dispatch.c` | Medical/Express parcels must be dispatched before Normal ones |
| Tracking number search | BST | `search.c` | Binary Search Tree allows fast lookup by numeric tracking ID |
| Status history / timeline | Stack | `tracking.c` | Latest status must appear first (LIFO); stack naturally supports this |
| Analytics and heatmap | File traversal + arrays | `analytics.c` | All analytics are computed from file records using counters |
| Notifications | File handling | `notification.c` / `storage.c` | Sequential log of events; append-only |
| Fraud detection | File traversal + counters | `fraud.c` | Pattern matching across records requires full file scan |

### Viva Explanation Points for Data Structures

- **Linked List:** Parcel records are dynamic — new parcels are added over time. A linked list allows insertion without pre-allocating fixed memory.
- **Queue:** Dispatch and hub processing follow FIFO order — the first parcel received should be dispatched first.
- **Priority Queue:** Urgent or medical parcels should move before normal parcels regardless of arrival time.
- **BST:** Binary Search Tree allows fast tracking-number-based search in O(log n) average time, avoiding slow linear scan.
- **Stack:** Status history should show the most recent update first. A stack (LIFO) naturally returns the latest status on peek.

---

## 8. Auth and Role System

### Roles

| Role | Access |
|---|---|
| Admin | Full access — booking, status update, analytics, fraud alerts, payments, dispatch, hub management |
| Staff | Status update, dispatch queue, hub queue, mark delivered/failed |
| Customer | No login — track parcel using tracking ID or QR only |

### Admin Capabilities

- Login required (checked against `admins.txt`)
- Add new parcel
- Update parcel status
- View analytics dashboard
- Manage failed deliveries
- Process dispatch queue
- View fraud alerts
- View payment records
- Override delivered parcel status (admin-only)

### Staff Capabilities

- Login required
- Update parcel status
- View dispatch queue
- Process hub queue
- Mark delivery as delivered or failed

### Customer Capabilities

- No login required
- Track parcel using tracking ID
- Track via QR code
- View limited parcel details (tracking status, timeline, ETA, risk level — no private sender/receiver data)

### `admins.txt` Format

```
username|passwordHash|role
```

### Security Requirements

- Do not store plain text passwords — use a simple hash function in C for college-level security
- Flask sessions are allowed after C validates credentials via subprocess
- All admin and staff routes must check Flask session for login and role
- Public tracking page must not expose full sender or receiver personal details
- Validate every form input in both Flask and C
- Reject empty fields
- Validate phone numbers (must be 10 digits)
- Validate tracking ID (must be numeric)
- Prevent invalid status transitions
- Prevent modification of delivered parcels without admin override
- Sanitize all subprocess arguments
- Never use `shell=True` in subprocess calls
- Pass all arguments as a fixed Python list to subprocess
- Store all secrets in `.env`
- Never expose Razorpay secret or Fast2SMS API key to the frontend

---

## 9. Core Features

### A. Parcel Booking

Fields stored for every parcel:

| Field | Description |
|---|---|
| `trackingID` | Unique auto-generated numeric ID |
| `senderName` | Full name of sender |
| `senderAddress` | Complete sender address |
| `senderPhone` | 10-digit phone number |
| `receiverName` | Full name of receiver |
| `receiverAddress` | Complete receiver address |
| `receiverPhone` | 10-digit phone number |
| `sourceOffice` | Dispatch origin office |
| `destinationOffice` | Delivery target office |
| `currentHub` | Current location/hub of parcel |
| `nextHub` | Next hub in route |
| `parcelType` | Normal / Fragile / Medical / Document |
| `weight` | Weight in kg |
| `priority` | Emergency / Express / Fragile / Normal |
| `bookingDate` | Date of booking |
| `expectedDate` | Estimated delivery date |
| `deliveryDate` | Actual delivery date (filled on delivery) |
| `status` | Current status |
| `failedAttempts` | Count of failed delivery attempts |
| `riskScore` | Low / Medium / High |
| `paymentStatus` | Pending / Completed |
| `qrText` | QR tracking URL/string |

---

### B. Multi-Hub Parcel Routing

Supports routing through intermediate hubs:

```
Source Office → Regional Hub → Sorting Hub → Destination Hub → Destination Office
```

**Status Values (in order):**

```
Booked
Payment Pending
Payment Completed
Moved to Source Hub
Reached Regional Hub
Reached Sorting Hub
Reached Destination Hub
Reached Destination Office
Out for Delivery
Delivered
Failed Delivery
Returned to Sender
```

- Each hub movement is stored in `timeline.txt`
- Each update includes current hub/location, date, and time

---

### C. Estimated Delivery Time

Calculated at booking time based on:

- Source office and destination office
- Number of intermediate hubs in route
- Parcel priority (Express: 1–2 days, Normal: 3–5 days)
- Parcel type (Fragile adds handling buffer)
- Address risk score (High risk adds 1 extra day)
- Previous failed delivery risk

Result is stored as `expectedDate` in `parcels.txt`.

---

### D. QR Code Based Tracking

- Every parcel receives a tracking ID and a QR tracking URL at booking time
- QR URL format: `https://wedeliver.local/track/<trackingID>`
- C generates and stores the QR string in `parcels.txt`
- Frontend JavaScript library (e.g., `qrcode.js`) renders the visual QR from the stored string
- Scanning the QR opens the tracking page directly with the tracking ID pre-filled

---

### E. SMS Notification System

**Implementation:**

1. C generates notification message text
2. C writes message to `notifications.txt`
3. C prints notification to stdout
4. Flask captures stdout from subprocess
5. Flask prints the SMS in the terminal (always, for demo)
6. If `FAST2SMS_API_KEY` is present in `.env` and `ENABLE_REAL_SMS=true`, Flask sends real SMS via Fast2SMS API

**SMS Events:**

- Parcel booked
- Payment completed
- Parcel dispatched
- Parcel reached destination office
- Out for delivery
- Delivered
- Failed delivery

---

### F. Razorpay Payment Module

**Flow:**

1. C calculates delivery charge based on weight, priority, distance, and parcel type
2. Flask creates a Razorpay order using Razorpay Key ID and Key Secret from `.env`
3. Frontend shows Razorpay checkout UI
4. Customer completes payment
5. Flask verifies Razorpay payment signature server-side
6. Flask calls: `parcel.exe payment-success <trackingID> <paymentID> <amount> <mode> <date> <time> <razorpayOrderID> <razorpayPaymentID>`
7. C updates `payments.txt` and updates parcel payment status in `parcels.txt`

**Charge Calculation:**

| Component | Basis |
|---|---|
| Base charge | Fixed per booking |
| Weight charge | Per kg above threshold |
| Priority charge | Express/Emergency premium |
| Hub/distance charge | Number of intermediate hubs |
| Fragile handling charge | If parcel type is Fragile |

**Rule:** Dispatch should be blocked if payment is pending, unless admin manually overrides.

---

### G. Tracking

- Search by tracking ID (numeric input)
- Search via QR code scan (opens URL with tracking ID)
- Show current status with badge
- Show full timeline (latest status on top — stack order)
- Show current hub and next hub
- Show expected delivery date
- Show risk level badge
- Show payment status badge
- Tracking works even for delivered/archived parcels
- Public tracking does not expose full personal details of sender or receiver

---

### H. Status Update

**Allowed Status Flow:**

```
Booked
  → Payment Completed
  → Moved to Source Hub
  → Reached Regional Hub
  → Reached Sorting Hub
  → Reached Destination Hub
  → Reached Destination Office
  → Out for Delivery
  → Delivered
```

**Alternative Flows:**

```
Any active stage → Failed Delivery
Failed Delivery → Reattempt (up to max attempts)
Failed Delivery after max attempts → Returned to Sender
```

- Invalid status transitions are rejected by `tracking.c`
- Delivered parcels cannot be edited without admin override

---

### I. Notification on Destination Reached

When status becomes `Reached Destination Office`:

- C creates notification for sender and receiver
- C stores notification in `notifications.txt`
- C prints SMS text to stdout
- Flask prints SMS in terminal
- Flask optionally sends real SMS via Fast2SMS

---

### J. Location-wise and Date-wise Delivery List

Filters supported:

- Filter by location (destination office / city)
- Filter by date
- Filter by location + date combined
- Filter by current status
- Filter by current hub

All filters are computed in `analytics.c` reading from `parcels.txt`.

---

### K. Dispatch Queue and Hub Queue Management

**Priority Order:**

| Priority | Category |
|---|---|
| 1 | Medical / Emergency |
| 2 | Express |
| 3 | Fragile |
| 4 | Normal |

**Queue Operations in C:**

```c
enqueueDispatch(parcel)
dequeueDispatch()
peekNextParcel()
displayDispatchQueue()
isQueueEmpty()
processNextParcel()
```

**Per-Hub Queues:**

Each hub has its own queue (e.g., Chennai Hub Queue, Madurai Hub Queue, Trichy Sorting Hub Queue).

When a parcel reaches a hub:
1. Parcel is added to that hub's queue
2. Queue is processed (next parcel moves forward)
3. Parcel moves to next hub
4. Timeline is updated

---

### L. Failed Delivery Handling

- Records reason for failure
- Tracks attempt count
- Stores suggested action (reattempt / contact receiver / return to sender)
- After maximum failed attempts, parcel status moves to `Returned to Sender`
- Records stored in `failed_deliveries.txt`

---

### M. Risk Score

**Risk Conditions:**

| Condition | Weight |
|---|---|
| Invalid or missing phone number | High |
| Incomplete or too-short address | High |
| Fragile parcel type | Medium |
| High weight | Low |
| Remote or unusual destination | Medium |
| Previous failed delivery attempts | High |
| Payment still pending | Medium |
| Suspicious sender flag | High |

**Output:** `Low` / `Medium` / `High`

---

### N. Address Quality Checker

Validates address by checking:

- Minimum length (e.g., more than 15 characters)
- Pincode presence (6-digit number)
- Area/street/landmark keywords
- Phone number validity (10 digits, no fake patterns)

---

### O. Analytics Dashboard

Displays:

- Total parcels booked
- Delivered parcels count
- Pending parcels count
- Failed parcels count
- High-risk parcels count
- Most active destination city
- Busiest hub
- Date-wise delivery count chart
- Location-wise delivery count chart
- Payment collected total
- Pending payments count
- Suspicious activity alert count

---

### P. Delivery Heatmap

- `analytics.c` counts deliveries per destination location
- Frontend displays results as:
  - Top delivery areas
  - Most active hub
  - Highest failed-delivery area
  - Busiest route
  - Heatmap-style grid, cards, or bar chart using Chart.js or plain JS

---

### Q. Completed Delivery Archive

- Delivered parcels are never deleted from `parcels.txt`
- `search.c` (BST) can always retrieve old records by tracking ID
- All timeline history is permanently stored in `timeline.txt`

---

### R. Lost Parcel Detection

- If a parcel remains in the same status for too long (configurable threshold)
- `analytics.c` or `risk.c` flags the parcel as `Delayed / Stuck`
- Generates a recovery suggestion (e.g., contact hub, check failed delivery)

---

### S. Suspicious / Fraud Activity Detection

**Detection Rules:**

| Pattern | Suspicion Level |
|---|---|
| Same sender phone sends 10+ parcels in one day | High |
| Same sender sends to 5+ different receivers in one day | Medium |
| 3+ failed deliveries from same sender | High |
| Phone number matches invalid/fake pattern | High |
| 3+ high-risk parcels from same sender | Medium |
| Same address used with 3+ different sender names | Medium |

**Output:** `Low Suspicion` / `Medium Suspicion` / `High Suspicion`

Alerts stored in `fraud_alerts.txt`.

---

## 10. TXT File Schema Design

All fields separated by pipe (`|`). Each record on a new line.

### `parcels.txt`

```
trackingID|senderName|senderAddress|senderPhone|receiverName|receiverAddress|receiverPhone|sourceOffice|destinationOffice|currentHub|nextHub|parcelType|weight|priority|bookingDate|expectedDate|deliveryDate|status|failedAttempts|riskScore|paymentStatus|qrText
```

### `timeline.txt`

```
trackingID|status|locationOrHub|date|time
```

### `notifications.txt`

```
trackingID|senderPhone|receiverPhone|message|date|time|smsStatus
```

### `failed_deliveries.txt`

```
trackingID|reason|attemptNo|date|suggestedAction
```

### `dispatch_queue.txt`

```
trackingID|priority|currentHub|nextHub|queuedDate|queueStatus
```

### `admins.txt`

```
username|passwordHash|role
```

### `hubs.txt`

```
hubID|hubName|city|hubType
```

### `routes.txt`

```
routeID|sourceOffice|destinationOffice|hub1|hub2|hub3|estimatedDays
```

### `payments.txt`

```
paymentID|trackingID|amount|paymentMode|paymentStatus|date|time|razorpayOrderID|razorpayPaymentID
```

### `fraud_alerts.txt`

```
alertID|trackingID|senderPhone|reason|riskLevel|date|actionRequired
```

---

## 11. Subprocess Command Design

All commands are called by `app.py` using:

```python
result = subprocess.run(
    ["./Backend/parcel.exe", "command", "arg1", "arg2", ...],
    capture_output=True,
    text=True
)
```

**Never use `shell=True`.**

### Full Command List

| Command | Arguments | Description |
|---|---|---|
| `add` | All parcel fields | Add new parcel |
| `track` | `trackingID` | Fetch full parcel details and timeline |
| `update-status` | `trackingID status location date time` | Update parcel status |
| `dispatch-add` | `trackingID` | Add parcel to dispatch queue |
| `dispatch-list` | — | Display full dispatch queue |
| `dispatch-process` | — | Process next parcel in queue |
| `hub-route` | `trackingID` | Get route for parcel |
| `hub-queue` | `hubName` | Display queue at a specific hub |
| `move-next-hub` | `trackingID` | Move parcel to next hub in route |
| `filter-location` | `location` | Get parcels filtered by location |
| `filter-date` | `date` | Get parcels filtered by date |
| `filter-location-date` | `location date` | Get parcels filtered by both |
| `analytics` | — | Get full analytics data |
| `heatmap` | — | Get location-wise delivery density data |
| `risk` | `trackingID` | Compute and return risk score |
| `failed` | `trackingID reason date` | Record a failed delivery |
| `login` | `username password` | Validate admin/staff credentials |
| `notifications` | `trackingID` | Fetch notifications for a parcel |
| `payment-success` | `trackingID paymentID amount mode date time razorpayOrderID razorpayPaymentID` | Update payment after Razorpay success |
| `fraud-check` | `senderPhone` | Check sender for suspicious activity |
| `qr` | `trackingID` | Get QR tracking string for parcel |

### Subprocess Rules

- `app.py` sends arguments as a Python list
- C prints structured result to stdout
- Flask captures stdout with `result.stdout`
- C returns non-zero exit code (`return 1`) for errors
- Flask checks `result.returncode` before using output
- Never pass raw user input directly as subprocess arguments without validation

---

## 12. Flask Route Design

### Public Routes

| Method | Route | Description |
|---|---|---|
| GET | `/` | Home page with tracking input |
| POST | `/track` | Submit tracking ID |
| GET | `/track/<tracking_id>` | Parcel tracking result page |
| GET | `/qr/<tracking_id>` | QR tracking page |

### Auth Routes

| Method | Route | Description |
|---|---|---|
| GET | `/login` | Login form |
| POST | `/login` | Process login via subprocess |
| GET | `/logout` | Clear session and redirect |

### Booking and Payment Routes

| Method | Route | Description |
|---|---|---|
| GET | `/add-parcel` | Parcel booking form |
| POST | `/add-parcel` | Submit booking to C via subprocess |
| GET | `/payment/<tracking_id>` | Payment page for a parcel |
| POST | `/create-razorpay-order` | Create Razorpay order in Flask |
| POST | `/payment-success` | Verify Razorpay payment and call C |

### Admin / Staff Routes

| Method | Route | Description |
|---|---|---|
| GET | `/admin` | Admin dashboard |
| GET | `/update-status` | Status update form |
| POST | `/update-status` | Submit status update to C |
| GET | `/dispatch` | Dispatch queue view |
| POST | `/dispatch-add` | Add parcel to dispatch queue |
| POST | `/dispatch-process` | Process next parcel in queue |
| GET | `/hubs` | Hub list and route movement |
| POST | `/move-next-hub` | Move parcel to next hub |
| GET | `/analytics` | Analytics dashboard |
| GET | `/heatmap` | Heatmap visualization |
| GET | `/filters` | Filter form |
| POST | `/filter-location` | Filter by location |
| POST | `/filter-date` | Filter by date |
| POST | `/filter-location-date` | Filter by location + date |
| GET | `/fraud-alerts` | View fraud alerts |

### Error Route

| Method | Route | Description |
|---|---|---|
| GET | `/error` | Generic error display page |

### Flask Rules

- `app.py` must not directly read or write any core TXT file
- All core operations go through subprocess to `parcel.exe`
- Use `capture_output=True, text=True` in all subprocess calls
- Never use `shell=True`
- Razorpay and Fast2SMS keys come from `.env` via `python-dotenv`
- Use Flask `session` for auth state
- Protect admin and staff routes with session check decorator

---

## 13. Environment File

### `.env` Format

```
FLASK_SECRET_KEY=replace_with_your_secret_key
RAZORPAY_KEY_ID=replace_with_razorpay_key_id
RAZORPAY_KEY_SECRET=replace_with_razorpay_key_secret
FAST2SMS_API_KEY=replace_with_fast2sms_api_key
ENABLE_REAL_SMS=false
```

### Rules

| Rule | Detail |
|---|---|
| `ENABLE_REAL_SMS=false` | SMS is printed in terminal only; no real SMS sent |
| `ENABLE_REAL_SMS=true` | Real SMS is sent via Fast2SMS API if key is present |
| `.env` in `.gitignore` | Never commit `.env` to any repository |
| Razorpay secret | Used only in Flask server-side; never sent to frontend |
| Fast2SMS API key | Used only in Flask server-side; never exposed in frontend |

### Loading in `app.py`

```python
from dotenv import load_dotenv
import os

load_dotenv()

RAZORPAY_KEY_ID = os.getenv("RAZORPAY_KEY_ID")
RAZORPAY_KEY_SECRET = os.getenv("RAZORPAY_KEY_SECRET")
FAST2SMS_API_KEY = os.getenv("FAST2SMS_API_KEY")
ENABLE_REAL_SMS = os.getenv("ENABLE_REAL_SMS", "false").lower() == "true"
app.secret_key = os.getenv("FLASK_SECRET_KEY")
```

---

## 14. Frontend Pages

### `base.html`

- Common HTML layout (`<html>`, `<head>`, `<body>`)
- Navbar with links to home, tracking, login, admin
- Footer with product name and tagline
- Loads `style.css` and `script.js`
- All other templates extend this using Jinja2 `{% extends "base.html" %}`

### `index.html`

- Hero section with product name and tagline
- Tracking ID input box
- Track button
- Brief product feature overview

### `login.html`

- Username and password form
- Login button
- Error message on invalid credentials

### `admin_dashboard.html`

- Summary cards: Total, Pending, Delivered, Failed, High-Risk
- Payment collected and pending payment count
- Suspicious alert count badge
- Navigation buttons/links to all admin modules

### `add_parcel.html`

- Full parcel booking form (all sender and receiver fields)
- Source and destination office selector
- Parcel type, weight, priority inputs
- Estimated delivery date preview (auto-calculated from C output)
- Delivery charge preview
- Proceed to Payment button

### `payment.html`

- Parcel booking summary card
- Calculated delivery amount
- Razorpay checkout button
- Razorpay Key ID loaded from Flask (not from frontend JS directly)

### `payment_success.html`

- Payment confirmation message
- Tracking ID display
- QR code rendered by `qrcode.js` from the `qrText` field
- Download/print QR option

### `track.html`

- Tracking ID display
- Status badge (color-coded)
- Risk badge (Low/Medium/High)
- Payment status badge
- Current hub and next hub
- Expected delivery date
- Delivery date (if delivered)
- Timeline section (latest on top, using stack data from C)
- QR code display

### `update_status.html`

- Tracking ID input
- Status dropdown (allowed statuses only)
- Location/hub input
- Submit button

### `dispatch.html`

- Current dispatch queue table (tracking ID, priority, source, destination)
- Hub queue section per hub
- Process Next Parcel button
- Queue is empty message if empty

### `hubs.html`

- Hub list table
- Route movement section
- Tracking ID input to move to next hub
- Current hub queue display per hub

### `analytics.html`

- Summary stat cards
- Location-wise delivery bar chart (Chart.js)
- Date-wise delivery line chart (Chart.js)
- Payment report table

### `heatmap.html`

- Top delivery areas card grid
- Most active hub highlight
- Highest failed delivery area highlight
- Busiest route display
- Heatmap-style bar visualization

### `error.html`

- Clean error title and message
- Back to home button

---

## 15. UI/UX Design

### Design Language

- Management dashboard style
- Clean white cards on light background
- Status and risk badges for quick visual scanning
- Timeline section with vertical step-by-step layout
- QR code section clearly separated
- Hub route visualization (step arrow flow)
- Heatmap-style analytics with color-coded cards
- Consistent button styles across all pages
- Calm, professional, and modern look
- Responsive enough for desktop demo and basic mobile view

### Color Palette

| Token | Color | Hex |
|---|---|---|
| Primary | Dark Navy | `#0F172A` |
| Secondary | Blue | `#2563EB` |
| Accent | Amber | `#F59E0B` |
| Background | Light Gray | `#F8FAFC` |
| Card | White | `#FFFFFF` |
| Success | Green | `#16A34A` |
| Warning | Orange | `#EA580C` |
| Danger | Red | `#DC2626` |

### Status Badge Colors

| Status | Color |
|---|---|
| Booked | Blue |
| Payment Pending | Orange |
| Payment Completed | Green |
| Moved to Hub / In Transit | Amber / Blue-Purple |
| Reached Destination Office | Teal |
| Out for Delivery | Orange |
| Delivered | Green |
| Failed Delivery | Red |
| Returned to Sender | Dark Gray |

---

## 16. Security and Validation

### Input Validation Rules

| Field | Rule |
|---|---|
| Phone number | Must be exactly 10 digits |
| Tracking ID | Must be numeric |
| Sender/Receiver name | Must not be empty |
| Address | Must not be shorter than 15 characters |
| Weight | Must be a positive number |
| Status | Must be from the allowed status list |
| Payment amount | Must be verified server-side in Flask |

### Razorpay Security

- Razorpay payment signature must be verified in Flask using HMAC-SHA256
- Razorpay Key Secret must stay in `.env` and never be sent to the frontend
- Do not trust Razorpay success response from frontend without server-side verification

### Subprocess Security

- Always pass subprocess arguments as a Python list
- Never use `shell=True`
- Validate and sanitize all inputs before passing to subprocess
- Reject any input with special characters that could manipulate arguments

### Session and Auth Security

- Login required for all admin and staff routes
- Role checked in Flask session for each route
- Session timeout concept: set `PERMANENT_SESSION_LIFETIME` in Flask
- Logout clears session completely

### Data Security

- Public tracking page must not expose sender or receiver phone, address details
- Do not expose API keys in HTML, JS, or C source files
- Delivered parcels cannot be modified without admin session and override flag
- Error handling for missing TXT files: `storage.c` creates them if missing
- Backup before rewriting any TXT file using temp file strategy

---

## 17. Loopholes and Solutions

| Loophole | Risk | Solution |
|---|---|---|
| Duplicate tracking number | Two parcels with same ID | C generates ID using timestamp + counter, checks for collision before saving |
| Invalid tracking number | Tracking page crash | Validate numeric format before subprocess call |
| Wrong phone number | SMS sent to wrong person | Validate 10-digit format in C and Flask |
| Empty address | Incomplete record | Reject at form level and in C validation |
| Illegal status jump | Bypassing workflow | `tracking.c` validates against allowed transition table |
| Delivered parcel edited | Incorrect records | Block editing delivered status without admin override flag |
| Payment not done but parcel dispatched | Revenue loss | Check payment status before allowing dispatch; block if pending |
| Razorpay fake success response | Fraud payment | Flask verifies Razorpay signature server-side using HMAC |
| SMS API failure | No customer alert | Fall back to terminal print + notifications.txt log |
| Lost parcel stuck at hub | Customer dissatisfaction | `risk.c` or `analytics.c` flags parcel if status unchanged too long |
| Hub queue overload | Delays at busy hub | Priority queue ensures high-priority parcels move first |
| Failed delivery repeated | Resource waste | After max attempts, auto-transition to Returned to Sender |
| Suspicious sender activity | Fraud | `fraud.c` detects patterns and writes to `fraud_alerts.txt` |
| Missing TXT file | System crash | `storage.c` creates missing files automatically on startup |
| Corrupted TXT line | Data read failure | `storage.c` skips malformed lines without crashing |
| Unauthorized admin access | Security breach | Flask session checked on every admin route |
| Public user seeing private details | Privacy violation | Tracking page shows limited info only (status, ETA, hub) |
| Subprocess command injection | Shell exploitation | `shell=True` never used; all args passed as Python list |

---

## 18. Final System Flows

### A. Add Parcel + Payment Flow

```
1. User fills booking form on add_parcel.html
2. app.py validates inputs
3. app.py calls: parcel.exe add <all fields>
4. C (parcel.c) generates tracking ID, assigns route, calculates ETA and charge
5. C (risk.c) computes risk score
6. C (fraud.c) checks sender for suspicious patterns
7. C (storage.c) writes new record to parcels.txt
8. C (notification.c) logs booking notification to notifications.txt
9. C prints tracking ID, charge, ETA to stdout
10. Flask renders payment.html with tracking ID and amount
11. Customer clicks Razorpay checkout
12. Flask creates Razorpay order using Razorpay API
13. Customer completes payment
14. Razorpay returns payment ID to Flask callback
15. Flask verifies Razorpay payment signature
16. Flask calls: parcel.exe payment-success <trackingID> <paymentID> ...
17. C (payment.c) writes to payments.txt
18. C (parcel.c) updates paymentStatus in parcels.txt
19. C (notification.c) logs payment notification
20. Flask renders payment_success.html with tracking ID and QR
```

### B. Track Parcel Flow

```
1. User enters tracking ID on index.html or scans QR
2. app.py calls: parcel.exe track <trackingID>
3. C (search.c) uses BST to find tracking ID
4. C (storage.c) reads full parcel record from parcels.txt
5. C (tracking.c) reads timeline entries from timeline.txt (stack order)
6. C prints parcel details + timeline to stdout
7. Flask captures stdout
8. Flask renders track.html with all parcel info, timeline, hub, ETA, badges
```

### C. Update Status Flow

```
1. Admin/Staff submits status update form on update_status.html
2. app.py validates tracking ID and status value
3. app.py calls: parcel.exe update-status <trackingID> <status> <location> <date> <time>
4. C (main.c) routes to tracking.c
5. C (parcel.c) validates status transition is allowed
6. C (tracking.c) pushes new status onto timeline stack
7. C (hub.c) updates currentHub in parcel record
8. C (storage.c) appends to timeline.txt and updates parcels.txt
9. If status is "Reached Destination Office":
   - C (notification.c) creates sender and receiver notifications
   - C writes to notifications.txt
   - C prints SMS text to stdout
10. Flask captures stdout
11. Flask prints SMS in terminal
12. If ENABLE_REAL_SMS=true and FAST2SMS_API_KEY present:
    - Flask sends real SMS via Fast2SMS API
13. Flask renders confirmation or redirects
```

### D. Dispatch and Hub Queue Flow

```
1. Admin triggers dispatch for a parcel
2. app.py calls: parcel.exe dispatch-add <trackingID>
3. C (dispatch.c) adds parcel to dispatch queue with priority
4. C (storage.c) updates dispatch_queue.txt
5. Admin clicks Process Next Parcel
6. app.py calls: parcel.exe dispatch-process
7. C (dispatch.c) dequeues next parcel by priority
8. C (hub.c) determines next hub from route
9. C (tracking.c) updates status to "Moved to Source Hub"
10. C (storage.c) updates parcels.txt and timeline.txt
11. When parcel arrives at a hub:
    - C (hub.c) adds to that hub's queue
    - Processes hub queue
    - Moves to next hub in route
    - Updates timeline
```

### E. Analytics and Heatmap Flow

```
1. Admin opens analytics.html
2. app.py calls: parcel.exe analytics
3. C (analytics.c) reads all records from parcels.txt
4. C computes all counts, totals, and reports
5. C prints structured output to stdout
6. Flask captures and parses stdout
7. Flask renders analytics.html with Chart.js visualizations
8. For heatmap:
   - app.py calls: parcel.exe heatmap
   - C (analytics.c) counts deliveries per destination location
   - C prints location-count pairs to stdout
   - Flask renders heatmap.html with bar chart or grid visualization
```

### F. Fraud Detection Flow

```
1. New parcel is added or status updated
2. app.py calls: parcel.exe fraud-check <senderPhone>
3. C (fraud.c) scans parcels.txt and fraud_alerts.txt
4. C checks all detection patterns for this sender
5. If suspicious pattern found:
   - C writes alert to fraud_alerts.txt
   - C prints suspicion level and reason to stdout
6. Flask captures output
7. Admin fraud alerts page shows all active alerts
```

---

## 19. Implementation Roadmap

### Phase 1 — Core Foundation

- Create folder structure
- Write `parcel.h` with all structs, enums, constants
- Set up `app.py` with basic Flask routes
- Create `base.html` layout
- Implement `parcel.c` (parcel creation, linked list, basic display)
- Implement `storage.c` (read/write `parcels.txt`)
- Implement add parcel form and tracking result page
- Compile and test `parcel.exe add` and `parcel.exe track`

### Phase 2 — Status and Notifications

- Implement `tracking.c` (status stack, timeline)
- Implement `notification.c` (notification log, terminal SMS print)
- Add status update form and route
- Test `update-status` command and timeline display
- Test SMS print in terminal

### Phase 3 — Dispatch, Hub, and Filters

- Implement `dispatch.c` (queue, priority queue)
- Implement `hub.c` (hub list, route assignment, movement)
- Add `hubs.txt` and `routes.txt` with sample data
- Implement failed delivery handling (`failed_deliveries.txt`)
- Implement location and date filter commands
- Build dispatch.html and hubs.html pages

### Phase 4 — Payment and QR

- Implement `payment.c` (charge calculation, payments.txt)
- Integrate Razorpay: order creation and signature verification in Flask
- Implement `qr.c` (QR tracking string)
- Build payment.html and payment_success.html
- Add QR code display using JavaScript library
- Test full booking → payment → parcel confirmed flow

### Phase 5 — Analytics, Search, and Risk

- Implement `search.c` (BST build and search)
- Implement `analytics.c` (all stats and heatmap data)
- Implement `risk.c` (risk score, address quality checker)
- Implement `fraud.c` (fraud detection, fraud_alerts.txt)
- Build analytics.html and heatmap.html pages

### Phase 6 — Auth, SMS, Security, and Polish

- Implement `login` command in C and Flask auth session
- Implement role-based route protection in Flask
- Enable Fast2SMS real SMS using `.env` toggle
- Complete all input validation (phone, address, tracking ID, status)
- Final UI polish (badges, colors, timeline layout, responsive cards)
- Full end-to-end testing of all flows
- Viva preparation

---

## 20. Viva Explanation Points

### Why C for Backend?

- C is a systems-level language with direct memory management
- All business logic is encapsulated in the C executable
- Flask only acts as a web interface; it does not touch the data layer directly
- This enforces clean separation of concerns

### Why TXT Files Instead of a Database?

- Simulates real file-based systems used in simple logistics tools
- Avoids DBMS setup complexity for a college-level project
- C handles all file I/O directly, making file handling a learning exercise
- `storage.c` manages safety (temp file backup, missing file creation)

### Why Subprocess?

- Flask (Python) calls the compiled C program via `subprocess.run()`
- C processes the command, reads/writes TXT files, and prints result to stdout
- Flask captures stdout and uses it to render HTML templates
- This models a real microservice architecture where the web layer delegates to the processing layer

### Data Structure Justifications

- **Linked List** in `parcel.c`: Parcel records are dynamic and unbounded; linked list handles variable-length data naturally
- **Queue** in `dispatch.c`: Dispatch follows FIFO — first parcel added should be dispatched first
- **Priority Queue** in `dispatch.c`: Emergency and Express parcels must override FIFO ordering
- **BST** in `search.c`: Binary Search Tree provides O(log n) average search by tracking ID
- **Stack** in `tracking.c`: Status history shows latest event first; LIFO matches this requirement

### Security Justifications

- `shell=True` is never used to prevent shell injection
- Razorpay signature is verified server-side to prevent fake payment success
- Secrets are stored in `.env` and never hardcoded
- Role-based session prevents unauthorized access
- Public tracking page hides private sender/receiver data

### Payment Flow Justification

- Flask creates the Razorpay order (not C) because API calls require HTTP and Python's `requests` library
- After payment, Flask passes the result to C via subprocess so C can update `payments.txt` correctly
- This maintains the rule: Python does not directly write core data files

### SMS Flow Justification

- C generates the notification message content because the message depends on business logic
- C writes to `notifications.txt` as a persistent log
- Flask sends the actual Fast2SMS API request because it requires HTTP
- Terminal print always happens for demo without real API key

---

## Requirements

### Python Dependencies (`requirements.txt`)

```
flask
python-dotenv
razorpay
requests
```

### C Build

```bash
cd Backend
gcc main.c parcel.c dispatch.c tracking.c search.c analytics.c risk.c notification.c storage.c hub.c payment.c fraud.c qr.c -o parcel.exe
```

### Run

```bash
# Set up .env first
cp .env.example .env
# Edit .env with your keys

# Run Flask
python app.py
```

---

*WeDeliver — Built as a first-year college project demonstrating C + Flask + TXT-based system design with real payment and SMS integration.*
