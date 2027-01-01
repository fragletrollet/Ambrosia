# Ambrosia 0.9, a sixteen-voice synthesizer plugin

A software version of a DIY hardware synth, so that it can be played before the boards exist. Until version 0.7 it was called XXL Synth.
It is built on open-source code by Emilie Gillet. It is not a Mutable Instruments product.
This is the source code of the plugin.

## Download
- Windows: [Ambrosia-0.9.0-windows.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.0-windows.zip)
- Mac: [Ambrosia-0.9.0-mac.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.0-mac.zip)
- Manual: [Ambrosia-manual.pdf](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-manual.pdf)
- Complete source code with everything it builds on: [Ambrosia-0.9.0-source.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.0-source.zip)

## If you have XXL Synth installed
Ambrosia is the same plugin under a new name, and songs made with XXL Synth open with it. Close your music program and delete the old files first.
With both installed, the program sees two plugins with the same identity and may load the old one.
- Windows: delete the folder `XXLSynth.vst3` in `C:\Program Files\Common Files\VST3`, and `XXLSynth.exe` where you put it.
- Mac: delete `XXLSynth.vst3` in `~/Library/Audio/Plug-Ins/VST3` and `XXLSynth.component` in `~/Library/Audio/Plug-Ins/Components`.

Keep the preset folder. Ambrosia copies your presets to its own folder the first time its window opens, and leaves the old folder as it is.

## Install on Windows (64 bit)
1. Unzip `Ambrosia-0.9.0-windows.zip`.
2. Copy the whole folder `Ambrosia.vst3` to `C:\Program Files\Common Files\VST3`.
3. Rescan plugins in your music program. It is listed as **Ambrosia**, maker XXL DIY.

`Ambrosia.exe` is the same instrument without a music program. The file is not signed, so Windows may warn about it.

## Install on a Mac (macOS 11 or newer, Intel and Apple silicon)
1. Unzip `Ambrosia-0.9.0-mac.zip`.
2. In Finder choose Go > Go to Folder and type `~/Library/Audio/Plug-Ins`.
3. Copy `Ambrosia.vst3` to the folder `VST3`, and `Ambrosia.component` to `Components` (Logic and GarageBand use that one).
4. The files are not signed by Apple, so macOS blocks them. Open Terminal and paste this line:
   `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Ambrosia.vst3 ~/Library/Audio/Plug-Ins/Components/Ambrosia.component`
   Without Terminal: start the music program, let it be blocked, then System Settings > Privacy & Security > Open Anyway.
5. Restart the music program and rescan.

To build it on your own Mac instead: `./build-mac.sh install`. Files built on the same Mac are not blocked.

## Using the panel
- Drag knobs and sliders up and down. Shift = fine. Double-click = default value. The mouse wheel works too.
- The display follows the section you touch. PAGE shows more: modulation sources, tempo sync, EQ frequencies.
- VOICE / MASTER in the EQ section chooses what its four knobs set: the EQ in every voice of the part, or the EQ of the finished mix. Both have
  frequencies and Q under the display (PAGE). VOLUME is the same in both.
- SAVE stores your own presets, and PAGE after it loads them and the factory sounds. See Presets below.
- Oscillator models: click a teal or pink symbol, or the light between them for the third (amber) bank.

### Setting up modulation
Think of a cable with an attenuverter: a source goes in, the knob sets how much, and in which direction.
- The depth knobs are MOD and FM under the oscillators, VCA CV in MIX / RM, ENV in the filter, and the ENV and MOD sliders in the amp.
- Click SOURCE in the section. Its light goes on, and the depth knobs now choose what feeds them, shown by one dot in the ring.
  The display shows all inputs of the section, and for the one you touched: source > destination and depth.
  Click SOURCE again to get the depths back.
- With SOURCE on, the ENVELOPE and MOD 1 2 buttons pick an envelope or modulator for the input you touched last.
- The small light under a depth knob shows its source: teal = envelope, pink = modulator, amber = velocity, key, wheel, pressure,
  follower, random or an oscillator, white = nothing. You can also drag that light, or use the mouse wheel on it, to change the source.
- PAN and the second filter input have no knob for depth on the panel. Choose their source with SOURCE and the display knobs,
  and set the depth on the display page of the section.

### All modulations in one list
Press SOURCE in any section, then PAGE. SHIFT and then SOURCE goes there directly. Think of the list as all patch cables of the part at once.
- Lines marked PANEL are the cables you made with the knobs of the panel. They are the same thing seen from two places: turn either, and both move.
- Sixteen free slots follow. Display knob 1 picks the line (or click it), 2 the source, 3 the destination, 4 the depth, both ways.
  Slots reach what has no MOD knob, such as HARMONICS, resonance, pan, FX SEND, the sliders of the envelopes, the modulators and the depth of FM.
  Slots with the same destination add up. Double-click knob 1 to empty a slot.
