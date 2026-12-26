"""Play every built-in sound on a low, middle and high key and as a chord, and list anything odd. Takes about 20 s on 12 cores."""
import re, subprocess, os, tempfile, sys, statistics as st
from concurrent.futures import ThreadPoolExecutor
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); n = re.findall(r'^\{ "([^"]+)"', open(f"{root}/src/presets.h").read(), re.M); N = len(n)
with tempfile.TemporaryDirectory() as d:
    subprocess.run(["cc", "-O3", "-w", "-std=gnu11", "-o", f"{d}/r", f"{root}/src/render_presets.c", *[f"{root}/src/{f}.c" for f in ("synth", "va", "fx", "perf", "grain")], "-lm"], check=True)
    cut = [N * i // 48 for i in range(49)]
    with ThreadPoolExecutor(12) as ex: out = "".join(ex.map(lambda i: subprocess.run([f"{d}/r", "qa", str(cut[i]), str(cut[i + 1])], capture_output=True, check=True, cwd=root, text=True).stdout, range(48)))
R = [list(map(float, l.split())) for l in out.splitlines()]; assert len(R) == N and [r[0] for r in R] == list(range(N))
med = [st.median(r[i] for r in R) for i in range(1, 5)]; bad = 0
print(N, "sounds; median dB for low, middle, high, chord:", *(f"{m:.1f}" for m in med))
for r in R:
    f = [f"{w} {r[i] - med[i - 1]:+.0f} dB" for i, w in enumerate(("low", "middle", "high", "chord"), 1) if abs(r[i] - med[i - 1]) > 9]; hard = r[8] or r[9] or min(r[1:5]) < -60 or r[7] > 90
    if r[5] > .95: f.append(f"peak {r[5]:.2f}")
    if r[6] > .012: f.append(f"offset {r[6]:.3f}")
    if r[7] > 14: f.append(f"rings {r[7]:.0f} s")
    if r[8]: f.append("NOTE STUCK")
    if r[9]: f.append("NOT A NUMBER")
    bad += bool(hard)
    if f: print(f"{int(r[0]) + (100 if r[0] >= 200 else 0):4} {n[int(r[0])]:22}", ", ".join(f), "  <-- WRONG" if hard else "")
print("wrong:", bad); sys.exit(bool(bad))
