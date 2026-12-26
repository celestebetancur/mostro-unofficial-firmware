"""Saving: built-in sounds are never written, and tweaked ones land in the first free user slot. Run after check_controls.py."""
import ctypes as C, os, tempfile, glob, shutil, sys
from check_controls import LIB, P, ROOT
os.environ["MOSTRO_TABLES"] = ROOT + "/tables.bin"; old = sys.argv[1:]; d = tempfile.mkdtemp(); os.chdir(d); os.mkdir("presets")
l = C.CDLL(LIB); l.t_params.restype = C.POINTER(P); l.t_name.restype = C.c_char_p; l.t_knob.argtypes = [C.c_int, C.c_float]
class Lay(C.Structure): _fields_ = [("on", C.c_int), ("octave", C.c_int), ("mix", C.c_float), ("p", P)]
l.t_layer.restype = C.POINTER(Lay); l.t_pos.restype = C.c_float
raw = lambda: bytes(l.t_params().contents) + bytes(l.t_layer().contents); files = lambda: sorted(os.listdir("presets"))
l.t_load(0); fact = []
BUILT = [*range(200), *range(300, 400)]
for s in BUILT: l.t_slot(s); assert l.t_loadslot(); fact.append((l.t_name(), raw()))
assert len({n for n, _ in fact}) == 300 and all(not C.cast(r[-C.sizeof(Lay):], C.POINTER(Lay)).contents.on for _, r in fact[:200])
def tweak(s, x): l.t_slot(s); l.t_loadslot(); l.t_knob(1, x); return raw()
a = tweak(0, .11); assert l.t_save() and l.t_slot(-1) == 200 and l.t_mine() and files() == ["200.bin"] and l.t_name() == fact[0][0]
b = tweak(120, .22); assert l.t_save() and l.t_slot(-1) == 201
c = tweak(200, .33); assert l.t_save() and l.t_slot(-1) == 200 and files() == ["200.bin", "201.bin"]          # a user slot is saved over
l.t_slot(201); assert l.t_loadslot() and raw() == b and l.t_name() == fact[120][0]
l.t_slot(200); assert l.t_loadslot() and raw() == c != a
l.t_slot(250); assert not l.t_loadslot() and not l.t_mine() and raw() == c; assert l.t_save() and l.t_slot(-1) == 250                  # chosen empty slot
os.remove("presets/200.bin"); tweak(5, .4); assert l.t_save() and l.t_slot(-1) == 200                         # a gap is used first
for i in range(400):
    tweak(BUILT[i * 7 % 300], .5)
    if not l.t_save(): break
saves = i + 1; assert len(files()) == 100 and not 200 <= l.t_slot(-1) < 300, "a full user bank must refuse and stay put"
open("presets/005.bin", "wb").write(open("presets/201.bin", "rb").read())                                     # even a stray file cannot replace a built-in
open("presets/305.bin", "wb").write(open("presets/201.bin", "rb").read())
for s, (n, r) in zip(BUILT, fact): l.t_slot(s); l.t_loadslot(); assert (l.t_name(), raw()) == (n, r), s
os.remove("presets/210.bin"); t = tweak(301, .3); l.t_fn(7); t = raw(); assert l.t_save() and l.t_slot(-1) == 210; l.t_slot(0); l.t_loadslot(); assert not l.t_layer().contents.on
l.t_slot(210); assert l.t_loadslot() and raw() == t and l.t_layer().contents.on == 1 and abs(l.t_layer().contents.mix - .7) < .01      # a layered sound comes back whole
moved = 0
for s in range(300, 400):                       # one knob moves both engines and keeps their distance; the balance steps 1 to 9
    l.t_slot(s)
    for k in (1, 2, 3, 4, 6, 8):
        l.t_loadslot(); gap = l.t_pos(1, k) - l.t_pos(0, k)
        for i in range(51): l.t_knob(k, i / 50)
        for i in range(50, 24, -1): l.t_knob(k, i / 50)
        a, b = l.t_pos(0, k), l.t_pos(1, k); assert abs(b - max(0, min(1, a + gap))) < .03 or abs(b - max(0, min(1, .5 + gap))) < .03, (s, k, a, b, gap); moved += 1
    l.t_loadslot(); assert sorted(l.t_fn(7) for _ in range(9)) == list(range(1, 10)); l.t_sub(); l.t_sub(); l.t_sub(); q = l.t_layer().contents.p
print("layers ok:", moved, "knob sweeps moved both engines together")
print("saving ok: 300 built-in sounds unchanged after", saves, "saves; 100 user slots fill in order, then saving is refused")
for i, f in enumerate(old):                     # files written by earlier versions
    shutil.copy(f, "presets/200.bin"); l.t_slot(200); print("old file", os.path.basename(f), "loads:", bool(l.t_loadslot()), l.t_name().decode(), "engine", l.t_params().contents.engine)
shutil.rmtree(d)
