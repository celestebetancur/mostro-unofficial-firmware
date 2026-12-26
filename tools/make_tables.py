"""Write tables.bin: eight sounds to granulate and eight wavetables, all made here from scratch.
Layout: "MTB1", 8 x 65536 samples (C4 is middle C), then 8 tables x 16 frames x 8 octaves x 1024 samples, all 16 bit."""
import numpy as np, os
SR, N, X, C4 = 48000, 65536, 6000, 261.6256; rng = np.random.default_rng(7); M = N + X; t = np.arange(M) / SR
def saw(f, ph=0): p = np.cumsum(np.broadcast_to(f, M)) / SR + ph; h = min(60, int(18000 / np.max(f))); return sum(np.sin(2 * np.pi * k * p) / k for k in range(1, h + 1)) * .6
def shape(x, gain):                             # gain(frequency, time 0..1), applied in overlapping frames
    n = 2048; w = np.hanning(n + 1)[:n]; o = np.zeros(len(x) + n); y = np.pad(x, (0, n)); f = np.fft.rfftfreq(n, 1 / SR)
    for i in range(0, len(x), n // 4): o[i:i + n] += np.fft.irfft(np.fft.rfft(y[i:i + n] * w) * gain(f, i / len(x))) * w / 1.5
    return o[:len(x)]
VOW = np.array([[730, 1090, 2440, 3400], [530, 1840, 2480, 3500], [270, 2290, 3010, 3600], [570, 840, 2410, 3300], [300, 870, 2240, 3200], [730, 1090, 2440, 3400]], float)
def vowel(f, x):
    x = np.clip(x, 0, .9999) * 5; i = int(x); F = VOW[i] * (VOW[i + 1] / VOW[i]) ** (x - i); return sum(a / (1 + ((f - c) / b) ** 2) for a, c, b in zip((1, .55, .3, .15), F, (70, 90, 130, 180))) + .01
def noise(): return rng.standard_normal(M)
def choir(): return shape(sum(saw(C4 * (1 + d + .004 * np.sin(2 * np.pi * v * t + d * 900)), d * 77) for d, v in ((-.006, 4.7), (-.002, 5.3), (.003, 5.0), (.007, 5.6))), lambda f, x: vowel(f, x))
def strings(): return shape(sum(saw(C4 * m * (1 + d), d * 99) for m in (1, .5) for d in (-.008, -.003, .004, .009)), lambda f, x: 1 / (1 + (f / (900 + 3500 * np.sin(np.pi * x) ** 2)) ** 3))
def bells():
    y = np.zeros(M)
    for k, (at, m) in enumerate(((0, 1), (.21, 2), (.42, 1.5), (.63, 1), (.84, 3), (1.05, 2), (1.26, 1))):
        a = int(at * SR); u = t[:M - a]
        for r, g, d in ((.5, .5, 1.1), (1, 1, .9), (1.19, .5, .6), (1.5, .4, .6), (2, .6, .5), (2.51, .35, .35), (3.01, .3, .3), (4.1, .2, .2), (5.43, .12, .12)): y[a:] += g * np.sin(2 * np.pi * C4 * m * r * u + k) * np.exp(-u / d) * np.minimum(1, u * 900)
    return y
def plucks():
    y = np.zeros(M)
    for at, m in ((0, 1), (.17, 1.5), (.34, 2), (.51, 1), (.68, .5), (.85, 1.5), (1.02, 2), (1.19, 1)):
        a = int(at * SR); d = SR / (C4 * m); L = int(d); b = rng.uniform(-1, 1, L); o = np.empty(M - a)
        for i in range(0, len(o), L): o[i:i + L] = b[:len(o[i:i + L])]; b = .5 * (b + np.roll(b, 1)) * .994
        y[a:] += np.interp(np.arange(len(o)) * L / d, np.arange(len(o)), o)
    return y
def breath(): return shape(noise(), lambda f, x: sum(np.exp(-((f - C4 * k) / (14 + 5 * k)) ** 2) / k for k in range(1, 9)) + .02 * (f > 2000) * (.5 + .5 * np.sin(2 * np.pi * 2 * x)))
def water():
    y = np.zeros(M); sc = [1, 1.2, 1.5, 1.8, 2, 2.4, 3, 3.6, 4, 6]
    for _ in range(90):
        a = rng.integers(0, M - 200); u = t[:M - a]; f = C4 * rng.choice(sc); y[a:] += rng.uniform(.2, 1) * np.sin(2 * np.pi * f * (u + .02 * (1 - np.exp(-u * 60)))) * np.exp(-u * rng.uniform(12, 60)) * np.minimum(1, u * 2000)
    return y
def rhythm():
    y = np.zeros(M); st = N // 8; w = noise()
    for i in range(9):
        a = i * st; u = t[:M - a]; n = w[:M - a]; hi = np.diff(n, prepend=0)
        if i % 4 == 0: y[a:] += 1.6 * np.sin(2 * np.pi * (48 * u + 7 * (1 - np.exp(-u * 32)))) * np.exp(-u * 9)
        if i % 4 == 2: y[a:] += .5 * n * np.exp(-u * 18) + .6 * np.sin(2 * np.pi * 190 * u) * np.exp(-u * 22)
        y[a:] += .25 * hi * np.exp(-u * (70 if i % 2 else 30))
    return y
def speech():
    seg = np.repeat(rng.uniform(0, 1, 14), M // 14 + 1)[:M]; amp = np.repeat(rng.choice([.25, 1, 1, .8], 14), M // 14 + 1)[:M]; amp = np.convolve(amp, np.hanning(900) / 450, "same")
    v = shape(saw(C4 / 2 * (1 + .06 * np.sin(2 * np.pi * 1.5 * t))), lambda f, x: vowel(f, seg[min(M - 1, int(x * M))])); s = shape(noise(), lambda f, x: 1.0 * (f > 3500) * (f < 9000)); return (v / v.std() + (amp < .6) * s / s.std() * .8) * amp
def loop(y):                                    # the end fades into what comes before the start, so it wraps without a click
    y = y - y.mean(); w = np.linspace(0, 1, X); o = y[X:].copy(); o[-X:] = o[-X:] * np.sqrt(1 - w) + y[:X] * np.sqrt(w); o /= o.std(); return np.tanh(o * .22 * 1.2) / 1.2
grains = np.stack([loop(f()) for f in (choir, strings, bells, plucks, breath, water, rhythm, speech)])
Z = 4096; p = np.arange(Z) / Z
def spec(h, ph=None): k = np.arange(1, len(h) + 1); return (np.asarray(h)[:, None] * np.sin(2 * np.pi * k[:, None] * p + (0 if ph is None else ph[:, None]))).sum(0)
def classic(x):
    k = np.arange(1, 441.); sine = (k == 1) * 1.; tri = (k % 2) / k ** 2 * np.where(k % 4 == 1, 1, -1); sw = 1 / k; sq = (k % 2) / k; s = [sine, tri, sw, sq]; i = min(2, int(x * 3)); m = x * 3 - i; return spec(s[i] * (1 - m) + s[i + 1] * m)
def pwm(x): w = .5 - .47 * x; return np.where(p < w, 1 - w, -w)
def vocal(x): k = np.arange(1, 121.); return spec(vowel(k * 110, x) / k ** .3)
def sync(x): m = p * (1 + 6 * x); return (2 * (m % 1) - 1) * np.minimum(1, (1 - p) * 8)
def fm(x): return np.sin(2 * np.pi * p + 7 * x ** 1.4 * np.sin(2 * np.pi * 2 * p)) + .3 * np.sin(2 * np.pi * p)
key = [rng.uniform(0, 1, 64) ** 3 / np.arange(1, 65) ** .45 for _ in range(6)]; [k.__setitem__(0, .7) for k in key]
def digital(x): i = min(4, int(x * 5)); m = x * 5 - i; return spec(key[i] * (1 - m) + key[i + 1] * m)
def peak(x): k = np.arange(1, 65.); c = 1 + 30 * x ** 1.3; return spec(np.exp(-((k - c) / (.6 + .06 * c)) ** 2) + .35 * (k == 1) + .12 / k)
def metal(x): return np.sin(2 * np.pi * (.1 + (.18 + 2.2 * x) * np.sin(2 * np.pi * p) + .25 * x * np.sin(2 * np.pi * 7 * p)))
T = np.zeros((8, 16, 8, 1024))
for a, f in enumerate((classic, pwm, vocal, sync, fm, digital, peak, metal)):
    for b in range(16):
        F = np.fft.rfft(f(b / 15)); F[0] = 0; e = np.sqrt((np.abs(F[1:441]) ** 2).sum() * 2) / Z
        for o in range(8): G = np.zeros(513, complex); h = 440 >> o; G[1:h + 1] = F[1:h + 1] * np.cos(np.pi / 2 * np.arange(h) / h * .8); T[a, b, o] = np.fft.irfft(G * 1024 / Z) / e * .16
print("grain rms", grains.std(1).round(2), "peak", np.abs(grains).max(1).round(2)); print("wave peak", np.abs(T).max((1, 2, 3)).round(2))
q = lambda x: (np.clip(x, -1, 1) * 32700).round().astype("<i2").tobytes()
with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../tables.bin"), "wb") as w: w.write(b"MTB1" + q(grains) + q(T))
