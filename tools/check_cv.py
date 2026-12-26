"""Rear CV jacks: in every engine, a voltage must do exactly what turning the knob that far does, and no voltage must change nothing."""
import ctypes as C, os, sys, numpy as np, subprocess
from concurrent.futures import ProcessPoolExecutor
import check_controls as cc
from check_controls import ROOT, ENG, base, play, flags
OUT = os.path.join(ROOT, "build", "controls.so")
def build(src, out): subprocess.run(["gcc", "-shared", "-fPIC", "-O2", "-ffast-math", "-std=gnu11", "-I" + src, *[f"{src}/{f}.c" for f in ("controls_lib", "synth", "va", "fx", "perf", "grain")], "-l:libasound.so.2", "-lm", "-pthread", "-o", out], check=True)
def run(e, fl, vals, cv, lib=OUT):
    cc.LIB = lib; l = cc.lib()
    p = base(l, e, fl); fm = e == 0
    if fm: p.index, p.ratio, p.feedback = 10 * vals[0] ** 2, .5 + 4.5 * vals[1], vals[2]
    else: p.cut, p.shape, p.reso = vals
    if cv is not None:
        l.t_cv.argtypes = [C.c_int, C.c_float]
        for i, x in enumerate(cv): l.t_cv(i, x)
    return play(l, e)
def one(a):
    e, fl, old = a; b = [.4, .37, .3]; plain = run(e, fl, b, [0, 0, 0]); r = []
    if old: r.append(("no voltage = previous version", np.array_equal(plain, run(e, fl, b, None, old))))
    for i in range(3):
        for d in (.5, .2, -.2, -.5):
            k = list(b); k[i] = b[i] + (1 - b[i]) * 2 * d if d > 0 else b[i] * (1 + 1.5 * d); c = [0, 0, 0]; c[i] = d; x, y = run(e, fl, b, c), run(e, fl, k, [0, 0, 0])
            r.append((f"jack {i} {d:+}", bool(np.abs(x - y).max() < 2e-2 and np.sqrt(((x - y) ** 2).mean()) < .05 * np.sqrt((y ** 2).mean()) + 1e-6), float(np.abs(x - y).max()), bool(np.array_equal(x, plain))))
    x = run(e, fl, [.9, .9, .9], [1, 1, 1]); r.append(("everything at maximum stays in range", bool(np.isfinite(x).all() and np.abs(x).max() <= 1)))
    x = run(e, fl, [.1, .1, .1], [-1, -1, -1]); r.append(("everything at minimum stays in range", bool(np.isfinite(x).all() and np.abs(x).max() <= 1)))
    return ENG[e], r
