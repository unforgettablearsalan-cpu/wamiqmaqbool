# Score and sound for the glass film. Everything is synthesised here; times come from src/story.h.
# usage: python3 sound.py out.wav
import re, sys, os, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__))
story = open(os.path.join(HERE, 'src/story.h')).read()
T = {k: float(re.search(k + r'=([\d.]+)f', story).group(1)) for k in ('CLICK_T', 'HUSH', 'LIT', 'PART', 'SNAP', 'TITLE')}
SR, DUR, B = 48000, 20.0, .625
N = int(SR * DUR); rng = np.random.default_rng(11)
hz = lambda m: 440 * 2 ** ((m - 69) / 12)
ax = lambda d: np.arange(int(d * SR)) / SR
mus, fx, bed = (np.zeros((N, 2)) for _ in range(3))
send = np.zeros((N, 2))                      # to the reverb

def put(buf, at, s, g=1., pan=0., rev=0.):
    i = int(round(at * SR)); s = s[max(0, -i):]; i = max(0, i); m = min(len(s), N - i)
    if m <= 0: return
    p = np.asarray(pan)[:m] if np.ndim(pan) else pan
    st = np.stack([s[:m] * np.cos((p + 1) * np.pi / 4), s[:m] * np.sin((p + 1) * np.pi / 4)], 1) * g
    buf[i:i + m] += st; send[i:i + m] += st * rev

def band(n, lo, hi):
    X = np.fft.rfft(rng.standard_normal(n)); f = np.fft.rfftfreq(n, 1 / SR)
    X *= 1 / (1 + (lo / np.maximum(f, 1)) ** 4) / (1 + (f / hi) ** 4); y = np.fft.irfft(X, n); return y / np.abs(y).max()
def fade(x, a, r): d = x[-1] + 1 / SR; return np.minimum(1, x / a) * np.minimum(1, np.maximum(0, d - x) / r)

# --- glass instruments
def pluck(m, d=2.2, v=1.):                   # struck glass: a clean tone and two bent partials
    x = ax(d); f = hz(m); y = np.zeros(len(x))
    for k, a, q in [(1, 1, 2.6), (2.76, .34 * v, 5), (5.40, .15 * v, 9), (8.93, .05 * v, 15)]:
        if f * k < 15000: y += a * np.sin(2 * np.pi * f * k * x + rng.random() * 6) * np.exp(-x * q)
    return y * (1 - np.exp(-x / .0012)) * np.minimum(1, (d - x) / .1)
def bowed(m, d, a=.8, r=1.):                 # wet finger on the rim of a glass
    x = ax(d); f = hz(m); vib = 1.4 * np.sin(2 * np.pi * 4.6 * x + 1) * np.minimum(1, x / 1.5)
    y = np.zeros(len(x))
    for k, g in [(1, 1), (2, .28), (3, .12), (4.02, .05)]:
        for c in (-3, 3): y += g * np.sin(2 * np.pi * f * k * 2 ** (c / 1200) * x + vib * k * .5 + rng.random() * 6)
    return (y * .5 + band(len(x), f * .98, f * 1.02) * .10) * fade(x, a, r) * (1 + .12 * np.sin(2 * np.pi * .7 * x))
def pad(ms, d, a, r):
    L = sum(bowed(m, d, a, r) for m in ms); return L / len(ms)
def bass(m, d, v=1.):
    x = ax(d); f = hz(m) * (1 + 1.2 * np.exp(-x / .028)); y = np.sin(2 * np.pi * np.cumsum(f) / SR)
    return np.tanh((y + .22 * np.sin(4 * np.pi * np.cumsum(f) / SR)) * 1.5) * np.exp(-x * 1.5 / d) * fade(x, .004, .15) * v
def kick():
    x = ax(.34); return np.sin(2 * np.pi * np.cumsum(46 + 95 * np.exp(-x / .026)) / SR) * np.exp(-x / .10) + band(len(x), 1500, 6000) * np.exp(-x / .003) * .16
def tick(): x = ax(.03); return band(len(x), 5500, 12000) * np.exp(-x / .004)

# --- score: A minor to F, G, resolving on C
put(mus, 0, bowed(57, 2.7, .25, .5), .10, -.2, .6); put(mus, .3, bowed(64, 2.2, .7, .5), .06, .3, .7)
x = ax(T['HUSH']); put(mus, 0, (np.sin(2 * np.pi * hz(33) * x) + .5 * np.sin(2 * np.pi * hz(45) * x) + .16 * np.sin(2 * np.pi * hz(52) * x)) * np.minimum(1, x / .3) * np.minimum(1, (T['HUSH'] - x) / .012) * (.7 + .3 * np.minimum(1, x / 6)), .10)
put(mus, T['CLICK_T'], pluck(81, 2.6), .20, .1, .7)
seq = [57, 64, 69, 72, 71, 64, 72, 76,  53, 60, 69, 72, 76, 69, 77, 79]      # climbs with the spark
t, k = 2.5, 0
while t < T['HUSH'] - .01:
    step = B / 2 if t < 6.25 else B / 4
    u = (t - 2.5) / 6.9; m = seq[k % 16] + (12 if t >= 6.25 else 0)
    put(mus, t, pluck(m, 1.4, .5 + .6 * u), .075 + .07 * u, .55 * np.sin(k * 1.9), .45)
    if t + B / 4 < T['HUSH']: put(mus, t + (B / 4 if t < 6.25 else 0), tick(), .035 + .03 * u, -.4 if k & 1 else .4, .1)
    t += step; k += 1
