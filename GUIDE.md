# Ambrosia 0.36, a sixteen-voice synthesizer plugin

A software version of a DIY hardware synth, so that it can be played before the boards exist.
It is built on open-source code by Emilie Gillet. It is not a Mutable Instruments product.
Source code: https://github.com/fragletrollet/Ambrosia

## Install on Windows (64 bit)
1. Unzip `Ambrosia-0.36.0-windows.zip`.
2. Copy the whole folder `Ambrosia.vst3` to `C:\Program Files\Common Files\VST3`.
3. Rescan plugins in your music program. It is listed as **Ambrosia**, maker Unknown Cause.

`Ambrosia.exe` is the same instrument without a music program. The file is not signed, so Windows may warn about it.

## Install on a Mac (macOS 11 or newer, Intel and Apple silicon)
**The easy way: the installer**
1. Close your music program and double-click `Ambrosia-0.36.0-mac-installer.pkg`. The file is not signed with a paid Apple certificate, so macOS stops it. Click Done.
2. Open System Settings > Privacy & Security, scroll down, and click Open Anyway beside the name of the file. Confirm with your password.
3. The installer opens. Click through it. Customize lets you leave out the VST3, the Audio Unit or the program.
4. Start the music program. If Ambrosia isn't there, rescan the plugins.

Everything goes into your own home folder, and nothing more needs to be unblocked. The program without a host is in `Applications` in your home folder.

**By hand: the zip**
1. Unzip `Ambrosia-0.36.0-mac.zip`.
2. In Finder choose Go > Go to Folder and type `~/Library/Audio/Plug-Ins`.
3. Copy `Ambrosia.vst3` to the folder `VST3`, and `Ambrosia.component` to `Components` (Logic and GarageBand use that one).
4. The files are not signed by Apple, so macOS blocks them. Open Terminal and paste this line:
   `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Ambrosia.vst3 ~/Library/Audio/Plug-Ins/Components/Ambrosia.component`
   Without Terminal: start the music program, let it be blocked, then System Settings > Privacy & Security > Open Anyway.
5. Restart the music program and rescan.

To build it on your own Mac instead: `./build-mac.sh install`. Files built on the same Mac are not blocked.

## Controls
| Action | Result |
|---|---|
| Drag up or down, mouse wheel | Sets a knob or slider. Shift: fine. Double-click: default |
| PAGE | Next page of the current section |
| MENU | Map of the 16 sections. MENU again or display knob 1: next section. Knob 2: page. PAGE or click: open |
| Display knobs 1 to 4 | The parameter printed above each. Values can also be dragged on the display |
| LOAD, SAVE | Press again: sequencer |
| COPY, PASTE, CLEAR, UNDO | Held step, bar or pattern. UNDO: 100 levels |
| VOICE / MASTER | EQ per voice of the part, or EQ of the main mix |
| HELP | Tooltips. On TYPE, MODE, MODEL and stations: the whole list with its modes, current choice in yellow. SETUP, display knob 4 |

- A control has the name of the parameter it sets.
- EFFECTS: six knobs, AMOUNT, TIME, FEEDBACK, TONE, PITCH and MIX. The display shows the exact parameter of the selected algorithm.
- A dark LED ring: no function in the current setting.
- The version number is printed under the display, right of AMBROSIA.

## Signal path
Per voice: OSC A, OSC B > MIX / RM > RESONATOR > FILTER 2 > VOICE EQ > FOLD / DRIVE > FILTER 1 > POST VCA > AMP > PAN. Per instrument: dry bus, FX1, FX2 > MASTER EQ > VOLUME.

## Modulation
**Inputs on the panel**: MOD and FM (OSC), VCA CV (MIX / RM), MOD (FILTER), ENV and MOD (AMP). Each is an attenuverter, -100 to +100 %, with three slots. SLOT selects the slot; the three lights show the sources.

**SOURCE** sets a section to source select mode: depth knobs choose the source. In EFFECTS, EQ and MODULATOR every knob can be assigned this way, except SHIFT of the LFOs; right-drag or Ctrl-drag sets the depth. EFFECTS: PAGE reaches the parameters without a knob. ENV 1 to 3, MOD and LFO assign themselves to the last touched input; MOD and LFO step to the next number when pressed again.

| Colour | Source |
|---|---|
| Teal | Envelope |
| Pink | MOD 1, MOD 2 |
| Blue | LFO 1 to 4 |
| Amber | Velocity, key, wheel, pressure, follower, random, sequencer, oscillator, CRACKLE |

