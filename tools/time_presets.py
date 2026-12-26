"""How long a preset change takes, from this computer until the MOSTRO reports it back. Ends on the preset it started with (as stored).
python3 time_presets.py [amidi port, like hw:4,0,0]"""
import http.client, json, subprocess, sys, threading, time, statistics as st
H = ("192.168.7.2", 8080); seen = {}; now = [None]; cv = threading.Condition()
def follow():
    c = http.client.HTTPConnection(*H, timeout=20); c.request("GET", "/events"); r = c.getresponse()
    while True:
        l = r.readline()
        if l.startswith(b"data: {"):
            with cv: now[0] = json.loads(l[6:]); cv.notify_all()
threading.Thread(target=follow, daemon=True).start()
def wait(slot):
    with cv: return cv.wait_for(lambda: now[0] and (slot is None or now[0]["slot"] == slot), 3)
wait(None); start = now[0]["slot"]; web = http.client.HTTPConnection(*H, timeout=5)
def page(s): web.request("POST", "/preset", str(s), {"X-Mostro": "1"}); r = web.getresponse(); r.read(); assert r.status == 204
def midi(s): subprocess.run(["amidi", "-p", sys.argv[1], "-S", f"B0 00 {s // 100:02X} C0 {s % 100:02X}"], check=True)
for name, go in [("page", page)] + ([("MIDI", midi)] if len(sys.argv) > 1 else []):
    d = []
    for s in (5, 120, 311, 63, 160, 340, 12, 399, 0, 77, 150, 305, 30, 110, 355):
        t = time.monotonic(); go(s); assert wait(s), (name, s); d.append((time.monotonic() - t) * 1000); time.sleep(.12)
    print(f"{name}: {len(d)} changes, median {st.median(d):.0f} ms, slowest {max(d):.0f} ms, including the report back")
for i in range(60): page(i * 7 % 200)
page(start); print("60 changes in a row, then back:", bool(wait(start)), start)
