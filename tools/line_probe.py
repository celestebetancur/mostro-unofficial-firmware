"""Is there a signal on the audio chip's line input? python3 line_probe.py [seconds]. Needs the output to be paused."""
import array, ctypes as C, sys, time
A = C.CDLL("libasound.so.2"); A.snd_strerror.restype = C.c_char_p; A.snd_pcm_readi.restype = C.c_long; A.snd_pcm_readi.argtypes = [C.c_void_p, C.c_char_p, C.c_ulong]
h = C.c_void_p()
def ok(w, r):
    if r < 0: sys.exit(f"{w}: " + A.snd_strerror(r).decode())
ok("open", A.snd_pcm_open(C.byref(h), b"hw:0,0", 1, 1)); ok("set", A.snd_pcm_set_params(h, 2, 3, 2, 48000, 0, 200000)); ok("start", A.snd_pcm_start(h))
buf = C.create_string_buffer(4800 * 4); t0 = time.monotonic(); got = 0; sec = float(sys.argv[1]) if len(sys.argv) > 1 else 3; acc = b""; n = 0
while time.monotonic() - t0 < sec:
    k = A.snd_pcm_readi(h, buf, 1200)
    if k == -11: time.sleep(.01); continue
    if k < 0: print("read", A.snd_strerror(k).decode()); break
    got += k; acc += buf.raw[:k * 4]
    if len(acc) >= 9600 * 4:
        a = array.array("h", acc[:9600 * 4]); acc = acc[9600 * 4:]; l, r = a[0::2], a[1::2]
        print(f"{time.monotonic() - t0:5.2f}  L dc {sum(l) / len(l):8.1f} pp {max(l) - min(l):5}   R dc {sum(r) / len(r):8.1f} pp {max(r) - min(r):5}")
print("frames", got); print(open("/proc/asound/card0/pcm0c/sub0/status").read().replace("\n", " | "))
A.snd_pcm_drop(h); A.snd_pcm_close(h)