**MATRIX**: 32 lines per part. Display knob 1: line, 2: source, 3: destination, 4: depth. Press knob 2 or 3 for the list by section. SOURCE and TO can also be set by touching the control on the panel. X clears a line. Lines with the same destination are summed.
- PANEL lines are the slots of the panel inputs.
- A depth can be a destination (group LINES, or the depth knob itself): base depth + modulation, limited to +/-100 %. A line cannot modulate itself; closed loops are ignored.
- Rate: 4 kHz. Slot 1 of FM and VCA CV: 48 kHz if the source is an oscillator.
- FX1, FX2 and the MASTER EQ have one instance. Per-voice sources are read from the last triggered voice.
- **CRACKLE** (source): random pulses of decaying density after note on. Velocity raises the density.

### ENVELOPES
Three per voice. ENV 1 is normalled to AMP, ENV 2 to FILTER. LEVEL scales the output.

| TYPE | Sliders 1 to 6 | Knobs |
|---|---|---|
| ADSR | ATTACK, DECAY, SUSTAIN, RELEASE, DELAY, HOLD | 1, 2, 4: curve |
| MULTISTAGE | 1 to 6 segments. RAMP: time. STEP, HOLD: level | RAMP: curve or end level. STEP: portamento. HOLD: time |
| FUNCTION GEN | TIME, SLOPE, SHAPE, SMOOTHNESS, ATTENUATION, MODE | None |
| RADAR | TIME (0.1 to 25.6 s), SHAPE, WARP, BEND, VARIATION, MODE | None |

- MULTISTAGE: LOOP FROM and LOOP TO repeat a range of segments while the gate is high.
- RADAR curves: BOUNCE, IRREGULAR, GATES, REVERSE, RINGING, RIPPLE, STEPS, STICK-SLIP, crossfaded at the boundaries. STEPS gives a minor chord at FM = +71 % (24 semitones).
- MODE: GATED, ONE SHOT, LOOP.

### MODULATOR
The buttons MOD and LFO select the modulator; pressed again, the next one. The light shows the number: green 1, yellow 2, red 3, blue 4.

MOD 1 and MOD 2: one instance per voice. LFO 1 to 4: one instance per part, free-running; RESTART: phase reset at each note. LEVEL: output level ahead of all destinations. SYNC: 8 bars to 1/32. RANGE off: 0.02 to 20 Hz, on: 1 Hz to 1 kHz. CYCLE off: one cycle per note (MOD 1, MOD 2).

| TYPE | SHAPE | SLOPE | SMOOTHNESS |
|---|---|---|---|
| FUNCTION GEN | Curvature | Rise / fall ratio | Low-pass / wavefolder |
| S&H | LOOP, probability of repeating the last 8 values | DISTRIBUTION | SLEW / DROOP |
| 1/F NOISE | ROUGHNESS, gain of octaves 2 to 4 | SKEW | Low-pass / wavefolder |
| PENDULUM (driven, damped) | DRIVE, periodic to chaotic | BIAS, constant torque | Low-pass / wavefolder |
| BURST | PULSES, 1 to 12 | ACCELERATION | PULSE SHAPE |
| DAMPED OSC | CYCLES per period, 1 to 16 | DECAY | Low-pass / wavefolder |
| TRIPLE SINE (1 : 1.035 : 0.519) | SINES 2 + 3, level | SKEW | NOISE, level |

INPUT (S&H, DAMPED OSC) selects the sampled or exciting source. Default: internal noise, internal impulses. TRIPLE SINE has a period of 3.6 s to 1 h.

## OSC A, OSC B
MODEL: teal bank (1 to 8), pink bank (9 to 16), amber bank (17 to 24), then WAV PLAYER, PIANO and ADDITIVE.
- **MODELS = CLEAN**: 16 of 24 models at double sample rate, FM at 192 kHz, TIMBRE and MORPH up to 24 kHz. **ORIGINAL**: not band-limited; default for songs from 0.13 and earlier.
- **WAVES** (model WAVETABLE) **= CLEAN**: band-limited. HARMONICS: bank 1 to 8 (FACTORY 1 to 3, PULSE, VOWELS, ORGAN, SYNC, FM), TIMBRE: X, MORPH: Y in the 8 x 8 bank. User banks: 64 waves of 256 samples, mono, 16 bit , folder `Waves`. Stored in songs and setups, not in sounds.