- PAGE goes back. Slots are part of a sound, so they are saved with it. They work 4000 times a second; for FM and AM at audio rate use the panel's knobs.

### Curves on the display
- **MODULATOR**: the display draws two cycles of the wave you get, its name if it is a common one, and how long a cycle lasts. SHAPE at 65 % with SLOPE and
  SMOOTH in the middle is a sine, 50 % a triangle; SLOPE makes the saws. With CYCLE off it is one pulse for every note.
- **ENVELOPES**: the whole envelope, with the part you touch lit up. KEY UP is where you let go of the key.
- **STAGES**: an envelope built of up to six segments. RAMP: the slider is time, the knob the curve (or the end level, if another ramp follows).
  HOLD: the slider is level, the knob how long. STEP: the slider is level, the knob glide, and the next note moves on.
  LOOP FROM and LOOP TO repeat a stretch while the key is down. A loop of one HOLD is a sustain.

### FM, AM and ring modulation at audio rate
When OSC A or OSC B is the source, these inputs follow it sample by sample:
- **FM** of either oscillator. The finished sound passes a very short delay that the other oscillator moves, like the Doppler effect.
  For a sine this is the phase modulation of a DX7, and it works for all 24 models. The knob sets the modulation index, about 7 at the top
  with a sine, and the index is the same for every note. Below about 190 Hz the greatest index gets smaller.
  A into B and B into A at the same time works; an oscillator into itself is feedback, from a brighter sine to noise.
- **VCA CV** of A, B, RM and POST: amplitude modulation. For LEVEL 0 it is ring modulation.
- With other sources, FM still bends the pitch in semitones as before.
- For FM that fades like a bell: give the modulating oscillator TRIGGER ON and a DECAY (second display page of the oscillator).
- With FM up, low notes start up to 10 ms later.
- TIMBRE, MORPH, the filter, the amplifier and PAN still read an oscillator only 4000 times a second.
The last five factory sounds show this.

### Presets
- **Save**: press SAVE, type a name (or set it with display knobs 2 and 3), press SAVE again. The display says SAVED. Knob 1 chooses
  SOUND (one part, with effects and master EQ) or SETUP (all parts, sequences and effects). Enter works like SAVE, Esc leaves the page.
- **Replace**: a name that exists is only replaced after one more press of SAVE. Knob 4 picks an existing name. The replaced version is kept
  beside it with the ending `.old`.
- **Load**: press SAVE, then PAGE, and turn display knob 2. Your own presets come first, then the factory ones.
  Effects and master EQ only change when a sound is loaded into part 1. A setup replaces all parts.
- **Undo**: browsing never loses what you changed by hand. Press display knob 4 to get it back, or turn it through the last 30.
  The list is forgotten when the window closes.
- **Files**: press PAGE once more, then display knob 1, to open the folder. Windows: `Documents\Ambrosia`.
  Mac: `~/Library/Audio/Presets/XXL DIY/Ambrosia`. The program and the plugin share it. To back up presets, or to move them between
  Windows and Mac, copy the files in `Sounds` and `Setups`. They are plain text, and the name of the file is the name of the preset.
- The program without a host opens as you left it, with the sequencer stopped. Delete `Last session.xxlsetup` to start afresh.
  In a music program, your song stores everything as before.

### SEED in the effects
Works like the button of Beads. At first the effect runs by itself. Press SEED, and grains only play while it is held.
With SIZE at the top the effect is a delay: tap SEED twice or more to set the time, and DENSITY then divides it. Hold SEED for 1.5 seconds to let
the effect run by itself again. A song does not store this state.

### Playing notes
- In a music program: like any other instrument, with notes, velocity, pitch bend, wheel, pressure and sustain pedal.
- `Ambrosia.exe` / `Ambrosia` (Mac, opens with a Terminal window beside it): all MIDI keyboards are opened by themselves, also when plugged in later (up to 3 seconds).
  A keyboard that another program is using may be blocked on Windows until that program lets it go.
- The computer keyboard in the program without a host: A W S E D F T G Y H U J K O L P are the keys from C upwards, Z and X change octave.
  In a music program the plugin leaves the computer keyboard alone.
- With the mouse, while the sequencer of the part is off: step buttons 1 to 16 are the white keys from C upwards.

### Sequencer
Every part has its own sequencer. PLAY starts them all.
- **STEPS**: click a step button to switch it on or off. Drag it up or down to set its note. Right-click selects it without changing it.
  The display then shows note, velocity and length; PAGE shows more. REC writes the notes you play into the steps.
