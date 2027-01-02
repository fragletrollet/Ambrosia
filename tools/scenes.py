#!/usr/bin/env python3
"""The sixth set of recordings for RADIO: four cellos, the sea in an organ, a pine, a ship, waves, birds, rain, trees, a fire and a brook.

python3 -I tools/scenes.py SOURCES core/recordings SET        as they are built in
python3 -I tools/scenes.py SOURCES OUT [name ...]             some, or all, as WAV files. Needs numpy and ffmpeg with libsoxr

SOURCES has one folder for each item of archive.org, under its name there: licenses/RECORDINGS.md. One of the two channels, a gain, and the
rumble below the music taken out. They are not tuned here: core/dial.h says how fast each one plays."""
import glob, os, subprocess, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from chamber import SR, blocks, env, close, ffmpeg, flac, level, lp, put, room
SRC, OUT = sys.argv[1:3]
def take(f, a, b, high=40, more="", side=0, ends=(.05, .6)):
  f = glob.glob(f"{SRC}/{glob.escape(f.split('/')[0])}/{f.split('/')[1]}*")[0]
  r = subprocess.run(["ffmpeg", "-v", "error", "-xerror", "-ss", str(a), "-t", str(round(b - a, 3)), "-i", f, "-af", f"pan=mono|c0=c{side},highpass=f={high}:p=2,{more}aresample={SR}:resampler=soxr:precision=28", "-f", "f32le", "-"], capture_output=True, check=True)
  x = np.frombuffer(r.stdout, np.float32).astype(float); return env(x, *ends) if ends else x
def loud(x, most=.13): e = np.sort(blocks(x)); return x * min(.89 / abs(x).max(), most / np.sqrt((e[len(e) // 2:] ** 2).mean()))
def round_(f, a, t, high, more="", over=3):      # weather has no beginning: the end runs over into the beginning
  x = take(f, a, a + t + over, high, more, ends=None); n = over * SR; u = np.linspace(0, np.pi / 2, n); y = x[:len(x) - n].copy(); y[:n] = y[:n] * np.sin(u) + x[len(x) - n:] * np.cos(u); return level(y, .11)      # single drops and crackles are rounded, so that the rest is not too soft
def four(): return loud(take("2021-04-03-celloquartetabout-whale/2", 1005.1, 1048.6))
def sea(): return loud(take("aporee_51403_58658/seaorgan", 205, 249, 50))
def pine(): return loud(take("aporee_52449_59938/cellotree2", 99.7, 145.1, 45))
def horn():      # three blasts from a ship, far out
  o = np.zeros(33 * SR)
  for i, (a, b, g) in enumerate(((108.2, 112, 1), (112.5, 116.3, .8), (116.9, 121, .9))): x = take("aporee_61190_70385/a", a, b, 60, ends=(.15, .5)); put(o, x, (.5, 10.5, 21.5)[i], g)
  x = loud(room(lp(o, 1100, 1), .6, 5, 1100)); w = round_("aporee_64626_74583/a", 120, 33, 60); return x + .2 * w[:len(x)]
def waves(): return round_("aporee_64133_73981/a", 49, 45, 110, "lowpass=f=9000:p=1,")
def surf(): return round_("aporee_64626_74583/a", 37, 45, 60)
def birds(): return round_("aporee_54486_62318/a", 69, 45, 250, "treble=g=-4:f=5000,")
def leaves(): return round_("aporee_66409_76780/a", 73, 44, 130)
def roof(): return round_("aporee_51783_60423/a", 65, 44, 120)
def trees(): return round_("aporee_64964_75029/a", 166, 45, 90)
def fire(): return round_("aporee_60408_69386/a", 25, 44, 200, "treble=g=-5:f=5000,")
def brook(): return round_("aporee_21935_25485/a", 46, 45, 180)
NEW = {"FOUR CELLOS": four, "SEA ORGAN": sea, "PINE TREE": pine, "HORN": horn, "WAVES": waves, "SURF": surf, "BIRDS": birds, "LEAVES": leaves, "ROOF": roof, "TREES": trees, "FIRE": fire, "BROOK": brook}      # the order is for good
FIRST = 54

if __name__ == "__main__":
  built = sys.argv[3:] == ["SET"]; rows = ["// Made by tools/scenes.py: names, and lengths in samples. Where they come from: licenses/RECORDINGS.md"]; os.makedirs(OUT, exist_ok=True)
  for i, (name, make) in enumerate(NEW.items()):
    if not built and sys.argv[3:] and name not in sys.argv[3:]: continue
    t = close(make())
    if built:
      b = flac(t); open(f"{OUT}/{FIRST + i}-{name.lower().replace(' ', '-')}.flac", "wb").write(b); rows.append(f'{{ "{name}", {len(t)}, PACKED({FIRST + i}) }},'); print(f"{name:12} {len(t) / SR:5.1f} s {len(b) / 1024:5.0f} KB", flush=True)
    else: ffmpeg(t, ["-c:a", "pcm_s16le", f"{OUT}/{name}.wav"]); print(f"{name:12} {len(t) / SR:5.1f} s  peak {abs(t).max():.2f}  level {20 * np.log10(np.sqrt((t ** 2).mean())):.0f} dB", flush=True)
  if built: open(f"{OUT}/scenes.inc", "w").write("\n".join(rows) + "\n")
