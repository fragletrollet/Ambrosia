# Ambrosia 0.13, a sixteen-voice synthesizer plugin

A software version of a DIY hardware synth, so that it can be played before the boards exist.
It is built on open-source code by Emilie Gillet. It is not a Mutable Instruments product.
Source code: https://github.com/fragletrollet/Ambrosia

## Install on Windows (64 bit)
1. Unzip `Ambrosia-0.13.0-windows.zip`.
2. Copy the whole folder `Ambrosia.vst3` to `C:\Program Files\Common Files\VST3`.
3. Rescan plugins in your music program. It is listed as **Ambrosia**, maker Unknown Cause.

`Ambrosia.exe` is the same instrument without a music program. The file is not signed, so Windows may warn about it.

## Install on a Mac (macOS 11 or newer, Intel and Apple silicon)
**The easy way: the installer**
1. Close your music program and double-click `Ambrosia-0.13.0-mac-installer.pkg`. The file is not signed with a paid Apple certificate, so macOS stops it. Click Done.
2. Open System Settings > Privacy & Security, scroll down, and click Open Anyway beside the name of the file. Confirm with your password.
3. The installer opens. Click through it. Customize lets you leave out the VST3, the Audio Unit or the program.
4. Start the music program. If Ambrosia isn't there, rescan the plugins.

Everything goes into your own home folder, and nothing more needs to be unblocked. The program without a host is in `Applications` in your home folder.

**By hand: the zip**
1. Unzip `Ambrosia-0.13.0-mac.zip`.
2. In Finder choose Go > Go to Folder and type `~/Library/Audio/Plug-Ins`.
3. Copy `Ambrosia.vst3` to the folder `VST3`, and `Ambrosia.component` to `Components` (Logic and GarageBand use that one).
4. The files are not signed by Apple, so macOS blocks them. Open Terminal and paste this line:
   `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Ambrosia.vst3 ~/Library/Audio/Plug-Ins/Components/Ambrosia.component`
   Without Terminal: start the music program, let it be blocked, then System Settings > Privacy & Security > Open Anyway.
5. Restart the music program and rescan.

To build it on your own Mac instead: `./build-mac.sh install`. Files built on the same Mac are not blocked.

## Using the panel
- Drag knobs and sliders up and down. Shift = fine. Double-click = default value. The mouse wheel works too.
- **HELP** turns explanations on. Point at any control: you get what it does, which module it comes from, and a drawing where it helps. It starts switched off.
- Controls that come from a Mutable module have the name they have there.
- The names of the four display knobs are right below them. A knob without a name has nothing to do now, and is dark.
- A value on the display can be dragged, or turned with the wheel, just like the knob below it.
- The display follows the section you touch. PAGE shows more: modulation sources, tempo sync, EQ frequencies.
- VOICE / MASTER in the EQ section chooses what its four knobs set: the EQ in every voice of the part, or the EQ of the finished mix. Both have
  frequencies and Q under the display (PAGE). VOLUME is the same in both.
- SAVE stores your own presets, LOAD gets them and the factory sounds. See Presets below.
- COPY, PASTE, CLEAR and UNDO work on the steps. MATRIX and SETUP open their own pages on the display.
- Oscillator models: click a teal or pink symbol, or the light between them for the third (amber) bank.
- The version number: click the name AMBROSIA on the panel.
- The window opens as large as the screen allows, and remembers the size you give it.
- A dark LED ring means that the knob does nothing in this setting, such as knobs 3, 5 and 6 of an ADSR.

### Setting up modulation
Think of a cable with an attenuverter: a source goes in, the knob sets how much, and in which direction.
- The depth knobs are MOD and FM under the oscillators, VCA CV in MIX / RM, MOD in the filter, and the ENV and MOD sliders in the amp.
- **Three cables per knob**: the SLOT button beside a depth knob steps through its three slots, and the three lights under the knob show their sources. The ringed light is the slot the knob sets now.
- **SOURCE**: click it in a section. Its light goes on, and the depth knobs now choose the source instead. Touch another section to get the normal knobs back.
  ENVELOPE 1 to 3, MOD 1, MOD 2 and LFO 1 to 4 then pick themselves for the input you touched last.
- **EFFECTS and EQ**: with SOURCE on, a knob chooses its source. Drag it with the right mouse button (or hold Ctrl) for how much.
- Colours: teal = envelope, pink = modulator, blue = LFO, amber = velocity, key, wheel, pressure, follower, random, the sequencer or an oscillator, grey = nothing. A full light with a dark rim is the slot the knob has now, and a faint one is another slot in use. The names of the sources on the panel have the same colours.
- **MOD 1, MOD 2, LFO 1 to 4** choose whose knobs the MODULATOR section shows. MOD 1 and 2 exist in every voice, the LFOs once for each part, and they always run.
- When you touch a knob, the display also shows what moves it, such as `TIMBRE 50 % < ENV 2`.
- The effects and the MASTER EQ exist once for all voices. They follow the voice that started last.