**FM, AM and ring modulation at audio rate** (slot 1, source OSC A or OSC B)
- FM: phase modulation by a modulated delay of the output. Index up to about 7 for a sine, constant over pitch, reduced below about 190 Hz. Valid for all 24 models. A source that modulates itself gives feedback.
- VCA CV: amplitude modulation; at LEVEL = 0, ring modulation.
- Other sources: pitch modulation, 48 x FM^2 semitones at full scale.
- With FM above 0, note onsets are delayed by up to 10 ms at low pitch.

### WAV PLAYER
Two players per instrument, heard by all voices and parts.

| Control | Function |
|---|---|
| HARMONICS | Station. 1 wheel click or 6 px of drag per station. SHIFT: between stations. Inner half: clean. Outer half: crossfade to the adjacent station with low-pass; between two stations without weather, the weather of the bank (`kScenes`, `core/dial.h`) is mixed in at up to -6 dB |
| TIMBRE | START |
| MORPH | TUNING. Centre, +/-10 %: clean. Left or right: static, then crossfade to the previous or next station. Ends: that station without static |
| FREQUENCY | Playback speed |
| BANK (page MAIN) | First station of a bank |
| FOLDER (page MAIN) | BUILT-IN, EARLIER SET or a WAV folder. EARLIER SET: 10 to 53 stations, used by seven factory sounds, some setups and older songs; the 46-station set has static between stations. Turning FOLDER replaces it with BUILT-IN |
| RADIO NO. | Player 1 or 2 |
| PLAYBACK | FREE-RUNNING; TRIG, LOOP; TRIG, ONE-SHOT; TRIG, ONSET (starts at the strongest transient within 0.5 s of START) |
| DIAL | MASTER: the last note sets station, start and speed. SLAVE: does not |
| KEY TRACK | Keyboard sets the speed. C4 = 1x |

| Bank | Stations |
|---|---|
| LP, RADIO | 1 VINYL, 2 CHOIR, 3 SHORTWAVE, 4 NUMBERS, 5 STATIC, 6 OLD RECORD, 7 SCANNER, 8 LOCKED GROOVE, 9 AURORA, 10 MACHINES |
| BELLS, HORN | 11 BOWL, 12 HORN, 13 BELLS, 14 PINE TREE, 15 SLIDE GUITAR, 16 SEA ORGAN, 17 ICE |
| VOICES | 18 HUMMING, 19 KAIT, 20 WHISPERS, 21 COURTNEY, 22 CASTRATO, 23 PRAYER, 24 SIREN, 25 THE RAVEN, 26 LULLABY, 27 PELLEAS |
| GOSPEL | 28 FISK SINGERS, 29 EAGLE, 30 WERE YOU THERE, 31 BLACK TRAIN, 32 STEAL AWAY, 33 NEED OF PRAYER, 34 SURRENDER |
| FIRE, WATER | 35 FIRE, 36 EMBERS, 37 FIRE 2, 38 WIND HARP, 39 RAIN, 40 LEAVES, 41 ROOF, 42 RAIN 2, 43 BROOK, 44 WATER, 45 BUBBLES, 46 WAVES |
| CHAMBER | 47 DARK CELLOS, 48 FOUR CELLOS, 49 CONTRABASS, 50 TINY CLICKS, 51 LOW SECTION, 52 PIANO BOX, 53 DEEP ROOM, 54 PLUCKS, 55 WIRES, 56 RUSTLE, 57 MOANING BASS, 58 PULSE, 59 DRONE IN D |
| WIND, BIRDS | 60 NIGHTINGALE, 61 WIND, 62 OWL, 63 TREES, 64 BIRDS, 65 WIND 2, 66 THUNDER, 67 SURF |
| WOOD, CLAY | 68 FOOTSTEPS, 69 WOOD, 70 SAW, 71 CUPS, 72 HINGES, 73 CLAY, 74 BOTTLES, 75 CUTLERY |
| PAPER, METAL | 76 PAPER, 77 TOOLBOX, 78 CRINKLE, 79 CLOCKWORK, 80 CLOTH, 81 RATCHETS, 82 PENCIL |

