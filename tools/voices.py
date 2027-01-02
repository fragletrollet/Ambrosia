#!/usr/bin/env python3
"""Makes more stations for RADIO: VOICES, people from old films and from the first gramophone records, and three from
elsewhere: bells, a scanner that looks into people, and the radio waves of the aurora. All of it CC0 or public domain: licenses/RECORDINGS.md says where each comes from.

python3 -I tools/voices.py SOURCES core/recordings SET        the stations of VOICES, as they are built in
python3 -I tools/voices.py SOURCES core/recordings SOUL       those of SOUL: licenses/RECORDINGS.md
python3 -I tools/voices.py SOURCES core/recordings GOSPEL     those of GOSPEL: the same file
python3 -I tools/voices.py SOURCES OUT [name ...]             all of them, or some, as WAV files. Needs numpy and ffmpeg with libsoxr

SOURCES has one folder for each item of archive.org, under its name there. The tools come from chamber.py beside this file."""
import glob, os, subprocess, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from chamber import SR, load, norm, loud, blocks, chain, env, room, tired, lp, hp, bell, shelf, semi, put, sat, level, close, ffmpeg, flac

SRC, OUT = sys.argv[1:3]
W, M, X, G, O = (f"{SRC}/{d}/" for d in ("Red_Library_Voices_Women", "Red_Library_Voices_Men_1", "Red_Library_Voices_Mixed", "GOLD_TAPE_28_29_30_Crowds", "femaleacapellavocals"))
def get(f, a=0, b=None, high=90, clean=10):
  f = glob.glob(glob.escape(os.path.dirname(f)) + "/" + os.path.basename(f) + "*")[0]
  return env(load(f, high, clean)[int(a * SR):int(b * SR) if b else None], .02, .06)
def still(x, most=.6, under=.05):      # no silence longer than that
  e = blocks(x); e = np.convolve(e, np.ones(5) / 5, "same"); on = e > under * np.sort(e)[int(.95 * len(e))]; keep = np.zeros(len(e), bool); n = int(most * SR / 480 / 2)
  for i in np.nonzero(on)[0]: keep[max(0, i - n):i + n + 1] = True
  cut = np.nonzero(np.diff(np.r_[0, keep, 0]))[0].reshape(-1, 2); return chain([env(x[a * 480:b * 480], .01, .01) for a, b in cut], .01)
def join(*xs, over=.3): return chain([norm(x) for x in xs], over)

def breath(): return room(join(get(W + "R15-55", .45, 11), get(M + "R15-52", .15, 10.9), still(get(M + "R15-42", 4, 27), .5)), .12, 1.2, 3000, before=.01)
def whispers(): return room(join(get(M + "R21-27", 1.5, 16.6), get(G + "G28-23", 2.5, 16)), .3, 2.5, 3000)
def french(): return room(join(get(W + "R21-20", .4, 15.9), still(get(W + "R21-20", 27, 41), .8), over=.1), .1, 1.2, 3000, before=.01)
def mandarin(): return room(join(get(W + "R28-50", 4.9, 11.8), get(W + "R28-50", 21.9, 28.2), get(W + "R28-50", 38.2, 46.3), over=.2), .12, 1.5, 3000, before=.01)
def laughter(): return room(join(get(W + "R15-87", .2, 6.7), get(W + "R16-06", 0, 5), get(G + "G29-59", 53, 63)), .15, 1.8, 3000, before=.01)
def prayer(): return room(still(get(M + "R21-26", .5, 42.3), 1.1), .45, 4.5, 1600)
def murmur(): return room(join(lp(semi(get(G + "G29-47", 2.4, 20.7), -2), 2600), lp(get(G + "G29-57", 7, 22), 3000), over=2), .3, 3, 1500)
def gates(): return room(join(get(W + "R21-23", .75, 8.6), still(get(M + "R21-29", 1, 15), .9), get(W + "R21-24", .6, 6.8), over=.1), .3, 2.6, 2200, before=.05)
def siren(): return room(tired(get(O + "Follow the road", 4.2, 35, 90, 0), .1, 7), .5, 4.5, 2200)
def old(f, a, b, k=0, wet=.35):      # a gramophone record from before the first war: its own crackle stays, only the rumble goes
  return room(tired(shelf(semi(get(f, a, b, 110, 6), k), 2500, -4), .08, 9), wet, 4.5, 1500)
