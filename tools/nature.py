#!/usr/bin/env python3
"""The fifth set of recordings for RADIO: birds, rain, wind, thunder, a harp that the wind plays, a bowl, bells, a scanner and the aurora.

python3 -I tools/nature.py SOURCES core/recordings SET        as they are built in
python3 -I tools/nature.py SOURCES OUT [name ...]             some, or all, as WAV files. Needs numpy and ffmpeg with libsoxr

SOURCES has one folder for each item of archive.org, under its name there: licenses/RECORDINGS.md. As clean as they came: one of the two
microphones, a gain, and the rumble below what sings taken out. They are not tuned here: core/dial.h says how fast each one plays."""
import glob, os, subprocess, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from chamber import SR, blocks, chain, env, close, ffmpeg, flac, level
import voices
SRC, OUT = sys.argv[1:3]
def take(f, a, t, filters="highpass=f=50:p=2,", side=0):
  f = glob.glob(f"{SRC}/{f}*.flac")[0]
  r = subprocess.run(["ffmpeg", "-v", "error", "-xerror", "-ss", str(a), "-t", str(t), "-i", f, "-af", f"pan=mono|c0=c{side}," + filters + f"aresample={SR}:resampler=soxr:precision=28", "-f", "f32le", "-"], capture_output=True, check=True)
  return env(np.frombuffer(r.stdout, np.float32).astype(float), .05, .5)
def loud(x, most=.13): e = np.sort(blocks(x)); return x * min(.89 / abs(x).max(), most / np.sqrt((e[len(e) // 2:] ** 2).mean()))
HP = "highpass=f=%d:p=2,"
def owl(): return loud(chain([take("aporee_43984_50047/MIX", a, 10.2, HP % 300 + "afftdn=nr=12:nf=-62,") for a in (38.5, 106.5, 137.2, 173.6)], .8))
def harp(): return loud(take("aporee_23774_27625/The", 72, 47, HP % 560 * 2))
def rain(): return loud(take("aporee_33940_39036/pluie", 93, 45, HP % 140), .12)
def nightingale(): return loud(take("aporee_67721_78390/night", 19.5, 45, HP % 500))
def wind(): return loud(take("aporee_55329_63227/Shap", 20.3, 46, HP % 70))
def thunder(): x = loud(chain([take("aporee_19025_22067/THUNDER", 6.9, 27), take("aporee_19025_22067/THUNDER", 58.6, 20)], 1.5), .2); return np.tanh(x * 1.9) * .88
def bowl(): return loud(take("singing-bowl-meditation-in-e-cc0/Singing", 0, 46))
NEW = {"OWL": owl, "WIND HARP": harp, "RAIN": rain, "NIGHTINGALE": nightingale, "WIND": wind, "THUNDER": thunder, "BOWL": bowl, "BELLS": voices.bells, "SCANNER": voices.scanner, "AURORA": voices.aurora}      # the order is for good

if __name__ == "__main__":
  built = sys.argv[3:] == ["SET"]; rows = ["// Made by tools/nature.py: names, and lengths in samples. Where they come from: licenses/RECORDINGS.md"]; os.makedirs(OUT, exist_ok=True)
  for i, (name, make) in enumerate(NEW.items()):
    if not built and sys.argv[3:] and name not in sys.argv[3:]: continue
    t = close(make()); t = level(t) if i > 6 else t
    if built:
      b = flac(t); open(f"{OUT}/{44 + i}-{name.lower().replace(' ', '-')}.flac", "wb").write(b); rows.append(f'{{ "{name}", {len(t)}, PACKED({44 + i}) }},'); print(f"{name:12} {len(t) / SR:5.1f} s {len(b) / 1024:5.0f} KB", flush=True)
    else: ffmpeg(t, ["-c:a", "pcm_s16le", f"{OUT}/{name}.wav"]); print(f"{name:12} {len(t) / SR:5.1f} s  peak {abs(t).max():.2f}", flush=True)
  if built: open(f"{OUT}/nature.inc", "w").write("\n".join(rows) + "\n")
