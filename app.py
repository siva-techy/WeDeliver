"""
app.py — Flask web layer for WeDeliver Parcel Dispatch & Tracking System.
Acts as controller only — all business logic delegated to C via subprocess.
"""

import os
import subprocess
import hashlib
import hmac
from datetime import datetime
from functools import wraps
from flask import (Flask, render_template, request, redirect,
                   url_for, session, flash, jsonify)
from dotenv import load_dotenv

load_dotenv()

app = Flask(__name__)
app.secret_key = os.getenv("FLASK_SECRET_KEY", "dev-secret-key")

# Path to C executable
PARCEL_EXE = os.path.join("Backend", "parcel.exe")

# Razorpay keys
RZP_KEY_ID = os.getenv("RAZORPAY_KEY_ID", "")
RZP_KEY_SECRET = os.getenv("RAZORPAY_KEY_SECRET", "")

# Fast2SMS
FAST2SMS_API = os.getenv("FAST2SMS_API_KEY", "")
SMS_ENABLED = os.getenv("SMS_ENABLED", "false").lower() == "true"


# ─────────────────────── Helpers ───────────────────────

def run_c(command, *args):
    """Call parcel.exe with given command and arguments.
    Returns (success: bool, stdout: str, stderr: str)"""
    cmd = [PARCEL_EXE, command] + [str(a) for a in args]
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=10)
        return result.returncode == 0, result.stdout.strip(), result.stderr.strip()
    except FileNotFoundError:
        return False, "", "ERROR|parcel.exe not found. Please compile the C backend."
    except subprocess.TimeoutExpired:
        return False, "", "ERROR|Command timed out"


def parse_kv(stdout_text):
    """Parse key=value lines from C stdout into a dict."""
    data = {}
    for line in stdout_text.split("\n"):
        line = line.strip()
        if "=" in line and not line.startswith("PARCEL|") and not line.startswith("DISPATCH|") and not line.startswith("HUB|") and not line.startswith("SMS|"):
            key, _, val = line.partition("=")
            data[key.strip()] = val.strip()
    return data


def parse_parcel_line(line):
    """Parse a pipe-delimited parcel line into a dict."""
    fields = line.split("|")
    if len(fields) < 22:
        return None
    keys = [
        "trackingID", "senderName", "senderAddress", "senderPhone",
        "receiverName", "receiverAddress", "receiverPhone",
        "sourceOffice", "destinationOffice", "currentHub", "nextHub",
        "parcelType", "weight", "priority",
        "bookingDate", "expectedDate", "deliveryDate",
        "status", "failedAttempts", "riskScore",
        "paymentStatus", "qrText",
        "bookingType", "customerID", "assignedAgentID"
    ]
    return dict(zip(keys, fields))


def parse_timeline(stdout_text):
    """Extract timeline entries from C stdout."""
    entries = []
    in_timeline = False
    for line in stdout_text.split("\n"):
        line = line.strip()
        if line == "TIMELINE":
            in_timeline = True
            continue
        if line == "TIMELINE_END":
            break
        if in_timeline and "|" in line:
            parts = line.split("|")
            if len(parts) >= 5:
                entries.append({
                    "trackingID": parts[0],
                    "status": parts[1],
                    "location": parts[2],
                    "date": parts[3],
                    "time": parts[4]
                })
    return entries


def parse_sms_lines(stdout_text):
    """Extract SMS notification lines from C stdout."""
    sms_list = []
    for line in stdout_text.split("\n"):
        if line.startswith("SMS|"):
            parts = line.split("|", 2)
            if len(parts) >= 3:
                sms_list.append({"phone": parts[1], "message": parts[2]})
    return sms_list


def print_sms_to_terminal(stdout_text):
    """Print any SMS notifications from C output to terminal."""
    sms_list = parse_sms_lines(stdout_text)
    for sms in sms_list:
        try:
            print(f"\n[SMS] To {sms['phone']}: {sms['message']}")
        except UnicodeEncodeError:
            print(f"\n[SMS] To {sms['phone']}: {sms['message'].encode('ascii', 'replace').decode()}")
    # If real SMS enabled, send via Fast2SMS
    if SMS_ENABLED and FAST2SMS_API:
        send_fast2sms(sms_list)


# ─────────────────────── v2 Auth Decorators ───────────────────────

def login_required(role=None):
    """Legacy decorator — staff/admin routes."""
    def decorator(f):
        @wraps(f)
        def decorated_function(*args, **kwargs):
            if session.get('role') not in ('staff', 'admin'):
                flash("Please login to access this page.", "warning")
                return redirect(url_for("login"))
            if role and session.get("role") != role:
                if role == "admin" and session.get("role") == "staff":
                    flash("Admin access required.", "danger")
                    return redirect(url_for("admin_dashboard"))
            return f(*args, **kwargs)
        return decorated_function
    return decorator


def customer_required(f):
    """Decorator for customer-only routes."""
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') != 'customer':
            flash("Please login as customer.", "warning")
            return redirect(url_for('customer_login'))
        return f(*args, **kwargs)
    return decorated


def agent_required(f):
    """Decorator for agent-only routes."""
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') != 'agent':
            flash("Please login as delivery agent.", "warning")
            return redirect(url_for('agent_login'))
        return f(*args, **kwargs)
    return decorated


