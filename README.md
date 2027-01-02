# Ambrosia

**A 16-voice DIY polysynth, and a free plugin to try it with before the hardware exists.**

![Ambrosia seen from the front, at an angle (render)](docs/images/ambrosia-front.jpg)

*The pictures of the case are computer renders. No hardware has been built yet, and details such as the case colour, the knob heights and the sockets for USB and mains may change.*

## Download version 0.36

| | |
|---|---|
| **Windows**, 64 bit: VST3 and standalone, 212 MB | [Ambrosia-0.36.0-windows.zip](https://github.com/fragletrollet/Ambrosia/releases/download/v0.36.0/Ambrosia-0.36.0-windows.zip) |
| **Mac installer**, macOS 11 or newer, Intel and Apple silicon: VST3, AU and standalone, 325 MB | [Ambrosia-0.36.0-mac-installer.pkg](https://github.com/fragletrollet/Ambrosia/releases/download/v0.36.0/Ambrosia-0.36.0-mac-installer.pkg) |
| **Mac zip**, the same files to copy by hand, 325 MB | [Ambrosia-0.36.0-mac.zip](https://github.com/fragletrollet/Ambrosia/releases/download/v0.36.0/Ambrosia-0.36.0-mac.zip) |
| **Manual** | [Ambrosia-manual.pdf](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-manual.pdf) |

The files are not signed, so Windows and macOS will warn you. Here is how to install on [Windows](GUIDE.md#install-on-windows-64-bit) and on a [Mac](GUIDE.md#install-on-a-mac-macos-11-or-newer-intel-and-apple-silicon).

This is an early version. It passes automatic plugin tests on both systems, but has had very little testing in real DAWs, so please don't put it in an important project yet.

Audio, played by the plugin: [cellos and felt piano](https://github.com/fragletrollet/Ambrosia/raw/downloads/ambrosia-demo-1-cellos-felt-piano.mp3), [FRAME, from a humming voice to a singer](https://github.com/fragletrollet/Ambrosia/raw/downloads/ambrosia-demo-2-frame.mp3), [dub chords and a metal plate](https://github.com/fragletrollet/Ambrosia/raw/downloads/ambrosia-demo-3-dub-metal-plate.mp3).

## New in 0.36

![The panel of version 0.36](docs/images/ambrosia-panel.png)

![The preset browser](docs/images/ambrosia-browser.png)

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

Earlier changes: [CHANGELOG.md](CHANGELOG.md)

## Older versions

- 0.13.0: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-source.zip)
- 0.12.1: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-source.zip)
- 0.12.0: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-source.zip)
- 0.10.1: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-source.zip)
- 0.9.1: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-source.zip)

## What it is

Ambrosia is a bigger relative of the Ambika. Every knob on the panel works in the plugin.

- **16 voices**, in one patch or split over up to 8 parts. The plugin can also run 24 or 32
- **Per voice:** two Plaits-type oscillators, a Blinds-style mixer with ring modulation between them, a Blades-type analog filter, a VCA with the Streams modes and a low-pass gate, and stereo pan
- **Sources:** 24 oscillator models, sample player, piano and drums, additive oscillator, and a resonator per voice
- **Modulation:** three envelopes per voice (ADSR, Stages type, Tides type or drawn curves), two modulators of seven types, four LFOs for each part, and a matrix with 32 free slots per part. Press SOURCE in a section, and its depth knobs choose what moves them
- **Sequencer in every part:** up to 64 steps, the Grids drum map, Marbles-type random and an arpeggiator, all at once. Each step can have its own value for almost any knob (parameter locks)
- **Effects:** two units with granular, delay, tape, lo-fi and reverb algorithms, and a 4-band EQ for the voices and for the final mix

![The front panel, straight on (render)](docs/images/ambrosia-front-straight.jpg)

The hardware is designed for a 19" 4U case. On the rear are 16 assignable CV inputs, all read at 48 kHz, so they can do FM and AM at audio rate. It is also designed to be upgradeable to 32 voices with a second unit. That part is a plan for now.

![The rear with its jacks (render)](docs/images/ambrosia-back.jpg)

![The CV, gate and clock jacks with their labels](docs/images/ambrosia-rear-jacks.png)

*Yellow: the 16 CV inputs. Grey background: outputs.*

## Where it stands

- The plugin works. The rear CV inputs are not in it.
- The oscillators, effects and Stages/Tides envelopes run the original open-source code. The analog filter and VCAs are models, and have never been compared with real hardware.
- The hardware exists only as schematics, board layouts and simulations, and its firmware is not written yet. The hardware files will be shared when the design is final and tested.
- Much of the code, the board layouts and the manual are made with an AI assistant (Claude).

## Help to make it better

The front panel can still change. What did you reach for that wasn't there? Where did you get lost? [Open an issue](https://github.com/fragletrollet/Ambrosia/issues). If the plugin crashes, please say which DAW and system you use.

## Source code

This repository holds the source code of the plugin. [GUIDE.md](GUIDE.md) has the details: how to use the panel, [how to build it](GUIDE.md#building), and what is original and what is modelled.

[Ambrosia-0.36.0-source.zip](https://github.com/fragletrollet/Ambrosia/releases/download/v0.36.0/Ambrosia-0.36.0-source.zip) also contains the exact versions of the other open-source code it is built on.

## Licence and credits

Ambrosia is an unofficial hobby project based on Émilie Gillet's open-source designs and code. It is not a Mutable Instruments product and is not endorsed by Mutable Instruments. Nothing is for sale.

The plugin is free software under the [GPL, version 3 or later](LICENSE). The parts it is made of have [their own licences](GUIDE.md#licences). The recordings are CC0 or public domain; performers and sources are listed in [licenses/](licenses). The Unknown Cause name and logo are not covered by them, see [LOGO.md](LOGO.md).
