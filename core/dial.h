// The dials of RADIO: in which order the built-in stations come, and how fast each plays so that they are in tune with each other.
// SET_ALL has every station there ever was, in banks that are named after what is in them. MORPH and HARMONICS let in the station before or after.
// What sings is in A = 440, and nearly all of it in one of two scales with six notes in common: the white keys (dark, with F), or those with F# (light).
// Songs count on the order, and on the speeds, once they have been given out: then there has to be a new list, with a new word (kSets in radio.cc).
// Nothing is taken off a dial again: what comes, comes beside the rest.
#pragma once

namespace xxl {
enum DialPlace : unsigned char {
  D_VINYL, D_CHOIR, D_SHORTWAVE, D_NUMBERS, D_STATIC, D_OLD_RECORD, D_SCANNER, D_LOCKED_GROOVE, D_AURORA, D_MACHINES,      // LP, RADIO
  D_BOWL, D_HORN, D_BELLS, D_PINE_TREE, D_SLIDE_GUITAR, D_SEA_ORGAN, D_ICE,      // BELLS, HORN
  D_HUMMING, D_KAIT, D_WHISPERS, D_COURTNEY, D_CASTRATO, D_PRAYER, D_SIREN, D_THE_RAVEN, D_LULLABY, D_PELLEAS,      // VOICES
  D_FISK_SINGERS, D_EAGLE, D_WERE_YOU_THERE, D_BLACK_TRAIN, D_STEAL_AWAY, D_NEED_OF_PRAYER, D_SURRENDER,      // GOSPEL
  D_FIRE, D_EMBERS, D_FIRE_2, D_WIND_HARP, D_RAIN, D_LEAVES, D_ROOF, D_RAIN_2, D_BROOK, D_WATER, D_BUBBLES, D_WAVES,      // FIRE, WATER
  D_DARK_CELLOS, D_FOUR_CELLOS, D_CONTRABASS, D_TINY_CLICKS, D_LOW_SECTION, D_PIANO_BOX, D_DEEP_ROOM, D_PLUCKS, D_WIRES, D_RUSTLE, D_MOANING_BASS, D_PULSE, D_DRONE_IN_D,      // CHAMBER
  D_NIGHTINGALE, D_WIND, D_OWL, D_TREES, D_BIRDS, D_WIND_2, D_THUNDER, D_SURF,      // WIND, BIRDS
  D_FOOTSTEPS, D_WOOD, D_SAW, D_CUPS, D_HINGES, D_CLAY, D_BOTTLES, D_CUTLERY,      // WOOD, CLAY
  D_PAPER, D_TOOLBOX, D_CRINKLE, D_CLOCKWORK, D_CLOTH, D_RATCHETS, D_PENCIL,      // PAPER, METAL
  kAllStations
};
struct Scene { const char* name; int first, bed; };      // bed: what is heard softly between two stations that are not weather themselves. -1: nothing
const Scene kScenes[] = { { "LP, RADIO", D_VINYL, D_VINYL }, { "BELLS, HORN", D_BOWL, D_WAVES }, { "VOICES", D_HUMMING, D_RAIN }, { "GOSPEL", D_FISK_SINGERS, D_VINYL }, { "FIRE, WATER", D_FIRE, D_RAIN }, { "CHAMBER", D_DARK_CELLOS, D_WAVES }, { "WIND, BIRDS", D_NIGHTINGALE, D_BIRDS }, { "WOOD, CLAY", D_FOOTSTEPS, -1 }, { "PAPER, METAL", D_PAPER, -1 } };
const int kNumBanks = sizeof(kScenes) / sizeof(kScenes[0]);

// The second dial, of 44 stations. Songs made with it keep it, and its order.
enum Dial44Place : unsigned char {
  E_VINYL, E_CHOIR, E_SHORTWAVE, E_NUMBERS, E_NIGHTINGALE,      // NIGHT
  E_OWL, E_WIND_HARP, E_RAIN, E_COURTNEY, E_BIRDS, E_DRONE_IN_D,      // DAWN
  E_WAVES, E_DARK_CELLOS, E_FOUR_CELLOS, E_HORN, E_SEA_ORGAN, E_ICE, E_HUMMING,      // SEA
  E_ROOF, E_THE_RAVEN, E_LULLABY, E_PLUCKS, E_TINY_CLICKS, E_PIANO_BOX,      // HOUSE
  E_BOWL, E_LOW_SECTION, E_DEEP_ROOM, E_FIRE, E_BELLS,      // CHAPEL
  E_LEAVES, E_SLIDE_GUITAR, E_BROOK, E_KAIT, E_WIRES,      // PORCH
  E_TREES, E_PINE_TREE, E_CONTRABASS, E_WOOD, E_MOANING_BASS, E_PAPER,      // TIMBER
  E_THUNDER, E_SIREN, E_WIND, E_SURF,      // STORM
  kStations44
};
const Scene kScenes44[] = { { "NIGHT", E_VINYL, E_VINYL }, { "DAWN", E_OWL, E_BIRDS }, { "SEA", E_WAVES, E_WAVES }, { "HOUSE", E_ROOF, E_ROOF }, { "CHAPEL", E_BOWL, E_FIRE }, { "PORCH", E_LEAVES, E_BROOK }, { "TIMBER", E_TREES, E_TREES }, { "STORM", E_THUNDER, E_SURF } };

// The first dial. Songs made with it keep it, and its order.
enum Dial46Place : unsigned char {
  V_VINYL, V_CHOIR, V_NUMBERS, V_SHORTWAVE, V_THE_RAVEN, V_LULLABY, V_OWL, V_WIND_HARP,
  V_RAIN, V_COURTNEY, V_NIGHTINGALE, V_DRONE_IN_D, V_WATER, V_DARK_CELLOS, V_THUNDER, V_SIREN,
  V_ICE, V_HUMMING, V_CLOCKWORK, V_PLUCKS, V_WHISPERS, V_PIANO_BOX, V_WIND, V_PELLEAS,
  V_BOWL, V_FIRE, V_CASTRATO, V_BELLS, V_LOW_SECTION, V_PRAYER, V_OLD_RECORD, V_SLIDE_GUITAR,
  V_CRINKLE, V_KAIT, V_TINY_CLICKS, V_WIRES, V_SAW, V_CONTRABASS, V_WOOD, V_MOANING_BASS,
  V_CLAY, V_PULSE, V_SCANNER, V_PAPER, V_DEEP_ROOM, V_AURORA,
  kStations46
};
const Scene kScenes46[] = { { "NIGHT", V_VINYL, -1 }, { "DAWN", V_OWL, -1 }, { "SEA", V_WATER, -1 }, { "HOUSE", V_CLOCKWORK, -1 }, { "CHAPEL", V_BOWL, -1 }, { "PORCH", V_OLD_RECORD, -1 }, { "TIMBER", V_SAW, -1 }, { "ORBIT", V_PULSE, -1 } };

// An earlier list: 53 stations, as they came, in their own tuning. Songs made with it keep it.
enum WasPlace : unsigned char {
  W_VINYL, W_CHOIR, W_NUMBERS, W_SHORTWAVE, W_THE_RAVEN, W_STATIC, W_LULLABY, W_RAIN,
  W_PIANO_BOX, W_CUPS, W_PLUCKS, W_CLOCKWORK, W_PELLEAS, W_EMBERS, W_CASTRATO, W_FOOTSTEPS,
  W_DEEP_ROOM, W_FIRE, W_PRAYER, W_WIND, W_HUMMING, W_WATER, W_SIREN, W_ICE,
  W_DARK_CELLOS, W_BUBBLES, W_OLD_RECORD, W_KAIT, W_CRINKLE, W_SLIDE_GUITAR, W_BOTTLES, W_COURTNEY,
  W_SAW, W_CONTRABASS, W_HINGES, W_MOANING_BASS, W_TOOLBOX, W_RATCHETS, W_WIRES, W_WOOD,
  W_PAPER, W_LOW_SECTION, W_RUSTLE, W_WHISPERS, W_CLOTH, W_TINY_CLICKS, W_PENCIL, W_CLAY,
  W_PULSE, W_MACHINES, W_DRONE_IN_D, W_CUTLERY, W_LOCKED_GROOVE,
  kStations53
};
// Where a station of an earlier list was in it: the 30, then CHAMBER, VOICES and SOUL.
const WasPlace kWasAt[kStations53] = {
  W_SAW, W_WOOD, W_HINGES, W_CUPS, W_CLAY, W_BOTTLES, W_RATCHETS, W_CLOCKWORK,
  W_TOOLBOX, W_WATER, W_RAIN, W_BUBBLES, W_EMBERS, W_FIRE, W_CRINKLE, W_CLOTH,
  W_WIND, W_PAPER, W_OLD_RECORD, W_VINYL, W_LOCKED_GROOVE, W_PENCIL, W_CHOIR, W_CUTLERY,
  W_FOOTSTEPS, W_NUMBERS, W_STATIC, W_ICE, W_SHORTWAVE, W_MACHINES, W_CONTRABASS, W_MOANING_BASS,
  W_LOW_SECTION, W_DARK_CELLOS, W_DRONE_IN_D, W_PLUCKS, W_PIANO_BOX, W_WIRES, W_TINY_CLICKS, W_PULSE,
  W_RUSTLE, W_DEEP_ROOM, W_WHISPERS, W_LULLABY, W_PRAYER, W_SIREN, W_CASTRATO, W_KAIT,
  W_HUMMING, W_THE_RAVEN, W_COURTNEY, W_SLIDE_GUITAR, W_PELLEAS,
};

// All that is built in: the 53, the ten of NATURE, the twelve of SCENES and the seven of GOSPEL (core/recordings.h).
const int kSources = kStations53 + 29;
// Where each of them is in the three dials. kGone: it is not among them, and this is the one most like it. The dial of today has them all.
const unsigned char kGone = 128, kNow[kSources] = {
  D_VINYL, D_CHOIR, D_NUMBERS, D_SHORTWAVE, D_THE_RAVEN, D_STATIC, D_LULLABY, D_RAIN_2,
  D_PIANO_BOX, D_CUPS, D_PLUCKS, D_CLOCKWORK, D_PELLEAS, D_EMBERS, D_CASTRATO, D_FOOTSTEPS,
  D_DEEP_ROOM, D_FIRE, D_PRAYER, D_WIND_2, D_HUMMING, D_WATER, D_SIREN, D_ICE,
  D_DARK_CELLOS, D_BUBBLES, D_OLD_RECORD, D_KAIT, D_CRINKLE, D_SLIDE_GUITAR, D_BOTTLES, D_COURTNEY,
  D_SAW, D_CONTRABASS, D_HINGES, D_MOANING_BASS, D_TOOLBOX, D_RATCHETS, D_WIRES, D_WOOD,
  D_PAPER, D_LOW_SECTION, D_RUSTLE, D_WHISPERS, D_CLOTH, D_TINY_CLICKS, D_PENCIL, D_CLAY,
  D_PULSE, D_MACHINES, D_DRONE_IN_D, D_CUTLERY, D_LOCKED_GROOVE, D_OWL, D_WIND_HARP, D_RAIN,
  D_NIGHTINGALE, D_WIND, D_THUNDER, D_BOWL, D_BELLS, D_SCANNER, D_AURORA, D_FOUR_CELLOS,
  D_SEA_ORGAN, D_PINE_TREE, D_HORN, D_WAVES, D_SURF, D_BIRDS, D_LEAVES, D_ROOF,
  D_TREES, D_FIRE_2, D_BROOK, D_FISK_SINGERS, D_WERE_YOU_THERE, D_STEAL_AWAY, D_SURRENDER, D_BLACK_TRAIN,
  D_NEED_OF_PRAYER, D_EAGLE,
};
const unsigned char kNow44[kSources] = {
  E_VINYL, E_CHOIR, E_NUMBERS, E_SHORTWAVE, E_THE_RAVEN, E_TINY_CLICKS + kGone, E_LULLABY, E_RAIN + kGone,
  E_PIANO_BOX, E_WOOD + kGone, E_PLUCKS, E_TINY_CLICKS + kGone, E_THE_RAVEN + kGone, E_FIRE + kGone, E_SIREN + kGone, E_WOOD + kGone,
  E_DEEP_ROOM, E_FIRE + kGone, E_THE_RAVEN + kGone, E_WIND + kGone, E_HUMMING, E_BROOK + kGone, E_SIREN, E_ICE,
  E_DARK_CELLOS, E_BROOK + kGone, E_VINYL + kGone, E_KAIT, E_PAPER + kGone, E_SLIDE_GUITAR, E_WOOD + kGone, E_COURTNEY,
  E_PINE_TREE + kGone, E_CONTRABASS, E_PINE_TREE + kGone, E_MOANING_BASS, E_WOOD + kGone, E_TINY_CLICKS + kGone, E_WIRES, E_WOOD,
  E_PAPER, E_LOW_SECTION, E_PAPER + kGone, E_LEAVES + kGone, E_PAPER + kGone, E_TINY_CLICKS, E_PINE_TREE + kGone, E_WOOD + kGone,
  E_TINY_CLICKS + kGone, E_TINY_CLICKS + kGone, E_DRONE_IN_D, E_WIRES + kGone, E_VINYL + kGone, E_OWL, E_WIND_HARP, E_RAIN,
  E_NIGHTINGALE, E_WIND, E_THUNDER, E_BOWL, E_BELLS, E_BELLS + kGone, E_ICE + kGone, E_FOUR_CELLOS,
  E_SEA_ORGAN, E_PINE_TREE, E_HORN, E_WAVES, E_SURF, E_BIRDS, E_LEAVES, E_ROOF,
  E_TREES, E_FIRE, E_BROOK,
  E_HUMMING + kGone, E_LULLABY + kGone, E_HUMMING + kGone, E_LULLABY + kGone, E_THE_RAVEN + kGone, E_THE_RAVEN + kGone, E_THE_RAVEN + kGone,
};
const unsigned char kNow46[kSources] = {
  V_VINYL, V_CHOIR, V_NUMBERS, V_SHORTWAVE, V_THE_RAVEN, V_TINY_CLICKS + kGone, V_LULLABY, V_RAIN + kGone,
  V_PIANO_BOX, V_CLAY + kGone, V_PLUCKS, V_CLOCKWORK, V_PELLEAS, V_FIRE + kGone, V_CASTRATO, V_WOOD + kGone,
  V_DEEP_ROOM, V_FIRE, V_PRAYER, V_WIND + kGone, V_HUMMING, V_WATER, V_SIREN, V_ICE,
  V_DARK_CELLOS, V_WATER + kGone, V_OLD_RECORD, V_KAIT, V_CRINKLE, V_SLIDE_GUITAR, V_CLAY + kGone, V_COURTNEY,
  V_SAW, V_CONTRABASS, V_SAW + kGone, V_MOANING_BASS, V_WOOD + kGone, V_CLOCKWORK + kGone, V_WIRES, V_WOOD,
  V_PAPER, V_LOW_SECTION, V_PAPER + kGone, V_WHISPERS, V_PAPER + kGone, V_TINY_CLICKS, V_SAW + kGone, V_CLAY,
  V_PULSE, V_PULSE + kGone, V_DRONE_IN_D, V_WIRES + kGone, V_OLD_RECORD + kGone, V_OWL, V_WIND_HARP, V_RAIN,
  V_NIGHTINGALE, V_WIND, V_THUNDER, V_BOWL, V_BELLS, V_SCANNER, V_AURORA, V_DARK_CELLOS + kGone,
  V_DEEP_ROOM + kGone, V_SAW + kGone, V_DEEP_ROOM + kGone, V_WATER + kGone, V_WIND + kGone, V_NIGHTINGALE + kGone, V_RAIN + kGone, V_RAIN + kGone,
  V_WIND + kGone, V_FIRE + kGone, V_WATER + kGone,
  V_HUMMING + kGone, V_LULLABY + kGone, V_HUMMING + kGone, V_LULLABY + kGone, V_THE_RAVEN + kGone, V_THE_RAVEN + kGone, V_THE_RAVEN + kGone,
};
// What in the 53 is most like the others.
const WasPlace kLike53[kSources - kStations53] = {
  W_WATER, W_DRONE_IN_D, W_RAIN, W_WATER, W_WIND, W_FIRE, W_DRONE_IN_D, W_WIRES,
  W_MACHINES, W_SHORTWAVE, W_DARK_CELLOS, W_DEEP_ROOM, W_SAW, W_DEEP_ROOM, W_WATER, W_WIND,
  W_RAIN, W_RAIN, W_RAIN, W_WIND, W_FIRE, W_WATER,
  W_HUMMING, W_LULLABY, W_HUMMING, W_LULLABY, W_THE_RAVEN, W_THE_RAVEN, W_THE_RAVEN,
};

// What each one sings. from: which source. cents: how far it is moved from how it was recorded. root: 0 is C, -1 no key: noise, speech and single hits.
// mode: M major, m minor, 0 neither, n weather or crackle. notes: bit 0 is C. Root and notes are those after the move, at FREQUENCY 0 (measured: the tones that stand still).
struct StationKey { unsigned char from; short cents; signed char root; char mode; unsigned short notes; };
const StationKey kDial[] = {
  { W_VINYL, 165, 9, 'n', 0x210 },      // VINYL
  { W_CHOIR, 0, 9, 'm', 0xa11 },      // CHOIR
  { W_SHORTWAVE, -33, 5, 0, 0x020 },      // SHORTWAVE
  { W_NUMBERS, 0, -1, 0, 0x000 },      // NUMBERS
  { W_STATIC, 0, -1, 'n', 0x000 },      // STATIC
  { W_OLD_RECORD, 0, -1, 'n', 0x000 },      // OLD RECORD
  { kStations53 + 8, -64, 2, 0, 0x285 },      // SCANNER
  { W_LOCKED_GROOVE, 0, -1, 'n', 0x000 },      // LOCKED GROOVE
  { kStations53 + 9, 0, -1, 0, 0x000 },      // AURORA
  { W_MACHINES, 0, -1, 0, 0x000 },      // MACHINES
  { kStations53 + 6, 22, 4, 0, 0x810 },      // BOWL
  { kStations53 + 13, -140, 4, 'm', 0x090 },      // HORN
  { kStations53 + 7, -46, 7, 'm', 0x484 },      // BELLS
  { kStations53 + 12, 19, 9, 0, 0x200 },      // PINE TREE
  { W_SLIDE_GUITAR, -206, 2, 'M', 0xa94 },      // SLIDE GUITAR
  { kStations53 + 11, 4, 4, 'm', 0x0d4 },      // SEA ORGAN
  { W_ICE, 0, -1, 0, 0x000 },      // ICE
  { W_HUMMING, 212, 2, 'm', 0x2b4 },      // HUMMING
  { W_KAIT, -112, 7, 'M', 0xa90 },      // KAIT
  { W_WHISPERS, 0, -1, 0, 0x000 },      // WHISPERS
  { W_COURTNEY, -28, 2, 'M', 0xad4 },      // COURTNEY
  { W_CASTRATO, -204, 2, 'M', 0x0c4 },      // CASTRATO
  { W_PRAYER, 0, -1, 0, 0x000 },      // PRAYER
  { W_SIREN, 50, 5, 'M', 0x031 },      // SIREN
  { W_THE_RAVEN, 0, -1, 0, 0x000 },      // THE RAVEN
  { W_LULLABY, -284, 9, 'm', 0x215 },      // LULLABY
  { W_PELLEAS, 0, -1, 0, 0x000 },      // PELLEAS
  { kStations53 + 22, 56, 7, 'M', 0x0c4 },      // FISK SINGERS
  { kStations53 + 28, 0, -1, 0, 0x000 },      // EAGLE
  { kStations53 + 23, 22, 7, 'M', 0xac4 },      // WERE YOU THERE
  { kStations53 + 26, 0, -1, 0, 0x000 },      // BLACK TRAIN
  { kStations53 + 24, -6, 0, 'M', 0x2b5 },      // STEAL AWAY
  { kStations53 + 27, 0, -1, 0, 0x000 },      // NEED OF PRAYER
  { kStations53 + 25, 14, 9, 'M', 0xad6 },      // SURRENDER
  { W_FIRE, 0, -1, 'n', 0x000 },      // FIRE
  { W_EMBERS, 0, -1, 'n', 0x000 },      // EMBERS
  { kStations53 + 20, 0, -1, 'n', 0x000 },      // FIRE 2
  { kStations53 + 1, 0, 7, 'M', 0x8d5 },      // WIND HARP
  { kStations53 + 2, 0, -1, 'n', 0x000 },      // RAIN
  { kStations53 + 17, 0, -1, 'n', 0x000 },      // LEAVES
  { kStations53 + 18, 0, -1, 'n', 0x000 },      // ROOF
  { W_RAIN, 0, -1, 'n', 0x000 },      // RAIN 2
  { kStations53 + 21, 0, -1, 'n', 0x000 },      // BROOK
  { W_WATER, 0, -1, 'n', 0x000 },      // WATER
  { W_BUBBLES, 0, -1, 'n', 0x000 },      // BUBBLES
  { kStations53 + 14, 0, -1, 'n', 0x000 },      // WAVES
  { W_DARK_CELLOS, -292, 9, 'm', 0x234 },      // DARK CELLOS
  { kStations53 + 10, -28, 7, 'M', 0xad5 },      // FOUR CELLOS
  { W_CONTRABASS, 0, 0, 'M', 0x281 },      // CONTRABASS
  { W_TINY_CLICKS, 0, -1, 0, 0x000 },      // TINY CLICKS
  { W_LOW_SECTION, 0, 2, 'm', 0x2b4 },      // LOW SECTION
  { W_PIANO_BOX, 0, 0, 'M', 0x085 },      // PIANO BOX
  { W_DEEP_ROOM, -276, 7, 'M', 0x8a0 },      // DEEP ROOM
  { W_PLUCKS, 0, 2, 'm', 0x2b5 },      // PLUCKS
  { W_WIRES, 10, 7, 'M', 0x8c1 },      // WIRES
  { W_RUSTLE, 0, -1, 0, 0x000 },      // RUSTLE
  { W_MOANING_BASS, -20, 7, 0, 0xa81 },      // MOANING BASS
  { W_PULSE, 0, -1, 0, 0x000 },      // PULSE
  { W_DRONE_IN_D, 0, 2, 'M', 0x244 },      // DRONE IN D
  { kStations53 + 3, 0, -1, 'n', 0x000 },      // NIGHTINGALE
  { kStations53 + 4, 0, -1, 'n', 0x000 },      // WIND
  { kStations53 + 0, 12, 7, 'n', 0x0c0 },      // OWL
  { kStations53 + 19, 0, -1, 'n', 0x000 },      // TREES
  { kStations53 + 16, 0, -1, 'n', 0x000 },      // BIRDS
  { W_WIND, 0, -1, 'n', 0x000 },      // WIND 2
  { kStations53 + 5, 0, -1, 'n', 0x000 },      // THUNDER
  { kStations53 + 15, 0, -1, 'n', 0x000 },      // SURF
  { W_FOOTSTEPS, 0, -1, 0, 0x000 },      // FOOTSTEPS
  { W_WOOD, 0, -1, 0, 0x000 },      // WOOD
  { W_SAW, -26, 4, 0, 0x810 },      // SAW
  { W_CUPS, 0, -1, 0, 0x000 },      // CUPS
  { W_HINGES, 0, -1, 0, 0x000 },      // HINGES
  { W_CLAY, 0, -1, 0, 0x000 },      // CLAY
  { W_BOTTLES, 0, -1, 0, 0x000 },      // BOTTLES
  { W_CUTLERY, 0, -1, 0, 0x000 },      // CUTLERY
  { W_PAPER, 0, -1, 0, 0x000 },      // PAPER
  { W_TOOLBOX, 0, -1, 0, 0x000 },      // TOOLBOX
  { W_CRINKLE, 0, -1, 0, 0x000 },      // CRINKLE
  { W_CLOCKWORK, 0, -1, 0, 0x000 },      // CLOCKWORK
  { W_CLOTH, 0, -1, 0, 0x000 },      // CLOTH
  { W_RATCHETS, 0, -1, 0, 0x000 },      // RATCHETS
  { W_PENCIL, 0, -1, 0, 0x000 },      // PENCIL
};
const StationKey kDial44[] = {
  { W_VINYL, 165, 9, 'n', 0x210 },      // VINYL
  { W_CHOIR, 0, 9, 'm', 0xa11 },      // CHOIR
  { W_SHORTWAVE, -33, 5, 0, 0x020 },      // SHORTWAVE
  { W_NUMBERS, 0, -1, 0, 0x000 },      // NUMBERS
  { kStations53 + 3, 0, -1, 'n', 0x000 },      // NIGHTINGALE
  { kStations53 + 0, 12, 7, 'n', 0x0c0 },      // OWL
  { kStations53 + 1, 0, 7, 'M', 0x8d5 },      // WIND HARP
  { kStations53 + 2, 0, -1, 'n', 0x000 },      // RAIN
  { W_COURTNEY, -28, 2, 'M', 0xad4 },      // COURTNEY
  { kStations53 + 16, 0, -1, 'n', 0x000 },      // BIRDS
  { W_DRONE_IN_D, 0, 2, 'M', 0x244 },      // DRONE IN D
  { kStations53 + 14, 0, -1, 'n', 0x000 },      // WAVES
  { W_DARK_CELLOS, -292, 9, 'm', 0x234 },      // DARK CELLOS
  { kStations53 + 10, -28, 7, 'M', 0xad5 },      // FOUR CELLOS
  { kStations53 + 13, -140, 4, 'm', 0x090 },      // HORN
  { kStations53 + 11, 4, 4, 'm', 0x0d4 },      // SEA ORGAN
  { W_ICE, 0, -1, 0, 0x000 },      // ICE
  { W_HUMMING, 212, 2, 'm', 0x2b4 },      // HUMMING
  { kStations53 + 18, 0, -1, 'n', 0x000 },      // ROOF
  { W_THE_RAVEN, 0, -1, 0, 0x000 },      // THE RAVEN
  { W_LULLABY, -284, 9, 'm', 0x215 },      // LULLABY
  { W_PLUCKS, 0, 2, 'm', 0x2b5 },      // PLUCKS
  { W_TINY_CLICKS, 0, -1, 0, 0x000 },      // TINY CLICKS
  { W_PIANO_BOX, 0, 0, 'M', 0x085 },      // PIANO BOX
  { kStations53 + 6, 22, 4, 0, 0x810 },      // BOWL
  { W_LOW_SECTION, 0, 2, 'm', 0x2b4 },      // LOW SECTION
  { W_DEEP_ROOM, -276, 7, 'M', 0x8a0 },      // DEEP ROOM
  { kStations53 + 20, 0, -1, 'n', 0x000 },      // FIRE
  { kStations53 + 7, -346, 4, 'm', 0x890 },      // BELLS
  { kStations53 + 17, 0, -1, 'n', 0x000 },      // LEAVES
  { W_SLIDE_GUITAR, -206, 2, 'M', 0xa94 },      // SLIDE GUITAR
  { kStations53 + 21, 0, -1, 'n', 0x000 },      // BROOK
  { W_KAIT, -112, 7, 'M', 0xa90 },      // KAIT
  { W_WIRES, 10, 7, 'M', 0x8c1 },      // WIRES
  { kStations53 + 19, 0, -1, 'n', 0x000 },      // TREES
  { kStations53 + 12, 19, 9, 0, 0x200 },      // PINE TREE
  { W_CONTRABASS, 0, 0, 'M', 0x281 },      // CONTRABASS
  { W_WOOD, 0, -1, 0, 0x000 },      // WOOD
  { W_MOANING_BASS, -20, 7, 0, 0xa81 },      // MOANING BASS
  { W_PAPER, 0, -1, 0, 0x000 },      // PAPER
  { kStations53 + 5, 0, -1, 'n', 0x000 },      // THUNDER
  { W_SIREN, 50, 5, 'M', 0x031 },      // SIREN
  { kStations53 + 4, 0, -1, 'n', 0x000 },      // WIND
  { kStations53 + 15, 0, -1, 'n', 0x000 },      // SURF
};
const StationKey kDial46[] = {
  { W_VINYL, 165, 9, 0, 0x210 },      // VINYL
  { W_CHOIR, 0, 9, 'm', 0xa11 },      // CHOIR
  { W_NUMBERS, 0, -1, 0, 0x000 },      // NUMBERS
  { W_SHORTWAVE, -33, 5, 0, 0x020 },      // SHORTWAVE
  { W_THE_RAVEN, 0, -1, 0, 0x000 },      // THE RAVEN
  { W_LULLABY, -284, 9, 'm', 0x215 },      // LULLABY
  { kStations53 + 0, 12, 7, 0, 0x0c0 },      // OWL
  { kStations53 + 1, 0, 7, 'M', 0x8d5 },      // WIND HARP
  { kStations53 + 2, 0, -1, 0, 0x000 },      // RAIN
  { W_COURTNEY, -28, 2, 'M', 0xad4 },      // COURTNEY
  { kStations53 + 3, 0, -1, 0, 0x000 },      // NIGHTINGALE
  { W_DRONE_IN_D, 0, 2, 'M', 0x244 },      // DRONE IN D
  { W_WATER, 0, -1, 0, 0x000 },      // WATER
  { W_DARK_CELLOS, -292, 9, 'm', 0x234 },      // DARK CELLOS
  { kStations53 + 5, 0, -1, 0, 0x000 },      // THUNDER
  { W_SIREN, 50, 5, 'M', 0x031 },      // SIREN
  { W_ICE, 0, -1, 0, 0x000 },      // ICE
  { W_HUMMING, 212, 2, 'm', 0x2b4 },      // HUMMING
  { W_CLOCKWORK, 0, -1, 0, 0x000 },      // CLOCKWORK
  { W_PLUCKS, 0, 2, 'm', 0x2b5 },      // PLUCKS
  { W_WHISPERS, 0, -1, 0, 0x000 },      // WHISPERS
  { W_PIANO_BOX, 0, 0, 'M', 0x085 },      // PIANO BOX
  { kStations53 + 4, 0, -1, 0, 0x000 },      // WIND
  { W_PELLEAS, 0, -1, 0, 0x000 },      // PELLEAS
  { kStations53 + 6, 22, 4, 0, 0x810 },      // BOWL
  { W_FIRE, 0, -1, 0, 0x000 },      // FIRE
  { W_CASTRATO, -204, 2, 'M', 0x0c4 },      // CASTRATO
  { kStations53 + 7, -46, 7, 'm', 0x484 },      // BELLS
  { W_LOW_SECTION, 0, 2, 'm', 0x2b4 },      // LOW SECTION
  { W_PRAYER, 0, -1, 0, 0x000 },      // PRAYER
  { W_OLD_RECORD, 0, -1, 0, 0x000 },      // OLD RECORD
  { W_SLIDE_GUITAR, -206, 2, 'M', 0xa94 },      // SLIDE GUITAR
  { W_CRINKLE, 0, -1, 0, 0x000 },      // CRINKLE
  { W_KAIT, -112, 7, 'M', 0xa90 },      // KAIT
  { W_TINY_CLICKS, 0, -1, 0, 0x000 },      // TINY CLICKS
  { W_WIRES, 10, 7, 'M', 0x8c1 },      // WIRES
  { W_SAW, -26, 4, 0, 0x810 },      // SAW
  { W_CONTRABASS, 0, 0, 'M', 0x281 },      // CONTRABASS
  { W_WOOD, 0, -1, 0, 0x000 },      // WOOD
  { W_MOANING_BASS, -20, 7, 0, 0xa81 },      // MOANING BASS
  { W_CLAY, 0, -1, 0, 0x000 },      // CLAY
  { W_PULSE, 0, -1, 0, 0x000 },      // PULSE
  { kStations53 + 8, -64, 2, 0, 0x285 },      // SCANNER
  { W_PAPER, 0, -1, 0, 0x000 },      // PAPER
  { W_DEEP_ROOM, -276, 7, 'M', 0x8a0 },      // DEEP ROOM
  { kStations53 + 9, 0, -1, 0, 0x000 },      // AURORA
};
// Two stations of the same name: the later one has a number on the dial of today.
struct StationName { unsigned char place; const char* name; };
const StationName kRenamed[] = { { D_RAIN_2, "RAIN 2" }, { D_WIND_2, "WIND 2" }, { D_FIRE_2, "FIRE 2" } };
}  // namespace xxl
