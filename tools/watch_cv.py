"""Print changes on the inputs that may belong to the rear CV jacks. Read only, runs beside the synth.
python3 watch_cv.py [minutes]"""
import fcntl, os, struct, sys, time
ADC = {"AIN0": 0, "AIN1": 1, "AIN3": 3, "AIN4 indice": 4, "AIN5 feedback": 5, "AIN6 relacion": 6}
PINS = {"P8_35": (0, 8), "P8_19": (0, 22), "P8_13": (0, 23), "P8_14": (0, 26), "P8_17": (0, 27), "P8_26": (1, 29), "P8_18": (2, 1), "P9_17": (0, 5), "P9_18": (0, 4), "P9_41": (3, 20), "P9_42": (3, 18)}
def request(chip, line):
    pad = lambda v: list(v) + [0] * (64 - len(v))
    b = bytearray(struct.pack("64II64B32sIi", *pad([line]), 1, *pad([]), b"watch_cv", 1, 0)); fd = os.open(f"/dev/gpiochip{chip}", os.O_RDWR)
    try: fcntl.ioctl(fd, 0xC16CB403, b)
    finally: os.close(fd)
    return struct.unpack_from("i", b, 360)[0]
def level(h): b = bytearray(64); fcntl.ioctl(h, 0xC040B408, b); return b[0]
def adc(c):
    with open(f"/sys/bus/iio/devices/iio:device0/in_voltage{c}_raw") as f: return int(f.read())
end = time.monotonic() + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 60)
pins = {}
for n, p in PINS.items():
    try: pins[n] = request(*p)
    except OSError as e: print("skip", n, e)
was = {n: adc(c) for n, c in ADC.items()}; lev = {n: level(h) for n, h in pins.items()}; t0 = time.monotonic()
print("Ready", was, lev, flush=True)
while time.monotonic() < end:
    t = time.monotonic() - t0
    for n, c in ADC.items():
        v = adc(c)
        if abs(v - was[n]) > (15 if c in (0, 1, 3) else 40): was[n] = v; print(f"{t:7.2f} {n:14} {v}", flush=True)
    for n, h in pins.items():
        v = level(h)
        if v != lev[n]: lev[n] = v; print(f"{t:7.2f} {n:14} {v}", flush=True)
    time.sleep(.03)
