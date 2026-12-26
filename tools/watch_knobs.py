"""Print knob and button changes as the synth sees them, to find a CV jack that shares a knob or button input. python3 watch_knobs.py [minutes]"""
import json, sys, time, urllib.request
end = time.monotonic() + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 60); t0 = time.monotonic(); was = None
for line in urllib.request.urlopen("http://127.0.0.1:8080/events"):
    if time.monotonic() > end: break
    if not line.startswith(b"data:"): continue
    d = json.loads(line[5:]); now = (d["knob"], d["held"])
    if was is None: print("Ready", now, flush=True)
    elif now != was: print(f"{time.monotonic() - t0:7.2f}", *[f"knob{i}={b}" for i, (a, b) in enumerate(zip(was[0], now[0])) if a != b], f"held={now[1]:x}" if now[1] != was[1] else "", flush=True)
    was = now