def staff_required(f):
    """Decorator for staff+admin routes."""
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') not in ('staff', 'admin'):
            flash("Staff login required.", "warning")
            return redirect(url_for('login'))
        return f(*args, **kwargs)
    return decorated


def admin_required(f):
    """Decorator for admin-only routes."""
    @wraps(f)
    def decorated(*args, **kwargs):
        if session.get('role') != 'admin':
            flash("Admin access required.", "danger")
            return redirect(url_for('login'))
        return f(*args, **kwargs)
    return decorated


# ─────────────────────── Public Routes ───────────────────────

@app.route("/")
def index():
    return render_template("index.html")


@app.route("/track", methods=["POST"])
def track_post():
    tracking_id = request.form.get("tracking_id", "").strip()
    if not tracking_id or not tracking_id.isdigit():
        flash("Please enter a valid numeric tracking ID.", "danger")
        return redirect(url_for("index"))
    return redirect(url_for("track_result", tracking_id=tracking_id))


@app.route("/track/<tracking_id>")
def track_result(tracking_id):
    if not tracking_id.isdigit():
        flash("Invalid tracking ID format.", "danger")
        return redirect(url_for("index"))

    ok, stdout, stderr = run_c("track", tracking_id)
    if not ok:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Parcel not found."
        return render_template("error.html", error=error_msg)

    lines = stdout.split("\n")
    parcel = None
    for line in lines:
        if line.strip() and line != "SUCCESS" and not line.startswith("TIMELINE") and not line.startswith("SMS|"):
            p = parse_parcel_line(line.strip())
            if p:
                parcel = p
                break

    timeline = parse_timeline(stdout)

    if not parcel:
        return render_template("error.html", error="Could not parse parcel data.")

    # For public tracking: hide sensitive details
    is_public = "username" not in session
    return render_template("track.html", parcel=parcel, timeline=timeline, is_public=is_public)


# ─────────────────────── Staff/Admin Auth Routes ───────────────────────

@app.route("/login", methods=["GET", "POST"])
def login():
    if request.method == "POST":
        username = request.form.get("username", "").strip()
        password = request.form.get("password", "").strip()

        if not username or not password:
            flash("Please enter both username and password.", "danger")
            return render_template("login.html")

        ok, stdout, stderr = run_c("staff-login", username, password)
        if ok:
            kv = parse_kv(stdout)
            session["username"] = username
            session["role"] = kv.get("ROLE", "staff")
            session["staff_name"] = kv.get("NAME", username)
            flash(f"Welcome, {session['username']}!", "success")
            return redirect(url_for("admin_dashboard"))
        else:
            flash("Invalid username or password.", "danger")
            return render_template("login.html")

    return render_template("login.html")


@app.route("/logout")
def logout():
    session.clear()
    flash("Logged out successfully.", "success")
    return redirect(url_for("index"))


# ─────────────────────── Customer Auth Routes ───────────────────────

@app.route("/customer/login", methods=["GET", "POST"])
def customer_login():
    if request.method == "POST":
        email = request.form.get("email", "").strip()
        password = request.form.get("password", "").strip()

        if not email or not password:
            flash("Please enter both email and password.", "danger")
            return render_template("customer_login.html")

        ok, stdout, stderr = run_c("customer-login", email, password)
        if ok:
            kv = parse_kv(stdout)
            session.clear()
            session["customer_id"] = kv.get("CUSTOMER_ID", "")
            session["customer_name"] = kv.get("NAME", "")
            session["role"] = "customer"
            flash(f"Welcome, {session['customer_name']}!", "success")
            return redirect(url_for("customer_dashboard"))
        else:
            flash("Invalid email or password.", "danger")
            return render_template("customer_login.html")

    return render_template("customer_login.html")


@app.route("/customer/register", methods=["GET", "POST"])
def customer_register():
    if request.method == "POST":
        full_name = request.form.get("fullName", "").strip()
        email = request.form.get("email", "").strip()
        phone = request.form.get("phone", "").strip()
        password = request.form.get("password", "").strip()
        address1 = request.form.get("address1", "").strip()
        address2 = request.form.get("address2", "").strip() or "NA"
        city = request.form.get("city", "").strip()
        pincode = request.form.get("pincode", "").strip()

        if not all([full_name, email, phone, password, address1, city, pincode]):
            flash("All required fields must be filled.", "danger")
            return render_template("customer_register.html")

        ok, stdout, stderr = run_c("customer-register",
                                    full_name, email, phone, password,
                                    address1, address2, city, pincode)
        if ok:
            flash("Account created! Please login.", "success")
            return redirect(url_for("customer_login"))
        else:
            error_msg = stderr.replace("ERROR|", "") if stderr else "Registration failed."
            flash(error_msg, "danger")
            return render_template("customer_register.html")

    return render_template("customer_register.html")


@app.route("/customer/logout")
def customer_logout():
    session.clear()
    flash("Logged out successfully.", "success")
    return redirect(url_for("index"))


# ─────────────────────── Agent Auth Routes ───────────────────────

@app.route("/agent/login", methods=["GET", "POST"])
def agent_login():
    if request.method == "POST":
        phone = request.form.get("phone", "").strip()
        password = request.form.get("password", "").strip()

        if not phone or not password:
            flash("Please enter both phone number and password.", "danger")
            return render_template("agent_login.html")

        ok, stdout, stderr = run_c("agent-login", phone, password)
        if ok:
            kv = parse_kv(stdout)
            session.clear()
            session["agent_id"] = kv.get("AGENT_ID", "")
            session["agent_name"] = kv.get("NAME", "")
            session["role"] = "agent"
            flash(f"Welcome, {session['agent_name']}!", "success")
            return redirect(url_for("agent_dashboard"))
        else:
            flash("Invalid phone number or password.", "danger")
            return render_template("agent_login.html")

    return render_template("agent_login.html")