### All modulations in one list
Press MATRIX. Think of the list as all patch cables of the part at once. PAGE goes back.

**To add one, scroll to an empty line and fill it in.** There are 32 lines, always in the list, and it opens at the first empty one.
1. Click SOURCE in the line and pick one. The choices are sorted by section. Or touch it on the panel: the envelopes, the modulator, an oscillator or a step button.
2. Pick TO in the same way, or touch the knob, slider or button that should move. It does not turn.
3. Drag DEPTH up or down. It starts at 30 %, so you hear it at once.

- The mouse wheel over the display scrolls. After a click on DEPTH the wheel turns that depth. X at the end of a line empties it.
- With the knobs: display knob 1 picks the line, 2 the source, 3 the destination, 4 the depth, both ways. Press knob 2 or 3 to see the sorted list: then 2 picks the section and 3 what is in it.
- Lines marked PANEL, below the 32, are the cables you made with the knobs of the panel. They are the same thing seen from two places: turn either, and both move.
- Lines reach what has no MOD knob, such as HARMONICS, RESO, PAN, FX SEND, the sliders of the envelopes, the modulators and the depth of FM.
  Lines with the same destination add up.
- The knobs FILL to SWING are under SEQUENCER, far down in the list of sections. Touching the knob is quicker. MAP X and MAP Y only do something while FILL is above zero.
- Slots 2 and 3 of the depth knobs are lines in this list too.
- Lines marked STEP are the own values of steps.
- The sequencer is a source too: two CVs of each step, the gate, the place in the step and in the pattern, random, and note and velocity of the sequence.
  It is also a destination: transposition, length, velocity and chance of all steps, the knobs of its row, SEED and FREEZE. The EQs have both the gain and the frequency of each band in the list.
- Lines are part of a sound, so they are saved with it. They work 4000 times a second; for FM and AM at audio rate use slot 1 of the panel's knobs.

### Curves on the display
- The time scale stands still while you turn, like on an oscilloscope: a faster envelope gets narrower, a faster modulator shows more waves.
  The scale is written on the display, and only changes when the curve no longer fits.
- **MODULATOR**: the wave you get, its name if it is a common one, and how long a cycle lasts. SHAPE at 65 % with SLOPE and
  SMOOTHNESS in the middle is a sine, 50 % a triangle; SLOPE makes the saws. With CYCLE off it is one pulse for every note.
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
- **Load**: press LOAD and turn display knob 2. Your own presets come first, then the factory ones.
  Effects and master EQ only change when a sound is loaded into part 1. A setup replaces all parts.
- **Going back**: browsing never loses what you changed by hand. Press display knob 4 to get it back, or turn it through the last 30.
  The list is forgotten when the window closes.
- **Files**: press LOAD, then PAGE, then display knob 1, to open the folder. Windows: `Documents\Ambrosia`.
  Mac: `~/Library/Audio/Presets/Unknown Cause/Ambrosia`. The program and the plugin share it. To back up presets, or to move them between
  Windows and Mac, copy the files in `Sounds` and `Setups`. They are plain text, and the name of the file is the name of the preset.
- The program without a host opens as you left it, with the sequencer stopped. Delete `Last session.ambsetup` to start afresh.
  In a music program, your song stores everything as before.

### SEED in the effects
Works like the button of Beads. At first the effect runs by itself. Press SEED, and grains only play while it is held.
With SIZE at the top the effect is a delay: tap SEED twice or more to set the time, and DENSITY then divides it. Hold SEED for 1.5 seconds to let
the effect run by itself again. A song does not store this state.

### Playing notes
- In a music program: like any other instrument, with notes, velocity, pitch bend, wheel, pressure and sustain pedal.
- `Ambrosia.exe` / `Ambrosia` (Mac; the one from the zip opens with a Terminal window beside it): all MIDI keyboards are opened by themselves, also when plugged in later (up to 3 seconds).
  A keyboard that another program is using may be blocked on Windows until that program lets it go.
- The computer keyboard in the program without a host: A W S E D F T G Y H U J K O L P are the keys from C upwards, Z and X change octave.
  In a music program the plugin leaves the computer keyboard alone.

### Try this first
1. Click steps 1, 5, 9 and 13, and press PLAY.
2. **Right-click** a step, or click the number under it. The step is now held, and the top line of the display lights up: turn any knob, and only this step changes. Do the same again to let go.
   With Shift you take more steps along.
   A step with its own values blinks afterwards.
3. Turn **RANDOM** up a little, then **DEJA VU** to the middle: what it just did repeats.
4. Turn **CHANCE** down: fewer notes get through. Turn **FILL** up: a drum map adds hits between your steps.
5. Press **AMP** or **FILTER** in TRIG SELECT and click steps: now they only trigger that envelope, without a new note.
6. Play a keyboard, or send MIDI from your music program: CHANCE, RANDOM, JITTER and DEJA VU act on those notes too. SEQ / MIDI narrows them to one of the two.

