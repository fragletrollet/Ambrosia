# Ambrosia

**A 16-voice DIY polysynth, and a free plugin to try it with before the hardware exists.**

![Ambrosia seen from the front, at an angle (render)](docs/images/ambrosia-front.jpg)

*The pictures of the case are computer renders. No hardware has been built yet, and details such as the case colour, the knob heights and the sockets for USB and mains may change.*

## Download version 0.13

| | |
|---|---|
| **Windows**, 64 bit: VST3 and standalone | [Ambrosia-0.13.0-windows.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-windows.zip) |
| **Mac installer**, macOS 11 or newer, Intel and Apple silicon: VST3, AU and standalone | [Ambrosia-0.13.0-mac-installer.pkg](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-mac-installer.pkg) |
| **Mac zip**, the same files to copy by hand | [Ambrosia-0.13.0-mac.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-mac.zip) |
| **Manual** | [Ambrosia-manual.pdf](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-manual.pdf) |

The files are not signed, so Windows and macOS will warn you. Here is how to install on [Windows](GUIDE.md#install-on-windows-64-bit) and on a [Mac](GUIDE.md#install-on-a-mac-macos-11-or-newer-intel-and-apple-silicon).

This is an early version. It passes automatic plugin tests on both systems, but has had very little testing in real DAWs, so please don't put it in an important project yet.

## New in 0.13

![The panel of version 0.13](docs/images/ambrosia-panel.png)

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

## New in 0.12

- **One pattern instead of three sequencers.** STEPS, RANDOM and DRUMS are no longer modes. Every part has a pattern of up to 64 steps, and knobs that each do one thing: FILL adds drum map hits, CHANCE leaves notes out, RANDOM and TIMING move them, and DEJA VU repeats what just happened.
- **They work on the notes you play too.** SEQ / MIDI chooses steps, played notes or both.
- **TRIG SELECT:** a step can trigger the whole voice, or only the amp, the filter or the modulators.
- **16 patterns,** chords on a step, an arpeggiator, MUTE, COPY, PASTE, CLEAR and UNDO.
- **More modulation:** three slots for each depth knob, four LFOs for each part, and 32 free slots in the matrix.
- **More room for parameter locks:** up to 256 for each part and pattern. Hold a step with the right mouse button and turn a knob.
- The window opens as large as the screen allows.

**New in 0.12.1**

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

### Older versions

- 0.12.1: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.1-source.zip)
- 0.12.0: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.12.0-source.zip)
- 0.10.1: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.10.1-source.zip)
- 0.9.1: [Windows](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-windows.zip), [Mac installer](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-mac-installer.pkg), [Mac zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-mac.zip), [manual](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-manual.pdf), [source](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.9.1-source.zip)

## What it is

Ambrosia is a bigger relative of the Ambika. Every knob on the panel works in the plugin.

- **16 voices**, in one patch or split over up to 8 parts
- **Per voice:** two Plaits-type oscillators, a Blinds-style mixer with ring modulation between them, a Blades-type analog filter, a VCA with the Streams modes, and stereo pan
- **Modulation:** three envelopes per voice (ADSR, Stages type or Tides type), two Tides-type modulators, four LFOs for each part, and a matrix with 32 free slots per part. Press SOURCE in a section, and its depth knobs choose what moves them
- **Sequencer in every part:** up to 64 steps, the Grids drum map, Marbles-type random and an arpeggiator, all at once. Each step can have its own value for almost any knob (parameter locks)
- **Effects:** Beads-type granular effects, and a 4-band EQ for the voices and for the final mix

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

[Ambrosia-0.13.0-source.zip](https://github.com/fragletrollet/Ambrosia/raw/downloads/Ambrosia-0.13.0-source.zip) also contains the exact versions of the other open-source code it is built on.

## Licence and credits

Ambrosia is an unofficial hobby project based on Émilie Gillet's open-source designs and code. It is not a Mutable Instruments product and is not endorsed by Mutable Instruments. Nothing is for sale.

The plugin is free software under the [GPL, version 3 or later](LICENSE). The parts it is made of have [their own licences](GUIDE.md#licences). The Unknown Cause name and logo are not covered by them, see [LOGO.md](LOGO.md).
