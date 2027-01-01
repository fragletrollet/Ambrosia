# Ambrosia

**A 16-voice DIY polysynth, and a free plugin to try it with before the hardware exists.**

![Ambrosia seen from the front, at an angle (render)](docs/images/ambrosia-front.jpg)

*The pictures of the case are computer renders. No hardware has been built yet.*

## Download version 0.10

| | |
|---|---|
| **Windows**, 64 bit: VST3 and standalone | [Ambrosia-0.10.1-windows.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-windows.zip) |
| **Mac installer**, macOS 11 or newer, Intel and Apple silicon: VST3, AU and standalone | [Ambrosia-0.10.1-mac-installer.pkg](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-mac-installer.pkg) |
| **Mac zip**, the same files to copy by hand | [Ambrosia-0.10.1-mac.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-mac.zip) |
| **Manual** | [Ambrosia-manual.pdf](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-manual.pdf) |

The files are not signed, so Windows and macOS will warn you. Here is how to install on [Windows](GUIDE.md#install-on-windows-64-bit) and on a [Mac](GUIDE.md#install-on-a-mac-macos-11-or-newer-intel-and-apple-silicon).

This is an early version. It passes automatic plugin tests on both systems, but has had very little testing in real DAWs, so please don't put it in an important project yet.

## New in 0.10

- **Parameter locks:** each sequencer step can have its own knob values, its own randomness, and changes that only come now and then. Load the setup "Parameter locks" to hear them.
- **Modulation by touch:** choose + NEW MODULATION, touch the knob to move, then touch what moves it.
- **SOURCE in EFFECTS and EQ,** and the sequencer as a source and a destination in the matrix.
- **Fixed:** the right mouse button did nothing in 0.9.1. In rare cases, a very early note silenced the plugin until it was loaded again.

![The plugin with step 7 held: TIMBRE gets its own randomness on that step](docs/images/ambrosia-parameter-lock.png)

*Step 7 is held, and turning TIMBRE gives that step its own randomness.*

**Fixed in 0.10.1:** in 0.10.0, a lock on the frequency or Q of the voice EQ showed on the display, but did nothing. If you have 0.10.0, install the new version over it. To see which version you have, press MIDI or click the name AMBROSIA on the panel. If no number appears, it is older than 0.10.1.

Songs and presets from 0.9.1 open as before, with one exception. If a song automates the source or destination of a matrix slot, or the "Branch to" of a step, that automation lands on other values and must be recorded again.

Version 0.9.1 is still here: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-source.zip).

## What it is

Ambrosia is a bigger relative of the Ambika. Every knob on the panel works in the plugin.

- **16 voices**, in one patch or split over up to 8 parts
- **Per voice:** two Plaits-type oscillators, a Blinds-style mixer with ring modulation between them, a Blades-type analog filter, a VCA with the Streams modes, and stereo pan
- **Modulation:** three envelopes per voice (ADSR, Stages type or Tides type), two Tides-type modulators, and a matrix with 16 free slots per part. Press SOURCE in a section, and its knobs choose what moves them
- **Sequencer in every part:** 16 steps with a Branches-type coin toss on each, Marbles-type random, or the Grids drum map. Each step can have its own value for almost any knob (parameter locks)
- **Effects:** Beads-type granular effects, and a 4-band EQ for the voices and for the final mix

![The front panel, drawn straight on](docs/images/ambrosia-panel.png)

*The panel as of version 0.10. The renders of the case show the one before, without SOURCE in EFFECTS and EQ.*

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

[Ambrosia-0.10.1-source.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-source.zip) also contains the exact versions of the other open-source code it is built on.

## Licence and credits

Ambrosia is an unofficial hobby project based on Émilie Gillet's open-source designs and code. It is not a Mutable Instruments product and is not endorsed by Mutable Instruments. Nothing is for sale.

The plugin is free software under the [GPL, version 3 or later](LICENSE). The parts it is made of have [their own licences](GUIDE.md#licences). The Unknown Cause name and logo are not covered by them, see [LOGO.md](LOGO.md).
