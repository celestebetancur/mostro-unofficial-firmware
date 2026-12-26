"""Exercise the MOSTRO LEDs and 7-segment display. Run on the board:
python3 light_test.py [minutes]. Names and pins come from the original Barebox scripts.
Each cycle: everything blinks 3 times, each LED changes alone, then each display segment."""
import fcntl, os, struct, sys, time
LEDS = [("EnvDestIndex",1,15),("EnvDestRatio",1,12),("EnvDestFeedback",1,14),("Sub",1,28),("Amp",1,18),
 ("Sustain",1,16),("Loop",0,14),("LfoDestPitch",0,15),("LfoDestFeedback",1,17),("LfoDestRatio",0,3),("LfoDestIndex",0,2)]

def output(chip, line, value):
    buf = bytearray(struct.pack("64II64B32sIi", line, *[0]*63, 2, value, *[0]*63, b"mostro-leds", 1, 0))
    fd = os.open(f"/dev/gpiochip{chip}", os.O_RDWR)
    try: fcntl.ioctl(fd, 0xC16CB403, buf)
    finally: os.close(fd)
    return struct.unpack_from("i", buf, 360)[0]
def put(h, v): fcntl.ioctl(h, 0xC040B409, struct.pack("64B", v, *[0]*63))
def get(h):
    b = bytearray(64); fcntl.ioctl(h, 0xC040B408, b); return b[0]

class Display:                      # port A of the I/O expander, port B is left alone
    def __init__(self):
        self.fd = os.open("/dev/i2c-1", os.O_RDWR); fcntl.ioctl(self.fd, 0x0703, 0x20)
        print("expander direction A/B before: %02x %02x" % (self.read(0), self.read(1)), flush=True)
        self.show(0); os.write(self.fd, bytes([0x00, 0x00]))
    def read(self, reg): os.write(self.fd, bytes([reg])); return os.read(self.fd, 1)[0]
    def show(self, v): os.write(self.fd, bytes([0x12, v]))

def main():
    end = time.time() + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 1)
    leds = [output(c, l, 1) for _, c, l in LEDS]; disp = Display(); first = True
    try:
        while time.time() < end:
            for v in (0, 1) * 3:
                for h in leds: put(h, v)
                disp.show(255 * v); time.sleep(0.5)
                if first: print("drive", v, "LED pins read", [get(h) for h in leds], "display reads %02x" % disp.read(0x12), flush=True)
            first = False
            for h in leds: put(h, 0); time.sleep(0.6); put(h, 1)
            for b in range(8): disp.show(1 << b); time.sleep(0.6)
    finally:
        for h in leds: put(h, 1)
        disp.show(255)
if __name__ == "__main__": main()
