#!/usr/bin/env python3
"""One kit of real drums, and clips of it: skins, wood and a shaker, from the Versilian Community Sample Library (CC0, commit 7f9e4b5).

python3 -I tools/drums.py VCSL core/recordings [WAVS]        needs numpy and ffmpeg with libsoxr. WAVS: a folder for the clips"""
import glob, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from chamber import SR, load, env, shelf, bell, lp, hp, semi, sat, put, room, level, ffmpeg, flac
V, OUT = sys.argv[1:3]; S, I = V + "/Membranophones/Struck Membranophones/", V + "/Idiophones/Struck Idiophones/"
# name, half steps, low end in dB and where, treble in dB, length in seconds, loudness, then soft, middle, hard: takes of each
KIT = [
  ("BIG", -2, 5, 52, -3, 3.2, 1, [[S + "Bass Drum 2/bassdrum_hit_mp1", S + "Bass Drum 2/bassdrum_hit_mp2"], [S + "Bass Drum 2/bassdrum_hit_mf1", S + "Bass Drum 2/bassdrum_hit_mf2"], [S + "Bass Drum 2/bassdrum_hit_f.", S + "Bass Drum 2/bassdrum_hit_ff"]]),
  ("BIG, DAMPED", 0, 4, 60, -2, 1.3, .95, [[S + f"Bass Drum 1/BDrumNew_hit_v{v}_rr{r}" for r in (1, 2)] for v in (3, 5, 7)]),
  ("LOW TOM", -4, 4, 75, -2, 1.9, .85, [[S + f"Tom 2/Mallet/TomL_HitM_v{v}_rr{r}" for r in (1, 2)] for v in (2, 3, 4)]),
  ("RIM", -3, 2, 200, -3, .8, .4, [[S + f"Tom 2/TomL_rimS_v{v}_rr{r}" for r in (1, 2)] for v in (2, 4)]),
  ("HIGH TOM", -3, 4, 95, -2, 1.6, .8, [[S + f"Tom 1/Mallet/TomH_HitM_v{v}_rr{r}" for r in (1, 2)] for v in (2, 3, 4)]),
  ("FRAME", -3, 5, 80, -2, 2.2, .8, [[S + f"Frame Drum/HDrumL_Hit_v{v}_rr{r}" for r in (1, 2)] for v in (2, 3)]),
  ("FRAME, DAMPED", -3, 4, 90, -2, .9, .65, [[S + f"Frame Drum/HDrumL_HitMuted_v{v}_rr{r}" for r in (1, 2)] for v in (2, 3)]),
  ("DARBUKA", -4, 4, 90, -3, 1, .6, [[S + f"Darbuka/Darbuka_1_hit_vl{v}_rr{r}" for r in (1, 2)] for v in (1, 2)]),
  ("CONGA", -5, 3, 140, -3, .9, .6, [[S + f"Conga/Tumba_HitN_v{v}_rr{r}" for r in (1, 2)] for v in (1, 2, 4)]),
  ("LOG", -3, 3, 160, -4, 1, .6, [[I + f"Slit Drum/LogDrum{h}_MedM_v{v}_rr1" for h in ("Lo", "Hi")] for v in (1, 2, 3)]),
  ("WOOD", -5, 2, 500, -4, .5, .35, [[I + "Woodblock/wood_click_pp_rr1", I + "Woodblock/wood_click_pp_rr2"], [I + "Woodblock/wood_click_f_rr1", I + "Woodblock/wood_click_f_rr2"]]),
  ("SHAKER", -2, 0, 400, -4, .6, .22, [[I + "Shaker, Large/LShaker_Shake1D_rr2", I + "Shaker, Large/LShaker_Shake1U_rr1"], [I + "Shaker, Large/LShaker_Hit_rr1", I + "Shaker, Large/LShaker_Hit_rr2"]]),
]
def hit(f, tune, low, at, high, long):
  x = load(glob.glob(f + "*")[0], 25); a = np.convolve(abs(x), np.ones(48) / 48, "same"); i = np.nonzero(a > .06 * a.max())[0][0]; x = x[max(0, i - 96):]      # 2 ms before it begins
  return env(shelf(bell(semi(x, tune), at, low, .8), 2500, high)[:int(long * SR)], .001, long * .5)
def kit():
  out = {}
  for name, tune, low, at, high, long, loudness, layers in KIT:
    xs = [[hit(f, tune, low, at, high, long) for f in l] for l in layers]; n = len(xs)
    for k, l in enumerate(xs):
      for j, x in enumerate(l): l[j] = sat(x * .8 / abs(x).max(), .8) * loudness * (1 if n == 1 else .4 * 2.5 ** (k / (n - 1)))      # soft ones 8 dB below hard ones
    out[name] = xs
  return out
