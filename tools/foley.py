#!/usr/bin/env python3
"""Makes core/recordings, the recordings that are built into RADIO, from CC0 sound files.

python3 -I tools/foley.py SOURCES core/recordings [WAVS]        needs numpy and ffmpeg with libsoxr

SOURCES is a folder with the files under the names in LIST below. Where each one comes from is in licenses/RECORDINGS.md.
WAVS gets the same as WAV files, to listen to.

Each clip is mixed to one channel, freed of handling rumble, cut to its sound and brought to the same loudness; then they are
joined, and the last one goes over into the first. Packed as FLAC."""
import os, subprocess, sys, tempfile
import numpy as np

RATE = 48000
K = "kenney/"
# name, high pass in Hz, denoise, seconds of overlap (or -grid: one sound in each grid step), clips with [from, to] in seconds
LIST = [
  ("SAW", 120, 1, .04, ["Wobble 03.wav", "Wobble 01.wav", "Scrape 02.wav", "Wobble 05.wav", "Flick 04.wav", "Wobble 08.wav", "Wop 03.wav"]),
  ("HINGES", 120, 1, .03, [K + "creak_1.ogg", "Metal Hinge 1.wav", K + "door_open_1.ogg", K + "creak_2.ogg", K + "door_close_1.ogg", K + "metal_latch.ogg", "Metal Hinge 2.wav", K + "creak_3.ogg", K + "door_open_2.ogg", K + "door_close_4.ogg", "Close Drawer 1.wav", "Drawer Move.wav", K + "belt_handle_1.ogg"]),
  ("CUPS", 90, 1, -1, ["Ceramic Bowl 1.wav", K + "impact_glass_light_000.ogg", "Ceramic Bowl 2.wav", K + "impact_plate_light_001.ogg", "Ceramic Bowl 3.wav", K + "impact_glass_medium_002.ogg", "Ceramic Bowl 5.wav", K + "impact_plate_medium_000.ogg", "Cork Lid 1.wav", K + "impact_glass_light_003.ogg", "Ceramic Bowl 4.wav", K + "impact_plate_light_004.ogg", K + "impact_tin_medium_001.ogg", K + "impact_glass_heavy_001.ogg", K + "impact_plate_heavy_002.ogg", K + "impact_glass_medium_004.ogg"]),
  ("BOTTLES", 90, 1, .02, ["Plop - Sputter 1.wav", "Plop - Viscous 1.wav", "Plop - Airy 2.wav", "Plop - Sputter 3.wav", "Plop - Viscous 3.wav", "Plop - Airy 1.wav", "Plop - Sputter 2.wav", "Plop - Viscous 5.wav", "Plop - Wheeze 1.wav"]),
  ("RATCHETS", 120, 1, .02, ["Ratchet Harsh 1.wav", "Cable Coiler 3.wav", "Pipe Wrench 3.wav", "Jagged Scissors 3.wav", "Ratchet Harsh 3.wav", "Cable Coiler 1.wav", "Pipe Wrench 6.wav", "Ratchet Muted 3.wav", "Cable Coiler 5.wav", "Jagged Scissors 1.wav", "Pipe Wrench 4.wav"]),
  ("TOOLBOX", 90, 1, .08, ["Rummage 1.wav", "Shaking Box of Screws 6.wav", "Rummage 4.wav", "Shake Nail Box 4.wav"]),
  ("WATER", 60, 0, .8, ["sfx100v2_loop_water_01.ogg", "sfx100v2_loop_water_03.ogg", "loop_water_02.ogg"]),
  ("BUBBLES", 60, 0, .3, ["loop_bubbles_02.ogg", "water_drops.ogg", "loop_bubbles_1.ogg"]),
  ("CRINKLE", 160, 1, .08, ["Crinkle Plastic 10.wav", "Crinkle Plastic 2.wav", "Crinkly Plastic.wav", "Crinkle Plastic 3.wav", "Crinkle Plastic 11.wav", "Crinkle Plastic 9.wav"]),
  ("CLOTH", 120, 1, .05, ["Scratchy Fabric 2.wav", K + "cloth_1.ogg", "Course Fabric 4.wav", "Bumpy Texture 1.wav", K + "cloth_3.ogg", "Scratchy Fabric 3.wav", "Course Fabric 3.wav", K + "cloth_belt.ogg", "Ridged Texture.wav", "Course Fabric 1.wav"]),
  ("PAPER", 130, 1, .05, ["Page Turn 1.wav", "Riffle Pages 2.wav", "Floppy Paper.wav", "Riffle Turn Page 1.wav", "Page Turn 3.wav", "Cut Paper 1.wav", "Riffle Pages 3.wav", "Paper Flutter 2.wav"]),
  ("OLD RECORD", 110, 0, .5, [("Classic Record Fuzz.wav", 4, 12.5), ("I Should Clean My Records More Often.wav", 2, 10.5)]),
  ("LOCKED GROOVE", 45, 0, .3, [("Record Loop 1.wav", .1, 14.801)]),      # eight turns of a record, 1.8 s each
  ("PENCIL", 160, 1, .05, ["Mech Pencil Writing 1.wav", "Pen Cap Scribbles.wav", "Thicc Tip Writing 2.wav", "Mech Pencil Scribbles.wav"]),
  ("CUTLERY", 200, 1, .03, ["Silverware 1.wav", "Silverware Ting 1.wav", "Silverware 3.wav", "Big Knife - Scrape 4.wav", "Silverware 6.wav", "Silverware Ting 4.wav", "Silverware 2.wav", "Big Knife - Scrape 9.wav", "Silverware Ting 2.wav", "Silverware 5.wav"]),
  ("FOOTSTEPS", 50, 1, -.5, [K + f"footstep_{s}_00{i}.ogg" for s in ("wood", "snow", "concrete", "grass", "carpet") for i in range(5)]),
  ("MACHINES", 60, 0, .1, [("NazdyNate - Computer Monitor 1.wav", 0, 4), ("NazdyNate - Cell Phone 3.wav", 0, 3.5), ("NazdyNate -Computer Tower 2.wav", 0, 4), ("NazdyNate -Cell Reception 1.wav", 0, 4), ("NazdyNate - Computer Monitor 3.wav", 0, 4), ("NazdyNate -Computer Tower 4.wav", 0, 4)]),
]

