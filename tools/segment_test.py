"""Find the 7-segment wiring. Repeats: all on 5 s, then patterns 1, 2, 3 for 15 s each.
Pattern n lights output bit b when bit n-1 of b is set, so three photos identify all eight
segments of both digits. Works while the synth runs, as long as the panel is not touched."""
import fcntl, os, sys, time
fd = os.open("/dev/i2c-1", os.O_RDWR); fcntl.ioctl(fd, 0x0703, 0x20)
def show(a, b): os.write(fd, bytes([0x12, a])); os.write(fd, bytes([0x13, b]))
def reg(r): os.write(fd, bytes([r])); return os.read(fd, 1)[0]
before = reg(0x12), reg(0x13); print("showing before: %02x %02x" % before, flush=True)
end = time.time() + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 20)
try:
    while time.time() < end:
        for v, s in ((0xff, 5), (0xaa, 15), (0xcc, 15), (0xf0, 15)):
            show(v, v)
            if (reg(0x12), reg(0x13)) != (v, v): print("readback differs", hex(v), flush=True)
            time.sleep(s)
finally: show(*before)
