"""Echo repeats (tap + eco), old saved files, and the original MIDI numbers. Run after check_controls.py, which builds the library."""
import ctypes as C, os, sys, glob, shutil, tempfile, numpy as np
from check_controls import LIB, P, ROOT, render, lib, flags
os.environ["MOSTRO_TABLES"] = ROOT + "/tables.bin"; d = tempfile.mkdtemp(); os.chdir(d); os.mkdir("presets")
l = lib(); fl = flags(); l.t_repeats.argtypes = [C.c_float]; l.t_fb.restype = C.c_float; l.t_eco.argtypes = [C.c_int, C.c_int, C.c_float]; l.t_pos.restype = C.c_float; l.t_name.restype = C.c_char_p
FACTORY = [*range(200), *range(300, 400)]
for s in FACTORY: l.t_repeats(.5); l.t_slot(s); l.t_loadslot(); assert l.t_fb() == 0, s         # built-in sounds keep the echo they had
def tail(x, amount=.6):                         # level of the echoes 1 to 8 s after a short note
    l.t_load(32); p = l.t_params().contents; p.echo, p.echo_sync, p.echo_time, p.reverb, p.pump, p.arp, p.gate = amount, 0, .25, 0, 0, 0, 0; p.decay = .05; p.flags = fl["ENV_AMP"]
    if x is not None: l.t_repeats(x)
    l.t_note(60, 100); render(l, .1); l.t_note(60, 0); render(l, .9); a = render(l, 1)[0]; render(l, 5); return [float(np.sqrt((z**2).mean())) for z in (a, render(l, 1)[0])]
t = {x: tail(x) for x in (0, .25, .5, .75, 1)}; auto = tail(None)
for x, v in t.items(): print(f"repeats {x:4}: after 1 s {v[0]:.5f}, after 7 s {v[1]:.6f}")
assert all(t[a][0] < t[b][0] for a, b in ((.0, .25), (.25, .5), (.5, .75), (.75, 1))) and t[1][1] < t[1][0] * .9; print("auto:", auto)
l.t_load(0); p = l.t_params().contents; p.echo = 1; p.echo_sync = 0; p.echo_time = .05; p.level = p.volume = 1; l.t_repeats(1); pk = []
for i in range(12):                             # the worst case: chords, longest repeats, 60 s
    for n in (48, 55, 60, 64): l.t_note(n, 127)
    x = render(l, 5)[0]; pk.append(float(np.sqrt((x[-48000:]**2).mean()))); assert np.isfinite(x).all() and abs(x).max() <= 1
    for n in (48, 55, 60, 64): l.t_note(n, 0)
for i in range(4): x = render(l, 5)[0]
print("full repeats for 60 s: level", [round(v, 3) for v in pk[::4]], "then after 20 s of silence", float(abs(x[-4800:]).max())); assert pk[-1] < pk[1] * 1.3 and abs(x[-4800:]).max() < .02
l.t_slot(3); l.t_loadslot(); l.t_repeats(.5); want = l.t_fb(); assert l.t_save(); s = l.t_slot(-1); l.t_slot(0); l.t_loadslot(); assert l.t_fb() == 0; l.t_slot(s); assert l.t_loadslot() and l.t_fb() == want; print("repeats are saved with the sound")
for f in sorted(glob.glob(ROOT + "/presets-backup/*/presets/*.bin")): shutil.copy(f, "presets/200.bin"); l.t_slot(200); assert l.t_loadslot() and l.t_fb() == 0, f
print("old files load:", len(glob.glob(ROOT + "/presets-backup/*/presets/*.bin")))
N, A, R = 0, 1, 2; e = lambda tap, x: l.t_eco(0, tap, x)
assert e(0, .5) == A; l.t_eco(1, 0, .5)
assert [e(1, .505), e(1, .495), e(1, .53), e(1, .9), e(1, .895)] == [N, N, R, R, R] and [e(0, .9), e(0, .88), e(0, .8), e(0, .895)] == [N, N, A, A]; print("knob: noise ignored, repeats with tap, amount waits for a real turn")
l.t_load(0); p = l.t_params().contents; K = {101: 0, 102: 1, 103: 2, 104: 3, 107: 4, 109: 5, 111: 6, 115: 9, 118: 10}
for cc, k in K.items():
    for v in (30, 100): l.t_cc(cc, v); assert abs(l.t_pos(0, k) - v / 127) < .06, (cc, v, l.t_pos(0, k))
f = lambda: l.t_params().contents.flags
for cc, name in ((108, "ENV_AMP"), (110, "SUSTAIN"), (113, "LFO_SYNC")): l.t_cc(cc, 0); assert not f() & fl[name]; l.t_cc(cc, 127); assert f() & fl[name]
l.t_cc(105, 127); assert p.sub > 0; l.t_cc(105, 0); assert p.sub == 0; l.t_cc(112, 64); assert abs(p.lfo_amount - .5) < .01
E3 = fl["ENV_INDEX"] | fl["ENV_RATIO"] | fl["ENV_FEEDBACK"]; L4 = fl["LFO_INDEX"] | fl["LFO_RATIO"] | fl["LFO_FEEDBACK"] | fl["LFO_PITCH"]
assert len({(l.t_cc(106, v), f() & E3)[1] for v in range(128)}) == 5 and len({(l.t_cc(114, v), f() & L4)[1] for v in range(128)}) == 6
l.t_cc(116, 127); assert abs(l.t_fb() - .93) < .01; l.t_cc(117, 64); assert p.echo_sync == 0 and .9 < p.echo_time < 1.05; assert [(l.t_cc(119, v), l.t_octave())[1] for v in (0, 64, 127)] == [-3, 0, 3]
b = bytes(p); l.t_cc(120, 64); assert bytes(p) == b; print("original MIDI numbers 101 to 119 ok"); shutil.rmtree(d)
