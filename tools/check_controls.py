"""Does every control change the sound in every engine, and does the tempo drive everything it should?
Runs the real firmware code on this computer. 0 means the control is dead: the output is bit for bit the same."""
import ctypes as C, numpy as np, subprocess, sys, os
from concurrent.futures import ProcessPoolExecutor
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); LIB = os.path.join(ROOT, "build", "controls.so")
F = "ratio index feedback attack decay env_amount lfo_hz lfo_amount sub volume glide echo echo_time flags level engine cut shape reso drive noise release penv saws bpm echo_sync reverb pump accent arp pattern gate chord latch steps seed table spray dens".split()
INTS = "flags engine saws arp pattern gate chord latch steps seed table".split()
ENG = "FM Trance Acid Hoover Reese Sync String Organ Choir Fold Noise Drum Grain Wave Acid_hand".split()
KN = "volumen indice relacion feedback env_cant ataque relajacion lfo_cant frecuencia eco gliss".split()
FN = "chord arp/pattern latch gate pump reverb delay_rhythm saws/random drive noise/length bpm- bpm+".split()
BLOCK, SR = 32, 48000
class P(C.Structure): _fields_ = [(n, C.c_int if n in INTS else C.c_float) for n in F]
def flags():
    import re; t = open(os.path.join(ROOT, "src/synth.h")).read(); d = {}
    names = "ENV_INDEX ENV_RATIO ENV_FEEDBACK ENV_AMP SUSTAIN MONO LFO_INDEX LFO_RATIO LFO_FEEDBACK LFO_PITCH LFO_SYNC".split()
    src = '#include "synth.h"\n#include <stdio.h>\nint main(void){' + "".join(f'printf("%d ",(int){n});' for n in names) + "}"
    subprocess.run(["gcc", "-I", ROOT + "/src", "-x", "c", "-", "-o", LIB + ".f"], input=src.encode(), check=True)
    return dict(zip(names, map(int, subprocess.check_output([LIB + ".f"]).split())))
def lib():
    l = C.CDLL(LIB); l.t_params.restype = C.POINTER(P); l.t_knob.argtypes = [C.c_int, C.c_float]; return l
def render(l, sec):
    n = int(sec * SR / BLOCK); b = np.zeros(n * BLOCK * 2, np.float32); s = (C.c_int * 4096)()
    c = l.t_render(b.ctypes.data_as(C.POINTER(C.c_float)), n, s, 4096); return b.reshape(-1, 2), np.array(s[:c]) * BLOCK / SR
HAND = 14                                       # Acid with its pattern off, played by hand
def base(l, e, fl):
    hand = e == HAND; e = 2 if hand else e; l.t_load(l.t_first(e)); p = l.t_params().contents
    p.echo = p.reverb = p.pump = p.drive = p.noise = p.sub = 0; p.gate = p.chord = p.latch = 0; p.cut = p.shape = .5; p.reso = .3; p.accent = .3; p.dens, p.spray = .6, .3
    p.env_amount = .5; p.attack = .004; p.decay = .3; p.release = 0; p.glide = 0; p.lfo_amount = 0; p.lfo_hz = 4; p.penv = 0; p.saws = 7
    p.index, p.ratio, p.feedback = 2, 1.5, .3; p.flags = fl["ENV_INDEX"] | fl["ENV_AMP"] | fl["SUSTAIN"]; p.arp = 7 if e == 2 and not hand else 0
    if e == 2: p.release, p.glide = .05, .1; p.flags |= fl["MONO"]
    if e == 6: p.cut = .75                      # a plucked string needs an open filter to be heard
    return p
def play(l, e):                                 # overlapping notes, so glide, sustain and release are all heard
    seq = [(60, 1, .25), (62, 1, .25), (66, 1, .3), (70, 1, .5)] if e == 11 else [(50, 1, .5), (57, 1, .5), (57, 0, .4), (50, 0, .6)]
    out = []
    for n, on, t in seq: l.t_note(n, 100 if on else 0); out.append(render(l, t)[0])
    return np.concatenate(out)
