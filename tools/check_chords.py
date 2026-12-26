"""Chords that follow the scale, on every key of every scale and root. Run after check_controls.py, which builds the library."""
import ctypes as C, os, shutil, tempfile, glob
from check_controls import LIB, ROOT, render, lib, flags
os.environ["MOSTRO_TABLES"] = ROOT + "/tables.bin"; d = tempfile.mkdtemp(); os.chdir(d); os.mkdir("presets"); l = lib(); fl = flags()
S = [0xfff,0xab5,0x5ad,0x6ad,0x5ab,0xad5,0x6b5,0x56b,0x9ad,0x295,0x4a9,0x4e9]; PAR = [1,1,2,3,4,5,6,7,8,1,2,2]
def sounding(): o = (C.c_int * 64)(); n = l.t_sounding(o); return sorted(o[:n])
def setup(chord, arp=0, e=1):
    l.t_load(l.t_first(e)); p = l.t_params().contents; p.chord, p.arp, p.latch, p.gate, p.pump = chord, arp, 0, 0, 0; p.flags = fl["ENV_AMP"] | fl["SUSTAIN"]; return p
N = "C C# D D# E F F# G G# A A# B".split(); QUAL = {(4,7): "", (3,7): "m", (3,6): "dim", (4,8): "aug"}
setup(8); out = []; count = 0
for s in range(12):
    for r in range(12):
        inkey = {(r + i) % 12 for i in range(12) if S[PAR[s]] >> i & 1}
        for ch in (8, 9):
            l.t_params().contents.chord = ch
            for k in range(12):
                n = l.t_key(k, s, r, 0); l.t_note(n, 100); render(l, .002); g = sounding(); l.t_note(n, 0); render(l, .002); assert not sounding(), "stuck"
                assert len(g) == 4 and g[0] == n, (s, r, k, g); up = [x - n for x in g]
                assert all((x % 12) in inkey for x in g[1:3]), (s, r, k, g); assert (up[1], up[2]) in QUAL or n % 12 not in inkey, (s, r, k, up)
                assert up[3] == 12 if ch == 8 else g[3] % 12 in inkey and up[3] in (9, 10, 11) or n % 12 not in inkey, (s, r, k, up)
                count += 1
                if s == 1 and r in (0, 9) and ch == 8 and k < 7 or (s == 2 and r == 9 and ch == 8 and k < 7): out.append(N[n % 12] + QUAL[up[1], up[2]])
print(count, "chords in scale. C major:", *out[:7], "| A major:", *out[7:14], "| A minor:", *out[14:]); assert out[:7] == "C Dm Em F G Am Bdim".split() and out[14:] == "Am Bdim C Dm Em F G".split()
setup(8); n = l.t_key(0, 1, 0, 0); l.t_note(n, 100); render(l, .01); assert len(sounding()) == 4; l.t_key(0, 2, 5, 0); render(l, .01); assert not sounding(); l.t_note(n, 0); render(l, .01); assert not sounding(); print("changing scale or root while holding a chord leaves nothing stuck")
for arp, name in ((1, "up"), (2, "down"), (3, "up/down"), (5, "wide")):
    for chord in (0, 1, 8, 9):
        p = setup(chord, arp); p.bpm = 200; n = l.t_key(1, 1, 0, 0); l.t_note(n, 100); seq = []
        for _ in range(150):
            render(l, .01); g = sounding(); assert len(g) <= 1
            if g and (not seq or seq[-1] != g[0]): seq.append(g[0])
        l.t_note(n, 0); render(l, .1); assert not sounding(); want = {0: {50}, 1: {50}, 8: {50, 53, 57}, 9: {50, 53, 57, 60}}[chord]; low = {x for x in seq if x < 63}
        assert want <= set(seq) and {x % 12 for x in seq} == {x % 12 for x in want}, (arp, chord, seq)
        if arp == 1 and chord in (8, 9): print("arpeggio on D with chord", chord, ":", *[N[x % 12] for x in seq[:8]])
p = setup(8, 7, 2); n = l.t_key(0, 1, 0, 0); l.t_note(n, 100); render(l, .02); print("acid line as chords:", *[N[x % 12] for x in sounding()]); l.t_note(n, 0); render(l, .1); assert not sounding()
p = setup(8, 0, 11); l.t_note(60, 100); render(l, .002); assert len(sounding()) <= 1; print("drums stay single hits")
for f in sorted(glob.glob((sorted(glob.glob(ROOT + "/presets-backup/2*")) or ["none"])[-1] + "/presets/*")): shutil.copy(f, "presets/200.bin"); l.t_slot(200); assert l.t_loadslot(); q = l.t_params().contents; print("your", os.path.basename(f), "chord", q.chord, "arp", q.arp)
shutil.rmtree(d)