- Most pitched stations are resampled to A4 = 440 Hz and to the notes of A minor or G major; exceptions: BELLS (G minor), SURRENDER (A major). The display shows the key. Recordings without a pitch play at their own speed. In SEA ORGAN single pipes are up to a quarter tone off. Table: `core/dial.h`.
- Lossy source files: FISK SINGERS, EAGLE, WERE YOU THERE, STEAL AWAY, SURRENDER (MP3 of the Library of Congress), PELLEAS (MP3), WATER, BUBBLES, 3 of the 11 clicks in TINY CLICKS, parts of PULSE, CUPS, HINGES, CLOTH and FOOTSTEPS (Ogg Vorbis), possibly 4.5 s of AURORA. All others: WAV or FLAC.
- RAIN 2 and WIND 2: synthesized. FIRE 2: a second fire recording.
- User stations: WAV files in folder `Radio` or a subfolder, 32 files per folder, any sample rate, 8 to 32 bit, stereo summed to mono. RAW files: 44.1 kHz, mono, 16 bit. Total length 11.7 min; the longest files are truncated. Songs and setups store file names, sounds do not.
- Built-in recordings: FLAC, about 290 MB of RAM when used. Performers and licences: `licenses/`.

### PIANO
GRAND, UPRIGHT, TAPE GRAND (recorded at higher speed, played back 3 to 9 semitones down) or DRUMS. Polyphonic samples, 29 MB of RAM when used.

| Control | GRAND, UPRIGHT, TAPE GRAND | DRUMS |
|---|---|---|
| HARMONICS | WOW/FLUTTER, with hiss and dropouts | The same |
| TIMBRE | TILT | TILT |
| MORPH | MECHANICS, damper and pedal noise level | DECAY |

- RELEASE of ENV 1 sets the damper time.
- DRUMS, C4 to B4: BIG, BIG DAMPED, LOW TOM, RIM, HIGH TOM, FRAME, FRAME DAMPED, DARBUKA, CONGA, LOG, WOOD, SHAKER. Up to 3 velocity layers, 2 alternating samples. Other octaves: speed x 2 per octave.
- Source: Versilian Community Sample Library, CC0.

### ADDITIVE
Up to 512 sine partials (additive synthesis).

| Control | Function |
|---|---|
| HARMONICS | CHORD: OCTAVES, FIFTHS, OPEN, MINOR 9, MAJOR 9 |
| TIMBRE | CUTOFF of a 48 dB/octave low-pass |
| MORPH | CONVERGENCE of the partials from the harmonic series to the chord. 2.6 s from C4 up, 8 s from C2 down |
| SPECTRAL AM | Depth of a travelling amplitude modulation across the partials, excited at note on |
| AM RATE | Its speed |

WAV PLAYER, PIANO and ADDITIVE cannot be selected by a parameter lock.

## RESONATOR
MENU > RESONATOR. Modal or waveguide resonator per voice. Tracks pitch.

| Parameter | Function |
|---|---|
| TYPE | OFF, WOOD BAR, CLAY POT, METAL PLATE, STEEL STRING (2 strings), TINE (clamped bar), BOWED STRING |
| MIX | Input to output |
| TUNE | -24 to +24 semitones |
| DECAY | 50 % = nominal decay of the material |
| STRIKE | Excitation level at note on, scaled by AMP VEL. BOWED STRING: PRESSURE |
| HARDNESS | Bandwidth of the excitation. BOWED STRING: BOW NOISE |
| POSITION | Point of excitation |
| DEVIATION | Random offset of the mode frequencies, per voice. BOWED STRING: INSTABILITY |

STRIKE = 0: excited by the oscillators only. A, B and RM LEVEL = 0: excited by the strike only. In BOWED STRING, ENV 1 also controls the bow.

## FILTER
- **FILTER 1**: continuous low-pass, band-pass, high-pass. Self-oscillation above RESO 90 %.
- **FILTER 2**: digital, one per voice, before the voice EQ. LDR PHASER: eight all-pass stages in four unequal pairs (193, 447, 1042, 2410 Hz), swept +/-1.3 octaves by an asymmetric LFO, one LFO per part. RATE 0.05 to 6 Hz. MIX / FDBK: 0 to 50 % sets the mix, the full range sets the feedback, 0.72 at 100 %.
- **SPECTRAL LP** (FILTER 2): 48 dB/octave low-pass and spectral AM in 40 bands, 30 Hz to 19.7 kHz. SPECTRAL AM: depth, excited at note on, scaled by velocity. CUTOFF: 40 Hz to 20 kHz, then BYPASS. Latency 0.8 ms.
- **FOLD / DRIVE**: wavefolder and input gain.
- **DRY MIX**: crossfade from the output (0 %) to the input (100 %) of FILTER 1, phase-aligned. MODE = band-pass: complete notch at the cutoff when DRY MIX = 1 / (1 + k), k = damping; 45 % at RESO 10 %. Low-pass and high-pass: dip near the cutoff, deeper with RESO. In the vactrol circuits with a filter, the mix is before the VCA.

