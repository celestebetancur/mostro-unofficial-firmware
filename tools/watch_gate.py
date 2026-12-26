"""Fast look for a gate: polls every free header pin at once in each chip, and averages the CV inputs to show tiny ripples.
python3 watch_gate.py [seconds]"""
import fcntl, os, struct, sys, time
PINS = {0: {8: "P8_35", 22: "P8_19", 23: "P8_13", 26: "P8_14", 27: "P8_17"}, 1: {29: "P8_26"}, 2: {1: "P8_18"}, 3: {18: "P9_42", 20: "P9_41"}}
def request(chip, lines):
    pad = lambda v: list(v) + [0] * (64 - len(v))
    b = bytearray(struct.pack("64II64B32sIi", *pad(lines), 1, *pad([]), b"watch_gate", len(lines), 0)); fd = os.open(f"/dev/gpiochip{chip}", os.O_RDWR)
    try: fcntl.ioctl(fd, 0xC16CB403, b)
    finally: os.close(fd)
    return struct.unpack_from("i", b, 360)[0]
H = [(request(c, list(p)), list(p.values())) for c, p in PINS.items()]; sec = float(sys.argv[1]) if len(sys.argv) > 1 else 20
fds = [os.open(f"/sys/bus/iio/devices/iio:device0/in_voltage{c}_raw", os.O_RDONLY) for c in (0, 1, 3)]
def adc(f): return int(os.pread(f, 16, 0))
def pins():
    o = {}
    for h, n in H: b = bytearray(64); fcntl.ioctl(h, 0xC040B408, b); o.update(zip(n, b))
    return o
t0 = time.monotonic(); was = pins(); print("start", was, flush=True); edges = {}; loops = 0; bins = []; cur = [[], [], []]; nxt = .1
while (t := time.monotonic() - t0) < sec:
    p = pins(); loops += 1
    for n in p:
        if p[n] != was[n]: edges.setdefault(n, []).append((round(t, 3), p[n]))
    was = p; k = loops % 3; cur[k].append(adc(fds[k]))
    if t > nxt: bins.append([sum(c) / len(c) if c else 0 for c in cur]); cur = [[], [], []]; nxt += .1
print(f"{loops / sec:.0f} looks a second; edges", {n: (len(e), e[:12]) for n, e in edges.items()} or "none")
for i, n in enumerate(("AIN0", "AIN1", "AIN3")): v = [b[i] for b in bins]; print(n, "min %.1f max %.1f" % (min(v), max(v)), " ".join("%.0f" % x for x in v[::2]))
