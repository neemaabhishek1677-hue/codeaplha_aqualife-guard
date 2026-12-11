from datetime import datetime, timedelta
from flask import Flask, request, jsonify, render_template
app = Flask(__name__)
CRIT = 3.0
WARN = 5.0
BACK = 6.0
HOT = 32.0
STALE = 15
data = {
    "temp": None, "light": None, "water": None, "ph": None,
    "do": None, "forecast": None,
    "aerator": False, "alarm": False,
    "status": "NO DATA", "source": "none", "updated": None,
    "history": [], "events": [],
}
sim = {"temp": 27.0, "light": 70.0, "water": 80.0, "ph": 7.2}
def sat(t):
    return 14.652 - 0.41022 * t + 0.0071991 * t ** 2 - 0.000077774 * t ** 3
def est_do(t, l, p, hr):
    s = sat(t)
    lf = lf = 0.42 + 0.58 * max(0.0, min(1.0, l / 100.0))
    pf = 1.0 if p >= 7.0 else max(0.75, 1.0 - (7.0 - p) * 0.8)
    nf = 0.90 if 0 <= hr < 6 else 1.0
    v = s * lf * pf * nf
    return round(max(0.0, min(14.0, v)), 2)
def dawn(now_do, hr):
    left = (4 - hr) % 24
    if left == 0:
        left = 24
    if left > 12:
        return round(max(0.0, now_do - 1.2), 2)
    return round(max(0.0, now_do - 0.30 * left), 2)
def pick (t, l, p, hr):
    d = est_do (t, l, p, hr)
    if d < WARN or t >= HOT :
        on = True
    elif d > BACK and t < HOT:
        on = False
    else:
        on = data["aerator"]
    alarm = d < CRIT
    if d < CRIT:
        st = "CRITICAL"
    elif d < WARN:
        st = "WARNING"
    else:
        st = "SAFE"
    return d, on, alarm, st
def note(txt):
    data["events"].insert(0, {"time": datetime.now().strftime("%H:%M:%S"), "text": txt})
    del data["events"][40:]
def update(t, l, w, p, src):
    now = datetime.now()
    d, on, alarm, st = pick(t, l, p, now.hour)
    was = data["status"]
    data["temp"] = round(t, 2)
    data["light"] = round(l, 1)
    data["water"] = round(w, 1)
    data["ph"] = round(p, 2)
    data["do"] = d
    data["forecast"] = dawn(d, now.hour)
    data["aerator"] = on
    data["alarm"] = alarm
    data["status"] = st
    data["source"] = src
    data["updated"] = now.strftime("%H:%M:%S")
    data["history"].append({"t": now.strftime("%H:%M:%S"), "do": d})
    del data["history"][:-240]
    if st != was:
        if st == "SAFE":
            note("back to safe, DO %.1f mg/l" % d)
        else:
            note("%s, DO %.1f mg/l, pump %s" % (st.lower(), d, "on" if on else "off"))
    if on != data.get("_was", False):
            note("pump switched %s" % ("on" if on else "off"))
    data["_was"] = on
    return d, on, alarm, st
def alive():
    if not data["updated"]:
        return False
    try:
        last = datetime.strptime(data["updated"], "%H:%M:%S")
    except ValueError:
        return False
    last = datetime.now().replace(hour=last.hour, minute=last.minute,
                                  second=last.second, microsecond=0)
    if last > datetime.now():
        last -= timedelta(days=1)
    return (datetime.now() - last).total_seconds() < STALE
@app.route("/api/reading", methods=["POST"])
def reading():
    j = request.get_json(force=True, silent=True) or {}
    t = float(j.get("temp", 27))
    l = float(j.get("light", 0))
    w = float(j.get("water", 0))
    p = float(j.get("ph", 7.0))
    d, on, alarm, st = update(t, l, w, p, "esp32")
    return jsonify({"do": d, "aerator": on, "alarm": alarm, "status": st})
@app.route("/api/simulate", methods=["POST"])
def simulate():
    j = request.get_json(force=True, silent=True) or {}
    for k in ("temp", "light", "water", "ph"):
        if k in j:
            sim[k] = float(j[k])
    if not alive():
        update(sim["temp"], sim["light"], sim["water"], sim["ph"], "simulated")
    return jsonify({"ok": True, "sim": sim})
@app.route("/api/state")
def state():
    if alive():
        data["source"] = "esp32"
    else:
        update(sim["temp"], sim["light"], sim["water"], sim["ph"], "simulated")
    return jsonify({
        "temp": data["temp"], "light": data["light"], "water": data["water"],
        "ph": data["ph"], "do": data["do"], "forecast": data["forecast"],
        "aerator": data["aerator"], "alarm": data["alarm"],
        "status": data["status"], "source": data["source"],
        "updated": data["updated"],
        "history": data["history"][-120:],
        "events": data["events"][:20],
        "thresholds": {"critical": CRIT, "warn": WARN, "recover": BACK, "temp": HOT},
        "sim": sim,
    })
@app.route("/")
def home():
    return render_template("index.html")
if __name__ == "__main__":
    print("server up")
    print("laptop: http://localhost:5000")
    print("phone : http://<laptop-ip>:5000")
    app.run(host="0.0.0.0", port=5000, debug=False)