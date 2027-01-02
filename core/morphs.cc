// Setups with two ends: FRAME goes from one to the other, and so does the mod wheel. Dark and deep at 0, lighter at 1, a recording at both
// or at one, engines and a room of its own for each, and the keys of both fit, or IN KEY walks between them. One line says one thing. a is the end at FRAME 0 and b the one at 1, then what, then the part.
//   sound PART NUMBER (in kPresets) | set PART SYMBOL VALUE | station PART NAME (of OSC A) | length PART STEPS RATE
//   step PART NR KEY VELOCITY LENGTH | chord PART NR and up to three intervals above it | lock PART NR SYMBOL VALUE
#include "core/morphs.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

#include "core/dial.h"
#include "core/presets.h"
#include "core/radio.h"

namespace xxl {
static const struct { const char* name; const char* end; int stations; const char* text; } kMorphs[] = {
  { "Humming to Courtney", "Courtney", SET_ALL, R"(a sound 0 0
a set 0 OSC_A_RADIO 1
a set 0 OSC_A_PLAYS 0
a station 0 HUMMING
a set 0 OSC_A_TIMBRE 0
a set 0 OSC_A_MORPH 0.5
a set 0 MUL_A 1
a set 0 MUL_B 0
a set 0 FILTER_FREQ 0.92
a set 0 FILTER_RESO 0.1
a set 0 FILTER_ENV 0
a set 0 FILTER_KEY 0
a set 0 ENV1_TIME1 0.35
a set 0 ENV1_TIME3 1
a set 0 ENV1_TIME4 0.7
a set 0 AMP_VEL 0
a set 0 AMP_SPREAD 0
a set 0 AMP_FX 0.5
a set 0 VOICE_MODE 2
a set 0 VOICE_COUNT 1
a set 0 PART_LEVEL 1
a length 0 4 4
a step 0 1 60 0.9 4.5
a sound 1 44
a set 1 SOUND_LEVEL 0.7
a set 1 VOICE_MODE 0
a set 1 VOICE_COUNT 5
a set 1 PART_LEVEL 0.75
a set 1 AMP_FX 0.5
a length 1 64 4
a step 1 1 38 0.7 16.5
a step 1 17 33 0.7 16.5
a step 1 33 41 0.7 16.5
a step 1 49 36 0.7 16.5
a chord 1 1 7
a chord 1 17 7
a chord 1 33 7
a chord 1 49 7
a sound 2 50
a set 2 SOUND_LEVEL 0.25
a set 2 VOICE_COUNT 5
a set 2 PART_LEVEL 0.9
a set 2 AMP_FX 0.45
a length 2 64 4
a step 2 3 62 0.5 4
a step 2 6 69 0.4 4
a step 2 8 65 0.45 8
a step 2 19 64 0.5 4
a step 2 22 60 0.4 5
a step 2 24 57 0.5 8
a step 2 35 72 0.45 4
a step 2 38 69 0.4 4
a step 2 40 64 0.5 8
a step 2 51 67 0.5 4
a step 2 54 64 0.4 4
a step 2 56 62 0.5 8
a step 2 61 65 0.35 4
a set 0 FX_TYPE 1
a set 0 FX_PROGRAM 6
a set 0 FX_REVERB 0.5
b sound 0 60
b set 0 SOUND_LEVEL -0.2
b set 0 VOICE_COUNT 5
b set 0 PART_LEVEL 0.7
b set 0 AMP_FX 0.45
b set 0 ENV1_TIME1 0.66
b set 0 ENV1_TIME4 0.84
b set 0 OSC_A_TIMBRE_SRC 10
b set 0 OSC_A_TIMBRE_MOD 0.2
b set 0 LFO1_RATE 0.2
b set 0 OSC_A_HARMONICS 0.9
b set 0 OSC_A_TIMBRE 0.72
b set 0 OSC_A_MORPH 1
b set 0 OSC_A_DECAY 0.65
b set 0 OSC_A_COLOUR 0.35
b length 0 64 4
b step 0 1 43 0.7 16
b step 0 17 50 0.7 16
b step 0 33 43 0.7 16
b step 0 49 38 0.7 16
b chord 0 1 7 16
b chord 0 17 7 16
b chord 0 33 7 19
b chord 0 49 12 19
b sound 1 0
b set 1 OSC_A_RADIO 2
b set 1 OSC_A_PLAYS 0
b station 1 COURTNEY
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.5
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b set 1 SOUND_LEVEL 0.25
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 32
b set 2 SOUND_LEVEL 0.75
b set 2 VOICE_COUNT 6
b set 2 PART_LEVEL 0.55
b set 2 AMP_FX 0.5
b length 2 48 7
b step 2 1 81 0.57 2
b step 2 2 81 0.28 2
b step 2 3 83 0.61 2
b step 2 5 86 0.37 2
b step 2 6 81 0.37 2
b step 2 8 83 0.61 2
b step 2 9 83 0.38 2
b step 2 13 86 0.55 2
b step 2 14 78 0.36 2
b step 2 15 83 0.25 2
b step 2 16 83 0.63 2
b step 2 17 90 0.44 2
b step 2 18 81 0.32 2
b step 2 19 74 0.29 2
b step 2 20 83 0.48 2
b step 2 23 88 0.28 2
b step 2 26 78 0.41 2
b step 2 28 88 0.66 2
b step 2 29 74 0.57 2
b step 2 30 88 0.3 2
b step 2 32 74 0.27 2
b step 2 38 83 0.39 2
b step 2 39 90 0.64 2
b step 2 42 88 0.65 2
b step 2 43 83 0.42 2
b step 2 45 74 0.41 2
b step 2 46 86 0.6 2
b step 2 47 83 0.51 2
b step 2 48 88 0.44 2
b set 0 FX_TYPE 1
b set 0 FX_PROGRAM 5
b set 0 FX_REVERB 0.66
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 72
a set 0 VOLUME 0.7
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 72
b set 0 VOLUME 0.7
)" },
  { "Ship horn to saws", "Humming", SET_ALL, R"(a sound 0 99
a set 0 PART_LEVEL 0.8
a set 0 VOICE_COUNT 6
a length 0 64 7
a step 0 3 57 0.9 1
a step 0 11 57 0.5 1
a step 0 19 57 0.8 1
a step 0 30 55 0.6 1
a step 0 35 57 0.9 1
a step 0 51 53 0.8 1
a step 0 62 55 0.5 1
a chord 0 3 3 7 10
a chord 0 11 3 7 10
a chord 0 19 3 7 10
a chord 0 30 3 7 10
a chord 0 35 3 7 10
a chord 0 51 4 7 11
a chord 0 62 3 7 10
a sound 1 0
a set 1 OSC_A_RADIO 1
a set 1 OSC_A_PLAYS 0
a station 1 HORN
a set 1 OSC_A_TIMBRE 0
a set 1 OSC_A_MORPH 0.5
a set 1 MUL_A 1
a set 1 MUL_B 0
a set 1 FILTER_FREQ 0.92
a set 1 FILTER_RESO 0.1
a set 1 FILTER_ENV 0
a set 1 FILTER_KEY 0
a set 1 ENV1_TIME1 0.35
a set 1 ENV1_TIME3 1
a set 1 ENV1_TIME4 0.7
a set 1 AMP_VEL 0
a set 1 AMP_SPREAD 0
a set 1 AMP_FX 0.35
a set 1 VOICE_MODE 2
a set 1 VOICE_COUNT 1
a set 1 PART_LEVEL 1
a length 1 4 4
a step 1 1 60 0.9 4.5
a sound 2 0
a set 2 PART_LEVEL 0.8
a set 2 OSC_A_MODEL 13
a set 2 OSC_A_HARMONICS 0.3
a set 2 OSC_A_TIMBRE 0.3
a set 2 OSC_A_MORPH 0.45
a set 2 OSC_A_DRIFT 0
a set 2 MUL_A 1
a set 2 FILTER_FREQ 0.6
a set 2 FILTER_ENV 0
a set 2 ENV1_TIME1 0
a set 2 ENV1_TIME3 1
a set 2 ENV1_TIME4 0.5
a set 2 AMP_SPREAD 0
a set 2 AMP_FX 0.03
a set 2 VOICE_MODE 2
a set 2 VOICE_COUNT 1
a length 2 16 7
a step 2 1 33 1 1
a step 2 5 33 1 1
a step 2 9 33 1 1
a step 2 13 33 1 1
a sound 3 0
a set 3 PART_LEVEL 0.8
a set 3 OSC_A_MODEL 15
a set 3 OSC_A_HARMONICS 0.55
a set 3 OSC_A_TIMBRE 0.5
a set 3 OSC_A_MORPH 0.22
a set 3 OSC_A_DRIFT 0
a set 3 MUL_A 1
a set 3 FILTER_FREQ 0.88
a set 3 FILTER_ENV 0
a set 3 ENV1_TIME1 0
a set 3 ENV1_TIME3 1
a set 3 ENV1_TIME4 0.5
a set 3 AMP_VEL 0.8
a set 3 AMP_SPREAD 0.5
a set 3 AMP_FX 0.2
a set 3 VOICE_COUNT 1
a length 3 16 7
a step 3 3 60 0.8 0.5
a step 3 7 60 0.7 0.5
a step 3 8 60 0.25 0.5
a step 3 11 60 0.8 0.5
a step 3 15 60 0.7 0.5
a step 3 16 60 0.35 0.5
a sound 4 0
a set 4 PART_LEVEL 0.8
a set 4 OSC_A_MODEL 1
a set 4 OSC_A_HARMONICS 0
a set 4 OSC_A_TIMBRE 0.06
a set 4 OSC_A_MORPH 0
a set 4 MUL_A 1
a set 4 FILTER_FREQ 0.4
a set 4 FILTER_ENV 0
a set 4 ENV1_TIME1 0.15
a set 4 ENV1_TIME3 0.9
a set 4 ENV1_TIME4 0.5
a set 4 VOICE_MODE 2
a set 4 VOICE_GLIDE 0.1
a set 4 VOICE_COUNT 1
a set 4 AMP_SPREAD 0
a set 4 AMP_FX 0
a length 4 32 7
a step 4 1 33 0.9 3
a step 4 8 33 0.6 2
a step 4 11 31 0.8 3
a step 4 17 33 0.9 3
a step 4 28 28 0.8 4
b sound 0 38
b set 0 PART_LEVEL 0.8
b set 0 VOICE_COUNT 8
b set 0 OSC_A_MODEL 0
b set 0 OSC_A_TIMBRE 0.5
b set 0 OSC_A_MORPH 0.9
b set 0 OSC_A_HARMONICS 0.55
b set 0 MUL_A 0.6
b set 0 FILTER_FREQ 0.6
b set 0 FILTER_DRIVE 0.5
b set 0 ENV1_TIME1 0.3
b set 0 ENV1_TIME4 0.6
b length 0 32 4
b step 0 1 38 0.9 8
b step 0 9 34 0.8 8
b step 0 17 41 0.9 8
b step 0 25 36 0.8 8
b chord 0 1 7 12 15
b chord 0 9 7 12 16
b chord 0 17 7 12 16
b chord 0 25 7 12 14
b sound 1 0
b set 1 OSC_A_RADIO 2
b set 1 OSC_A_PLAYS 0
b station 1 HUMMING
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.5
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 0
b set 2 PART_LEVEL 0.8
b set 2 OSC_A_MODEL 13
b set 2 OSC_A_HARMONICS 0.3
b set 2 OSC_A_TIMBRE 0.3
b set 2 OSC_A_MORPH 0.45
b set 2 OSC_A_DRIFT 0
b set 2 MUL_A 1
b set 2 FILTER_FREQ 0.6
b set 2 FILTER_ENV 0
b set 2 ENV1_TIME1 0
b set 2 ENV1_TIME3 1
b set 2 ENV1_TIME4 0.5
b set 2 AMP_SPREAD 0
b set 2 AMP_FX 0.3
b set 2 VOICE_MODE 2
b set 2 VOICE_COUNT 1
b length 2 32 7
b step 2 1 33 1 1
b step 2 11 33 0.7 1
b step 2 17 33 0.9 1
b sound 3 38
b set 3 PART_LEVEL 0.8
b set 3 VOICE_COUNT 3
b set 3 AMP_PAN -0.3
b length 3 48 7
b step 3 1 57 0.8 4
b step 3 7 55 0.5 3
b step 3 13 53 0.7 6
b step 3 25 52 0.7 4
b step 3 31 53 0.5 3
b step 3 37 60 0.8 8
b sound 4 0
b set 4 PART_LEVEL 0.8
b set 4 OSC_A_MODEL 1
b set 4 OSC_A_HARMONICS 0
b set 4 OSC_A_TIMBRE 0.06
b set 4 OSC_A_MORPH 0
b set 4 MUL_A 1
b set 4 FILTER_FREQ 0.4
b set 4 FILTER_ENV 0
b set 4 ENV1_TIME1 0.15
b set 4 ENV1_TIME3 0.9
b set 4 ENV1_TIME4 0.5
b set 4 VOICE_MODE 2
b set 4 VOICE_GLIDE 0.1
b set 4 VOICE_COUNT 1
b set 4 AMP_SPREAD 0
b set 4 AMP_FX 0
b length 4 64 7
b step 4 1 38 0.9 15
b step 4 17 34 0.9 15
b step 4 33 29 0.9 15
b step 4 49 36 0.9 15
a set 0 SOUND_LEVEL 0.693
a set 1 SOUND_LEVEL 0.194
a set 2 SOUND_LEVEL 0.566
a set 3 SOUND_LEVEL 0.685
b set 0 SOUND_LEVEL -0.218
b set 1 SOUND_LEVEL 0.34
b set 2 SOUND_LEVEL 0.894
b set 3 SOUND_LEVEL 0.444
a set 4 SOUND_LEVEL -0.251
b set 4 SOUND_LEVEL -0.537
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 122
a set 0 VOLUME 0.48
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 61
b set 0 VOLUME 0.48
)" },
  { "Ice to 12 against 13", "Wind harp", SET_ALL, R"(a sound 0 97
a set 0 PART_LEVEL 0.8
a set 0 VOICE_COUNT 5
a set 0 AMP_FX 0.35
a length 0 64 4
a step 0 1 48 0.8 14
a step 0 17 44 0.8 14
a step 0 33 53 0.8 14
a step 0 49 43 0.8 14
a chord 0 1 7 15 0
a chord 0 17 7 16 0
a chord 0 33 7 15 0
a chord 0 49 7 12 0
a sound 1 93
a set 1 PART_LEVEL 0.8
a set 1 VOICE_COUNT 2
a set 1 AMP_FX 0.35
a length 1 64 4
a step 1 1 36 0.9 15
a step 1 17 32 0.8 15
a step 1 33 29 0.9 15
a step 1 49 31 0.8 15
a sound 2 22
a set 2 PART_LEVEL 0.8
a set 2 VOICE_COUNT 3
a set 2 AMP_FX 0.3
a length 2 30 7
a step 2 1 36 1 1
a step 2 8 43 0.5 1
a step 2 13 36 0.7 1
a step 2 19 39 0.9 1
a step 2 26 36 0.4 1
a step 2 28 43 0.6 1
a sound 3 58
a set 3 PART_LEVEL 0.8
a set 3 VOICE_COUNT 2
a set 3 AMP_FX 0.4
a length 3 48 4
a step 3 7 51 0.7 5
a step 3 23 48 0.7 6
a step 3 38 50 0.7 7
a set 0 FX_TYPE 1
a set 0 FX_PROGRAM 3
a set 0 FX_REVERB 0.6
b sound 0 6
b set 0 PART_LEVEL 0.8
b set 0 VOICE_COUNT 4
b set 0 AMP_PAN -0.6
b set 0 AMP_FX 0.3
b set 0 FILTER_FREQ 0.6
b length 0 12 7
b step 0 1 55 0.85 1
b step 0 2 59 0.5 1
b step 0 3 62 0.5 1
b step 0 4 64 0.85 1
b step 0 5 59 0.5 1
b step 0 6 55 0.5 1
b step 0 7 57 0.85 1
b step 0 8 62 0.5 1
b step 0 9 59 0.5 1
b step 0 10 66 0.85 1
b step 0 11 62 0.5 1
b step 0 12 57 0.5 1
b sound 5 0
b set 5 OSC_A_RADIO 2
b set 5 OSC_A_PLAYS 0
b station 5 WIND_HARP
b set 5 OSC_A_TIMBRE 0
b set 5 OSC_A_MORPH 0.5
b set 5 MUL_A 1
b set 5 MUL_B 0
b set 5 FILTER_RESO 0.1
b set 5 FILTER_ENV 0
b set 5 FILTER_KEY 0
b set 5 ENV1_TIME1 0.35
b set 5 ENV1_TIME3 1
b set 5 ENV1_TIME4 0.7
b set 5 AMP_VEL 0
b set 5 AMP_SPREAD 0
b set 5 AMP_FX 0.4
b set 5 VOICE_MODE 2
b set 5 VOICE_COUNT 1
b set 5 PART_LEVEL 1
b length 5 4 4
b step 5 1 60 0.9 4.5
b set 5 FILTER_FREQ 0.52
b sound 2 7
b set 2 PART_LEVEL 0.8
b set 2 VOICE_COUNT 4
b set 2 AMP_PAN 0.6
b set 2 AMP_FX 0.3
b set 2 FILTER_FREQ 0.6
b length 2 13 7
b step 2 1 55 0.85 1
b step 2 2 59 0.5 1
b step 2 3 62 0.5 1
b step 2 4 64 0.85 1
b step 2 5 59 0.5 1
b step 2 6 55 0.5 1
b step 2 7 57 0.85 1
b step 2 8 62 0.5 1
b step 2 9 59 0.5 1
b step 2 10 66 0.85 1
b step 2 11 62 0.5 1
b step 2 12 57 0.5 1
b step 2 13 64 0.85 1
b sound 3 0
b set 3 PART_LEVEL 0.8
b set 3 OSC_A_MODEL 1
b set 3 OSC_A_HARMONICS 0
b set 3 OSC_A_TIMBRE 0.06
b set 3 OSC_A_MORPH 0
b set 3 MUL_A 1
b set 3 FILTER_FREQ 0.4
b set 3 FILTER_ENV 0
b set 3 ENV1_TIME1 0.15
b set 3 ENV1_TIME3 0.9
b set 3 ENV1_TIME4 0.5
b set 3 VOICE_MODE 2
b set 3 VOICE_GLIDE 0.1
b set 3 VOICE_COUNT 1
b set 3 AMP_SPREAD 0
b set 3 AMP_FX 0
b length 3 64 7
b step 3 1 31 0.9 20
b step 3 25 28 0.9 20
b step 3 49 36 0.9 15
b sound 4 25
b set 4 PART_LEVEL 0.8
b set 4 VOICE_COUNT 1
b length 4 11 7
b step 4 1 50 0.8 1
b step 4 5 55 0.5 1
b step 4 8 59 0.6 1
b set 0 FX_TYPE 1
b set 0 FX_PROGRAM 7
b set 0 FX_REVERB 0.5
a set 0 SOUND_LEVEL -0.118
a set 1 SOUND_LEVEL 0.519
a set 2 SOUND_LEVEL 0.53
a set 3 SOUND_LEVEL 0.176
b set 0 SOUND_LEVEL 0.243
b set 2 SOUND_LEVEL -0.498
b set 3 SOUND_LEVEL -0.406
b set 4 SOUND_LEVEL 0.156
b set 5 SOUND_LEVEL 1
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 68
a set 0 VOLUME 0.5
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 116
b set 0 VOLUME 0.5
)" },
  { "Machine to Kait", "Kait", SET_ALL, R"(a sound 0 62
a set 0 SOUND_LEVEL -0.15
a set 0 VOICE_COUNT 2
a set 0 PART_LEVEL 0.95
a set 0 OSC_A_TUNE -12
a set 0 OSC_A_TIMBRE_MOD 0.55
a set 0 ENV2_TIME2 0.45
a set 0 ENV1_TIME4 0.3
a set 0 FILTER_DRIVE 0.55
a set 0 OSC_A_HARMONICS 0.1
a set 0 OSC_A_TIMBRE 0.34
a set 0 OSC_A_MORPH 0.15
a set 0 OSC_A_DECAY 0.95
a set 0 OSC_A_COLOUR 0.8
a length 0 32 7
a step 0 1 40 1 1.6
a step 0 4 40 0.6 0.7
a step 0 7 52 0.8 0.8
a step 0 11 38 0.9 1.5
a step 0 14 43 0.6 0.8
a step 0 17 40 1 1.6
a step 0 20 47 0.7 0.7
a step 0 23 40 0.8 0.9
a step 0 27 45 0.9 1.2
a step 0 29 43 0.7 0.8
a step 0 31 38 0.8 1
a sound 1 60
a set 1 VOICE_COUNT 3
a set 1 PART_LEVEL 1
a set 1 SOUND_LEVEL 0.95
a set 1 ENV1_TIME1 0.25
a set 1 ENV1_TIME2 0.5
a set 1 ENV1_TIME3 0.15
a set 1 ENV1_TIME4 0.5
a set 1 OSC_A_TIMBRE_SRC 2
a set 1 OSC_A_TIMBRE_MOD 0.42
a set 1 ENV2_TIME1 0.2
a set 1 ENV2_TIME2 0.5
a set 1 ENV2_TIME3 0
a set 1 AMP_FX 0.45
a set 1 OSC_A_HARMONICS 0.7
a set 1 OSC_A_TIMBRE 0.45
a set 1 OSC_A_MORPH 0.8
a set 1 OSC_A_DECAY 0.8
a set 1 OSC_A_COLOUR 0.7
a length 1 32 7
a step 1 5 52 0.9 1
a step 1 12 64 0.7 1.5
a step 1 15 59 0.6 0.6
a step 1 21 52 0.9 1
a step 1 26 59 0.7 0.6
a step 1 28 64 0.9 2.5
a sound 2 59
a set 2 SOUND_LEVEL 0.35
a set 2 VOICE_COUNT 4
a set 2 PART_LEVEL 0.95
a set 2 AMP_FX 0.15
a length 2 32 7
a step 2 1 60 1 2
a step 2 5 63 0.5 1
a step 2 7 62 0.8 1
a step 2 9 67 0.45 1
a step 2 11 60 0.8 1
a step 2 13 64 0.8 1
a step 2 15 67 0.5 1
a step 2 16 67 0.35 1
a step 2 17 60 1 2
a step 2 20 62 0.6 1
a step 2 21 64 0.9 1
a step 2 24 69 0.5 1
a step 2 26 62 0.7 1
a step 2 29 64 0.8 1
a step 2 31 67 0.6 1
a step 2 32 67 0.4 1
a sound 3 51
a set 3 SOUND_LEVEL 0.6
a set 3 VOICE_COUNT 2
a set 3 PART_LEVEL 0.6
a set 3 AMP_PAN 0.4
a set 3 AMP_FX 0.1
a length 3 24 7
a step 3 3 71 0.6 0.5
a step 3 6 76 0.8 0.5
a step 3 10 71 0.5 0.5
a step 3 15 67 0.7 0.5
a step 3 16 67 0.4 0.5
a step 3 21 74 0.8 0.5
a set 0 FX_TYPE 1
a set 0 FX_PROGRAM 1
a set 0 FX_REVERB 0.28
b sound 0 61
b set 0 SOUND_LEVEL -0.25
b set 0 VOICE_COUNT 5
b set 0 PART_LEVEL 0.62
b set 0 AMP_FX 0.5
b set 0 OSC_A_HARMONICS 0.3
b set 0 OSC_A_TIMBRE 0.38
b set 0 OSC_A_MORPH 1
b set 0 OSC_A_DECAY 0.6
b set 0 OSC_A_COLOUR 0.15
b length 0 32 4
b step 0 1 40 0.7 16
b step 0 17 48 0.6 8
b step 0 25 43 0.6 8
b chord 0 1 7 15 0
b chord 0 17 7 11 0
b chord 0 25 7 16 0
b sound 1 0
b set 1 OSC_A_RADIO 1
b set 1 OSC_A_PLAYS 0
b station 1 KAIT
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.5
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b set 1 SOUND_LEVEL 0.35
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 46
b set 2 SOUND_LEVEL 0.55
b set 2 VOICE_COUNT 6
b set 2 PART_LEVEL 0.85
b set 2 ENV1_TIME4 0.75
b set 2 AMP_FX 0.45
b length 2 32 4
b step 2 4 71 0.4 4
b step 2 7 76 0.35 6
b step 2 13 67 0.4 4
b step 2 15 78 0.3 6
b step 2 20 64 0.45 4
b step 2 23 71 0.35 4
b step 2 24 74 0.35 6
b step 2 30 83 0.25 5
b sound 3 0
b set 3 OSC_A_RADIO 2
b set 3 OSC_A_PLAYS 0
b station 3 WIND_HARP
b set 3 OSC_A_TIMBRE 0
b set 3 OSC_A_MORPH 0.5
b set 3 MUL_A 1
b set 3 MUL_B 0
b set 3 FILTER_FREQ 0.92
b set 3 FILTER_RESO 0.1
b set 3 FILTER_ENV 0
b set 3 FILTER_KEY 0
b set 3 ENV1_TIME1 0.35
b set 3 ENV1_TIME3 1
b set 3 ENV1_TIME4 0.7
b set 3 AMP_VEL 0
b set 3 AMP_SPREAD 0
b set 3 AMP_FX 0.6
b set 3 VOICE_MODE 2
b set 3 VOICE_COUNT 1
b set 3 PART_LEVEL 0.8
b length 3 4 4
b step 3 1 60 0.9 4.5
b set 0 FX_TYPE 1
b set 0 FX_PROGRAM 5
b set 0 FX_REVERB 0.62
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 96
a set 0 VOLUME 0.45
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 66
b set 0 VOLUME 0.45
)" },
  { "Sea organ to grains", "Four cellos", SET_ALL, R"(a sound 1 0
a set 1 OSC_A_RADIO 1
a set 1 OSC_A_PLAYS 0
a station 1 SEA_ORGAN
a set 1 OSC_A_TIMBRE 0
a set 1 OSC_A_MORPH 0.5
a set 1 MUL_A 1
a set 1 MUL_B 0
a set 1 FILTER_FREQ 0.92
a set 1 FILTER_RESO 0.1
a set 1 FILTER_ENV 0
a set 1 FILTER_KEY 0
a set 1 ENV1_TIME1 0.35
a set 1 ENV1_TIME3 1
a set 1 ENV1_TIME4 0.7
a set 1 AMP_VEL 0
a set 1 AMP_SPREAD 0
a set 1 AMP_FX 0.5
a set 1 VOICE_MODE 2
a set 1 VOICE_COUNT 1
a set 1 PART_LEVEL 1
a length 1 4 4
a step 1 1 60 0.9 4.5
a sound 0 85
a set 0 PART_LEVEL 0.8
a set 0 VOICE_MODE 2
a set 0 VOICE_COUNT 1
a set 0 VOICE_GLIDE 0.35
a set 0 AMP_FX 0.3
a length 0 64 7
a step 0 1 28 1 14
a step 0 19 28 0.5 5
a step 0 27 35 0.7 5
a step 0 33 38 0.9 13
a step 0 49 33 0.9 9
a step 0 60 35 0.5 4
a sound 2 24
a set 2 PART_LEVEL 0.8
a set 2 VOICE_COUNT 3
a set 2 AMP_FX 0.5
a set 2 AMP_PAN -0.3
a length 2 40 4
a step 2 1 52 0.9 4
a step 2 10 59 0.5 3
a step 2 18 62 0.7 5
a step 2 30 54 0.6 4
a set 0 FX_TYPE 1
a set 0 FX_PROGRAM 2
a set 0 FX_REVERB 0.6
b sound 0 89
b set 0 PART_LEVEL 0.8
b set 0 VOICE_COUNT 4
b length 0 28 7
b step 0 1 55 0.9 2
b step 0 4 62 0.6 2
b step 0 7 71 0.7 2
b step 0 11 69 0.5 2
b step 0 15 64 0.8 2
b step 0 18 67 0.5 2
b step 0 22 74 0.7 2
b step 0 26 66 0.5 2
b sound 1 0
b set 1 OSC_A_RADIO 2
b set 1 OSC_A_PLAYS 0
b station 1 FOUR_CELLOS
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.3
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 91
b set 2 PART_LEVEL 0.8
b set 2 VOICE_COUNT 5
b set 2 AMP_FX 0.12
b set 2 FILTER_FREQ 0.58
b length 2 14 7
b step 2 1 55 0.9 0.8
b step 2 2 62 0.4 0.8
b step 2 3 59 0.6 0.8
b step 2 4 57 0.4 0.8
b step 2 5 64 0.7 0.8
b step 2 6 62 0.4 0.8
b step 2 7 67 0.8 0.8
b step 2 8 59 0.4 0.8
b step 2 9 66 0.6 0.8
b step 2 10 62 0.5 0.8
b step 2 11 57 0.4 0.8
b step 2 12 52 0.8 0.8
b step 2 13 59 0.4 0.8
b step 2 14 50 0.6 0.8
b sound 3 0
b set 3 PART_LEVEL 0.8
b set 3 OSC_A_MODEL 1
b set 3 OSC_A_HARMONICS 0
b set 3 OSC_A_TIMBRE 0.06
b set 3 OSC_A_MORPH 0
b set 3 MUL_A 1
b set 3 FILTER_FREQ 0.4
b set 3 FILTER_ENV 0
b set 3 ENV1_TIME1 0.15
b set 3 ENV1_TIME3 0.9
b set 3 ENV1_TIME4 0.5
b set 3 VOICE_MODE 2
b set 3 VOICE_GLIDE 0.1
b set 3 VOICE_COUNT 1
b set 3 AMP_SPREAD 0
b set 3 AMP_FX 0
b length 3 64 7
b step 3 1 31 0.9 12
b step 3 17 36 0.8 12
b step 3 33 28 0.9 12
b step 3 49 38 0.8 10
a set 0 SOUND_LEVEL -0.028
a set 1 SOUND_LEVEL 0.421
a set 2 SOUND_LEVEL -0.348
a set 3 SOUND_LEVEL -0.085
b set 0 SOUND_LEVEL 0.395
b set 1 SOUND_LEVEL 0.452
b set 2 SOUND_LEVEL 0.307
b set 3 SOUND_LEVEL -0.434
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 50
a set 0 VOLUME 0.5
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 104
b set 0 VOLUME 0.5
)" },
  { "Numbers to terrain", "Plucks", SET_ALL, R"(a sound 0 14
a set 0 PART_LEVEL 0.8
a set 0 VOICE_COUNT 2
a set 0 AMP_FX 0.25
a length 0 48 7
a step 0 1 29 1 3
a step 0 8 29 0.7 1
a step 0 12 32 0.9 2
a step 0 19 29 1 4
a step 0 26 36 0.6 1
a step 0 31 27 1 3
a step 0 38 29 0.8 2
a step 0 44 35 0.9 2
a sound 1 0
a set 1 OSC_A_RADIO 1
a set 1 OSC_A_PLAYS 0
a station 1 NUMBERS
a set 1 OSC_A_TIMBRE 0
a set 1 OSC_A_MORPH 0.5
a set 1 MUL_B 0
a set 1 FILTER_FREQ 0.92
a set 1 FILTER_RESO 0.1
a set 1 FILTER_ENV 0
a set 1 FILTER_KEY 0
a set 1 ENV1_TIME1 0.35
a set 1 ENV1_TIME3 1
a set 1 ENV1_TIME4 0.7
a set 1 AMP_VEL 0
a set 1 AMP_SPREAD 0
a set 1 AMP_FX 0.5
a set 1 VOICE_MODE 2
a set 1 VOICE_COUNT 1
a set 1 PART_LEVEL 1
a length 1 4 4
a step 1 1 60 0.9 4.5
a set 1 OSC_B_MODEL 1
a set 1 OSC_B_HARMONICS 0
a set 1 OSC_B_TIMBRE 0
a set 1 OSC_B_MORPH 0
a set 1 OSC_B_TUNE 5
a set 1 MUL_A 0.25
a set 1 MUL_AB 1
a sound 2 16
a set 2 PART_LEVEL 0.8
a set 2 VOICE_COUNT 3
a set 2 AMP_PAN 0.35
a set 2 AMP_FX 0.5
a length 2 26 7
a step 2 3 65 0.7 1
a step 2 6 72 0.4 1
a step 2 10 63 0.8 1
a step 2 17 68 0.6 1
a step 2 18 68 0.3 1
a step 2 24 77 0.5 1
a sound 3 0
a set 3 PART_LEVEL 0.8
a set 3 OSC_A_MODEL 15
a set 3 OSC_A_HARMONICS 0.55
a set 3 OSC_A_TIMBRE 0.5
a set 3 OSC_A_MORPH 0.22
a set 3 OSC_A_DRIFT 0
a set 3 MUL_A 1
a set 3 FILTER_FREQ 0.88
a set 3 FILTER_ENV 0
a set 3 ENV1_TIME1 0
a set 3 ENV1_TIME3 1
a set 3 ENV1_TIME4 0.5
a set 3 AMP_VEL 0.8
a set 3 AMP_SPREAD 0.5
a set 3 AMP_FX 0.2
a set 3 VOICE_COUNT 1
a length 3 19 7
a step 3 1 60 0.9 0.5
a step 3 2 60 0.3 0.5
a step 3 4 60 0.6 0.5
a step 3 7 60 0.9 0.5
a step 3 9 60 0.4 0.5
a step 3 10 60 0.4 0.5
a step 3 11 60 0.5 0.5
a step 3 14 60 0.9 0.5
a step 3 17 60 0.5 0.5
a step 3 19 60 0.8 0.5
a sound 4 0
a set 4 PART_LEVEL 0.8
a set 4 OSC_A_MODEL 13
a set 4 OSC_A_HARMONICS 0.3
a set 4 OSC_A_TIMBRE 0.3
a set 4 OSC_A_MORPH 0.45
a set 4 OSC_A_DRIFT 0
a set 4 MUL_A 1
a set 4 FILTER_FREQ 0.6
a set 4 FILTER_ENV 0
a set 4 ENV1_TIME1 0
a set 4 ENV1_TIME3 1
a set 4 ENV1_TIME4 0.5
a set 4 AMP_SPREAD 0
a set 4 AMP_FX 0.03
a set 4 VOICE_MODE 2
a set 4 VOICE_COUNT 1
a length 4 24 7
a step 4 1 33 1 1
a step 4 6 33 0.6 1
a step 4 12 33 0.9 1
a step 4 19 33 1 1
a step 4 22 33 0.5 1
a set 0 FX_TYPE 1
a set 0 FX_PROGRAM 8
a set 0 FX_REVERB 0.4
b sound 0 0
b set 0 PART_LEVEL 0.8
b set 0 VOICE_COUNT 6
b set 0 OSC_A_MODEL 21
b set 0 OSC_A_HARMONICS 0.35
b set 0 OSC_A_TIMBRE 0.35
b set 0 OSC_A_MORPH 0.4
b set 0 OSC_A_TIMBRE_SRC 10
b set 0 OSC_A_TIMBRE_MOD 0.35
b set 0 LFO1_RATE 0.22
b set 0 MUL_A 0.8
b set 0 MUL_B 0
b set 0 FILTER_FREQ 0.52
b set 0 FILTER_ENV 0
b set 0 ENV1_TIME1 0.72
b set 0 ENV1_TIME3 1
b set 0 ENV1_TIME4 0.8
b set 0 AMP_SPREAD 1
b set 0 AMP_FX 0.5
b length 0 64 4
b step 0 1 38 0.7 16
b step 0 17 34 0.7 16
b step 0 33 41 0.7 16
b step 0 49 43 0.7 16
b chord 0 1 7 12 15
b chord 0 17 7 12 16
b chord 0 33 7 12 16
b chord 0 49 7 12 15
b sound 1 0
b set 1 OSC_A_RADIO 2
b set 1 OSC_A_PLAYS 0
b station 1 PLUCKS
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.4
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 12
b set 2 PART_LEVEL 0.8
b set 2 VOICE_COUNT 4
b set 2 AMP_FX 0.6
b length 2 52 4
b step 2 4 52 0.5 1
b step 2 12 57 0.6 1
b step 2 13 62 0.35 1
b step 2 24 53 0.5 1
b step 2 35 60 0.4 1
b step 2 42 55 0.5 1
b step 2 43 57 0.3 1
b set 0 FX_TYPE 1
b set 0 FX_PROGRAM 1
b set 0 FX_REVERB 0.6
a set 0 SOUND_LEVEL 0.41
a set 1 SOUND_LEVEL 0.525
a set 2 SOUND_LEVEL 0.514
a set 3 SOUND_LEVEL 0.687
a set 4 SOUND_LEVEL 0.561
b set 0 SOUND_LEVEL -0.42
b set 1 SOUND_LEVEL 0.233
b set 2 SOUND_LEVEL 0.597
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 138
a set 0 VOLUME 0.55
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 52
b set 0 VOLUME 0.55
)" },
  { "Double bass to Zbrueva", "Zbrueva 1903", SET_ALL, R"(a sound 0 0
a set 0 OSC_A_RADIO 1
a set 0 OSC_A_PLAYS 0
a station 0 CONTRABASS
a set 0 OSC_A_TIMBRE 0
a set 0 OSC_A_MORPH 0.5
a set 0 MUL_A 1
a set 0 MUL_B 0
a set 0 FILTER_FREQ 0.92
a set 0 FILTER_RESO 0.1
a set 0 FILTER_ENV 0
a set 0 FILTER_KEY 0
a set 0 ENV1_TIME1 0.35
a set 0 ENV1_TIME3 1
a set 0 ENV1_TIME4 0.7
a set 0 AMP_VEL 0
a set 0 AMP_SPREAD 0
a set 0 AMP_FX 0.18
a set 0 VOICE_MODE 2
a set 0 VOICE_COUNT 1
a set 0 PART_LEVEL 1
a length 0 4 4
a step 0 1 60 0.9 4.5
a sound 1 47
a set 1 VOICE_COUNT 6
a set 1 PART_LEVEL 0.95
a set 1 AMP_FX 0.15
a length 1 32 7
a step 1 1 57 0.7 2
a step 1 4 64 0.5 2
a step 1 6 72 0.6 2
a step 1 9 67 0.45 2
a step 1 12 62 0.6 3
a step 1 15 64 0.5 2
a step 1 18 60 0.7 2
a step 1 21 67 0.5 2
a step 1 23 71 0.6 3
a step 1 27 64 0.5 2
a step 1 29 74 0.6 4
a sound 2 53
a set 2 SOUND_LEVEL 0.65
a set 2 VOICE_COUNT 3
a set 2 PART_LEVEL 0.8
a set 2 AMP_FX 0.08
a set 2 AMP_PAN -0.3
a length 2 24 7
a step 2 1 60 0.9 0.5
a step 2 4 64 0.5 0.5
a step 2 5 67 0.7 0.5
a step 2 8 60 0.5 0.5
a step 2 11 62 0.9 0.5
a step 2 14 67 0.5 0.5
a step 2 16 60 0.7 0.5
a step 2 19 64 0.9 0.5
a step 2 20 64 0.5 0.5
a step 2 23 69 0.6 0.5
a sound 3 59
a set 3 SOUND_LEVEL 0.5
a set 3 VOICE_COUNT 3
a set 3 PART_LEVEL 0.8
a set 3 AMP_FX 0.12
a length 3 16 7
a step 3 1 60 0.9 2
a step 3 7 70 0.6 1
a step 3 8 70 0.4 1
a step 3 11 60 0.6 1
a step 3 13 69 0.7 1
a set 0 FX_TYPE 1
a set 0 FX_PROGRAM 1
a set 0 FX_REVERB 0.2
b sound 0 61
b set 0 SOUND_LEVEL -0.15
b set 0 VOICE_COUNT 5
b set 0 PART_LEVEL 0.62
b set 0 AMP_FX 0.5
b set 0 OSC_A_HARMONICS 0.7
b set 0 OSC_A_TIMBRE 0.5
b set 0 OSC_A_MORPH 1
b set 0 OSC_A_DECAY 0.8
b set 0 OSC_A_COLOUR 0.3
b length 0 64 4
b step 0 1 45 0.7 16
b step 0 17 50 0.7 16
b step 0 33 45 0.7 16
b step 0 49 52 0.6 16
b chord 0 1 7 15
b chord 0 17 7 12
b chord 0 33 7 12
b chord 0 49 5 12
b sound 1 0
b set 1 OSC_A_RADIO 2
b set 1 OSC_A_PLAYS 0
b station 1 LULLABY
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.55
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b set 1 SOUND_LEVEL 0.25
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 45
b set 2 SOUND_LEVEL 0.7
b set 2 VOICE_COUNT 3
b set 2 PART_LEVEL 0.6
b set 2 AMP_FX 0.5
b length 2 32 4
b step 2 1 64 0.5 8
b step 2 9 60 0.5 8
b step 2 17 57 0.5 8
b step 2 25 59 0.5 8
b sound 3 46
b set 3 SOUND_LEVEL 0.65
b set 3 VOICE_COUNT 5
b set 3 PART_LEVEL 0.7
b set 3 AMP_FX 0.5
b set 3 ENV1_TIME4 0.78
b length 3 48 4
b step 3 5 76 0.35 6
b step 3 8 84 0.25 6
b step 3 16 81 0.3 6
b step 3 27 79 0.35 6
b step 3 30 76 0.3 6
b step 3 41 74 0.35 8
b set 0 FX_TYPE 1
b set 0 FX_PROGRAM 4
b set 0 FX_REVERB 0.66
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 104
a set 0 VOLUME 0.55
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 60
b set 0 VOLUME 0.55
)" },
  { "Cellos to phase", "Slide guitar", SET_ALL, R"(a sound 0 83
a set 0 PART_LEVEL 0.8
a set 0 VOICE_COUNT 2
a set 0 AMP_FX 0.9
a set 0 FILTER_FOLD 0.12
a set 0 LFO1_RATE 0.25
a set 0 FILTER_MOD 0
a length 0 24 4
a step 0 1 33 0.9 6
a step 0 9 40 0.6 3
a step 0 13 29 0.9 7
a step 0 21 28 0.6 3
a sound 1 0
a set 1 OSC_A_RADIO 1
a set 1 OSC_A_PLAYS 0
a station 1 DARK_CELLOS
a set 1 OSC_A_TIMBRE 0
a set 1 OSC_A_MORPH 0.5
a set 1 MUL_A 1
a set 1 MUL_B 0
a set 1 FILTER_FREQ 0.92
a set 1 FILTER_RESO 0.1
a set 1 FILTER_ENV 0
a set 1 FILTER_KEY 0
a set 1 ENV1_TIME1 0.35
a set 1 ENV1_TIME3 1
a set 1 ENV1_TIME4 0.7
a set 1 AMP_VEL 0
a set 1 AMP_SPREAD 0
a set 1 AMP_FX 0.95
a set 1 VOICE_MODE 2
a set 1 VOICE_COUNT 1
a set 1 PART_LEVEL 1
a length 1 4 4
a step 1 1 60 0.9 4.5
a sound 2 84
a set 2 PART_LEVEL 0.8
a set 2 VOICE_COUNT 4
a set 2 AMP_FX 0.6
a length 2 44 7
a step 2 1 69 0.9 1
a step 2 4 76 0.5 1
a step 2 14 72 0.7 1
a step 2 15 71 0.4 1
a step 2 26 81 0.6 1
a step 2 34 64 0.8 1
a step 2 37 65 0.5 1
a set 0 FX_TYPE 3
a set 0 FX_PROGRAM 2
a set 0 FX_QUALITY 2
a set 0 FX_DRYWET 1
b sound 3 0
b set 3 PART_LEVEL 0.8
b set 3 VOICE_COUNT 8
b set 3 OSC_A_MODEL 22
b set 3 OSC_A_HARMONICS 0.5
b set 3 OSC_A_TIMBRE 0.6
b set 3 OSC_A_MORPH 0.5
b set 3 MUL_A 0.8
b set 3 MUL_B 0
b set 3 FILTER_FREQ 0.55
b set 3 FILTER_ENV 0
b set 3 ENV1_TIME1 0.5
b set 3 ENV1_TIME3 1
b set 3 ENV1_TIME4 0.66
b set 3 AMP_SPREAD 1
b set 3 VFX_TYPE 3
b set 3 VFX_AMOUNT 0.9
b set 3 VFX_MOVE 0.35
b set 3 AMP_FX 0.3
b length 3 48 4
b step 3 1 50 0.7 12
b step 3 13 47 0.7 12
b step 3 25 43 0.7 12
b step 3 37 45 0.7 12
b chord 3 1 7 14 16
b chord 3 13 7 15 19
b chord 3 25 7 16 23
b chord 3 37 7 14 16
b sound 1 0
b set 1 OSC_A_RADIO 2
b set 1 OSC_A_PLAYS 0
b station 1 SLIDE_GUITAR
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.4
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 5
b set 2 PART_LEVEL 0.8
b set 2 VOICE_COUNT 5
b set 2 AMP_FX 0.35
b set 2 AMP_PAN 0.2
b set 2 FILTER_FREQ 0.6
b length 2 24 4
b step 2 1 62 0.8 1.5
b step 2 2 66 0.55 1.5
b step 2 3 69 0.55 1.5
b step 2 4 76 0.55 1.5
b step 2 5 69 0.55 1.5
b step 2 6 66 0.55 1.5
b step 2 7 59 0.8 1.5
b step 2 8 62 0.55 1.5
b step 2 9 66 0.55 1.5
b step 2 10 69 0.55 1.5
b step 2 11 66 0.55 1.5
b step 2 12 62 0.55 1.5
b step 2 13 55 0.8 1.5
b step 2 14 59 0.55 1.5
b step 2 15 62 0.55 1.5
b step 2 16 66 0.55 1.5
b step 2 17 62 0.55 1.5
b step 2 18 59 0.55 1.5
b step 2 19 57 0.8 1.5
b step 2 20 64 0.55 1.5
b step 2 21 67 0.55 1.5
b step 2 22 71 0.55 1.5
b step 2 23 67 0.55 1.5
b step 2 24 64 0.55 1.5
b set 0 VOICE_COUNT 1
b set 0 FX_TYPE 1
b set 0 FX_PROGRAM 4
b set 0 FX_REVERB 0.55
a set 0 SOUND_LEVEL 0.865
a set 1 SOUND_LEVEL 0.446
a set 2 SOUND_LEVEL 0.177
a set 3 SOUND_LEVEL 0.549
b set 1 SOUND_LEVEL 0.44
b set 2 SOUND_LEVEL -0.391
b set 3 SOUND_LEVEL 0.418
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 54
a set 0 VOLUME 0.5
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 72
b set 0 VOLUME 0.5
)" },
  { "Pine tree to chiptune", "Piano box", SET_ALL, R"(a sound 0 51
a set 0 PART_LEVEL 0.8
a set 0 VOICE_COUNT 3
a set 0 AMP_FX 0.12
a length 0 20 7
a step 0 1 45 1 1
a step 0 4 45 0.5 1
a step 0 6 52 0.8 1
a step 0 10 43 0.9 1
a step 0 11 43 0.4 1
a step 0 14 48 0.9 1
a step 0 17 57 0.5 1
a step 0 19 50 0.7 1
a sound 1 0
a set 1 OSC_A_RADIO 1
a set 1 OSC_A_PLAYS 0
a station 1 PINE_TREE
a set 1 OSC_A_TIMBRE 0
a set 1 OSC_A_MORPH 0.5
a set 1 MUL_A 1
a set 1 MUL_B 0
a set 1 FILTER_FREQ 0.92
a set 1 FILTER_RESO 0.1
a set 1 FILTER_ENV 0
a set 1 FILTER_KEY 0
a set 1 ENV1_TIME1 0.35
a set 1 ENV1_TIME3 1
a set 1 ENV1_TIME4 0.7
a set 1 AMP_VEL 0
a set 1 AMP_SPREAD 0
a set 1 AMP_FX 0.25
a set 1 VOICE_MODE 2
a set 1 VOICE_COUNT 1
a set 1 PART_LEVEL 1
a length 1 4 4
a step 1 1 60 0.9 4.5
a sound 2 21
a set 2 PART_LEVEL 0.8
a set 2 VOICE_COUNT 3
a set 2 AMP_PAN 0.3
a set 2 AMP_FX 0.15
a length 2 28 7
a step 2 1 45 0.9 1
a step 2 5 48 0.6 1
a step 2 8 50 0.9 1
a step 2 12 45 0.5 1
a step 2 15 52 0.8 1
a step 2 16 50 0.5 1
a step 2 21 43 0.9 1
a step 2 26 48 0.6 1
a sound 3 53
a set 3 PART_LEVEL 0.8
a set 3 VOICE_COUNT 3
a set 3 AMP_PAN -0.35
a set 3 AMP_FX 0.1
a length 3 22 7
a step 3 3 60 0.7 0.5
a step 3 7 64 0.9 0.5
a step 3 8 67 0.5 0.5
a step 3 14 60 0.8 0.5
a step 3 18 62 0.6 0.5
a step 3 19 62 0.9 0.5
a step 3 20 62 0.4 0.5
a sound 4 23
a set 4 PART_LEVEL 0.8
a set 4 VOICE_COUNT 2
a set 4 AMP_FX 0.05
a length 4 32 7
a step 4 1 33 1 2
a step 4 7 33 0.6 1
a step 4 12 36 0.9 2
a step 4 17 38 0.9 2
a step 4 23 33 0.7 1
a step 4 28 31 1 3
a set 0 FX_TYPE 2
b sound 0 0
b set 0 PART_LEVEL 0.8
b set 0 VOICE_COUNT 4
b set 0 OSC_A_MODEL 23
b set 0 OSC_A_HARMONICS 0.1
b set 0 OSC_A_TIMBRE 0.5
b set 0 OSC_A_MORPH 0.5
b set 0 MUL_A 1
b set 0 MUL_B 0
b set 0 FILTER_FREQ 0.58
b set 0 FILTER_ENV 0.15
b set 0 ENV1_TIME1 0
b set 0 ENV1_TIME2 0.6
b set 0 ENV1_TIME3 0.4
b set 0 ENV1_TIME4 0.45
b set 0 ENV2_TIME2 0.35
b set 0 ENV2_TIME3 0
b set 0 AMP_SPREAD 0.9
b set 0 AMP_FX 0.5
b length 0 64 7
b step 0 1 60 0.8 0.6
b step 0 2 64 0.4 0.6
b step 0 3 67 0.4 0.6
b step 0 4 71 0.4 0.6
b step 0 5 60 0.8 0.6
b step 0 6 64 0.4 0.6
b step 0 7 67 0.4 0.6
b step 0 8 71 0.4 0.6
b step 0 9 60 0.8 0.6
b step 0 10 64 0.4 0.6
b step 0 11 67 0.4 0.6
b step 0 12 71 0.4 0.6
b step 0 13 60 0.8 0.6
b step 0 14 64 0.4 0.6
b step 0 15 67 0.4 0.6
b step 0 16 71 0.4 0.6
b step 0 17 53 0.8 0.6
b step 0 18 57 0.4 0.6
b step 0 19 60 0.4 0.6
b step 0 20 67 0.4 0.6
b step 0 21 53 0.8 0.6
b step 0 22 57 0.4 0.6
b step 0 23 60 0.4 0.6
b step 0 24 67 0.4 0.6
b step 0 25 53 0.8 0.6
b step 0 26 57 0.4 0.6
b step 0 27 60 0.4 0.6
b step 0 28 67 0.4 0.6
b step 0 29 53 0.8 0.6
b step 0 30 57 0.4 0.6
b step 0 31 60 0.4 0.6
b step 0 32 67 0.4 0.6
b step 0 33 62 0.8 0.6
b step 0 34 65 0.4 0.6
b step 0 35 69 0.4 0.6
b step 0 36 72 0.4 0.6
b step 0 37 62 0.8 0.6
b step 0 38 65 0.4 0.6
b step 0 39 69 0.4 0.6
b step 0 40 72 0.4 0.6
b step 0 41 62 0.8 0.6
b step 0 42 65 0.4 0.6
b step 0 43 69 0.4 0.6
b step 0 44 72 0.4 0.6
b step 0 45 62 0.8 0.6
b step 0 46 65 0.4 0.6
b step 0 47 69 0.4 0.6
b step 0 48 72 0.4 0.6
b step 0 49 55 0.8 0.6
b step 0 50 59 0.4 0.6
b step 0 51 62 0.4 0.6
b step 0 52 69 0.4 0.6
b step 0 53 55 0.8 0.6
b step 0 54 59 0.4 0.6
b step 0 55 62 0.4 0.6
b step 0 56 69 0.4 0.6
b step 0 57 55 0.8 0.6
b step 0 58 59 0.4 0.6
b step 0 59 62 0.4 0.6
b step 0 60 69 0.4 0.6
b step 0 61 55 0.8 0.6
b step 0 62 59 0.4 0.6
b step 0 63 62 0.4 0.6
b step 0 64 69 0.4 0.6
b sound 1 0
b set 1 OSC_A_RADIO 2
b set 1 OSC_A_PLAYS 0
b station 1 PIANO_BOX
b set 1 OSC_A_TIMBRE 0
b set 1 OSC_A_MORPH 0.5
b set 1 MUL_A 1
b set 1 MUL_B 0
b set 1 FILTER_FREQ 0.92
b set 1 FILTER_RESO 0.1
b set 1 FILTER_ENV 0
b set 1 FILTER_KEY 0
b set 1 ENV1_TIME1 0.35
b set 1 ENV1_TIME3 1
b set 1 ENV1_TIME4 0.7
b set 1 AMP_VEL 0
b set 1 AMP_SPREAD 0
b set 1 AMP_FX 0.35
b set 1 VOICE_MODE 2
b set 1 VOICE_COUNT 1
b set 1 PART_LEVEL 1
b length 1 4 4
b step 1 1 60 0.9 4.5
b sound 2 4
b set 2 PART_LEVEL 0.8
b set 2 VOICE_MODE 2
b set 2 VOICE_COUNT 1
b set 2 VOICE_GLIDE 0.45
b set 2 ENV1_TIME1 0.3
b set 2 ENV1_TIME4 0.55
b set 2 AMP_FX 0.45
b length 2 64 7
b step 2 1 52 0.8 11
b step 2 13 55 0.6 5
b step 2 19 57 0.8 13
b step 2 33 62 0.9 9
b step 2 43 60 0.6 5
b step 2 49 59 0.8 14
b sound 3 15
b set 3 PART_LEVEL 0.8
b set 3 VOICE_COUNT 2
b length 3 64 7
b step 3 1 48 0.7 14
b step 3 17 41 0.7 14
b step 3 33 50 0.7 14
b step 3 49 43 0.7 14
b chord 3 1 7 0 0
b chord 3 17 7 0 0
b chord 3 33 7 0 0
b chord 3 49 7 0 0
b sound 4 0
b set 4 PART_LEVEL 0.8
b set 4 OSC_A_MODEL 13
b set 4 OSC_A_HARMONICS 0.3
b set 4 OSC_A_TIMBRE 0.3
b set 4 OSC_A_MORPH 0.45
b set 4 OSC_A_DRIFT 0
b set 4 MUL_A 1
b set 4 FILTER_FREQ 0.6
b set 4 FILTER_ENV 0
b set 4 ENV1_TIME1 0
b set 4 ENV1_TIME3 1
b set 4 ENV1_TIME4 0.5
b set 4 AMP_SPREAD 0
b set 4 AMP_FX 0.03
b set 4 VOICE_MODE 2
b set 4 VOICE_COUNT 1
b length 4 32 7
b step 4 1 33 0.7 1
b step 4 7 33 0.4 1
b step 4 17 33 0.7 1
b step 4 29 33 0.4 1
b set 0 FX_TYPE 1
b set 0 FX_PROGRAM 9
b set 0 FX_REVERB 0.5
a set 0 SOUND_LEVEL 0.067
a set 1 SOUND_LEVEL 0.498
a set 2 SOUND_LEVEL 0.03
a set 3 SOUND_LEVEL 0.48
b set 0 SOUND_LEVEL 0.563
b set 1 SOUND_LEVEL 0.54
b set 2 SOUND_LEVEL -0.321
b set 3 SOUND_LEVEL -0.045
a set 4 SOUND_LEVEL 0.098
b set 4 SOUND_LEVEL 0.368
a set 0 SEQ_PLAY 1
a set 0 SEQ_CLOCK 1
a set 0 SEQ_TEMPO 94
a set 0 VOLUME 0.45
b set 0 SEQ_PLAY 1
b set 0 SEQ_CLOCK 1
b set 0 SEQ_TEMPO 82
b set 0 VOLUME 0.45
)" },
};
const int kNumMorphs = sizeof(kMorphs) / sizeof(kMorphs[0]);
const char* MorphName(int i) { return kMorphs[i].name; }
int MorphStations(int i) { return kMorphs[i].stations; }

static const struct { const char* name; int stations, place; } kNamed[] = { { "CONTRABASS", SET_ALL, D_CONTRABASS }, { "COURTNEY", SET_ALL, D_COURTNEY }, { "DARK_CELLOS", SET_ALL, D_DARK_CELLOS }, { "FOUR_CELLOS", SET_ALL, D_FOUR_CELLOS }, { "HORN", SET_ALL, D_HORN }, { "HUMMING", SET_ALL, D_HUMMING }, { "KAIT", SET_ALL, D_KAIT }, { "LULLABY", SET_ALL, D_LULLABY }, { "NUMBERS", SET_ALL, D_NUMBERS }, { "PIANO_BOX", SET_ALL, D_PIANO_BOX }, { "PINE_TREE", SET_ALL, D_PINE_TREE }, { "PLUCKS", SET_ALL, D_PLUCKS }, { "SEA_ORGAN", SET_ALL, D_SEA_ORGAN }, { "SLIDE_GUITAR", SET_ALL, D_SLIDE_GUITAR }, { "WIND_HARP", SET_ALL, D_WIND_HARP } };
static int Find(const char* symbol) { for (int p = 0; p < NUM_PARAMS; ++p) if (!strcmp(kParams[p].symbol, symbol)) return p; return -1; }

bool LoadMorph(int index, float* host, Bank* bank, There* there) {
  if (index < 0 || index >= kNumMorphs) return false;
  std::unique_ptr<There> own; if (!there) { own.reset(new There); there = own.get(); }
  *there = There(); there->whole = true; there->name[kNumParts] = kMorphs[index].end;
  float* const h[2] = { host, there->v }; PartPattern here[kNumParts]; bool used[kNumParts] = { false }, good = true;
  for (float* q : h) for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); q[i] = DefaultOf(part, p); }
  for (const char* s = kMorphs[index].text; *s; ) {
    const char* const end = strchr(s, '\n'); char line[96]; const int n = int(end - s) < 95 ? int(end - s) : 95; memcpy(line, s, n); line[n] = 0; s = end + 1;
    char e, what[16], rest[80] = ""; int k, at = 0;
    if (sscanf(line, "%c %15s %d %n", &e, what, &k, &at) < 3 || k < 0 || k >= kNumParts) { good = false; continue; }
    snprintf(rest, sizeof(rest), "%s", line + at);
    float* const q = h[e == 'b']; PartPattern& w = e == 'b' ? there->pattern[k] : here[k]; if (e == 'a' && (!strcmp(what, "length") || !strcmp(what, "step"))) used[k] = true;
    char name[40]; int nr = 0, i = 0, j = 0, l = 0;
    // The numbers have a point in them, whatever language the computer speaks.
    const auto Number = [](const char* t) { float sign = 1, v = 0, by = 1; if (*t == '-') { sign = -1; ++t; } for (; *t >= '0' && *t <= '9'; ++t) v = 10 * v + (*t - '0'); if (*t == '.') for (++t; *t >= '0' && *t <= '9'; ++t) v += (*t - '0') * (by *= .1f); return sign * v; };
    if (!strcmp(what, "sound")) LoadSound(atoi(rest), k, q);
    else if (!strcmp(what, "set")) { sscanf(rest, "%39s", name); const int p = Find(name); if (p < 0) good = false; else q[HostIndex(k, p)] = Number(strchr(rest, ' ') + 1); }
    else if (!strcmp(what, "station")) { bool there_is = false; for (const auto& d : kNamed) if (!strcmp(d.name, rest) && d.stations == kMorphs[index].stations) { q[HostIndex(k, OSC_A_HARMONICS)] = (d.place + .5f) / (d.stations == SET_46 ? int(kStations46) : int(kAllStations)); there_is = true; } good &= there_is; }
    else if (!strcmp(what, "length")) { sscanf(rest, "%d %d", &i, &j); w.length = i; w.rate = j; }
    else if (!strcmp(what, "step")) {
      char vel[16], len[16]; if (sscanf(rest, "%d %d %15s %15s", &nr, &i, vel, len) < 4 || nr < 1 || nr > kMaxSteps) { good = false; continue; }
      PatternStep& t = w.step[nr - 1]; t.bits = T_ALL; t.note = (signed char)(i - int(q[HostIndex(k, SEQ_ROOT)])); t.velocity = Number(vel); t.length = Number(len);
    }
    else if (!strcmp(what, "chord")) { if (sscanf(rest, "%d %d %d %d", &nr, &i, &j, &l) < 2 || nr < 1 || nr > kMaxSteps) { good = false; continue; } const int c[3] = { i, j, l }; for (int z = 0; z < 3; ++z) w.step[nr - 1].chord[z] = (signed char)c[z]; }
    else if (!strcmp(what, "lock")) { char v[16]; if (sscanf(rest, "%d %39s %15s", &nr, name, v) < 3) { good = false; continue; } const int p = Find(name); if (p < 0 || !IsLockable(p) || !w.Put({ short(nr - 1), short(p), PlaceOf(p, Number(v)), 0, W_ALWAYS })) good = false; }
    else good = false;
  }
  for (float* q : h) {      // the last line of the matrix: the wheel moves FRAME
    const int slot = SlotParam(kNumSlots - 1); q[HostIndex(0, slot)] = SRC_WHEEL; q[HostIndex(0, slot + 2)] = 1;
    for (int i = 0; i < kNumDestinations; ++i) if (kDestinations[i].param == FRAME) q[HostIndex(0, slot + 1)] = float(i);
    q[HostIndex(0, FRAME)] = 0; q[HostIndex(0, FRAME_TUNING)] = TUNING_IN_KEY;
  }
  *bank = Bank(); for (int k = 0; k < kNumParts; ++k) if (used[k]) bank->at[0][k] = std::make_shared<const PartPattern>(here[k]);
  return good;
}
}  // namespace xxl