def castrato(): return old(SRC + "/irvinggilmore-23/54758", 29, 57.5)
def lullaby(): return old(glob.glob(SRC + "/15-carmen*")[0] + "/03", 37, 65)
def basso(): return old(SRC + "/lev-sibirjakov-26gramophonerecordings/11", 19.5, 47)
def bells(): return get(SRC + "/aporee_26388_30478/ChurchBells", 41.4, 78, 40, 0)
def scanner(): f = SRC + "/aporee_27748_31980/mrishort"; return join(get(f, 35.2, 47), get(f, 96.3, 108.6), get(f, 148.5, 158), over=.05)
def aurora():
  k = SRC + "/KeelerFenceBeverage1/"; return lp(join(get(k + "Amazing", 19, 45, 150, 0), get(SRC + "/lightning_elf_vlf_q-bursts/21Track-21", 7.5, 12, 150, 0), get(k + "Strong-Hooks", 21.5, 29, 150, 0), over=1), 9000)
def plain(f, a, b, high=100, top=6500, wet=.14, clean=8):      # sung and preached for real: only the noise a little lower and a small room, no tape that wanders
  return room(lp(get(SRC + "/" + f, a, b, high, clean), top, 3), wet, 2.2, 2200, before=.015)
def fisk(): return plain("loc-jukebox-128142-i-couldn-t-hear-nobody-pray/juke", 5, 33)
def were_you_there(): return plain("loc-jukebox-665185-were-you-there/juke", 2.8, 39)
def steal_away(): return plain("loc-jukebox-187640-steal-away/juke", .5, 36.6)
def surrender(): return plain("loc-jukebox-645400-i-surrender-all/juke", 14.6, 42, top=4200, clean=14)
def eagle(): return plain("loc-jukebox-675178-as-an-eagle-stirreth-up-her-nest/juke", 2, 33)
def train(): return plain("Rev.J.M.Gates-DeathsBlackTrainIsComing/Rev", 2, 38)
def need(): return plain("Rev.J.M.Gates-NeedOfPrayer/Rev", 46, 78)
def bessie(): return plain("loc-jukebox-674931-follow-the-deal-on-down/juke", 13, 42)
def steel(): return plain("SolHoopiisNoveltyTrio-ThreeEarlyBluesForHawaiianGuitar/Sol_Hoopiis_Novelty_Trio-Stack", 76, 105)
def morton(): return plain("78_35th-street-blues_jelly-roll-morton-morton_gbia0031612b/35th", 120, 151)
OLD = {"FISK SINGERS": fisk, "WERE YOU THERE": were_you_there, "STEAL AWAY": steal_away, "SURRENDER": surrender, "EAGLE": eagle, "BLACK TRAIN": train, "NEED OF PRAYER": need, "BESSIE": bessie, "STEEL GUITAR": steel, "JELLY ROLL": morton}
def plain(f, a, b, high=100, top=6500, wet=.14, clean=8):      # sung and preached for real: only the noise a little lower and a small room, no tape that wanders
  return room(lp(get(SRC + "/" + f, a, b, high, clean), top, 3), wet, 2.2, 2200, before=.015)