for i, tt in enumerate(np.arange(3.75, T['HUSH'] - .1, 2 * B)): put(mus, tt, kick(), .20 + .03 * i, 0, .04)
put(mus, 2.5, pad([57, 64, 69], 3.9, .8, .4), .16, 0, .5); put(mus, 6.25, pad([53, 60, 69, 76], 3.12, .5, .01), .20, 0, .5)
x = ax(1.25); put(mus, T['HUSH'] - 1.25, band(len(x), 700, 7000) * (x / 1.25) ** 3 * np.minimum(1, (1.25 - x) / .006), .10, 0, .2)   # riser
# the light comes on
t0 = T['LIT']
put(mus, t0, kick(), .55, 0, .1); put(mus, t0, bass(33, 2.4), .34); put(mus, t0, pad([57, 64, 69, 72, 76], 3.4, .03, 1.6), .42, 0, .7)
for m, d, p in [(88, 0, .2), (81, .02, -.3), (93, .04, .4), (76, .06, -.1)]: put(mus, t0 + d, pluck(m, 3.4, .9), .17, p, .9)
for i, m in enumerate([76, 81, 84, 88]): put(mus, t0 + (i * 2 + 2) * B / 2, pluck(m, 2.4, .5), .085, .5 * (-1) ** i, .8)
put(mus, 11.25, bass(29, 1.6), .20); put(mus, 11.25, pad([53, 60, 65, 69], 2.3, .5, .5), .22, 0, .7)
for i, m in enumerate([84, 81, 89, 88, 93]): put(mus, 11.875 + i * B / 2, pluck(m, 1.6, .4), .06, .6 * (-1) ** i, .9)
# snap, then home
t1 = T['SNAP']
put(mus, t1, kick(), .50, 0, .08); put(mus, t1, bass(31, 1.4), .32); put(mus, t1, pad([55, 62, 67, 71, 74], 1.7, .02, .5), .34, 0, .6); put(mus, t1, pluck(83, 2.6), .15, .2, .8)
t2 = T['TITLE']
put(mus, t2, kick(), .34, 0, .08); put(mus, t2, bass(36, 2.6), .30); put(mus, t2, pad([60, 64, 67, 72, 76], 2.9, .10, .8), .36, 0, .7)
for i, m in enumerate([84, 88, 91, 96]): put(mus, t2 + i * B, pluck(m, 2.8, .6), .11 - .012 * i, .45 * (-1) ** i, .9)
put(mus, 17.5, bass(29, 1.3), .20); put(mus, 17.5, pad([57, 60, 65, 72], 1.6, .2, .5), .24, 0, .7); put(mus, 17.5, pluck(89, 2.2, .5), .09, -.3, .9)
put(mus, 18.75, bass(36, 1.2), .20); put(mus, 18.75, pad([60, 64, 67, 76], 1.25, .10, .5), .28, 0, .8); put(mus, 18.75, pluck(100, 1.25, .5), .10, .2, .9)

# --- foley
def hit(fs, dec, nz, d=.3):
    x = ax(d); return sum(a * np.sin(2 * np.pi * f * x + .3) * np.exp(-x / (dec * (700 / f) ** .5)) for f, a in fs) + nz * band(len(x), 1500, 9000) * np.exp(-x / .0016)
c = T['CLICK_T']
put(fx, c - .062, hit([(3100, .5), (5200, .3)], .004, .8), .10, -.05); put(fx, c, hit([(2350, .45), (3870, .32), (6100, .2), (910, .35), (205, .75)], .016, 1.), .50, -.05, .12); put(fx, c + .009, hit([(2900, .4), (4700, .3)], .008, .6), .16, .05)
def shimmer(d, lo, hi, seed=0):              # the spark: airy glass, sliding up
    x = ax(d); u = x / d; f = lo * (hi / lo) ** u; ph = 2 * np.pi * np.cumsum(f) / SR
    y = sum(a * np.sin(ph * k + s) for k, a, s in [(1, .6, 0), (2.76, .3, 1), (5.4, .13, 2)]) * (.6 + .4 * np.sin(2 * np.pi * 23 * x + seed))
    return (y * .35 + band(len(x), 4000, 11000) * .5) * np.sin(np.pi * np.clip(u, 0, 1)) ** .8
