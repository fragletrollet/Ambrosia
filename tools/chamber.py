#!/usr/bin/env python3
"""Makes the pianos of PIANO and the second set of stations for RADIO, CHAMBER, from CC0 recordings.

python3 -I tools/chamber.py SOURCES core/recordings [WAVS] [name ...]      needs numpy and ffmpeg with libsoxr

SOURCES holds OSI (Osiris Piano), KN (VCSL, Knight upright), R2 (contrabass), NEW (cello, zither, wires), VS (VSCO 2 CE: Strings,
Percussion) and FOLEY (the files of tools/foley.py). Where each comes from: licenses/RECORDINGS.md."""
import glob, os, subprocess, sys, tempfile
import numpy as np

SR = 48000
SRC, OUT = (sys.argv[1:3] + ["", ""])[:2]
R, N, VS, FO = (SRC + d for d in ("/R2/", "/NEW/", "/VS/", "/FOLEY/"))
FINE = f"aresample={SR}:resampler=soxr:precision=28"
NAMES = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)

def load(f, high=0, clean=0):
  a = [f"highpass=f={high}"] * bool(high) + [f"afftdn=nr={clean}:nf=-70:tn=1"] * bool(clean)
  r = subprocess.run(["ffmpeg", "-v", "error", "-i", f, "-ac", "1", "-af", ",".join(a + [FINE]), "-f", "f32le", "-"], capture_output=True, check=True)
  return np.frombuffer(r.stdout, np.float32).astype(float)
def ffmpeg(x, args):
  return subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(SR), "-ac", "1", "-i", "-"] + args, input=np.rint(x * 32767).astype("<i2").tobytes(), capture_output=True, check=True).stdout

def flac(x):      # nothing is lost
  with tempfile.TemporaryDirectory() as d: ffmpeg(x, ["-c:a", "flac", "-compression_level", "12", "-fflags", "+bitexact", "-flags", "+bitexact", "-map_metadata", "-1", d + "/a.flac"]); return open(d + "/a.flac", "rb").read()