@app.route("/agent/logout")
def agent_logout():
    session.clear()
    flash("Logged out successfully.", "success")
    return redirect(url_for("index"))


# ─────────────────────── Customer Portal ───────────────────────

@app.route("/customer/dashboard")
@customer_required
def customer_dashboard():
    customer_id = session.get('customer_id', '')
    customer_name = session.get('customer_name', '')

    # Get customer orders
    orders = []
    ok, stdout, stderr = run_c("customer-orders", customer_id)
    if ok:
        for line in stdout.strip().split("\n"):
            if line.startswith("PARCEL|"):
                parcel_data = line[7:]  # Remove "PARCEL|" prefix
                p = parse_parcel_line(parcel_data)
                if p:
                    orders.append(p)

    # Get customer pickups
    pickups = []
    ok2, stdout2, stderr2 = run_c("customer-pickups", customer_id)
    if ok2:
        for line in stdout2.strip().split("\n"):
            if line.startswith("PICKUP|"):
                parts = line[7:].split("|")
                if len(parts) >= 9:
                    pickups.append({
                        'pickupID': parts[0],
                        'trackingID': parts[1],
                        'address': parts[2],
                        'city': parts[3],
                        'scheduledDate': parts[4],
                        'slot': parts[5],
                        'status': parts[6],
                        'agent': parts[7],
                        'otp': parts[8],
                    })

    return render_template("customer_dashboard.html",
                           customer_name=customer_name,
                           orders=orders, pickups=pickups)


@app.route("/customer/book-pickup", methods=["GET", "POST"])
@customer_required
def customer_book_pickup():
    if request.method == "POST":
        customer_id = session.get('customer_id', '')
        fields = [
            customer_id,
            request.form.get("senderName", "").strip(),
            request.form.get("senderPhone", "").strip(),
            request.form.get("pickupAddress", "").strip(),
            request.form.get("city", "").strip(),
            request.form.get("pincode", "").strip(),
            request.form.get("receiverName", "").strip(),
            request.form.get("receiverAddress", "").strip(),
            request.form.get("receiverPhone", "").strip(),
            request.form.get("destinationOffice", "").strip(),
            request.form.get("parcelType", "").strip(),
            request.form.get("weight", "").strip(),
            request.form.get("priority", "").strip(),
            request.form.get("preferredSlot", "").strip(),
            request.form.get("scheduledDate", "").strip(),
        ]

        if any(f == "" for f in fields):
            flash("All fields are required.", "danger")
            return render_template("customer_book_pickup.html")

        ok, stdout, stderr = run_c("customer-book-pickup", *fields)
        if ok:
            kv = parse_kv(stdout)
            # Process SMS lines
            sms_list = []
            for line in stdout.strip().split("\n"):
                if line.startswith("SMS|"):
                    parts = line.split("|", 2)
                    if len(parts) == 3:
                        sms_list.append({"phone": parts[1], "message": parts[2]})
            if sms_list:
                send_fast2sms(sms_list)

            return render_template("customer_pickup_confirmed.html",
                                   tracking_id=kv.get("TRACKING_ID", ""),
                                   pickup_id=kv.get("PICKUP_ID", ""),
                                   otp=kv.get("OTP", ""),
                                   expected_date=kv.get("EXPECTED_DATE", ""))
        else:
            error_msg = stderr.replace("ERROR|", "") if stderr else "Booking failed."
            flash(error_msg, "danger")
            return render_template("customer_book_pickup.html")

    return render_template("customer_book_pickup.html")


# ─────────────────────── Agent Portal ───────────────────────

@app.route("/agent/dashboard")
@agent_required
def agent_dashboard():
    agent_id = session.get('agent_id', '')
    agent_name = session.get('agent_name', '')

    # Get agent pickups
    pickups = []
    ok, stdout, stderr = run_c("agent-pickups", agent_id)
    if ok:
        for line in stdout.strip().split("\n"):
            if line.startswith("PICKUP|"):
                parts = line[7:].split("|")
                if len(parts) >= 7:
                    pickups.append({
                        'pickupID': parts[0],
                        'trackingID': parts[1],
                        'address': parts[2],
                        'city': parts[3],
                        'scheduledDate': parts[4],
                        'slot': parts[5],
                        'status': parts[6],
                    })

    # Get agent deliveries
    deliveries = []
    ok2, stdout2, stderr2 = run_c("agent-deliveries", agent_id)
    if ok2:
        for line in stdout2.strip().split("\n"):
            if line.startswith("DELIVERY|"):
                parts = line[9:].split("|")
                if len(parts) >= 6:
                    deliveries.append({
                        'assignmentID': parts[0],
                        'trackingID': parts[1],
                        'receiverName': parts[2],
                        'receiverAddress': parts[3],
                        'receiverPhone': parts[4],
                        'status': parts[5],
                    })

    # Get total delivered count from agent profile
    total_delivered = 0
    # Parse from list-agents for this agent
    ok3, stdout3, _ = run_c("list-agents")
    if ok3:
        for line in stdout3.strip().split("\n"):
            if line.startswith("AGENT|") and agent_id in line:
                parts = line[6:].split("|")
                if len(parts) >= 7:
                    total_delivered = int(parts[6]) if parts[6].isdigit() else 0

    return render_template("agent_dashboard.html",
                           agent_name=agent_name, agent_id=agent_id,
                           pickups=pickups, deliveries=deliveries,
                           total_delivered=total_delivered)