## AMP
TYPE: ENVELOPE (VCA; RESPONSE: exponential to linear), VACTROL, FOLLOWER (envelope follower on OSC B), COMPRESS (RESPONSE: threshold).

**VACTROL**

| CIRCUIT | Controls |
|---|---|
| GENERIC LPG | Generic vactrol model |
| DIODE LPG | Gain and cutoff |
| DIODE VCA | Gain. FILTER 1 remains active |
| DIODE VCF | Cutoff, from FREQUENCY, MOD and KEY. Gain follows the envelope |

- Two light-dependent resistors, resonance with a diode limiter. Self-oscillation from RESO 60 %. High DRIVE suppresses the resonance; both are equal near RESO 80 %, DRIVE 70 %.
- STRIKE: impulse to the cells at note on, scaled by velocity. MATERIAL: decay and damping. MEMORY: dependence of the decay on previous light. RESPONSE: decay time.
- FOLLOWER (source) is the conductance of the cells.
- The suffix V1 marks an earlier revision of the circuit.

**OUTPUT LEVEL**: SOUND LEVEL, -15 to +15 dB, is stored in the sound. PART LEVEL is not.

## EFFECTS
Two units, FX1 and FX2, run simultaneously. The buttons FX1 and FX2 select the unit for editing. TYPE selects the algorithm, MODE its variant. The light shows the position in the list: green, yellow, red, blue, violet, cyan, white. Off: BYPASS, or no MODE. A knob with a dark ring has no function with the selected algorithm.

| Unit | TYPE | MODE |
|---|---|---|
| FX1 | GRANULAR | BRIGHT, COLD, SUNNY, SCORCHED |
| FX1 | DELAY | SSB ECHO, WAVEGUIDE, MULTITAP, REVERSE SHIFT |
| FX1 | VINYL | LP 33, GRAMOPHONE 78 |
| FX1 | LO-FI | MP3, GSM PHONE, GSM BUZZ, SSB RADIO |
| FX1 | PITCH BEND | TREMOLO ARM, SAMPLER, TAPE DROOP, PITCH FALL |
| FX1 | TAPE | 1 DECK, 2 DECKS, WIRE RECORDER, TAPE LOOP |
| FX2 | REVERB | LONG REVERB, SWELL REVERB, BRONZE PLATE, MOD HALL |
| FX2 | PITCH REVERB | SHIMMER UP, SHIMMER DOWN, DETUNE HALL, SPECTRAL |
| FX2 | DIFFUSE DELAY | None |
| FX2 | SPRING REVERB | 12 SPRINGS, 4 SPRINGS 30MS, 4 SPRINGS 35MS, 8 SPRINGS |
| Both | BYPASS | |

**ROUTING**
- GOES TO: FX1 or FX2, per part. FX SEND: crossfade from dry to effects bus, per part.
- ORDER: FX1 > FX2 or FX2 > FX1. INTO FX2 (or INTO FX1): send from the first unit to the second; the remainder goes to the mix. 0 % = parallel.
- A part routed to the second unit bypasses the first.

**Parameters**