### The sequencer: one pattern
Think of a patch: steps and FILL go into the ARP, then CHANCE, RANDOM and JITTER, then the voices. At zero a knob does nothing (CHANCE: at 100 %).
- **Steps**: up to 64. LENGTH sets how many, BAR 1 to 4 chooses the sixteen you see. Each part has its own length, and RATE is its own speed, from 1/1 to 1/32.
- **The steps on the display**: drag one up or down, or use the wheel, to set its note. Right-click holds it. While you turn FILL, MAP, CHANCE, RANDOM, JITTER, DEJA VU, SWING, LENGTH or RATE, the display shows what that does to the steps.
- **NOTE**: the note of the held step, or else of the one you clicked last.
- **A held step** on the display: note, velocity, length, WHEN; PAGE: three more notes for a chord, and early / late.
  Turn a knob, and you can also set how far this step's value may stray, and when it counts. PAGE goes back.
- **One step that is sometimes moved**, as with Marbles: hold the step, turn CHANCE down and set ELSE to OCT UP. The display then says in words how often it goes up an octave.
  Or turn RANDOM for that step alone, and set WHEN beside it. SPREAD, BIAS and STEPS shape what RANDOM picks: how far, more up or more down, and how few notes of the scale.
- **WHEN**: always, a chance, or in which round, such as `1:4`. The same list is used everywhere.
- **TRIG SELECT**: what a click on a step sets: AMP = envelope 1, FILTER = envelope 2, MOD = envelope 3 and the modulators, ALL = a note with all three.
  It is always one sequence, and the colors are those of the Monomachine. Red: the step has the trigger you have chosen. Green: it has only something else. With ALL, red is a whole step and green one where something is missing.
  Each click on a step goes one further: on (red), one-shot (yellow), off. AMP, FILTER and MOD change only their own trigger. A step that is off is empty, but clicking on brings back its note and values until you click another step.
- **One-shots** (yellow) play once, and then go between yellow and red. STOP while the sequencer is stopped arms them all again.
- **Help line**: the bottom of the display says in a few words what you have just touched, such as what a click on a step does. It only comes when you touch something that it explains.
- **REC**: stopped, every chord you play fills the next step. Playing, notes land on the step that is on, and knobs you turn are written too.
- **ARP**: walks through the keys you hold, or the chord of a step.
- **PATTERN**: 16 patterns, each for all eight parts. The button goes to 1, 2, 3, 4, and the four lights show which one plays; click a light to go straight there.
  For 5 to 16, click the name of the pattern on the display and pick one. While playing, it changes when part 1 starts over.
- **COPY, PASTE, CLEAR** work on what the display shows: the held step, the bar, or the whole pattern. **UNDO** goes back up to 100 changes.
- **SCALE**: the button shows the scale and its lowest note, for RANDOM.
- **CLOCK**, beside TEMPO on the display when you touch RATE: HOST follows the song, OWN uses TEMPO. The program without a host always uses its own tempo.
- **Own values of steps** (parameter locks): up to 256 for each part and pattern. SETUP presets and songs store them, SOUND presets do not.
  Not possible for: tempo, VOLUME, number of voices, and RATE and LENGTH. The factory setup "Parameter locks" shows them.

### Songs and presets from 0.9 and 0.10
They open, and are converted once. Automation of the knobs keeps working.
- **No sequencer**: sounds the same.
- **STEPS**: notes, own values and branches become a pattern. They should sound the same, apart from what was random before too.
- **RANDOM and DRUMS**: become FILL, RANDOM and DEJA VU. Related, but not the same notes. Keep the old version if a song depends on them.
- Automation of single steps, and of the knobs only RANDOM and DRUMS had, does nothing any more.
- What you save with this version does not open properly in 0.10. Save under a new name if you want both.

### Parts
PART, and then step 1 to 8 or a click on the display, chooses the part the panel shows. MUTE silences it. 16 voices are shared; a part without voices is silent.
Four factory setups use several parts: LOAD, display knob 1 to SETUP, then knob 2. They replace all parts.

### Every voice by itself
Like the small trimmers inside an old polysynth: SETUP, then PAGE until EVERY VOICE. Each of the 16 voices has its own PAN, TUNE and CUTOFF, added to those of the sound.
A chord then spreads over the speakers, and no two voices are quite alike.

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
- `core/`: sound engine without plugin code, 48 kHz in blocks of 12, the same as the voice card test firmware.
  It is meant to be shared with the hardware, whose firmware is not written yet.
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
a song with this many parameters was slow, MIDI keyboards plugged in later were not found, and the plugin could not convert older songs.

## Licences
The plugin as a whole: GPL3 or later (`LICENSE`), because it contains the drum map from Grids. Without `core/gpl/`, the code for this
project and the Mutable Instruments code are MIT. DPF and pugl are ISC, NanoVG is zlib, RtAudio and RtMidi are MIT, the Barlow font has the SIL Open Font License.
See `licenses/`. This is not a Mutable Instruments product.

The Unknown Cause name and logo are not covered by these licences. If you share your own version, replace the logo on the panel. See `LOGO.md`.
