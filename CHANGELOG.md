# Changes

## 0.36.0 (2 January 2027)

**Sound sources**

- Sample player: 82 built-in stations in 9 banks (voices, strings, old records, water, wood, paper ...), with a crossfade from station to station. Your own WAV folders work too.
- Sampled piano (grand, upright, tape) and 12 hand drums.
- Additive oscillator, up to 512 partials, which converge from the harmonic series to a chord.
- Resonator per voice: wood bar, clay pot, metal plate, steel string, tine, bowed string.
- 16 of the 24 oscillator models at double sample rate, band-limited wavetables, and your own wavetables (64 x 256 samples). ORIGINAL keeps the old sound.

**Filter and amp**

- DRY MIX on the filter: band-pass plus dry gives a complete notch.
- A second, digital filter per voice: eight-stage phaser, spectral low-pass.
- New low-pass gate model: two vactrols, diode-limited resonance, STRIKE, MATERIAL and MEMORY.

**Effects**

- Two effect units, FX1 and FX2, in series or parallel, with a send per part.
- FX1: granular, frequency-shifting delay, tuned waveguide delay, multitap delay, reverse-shift reverb, tape, vinyl, lo-fi codecs and radio, pitch bend.
- FX2: three reverbs, modulated hall, shimmer up and down, detuned hall, spectral reverb, diffused delay, four spring tanks.
- Six knobs: AMOUNT, TIME, FEEDBACK, TONE, PITCH, MIX. The display shows the exact parameter of the chosen effect, and the rest of them.

**Modulation**

- Six new modulator types: sample and hold, 1/f noise, pendulum, burst, damped oscillator, triple sine.
- A fourth envelope type, RADAR, with eight drawn curves.
- Modulation depths are destinations, so one modulation can control another.
- SOURCE works in MODULATOR too, and for PAN, SPREAD and FX SEND.
- LEVEL for every envelope, modulator and LFO.

**Morphing**

- FRAME interpolates between two complete states of the synth, patterns and tempo included. It can follow the keys of both, and is lockable and a matrix destination.

**Voices and sounds**

- 16, 24 or 32 voices, with a voice counter.
- Preset browser above the panel: collections, favourites, search by name, module or station, and INIT.
- 141 factory sounds in 15 collections, matched in loudness, and 39 setups, nine of them with two states for FRAME.

**Panel**

- New layout. Most controls have moved a little, and MENU, PAGE, LOAD, SAVE, PLAY/STOP, REC and the edit buttons are together beside the display.
- MENU: a map of all 16 sections on the display.
- HELP shows a table of all effects, models or stations when you point at their buttons. Click a name to choose it.
- One TRIG button with four lights replaces ALL, AMP, FILTER and MOD. PLAY and STOP are one button. MOD and LFO step to the next one when pressed again.
- One light for each depth knob, in the colour of its source.
- PART and HELP are in SETUP. Shift + click on a part mutes it.
- Matte colours.

**Compatibility**

- Songs and presets from 0.13 open with the same values. What you save with 0.36.0 may not open correctly in 0.13.
- CPU load rises with 32 voices, and while FRAME is between two states. The built-in recordings use about 290 MB of RAM, and make the downloads large.

## 0.13.0

- **HELP:** press it and point at any control, and the plugin explains what it does.
- **See what you turn:** FILL, CHANCE, RANDOM, JITTER and the other sequencer knobs show on the display what they do to the steps. Curves of envelopes and LFOs keep their time scale, so faster looks faster.
- **Notes on the display:** drag a step up or down to set its note.
- **Knobs for NOTE, SPREAD, BIAS and STEPS,** and a SCALE button.
- **RATE,** in TEMPO's place, is the speed of this part alone, from 1/1 to 1/32. TEMPO is on display knob 2 while RATE is shown.
- **PART** replaces the buttons PART 1 to 8: press it, then step 1 to 8.
- **PATTERN** goes through patterns 1 to 4, with a light for each. For 5 to 16, click the name of the pattern on the display.
- **Every voice by itself:** each of the 16 voices has its own PAN, TUNE and CUTOFF, in SETUP.
- **Names as on the original modules:** JITTER (was TIMING), FREQUENCY and SMOOTHNESS in MODULATOR, and RESO in FILTER.
- CLEAR empties only what the display shows.
- Fixed: in the matrix, CHANCE, RANDOM, TIMING and FILL could not be clicked in the TO list.
- Songs and presets saved with 0.12 open as they were and sound the same.

## 0.12.0

- **One pattern instead of three sequencers.** STEPS, RANDOM and DRUMS are no longer modes. Every part has a pattern of up to 64 steps, and knobs that each do one thing: FILL adds drum map hits, CHANCE leaves notes out, RANDOM and TIMING move them, and DEJA VU repeats what just happened.
- **They work on the notes you play too.** SEQ / MIDI chooses steps, played notes or both.
- **TRIG SELECT:** a step can trigger the whole voice, or only the amp, the filter or the modulators.
- **16 patterns,** chords on a step, an arpeggiator, MUTE, COPY, PASTE, CLEAR and UNDO.
- **More modulation:** three slots for each depth knob, four LFOs for each part, and 32 free slots in the matrix.
- **More room for parameter locks:** up to 256 for each part and pattern. Hold a step with the right mouse button and turn a knob.
- The window opens as large as the screen allows.

## 0.12.1

- **Step colours show what a step triggers,** as on the Monomachine. Choose AMP, FILTER or MOD, and red steps have that trigger, while green ones only have something else.
- **One-shot steps,** in yellow: they play once. Press STOP while the sequencer is stopped to arm them again.
- **A help line** on the display says what the thing you just touched does.
- Clearer slot lights under the depth knobs. Songs saved with 0.12.0 sound the same.

### Songs and presets from 0.9 and 0.10

They open in 0.13 and are converted once. 0.13 installs over 0.10, under the same name.

- **Without the sequencer** they sound the same.
- **STEPS** becomes a pattern with the same notes, parameter locks and branches.
- **RANDOM and DRUMS** become FILL, RANDOM and DEJA VU. The result is related, but not the same notes, and the level can differ. If you need the old patterns, stay with 0.10.1 for now, or keep a copy of it.
- **Automation** of knobs that still exist keeps working. Automation of single steps, and of knobs that only RANDOM and DRUMS had, does nothing any more.
- **No way back:** what you save with 0.13 does not open properly in 0.10. Save under a new name if you want both.