| Algorithm | AMOUNT | TIME | FEEDBACK | TONE | PITCH | FREEZE | TRIG | Display only |
|---|---|---|---|---|---|---|---|---|
| GRANULAR | DENSITY | TIME | FEEDBACK | None | PITCH | FREEZE | TRIG | SIZE; SHAPE; REVERB |
| REVERSE SHIFT | REVERSE MIX | DELAY, 0 to 6 s | DECAY, 0.5 to 200 s | HF DECAY | PITCH | FREEZE | RETRIGGER | SEGMENT; CROSSFADE |
| REVERB, PITCH REVERB | DIFFUSION | PRE-DELAY, 0 to 500 ms | DECAY | HF DECAY | SHIFT per pass (SHIMMER, DETUNE HALL) | FREEZE | CLEAR | SIZE; ER / TAIL |
| SPECTRAL | PHASE NOISE | PRE-DELAY, 0 to 500 ms | DECAY | HF DECAY | PITCH | FREEZE | CLEAR | BIN SPREAD; GATE / ATTACK, to 3 s |
| DIFFUSE DELAY | DIFFUSION per pass | DELAY, 0.23 to 1.4 s | DECAY | HF DECAY | None | FREEZE | CLEAR | DIFFUSE MIX; PRE-DELAY, 0 to 500 ms |
| SPRING REVERB | STRING MIX | PRE-DELAY, 0 to 500 ms | SPRING DECAY | TILT | INTERVAL | FREEZE | IMPULSE | STRING DECAY; BUZZ; SHIFT FDBK |
| SSB ECHO | DRIVE | DELAY, 0.5 ms to 2.5 s or 1/32 to 1 bar | FEEDBACK, 0 to 112 % | HIGH CUT | FREQ SHIFT, +/-1000 Hz | FREEZE | SELF-OSC | LOW CUT; REVERB |
| WAVEGUIDE | DRIVE | DELAY, 1 period to 0.9 s | DECAY, 90 % and above = infinite | PEAK GAIN | TUNE | FREEZE | SELF-OSC | PEAK FREQ; REVERB |
| MULTITAP | DETUNE, 0 to 7 semitones | DELAY, to 2.5 s | FEEDBACK | TILT | FREQ SHIFT | FREEZE | SELF-OSC | TAPS, 2 to 12; DIFFUSION; REVERB |
| VINYL | DAMAGE | WARP | None | WEAR | PITCH | LOCK GROOVE | BRAKE | CLICK LENGTH; TRACKING; RESONANCE, HORN |
| LO-FI | DAMAGE | FRAME ERRORS, BIT ERRORS, GSM BURSTS, TUNE OFFSET | None | TILT | PITCH | BUFFER LOOP | STUTTER, CALL | FAULT LENGTH; DRIVE; BAND LOSS, SPEAKERPHONE, BUZZ LEVEL, STATIC; CABINET |
| PITCH BEND | BEND DEPTH | BEND TIME | REVERB TIME | TILT | PITCH | FREEZE | PITCH DROP | VIBRATO; DISTORTION; REVERB |
| TAPE | REC LEVEL | WOW PERIOD | None | HF LOSS | SPEED, x 0.25 to x 4 | LOOP | BRAKE | WOW/FLUTTER; HISS; REVERB |
| TAPE LOOP | GEN LOSS | LOOP LENGTH, 0.9 to 5.2 s | REPEATS | TILT | SPEED | LOOP | ERASE | WOW/FLUTTER; HISS; REVERB |

- Pages PARAMETERS 1 and 2 have all columns of the table. Page PARAMETERS 3 has the remaining parameters, among them TILT, WIDTH, MOD DEPTH, DETUNE, SYNC, L/R SHIFT, HARMONICS, TAP SLOPE, HISS, FLUTTER and BRAKE TIME. GRANULAR: page RANDOMIZE, attenurandomizers of TIME, SIZE, SHAPE and PITCH.
- SSB ECHO: single-sideband frequency shifter in the feedback path. A partial at f is at f + n x FREQ SHIFT after n passes. L/R SHIFT: EQUAL, OPPOSITE or DUAL (both sidebands).
- WAVEGUIDE: six delay lines tuned to the last notes of the parts routed to the unit. HARMONICS = ODD: inverted half-period loop.
- SPRING REVERB: ten strings, tuned to the last notes of the parts routed to the unit, in parallel with the tank.
- REVERSE SHIFT: reverb into two reverse pitch shifters.
- TAPE records signal, reverb and hiss, then plays at SPEED. All three change pitch and duration together.
- VINYL: defects are fixed to the rotation angle. Latency of MP3: 21 to 85 ms, GSM PHONE: 21 ms.
- TRIG in GRANULAR: press = manual grain trigger, hold 1.5 s = latched, SIZE at maximum = tap tempo. Not stored in the song.
- TYPE cannot be locked to a step. MODE can, where it is not a separate program.
- All noise is synthesized.

## SEQUENCER
Signal flow: steps + FILL > ARP > CHANCE > RANDOM > JITTER > voices. 8 parts, 16 patterns, 1 to 64 steps per part.