@app.route("/agent/confirm-pickup/<pickup_id>", methods=["GET", "POST"])
@agent_required
def agent_confirm_pickup(pickup_id):
    agent_id = session.get('agent_id', '')

    if request.method == "POST":
        otp = request.form.get("otp", "").strip()
        if not otp:
            flash("Please enter the OTP.", "danger")
            return redirect(url_for("agent_confirm_pickup", pickup_id=pickup_id))

        ok, stdout, stderr = run_c("confirm-pickup-otp", pickup_id, agent_id, otp)
        if ok:
            # Process SMS
            sms_list = []
            for line in stdout.strip().split("\n"):
                if line.startswith("SMS|"):
                    parts = line.split("|", 2)
                    if len(parts) == 3:
                        sms_list.append({"phone": parts[1], "message": parts[2]})
            if sms_list:
                send_fast2sms(sms_list)

            flash("Pickup confirmed! Parcel collected successfully.", "success")
            return redirect(url_for("agent_dashboard"))
        else:
            error_msg = stderr.replace("ERROR|", "") if stderr else "OTP verification failed."
            flash(error_msg, "danger")
            return redirect(url_for("agent_confirm_pickup", pickup_id=pickup_id))

    # GET — load pickup details for the confirmation form
    pickup_data = None
    ok, stdout, stderr = run_c("agent-pickups", agent_id)
    if ok:
        for line in stdout.strip().split("\n"):
            if line.startswith("PICKUP|") and pickup_id in line:
                parts = line[7:].split("|")
                if len(parts) >= 7:
                    pickup_data = {
                        'pickupID': parts[0],
                        'trackingID': parts[1],
                        'pickupAddress': parts[2],
                        'city': parts[3],
                        'scheduledDate': parts[4],
                        'preferredSlot': parts[5],
                        'pickupStatus': parts[6],
                    }

    if not pickup_data:
        flash("Pickup not found or not assigned to you.", "danger")
        return redirect(url_for("agent_dashboard"))

    return render_template("agent_confirm_pickup.html", pickup=pickup_data)


@app.route("/agent/hub-handoff", methods=["POST"])
@agent_required
def agent_hub_handoff():
    agent_id = session.get('agent_id', '')
    tracking_id = request.form.get("trackingID", "").strip()
    hub_name = request.form.get("hubName", "").strip()

    if not tracking_id or not hub_name:
        flash("Tracking ID and hub name are required.", "danger")
        return redirect(url_for("agent_dashboard"))

    ok, stdout, stderr = run_c("agent-hub-handoff", tracking_id, agent_id, hub_name)
    if ok:
        # Process SMS
        sms_list = []
        for line in stdout.strip().split("\n"):
            if line.startswith("SMS|"):
                parts = line.split("|", 2)
                if len(parts) == 3:
                    sms_list.append({"phone": parts[1], "message": parts[2]})
        if sms_list:
            send_fast2sms(sms_list)
        flash(f"Parcel {tracking_id} handed off to {hub_name}.", "success")
    else:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Hub handoff failed."
        flash(error_msg, "danger")

    return redirect(url_for("agent_dashboard"))


@app.route("/agent/delivered/<tracking_id>", methods=["POST"])
@agent_required
def agent_mark_delivered(tracking_id):
    agent_id = session.get('agent_id', '')
    ok, stdout, stderr = run_c("agent-delivered", tracking_id, agent_id)
    if ok:
        sms_list = []
        for line in stdout.strip().split("\n"):
            if line.startswith("SMS|"):
                parts = line.split("|", 2)
                if len(parts) == 3:
                    sms_list.append({"phone": parts[1], "message": parts[2]})
        if sms_list:
            send_fast2sms(sms_list)
        flash(f"Parcel {tracking_id} marked as delivered!", "success")
    else:
        flash("Failed to mark delivery.", "danger")
    return redirect(url_for("agent_dashboard"))


@app.route("/agent/failed/<tracking_id>", methods=["POST"])
@agent_required
def agent_mark_failed(tracking_id):
    agent_id = session.get('agent_id', '')
    reason = request.form.get("reason", "Customer not available")
    ok, stdout, stderr = run_c("agent-failed", tracking_id, agent_id, reason)
    if ok:
        kv = parse_kv(stdout)
        flash(f"Delivery failed. Attempt #{kv.get('ATTEMPTS', '?')}. Action: {kv.get('ACTION', 'N/A')}", "warning")
    else:
        flash("Failed to record failed delivery.", "danger")
    return redirect(url_for("agent_dashboard"))


# ─────────────────────── Staff: Pickup Management ───────────────────────

