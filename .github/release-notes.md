An early version. It passes automatic tests on Windows and Mac, and has had very little testing in music programs.

- **Windows**, 64 bit: `Ambrosia-0.36.0-windows.zip`, 212 MB
- **Mac installer**, macOS 11 or newer: `Ambrosia-0.36.0-mac-installer.pkg`, 325 MB
- **Mac zip**: `Ambrosia-0.36.0-mac.zip`, 325 MB
- **Complete source**: `Ambrosia-0.36.0-source.zip`, 115 MB
- **Manual**: [Ambrosia-manual.pdf](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-manual.pdf)

The files are not signed. [How to install](https://github.com/fragletrollet/Ambrosia/blob/main/GUIDE.md)

## New since 0.13.0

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