def read(f, high, clean):
  a = f"highpass=f={high}:p=2" + (",afftdn=nr=10:nt=w" if clean else "")
  r = subprocess.run(["ffmpeg", "-v", "error", "-i", f, "-ac", "1", "-af", a + f",aresample={RATE}:resampler=soxr:precision=28", "-f", "f32le", "-"], capture_output=True, check=True)
  return np.frombuffer(r.stdout, np.float32).astype(float)

def blocks(x, w=480):
  n = len(x) // w
  return np.sqrt((x[:n * w].reshape(n, w) ** 2).mean(1) + 1e-14)

def cut(x, flow):      # away with the quiet ends; then as loud as the others
  e = blocks(x)
  if not flow:
    on = np.nonzero(e > e.max() * 10 ** (-32 / 20))[0]
    x = x[max(0, on[0] * 480 - 480):(on[-1] + 3) * 480]
    e = blocks(x)
  loud = np.sqrt((np.sort(e)[len(e) // 2:] ** 2).mean())      # of the louder half
  x = x * min(.12 / loud, 1.5 / abs(x).max())
  n = min(240, len(x) // 4); r = np.sin(np.linspace(0, np.pi / 2, n)) ** 2
  x[:n] *= r; x[-n:] *= r[::-1]
  return x

def station(folder, high, clean, over, clips):
  xs = []
  for c in clips:
    f, a, b = (c, 0, None) if isinstance(c, str) else c
    x = read(os.path.join(folder, f), high, clean)[int(a * RATE):int(b * RATE) if b else None]
    xs.append(cut(x, over >= .1))
  if over < 0:
    g = int(-over * RATE); t = np.zeros(g * len(xs))
    for i, x in enumerate(xs):
      x = x[:g].copy(); n = min(960, len(x)); x[-n:] *= np.linspace(1, 0, n); t[i * g:i * g + len(x)] += x / max(.3, abs(x).max())
    return t
  o = int(over * RATE); t = np.zeros(sum(len(x) - o for x in xs)); at = 0
  up = np.sin(np.linspace(0, np.pi / 2, o))
  for x in xs:
    x = x.copy(); x[:o] *= up; x[-o:] *= up[::-1]
    np.add.at(t, (at + np.arange(len(x))) % len(t), x); at += len(x) - o
  return t

def level(t):      # as All in core/stations.cc, but clicks may be rounded off more
  gain = min(4 / abs(t).max(), .13 / np.sqrt((t * t).mean())); y = abs(t * gain)
  return np.copysign(np.where(y < .45, y, .45 + .35 * np.tanh((y - .45) / .35)), t)

def ffmpeg(x, args):
  return subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(RATE), "-ac", "1", "-i", "-"] + args, input=np.rint(x * 32767).astype("<i2").tobytes(), capture_output=True, check=True).stdout

def flac(x):      # nothing is lost
  with tempfile.TemporaryDirectory() as d: ffmpeg(x, ["-c:a", "flac", "-compression_level", "12", "-fflags", "+bitexact", "-flags", "+bitexact", "-map_metadata", "-1", d + "/a.flac"]); return open(d + "/a.flac", "rb").read()

def main():
  folder, out = sys.argv[1:3]
  rows = ["// Made by tools/foley.py: names, and lengths in samples. All of it from CC0 recordings, see licenses/RECORDINGS.md"]; size = 0
  for d in sys.argv[2:4]: os.makedirs(d, exist_ok=True)
  for i, (name, *how) in enumerate(LIST):
    t = level(station(folder, *how)); n = len(t); file = f"{i:02}-{name.lower().replace(' ', '-')}.flac"
    if len(sys.argv) > 3: ffmpeg(t, ["-c:a", "pcm_s16le", f"{sys.argv[3]}/{name}.wav"])
    b = flac(t)
    open(f"{out}/{file}", "wb").write(b)
    size += len(b); print(f"{name:14} {n / RATE:5.1f} s {len(b) / 1024:5.0f} KB  rms {20 * np.log10(np.sqrt((t * t).mean())):5.1f} dB")
    rows.append(f'{{ "{name}", {n}, PACKED({i}) }},')
  open(f"{out}/list.inc", "w").write("\n".join(rows) + "\n"); print(f"{size / 1024:.0f} KB")
main()