@app.route("/staff/pickups")
@login_required()
def staff_pickups():
    # List pending pickups
    pickups = []
    ok, stdout, stderr = run_c("list-pickups")
    if ok:
        for line in stdout.strip().split("\n"):
            if line.startswith("PICKUP|"):
                parts = line[7:].split("|")
                if len(parts) >= 8:
                    pickups.append({
                        'pickupID': parts[0],
                        'trackingID': parts[1],
                        'customerID': parts[2],
                        'address': parts[3],
                        'city': parts[4],
                        'scheduledDate': parts[5],
                        'status': parts[6],
                        'agent': parts[7],
                    })

    # List agents for assignment dropdown
    agents = []
    ok2, stdout2, _ = run_c("list-agents")
    if ok2:
        for line in stdout2.strip().split("\n"):
            if line.startswith("AGENT|"):
                parts = line[6:].split("|")
                if len(parts) >= 3:
                    agents.append({
                        'agentID': parts[0],
                        'name': parts[1],
                        'phone': parts[2],
                    })

    return render_template("staff_pickups.html", pickups=pickups, agents=agents)


@app.route("/staff/assign-agent", methods=["POST"])
@login_required()
def staff_assign_agent():
    pickup_id = request.form.get("pickupID", "").strip()
    agent_id = request.form.get("agentID", "").strip()

    if not pickup_id or not agent_id:
        flash("Pickup ID and Agent ID are required.", "danger")
        return redirect(url_for("staff_pickups"))

    ok, stdout, stderr = run_c("assign-agent", pickup_id, agent_id)
    if ok:
        flash(f"Agent {agent_id} assigned to pickup {pickup_id}.", "success")
    else:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Assignment failed."
        flash(error_msg, "danger")

    return redirect(url_for("staff_pickups"))


# ─────────────────────── Admin Dashboard ───────────────────────

@app.route("/admin")
@login_required()
def admin_dashboard():
    ok, stdout, stderr = run_c("dashboard")
    stats = parse_kv(stdout) if ok else {}

    # Agent performance
    agents = []
    ok2, stdout2, _ = run_c("list-agents")
    if ok2:
        for line in stdout2.strip().split("\n"):
            if line.startswith("AGENT|"):
                parts = line[6:].split("|")
                if len(parts) >= 7:
                    agents.append({
                        'agentID': parts[0], 'name': parts[1],
                        'phone': parts[2], 'hub': parts[3],
                        'vehicle': parts[4], 'active': parts[5],
                        'deliveries': parts[6],
                    })

    # Pending pickups count
    pending_pickups = 0
    ok3, stdout3, _ = run_c("list-pickups")
    if ok3:
        kv3 = parse_kv(stdout3)
        pending_pickups = int(kv3.get("COUNT", "0"))

    # Fraud count
    fraud_count = 0
    ok4, stdout4, _ = run_c("fraud-alerts")
    if ok4:
        fraud_count = stdout4.count("ALERT|")

    return render_template("admin_dashboard.html", stats=stats,
                           agents=agents, pending_pickups=pending_pickups,
                           fraud_count=fraud_count)


# ─────────────────────── Parcel Booking ───────────────────────

@app.route("/add-parcel", methods=["GET", "POST"])
@login_required()
def add_parcel():
    if request.method == "POST":
        fields = [
            request.form.get("senderName", "").strip(),
            request.form.get("senderAddress", "").strip(),
            request.form.get("senderPhone", "").strip(),
            request.form.get("receiverName", "").strip(),
            request.form.get("receiverAddress", "").strip(),
            request.form.get("receiverPhone", "").strip(),
            request.form.get("sourceOffice", "").strip(),
            request.form.get("destinationOffice", "").strip(),
            request.form.get("parcelType", "").strip(),
            request.form.get("weight", "").strip(),
            request.form.get("priority", "").strip(),
        ]

        # Validate required fields
        if any(f == "" for f in fields):
            flash("All fields are required.", "danger")
            return render_template("add_parcel.html")

        # Validate phone numbers
        if not fields[2].isdigit() or len(fields[2]) != 10:
            flash("Sender phone must be exactly 10 digits.", "danger")
            return render_template("add_parcel.html")
        if not fields[5].isdigit() or len(fields[5]) != 10:
            flash("Receiver phone must be exactly 10 digits.", "danger")
            return render_template("add_parcel.html")

        ok, stdout, stderr = run_c("add", *fields)
        if ok:
            kv = parse_kv(stdout)
            print_sms_to_terminal(stdout)
            tracking_id = kv.get("TRACKING_ID", "")
            flash(f"Parcel booked! Tracking ID: {tracking_id}", "success")
            return redirect(url_for("track_result", tracking_id=tracking_id))
        else:
            error_msg = stderr.replace("ERROR|", "") if stderr else "Failed to book parcel."
            flash(error_msg, "danger")
            return render_template("add_parcel.html")

    # Load routes for office dropdowns
    ok, stdout, stderr = run_c("hub-list")
    hubs = []
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("HUB|"):
                parts = line.split("|")
                if len(parts) >= 4:
                    hubs.append({"id": parts[1], "name": parts[2], "city": parts[3], "type": parts[4] if len(parts) > 4 else ""})

    # Build office list from routes
    offices = set()
    ok2, stdout2, _ = run_c("hub-list")  # We'll derive offices from hub cities
    route_count = 0
    r_ok, r_stdout, _ = run_c("filter-location", "Office")  # just to get route offices
    # Hardcode known offices from routes.txt for now
    offices = ["Chennai Office", "Madurai Office", "Coimbatore Office",
               "Trichy Office", "Salem Office", "Bangalore Office"]

    return render_template("add_parcel.html", hubs=hubs, offices=offices)


