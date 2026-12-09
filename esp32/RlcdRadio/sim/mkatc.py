# A made-up air traffic control recording for the simulator: voice-like transmissions (a buzz through moving formants,
# radio bandwidth, hiss and a squelch tail) with quiet in between, as a LiveATC feed sounds. Writes out/atc.wav.
import numpy as np, wave, sys
sr = 22050
rng = np.random.default_rng(7)
total = 30.0
x = np.zeros(int(sr * total))

def resonator(sig, f, bw):
    r = np.exp(-np.pi * bw / sr); th = 2 * np.pi * f / sr
    a1, a2 = -2 * r * np.cos(th), r * r
    y = np.zeros_like(sig); y1 = y2 = 0.0
    for i, s in enumerate(sig):
        v = s - a1 * y1 - a2 * y2; y[i] = v; y2, y1 = y1, v
    return y

def transmission(start, length, pitch):
    n = int(length * sr); t = np.arange(n) / sr
    f0 = pitch * (1 + 0.08 * np.sin(2 * np.pi * 0.7 * t))
    ph = np.cumsum(2 * np.pi * f0 / sr)
    src = (np.sin(ph) > 0.92).astype(float) - 0.08  # pulse train
    # syllables: 4-6 a second, each with its own vowel
    syl = np.zeros(n); formant = np.zeros(n)
    pos = 0
    out = np.zeros(n)
    while pos < n:
        L = int(sr * rng.uniform(0.12, 0.25)); seg = slice(pos, min(n, pos + L))
        f1, f2 = rng.choice([(300, 2300), (700, 1200), (500, 1800), (400, 900), (650, 1700)])
        s = src[seg]
        v = resonator(s, f1, 90) * 0.6 + resonator(s, f2, 140) * 0.35 + resonator(s, 2600, 200) * 0.15
        env = np.sin(np.linspace(0, np.pi, len(v))) ** 0.6
        if rng.random() < 0.25: v = rng.normal(0, 1, len(v)) * 0.25  # an "s"
        out[seg] = v * env
        pos += L + int(sr * rng.uniform(0.0, 0.08))
    out = out / (np.abs(out).max() + 1e-9) * 0.5
    out += rng.normal(0, 0.03, n)  # carrier hiss
    tail = rng.normal(0, 0.12, int(0.12 * sr)) * np.linspace(1, 0, int(0.12 * sr))  # squelch tail
    a = int(start * sr)
    x[a:a + n] += out[:len(x) - a]
    b = a + n
    x[b:b + len(tail)] += tail[:max(0, len(x) - b)]

t = 0.6
plan = [(2.4, 120), (1.6, 180), (3.1, 115), (1.2, 175), (2.6, 125), (0.9, 185), (3.4, 110), (1.8, 170)]
for L, p in plan:
    transmission(t, L, p); t += L + rng.uniform(0.6, 2.2)
x += rng.normal(0, 0.004, len(x))  # line noise between
# radio bandwidth
X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / sr)
X[(f < 300) | (f > 3400)] *= 0.05
x = np.fft.irfft(X, len(x))
x = np.clip(x, -1, 1)
with wave.open(sys.argv[1] if len(sys.argv) > 1 else 'out/atc.wav', 'wb') as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr)
    w.writeframes((x * 32000).astype('<i2').tobytes())