| Control | Function |
|---|---|
| Step 1 to 16 | Click: on, one-shot, off. Right-click or click on the number: hold. Shift: several steps |
| Held step | Every knob sets a parameter lock. Limit: 256 per part and pattern |
| TRIG | Layer: ALL, AMP (ENV 1), FILTER (ENV 2), MOD (ENV 3, modulators). Red: set. Green: other layers only. Yellow: one-shot |
| LENGTH, RATE | Steps and clock division per part, 1/1 to 1/32 |
| FILL, MAP X, MAP Y | Density and map position of pattern-map triggers on empty steps. RHYTHM: KICK, SNARE, HAT, BERNOULLI |
| CHANCE | Probability that a note is played. ELSE: what is played otherwise |
| RANDOM, SPREAD, BIAS, STEPS | Transposition range, distribution width, distribution skew, allowed scale degrees |
| JITTER | Random timing deviation |
| DEJA VU | Probability of repeating earlier random values. Centre: locked loop |
| SEQ / MIDI | Input of CHANCE, RANDOM, JITTER and DEJA VU |
| SWING | Delay of every second step |
| PATTERN | 1 to 4. 5 to 16: click the pattern name on the display |
| REC | Stopped: step input. Running: records notes and knob movements |
| PLAY/STOP | Starts and stops. Start re-arms one-shots |

- Held step, display pages: NOTE, VELOCITY, LENGTH, WHEN; CHORD 2 to 4, MICROTIMING (-50 to +50 %). A lock has VALUE, RANDOM (+/- %) and WHEN.
- WHEN: ALWAYS, a probability, a position in a loop (`1 OF 4`), or the result of ELSE.
- Not lockable: TEMPO, VOLUME, VOICES, RATE, LENGTH.
- CLOCK: HOST or INTERNAL. The standalone program uses INTERNAL.
- Parameter locks are stored in setups and songs, not in sounds.

## SETUP
- PART / HELP: click a part, or press step 1 to 8 = select. Shift + click = mute or unmute; the selection stays. A muted part has the label MUTED. Knobs: PART, PART LEVEL, VOICES, HELP.
- POLYPHONY: POLY, UNISON, MONO; DETUNE; ALL VOICES 16, 24 or 32 (POLY parts get 1, 1.5 or 2 x VOICES). ACTIVE: sounding voices. PEAK: maximum in the last 10 s. CPU load scales with the number of voices.
- MIDI: channel, bend range, wheel to filter.
- VOICE TRIM: PAN, TUNE and CUTOFF offset for each of the 16 voices. Voices 17 to 32 use the trims of 1 to 16.

## SOUNDS
- **SOUND**: one part with effects and master EQ. Effects and master EQ are only applied when loaded to part 1. **SETUP**: all parts, patterns and effects.
- BROWSER (strip above the panel): name of the sound of the selected part or of the setup, previous / next, REVERT. BROWSER opens three columns:
  - Collections, FAVOURITES and USER first. Tabs SOUNDS and SETUPS.
  - Names. Click: load. Star: FAVOURITES. Arrow keys: previous / next. Search covers names, collections, modules and stations.
  - Signal path of the loaded sound. Click a module: all sounds with it. User files: RENAME, DELETE. DELETE needs a second press and moves the file to the folder `Deleted`.
- INIT SOUND: sound Init on the selected part; patterns stay. INIT SETUP: all parts, patterns and effects as in a new instance. REVERT restores the state before INIT.
- REVERT: the state before the first load since the browser was opened. Changes made after that load are discarded.
- The browser adds 47 mm to the panel height. If the music program does not resize the window, it covers the top of the panel.
- LOAD: display knob 2 selects, user files first. Knob 3: COLLECTION. Knob 4: UNDO, 30 levels.
- PATCH BAY: one technique per sound, depth on the mod wheel. INTO SINES: ENV 3 crossfades from a recording to ADDITIVE.
- SOUND LEVEL of the factory sounds: loudness matched to about 2 dB.
- SAVE: type a name or use knobs 2 and 3, store with knob 4 or Enter. An existing name needs a second press; the previous file is kept as `.old`.
- Folder: `Documents\Ambrosia` (Windows), `~/Library/Audio/Presets/Unknown Cause/Ambrosia` (Mac). Plain text, identical on both systems. To open it: LOAD, PAGE three times, display knob 1.
- The standalone program restores `Last session.ambsetup`. FAVOURITES are stored in `Favourites.txt`.

### FRAME
Interpolation between the current state (0 %) and a second state (100 %).

| Parameter | Function |
|---|---|
| WHAT, TO | Second state: SETUP, SOUND, the sound of a part, or THIS ONE (copy of the current state) |
| FRAME | Position. Lockable, and a matrix destination |
| STEPS | MORPH: patterns and tempo are interpolated. FIXED: patterns of the current state |
| TUNING | IN KEY: key changes along the circle of fifths, one note at a time, for steps, oscillator intervals and RESONATOR TUNE. TAPE: both states glide to a common pitch. OFF: no correction |