# ─────────────────────── Status Update ───────────────────────

@app.route("/update-status", methods=["GET", "POST"])
@login_required()
def update_status():
    if request.method == "POST":
        tracking_id = request.form.get("tracking_id", "").strip()
        new_status = request.form.get("status", "").strip()
        location = request.form.get("location", "").strip()

        if not tracking_id or not tracking_id.isdigit():
            flash("Valid tracking ID is required.", "danger")
            return render_template("update_status.html")
        if not new_status:
            flash("Status is required.", "danger")
            return render_template("update_status.html")

        from datetime import datetime
        now = datetime.now()
        date_str = now.strftime("%Y-%m-%d")
        time_str = now.strftime("%H:%M:%S")

        if not location:
            location = "N/A"

        ok, stdout, stderr = run_c("update-status", tracking_id, new_status, location, date_str, time_str)
        if ok:
            print_sms_to_terminal(stdout)
            flash(f"Status updated to: {new_status}", "success")
            return redirect(url_for("track_result", tracking_id=tracking_id))
        else:
            error_msg = stderr.replace("ERROR|", "") if stderr else "Failed to update status."
            flash(error_msg, "danger")

    statuses = [
        "Payment Completed", "Moved to Source Hub",
        "Reached Regional Hub", "Reached Sorting Hub",
        "Reached Destination Hub", "Reached Destination Office",
        "Out for Delivery", "Delivered", "Failed Delivery",
        "Returned to Sender"
    ]
    return render_template("update_status.html", statuses=statuses)


# ─────────────────────── Dispatch ───────────────────────

@app.route("/dispatch")
@login_required()
def dispatch():
    ok, stdout, stderr = run_c("dispatch-list")
    kv = parse_kv(stdout) if ok else {}
    queue_items = []
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("DISPATCH|"):
                parts = line.split("|")
                if len(parts) >= 7:
                    queue_items.append({
                        "trackingID": parts[1],
                        "priority": parts[2],
                        "currentHub": parts[3],
                        "nextHub": parts[4],
                        "queuedDate": parts[5],
                        "status": parts[6]
                    })
    return render_template("dispatch.html", queue=queue_items, count=kv.get("COUNT", "0"))


@app.route("/dispatch-add", methods=["POST"])
@login_required()
def dispatch_add():
    tracking_id = request.form.get("tracking_id", "").strip()
    if not tracking_id or not tracking_id.isdigit():
        flash("Valid tracking ID is required.", "danger")
        return redirect(url_for("dispatch"))

    ok, stdout, stderr = run_c("dispatch-add", tracking_id)
    if ok:
        print_sms_to_terminal(stdout)
        flash(f"Parcel {tracking_id} added to dispatch queue.", "success")
    else:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Failed to add to dispatch."
        flash(error_msg, "danger")
    return redirect(url_for("dispatch"))


@app.route("/dispatch-process", methods=["POST"])
@login_required()
def dispatch_process():
    ok, stdout, stderr = run_c("dispatch-process")
    if ok:
        kv = parse_kv(stdout)
        print_sms_to_terminal(stdout)
        flash(f"Processed parcel {kv.get('PROCESSED', '')} — Status: {kv.get('STATUS', '')}", "success")
    else:
        error_msg = stderr.replace("ERROR|", "") if stderr else "No parcels to process."
        flash(error_msg, "danger")
    return redirect(url_for("dispatch"))


# ─────────────────────── Hubs ───────────────────────

@app.route("/hubs")
@login_required()
def hubs():
    ok, stdout, stderr = run_c("hub-list")
    hub_list = []
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("HUB|"):
                parts = line.split("|")
                if len(parts) >= 5:
                    hub_list.append({
                        "hubID": parts[1],
                        "hubName": parts[2],
                        "city": parts[3],
                        "hubType": parts[4]
                    })
    return render_template("hubs.html", hubs=hub_list)


@app.route("/move-next-hub", methods=["POST"])
@login_required()
def move_next_hub():
    tracking_id = request.form.get("tracking_id", "").strip()
    if not tracking_id or not tracking_id.isdigit():
        flash("Valid tracking ID is required.", "danger")
        return redirect(url_for("hubs"))

    ok, stdout, stderr = run_c("move-next-hub", tracking_id)
    if ok:
        kv = parse_kv(stdout)
        print_sms_to_terminal(stdout)
        flash(f"Parcel {tracking_id} moved to {kv.get('MOVED_TO', '')} — {kv.get('STATUS', '')}", "success")
    else:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Failed to move parcel."
        flash(error_msg, "danger")
    return redirect(url_for("hubs"))


# ─────────────────────── Filters ───────────────────────

@app.route("/filters")
@login_required()
def filters():
    return render_template("filters.html", results=None)


@app.route("/filter-location", methods=["POST"])
@login_required()
def filter_location():
    location = request.form.get("location", "").strip()
    if not location:
        flash("Location is required.", "danger")
        return redirect(url_for("filters"))

    ok, stdout, stderr = run_c("filter-location", location)
    results = []
    kv = parse_kv(stdout) if ok else {}
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("PARCEL|"):
                p = parse_parcel_line(line[7:])  # Remove "PARCEL|" prefix
                if p:
                    results.append(p)
    return render_template("filters.html", results=results, count=kv.get("COUNT", "0"),
                           filter_type="Location", filter_value=location)