if __name__ == "__main__":
    os.environ["MOSTRO_TABLES"] = ROOT + "/tables.bin"; build(ROOT + "/src", OUT); old = None
    if len(sys.argv) > 1: old = OUT + ".old.so"; build(sys.argv[1], old)
    fl = flags(); l = cc.lib(); l.t_cvlevel.restype = C.c_float; v = lambda r: round(l.t_cvlevel(r), 2)
    print("0 V", [v(r) for r in (3862, 3863, 3864)], "5 V", [v(r) for r in (2110, 2105)]); print("2.5 V", v(2986)); assert all(v(r) == -.5 for r in (3862, 3863, 3864)) and v(2111) == .5 and v(2986) == 0 and v(2990) == 0 and abs(v(3425) + .25) < .01 and abs(v(2548) - .25) < .01
    l.t_cvjack.argtypes = [C.c_int, C.c_double]; l.t_cvjack.restype = C.c_float; jack = lambda r, t: l.t_cvjack(r, t)
    t = 1.0; jack(3000, t); held = [jack(3469 + k % 3 - 1, t + .01 * k) for k in range(1, 80)]; assert held[-1] == 0 and held[10] < -.2     # unplugged: back to the knob
    assert not any(jack(3467 + (k * 5) % 15 - 7, 1.8 + .01 * k) for k in range(100)); print("an empty jack's noise does nothing")
    sweep = [jack(int(3863 - 1753 * k / 400), 3 + .01 * k) for k in range(401)]; assert all(b >= a for a, b in zip(sweep, sweep[1:])) and sweep[0] == -.5 and sweep[-1] == .5; print("a 4 s sweep passes the empty level smoothly")
    l.t_pitch.argtypes = [C.c_float, C.c_float]; l.t_pitch.restype = C.c_float; l.t_cvnote.argtypes = [C.c_int, C.c_double, C.c_int, C.c_float, C.c_float, C.POINTER(C.c_int)]
    PL, PR = (-12060, -11738, -11181, -10566, -9858, -9128), (-15270, -13784, -10921, -7971, -4930, -2047)
    REAL = ((-1636, -5098, -15973, -7345), (-1533, -4635, -15863, -6910), (-1424, -4170, -15765, -6469), (-1290, -3584, -15625, -5929), (-1249, -3400, -15584, -5750), (-586, -498, -14872, -2938))
    pairs = [(l.t_pitch(a, b), l.t_pitch(c, d)) for a, b, c, d in REAL]; print("held notes, gate on and off", [(round(a, 2), round(b, 2)) for a, b in pairs]); assert all(abs(a - b) < .12 for a, b in pairs)
    print("0 to 5 V play", [round(l.t_pitch(a, b), 2) for a, b in zip(PL, PR)]); assert all(abs(l.t_pitch(a, b) - 24 - 12 * i) < .1 for i, (a, b) in enumerate(zip(PL, PR)))
    rng = np.random.default_rng(1)
    def line(volts, gate):                      # both sides as measured: gate None is empty
        r = float(np.interp(volts, range(6), PR)); alone = -11738 + .222 * (r + 13784); g = 0 if gate is None else -5865 + 2650 * gate
        return alone + g + rng.normal(0, 4), r + max(.157, .158 + .0131 * (r + 6425) / 4471) * g + rng.normal(0, 4)
    def play(steps, powered=1, dt=.0035, fresh=1):      # steps: seconds, volts, gate. Pitch and gate slew in about 2 ms
        ev = []; o = (C.c_int * 2)(); t = 0.; v0 = steps[0][1]; g0 = steps[0][2]
        for sec, volts, gate in steps:
            t1 = t + sec; a = t
            while t < t1:
                k = min(1, (t - a) / .002); vv = v0 + (volts - v0) * k; gg = gate if gate is None or g0 is None else g0 + (gate - g0) * k
                l.t_cvnote(fresh, t, powered, *line(vv, gg), o); fresh = 0; t += dt
                if o[0] >= 0: ev.append(("on", o[0]))
                if o[1] >= 0: ev.append(("off", o[1]))
            v0, g0 = volts, gate
        return ev
    up = []
    for n in range(24, 85):
        up += [play([(.05, (n - 24) / 12, 0), (.05, (n - 24) / 12, g), (.05, (n - 24) / 12, 0)]) == [("on", n), ("off", n)] for g in (3.3, 4, 5, 5.4)]
    assert play([(.05, 3, 0), (.2, 3, 3.3), (.2, 3, 5.4), (.2, 3, 3.5), (.05, 3, 0)]) == [("on", 60), ("off", 60)]; print("a changing gate voltage holds the note")
    print("semitones right:", sum(up), "of", len(up)); assert all(up)
    e = play([(.1, 1, 0), (.1, 3, 5), (.1, 3, 0)]); assert e == [("on", 60), ("off", 60)], e                  # pitch and gate change together
    e = play([(.1, 1, 0), (.1, 1, 5), (.1, 2, 5), (.1, 4, 5), (.1, 4, 0)]); assert e == [("on", 36), ("on", 48), ("off", 36), ("on", 72), ("off", 48), ("off", 72)], e      # tied notes
    assert play([(.2, 1, None), (.2, 5, None), (.2, 0, None)]) == []            # pitch without a gate
    assert play([(.5, 2, 5)]) == [] and play([(.2, 2, 5), (.1, 2, 0), (.1, 2, 5)]) == [("on", 48)]             # high at power-on: waits for the first real gate
    assert play([(.1, 2, 0), (.1, 2, 3.3), (.1, 2, 0)]) == [("on", 48), ("off", 48)]; print("3.3 V gates work")
    o = (C.c_int * 2)(); play([(.1, 2, 0), (.1, 2, 5)]); l.t_cvnote(0, 9., 0, 0., 0., o); assert list(o) == [-1, 48]        # supply unplugged while playing
    l.t_cvnote(1, 0., 0, -20., -16., o); [l.t_cvnote(0, k * .01, 0, -20., -16., o) for k in range(50)]; assert list(o) == [-1, -1]; print("no stuck or false notes")
    l.t_cvof.restype = C.c_float; three = lambda *r: [round(l.t_cvof(i, *r), 2) for i in range(3)]
    for r in ((1674, 1675, 1672), (1957, 1957, 1957), (2041, 2040, 2042), (1429, 1438, 1426), (1250, 1255, 1260)): assert three(*r) == [0, 0, 0], r     # USB power only
    print("one jack", three(2104, 3863, 3863), "all three", three(2104, 2098, 2104)); assert three(2104, 3863, 3863) == [.5, -.5, -.5] and three(2104, 2098, 2104) == [.5] * 3
    bad = 0
    with ProcessPoolExecutor(max_workers=4) as ex:
        for name, r in ex.map(one, [(e, fl, old) for e in range(14)]):
            f = [x for x in r if not x[1]]; same = [x[0] for x in r if len(x) > 3 and x[3]]; bad += len(f); print(f"{name:7} {'ok' if not f else f}", "no effect: " + str(same) if same else "")
    print("wrong:", bad); sys.exit(bad > 0)