def play(drums, hits, seconds, tune=0, seed=1):      # hits: time in seconds, drum, how hard from 0 to 1
  g = np.random.default_rng(seed); o = np.zeros(int(seconds * SR)); turn = {}
  for t, d, v in sorted(hits):
    l = drums[d]; k = min(len(l) - 1, int(v * len(l))); turn[d] = turn.get(d, 0) + 1; x = semi(l[k][turn[d] % 2], tune + .15 * g.normal())
    x = np.append(x, np.zeros(SR)); i = int((t + .004 * abs(g.normal())) * SR); m = len(x) if i + len(x) <= len(o) else len(o) - i; o[i:i + m] += x[:m] * (.75 + .5 * (v * len(l) - k))
    if i + m == len(o) and m < len(x): o[:len(x) - m] += x[m:]      # round and round
  return o
def pattern(bpm, bars):      # 12/8, slow: a heartbeat below, frame drums that answer, wood and a shaker far behind
  b = 60 / bpm / 3; h = []
  for n in range(bars):
    q = n * 12; a = lambda s, d, v: h.append(((q + s) * b, d, v))
    a(0, "BIG", .95 if n % 4 == 0 else .7); a(7, "BIG, DAMPED", .5); 
    if n % 2: a(10, "BIG, DAMPED", .35)
    a(3, "FRAME", .6); a(5, "FRAME, DAMPED", .3); a(9, "FRAME", .75 if n % 2 else .5); a(11, "FRAME, DAMPED", .3)
    if n >= 2: a(4, "CONGA", .3); a(8, "CONGA", .5); a(8.5, "CONGA", .2); a(2, "DARBUKA", .4); a(6, "DARBUKA", .7)
    if n >= 2:
      for s in range(0, 12, 1): a(s, "SHAKER", .45 if s % 3 == 0 else .15)
    if n % 2 == 1 and n >= 2: a(1, "LOG", .3); a(4, "LOG", .6); a(10, "LOG", .4); a(5.5, "WOOD", .3)
    if n % 4 == 3:
      for s, d, v in ((6, "LOW TOM", .5), (7, "LOW TOM", .6), (8, "HIGH TOM", .6), (9, "LOW TOM", .8), (10, "HIGH TOM", .7), (11, "LOW TOM", .95), (11.5, "RIM", .4)): a(s, d, v)
  return h, bars * 12 * b

# Number of the drum * 8 + how hard * 2 + the take, then where it is and how long.
def pack(d):
  at = 0; parts = []; rows = ["// Made by tools/drums.py. All hits one after another: drum * 8 + how hard * 2 + the take, first sample, samples. CC0, see licenses/RECORDINGS.md", "static const Cut kKit[] = {"]
  for i, l in enumerate(d.values()):
    for k, y in enumerate(l):
      for j, x in enumerate(y): rows.append(f"  {{ {i * 8 + k * 2 + j}, {at}, {len(x)} }},"); parts += [x, np.zeros(96)]; at += len(x) + 96
  b = flac(np.concatenate(parts)); open(OUT + "/32-drums.flac", "wb").write(b); rows.append("};")
  open(OUT + "/drums.inc", "w").write("\n".join(rows) + "\n"); print(f"{at / SR:.1f} s, {len(b) / 1024:.0f} KB"); return at

if __name__ == "__main__":
  d = kit(); pack(d)
  if len(sys.argv) < 4: sys.exit()
  WAVS = sys.argv[3]; os.makedirs(WAVS, exist_ok=True)
  def write(name, x): x = level(x); ffmpeg(x, ["-c:a", "pcm_s16le", f"{WAVS}/{name}.wav"]); print(name, round(len(x) / SR, 1))
  for name, l in d.items():
    for k, y in enumerate(l):
      x = y[0]; P = abs(np.fft.rfft(x)) ** 2; q = np.fft.rfftfreq(len(x), 1 / SR); print(f"{name:14} {k} {len(x) / SR:.2f} s  strongest {q[P.argmax()]:5.0f} Hz  below 150: {100 * P[q < 150].sum() / P.sum():3.0f} %  attack {1000 * abs(x).argmax() / SR:.0f} ms")
  print("kit", round(total, 1), "s,", sum(len(y) for l in d.values() for y in l), "hits")
  t, h = .1, []
  for name, l in d.items():
    for v in (.1, .55, .99): h.append((t, name, v)); t += .55
    t += .5
  write("drums-1-the-kit", room(play(d, h, t + 1.5), .12, 1.4, 2500, before=.008))
  h, n = pattern(58, 8); write("drums-2-slow-pattern", room(play(d, h, n), .35, 2.8, 1800, before=.02))
  h, n = pattern(50, 8); write("drums-3-same-kit-tuned-lower", room(play(d, h, n, -5), .45, 3.5, 1500, before=.03))