- Continuous parameters are interpolated. Different models are rendered in parallel in the same voice and crossfaded before the filter. CPU load increases.
- Played keys, DRUMS and WAV PLAYER are not affected by TUNING.
- Edits at 0 or 100 % change that state. Between them, both change in proportion to proximity.
- 9 factory setups have two states (the last 9 in the SETUP list, "Humming to Courtney" to "Pine tree to chiptune"). Load one, press PLAY, turn FRAME or the mod wheel. SEQUENCER CLOCK is INTERNAL in these, since the tempo is interpolated too.
- OFF is only available for morphs made without a tuning.
- User wavetables and station lists of the second state are not loaded.

## Keyboard input
- Host: MIDI notes, velocity, pitch bend, wheel, pressure, sustain.
- Standalone: all MIDI inputs, hot-plug within 3 s. Computer keys A W S E D F T G Y H U J K O L P = C upwards, Z and X = octave.

## Compatibility
- Songs, setups and sounds from earlier versions load with unchanged values. Display names changed after 0.13; parameters, order and stored values did not.
- Songs from before two effects: the effect is in FX1 or FX2 according to its algorithm, the other unit is BYPASS.
- Host automation names FX A and FX B are the two parameter sets. FX A is FX1 unless an earlier song has a reverb in it.
- BARBER-POLE and FORMANT of FILTER 2 remain in songs and sounds that use them. They are not in the TYPE list.
- Songs from 0.9 and 0.10: STEPS become a pattern; RANDOM and DRUMS become FILL, RANDOM and DEJA VU with different notes. Automation of single steps has no effect. Files saved by 0.36 do not load correctly in 0.10.

## What is original, what is modelled
| Part | Source |
|---|---|
| Oscillators, Streams functions, Stages and Tides envelopes, Tides modulators, granular effects | Original MIT-licensed code by Emilie Gillet |
| Random sequences | Original MIT-licensed code by Emilie Gillet |
| Drum map | Original GPL3-licensed code and data by Emilie Gillet |
| Multiplier, ADSR, voice EQ, voice allocation | Written for this project, meant for the hardware too |
| Drive and wavefolder | Curves taken from a circuit simulation of voice card revision A |
| Filter | Two-pole model, damping fitted to the same simulation |
| VCAs, output equaliser | Ideal models, without noise, bleed or component spread |

Nothing has been compared with real analog hardware, because none exists yet.

## Not in this version
The CV/gate jacks.

## Folders
- `core/`: sound engine without plugin code, 48 kHz in blocks of 12.
  It is meant to be shared with the hardware, whose firmware is not written yet.
- `model/`: the analog parts, only for the plugin
- `core/gpl/`: the drum map, the only GPL3 code
- `overlay/`: four corrected or adapted files that replace the originals
- `plugin/`: plugin and panel. The panel picture and positions are made by `tools/make_panel.py` from the approved drawing.
- `test/`: `render.cc` plays every model, sound and setup; `seq.cc` checks sequencer timing; `fuzz.cc` turns every knob at random;
  `radio.cc` checks the recordings on the dial and WAV folders; `piano.cc` PIANO, DRUMS and the recordings; `shoal.cc` the additive oscillator; `vactrol.cc` the vactrol; `motion.cc` the TYPES of the modulators; `check.py` measures tuning, filter, EQ and envelopes; `host.py` checks timing and saving in a real plugin host

## Building
- Mac: `./build-mac.sh`. Needs Apple's command line tools and CMake.
- Windows files, made on Linux with MinGW: `./build-windows.sh`
- Both at GitHub: Actions > Build > Run workflow. The results are put under Releases. It only runs when asked.

`tools/fetch.sh` gets the exact versions of the Mutable Instruments code and DPF, and applies `tools/dpf.patch` to DPF: opening
a song with this many parameters was slow, MIDI keyboards plugged in later were not found, and the plugin could not convert older songs.

## Licences
The plugin as a whole: GPL3 or later (`LICENSE`), because it contains the drum map from Grids. Without `core/gpl/`, the code for this
project and the Mutable Instruments code are MIT. DPF and pugl are ISC, NanoVG is zlib, RtAudio and RtMidi are MIT, the Barlow font has the SIL Open Font License,
and the recordings of the stations and the piano are CC0 or in the public domain.
See `licenses/`. This is not a Mutable Instruments product.

The Unknown Cause name and logo are not covered by these licences. If you share your own version, replace the logo on the panel. See `LOGO.md`.