@app.route("/filter-date", methods=["POST"])
@login_required()
def filter_date():
    date = request.form.get("date", "").strip()
    if not date:
        flash("Date is required.", "danger")
        return redirect(url_for("filters"))

    ok, stdout, stderr = run_c("filter-date", date)
    results = []
    kv = parse_kv(stdout) if ok else {}
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("PARCEL|"):
                p = parse_parcel_line(line[7:])
                if p:
                    results.append(p)
    return render_template("filters.html", results=results, count=kv.get("COUNT", "0"),
                           filter_type="Date", filter_value=date)


@app.route("/filter-location-date", methods=["POST"])
@login_required()
def filter_location_date():
    location = request.form.get("location", "").strip()
    date = request.form.get("date", "").strip()
    if not location or not date:
        flash("Both location and date are required.", "danger")
        return redirect(url_for("filters"))

    ok, stdout, stderr = run_c("filter-location-date", location, date)
    results = []
    kv = parse_kv(stdout) if ok else {}
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("PARCEL|"):
                p = parse_parcel_line(line[7:])
                if p:
                    results.append(p)
    return render_template("filters.html", results=results, count=kv.get("COUNT", "0"),
                           filter_type="Location + Date", filter_value=f"{location}, {date}")


# ─────────────────────── Failed Delivery ───────────────────────

@app.route("/record-failed", methods=["POST"])
@login_required()
def record_failed():
    tracking_id = request.form.get("tracking_id", "").strip()
    reason = request.form.get("reason", "").strip()

    if not tracking_id or not reason:
        flash("Tracking ID and reason are required.", "danger")
        return redirect(url_for("dispatch"))

    from datetime import datetime
    date_str = datetime.now().strftime("%Y-%m-%d")

    ok, stdout, stderr = run_c("failed", tracking_id, reason, date_str)
    if ok:
        kv = parse_kv(stdout)
        print_sms_to_terminal(stdout)
        flash(f"Failed delivery recorded. {kv.get('ACTION', '')}", "warning")
    else:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Failed to record."
        flash(error_msg, "danger")
    return redirect(url_for("track_result", tracking_id=tracking_id))


# ─────────────────────── Payment (Phase 4) ───────────────────────

@app.route("/payment/<tracking_id>")
@login_required()
def payment(tracking_id):
    ok, stdout, stderr = run_c("calculate-charge", tracking_id)
    if not ok:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Could not calculate charge."
        flash(error_msg, "danger")
        return redirect(url_for("track_result", tracking_id=tracking_id))
    kv = parse_kv(stdout)
    return render_template("payment.html", kv=kv, tracking_id=tracking_id,
                           rzp_key=RZP_KEY_ID)


@app.route("/create-razorpay-order", methods=["POST"])
@login_required()
def create_razorpay_order():
    """Create Razorpay order — if keys not set, simulate payment."""
    tracking_id = request.form.get("tracking_id", "").strip()
    amount = request.form.get("amount", "0")

    if RZP_KEY_ID and RZP_KEY_SECRET:
        try:
            import razorpay
            client = razorpay.Client(auth=(RZP_KEY_ID, RZP_KEY_SECRET))
            order_data = {
                "amount": int(float(amount) * 100),  # paise
                "currency": "INR",
                "receipt": f"WD_{tracking_id}",
                "notes": {"tracking_id": tracking_id}
            }
            order = client.order.create(data=order_data)
            return jsonify({"success": True, "order_id": order["id"],
                            "amount": order["amount"], "key": RZP_KEY_ID})
        except Exception as e:
            return jsonify({"success": False, "error": str(e)})
    else:
        # Simulate payment (no Razorpay keys)
        sim_order_id = f"sim_order_{tracking_id}"
        return jsonify({"success": True, "order_id": sim_order_id,
                        "amount": int(float(amount) * 100), "key": "simulated",
                        "simulated": True})


@app.route("/payment-success", methods=["POST"])
@login_required()
def payment_success():
    tracking_id = request.form.get("tracking_id", "").strip()
    razorpay_order_id = request.form.get("razorpay_order_id", "sim")
    razorpay_payment_id = request.form.get("razorpay_payment_id", "sim")
    razorpay_signature = request.form.get("razorpay_signature", "")
    amount = request.form.get("amount", "0")

    # Verify signature if using real Razorpay
    if RZP_KEY_SECRET and razorpay_signature:
        msg = f"{razorpay_order_id}|{razorpay_payment_id}"
        expected = hmac.new(RZP_KEY_SECRET.encode(), msg.encode(), hashlib.sha256).hexdigest()
        if expected != razorpay_signature:
            flash("Payment verification failed.", "danger")
            return redirect(url_for("payment", tracking_id=tracking_id))

    now = datetime.now()
    payment_id = f"PAY_{tracking_id}_{now.strftime('%H%M%S')}"

    ok, stdout, stderr = run_c("payment-success", tracking_id, payment_id,
                                amount, "Razorpay",
                                now.strftime("%Y-%m-%d"), now.strftime("%H:%M:%S"),
                                razorpay_order_id, razorpay_payment_id)
    if ok:
        print_sms_to_terminal(stdout)
        flash(f"Payment of Rs. {amount} received! Status updated.", "success")
        return redirect(url_for("payment_success_page", tracking_id=tracking_id))
    else:
        error_msg = stderr.replace("ERROR|", "") if stderr else "Payment recording failed."
        flash(error_msg, "danger")
        return redirect(url_for("payment", tracking_id=tracking_id))


