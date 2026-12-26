"""Level of the balanced output (the audio chip's line pair). The headphone output is not touched.
python3 line_level.py          show it
python3 line_level.py up       raise it slowly to the firmware's own level, about 6 s
python3 line_level.py down     back to the chip's quiet default
Lasts until the MOSTRO restarts."""
import ctypes as C, sys, time
a = C.CDLL("libasound.so.2"); P = C.c_void_p
for f in ("snd_mixer_first_elem", "snd_mixer_elem_next"): getattr(a, f).restype = P
a.snd_mixer_selem_get_name.restype = C.c_char_p
m = P(); assert a.snd_mixer_open(C.byref(m), 0) == 0 and a.snd_mixer_attach(m, b"hw:Audio") == 0
a.snd_mixer_selem_register(m, None, None); a.snd_mixer_load(m)
E = {}; e = a.snd_mixer_first_elem(m)
while e: E[a.snd_mixer_selem_get_name(P(e)).decode()] = P(e); e = a.snd_mixer_elem_next(P(e))
def info(n):
    lo, hi, v, on, d = C.c_long(), C.c_long(), C.c_long(), C.c_int(1), C.c_long(); x = E[n]
    a.snd_mixer_selem_get_playback_volume_range(x, C.byref(lo), C.byref(hi)); a.snd_mixer_selem_get_playback_volume(x, 0, C.byref(v))
    if a.snd_mixer_selem_has_playback_switch(x): a.snd_mixer_selem_get_playback_switch(x, 0, C.byref(on))
    a.snd_mixer_selem_get_playback_dB(x, 0, C.byref(d)); return lo.value, hi.value, v.value, on.value, d.value / 100
def show():
    for n in E:
        if a.snd_mixer_selem_has_playback_volume(E[n]): print("%-18s min %d max %d now %d on %d  %.1f dB" % ((n,) + info(n)))
N = "Line DAC"; QUIET = 71
if len(sys.argv) > 1:
    assert sys.argv[1] in ("up", "down"), __doc__
    lo, hi, v, _, _ = info(N); goal = hi if sys.argv[1] == "up" else QUIET
    while v != goal:
        v += 1 if v < goal else -1; assert a.snd_mixer_selem_set_playback_volume_all(E[N], C.c_long(v)) == 0; time.sleep(.13)
    assert a.snd_mixer_selem_set_playback_volume_all(E["Line"], C.c_long(3 if sys.argv[1] == "up" else 0)) == 0
    print("balanced output: %.1f dB" % (info(N)[4] + info("Line")[4]))
else: show()