# ---- tools ----
def blocks(x, k=480): return np.sqrt((x[:len(x) // k * k].reshape(-1, k) ** 2).mean(1) + 1e-14)
def loud(x): e = np.sort(blocks(x)); return np.sqrt((e[len(e) // 2:] ** 2).mean())
def norm(x, l=.12): return x * l / loud(x)
def trim(x, th=.02): e = blocks(x); i = np.nonzero(e > e.max() * th)[0]; return x[max(0, i[0] - 1) * 480:(i[-1] + 2) * 480]
def eq(x, f): n = len(x) + 4800; q = np.fft.rfftfreq(n, 1 / SR); return np.fft.irfft(np.fft.rfft(x, n) * f(q), n)[:len(x)]
def shelf(x, f, db): a = 10 ** (db / 20); return eq(x, lambda q: np.sqrt((1 + (a * q / f) ** 2) / (1 + (q / f) ** 2)))
def lp(x, f, o=2): return eq(x, lambda q: 1 / np.sqrt(1 + (q / f) ** (2 * o)))
def hp(x, f, o=2): return eq(x, lambda q: (q / f) ** o / np.sqrt(1 + (q / f) ** (2 * o)))
def bell(x, f, db, w=1): return eq(x, lambda q: 10 ** (db / 20 * np.exp(-(np.log2(np.maximum(q, 1) / f) / w) ** 2)))
def speed(x, r):      # a tape at another speed, r a number or one for each sample: a sinc of 32 zero crossings on each side, wider where it plays faster
  p = np.cumsum(r) if np.ndim(r) else np.arange(int(len(x) / r)) * r
  p = p[p < len(x) - 3]; wide = max(1., float(np.max(r))); n = int(np.ceil(32 * wide)); y = np.concatenate([np.zeros(n), x, np.zeros(n + 1)]); o = np.empty(len(p)); k = np.arange(1 - n, n + 1)
  u = (k - np.arange(513)[:, None] / 512) / wide; h = np.sinc(u) * np.i0(10 * np.sqrt(np.maximum(0, 1 - (u / 32) ** 2))) / (np.i0(10) * wide); w = np.lib.stride_tricks.sliding_window_view(y, 2 * n)
  for a in range(0, len(p), 1 << 14):
    q = p[a:a + (1 << 14)]; i = q.astype(int); f = (q - i) * 512; j = f.astype(int); f = (f - j)[:, None]
    o[a:a + len(q)] = np.einsum("ij,ij->i", w[i + 1], h[j] * (1 - f) + h[j + 1] * f)
  return o
def semi(x, s): return speed(x, 2 ** (s / 12)) if s else x
def sat(x, d): return (np.tanh(x * d + .25) - np.tanh(.25)) / d
def env(x, a, r):
  x = x.copy(); n = min(int(a * SR), len(x) // 2); m = min(int(r * SR), len(x) // 2)
  x[:n] *= np.sin(np.linspace(0, np.pi / 2, n)) ** 2; x[-m:] *= np.cos(np.linspace(0, np.pi / 2, m)) ** 2; return x
def put(o, x, t, g=1): a = int(t * SR); x = x[:len(o) - a]; o[a:a + len(x)] += x * g
def chain(xs, over=.15):
  o = np.zeros(sum(len(x) for x in xs) + SR); p = 0
  for x in xs: put(o, x, p / SR); p += len(x) - int(over * SR)
  return o[:p + int(over * SR)]
def tired(x, much=.16, seed=3):      # a tape that wanders: semitones, root mean square. It comes back to where it began
  g = np.random.default_rng(seed); n = len(x); k = max(4, int(n / SR / .6)); f = np.fft.rfftfreq(4096); c = np.zeros(4096)
  for m in range(1, k): c += g.normal() / m ** .5 * np.sin(2 * np.pi * (m * np.arange(4096) / 4096 + g.random()))
  c *= much / c.std(); t = np.arange(n) / SR; w = np.interp(np.arange(n) * 4096 / n, np.arange(4097), np.append(c, c[0])) + .012 * np.sin(2 * np.pi * 6.1 * t)
  return speed(x, 2 ** (w / 12))
def room(x, wet=.5, t=3.5, dark=1800, seed=1, before=.03):      # a large dark hall: noise that dies away, the treble first. Round and round, so that the station has no end
  g = np.random.default_rng(seed); n = int(t * 1.2 * SR); u = np.arange(n) / SR; h = np.zeros(n)
  for f0, f1, k in ((20, 120, 1.15), (120, 400, 1), (400, 1200, .75), (1200, 4000, .42), (4000, 12000, .2)):
    b = lp(hp(g.normal(0, 1, n), f0, 2), f1, 2); b /= b.std(); h += b * 10 ** (-3 * u / (t * k)) * np.sqrt(np.log2(f1 / f0)) * (1 / np.sqrt(1 + (np.sqrt(f0 * f1) / dark) ** 2))
  h *= np.minimum(1, u / .04) ** .5; h = np.concatenate([np.zeros(int(before * SR)), h]); m = len(x)
  hh = np.zeros(max(m, len(h))); hh[:len(h)] = h; hh = hh[:len(hh) // m * m + (m if len(hh) % m else 0)] if len(hh) % m == 0 else np.pad(hh, (0, m - len(hh) % m)); hh = hh.reshape(-1, m).sum(0)
  w = np.fft.irfft(np.fft.rfft(x) * np.fft.rfft(hh), m)
  return x + wet * w * loud(x) / loud(w)
def pitch(f):      # A#0 and so on, without an octave shift
  s = f.rsplit(".", 1)[0].split("_"); k = [p for p in s if p[0] in NAMES and p[1:].lstrip("#-").isdigit()][0]
  return NAMES[k[0]] + (k[1] == "#") + 12 * (int(k[1:].lstrip("#")) + 1)

# ---- the pianos ----
def osiris():
  have = {pitch(os.path.basename(f)) + 12: f for f in glob.glob(SRC + "/OSI/UC/A/*_vl1.flac")}
  return {k: have[k] for k in sorted(have) if k <= 101 and (k - 21) % 24 in (0, 3, 7, 10, 14, 17, 20)}      # every third white key: A C E G B D F
def knight():
  have = {pitch(os.path.basename(f)) + 12: f for f in glob.glob(SRC + "/KN/Sustains/Player_vl1_rr1_*.wav")}
  return {k: have[k] for k in sorted(have) if k <= 101 and (k - 21) % 12 in (0, 4, 8)}                       # A C# F
def note(f, k, grand):
  x = load(f, 25, 8 if grand else 12); x /= abs(x).max(); e = abs(x); top = e[:SR].max(); on = np.argmax(e > .06 * top); x = x[max(0, on - 200):].copy(); x[:96] *= np.linspace(0, 1, 96)
  n = min(len(x), int(SR * np.interp(k, [21, 45, 69, 101], [10, 8.5, 6, 2.6]))); x = x[:n]
  w = np.exp(-np.arange(n) / (.027 * SR if grand else .036 * SR)); x = x * (1 - .8 * w) + lp(x, 500, 1) * .8 * w                 # more felt on the hammer
  m = np.hanning(2400); v = np.sqrt(np.convolve(x ** 2, m / m.sum(), "same")) + .012 * abs(x).max(); g = np.minimum((v / v.max()) ** -.28, 3.2); x = x * g      # as if the ear were in the piano: what dies away comes closer
  x = hp(x, 32 if k < 45 else 45)
  x = bell(bell(x, 150, -3, .9), 420, 3, .8) if grand else bell(bell(x, 170, 1, .9), 420, 3, .8)
  x = env(x, 0, min(.45 * n / SR, 3)); d = lp(x, 1300, 1)
  return x * .11 / np.sqrt((d[:int(.8 * SR)] ** 2).mean()) * np.interp(k, [21, 33, 60, 84, 101], [.85, 1, 1, .8, .6])
def tuned(x, k):      # what it is really tuned to. Two thirds of the stretch of a real piano are taken out: other oscillators have none
  p = 2 if k < 40 else 1; hz = 440 * 2 ** ((k - 69) / 12) * p; n = int(SR * (1.3 if k < 88 else .5)); y = x[2400:2400 + n]; y = y * np.hanning(len(y)); X = abs(np.fft.rfft(y, 1 << 20)); q = np.fft.rfftfreq(1 << 20, 1 / SR); m = (q > hz * 2 ** (-.05)) & (q < hz * 2 ** .05)
  return k + .67 * 12 * np.log2(q[m][np.argmax(X[m])] / hz)
def woods():      # dampers and pedal of the upright, close: four of the keys, four of the pedal
  xs = []
  for i, k in enumerate(("A1", "D#2", "G2", "C#3")): x = hp(load(f"{SRC}/KN/Releases/Player_rel_rr1_{k}.wav"), 70); e = abs(x); x = x[max(0, np.argmax(e > .1 * e.max()) - 96):][:int(.14 * SR)]; xs.append(env(x, .001, .1))
  for i in range(4): s = ("On", "Off")[i % 2]; x = trim(load(f"{SRC}/KN/Pedal/{s}/Player_Ped{s}_00{i}.wav", 55), .05)[:int(.5 * SR)]; xs.append(env(x, .002, .3))
  return [x * .3 / abs(x).max() for x in xs]
def pianos(rows):
  for name, notes in (("grand", osiris()), ("upright", knight())):
    xs = [(k, note(f, k, name == "grand")) for k, f in notes.items()]; gain = 1
    top = max(abs(x).max() for _, x in xs); gain = min(1, .95 / top)
    yield name, [(k, x * gain) for k, x in xs]
  yield "wood", list(enumerate(woods()))

# ---- the stations ----
d = lambda n, h=22: trim(load(R + n + ".wav", h))
c = lambda n, h=40: trim(load(N + n + ".wav", h))
foley = lambda f, h=90: trim(load(FO + f, h))
# BKCtbss: the names are an octave lower than they sound in the staff, as they are played. CELLO: one octave low.
BASS = {}
for f in sorted(glob.glob(VS + "Strings/Solo Contrabass/Sus*/*.wav")): BASS.setdefault(pitch(os.path.basename(f)) + 12, []).append(f)
CELLO = {}
for f in sorted(glob.glob(VS + "Strings/Cello Section/susvib/*.wav")): CELLO.setdefault(pitch(os.path.basename(f)) + 12, []).append(f)
def held(bank, k, T, seed, slow=0):      # a long note out of several takes of the nearest recordings, each a little out of tune and out of time, as a section plays. slow: printed on tape so many half steps higher
  g = np.random.default_rng(seed); o = np.zeros(int(T * SR)); near = sorted(bank, key=lambda q: (abs(q - k - slow), q))[:2]
  for j in range(4):
    q = near[0] if j < 3 else near[-1]; fs = bank[q]; x = trim(load(fs[j % len(fs)], 25), .1); x = semi(x, k - q + g.normal(0, .07)); x = norm(x[int(.15 * SR):])
    if len(x) < len(o): x = chain([env(x, .01, .4), env(x[::-1], .4, .4), env(x, .4, .4)], .4)
    put(o, env(x[:len(o)], g.uniform(.5, 1.1) * min(1, T / 5), min(1.4, T / 4)), 0, g.uniform(.7, 1))
  return norm(o)
def chord(T, basses, cellos, seed):
  o = np.zeros(int(T * SR))
  for i, k in enumerate(basses): put(o, held(BASS, k, T, seed + i, 2), 0, 1.1)
  for i, k in enumerate(cellos): put(o, bell(held(CELLO, k, T - .6, seed + 10 + i, 5), 450, -4, 1), .5, .62)
  return norm(o)
def big(x, db=16): return lp(bell(bell(bell(shelf(shelf(x, 1200, db), 2600, 7), 62, 7, .9), 120, 4, .7), 420, -7, 1), 6500)      # broad below, little throat, hair on top
def oct(x, k=33, g=.8):      # two more players below and beside: the same stroke, a little slower
  a = semi(x, -.09); b = semi(x, .11); n = min(len(a), len(b), len(x)); s = np.zeros(n + int(.03 * SR)); put(s, x[:n], 0, 1); put(s, a[:n], .013, .7); put(s, b[:n], .027, .7); return s

def contrabass():
  seq = (("db_arco_c1_ff_down", 0, 1), ("db_arco_noise_creak_1", -2, .8), ("mb_c1_up", 0, 1), ("db_arco_noise_creak_3", 0, .8), ("mb_a0_down", 0, 1), ("db_arco_noise_creak_extra_long", -5, .8), ("db_arco_c1_ff_down", -4, 1), ("db_arco_noise_creak_2", -4, .8))
  ks = (36, 34, 36, 36, 33, 31, 32, 32); xs = []
  for i, ((n, t, g), k) in enumerate(zip(seq, ks)):
    x = norm(env(oct(big(semi(d(n), t))), .03, .2)); b = held(BASS, k, len(x) / SR + .01, 40 + i); xs.append(g * x + .75 * lp(b, 320, 1)[:len(x)])
  return room(tired(sat(chain(xs, .1), 2.5), .13), .4, 2.8)
def moaning():
  xs = []
  for i, (n, s, T, k) in enumerate((("db_arco_noise_moan_long_low_to_high", -5, 6, 31), ("db_arco_noise_creak_4", -3, 9, 33), ("db_arco_noise_moan_pig_long_1", -7, 9, 29), ("db_arco_noise_high_moaning_long", -12, 8, 31))):
    x = oct(big(semi(d(n), s), 12))[:int(T * SR)]; x = norm(env(x, .05, .5)); xs.append(x + .6 * lp(held(BASS, k, len(x) / SR + .01, 60 + i), 260, 1)[:len(x)])
  return room(tired(sat(chain(xs, .2), 2.2), .18, 4), .5, 3.5)
def low_section():
  return room(tired(chain([chord(7.5, *a) for a in (((26, 38), (45, 53), 100), ((29, 36), (45, 52), 120), ((31, 38), (46, 50), 140), ((33,), (40, 48, 52), 160))], .9), .16, 5), .7, 4.2, 1500)
def cellos():
  xs = [norm(sum(env(held(CELLO, k, 8, s + j, 7), 1, 1.5) * g for j, (k, g) in enumerate(ks))) for s, ks in ((200, ((36, 1), (43, .8), (51, .6))), (220, ((36, 1), (44, .8), (48, .6))), (240, ((38, 1), (41, .8), (53, .5))))]
  return room(tired(bell(chain(xs, 1.6), 500, -4, 1), .2, 6), .8, 4.5, 1400)
def drone():      # one low D that never ends: two octaves of basses and the open string of the cellos. With KEYS it is an instrument
  n = int(14 * SR); o = np.zeros(n)
  for j, (b, k, g) in enumerate(((BASS, 26, 1), (BASS, 38, .8), (BASS, 26, .9), (CELLO, 38, .5))):
    x = held(b, k, 9.3, 300 + j); x = env(x, 1.5, 1.5)
    for r in range(2): np.add.at(o, (np.arange(len(x)) + int((j * 1.7 + r * 7) * SR)) % n, x * g)
  return room(bell(norm(o), 62, 3, .8), .5, 4, 1200)
def tail():      # the strings of a piano, long and open, and flat enough to let everything through
  x = load(SRC + "/OSI/UC-Sus/A/Piano_UC-Sus_MicA_B6_vl2.flac", 40); e = abs(x); o = max(0, np.argmax(e > .05 * e.max()) - 48); h = env(x[o:o + 3 * SR], 0, 2.6); n = 1 << 18
  q = np.fft.rfftfreq(n, 1 / SR); H = np.fft.rfft(h, n); s = np.concatenate([[0], np.cumsum(abs(H) ** 2)]); l = np.clip((q * .84 * n / SR).astype(int), 0, len(q) - 1); t = np.clip((q * 1.19 * n / SR).astype(int) + 2, 1, len(q)); s = np.sqrt((s[t] - s[l]) / (t - l))
  m = np.exp(np.log(s[(q > 150) & (q < 4000)]).mean()); return env(np.fft.irfft(H * np.clip((m / s) ** .55, .1, 12), n)[:3 * SR], 0, 2.6)
def box(x, h, dry=.2): x = np.concatenate([x, np.zeros(3 * SR)]); n = 2 * len(x); return dry * norm(x) + norm(np.fft.irfft(np.fft.rfft(x, n) * np.fft.rfft(h, n))[:len(x)])
def piano_box():
  h = tail(); w = [c("wires_dt_fx_05c", 60), c("wires_dt_fx_07c", 60)]; p = np.concatenate([env(c("cello_bbpl_" + n)[:int(s * SR)], .001, .1) for n, s in (("C2", .7), ("G2", .5), ("D3", .5), ("C2", .9))])
  k = np.zeros(4 * SR)
  for t, i in ((0, 5), (.9, 2), (1.35, 8), (2.7, 16), (3.3, 15)): put(k, norm(c(f"cello_knock_{i:02d}"), .2), t)
  return chain([box(env(w[0], .01, .1), h), box(env(w[1], .01, .1), h), box(p, h), box(k, h), box(env(norm(big(d("db_arco_noise_creak_long"))), .05, .1), h)], 2.4)
def wires():
  z = lambda n: trim(load(N + f"wires_zither_prime_zither_{n}.flac", 60)); xs = []
  for x, T in ((c("wires_dt_fx_05c", 60), 2.5), (z("a4_down_rr1"), 3.5), (c("wires_dt_fx_07c", 60), 3.5), (z("db6_mel_rr1"), 2), (c("wires_dt_gliss", 60), 5), (c("wires_dt_fx_18", 60), 2), (z("gb5_down_rr1"), 3.5), (c("wires_dt_fx_22", 60), 4)): xs.append(np.concatenate([env(norm(x[:int(T * SR)]), .002, .2), np.zeros(1200)]))
  return np.concatenate(xs)
def plucks():      # single notes of a contrabass and of cellos far back in the hall, and time to hear them go
  o = np.zeros(26 * SR); pz = {}
  for f in glob.glob(VS + "Strings/Solo Contrabass/Pizz/*.wav"): pz.setdefault(pitch(os.path.basename(f)) + 12, f)
  for t, k, g in ((.05, 26, 1), (3.2, 38, .6), (4.1, 33, .8), (7.4, 29, 1), (10.5, 41, .5), (10.9, 36, .7), (13.9, 31, 1), (17, 26, .9), (17.5, 45, .5), (20.6, 28, 1), (23.2, 40, .5)):
    q = min(pz, key=lambda p: (abs(p - k), p)); x = trim(load(pz[q], 25), .004); x = lp(shelf(x, 900, 20), 5000); put(o, semi(x / abs(x).max(), k - q), t, g)
  return room(o, .6, 4.5, 1300)
TINY = ["Click Button 2.wav", "Cork Lid 1.wav", "Flick 04.wav", "Silverware Ting 1.wav", "Ratchet Muted 3.wav", "Cut Paper 1.wav", "Pen Cap Scribbles.wav", "Jagged Scissors 1.wav", "kenney/impact_glass_light_003.ogg", "kenney/metal_latch.ogg", "kenney/impact_plate_light_004.ogg"]
def ticks():      # the shortest pieces out of things: 2 to 25 ms, from where something happens
  out = []; g = np.random.default_rng(5)
  for f in TINY:
    if not os.path.exists(FO + f): print("missing", f); continue
    x = load(FO + f, 300); e = np.convolve(abs(x), np.ones(24) / 24, "same")
    for _ in range(4):
      i = int(np.argmax(e)); n = int(g.choice([.002, .004, .008, .014, .025]) * SR); y = x[max(0, i - 20):i + n].copy(); e[max(0, i - 4000):i + 4000] = 0
      if len(y) > 60: y = y * np.exp(-np.arange(len(y)) / (len(y) / 4)); y[:8] *= np.linspace(0, 1, 8); out.append(hp(y, 500, 1) / abs(y).max())
  return out
def clicks():      # sparse: a few at a time, then nothing
  g = np.random.default_rng(11); T = ticks(); o = np.zeros(24 * SR); t = .01
  while t < 23.6:
    x = T[g.integers(len(T))]; x = semi(x, g.uniform(-3, 9)); m = int(g.choice([1, 1, 1, 2, 3, 5])); s = g.choice([.031, .0625, .125, .0208])
    for i in range(m): put(o, x, min(23.8, t + i * s), g.uniform(.15, 1) * .8 ** i)
    t += float(g.choice([.125, .25, .375, .5, 1, 1.75], p=[.28, .27, .17, .14, .1, .04]))
  return room(o, .16, 1.2, 4000, before=.01)
def pulse():      # the same pieces in step: eight bars at 120 BPM, as quiet as a clock behind a wall. SPEED follows other tempos
  g = np.random.default_rng(23); T = ticks(); o = np.zeros(16 * SR); pick = [T[i] for i in g.permutation(len(T))[:7]]; body = env(load(VS + "Percussion/bassdrum_rub3_v1.wav", 25)[SR:], .2, .3)
  for bar in range(8):
    for s in range(16):
      t = bar * 2 + s * .125
      if s in (0, 10) and (bar % 4 or s == 0): n = int(.34 * SR); u = np.arange(n) / SR; put(o, np.sin(2 * np.pi * (47 * u + 1.1 * (1 - np.exp(-u / .018)))) * np.exp(-u / .085) * np.minimum(1, u / .002), t, .85 if s == 0 else .5)
      if s % 4 == 2: put(o, pick[0], t, .5)
      if s in (4, 12): put(o, pick[1], t, .7)
      for j in range(2, 7):
        if g.random() < (.16, .12, .1, .08, .05)[j - 2]: put(o, pick[j], t + (.0625 if g.random() < .2 else 0), g.uniform(.12, .5))
  return room(o, .14, 1.4, 2500, before=.01)
def rustle():      # static, pinched: it opens for a moment, as a hand over a speaker
  g = np.random.default_rng(31); o = np.zeros(20 * SR); src = [norm(foley(f, 200)) for f in ("Classic Record Fuzz.wav", "Crinkle Plastic 2.wav", "Scratchy Fabric 2.wav", "Riffle Pages 2.wav", "NazdyNate - Cell Phone 3.wav") if os.path.exists(FO + f)]; t = .05
  while t < 19:
    x = src[g.integers(len(src))]; n = int(g.choice([.05, .12, .25, .6, 1.1]) * SR); i = g.integers(0, max(1, len(x) - n)); y = x[i:i + n]; f = g.uniform(700, 5000); y = lp(hp(y, f * .7), f * 1.5); y = env(y / (abs(y).max() + 1e-9), .004, len(y) / SR * .6)
    put(o, y, t, g.uniform(.2, 1)); t += g.choice([.1, .25, .5, 1.2, 2], p=[.3, .3, .2, .15, .05])
  return room(o, .2, 1.6, 3000, before=.01)
def deep():      # what is felt more than heard: a bass drum rubbed with a hand, the pedal of a piano, knocks on a cello
  o = np.zeros(28 * SR); rub = [load(f, 22) for f in sorted(glob.glob(VS + "Percussion/bassdrum_rub*.wav"))]
  for i, t in enumerate((0, 6.5, 14, 21)): x = trim(rub[(2, 1, 3, 2)[i]], .06); put(o, env(norm(semi(x, (-3, -2, -5, -7)[i])), .5, 1)[:int(7 * SR)], t, .8)
  for i, (t, k) in enumerate(((1.2, 5), (4.6, 2), (8.1, 8), (11.9, 16), (16.3, 5), (18.8, 15), (23.4, 2), (26.2, 8))): x = semi(c(f"cello_knock_{k:02d}"), -7); put(o, lp(bell(x / abs(x).max(), 70, 6), 900, 1), t, .9)
  return room(o, .7, 4.5, 900)
STATIONS = [("CONTRABASS", contrabass), ("MOANING BASS", moaning), ("LOW SECTION", low_section), ("DARK CELLOS", cellos), ("DRONE IN D", drone), ("PLUCKS", plucks), ("PIANO BOX", piano_box), ("WIRES", wires), ("TINY CLICKS", clicks), ("PULSE", pulse), ("RUSTLE", rustle), ("DEEP ROOM", deep)]

def level(t, rms=.13):
  e = np.sort(blocks(t)); r = np.sqrt((e[len(e) // 2:] ** 2).mean()); g = min(2.2 / abs(t).max(), rms / r); y = abs(t * g)      # of the louder half: silence stays silence
  return np.copysign(np.where(y < .45, y, .45 + .36 * np.tanh((y - .45) / .36)), t)
def close(t, s=.25):      # the end goes over into the beginning
  n = int(s * SR); a = t[:-n].copy(); w = np.sin(np.linspace(0, np.pi / 2, n)); a[:n] = a[:n] * w + t[-n:] * w[::-1]; return a

def main():
  wavs = sys.argv[3] if len(sys.argv) > 3 else None; only = sys.argv[4:]; size = 0
  if wavs: os.makedirs(wavs, exist_ok=True)
  def pack(x, file):
    nonlocal size
    b = flac(x); open(f"{OUT}/{file}", "wb").write(b); size += len(b); return len(b)
  i = 17; rows = ["// Made by tools/chamber.py: names, and lengths in samples. From CC0 recordings, see licenses/RECORDINGS.md"]; keys = ["// Made by tools/chamber.py. Each piano is one recording with its notes one after another: key, first sample, samples."]
  looped = {"DRONE IN D", "PLUCKS", "TINY CLICKS", "PULSE", "RUSTLE", "DEEP ROOM"}
  for j, (name, make) in enumerate(STATIONS):
    if not only or name in only:
      t = make(); t = level(t if name in looped else close(t)); rows.append(f'{{ "{name}", {len(t)}, PACKED({i}) }},')
      b = pack(t, f"{i}-{name.lower().replace(' ', '-')}.flac"); X = abs(np.fft.rfft(t)) ** 2; q = np.fft.rfftfreq(len(t), 1 / SR)
      print(f"{name:14} {len(t) / SR:5.1f} s {b / 1024:5.0f} KB  <40 %.0f  40-200 %.0f  200-800 %.0f  >800 %.1f %%  peak {abs(t).max():.2f}" % tuple(100 * X[(q >= a) & (q < z)].sum() / X.sum() for a, z in ((0, 40), (40, 200), (200, 800), (800, 24000))), flush=True)
      if wavs: ffmpeg(t, ["-c:a", "pcm_s16le", f"{wavs}/{name}.wav"])
    i += 1
  if not only or "PIANO" in only:
    for name, xs in pianos(rows):
      at = 0; parts = []; keys.append(f"static const Cut k{name.title()}[] = {{")
      for k, x in xs: keys.append(f"  {{ {tuned(x, k) if name != 'wood' else k:.3f}f, {at}, {len(x)} }}," if name != "wood" else f"  {{ {k}, {at}, {len(x)} }},"); parts += [x, np.zeros(960)]; at += len(x) + 960
      t = np.concatenate(parts); keys.append("};"); b = pack(t, f"{i}-piano-{name}.flac"); rows.append(f'{{ "{name.upper()}", {len(t)}, PACKED({i}) }},'); i += 1
      print(f"{name:8} {len(xs)} notes {len(t) / SR:5.0f} s {b / 1024:5.0f} KB  {len(t) * 2 / 1e6:.1f} MB  peaks", " ".join("%d:%.2f" % (k, abs(x).max()) for k, x in xs), flush=True)
      if wavs: ffmpeg(t, ["-c:a", "pcm_s16le", f"{wavs}/piano-{name}.wav"])
  if not only: open(f"{OUT}/chamber.inc", "w").write("\n".join(rows) + "\n"); open(f"{OUT}/pianos.inc", "w").write("\n".join(keys) + "\n")
  print(f"{size / 1024:.0f} KB")
if __name__ == "__main__": main()
