"""Print MOSTRO knobs and buttons as they move. Run on the board: python3 watch_panel.py
Drives only the three knob multiplexer address lines. No root needed."""
import fcntl, os, struct, time
MUX = (2, [22, 24, 23])         # P8_27, P8_28, P8_29. Address bit order is by pin, not yet confirmed.
INPUTS = {"P8_7":(2,2),"P8_8":(2,3),"P8_9":(2,5),"P8_10":(2,4),"P8_11":(1,13),"P8_30":(2,25),"P8_31":(0,10),
 "P8_32":(0,11),"P8_33":(0,9),"P8_34":(2,17),"P8_35":(0,8),"P8_36":(2,16),"P8_37":(2,14),"P8_38":(2,15),
 "P8_39":(2,12),"P8_40":(2,13),"P8_41":(2,10),"P8_42":(2,11),"P8_43":(2,8),"P8_44":(2,9),"P8_45":(2,6),
 "P8_46":(2,7),"P9_16":(1,19),"P9_27":(3,19),"P9_41":(0,20),"P9_42":(0,7)}

def request(chip, lines, output):
    pad = lambda v: list(v) + [0] * (64 - len(v))
    buf = bytearray(struct.pack("64II64B32sIi", *pad(lines), 2 if output else 1, *pad([]), b"mostro", len(lines), 0))
    fd = os.open(f"/dev/gpiochip{chip}", os.O_RDWR)
    try: fcntl.ioctl(fd, 0xC16CB403, buf)
    finally: os.close(fd)
    return struct.unpack_from("i", buf, 360)[0]

def level(handle):
    b = bytearray(64); fcntl.ioctl(handle, 0xC040B408, b); return b[0]

def adc(ch):
    with open(f"/sys/bus/iio/devices/iio:device0/in_voltage{ch}_raw") as f: return int(f.read())

def main():
    mux = request(*MUX, True)
    pins = {n: request(c, [l], False) for n, (c, l) in INPUTS.items()}
    def scan():
        r = {}
        for a in range(8):
            fcntl.ioctl(mux, 0xC040B409, struct.pack("64B", a & 1, a >> 1 & 1, a >> 2 & 1, *[0] * 61))
            time.sleep(0.001); adc(2); r[f"knob AIN2/{a}"] = adc(2)
        for c in (0, 1, 3, 4, 5, 6): r[f"knob AIN{c}"] = adc(c)
        return r
    knobs, buttons = scan(), {n: level(h) for n, h in pins.items()}
    t0 = time.monotonic()
    print("Ready. Move one control at a time. Ctrl+C stops.", flush=True)
    while True:
        for n, v in scan().items():
            if abs(v - knobs[n]) > 60: knobs[n] = v; print(f"{time.monotonic()-t0:6.1f}s {n:12} {v:4}", flush=True)
        for n, h in pins.items():
            v = level(h)
            if v != buttons[n]: buttons[n] = v; print(f"{time.monotonic()-t0:6.1f}s pin {n:8} {v}", flush=True)

if __name__ == "__main__":
    try: main()
    except KeyboardInterrupt: pass