- **BRANCH**: gives each step a chance of doing something else: rest, octave up or down, fifth up, roll of 2 or 3, or accent.
- **RANDOM**: random gates and notes. DEJA VU makes the pattern repeat itself, LENGTH sets how long the repeated pattern is.
- **DRUMS**: a drum map. MAP X and MAP Y pick the style, the three FILL knobs the density of kick, snare and hi-hat.
  Snare and hi-hat play on the next two parts, if those have voices.
- KEYS (last STEPS page): play along, transpose the sequence, or run only while a key is held.
- CLOCK: HOST follows the song, OWN uses the TEMPO knob. The standalone program always uses its own tempo.

### Parts
PART and then step button 1 to 8 picks the part the panel shows. 16 voices are shared; a part without voices is silent.
Three factory setups use several parts: SAVE, PAGE, display knob 1 to SETUP, then knob 2. They replace all parts.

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

## Changes since 0.1
- 0.9: 16 free slots per part in the list of modulations, instead of 8.
- 0.8.1: the name and the logo on the panel.
- 0.8: the new name, Ambrosia. Same sound, same identity in songs. Old presets are copied over.
- 0.7: EQ section with a VOICE / MASTER button. The bands of the voice EQ can be moved. Faster FM code, same sound.
  New panel layout: SOURCE on one line in all sections, faders at the same height, bigger text. The master EQ was called output EQ before.
- 0.6: curves on the display, a list of all modulations with eight free slots per part, the new symbols on the panel. SMOOTH at its left end
  keeps a soft wave. The knob of a Stages ramp that sets an end level now goes up with the knob, so sounds with such ramps change.
- 0.5: your own presets, undo, the program opens as it was left, and SEED works.
- 0.4: FM and AM between the oscillators at audio rate, and five factory sounds that use it. Songs that used an oscillator as FM source
  or VCA CV source sound different (cleaner), and POST no longer clips when LEVEL and VCA CV are both high. The rest sounds as before.
- 0.3.1: the newest panel drawing, with 30 mm faders, and a yellow display (one colour value in `plugin/ui.cc`, `kScreen`).
- 0.3: the final panel layout, with SOURCE buttons and source lights.
- Sequencer and 8 parts.
- The section between the oscillators is called MIX / RM, with LEVEL and VCA CV for A, B, RM (ring modulation) and POST.
- Version 0.1 could crash or hang with a few rare settings: glide-shaped envelope segments at 100 %, the wavetable model with MORPH or
  TIMBRE at the top, and FREEZE and SEED together with very short delays. These are fixed, also for fast pulse-width
  jumps at very low notes and for the chord model (chiptune), which could hang on whatever was in the computer's memory.
- The Windows files of 0.1 to 0.2.1 could crash when QUALITY in the effects was changed: the echo wrote outside its memory.
- The lights no longer drift away from the panel when the window has another shape than the panel.
- The program without a host can be played: MIDI keyboards, the computer keyboard and the step buttons.

## Not in this version
The CV/gate jacks.

## Folders
- `core/`: sound engine without plugin code, 48 kHz in blocks of 12, the same as the voice card test firmware.
  It is shared code in intent; it has not been compiled or timed for the Pico 2 or the STM32.
- `model/`: the analog parts, only for the plugin
- `core/gpl/`: the drum map, the only GPL3 code
- `overlay/`: four corrected or adapted files that replace the originals
- `plugin/`: plugin and panel. The panel picture and positions are made by `tools/make_panel.py` from the approved drawing.
- `test/`: `render.cc` plays every model, sound and setup; `seq.cc` checks sequencer timing; `fuzz.cc` turns every knob at random;
  `check.py` measures tuning, filter, EQ and envelopes; `host.py` checks timing and saving in a real plugin host

## Building
- Mac: `./build-mac.sh`. Needs Apple's command line tools and CMake.
- Windows files, made on Linux with MinGW: `./build-windows.sh`
- Both at GitHub: Actions > Build > Run workflow. The results are put under Releases. It only runs when asked.

`tools/fetch.sh` gets the exact versions of the Mutable Instruments code and DPF, and applies `tools/dpf.patch` to DPF: opening
a song with this many parameters was slow, and MIDI keyboards plugged in later were not found.

## Licences
The plugin as a whole: GPL3 or later (`LICENSE`), because it contains the drum map from Grids. Without `core/gpl/`, the code for this
project and the Mutable Instruments code are MIT. DPF and pugl are ISC, NanoVG is zlib, RtAudio and RtMidi are MIT, the Barlow font has the SIL Open Font License.
See `licenses/`. This is not a Mutable Instruments product.

The Unknown Cause name and logo are not covered by these licences. If you share your own version, replace the logo on the panel. See `LOGO.md`.
