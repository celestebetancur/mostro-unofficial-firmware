"""Every input a CV jack can reach, in one log: audio chip left and right at lowest gain, and AIN0, 1, 3. Prints each settled change.
python3 watch_all.py [minutes]. Restores the input gain at the end. Opening the audio input shifts the AIN readings, so compare only within one log."""
import array, ctypes as C, fcntl, os, signal, subprocess, sys, time
gain = lambda g: subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "line_gain.py"), str(g)], stdout=subprocess.DEVNULL)
class Msg(C.Structure): _fields_ = [("addr", C.c_uint16), ("flags", C.c_uint16), ("len", C.c_uint16), ("buf", C.c_void_p)]
class Two(C.Structure): _fields_ = [("msgs", C.POINTER(Msg)), ("n", C.c_uint32)]
def reg(f, r):                                  # one transfer with a repeated start, which this chip needs
    a = C.create_string_buffer(bytes([r]), 1); b = C.create_string_buffer(1); m = (Msg * 2)(Msg(0x18, 0, 1, C.addressof(a)), Msg(0x18, 1, 1, C.addressof(b)))
    fcntl.ioctl(f, 0x0707, Two(m, 2)); return b.raw[0]
def level(n):                                   # chip registers 19 and 22: line input level, n * -1.5 dB. The driver only offers 0 dB
    f = os.open("/dev/i2c-2", os.O_RDWR); fcntl.ioctl(f, 0x0706, 0x18)
    for r in (19, 22):
        b = reg(f, r)
        if b & 4 and b >> 3 & 15 <= 8: os.write(f, bytes([r, b & 0x87 | n << 3]))              # only while it is running and connected
        print(f"register {r}: {b:02x} -> {reg(f, r):02x}", flush=True)
    os.close(f)
def bye(*_): sys.exit(0)
signal.signal(signal.SIGTERM, bye); A = C.CDLL("libasound.so.2"); A.snd_pcm_readi.restype = C.c_long; A.snd_pcm_readi.argtypes = [C.c_void_p, C.c_char_p, C.c_ulong]; h = C.c_void_p()
if A.snd_pcm_open(C.byref(h), b"hw:0,0", 1, 1) < 0 or A.snd_pcm_set_params(h, 2, 3, 2, 48000, 0, 400000) < 0: sys.exit("audio input busy")
fds = [os.open(f"/sys/bus/iio/devices/iio:device0/in_voltage{c}_raw", os.O_RDONLY) for c in (0, 1, 3)]
N = 4800; buf = C.create_string_buffer(N * 4); acc = b""; hist = []; shown = None
try:
    gain(0); A.snd_pcm_start(h); time.sleep(.3); level(8); t0 = time.monotonic(); end = t0 + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 60)
    print("   time     left    right  feedback relacion indice", flush=True)
    while time.monotonic() < end:
        k = A.snd_pcm_readi(h, buf, N)
        if k == -11: time.sleep(.03); continue
        if k < 0: A.snd_pcm_recover(h, k, 1); A.snd_pcm_start(h); continue
        acc += buf.raw[:k * 4]
        while len(acc) >= N * 4:
            a = array.array("h", acc[:N * 4]); acc = acc[N * 4:]; l, r = a[0::16], a[1::16]
            v = [sum(l) / len(l), sum(r) / len(r)] + [sum(int(os.pread(f, 16, 0)) for _ in range(4)) / 4 for f in fds]; hist = (hist + [v])[-5:]
            if len(hist) < 5 or any(max(c) - min(c) > 14 for c in zip(*hist)): continue        # still moving
            m = [sum(c) / 5 for c in zip(*hist)]
            if shown is None or any(abs(x - y) > 18 for x, y in zip(m, shown)): shown = m; print(f"{time.monotonic() - t0:7.1f} " + " ".join(f"{x:8.0f}" for x in m), flush=True)
finally: level(0); A.snd_pcm_drop(h); A.snd_pcm_close(h); gain(32)