def fisk(): return plain("loc-jukebox-128142-i-couldn-t-hear-nobody-pray/juke", 5, 33)
def were_you_there(): return plain("loc-jukebox-665185-were-you-there/juke", 2.8, 39)
def steal_away(): return plain("loc-jukebox-187640-steal-away/juke", .5, 36.6)
def surrender(): return plain("loc-jukebox-645400-i-surrender-all/juke", 14.6, 42, top=4200, clean=14)
def eagle(): return plain("loc-jukebox-675178-as-an-eagle-stirreth-up-her-nest/juke", 2, 33)
def train(): return plain("Rev.J.M.Gates-DeathsBlackTrainIsComing/Rev", 2, 38)
def need(): return plain("Rev.J.M.Gates-NeedOfPrayer/Rev", 46, 78)
GOSPEL = {"FISK SINGERS": fisk, "WERE YOU THERE": were_you_there, "STEAL AWAY": steal_away, "SURRENDER": surrender, "BLACK TRAIN": train, "NEED OF PRAYER": need, "EAGLE": eagle}      # the order is for good
# SOUL: as clean as they came. Only a gain, no tape and no saturation. fs/NUMBER is a sound of freesound.org: the original (.wav), or else its preview (.ogg)
def clean(f, a, t, filters=""):
  f = sorted(glob.glob(glob.escape(f"{SRC}/{f}") + ".*"), key=lambda s: not s.endswith((".wav", ".flac")))[0]; print(f"  from {f}")
  r = subprocess.run(["ffmpeg", "-v", "error", "-xerror", "-ss", str(a), "-t", str(t), "-i", f, "-ac", "1", "-af", filters + f"aresample={SR}:resampler=soxr:precision=28", "-f", "f32le", "-"], capture_output=True, check=True)
  x = env(np.frombuffer(r.stdout, np.float32).astype(float), .03, .6); e = np.sort(blocks(x)); return x * min(.89 / abs(x).max(), .13 / np.sqrt((e[len(e) // 2:] ** 2).mean()))
def kait(): return clean("fs/817609", 0, 32.5)
def humming(): return clean("fs/816688", 0, 40.9, "highpass=90,afftdn=nr=8:nf=-55,")
def raven(): return clean("DerRabe/Rabe", 2.5, 46.5, "highpass=50,")
def courtney(): return clean("femaleacapellavocals/Show it 78 bpm", 317.5, 43, "highpass=70,aecho=.9:.35:60|97|143:.22|.16|.1,")
def slide(): return clean("fs/541082", 97, 46)
def pelleas(): return clean("pelleas_and_melisande_2307_librivox/pelleasandmelisande_4_maeterlinck_128kb", 1214, 45, "highpass=60,")
SOUL = {"KAIT": kait, "HUMMING": humming, "THE RAVEN": raven, "COURTNEY": courtney, "SLIDE GUITAR": slide, "PELLEAS": pelleas}      # the order is for good: songs count on it
STATIONS = dict(BREATH=breath, WHISPERS=whispers, FRENCH=french, MANDARIN=mandarin, LAUGHTER=laughter, PRAYER=prayer, MURMUR=murmur, GATES=gates, SIREN=siren, CASTRATO=castrato, LULLABY=lullaby, BASSO=basso, BELLS=bells, SCANNER=scanner, AURORA=aurora, **OLD)

# The third set of stations. A noisy one stands beside one that sings, as the dial lets the neighbour through.
SET = ["WHISPERS", "LULLABY", "PRAYER", "SIREN", "CASTRATO"]
def pack(names, first, file):
  rows = [f"// Made by tools/voices.py: names, and lengths in samples. Where they come from: licenses/RECORDINGS.md"]
  for i, name in enumerate(names):
    t = close(SOUL[name]()) if name in SOUL else level(close((GOSPEL.get(name) or STATIONS[name])())); b = flac(t); f = f"{first + i}-{name.lower().replace(' ', '-')}.flac"; open(f"{OUT}/{f}", "wb").write(b)
    rows.append(f'{{ "{name}", {len(t)}, PACKED({first + i}) }},'); print(f"{name:12} {len(t) / SR:5.1f} s {len(b) / 1024:5.0f} KB")
  open(f"{OUT}/{file}.inc", "w").write("\n".join(rows) + "\n")
if __name__ == "__main__":
  if sys.argv[3:] == ["SET"]: pack(SET, 33, "voices"); sys.exit()
  if sys.argv[3:] == ["SOUL"]: pack(SOUL, 38, "soul"); sys.exit()
  if sys.argv[3:] == ["GOSPEL"]: pack(GOSPEL, 66, "gospel"); sys.exit()
  os.makedirs(OUT, exist_ok=True)
  for name, make in STATIONS.items():
    if sys.argv[3:] and name not in sys.argv[3:]: continue
    t = level(close(make())); ffmpeg(t, ["-c:a", "pcm_s16le", f"{OUT}/{name}.wav"]); P = abs(np.fft.rfft(t)) ** 2; q = np.fft.rfftfreq(len(t), 1 / SR)
    print(f"{name:10} {len(t) / SR:5.1f} s  peak {abs(t).max():.2f}  <200 %.0f  200-800 %.0f  800-4000 %.0f  >4000 %.1f %%" % tuple(100 * P[(q >= a) & (q < b)].sum() / P.sum() for a, b in ((0, 200), (200, 800), (800, 4000), (4000, 24000))), flush=True)