def spec(x):
    o = []
    for c in range(2):
        w = np.lib.stride_tricks.sliding_window_view(x[:, c], 2048)[::1024] * np.hanning(2048); o.append(np.abs(np.fft.rfft(w)) ** 2)
    s = np.stack(o); edges = np.unique(np.geomspace(2, 1024, 40).astype(int)); return 10 * np.log10(np.add.reduceat(s, edges, 2) + 1e-3)
def dist(a, b): return 0.0 if np.array_equal(a, b) else max(.01, float(np.sqrt(np.mean((spec(a) - spec(b)) ** 2))))
def one(args):
    e, fl = args; l = lib(); r = {}
    def go(setup): p = base(l, e, fl); setup(p); return play(l, e)
    def sweep(k):
        def s(x):
            def f(p):
                if k in (7, 8): p.flags |= fl["LFO_INDEX"]; p.lfo_amount = .6
                l.t_knob(k, x)
            return f
        v = [go(s(x)) for x in (0, .25, .5, .75, 1)]; return [dist(a, b) for a, b in zip(v, v[1:])]
    r["knob"] = [sweep(k) for k in range(11)]; ref = go(lambda p: None); pr = {}
    def flag(n, on=True, lfo=0):
        def f(p): p.lfo_amount = lfo; p.flags = p.flags | fl[n] if on else p.flags & ~fl[n]
        return f
    def noroute(p): p.flags &= ~fl["ENV_INDEX"]
    plain = go(noroute)
    for n in ("ENV_INDEX", "ENV_RATIO", "ENV_FEEDBACK"): pr["env>" + n[4:6]] = dist(plain, go(lambda p, n=n: (noroute(p), flag(n)(p))))
    for n in ("LFO_INDEX", "LFO_RATIO", "LFO_FEEDBACK", "LFO_PITCH"): pr["lfo>" + n[4:6]] = dist(ref, go(flag(n, True, .7)))
    def sync(on): return lambda p: (flag("LFO_INDEX", True, .8)(p), setattr(p, "lfo_hz", 1.3), setattr(p, "flags", p.flags | (fl["LFO_SYNC"] if on else 0)))
    pr["lfoSync"] = dist(go(sync(0)), go(sync(1)))
    pr["amp"] = dist(ref, go(flag("ENV_AMP", False))); pr["sost"] = dist(ref, go(flag("SUSTAIN", False))); pr["sub"] = dist(ref, go(lambda p: setattr(p, "sub", .7)))
    r["btn"] = pr; r["fn"] = []
    for k in range(12):
        def press(n, k=k):
            def f(p):
                p.echo = .5 if k in (6, 10, 11) else 0; p.gate = 3 if k > 9 else 0
                if k == 2: p.arp = p.arp or 1
                for _ in range(n): l.t_fn(k)
            return f
        r["fn"].append(max(dist(go(press(0)), go(press(n))) for n in ((1, 2) if k < 10 else (15,))))
    return e, r