for a, d, lo, hi, g, p0, p1 in [(c + .01, 1.24, 500, 900, .055, .3, -.1), (2.5, 3.7, 620, 1500, .050, -.4, .2), (6.25, 1.85, 1300, 1900, .060, -.6, .6), (8.125, 1.22, 1500, 3000, .065, .6, 0)]:
    s = shimmer(d, lo, hi, a); put(fx, a, s, g, np.linspace(p0, p1, len(s)), .5)
for a, m, g in [(5.9, 98, .06), (6.1, 101, .06), (7.95, 103, .07), (8.9, 105, .06), (9.2, 108, .07)]: put(fx, a, pluck(m, .5, 1.), g, .2, .5)
x = ax(1.1); put(fx, t0 - .004, band(len(x), 90, 700) * np.exp(-x / .28) * (1 - np.exp(-x / .015)), .20, 0, .3)       # bulb blooms
for i, a in enumerate([.02, .10, .17, .27, .36, .45]):                                                                 # parts let go
    x = ax(.32); put(fx, T['PART'] + a, band(len(x), 500, 4200) * np.sin(np.pi * x / .32) ** 2, .045, .6 * (-1) ** i, .4); put(fx, T['PART'] + a, hit([(1900 + 270 * i, .5), (4100, .3)], .006, .5, .1), .05, .6 * (-1) ** i, .4)
x = ax(.42); put(fx, t1 - .42, band(len(x), 400, 6000) * (x / .42) ** 3.2 * np.minimum(1, (.42 - x) / .004), .17, 0, .1)   # reverse breath
for i, a in enumerate([-.034, -.021, -.012, 0, .006, .015]): put(fx, t1 + a, hit([(1500 + 330 * i, .5), (3600 + 210 * i, .35), (240, .5)], .012, 1.), .16 if i != 3 else .42, .5 * (-1) ** i * (i != 3), .2)
x = ax(1.8); put(fx, t1, sum(a * np.sin(2 * np.pi * f * x) * np.exp(-x * q) for f, a, q in [(523, .5, 3), (1443, .35, 4.5), (2824, .22, 7), (4670, .10, 11)]), .13, 0, .5)   # brass rings

# --- room: silent in the hush
t = np.arange(N) / SR
room = np.stack([band(N, 60, 420), band(N, 60, 420)], 1) * .012 + np.stack([band(N, 1200, 6000), band(N, 1200, 6000)], 1) * (.0012 + .0022 * np.clip((t - T['LIT']) / .5, 0, 1))[:, None]
bed += room
n = int(2.8 * SR); x = ax(2.8); ir = np.stack([band(n, 220, 6500) * np.exp(-x / .60) for _ in range(2)], 1); ir[:int(.014 * SR)] = 0; ir /= np.sqrt((ir ** 2).sum(0))
M = N + n; wet = np.stack([np.fft.irfft(np.fft.rfft(send[:, q], M) * np.fft.rfft(ir[:, q], M), M)[:N] for q in (0, 1)], 1)
gate = 1 - np.clip((t - T['HUSH']) / .05, 0, 1) * (t < T['LIT'] - .003)
dip = 1 - .82 * np.clip((t - (T['SNAP'] - .62)) / .12, 0, 1) * (t < T['SNAP'] - .002)
out = (mus + wet * .55) * (gate * dip)[:, None] + fx * gate[:, None] + bed * gate[:, None]
out *= (np.minimum(1, t / .04) * np.clip((DUR - t) / .5, 0, 1) ** .7)[:, None]
out = np.tanh(out / np.abs(out).max() * 1.7) / np.tanh(1.7) * .84
w = wave.open(sys.argv[1], 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((out * 32767).astype('<i2').tobytes()); w.close()
r = lambda a, b: 20 * np.log10(np.sqrt((out[int(a * SR):int(b * SR)] ** 2).mean()) + 1e-9)
print('level dB:', {f'{a:g}-{b:g}': round(r(a, b), 1) for a, b in [(0, 1.2), (1.25, 2.5), (2.5, 6.25), (6.25, 9.37), (9.45, 9.99), (10, 11), (11, 13.1), (13.2, 13.6), (13.75, 15), (15, 17.5), (17.5, 19.5)]})
X = np.abs(np.fft.rfft(out.mean(1))) ** 2; f = np.fft.rfftfreq(N, 1 / SR); print('bands dB:', {k: round(10 * np.log10(X[(f >= a) & (f < b)].sum() / X.sum()), 1) for k, a, b in [('20-120', 20, 120), ('120-500', 120, 500), ('500-2k', 500, 2000), ('2k-8k', 2000, 8000), ('8k+', 8000, 20000)]})
