"""Log changes on the audio chip's two line inputs, which seem to carry the pitch and gate CV. Runs beside the synth.
python3 watch_line.py [minutes]"""
import array, ctypes as C, sys, time
A = C.CDLL("libasound.so.2"); A.snd_strerror.restype = C.c_char_p; A.snd_pcm_readi.restype = C.c_long; A.snd_pcm_readi.argtypes = [C.c_void_p, C.c_char_p, C.c_ulong]
h = C.c_void_p()
def ok(w, r):
    if r < 0: sys.exit(f"{w}: " + A.snd_strerror(r).decode())
ok("open", A.snd_pcm_open(C.byref(h), b"hw:0,0", 1, 1)); ok("set", A.snd_pcm_set_params(h, 2, 3, 2, 48000, 0, 300000)); ok("start", A.snd_pcm_start(h))
N = 2400; buf = C.create_string_buffer(N * 4); acc = b""; t0 = time.monotonic(); end = t0 + 60 * float(sys.argv[1] if len(sys.argv) > 1 else 60); was = None; shown = 0
while time.monotonic() < end:
    k = A.snd_pcm_readi(h, buf, N)
    if k == -11: time.sleep(.02); continue
    if k < 0: print("restart", A.snd_strerror(k).decode(), flush=True); A.snd_pcm_recover(h, k, 1); A.snd_pcm_start(h); continue
    acc += buf.raw[:k * 4]
    while len(acc) >= N * 4:
        a = array.array("h", acc[:N * 4]); acc = acc[N * 4:]; l, r = a[0::16], a[1::16]; t = time.monotonic() - t0
        v = (sum(l) / len(l), sum(r) / len(r), max(l) - min(l), max(r) - min(r))
        if t < 1: continue
        if was is None or abs(v[0] - was[0]) > 25 or abs(v[1] - was[1]) > 25 or t - shown > 60:
            was = v; shown = t; print(f"{t:7.2f}  L {v[0]:8.0f} (pp {v[2]:5})   R {v[1]:8.0f} (pp {v[3]:5})", flush=True)