def tempo(l, fl):
    bad = 0; print("\nTEMPO: note starts per second at 90, 138, 180 BPM (ratio 180/90 should be 2.00), and after a change while playing")
    cases = [(1, a, 0, n) for a, n in enumerate(("", "up", "down", "updown", "random", "wide", "roll")) if a] + [(2, 7, i, f"acid pattern {i + 1}") for i in range(9)]
    for e, arp, pat, name in cases:
        v = []
        for bpm in (90, 138, 180):
            p = base(l, e, fl); p.arp = arp; p.pattern = pat; p.seed = 5; p.bpm = bpm; render(l, .01); [l.t_note(n, 100) for n in ((50, 53, 57) if e == 1 else (40,))]; render(l, .01)
            v.append(len(render(l, 64 * 15 / bpm)[1]) / (64 * 15 / bpm))
        p.bpm = 90; live = len(render(l, 64 * 15 / 90)[1]) / (64 * 15 / 90); ok = abs(v[2] / v[0] - 2) < .06 and abs(live / v[0] - 1) < .06; bad += not ok
        print(f"  {name:16}" + "".join(f"{x:7.2f}" for x in v) + f"   ratio {v[2] / v[0]:.2f}   live {live:.2f} {'ok' if ok else 'WRONG'}")
    def peaks(x, lag): x = np.abs(x).max(1); x = x[:len(x) // 480 * 480].reshape(-1, 480).max(1); return x
    for what, f, beats in (("gate", lambda p: setattr(p, "gate", 4), .5), ("pump", lambda p: setattr(p, "pump", 1), 1), ("delay", lambda p: (setattr(p, "echo", .6), setattr(p, "echo_sync", .75)), .75)):
        got = []
        for bpm in (90, 180):
            p = base(l, 1, fl); f(p); p.bpm = bpm; render(l, .5); l.t_note(50, 100)
            if what == "delay": render(l, .05); l.t_note(50, 0); p.decay = .02
            y = np.abs(render(l, 6)[0]).max(1); y = y[:len(y) // 48 * 48].reshape(-1, 48).max(1); y = y - y.mean(); a = np.correlate(y, y, "full")[len(y):]; w = 60000 / bpm * beats; lo = int(w * .7); got.append((lo + int(np.argmax(a[lo:int(w * 1.4)])) + 1) / w)
        ok = all(abs(g - 1) < .05 for g in got); bad += not ok; print(f"  {what:16} period / expected at 90 and 180 BPM: {got[0]:.3f} {got[1]:.3f} {'ok' if ok else 'WRONG'}")
    return bad
if __name__ == "__main__":
    os.makedirs(os.path.dirname(LIB), exist_ok=True); os.environ["MOSTRO_TABLES"] = ROOT + "/tables.bin"
    subprocess.run(["gcc", "-O2", "-w", "-std=gnu11", "-shared", "-fPIC", "-o", LIB, ROOT + "/src/controls_lib.c"] + [ROOT + f"/src/{f}.c" for f in ("synth", "va", "fx", "perf", "grain")] + ["-l:libasound.so.2", "-lm", "-lpthread"], check=True)
    fl = flags(); assert C.sizeof(P) == 39 * 4
    with ProcessPoolExecutor(6) as ex: R = dict(ex.map(one, [(e, fl) for e in range(15)]))
    order = list(range(1, 14)) + [0, HAND]
    def table(title, names, get):
        print("\n" + title); print(" " * 13 + "".join(f"{ENG[e][:7]:>8}" for e in order))
        for i, n in enumerate(names): print(f"{n:13}" + "".join(f"{'DEAD' if get(e, i) == 0 else format(get(e, i), '.1f'):>8}" for e in order))
    table("KNOBS: change in dB, largest quarter turn", KN, lambda e, i: max(R[e]["knob"][i])); table("KNOBS: smallest quarter turn", KN, lambda e, i: min(R[e]["knob"][i]))
    b = list(R[1]["btn"]); table("BUTTONS AND ROUTES", b, lambda e, i: R[e]["btn"][b[i]]); table("TAP + KEY", FN, lambda e, i: R[e]["fn"][i]); bad = tempo(lib(), fl)
    # Left blank on the overlays on purpose
    no = {(ENG[e], "saws/random") for e in range(15) if e not in (1, 2, 3, 12, 13, HAND)} | {("Drum", n) for n in ("amp", "sost", "sub", "chord", "arp/pattern", "latch")} | {("Acid_hand", "noise/length")}
    dead = {(ENG[e], n) for e in order for i, n in enumerate(KN) if max(R[e]["knob"][i]) == 0} | {(ENG[e], n) for e in order for n in b if R[e]["btn"][n] == 0} | {(ENG[e], n) for e in order for i, n in enumerate(FN) if R[e]["fn"][i] == 0}
    weak = sorted((ENG[e], n, round(max(R[e]["knob"][i]), 1)) for e in order for i, n in enumerate(KN) if 0 < max(R[e]["knob"][i]) < 1)
    print("\nUnused on purpose and dead:", len(dead & no), "  UNEXPECTEDLY DEAD:", sorted(dead - no) or "none", "  weak knobs:", weak or "none"); sys.exit(bool(bad or dead - no))
