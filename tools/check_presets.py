"""Level the built-in presets, measure how different they are, and write presets-demo.wav.
Run on a computer with numpy: python3 tools/check_presets.py"""
import os, re, subprocess, sys, tempfile, wave
import numpy as np
from concurrent.futures import ThreadPoolExecutor
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); hdr = f"{root}/src/presets.h"
names = re.findall(r'^\{ "([^"]+)"', open(hdr).read(), re.M); N = len(names); SR = 48000
def render(*a):
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(["cc", "-O3", "-ffast-math", "-Wall", "-Wextra", "-std=gnu11", "-o", f"{d}/r", f"{root}/src/render_presets.c", *[f"{root}/src/{f}.c" for f in ("synth", "va", "fx", "perf", "grain")], "-lm"], check=True)
        cut = [N * i // 12 for i in range(13)]; mode = a[0] if a else "hold"
        def part(i): return subprocess.run([f"{d}/r", mode, str(cut[i]), str(cut[i + 1])], capture_output=True, check=True, cwd=root).stdout
        with ThreadPoolExecutor(12) as ex:
            if mode == "qa": return b"".join(ex.map(part, range(12))).decode()
            return np.frombuffer(b"".join(ex.map(part, range(12))), np.float32).reshape(N, -1, 2)
def loud(x):            # loudest 200 ms, with low frequencies counted less
    x = x.mean(1); y = np.diff(x, prepend=0) * 1.5 + x * 0.6; w = SR // 5
    c = np.cumsum(y.astype(float) ** 2); return np.sqrt((c[w:] - c[:-w]).max() / w)
def put(name, v):
    t = open(hdr).read(); s = ",".join(f"{x:.2f}f" for x in v); t, n = re.subn(name + r"\[\] = \{.*?\};", f"{name}[] = {{ {s} }};", t, flags=re.S); assert n == 1; open(hdr, "w").write(t)
F0 = 200                # the layers follow the 200 single sounds
def set_levels(v): put("factory_level", v[:F0]); put("layered_level", v[F0:])
def solo(k): return np.array([loud(x) for x in render(k)[F0:]])
lv = np.ones(N); set_levels(lv); put("layer_trim", np.clip(solo("s1") / solo("s2"), .1, 9))
for _ in range(4): lv = np.clip(lv * 0.06 / np.array([loud(x) for x in render()]), 0.2, 30); set_levels(lv)
for _ in range(4):      # slow pads grow after the note that was measured: chords must keep clear of the clipper
    pk = np.array([float(l.split()[5]) for l in render("qa").splitlines()]); x = np.where(pk > .8, pk * (1 + .3 * pk ** 6), pk); lv = np.where(pk > .8, lv * .78 / x, lv); set_levels(lv)
a = render(); assert np.isfinite(a).all() and np.abs(a).max() <= 1.001
edges = np.geomspace(40, 18000, 25); F = []; rows = []
for x in a.mean(2):             # spectrum and loudness shape over 10 time slices, pitch not removed
    fr = np.abs(np.fft.rfft(x[: len(x) // 2048 * 2048].reshape(-1, 2048) * np.hanning(2048))) ** 2; f = np.fft.rfftfreq(2048, 1 / SR)
    bands = np.array([[s[:, (f >= lo) & (f < hi)].sum(1).mean() if ((f >= lo) & (f < hi)).any() else 0 for lo, hi in zip(edges, edges[1:])] for s in np.array_split(fr, 10)])
    F.append(np.maximum(10 * np.log10(bands / bands.max() + 1e-12), -50).ravel())
    e = np.sqrt((x[: len(x) // 480 * 480].reshape(-1, 480) ** 2).mean(1)); tot = fr.sum(0)
    rows.append(((tot * f).sum() / tot.sum(), (e >= e.max() * .8).argmax() * 10, (len(e) - (e[::-1] > e.max() * .1).argmax()) * 10))
F = np.array(F); D = np.sqrt(((F[:, None] - F[None]) ** 2).mean(-1)); np.fill_diagonal(D, 99)
print(f"{'preset':20}{'bright Hz':>10}{'attack ms':>10}{'length ms':>10}{'level':>7}  nearest (dB apart)")
for i, n in enumerate(names): print(f"{i:3} {n:20}{rows[i][0]:10.0f}{rows[i][1]:10}{rows[i][2]:10}{lv[i]:7.2f}  {names[D[i].argmin()]} {D[i].min():.1f}")
print(f"closest pair {D.min():.1f} dB, median {np.median(D[D < 99]):.1f} dB, loudness spread {20*np.log10(max(map(loud,a))/min(map(loud,a))):.1f} dB, peak {np.abs(a).max():.2f}")
with wave.open(f"{root}/presets-demo.wav", "wb") as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(render("phrase").ravel(), -1, 1) * 32000).astype("<i2").tobytes())