@app.route("/payment-success/<tracking_id>")
@login_required()
def payment_success_page(tracking_id):
    ok, stdout, stderr = run_c("track", tracking_id)
    parcel = None
    if ok:
        for line in stdout.split("\n"):
            if line.strip() and line != "SUCCESS" and not line.startswith("TIMELINE") and not line.startswith("SMS|"):
                p = parse_parcel_line(line.strip())
                if p:
                    parcel = p
                    break
    return render_template("payment_success.html", parcel=parcel, tracking_id=tracking_id)


# ─────────────────────── QR Code (Phase 4) ───────────────────────

@app.route("/qr/<tracking_id>")
def qr_page(tracking_id):
    ok, stdout, stderr = run_c("qr", tracking_id)
    kv = parse_kv(stdout) if ok else {}
    qr_text = kv.get("QR_TEXT", f"https://wedeliver.local/track/{tracking_id}")
    return render_template("qr.html", tracking_id=tracking_id, qr_text=qr_text)


# ─────────────────────── Analytics (Phase 5) ───────────────────────

@app.route("/analytics")
@login_required(role="admin")
def analytics():
    ok, stdout, stderr = run_c("analytics")
    kv = parse_kv(stdout) if ok else {}

    loc_data, date_data, hub_data = [], [], []
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("LOC|"):
                parts = line.split("|")
                if len(parts) >= 3:
                    loc_data.append({"label": parts[1], "count": int(parts[2])})
            elif line.startswith("DATE|"):
                parts = line.split("|")
                if len(parts) >= 3:
                    date_data.append({"label": parts[1], "count": int(parts[2])})
            elif line.startswith("HUBLOAD|"):
                parts = line.split("|")
                if len(parts) >= 3:
                    hub_data.append({"label": parts[1], "count": int(parts[2])})

    return render_template("analytics.html", stats=kv,
                           loc_data=loc_data, date_data=date_data, hub_data=hub_data)


@app.route("/heatmap")
@login_required(role="admin")
def heatmap():
    ok, stdout, stderr = run_c("heatmap")
    kv = parse_kv(stdout) if ok else {}
    heat_data = []
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("HEAT|"):
                parts = line.split("|")
                if len(parts) >= 5:
                    heat_data.append({
                        "location": parts[1],
                        "total": int(parts[2]),
                        "delivered": int(parts[3]),
                        "failed": int(parts[4])
                    })
    return render_template("heatmap.html", heat_data=heat_data)


# ─────────────────────── Risk & Fraud (Phase 5) ───────────────────────

@app.route("/risk/<tracking_id>")
@login_required()
def risk_score(tracking_id):
    ok, stdout, stderr = run_c("risk", tracking_id)
    kv = parse_kv(stdout) if ok else {}
    return render_template("risk.html", kv=kv, tracking_id=tracking_id)


@app.route("/fraud-check", methods=["POST"])
@login_required(role="admin")
def fraud_check():
    phone = request.form.get("phone", "").strip()
    if not phone or not phone.isdigit() or len(phone) != 10:
        flash("Valid 10-digit phone number required.", "danger")
        return redirect(url_for("fraud_alerts"))

    ok, stdout, stderr = run_c("fraud-check", phone)
    kv = parse_kv(stdout) if ok else {}
    return render_template("fraud_result.html", kv=kv, phone=phone)


@app.route("/fraud-alerts")
@login_required(role="admin")
def fraud_alerts():
    ok, stdout, stderr = run_c("fraud-alerts")
    kv = parse_kv(stdout) if ok else {}
    alerts = []
    if ok:
        for line in stdout.split("\n"):
            if line.startswith("ALERT|"):
                parts = line[6:].split("|")
                if len(parts) >= 7:
                    alerts.append({
                        "alertID": parts[0], "trackingID": parts[1],
                        "phone": parts[2], "reason": parts[3],
                        "level": parts[4], "date": parts[5],
                        "action": parts[6]
                    })
    return render_template("fraud_alerts.html", alerts=alerts, count=kv.get("COUNT", "0"))


# ─────────────────────── Fast2SMS (Phase 6) ───────────────────────

def send_fast2sms(sms_list):
    """Send SMS via Fast2SMS API if enabled."""
    import requests as req
    for sms in sms_list:
        try:
            payload = {
                "route": "q",
                "message": sms["message"],
                "language": "english",
                "flash": 0,
                "numbers": sms["phone"]
            }
            headers = {
                "authorization": FAST2SMS_API,
                "Content-Type": "application/x-www-form-urlencoded"
            }
            resp = req.post("https://www.fast2sms.com/dev/bulkV2",
                           data=payload, headers=headers, timeout=5)
            if resp.status_code == 200:
                print(f"[Fast2SMS] Sent to {sms['phone']}")
            else:
                print(f"[Fast2SMS] Failed for {sms['phone']}: {resp.text}")
        except Exception as e:
            print(f"[Fast2SMS] Error: {e}")


# ─────────────────────── Error ───────────────────────

@app.route("/error")
def error_page():
    return render_template("error.html", error="An unexpected error occurred.")


@app.errorhandler(404)
def not_found(e):
    return render_template("error.html", error="Page not found."), 404


# ─────────────────────── Run ───────────────────────

if __name__ == "__main__":
    app.run(debug=True, port=5000)
