// The approved front panel as a plugin window. The drawing is a picture; lights, sliders and display are drawn on top.
#include "DistrhoUI.hpp"
#include "DistrhoPluginUtils.hpp"
#include "DistrhoStandaloneUtils.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "core/banks.h"
#include "core/curves.h"
#include "core/motion.h"
#include "core/shapes.h"
#include "core/frames.h"
#include "core/preview.h"
#include "core/rewind.h"
#include "core/lush.h"
#include "core/mist.h"
#include "core/silt.h"
#include "core/space.h"
#include "core/springs.h"
#include "core/voice_filter.h"
#include "core/worn.h"
#include "core/modulation.h"
#include "core/params.h"
#include "core/pattern.h"
#include "core/piano.h"
#include "core/shoal.h"
#include "core/preset_file.h"
#include "core/presets.h"
namespace xxl {
#include "plugin/lists.h"
}
#include "plugin/help.h"
#include "plugin/tips.h"
#include "plugin/library.h"
#include "plugin/fx_knobs.h"
#include "plugin/stations.h"
#include "plugin/res/layout.h"

extern const unsigned char res_panel_png[], res_500_ttf[], res_600_ttf[];
extern const unsigned int res_panel_png_size, res_500_ttf_size, res_600_ttf_size;

bool ScreenSize(double* w, double* h);   // screen.cc
void GiveBackFocus(unsigned long long window);

START_NAMESPACE_DISTRHO

using namespace xxl;

template <class T, int N> constexpr int Count(const T (&)[N]) { return N; }

// The small lights, and the matte caps of the big buttons: the same colours, calmer.
static const Color kOrange(224, 129, 34), kTeal(37, 164, 169), kPink(212, 73, 117), kAmber(224, 160, 59), kBlue(84, 122, 209), kRed(255, 42, 42);      // kRed: the sliders
static const Color kClearTeal(0, 165, 173), kClearWarm(255, 176, 77);      // SEQ / MIDI and the four of PATTERN, as they were
static const Color kCapWhite(241, 241, 238), kCapGrey(205, 208, 211), kCapRed(196, 86, 79), kCapGreen(95, 150, 115), kCapYellow(217, 180, 84), kCapWarm(219, 165, 106), kCapTeal(79, 154, 158), kCapOrange(208, 135, 74);

// The display: one colour on matte black, in three strengths like a real screen of this kind.
static const int kScreen[3] = { 255, 214, 30 };         // yellow, as in the panel drawing. White: { 240, 243, 245 }
static Color Shade(float s) { return Color(int(kScreen[0] * s), int(kScreen[1] * s), int(kScreen[2] * s)); }
static const Color kText = Shade(1), kDim = Shade(.64f), kLine = Shade(.48f);

struct Page { const char* title; int p[4]; };
enum Section { S_OSC_A, S_MUL, S_OSC_B, S_FILTER, S_AMP, S_ENV, S_MOD, S_FX, S_EQ, S_SOUNDS, S_STEPS, S_FILL, S_CHANCE, S_RANDOM, S_TIMING, S_DEJA, S_LENGTH, S_TEMPO, S_ARP, S_PATTERN, S_PART, S_SETUP, S_MATRIX, S_SCALE, S_BODY, S_KEYS, NUM_SECTIONS };
// The map behind MENU: sixteen places, four above each other over every display knob. The first eight are the way the sound goes.
enum Place { P_OSC_A, P_OSC_B, P_MIX, P_BODY, P_FILTER, P_AMP, P_FX, P_EQ, P_ENV, P_MOD, P_LFO, P_MATRIX, P_SEQUENCER, P_NOTES, P_SOUNDS, P_SETUP, NUM_PLACES };
static const char* const kPlaces[NUM_PLACES] = { "OSC A", "OSC B", "MIX", "RESONATOR", "FILTER", "AMP", "EFFECTS", "EQ", "ENVELOPES", "MODULATORS", "LFOS", "MATRIX", "SEQUENCER", "NOTES", "SOUNDS", "SETUP" };
// The preset pages use the display knobs for other things than parameters.
enum { NONE = -1, WHAT = -2, LIST = -3, BACK = -4, PLACE = -5, LETTER = -6, REPLACE = -7, FOLDER = -8, ROW = -9, FIXED = -10, FROM = -11, WORLD = -15,      // WORLD: the collection of factory sounds
  TO = -13, GROUP = -14,       // the source and the destination of the chosen slot, in the order of the lists below, and the section of the list
  // What belongs to the step that is held, to one of its own values, and to the pattern.
  F_NOTE = -101, F_VEL = -102, F_LEN = -103, F_WHEN = -104, F_CHORD1 = -105, F_CHORD2 = -106, F_CHORD3 = -107, F_MICRO = -108, F_CV1 = -109, F_CV2 = -110,
  F_LWHEN = -111, F_DROP = -112, F_LENGTH = -113, F_SPEED = -114, F_FEEL = -115, F_ROWVALUE = -116, F_ROWRANDOM = -117,
  F_PART = -119,               // the part that the panel shows
  WFILE = -120, WOPEN = -121,  // the file in the place of the wavetable banks where HARMONICS is, and the folder with the files
  RFOLDER = -122,              // the folder with the recordings for RADIO
  // Choices that stand in more than one parameter, or in none: what the buttons of the panel do, for a display knob.
  F_MODEL = -123, F_ENV = -124, F_MOD = -125, F_HELP = -126, F_EFFECT = -127, F_KIND = -128, F_OPENS = -129, F_FILTER2 = -134,
  JOURNEY = -133,              // RADIO: to the beginning of another journey
  M_PLACE = -130, M_PAGE = -131, M_OPEN = -132,      // the map: where its light is, which page, and a knob that only opens
  END = -12,                   // FRAMES: what is at the other end
  VROW = -118,                 // the line of the list of voices under SETUP
  // A modulation of a knob in EFFECTS or EQ, kept in a free slot of the matrix. Minus the number of the destination.
  MOVER = -1000, DEPTH = -2000,
  // Slot 2 and 3 of a modulation knob: lines of the matrix too. Minus 4 x the number of the cable, and the slot.
  XDEPTH = -3000, XSOURCE = -4000,
  // While a step is held: its own value for a knob, or its own randomness. Minus the number of the parameter.
  LOCKV = -10000, LOCKR = -20000 };
static const float kStationPixels = 6;      // how far the mouse goes from one station to the next
static bool IsField(int p) { return p <= F_NOTE && p >= F_DROP; }
static const char kLetters[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_+&'()#";

static const int kWavetable = 5;      // the model
static const char* const kPianos[] = { "GRAND", "UPRIGHT", "TAPE GRAND", "DRUMS" };

// The modulation inputs: what feeds each of them, how much of it, and what they go to. Like a patch cable with an
// attenuverter. SOURCE in a section shows and changes the first, the knobs themselves the second.
struct Cable { int source, depth; Section section; const char* label; const char* to; int moves; };
static const Cable kCables[] = {
  { OSC_A_TIMBRE_SRC, OSC_A_TIMBRE_MOD, S_OSC_A, "TIMBRE", "TIMBRE", OSC_A_TIMBRE }, { OSC_A_FM_SRC, OSC_A_FM, S_OSC_A, "FM", "FM", OSC_A_TUNE }, { OSC_A_MORPH_SRC, OSC_A_MORPH_MOD, S_OSC_A, "MORPH", "MORPH", OSC_A_MORPH },
  { MUL_A_SRC, MUL_A_MOD, S_MUL, "A", "VCA A", MUL_A }, { MUL_B_SRC, MUL_B_MOD, S_MUL, "B", "VCA B", MUL_B }, { MUL_AB_SRC, MUL_AB_MOD, S_MUL, "RM", "VCA RM", MUL_AB }, { MUL_POST_SRC, MUL_POST_MOD, S_MUL, "POST", "VCA POST", MUL_POST },
  { OSC_B_TIMBRE_SRC, OSC_B_TIMBRE_MOD, S_OSC_B, "TIMBRE", "TIMBRE", OSC_B_TIMBRE }, { OSC_B_FM_SRC, OSC_B_FM, S_OSC_B, "FM", "FM", OSC_B_TUNE }, { OSC_B_MORPH_SRC, OSC_B_MORPH_MOD, S_OSC_B, "MORPH", "MORPH", OSC_B_MORPH },
  { FILTER_ENV_SRC, FILTER_ENV, S_FILTER, "ENV", "FREQUENCY", FILTER_FREQ }, { FILTER_MOD_SRC, FILTER_MOD, S_FILTER, "MOD", "FREQUENCY", FILTER_FREQ },
  { AMP_ENV_SRC, AMP_ENV, S_AMP, "ENV", "VCA", AMP_LEVEL }, { AMP_MOD_SRC, AMP_MOD, S_AMP, "MOD", "VCA", AMP_LEVEL }, { AMP_PAN_SRC, AMP_PAN_MOD, S_AMP, "PAN", "PAN", AMP_PAN },
};

// What a slot can be connected to, sorted by section: this is the order of the knobs and of the list on the display.
struct Group { const char* name; const char* prefix; std::vector<int> items; };
static const std::vector<Group>& SourceGroups() {
  static const std::vector<Group> g = { { "NONE", "", { SRC_OFF } }, { "ENVELOPES", "", { SRC_ENV1, SRC_ENV2, SRC_ENV3 } }, { "MODULATORS", "", { SRC_MOD1, SRC_MOD2 } }, { "LFOS", "", { SRC_LFO1, SRC_LFO2, SRC_LFO3, SRC_LFO4 } },
    { "PLAYING", "", { SRC_VELOCITY, SRC_KEY, SRC_WHEEL, SRC_PRESSURE, SRC_RANDOM, SRC_CRUMPLE } }, { "AUDIO", "", { SRC_FOLLOWER, SRC_OSC_A, SRC_OSC_B } },
    { "SEQUENCER", "SEQ ", { SRC_STEP_CV1, SRC_STEP_CV2, SRC_STEP_GATE, SRC_STEP_RAMP, SRC_POSITION, SRC_BRANCH, SRC_SEQ_RANDOM, SRC_SEQ_SLIDE, SRC_SEQ_NOTE, SRC_SEQ_VELOCITY } } };
  return g;
}
// motion: which of the two effects is MOTION now, see SlotOfPlace.
static int GroupOfDestination(int i, int motion) {
  const int p = kDestinations[i].param;
  static const struct { int first, last, group; } k[] = { { MUL_A, MUL_POST_SRC, 2 }, { FILTER_FREQ, FILTER_MOD_SRC, 4 }, { AMP_ENV, AMP_FX, 5 }, { AMP_RESPONSE, AMP_RESPONSE, 5 }, { OSC_A_TUNE, OSC_B_TUNE - 1, 1 }, { OSC_B_TUNE, OSC_B_TUNE + kOscStride - 1, 3 }, { VEQ_LOW, VEQ_HIGH, 15 }, { VEQ_LOW_F, VEQ_HIGH_F, 15 },
    { ENV1_TYPE, ENV2_TYPE - 1, 6 }, { ENV2_TYPE, ENV3_TYPE - 1, 7 }, { ENV3_TYPE, ENV3_TYPE + kEnvStride - 1, 8 }, { MOD1_RATE, MOD2_RATE - 1, 9 }, { MOD2_RATE, MOD2_RATE + kModStride - 1, 10 },
    { LFO1_RATE, LFO2_RATE - 1, 11 }, { LFO2_RATE, LFO3_RATE - 1, 12 }, { LFO3_RATE, LFO4_RATE - 1, 13 }, { LFO4_RATE, LFO4_RATE + kModStride - 1, 14 },
    { ALL_CHANCE, ALL_TRANSPOSE, 16 }, { CHAIN_CHANCE, CHAIN_TIMING, 16 }, { SEQ_FILL, SEQ_FILL, 16 }, { SEQ_SWING, SEQ_SWING, 16 }, { DRUM_X, DRUM_CHAOS, 16 }, { RND_SPREAD, RND_DEJAVU, 16 }, { EQ_LOW, EQ_HIGH_F, 19 } };
  if (FxOf(p) >= 0) return FxOf(p) == motion ? 17 : 18;
  if (p == FX_INTO) return 18;
  if (IsLineDepth(p)) return 22 + SlotOfDepth(p) / 8;
  if (p == FILTER_DRY) return 4;
  if (p >= ENV1_LEVEL) return 6 + p - ENV1_LEVEL;      // the sections of the list are in the same order
  if (p == FRAME || p == FRAME_TUNING) return 21;
  if (p >= VFX_TYPE) return 4;
  if (p >= AMP_VACTROL) return 20;
  for (const auto& b : k) if (p >= b.first && p <= b.last) return b.group;
  return i ? 5 : 0;
}
// What only the sequencers before 0.12 had. Old songs may still have it in a slot, where it does nothing.
static bool IsGone(int i) {
  static const int gone[] = { ALL_CHANCE, KEYS_CHANCE, SEQ_LENGTH, SEQ_RATE, RND_STEPS, RND_JITTER, RND_GATE_BIAS, RND_WIDTH, DRUM_FILL1, DRUM_FILL2, DRUM_FILL3 };
  for (int p : gone) if (kDestinations[i].param == p) return true;
  return false;
}
static const std::vector<Group>& DestinationGroups(int motion) {
  static std::vector<Group> both[2]; std::vector<Group>& g = both[motion];
  if (g.empty()) {
    g = { { "NONE", "", {} }, { "OSC A", "A ", {} }, { "MIX / RM", "", {} }, { "OSC B", "B ", {} }, { "FILTER", "", {} }, { "AMP, PART", "", {} }, { "ENV 1", "ENV 1 ", {} }, { "ENV 2", "ENV 2 ", {} }, { "ENV 3", "ENV 3 ", {} },
      { "MOD 1", "MOD 1 ", {} }, { "MOD 2", "MOD 2 ", {} }, { "LFO 1", "LFO 1 ", {} }, { "LFO 2", "LFO 2 ", {} }, { "LFO 3", "LFO 3 ", {} }, { "LFO 4", "LFO 4 ", {} }, { "VOICE EQ", "VOICE ", {} }, { "SEQUENCER", "NOTE ", {} }, { "FX1", "FX1 ", {} }, { "FX2", "FX2 ", {} }, { "MASTER EQ", "MASTER ", {} },
      { "RESONATOR", "RESONATOR ", {} }, { "FRAME", "", {} }, { "LINES 1 - 8", "", {} }, { "LINES 9 - 16", "", {} }, { "LINES 17 - 24", "", {} }, { "LINES 25 - 32", "", {} } };
    for (int i = 0; i < kNumDestinations; ++i) if (!IsGone(i)) g[GroupOfDestination(i, motion)].items.push_back(i);
    // The sequencer: first its knobs, from left to right.
    static const int knobs[] = { SEQ_FILL, DRUM_X, DRUM_Y, CHAIN_CHANCE, CHAIN_RANDOM, CHAIN_TIMING, RND_DEJAVU, SEQ_SWING };
    auto Place = [](int i) { int n = 0; while (n < Count(knobs) && knobs[n] != kDestinations[i].param) ++n; return n; };
    for (Group& k : g) if (!strcmp(k.name, "SEQUENCER")) std::stable_sort(k.items.begin(), k.items.end(), [&](int a, int b) { return Place(a) < Place(b); });
  }
  return g;
}
static std::vector<int> InOrder(const std::vector<Group>& g) { std::vector<int> r; for (const Group& k : g) r.insert(r.end(), k.items.begin(), k.items.end()); return r; }

struct Name { const char* name; int param; Section section; };
enum { FX_KNOB = 20000 };      // the six knobs of EFFECTS: what they edit depends on the effect, see plugin/fx_knobs.h
static const Name kNames[] = {
#define OSC(L) { #L " frequency", OSC_##L##_TUNE, S_OSC_##L }, { #L " harmonics", OSC_##L##_HARMONICS, S_OSC_##L }, { #L " timbre", OSC_##L##_TIMBRE, S_OSC_##L }, \
  { #L " morph", OSC_##L##_MORPH, S_OSC_##L }, { #L " timbre mod", OSC_##L##_TIMBRE_MOD, S_OSC_##L }, { #L " FM", OSC_##L##_FM, S_OSC_##L }, { #L " morph mod", OSC_##L##_MORPH_MOD, S_OSC_##L }
  OSC(A), OSC(B),
  { "multiply A gain", MUL_A, S_MUL }, { "multiply A mod", MUL_A_MOD, S_MUL }, { "multiply B gain", MUL_B, S_MUL }, { "multiply B mod", MUL_B_MOD, S_MUL },
  { "multiply A x B gain", MUL_AB, S_MUL }, { "multiply A x B mod", MUL_AB_MOD, S_MUL }, { "multiply POST gain", MUL_POST, S_MUL }, { "multiply POST mod", MUL_POST_MOD, S_MUL },
  { "filter frequency", FILTER_FREQ, S_FILTER }, { "filter resonance", FILTER_RESO, S_FILTER }, { "filter mode", FILTER_MODE, S_FILTER },
  { "filter mod", FILTER_ENV, S_FILTER }, { "filter key tracking", FILTER_KEY, S_FILTER }, { "filter drive", FILTER_DRIVE, S_FILTER },
  { "amp response", AMP_RESPONSE, S_AMP }, { "pan", AMP_PAN, S_AMP }, { "stereo spread", AMP_SPREAD, S_AMP }, { "effects send", AMP_FX, S_AMP },
  { "amp ENV", AMP_ENV, S_AMP }, { "amp VEL", AMP_VEL, S_AMP }, { "amp MOD", AMP_MOD, S_AMP }, { "amp LEVEL", AMP_LEVEL, S_AMP },
#define SEG(n) { "segment " #n " shape", ENV1_SHAPE##n, S_ENV }, { "segment " #n " time", ENV1_TIME##n, S_ENV }
  SEG(1), SEG(2), SEG(3), SEG(4), SEG(5), SEG(6),
  { "mod rate", MOD1_RATE, S_MOD }, { "mod shape", MOD1_SHAPE, S_MOD }, { "mod slope", MOD1_SLOPE, S_MOD }, { "mod smoothness", MOD1_SMOOTH, S_MOD }, { "mod shift", MOD1_SHIFT, S_MOD }, { "mod level", MOD1_LEVEL, S_MOD },
  { "fx amount", FX_KNOB + FXK_AMOUNT, S_FX }, { "fx time", FX_KNOB + FXK_TIME, S_FX }, { "fx decay", FX_KNOB + FXK_DECAY, S_FX }, { "fx tone", FX_KNOB + FXK_TONE, S_FX }, { "fx pitch", FX_KNOB + FXK_PITCH, S_FX }, { "fx dry/wet", FX_KNOB + FXK_MIX, S_FX },
  { "eq hi mid", EQ_HIMID, S_EQ }, { "eq high", EQ_HIGH, S_EQ }, { "eq lo mid", EQ_LOMID, S_EQ }, { "eq low", EQ_LOW, S_EQ }, { "volume", VOLUME, S_EQ },
  { "seq fill", SEQ_FILL, S_FILL }, { "seq map x", DRUM_X, S_FILL }, { "seq map y", DRUM_Y, S_FILL }, { "seq chance", CHAIN_CHANCE, S_CHANCE }, { "seq random", CHAIN_RANDOM, S_RANDOM }, { "seq timing", CHAIN_TIMING, S_TIMING },
  { "seq deja vu", RND_DEJAVU, S_DEJA }, { "seq swing", SEQ_SWING, S_LENGTH }, { "random length", F_LENGTH, S_LENGTH }, { "tempo", F_SPEED, S_TEMPO },
  { "step note", F_NOTE, S_STEPS }, { "random spread", RND_SPREAD, S_RANDOM }, { "random bias", RND_BIAS, S_RANDOM }, { "random steps", CHAIN_NOTES, S_RANDOM },
};

class XxlUi : public UI {
 public:
  XxlUi() : UI(DISTRHO_UI_DEFAULT_WIDTH, DISTRHO_UI_DEFAULT_HEIGHT), alone_(strstr(getPluginFormatName(), "Standalone") != NULL) {
    for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); value_.all[i] = DefaultOf(part, p); }
    createFontFromMemory("500", res_500_ttf, res_500_ttf_size, false);
    createFontFromMemory("600", res_600_ttf, res_600_ttf_size, false);
    if (getContext()) panel_ = createImageFromMemory(res_panel_png, res_panel_png_size, IMAGE_GENERATE_MIPMAPS);
    for (int i = 0; i < Count(panel::kKnobs); ++i) knob_[i] = Lookup(panel::kKnobs[i].name);
    for (int i = 0, k = 0; i < Count(panel::kKnobs); ++i) if (!strncmp(panel::kKnobs[i].name, "display", 7) && k < 4) display_x_[k++] = panel::kKnobs[i].x;
    for (int i = 0; i < Count(panel::kSliders); ++i) slider_[i] = Lookup(panel::kSliders[i].name);
    if (alone_) { std::string text; std::vector<float> v(kNumHost); if (library::ReadSession(&text)) ReadSetup(text, v.data(), &bank_, &waves_, &list_); there_ = ReadEnd(text); }      // as the sound engine has done
    help_on_ = library::HelpOn();
    library::Folder();           // brings the presets along from before the change of name
    Constrain();
    // As large as the screen allows, or as large as it was left.
    double s = getScaleFactor(), screen_w, screen_h;
    if (ScreenSize(&screen_w, &screen_h)) {
      screen_ = screen_w;
      const double kept = library::WindowSize(), most = std::min((kept > 0 ? 1 : .97) * screen_w / DISTRHO_UI_DEFAULT_WIDTH, .88 * screen_h / DISTRHO_UI_DEFAULT_HEIGHT);
      s = kept > 0 ? std::min(most, kept * screen_w / DISTRHO_UI_DEFAULT_WIDTH) : most;
    }
    s = std::max(s, 830.0 / DISTRHO_UI_DEFAULT_WIDTH);
    opened_ = uint(DISTRHO_UI_DEFAULT_WIDTH * s);
    if (opened_ == DISTRHO_UI_DEFAULT_WIDTH) --opened_;        // always a new size: without one the window opens in the corner of the screen
    setSize(opened_, uint(DISTRHO_UI_DEFAULT_HEIGHT * s));
    if (alone_) requestMIDI();
  }

  ~XxlUi() override {
    if (screen_ > 0 && drawn_ > 0 && std::abs(drawn_ - opened_) > 8) library::KeepWindowSize(drawn_ / screen_);
    if (alone_ && !session_.v.empty()) Session();
  }

 protected:
  void parameterChanged(uint32_t i, float v) override {
    const int o = int(i) - kNumHost, n = int(v + .5f);
    if (o < 0) { int part, p; FromHost(int(i), &part, &p); value_.all[i] = OfHost(p, v); Sync(); }
    else if (o == 3 + kNumParts + 8 + kUsedWords) { frame_now_ = v; if (!there_) return; Sync(); }
    else if (o == 0) { sounding_ = n & 65535; count_ = n >> 16; if (const double t = Clock(); count_ >= most_ || t > most_time_ + 10) { most_ = count_; most_time_ = t; } }
    else if (o <= kNumParts) position_[o - 1] = n;
    else if (o == 1 + kNumParts) pressed_ = n;
    else if (o == 2 + kNumParts + 8 + kUsedWords) playing_ = n;
    else if (o >= 2 + kNumParts + 8) used_[std::min(o - 10 - kNumParts, int(kUsedWords) - 1)] = n;
    else { if (n && n != event_[(o - 2 - kNumParts) % 8]) { event_[(o - 2 - kNumParts) % 8] = n; events_.push_back(n); } return; }      // in uiIdle, when all of them are here
    repaint();
  }
  void stateChanged(const char* key, const char* text) override {
    int i, k;
    if (!strcmp(key, "frame")) { auto t = std::make_shared<There>(); there_ = ReadThere(text, t.get()) ? t : nullptr; Sync(); repaint(); return; }
    if (!strcmp(key, "names")) { ReadNames(text); repaint(); return; }
    if (!strcmp(key, "radio")) { list_ = ReadStations(text); sized_ = false; repaint(); return; }
    if (sscanf(key, "waves%d", &i) == 1) {
      if (i < 1 || i > WaveSet::kMax) return;
      auto w = std::make_shared<WaveFile>();
      waves_.at[i - 1] = ReadWave(text, w.get()) ? w : nullptr;
      repaint();
      return;
    }
    if (sscanf(key, "pattern%d-%d", &i, &k) != 2 || i < 1 || i > kNumPatterns || k < 1 || k > kNumParts) return;
    auto p = std::make_shared<PartPattern>();
    bank_.at[i - 1][k - 1] = ReadPattern(text, p.get()) && !p->empty() ? p : nullptr;
    repaint();
  }

  // ---- drawing ----
  void onNanoDisplay() override {
    if (!getContext()) return;      // no 3D graphics on this computer: an empty window, but sound
    const float w = getWidth(), h = getHeight();
    drawn_ = open_ && std::abs(w - opened_to_) <= 8 ? int(closed_) : int(w);
    // One scale and one offset for everything. A window of another shape gets an even border.
    const float low = std::min(w / panel::kWidth, h / (panel::kHeight + kStrip)), high = std::min(w / panel::kWidth, h / (panel::kHeight + Above()));
    cover_ = open_ && high < .9f * low;      // the window did not grow
    scale_ = cover_ ? low : high;
    const float above = cover_ ? kStrip : Above();
    left_ = .5f * (w - scale_ * panel::kWidth); top_ = .5f * (h - scale_ * (panel::kHeight + above)) + scale_ * above;
    beginPath(); rect(0, 0, w, h); fillColor(Color(232, 234, 235)); fill();
    translate(left_, top_);
    scale(scale_, scale_);
    beginPath(); rect(0, 0, panel::kWidth, panel::kHeight);
    fillPaint(imagePattern(0, 0, panel::kWidth, panel::kHeight, 0, panel_, 1)); fill();
    Text(panel::kDisplayX + 39.3f, 153.7f, XXL_VERSION, 5.4f, Color(150, 157, 162), ALIGN_RIGHT, "600");      // always in sight, beside the name

    // Rings: all lit dots in one path. While a step is held, the knobs that step has its own value for are the bright ones.
    for (int own = hold_ < 0; own < 2; ++own) {
    beginPath();
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      const panel::Knob& k = panel::kKnobs[i];
      const int p = KnobParam(i);
      const float n = Norm(p);
      if (!strncmp(k.name, "display knob ", 13) && KnobName(k.name[13] - '1').empty()) continue;
      if (n < 0 || (hold_ >= 0 && own != OwnValue(p)) || Dead(Param(knob_[i]))) continue;
      const bool bipolar = (p >= VOICE1_PAN && p <= VOICE16_CUTOFF) || (k.bipolar && p > LOCKR && !(knob_[i] && knob_[i]->section == S_FX)) || TwoSided(knob_[i] ? Param(knob_[i]) : int(NONE)) || IsDepth(p) || (p >= F_MICRO && p <= F_CHORD1) || p == F_NOTE || p == F_CV1 || p == F_CV2;
      const int last = int(n * (k.leds - 1) + .5f), mid = (k.leds - 1) / 2;
      const int a = IsSource(p) ? last : bipolar ? std::min(mid, last) : 0, b = IsSource(p) ? last : bipolar ? std::max(mid, last) : last;
      for (int j = a; j <= b; ++j) {
        const float t = (-135.0f + 270.0f * j / (k.leds - 1)) * float(M_PI) / 180;
        circle(k.x + k.ring * sinf(t), k.y - k.ring * cosf(t), .85f);
      }
    }
    fillColor(own ? kOrange : Color(236, 190, 140)); fill();
    }

    for (int i = 0; i < Count(panel::kSliders); ++i) {
      const panel::Spot& s = panel::kSliders[i];
      const int p = HeldKnob(Patch(slider_[i]));
      const float y = s.y + (.5f - Norm(p)) * panel::kTravel;
      Box(s.x - 2.4f, y - 1.7f, 4.8f, 3.4f, .6f, Color(43, 48, 52));
      Box(s.x - 1.7f, y - .5f, 3.4f, 1, .4f, IsSource(p) ? kTeal : hold_ >= 0 && !OwnValue(p) ? Color(120, 50, 50) : kRed);
    }
    Leds();
    // The display knobs: what each of them is now. Without a job it is dark.
    for (int k = 0; k < 4; ++k) {
      const std::string name = KnobName(k);
      if (!name.empty()) { Text(display_x_[k], kKnobNames, name.c_str(), name.size() > 10 ? 2.3f : 2.9f, Color(255, 214, 30), ALIGN_CENTER, "600"); continue; }
      beginPath(); circle(display_x_[k], 165.3f, 7.9f); fillColor(Color(60, 64, 70, .72f)); fill();
    }
    for (int i = 0; i < Count(panel::kCaps); ++i) {
      const char* n = panel::kCaps[i].name;
      if (!strncmp(n, "step ", 5)) StepCap(i, atoi(n + 5) - 1);
      auto Is = [&](const char* name) { return !strcmp(n, name); };
      if (!strncmp(n, "bar ", 4)) BarCap(i, atoi(n + 4) - 1);
      if (Is("menu") && menu_) Cap(i, kCapWarm);
      if (Is("scale") && section_ == S_SCALE) Cap(i, kCapWarm);
      const bool held = hold_ >= 0;
      if (Is("mute") && value_[PART_MUTE] > .5f) Cap(i, kCapRed);
      if (Is("arp") && value_[ARP_MODE] > .5f) Cap(i, kCapTeal);
      if (Is("matrix") && section_ == S_MATRIX) Cap(i, kCapWarm);
      if (Is("setup") && (section_ == S_SETUP || section_ == S_PART)) Cap(i, kCapWarm);
      if (Is("play") && value_[SEQ_PLAY] > .5f) Cap(i, kCapTeal);
      if (Is("rec") && rec_) Cap(i, kCapRed);
      if (section_ == S_SOUNDS && ((Is("load") && page_ == 1) || (Is("save") && page_ == 0))) Cap(i, page_ ? kCapWarm : kCapRed);
      if (Is("paste") && copied_.kind) Dot(i, 0, kCapWarm);
    }
    Display();
    Browser();
    Tooltip();
  }

  void Dot(int i, float dy, Color c) { beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y + dy, 1.5f); fillColor(c); fill(); }
  // One sequence, in the colors of a Monomachine, and one-shots as on an Octatrack. Red: the step has the trigger that is
  // chosen with TRIG. Yellow: it has it as a one-shot. Green: it has only something else. With ALL: red or yellow for
  // a whole step, green for everything in between. A one-shot that has played goes between yellow and red.
  enum Look { DARK, GREEN, RED, YELLOW };
  Look LookOf(int step) const {
    const PartPattern& p = Pat();
    const PatternStep& q = p.step[step];
    const int once = q.bits >> kOnce & T_TRIGS, t = layer_ ? 1 << layer_ : int(T_ALL);
    if (!q.bits && !p.HasLocks(step) && q.cv[0] == 0 && q.cv[1] == 0) return DARK;
    if ((q.bits & t) != t) return GREEN;
    if (!(once & t)) return RED;
    if ((once & t) != (t & T_TRIGS)) return GREEN;
    return Used(step) & t && slow_ ? RED : YELLOW;
  }
  static Color Faint(Color c, float part) { return Color(c, Color(231, 234, 235), 1 - part); }
  // Blinking: the step has values of its own.
  void StepCap(int i, int n) {
    const PartPattern& p = Pat();
    if (Picking()) { if (n < kNumParts) PartCap(i, n); else Cap(i, kCapGrey); return; }
    const int step = bar_ * 16 + n;
    if (step >= p.length) Cap(i, kCapGrey);
    const bool held = holds_.count(step) > 0, next = rec_ && step == step_ && !position_[value_.part];
    const Look look = LookOf(step);
    if (look != DARK && !(p.HasLocks(step) && !held && blink_)) { const Color c = look == GREEN ? kCapGreen : look == RED ? kCapRed : kCapYellow; Cap(i, step < p.length ? c : Color(c, kCapGrey, .72f)); }
    if (step == position_[value_.part] - 1) {
      beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 2.5f); fillColor(kCapWhite); fill();
      beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 1.9f); fillColor(kCapTeal); fill();
    }
    if (held || next) { beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 5.0f); strokeWidth(1.1f); strokeColor(held ? Color(25, 29, 32) : kCapRed); stroke(); }
  }
  void BarCap(int i, int n) {
    if (n * 16 >= Pat().length) Cap(i, n == bar_ ? Color(225, 205, 175) : kCapGrey); else if (n == bar_) Cap(i, kCapWarm);
    if (position_[value_.part] && (position_[value_.part] - 1) / 16 == n) Dot(i, 0, kCapTeal);
  }
  void PartCap(int i, int n) {
    if (n == value_.part) Cap(i, kCapWarm); else if (value_.Of(n, VOICE_COUNT) < .5f) Cap(i, kCapGrey);
    if (value_.Of(n, PART_MUTE) > .5f) Dot(i, 0, kCapRed); else if (position_[n] && !Pat(n).empty()) Dot(i, 0, kCapTeal);
  }

  static const Color* SourceColour(int from) { return from == SRC_OFF ? NULL : from <= SRC_ENV3 ? &kTeal : from <= SRC_MOD2 ? &kPink : from >= SRC_LFO1 && from <= SRC_LFO4 ? &kBlue : &kAmber; }
  // PATTERN: the one that plays is full, and the one that waits for its turn blinks.
  bool Waits() const { return playing_ > 0 && position_any() && playing_ != Chosen() + 1; }
  bool position_any() const { for (int n : position_) if (n) return true; return false; }
  static Color Number(int i) { const unsigned char* const c = kChoiceColors[std::max(0, std::min(kNumChoiceColors - 1, i))]; return Color(c[0], c[1], c[2]); }
  void Leds() {
    int seen[9] = { 0 }, light = 0, trig = 0;
    for (int i = 0; i < Count(panel::kLeds); ++i) {
      const panel::Spot& s = panel::kLeds[i];
      const char* n = s.name;
      const Color* c = NULL; Color number;
      if (!strcmp(n, "pattern light")) { const int k = light++; if (k == (Waits() ? playing_ - 1 : Chosen()) || (k == Chosen() && blink_)) c = &kClearWarm; if (c) { beginPath(); circle(s.x, s.y, 1.2f); fillColor(*c); fill(); strokeWidth(.25f); strokeColor(Color(29, 33, 36)); stroke(); } continue; }
      if (!strcmp(n, "trig light")) { if (trig++ == layer_) { beginPath(); circle(s.x, s.y, 1.35f); fillColor(kCapRed); fill(); strokeWidth(.22f); strokeColor(Color(123, 133, 138)); stroke(); } continue; }
      const Section at = SourceSection(n);
      if (at != NUM_SECTIONS) { if (patch_ && section_ == at) c = &kTeal; }
      else if (const int slot = SlotLight(n)) {        // one light for the three slots: the source of the chosen one. Faint: that one is empty, another is in use
        const int k = slot - 1; bool full = true;
        auto At = [&](int j) { const Ref r = RefOf(k, j); return r.source < 0 ? (const Color*)NULL : SourceColour(int(See(r.source))); };
        c = At(sel_[k]); for (int j = 0; j < 3 && !c; ++j) { c = At(j); full = false; }
        if (!c) continue;
        beginPath(); circle(s.x, s.y, 1.1f); fillColor(full ? *c : Faint(*c, .38f)); fill();
        continue;
      }
      else if (!strcmp(n, "pan source light")) c = SourceColour(int(See(AMP_PAN_SRC)));
      else if (const int d = KnobLight(n)) { const int slot = SlotOf(d); if (slot >= 0) c = SourceColour(int(value_[SlotParam(slot)])); }
      else if (IsModel(n)) {
        if (PianoOn(n[0] == 'B')) {        // one of the first four lights: which piano, or the drums
          if (seen[n[0] - 'A']++ == PianoKind(n[0] == 'B')) { beginPath(); circle(s.x, s.y, 1.4f); fillColor(kBlue); fill(); }
          continue;
        }
        if (ShoalOn(n[0] == 'B')) { if (seen[n[0] - 'A']++ == 3) { beginPath(); circle(s.x, s.y, 1.4f); fillColor(kBlue); fill(); } continue; }      // the fourth
        if (RadioOn(n[0] == 'B')) {        // the light goes up and down with the station, as the needle of a dial
          const int at = Dial() ? JourneyOf(Station(n[0] == 'B'), list_.set) : Station(n[0] == 'B') * 8 / std::max(8, StationCount());      // bank 9: the first light again, in another colour
          if (seen[n[0] - 'A']++ == at % 8) { beginPath(); circle(s.x, s.y, 1.4f); fillColor(at < 8 ? kBlue : kPink); fill(); }
          continue;
        }
        const int m = int(See(n[0] == 'A' ? OSC_A_MODEL : OSC_B_MODEL));
        static const Color* bank[3] = { &kTeal, &kPink, &kAmber };
        if (seen[n[0] - 'A']++ == m % 8) c = bank[m / 8];
      } else if (!strcmp(n, "amp type")) { if (seen[2]++ == int(See(AMP_TYPE))) c = &kTeal; }
      else if (!strcmp(n, "segment type")) {
        const int j = seen[3]++, e = env_ * kEnvStride;
        static const Color* type[3] = { &kTeal, &kAmber, &kPink };
        if (See(ENV1_TYPE + e) == 1 && j < See(ENV1_COUNT + e)) c = type[int(See(ENV1_SEG1 + e + 3 * j))];
      }
      else if (!strncmp(n, "envelope ", 9) && n[9] < '4') { const int from = Cabled(SRC_ENV1, 3); if (n[9] - '1' == (from >= 0 ? from : env_)) c = &kTeal; }
      else if (!strcmp(n, "envelope type")) { if (seen[5]++ == int(See(ENV1_TYPE + env_ * kEnvStride))) c = &kTeal; }
      else if (!strncmp(n, "choose ", 7)) {      // the colour is the number
        const int from = Cabled(SRC_MOD1, 2), lfo = Cabled(SRC_LFO1, 4), m = from >= 0 ? from : lfo >= 0 ? lfo + 2 : mod_;
        if ((n[7] == 'l') == (m > 1)) { number = Number(m > 1 ? m - 2 : m); c = &number; }
      }
      else if (!strcmp(n, "mod range")) { if (See(ModBase() + MOD1_RANGE - MOD1_RATE) > .5f) c = &kAmber; }
      else if (!strcmp(n, "mod cycle")) { if (mod_ > 1 || See(ModBase() + MOD1_CYCLE - MOD1_RATE) > .5f) c = &kAmber; }
      else if (!strcmp(n, "eq voice")) { if (voice_eq_) c = &kTeal; }
      else if (!strcmp(n, "eq master")) { if (!voice_eq_) c = &kTeal; }
      else if (!strcmp(n, "fx quality")) { if (!Nothing() && NumKinds() > 1) { number = Number(KindNow()); c = &number; } }
      else if (!strcmp(n, "fx type")) { if (!Nothing()) { number = Number(ChoiceNow()); c = &number; } }
      else if (!strcmp(n, "fx freeze")) { if (hold_ >= 0 ? Trigs(FX_FREEZE) : value_[FX_FREEZE] > .5f || pressed_ >> 2 * value_.slot & 2) c = &kTeal; }
      else if (!strcmp(n, "fx seed")) { if (hold_ >= 0 ? Trigs(FX_SEED) : value_[FX_SEED] > .5f || pressed_ >> 2 * value_.slot & 1) c = &kAmber; }
      else if (!strcmp(n, "fx place motion")) { if (fx_place_ == PLACE_MOTION) c = &kTeal; }
      else if (!strcmp(n, "fx place reverb")) { if (fx_place_ == PLACE_REVERB) c = &kTeal; }
      else if (!strcmp(n, "notes from")) { const int from = int(value_[CHAIN_FOR]); if (seen[6]++ ? from != 0 : from != 1) { beginPath(); circle(s.x, s.y, 1.6f); fillColor(kClearTeal); fill(); } }
      if (!c) continue;
      beginPath(); circle(s.x, s.y, !strncmp(n, "choose", 6) || !strncmp(n, "fx place", 8) || !strcmp(n, "fx type") || !strcmp(n, "fx quality") || (!strncmp(n, "envelope ", 9) && n[9] < '4') ? 1.15f : !strcmp(n, "mod range") || !strcmp(n, "mod cycle") || !strcmp(n, "fx freeze") || !strcmp(n, "fx seed") || !strncmp(n, "eq voice", 8) || !strncmp(n, "eq master", 9) ? .95f : 1.4f); fillColor(*c); fill();
    }
  }

  const char* ActsOn() const { const int f = int(value_[CHAIN_FOR]); return f == 0 ? "SEQ ONLY" : f == 1 ? "MIDI ONLY" : "SEQ + MIDI"; }
  void Display() {
    const float x0 = panel::kDisplayX - 36.5f, x1 = panel::kDisplayX + 36.5f, y = panel::kDisplayY - 126.25f;
    if (hello_until_ < 0) hello_until_ = Clock() + 2.5;
    if (Clock() < hello_until_) {
      Text(panel::kDisplayX, 128.9f + y, "AMBROSIA", 9.0f, kText, ALIGN_CENTER, "600");
      Text(panel::kDisplayX, 135.0f + y, XXL_VERSION, 2.6f, kDim, ALIGN_CENTER, "600");
      return;
    }
    if (Clock() < acts_until_) {
      Text(panel::kDisplayX, 123.0f + y, "INPUT OF CHANCE, RANDOM, JITTER, DEJA VU", 2.9f, kText, ALIGN_CENTER, "600");
      Text(panel::kDisplayX, 132.3f + y, ActsOn(), 6.2f, kText, ALIGN_CENTER, "600");
      return;
    }
    if (menu_) { MapDisplay(x0, x1, y); return; }
    if (Clock() < slots_until_) { SlotDisplay(x0, x1, y); return; }
    // A step is held, and its own value for an envelope or a modulator turns: the curve, as the step will have it.
    if (HeldCurve()) { CurveDisplay(x0, x1, y); return; }
    if (hold_ >= 0) { HoldDisplay(x0, x1, y); return; }
    if (patch_) { PatchDisplay(x0, x1, y); return; }
    if (section_ == S_MATRIX) { MatrixDisplay(x0, x1, y); return; }
    if (VoiceList()) { VoicesDisplay(x0, x1, y); return; }
    if (section_ == S_SOUNDS) { PresetDisplay(x0, x1, y); return; }
    if (section_ == S_PART) { PartDisplay(x0, x1, y); return; }
    if (section_ == S_STEPS || section_ == S_PATTERN) { PatternDisplay(x0, x1, y); return; }
    if (section_ == S_ENV || section_ == S_MOD) { CurveDisplay(x0, x1, y); return; }
    if (SeqSection()) { SeqDisplay(x0, x1, y); return; }
    const Page page = PageNow();
    char right[64] = "";
    Right(right, sizeof(right));
    const bool busy = section_ == S_SETUP && page_ % NumPages() == 0 && !message_ && (!Fresh() || shown_ == NONE || shown_ == VOICE_TOTAL);
    Head(Title(), busy ? "" : right, y);
    if (busy) Busy(y);
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    for (int k = 0; k < 4; ++k) {
      const int p = Shift(page.p[k]);
      if (p == NONE) continue;
      char v[32], l[32];
      Describe(p, l, v); Column(p, l);
      const float x = display_x_[k];
      Cell(x, 127.1f + y, l, 2.4f, 19, kDim);
      Cell(x, 132.1f + y, v, 3.3f, 17.4f, kText);
    }
    HelpLine(y);
  }

  // ---- what every page has in common ----
  // The title is "SECTION: PAGE". Top right: what was just touched, and otherwise whose page this is.
  std::string Title() const {
    const int place = PlaceNow(); std::string s = kPlaces[place];
    if (place == P_EQ) s = voice_eq_ ? "VOICE EQ" : "MASTER EQ";
    if (place == P_ENV) s = "ENV " + std::to_string(env_ + 1);
    if (place == P_MOD || place == P_LFO) s = (mod_ < 2 ? "MOD " : "LFO ") + std::to_string(mod_ < 2 ? mod_ + 1 : mod_ - 1);
    if (place == P_FX && strcmp(PageNow().title, "ROUTING")) s = fx_place_ == PLACE_MOTION ? "FX1" : "FX2";
    return s + ": " + PageNow().title;
  }
  bool ForAll() const { return section_ == S_FX || (section_ == S_EQ && !voice_eq_) || (section_ == S_SETUP && page_ % NumPages() == 2) || (section_ == S_SOUNDS && setups_); }
  void Whose(char* text, int size) const { if (section_ == S_FX && !patch_ && page_ % NumPages() == 0) { snprintf(text, size, "%s", OtherFx().c_str()); return; } if (ForAll()) snprintf(text, size, "ALL PARTS"); else snprintf(text, size, "PART %d", value_.part + 1); }
  // For a while after something was touched the display says what it is now.
  bool Fresh() const { return drag_ != NONE || Clock() < fresh_until_; }
  void Freshen() { fresh_until_ = Clock() + 4; }
  void Right(char* right, int size) const {
    right[0] = 0;
    if (message_) { snprintf(right, size, "%s", message_); return; }
    if (Fresh()) {
      if (const Cable* c = Find(shown_)) DescribeCable(c, right, size);
      else if (IsExtra(shown_)) DescribeExtra(shown_, right, size);
      else if (shown_ >= 0 || shown_ == F_EFFECT || shown_ == F_KIND || shown_ == F_LENGTH || shown_ == F_SPEED || shown_ == F_FEEL) {
        char v[32], l[32], by[40]; Describe(shown_, l, v); MovedBy(shown_, by, sizeof(by));
        if (const int k = ColumnOf(shown_); k >= 0) { if (by[0]) snprintf(right, size, "%s  %s%s", l, v, by); }      // its value stands below already
        else snprintf(right, size, "%s  %s%s", l, v, by);
      } else if (const int d = Touched()) {       // it was turned while pressed
        const int slot = SlotOf(d); char v[32] = "-", how[32] = "";
        if (slot >= 0) { FormatParam(SLOT1_SRC, value_[SlotParam(slot)], v, 32); FormatParam(SLOT1_AMT, value_[SlotParam(slot) + 2], how, 32); }
        snprintf(right, size, "%s < %s  %s", KnobNameOf(d).c_str(), v, how);
      }
    }
    if (!right[0]) Whose(right, size);
  }
  int ColumnOf(int p) const { const Page page = PageNow(); for (int k = 0; k < 4; ++k) if (Shift(page.p[k]) == p) return k; return -1; }
  // Title and text never meet: the text gets smaller, and then the title.
  void Head(const std::string& title, const char* right, float y, float base = 121.4f, float size = 3.2f, Color ink = kText, bool count = false) {
    const float x0 = panel::kDisplayX - 36.5f, x1 = panel::kDisplayX + 36.5f;
    std::string place;
    if (count) { int at, of; Stops(&at, &of); if (of > 1) place = std::to_string(at + 1) + " OF " + std::to_string(of); }
    fontFace("600");
    fontSize(1.9f * 1.2f); const float extra = place.empty() ? 0 : Width(place) + 1.8f;
    fontSize(size * 1.2f); float wide = Width(title);
    float small = *right ? Fit(right, size, std::max(30.0f, 73 - wide - extra - 3)) : size;
    if (small < 2.3f) small = 2.3f;
    fontFace("600"); fontSize(small * 1.2f); const float room = 73 - Width(right) - extra - 3;
    const float first = Fit(title, size, room);
    fontSize(first * 1.2f); wide = Width(title);
    Text(x0, base + y, title.c_str(), first, ink, ALIGN_LEFT, "600");
    if (extra > 0) Text(x0 + wide + 1.8f, base + y, place.c_str(), 1.9f, kDim, ALIGN_LEFT, "600");
    Text(x1, base + y, right, small, ink, ALIGN_RIGHT, "600");
  }
  // The name over a value on the display, where the title of the page says the rest.
  void Column(int p, char* l) const {
    static const struct { int p; const char* name; } k[] = { { MUL_A, "A" }, { MUL_B, "B" }, { MUL_AB, "RM" }, { MUL_POST, "POST" }, { MUL_A_MOD, "A" }, { MUL_B_MOD, "B" }, { MUL_AB_MOD, "RM" }, { MUL_POST_MOD, "POST" }, { MUL_A_SRC, "A" }, { MUL_B_SRC, "B" }, { MUL_AB_SRC, "RM" }, { MUL_POST_SRC, "POST" },
      { OSC_A_TIMBRE_MOD, "TIMBRE" }, { OSC_A_MORPH_MOD, "MORPH" }, { OSC_A_TIMBRE_SRC, "TIMBRE" }, { OSC_A_FM_SRC, "FM" }, { OSC_A_MORPH_SRC, "MORPH" }, { OSC_B_TIMBRE_MOD, "TIMBRE" }, { OSC_B_MORPH_MOD, "MORPH" }, { OSC_B_TIMBRE_SRC, "TIMBRE" }, { OSC_B_FM_SRC, "FM" }, { OSC_B_MORPH_SRC, "MORPH" },
      { FILTER_ENV, "MOD" }, { FILTER_ENV_SRC, "MOD SOURCE" }, { AMP_ENV_SRC, "ENV" }, { AMP_MOD_SRC, "MOD" }, { AMP_PAN_SRC, "PAN SOURCE" },
      { EQ_LOW_F, "LOW" }, { EQ_LOMID_F, "LO MID" }, { EQ_HIMID_F, "HI MID" }, { EQ_HIGH_F, "HIGH" }, { VEQ_LOW_F, "LOW" }, { VEQ_LOMID_F, "LO MID" }, { VEQ_HIMID_F, "HI MID" }, { VEQ_HIGH_F, "HIGH" } };
    for (const auto& i : k) if (i.p == p) snprintf(l, 32, "%s", i.name);
    if (p == AMP_FX && section_ == S_FX) snprintf(l, 32, "FX SEND P%d", value_.part + 1);
    if (p == PART_GOES && section_ == S_FX) snprintf(l, 32, "P%d GOES TO", value_.part + 1);
    if (section_ == S_ENV && page_ % NumPages() && strlen(l) > 6 && !strcmp(l + strlen(l) - 6, " CURVE")) l[strlen(l) - 6] = 0;
    if (!strncmp(l, "RND ", 4)) memmove(l, l + 4, strlen(l + 4) + 1);
  }

  // ---- the map behind MENU ----
  static constexpr float kMapTop = 116.4f, kMapStep = 3.95f;
  void MapDisplay(float x0, float x1, float y) {
    for (int i = 0; i < NUM_PLACES; ++i) {
      const float x = display_x_[i % 4], top = kMapTop + y + i / 4 * kMapStep; const bool here = i == light_;
      if (here) Box(x - 8.9f, top, 17.8f, kMapStep - .35f, .5f, kText);
      Text(x, top + 2.75f, kPlaces[i], 2.7f, here ? Color(12, 12, 12) : kText, ALIGN_CENTER, "600");
      if (i < 7 && i % 4 < 3) Text(.5f * (x + display_x_[i % 4 + 1]), top + 2.75f, ">", 2.4f, kDim, ALIGN_CENTER, "600");
    }
    beginPath(); rect(x0, 132.4f + y, x1 - x0, .2f); fillColor(kLine); fill();
    const std::vector<Leaf> v = Stops(light_); const int i = std::min(light_page_, int(v.size()) - 1);
    char t[64]; if (v.size() > 1) snprintf(t, sizeof(t), "PAGE %d OF %d: %s", i + 1, int(v.size()), TitleOf(v[i])); else snprintf(t, sizeof(t), "PAGE: %s", TitleOf(v[i]));
    Text(x0, 135.9f + y, t, 2.7f, kText, ALIGN_LEFT, "600");
    Text(x1, 135.9f + y, "PRESS = OPEN", 2.5f, kDim, ALIGN_RIGHT, "600");
  }
  struct Leaf { Section s; int page; };
  const char* TitleOf(const Leaf& t) const { return Pages(t.s)[t.page].title; }
  // All pages of a place, in their order.
  std::vector<Leaf> Stops(int place) const {
    std::vector<Leaf> v;
    auto Add = [&](Section s) { const int n = int(Pages(s).size()); for (int i = 0; i < n; ++i) v.push_back({ s, i }); };
    switch (place) {
      case P_OSC_A: Add(S_OSC_A); break; case P_OSC_B: Add(S_OSC_B); break; case P_MIX: Add(S_MUL); break; case P_BODY: Add(S_BODY); break;
      case P_FILTER: Add(S_FILTER); break; case P_AMP: Add(S_AMP); break; case P_FX: Add(S_FX); break; case P_EQ: Add(S_EQ); break;
      case P_ENV: Add(S_ENV); break; case P_MOD: case P_LFO: Add(S_MOD); break; case P_MATRIX: Add(S_MATRIX); break;
      case P_SEQUENCER: Add(S_PATTERN); Add(S_TEMPO); Add(S_FILL); Add(S_KEYS); break;
      case P_NOTES: Add(S_ARP); Add(S_CHANCE); Add(S_RANDOM); Add(S_SCALE); Add(S_TIMING); Add(S_DEJA); break;
      case P_SOUNDS: v = { { S_SOUNDS, 1 }, { S_SOUNDS, 0 }, { S_SOUNDS, 2 }, { S_SOUNDS, 3 }, { S_SOUNDS, 4 } }; break;
      case P_SETUP: Add(S_PART); Add(S_SETUP); break;
    }
    return v;
  }
  int PlaceNow() const {
    switch (section_) {
      case S_OSC_A: return P_OSC_A; case S_OSC_B: return P_OSC_B; case S_MUL: return P_MIX; case S_BODY: return P_BODY; case S_FILTER: return P_FILTER; case S_AMP: return P_AMP;
      case S_FX: return P_FX; case S_EQ: return P_EQ; case S_ENV: return P_ENV; case S_MOD: return mod_ < 2 ? P_MOD : P_LFO; case S_MATRIX: return P_MATRIX; case S_SOUNDS: return P_SOUNDS; case S_PART: case S_SETUP: return P_SETUP;
      case S_ARP: case S_CHANCE: case S_RANDOM: case S_SCALE: case S_TIMING: case S_DEJA: return P_NOTES;
      default: return P_SEQUENCER;
    }
  }
  // Which of them the display shows.
  std::vector<Leaf> Stops(int* at, int* of) const {
    const std::vector<Leaf> v = Stops(PlaceNow()); *at = 0; *of = int(v.size());
    const Section s = section_ == S_STEPS || section_ == S_LENGTH ? S_PATTERN : section_; const int page = s == S_SOUNDS ? page_ : page_ % NumPages();
    for (int i = 0; i < *of; ++i) if (v[i].s == s && v[i].page == page) *at = i;
    return v;
  }
  void Open(int place, int i) {
    const std::vector<Leaf> v = Stops(place); const Leaf t = v[std::max(0, std::min(int(v.size()) - 1, i))];
    menu_ = false; patch_ = false; picking_ = NONE; shown_ = NONE; all_bars_ = false; message_ = NULL;
    if (place == P_MOD && mod_ > 1) Modulator(modulator_); else if (place == P_LFO && mod_ < 2) Modulator(lfo_);
    if (t.s == S_SOUNDS) OpenPresets(t.page); else if (t.s != S_MATRIX) { section_ = t.s; page_ = t.page; } else if (section_ != S_MATRIX) OpenMatrix(section_);
  }
  void Modulator(int i) { mod_ = i; (i < 2 ? modulator_ : lfo_) = i; }
  // MENU opens the map, and then moves its light to the next place.
  void Menu() {
    if (menu_) { light_ = (light_ + 1) % NUM_PLACES; light_page_ = 0; return; }
    int of; menu_ = true; light_ = PlaceNow(); Stops(&light_page_, &of); ReleaseAll(); patch_ = false; picking_ = NONE;
  }
  bool ClickMap(float x, float y) {
    if (!menu_ || !OnDisplay(x, y)) return false;
    const int row = int(floorf((y - panel::kDisplayY + 126.25f - kMapTop) / kMapStep));
    if (row < 0 || row > 3) { Open(light_, light_page_); return true; }
    int near = 0; for (int i = 1; i < 4; ++i) if (fabsf(x - display_x_[i]) < fabsf(x - display_x_[near])) near = i;
    Open(4 * row + near, 4 * row + near == light_ ? light_page_ : 0);
    return true;
  }
  static bool OnMap(int p) { return p <= M_PLACE && p >= M_OPEN; }

  bool HeldCurve() const { return hold_ >= 0 && lock_to_ != NONE && ((section_ == S_ENV && lock_to_ >= ENV1_TYPE + env_ * kEnvStride && lock_to_ < ENV1_TYPE + (env_ + 1) * kEnvStride) || (section_ == S_MOD && lock_to_ >= ModBase() && lock_to_ < ModBase() + kModStride)); }

  // The three slots of a knob, the chosen one bright.
  void SlotDisplay(float x0, float x1, float y) {
    const Cable& c = kCables[slots_of_]; const std::string whole = Title();
    Head(whole.substr(0, whole.find(':')) + ": " + c.to, "SLOT = NEXT", y);
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    for (int j = 0; j < 3; ++j) {
      const Ref r = RefOf(slots_of_, j); const bool used = r.source >= 0 && value_[r.source] > .5f; const Color& k = j == sel_[slots_of_] ? kText : kDim; const float at = 127.7f + 4.0f * j + y;
      char v[32] = "EMPTY", d[32] = ""; if (used) { FormatParam(r.source, value_[r.source], v, 32); FormatParam(r.depth, value_[r.depth], d, 32); }
      Text(x0, at, ("SLOT " + std::to_string(j + 1)).c_str(), 3.0f, k, ALIGN_LEFT, "600"); Text(x0 + 17, at, v, 3.0f, k, ALIGN_LEFT, "600"); Text(x1, at, d, 3.0f, k, ALIGN_RIGHT, "600");
    }
  }

  void PatchDisplay(float x0, float x1, float y) {
    char right[64] = "", v[32]; Right(right, sizeof(right));
    const int place = PlaceNow();
    const std::string whole = Title();
    Head(whole.substr(0, whole.find(':')) + ": SOURCES", right, y);
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    HelpLine(y);
    if (OnPage()) {
      for (int k = 0; k < 4; ++k) {
        const int p = Shift(PageNow().p[k]), d = p >= 0 ? DestOf(p) : 0; if (!d) continue;
        char l[32], unused[32]; Describe(p, l, unused); Column(p, l); const int slot = SlotOf(d); FormatParam(SLOT1_SRC, slot < 0 ? 0 : value_[SlotParam(slot)], v, 32);
        Cell(display_x_[k], 127.1f + y, l, 2.4f, 19, Touched() == d ? kText : kDim); Cell(display_x_[k], 132.1f + y, slot < 0 ? "-" : v, 3.3f, 17.4f, kText);
      }
      return;
    }
    if (const int d = Touched()) {         // any other knob: what moves it, and how much
      const int slot = SlotOf(d);
      const float* const x = display_x_;
      FormatParam(SLOT1_SRC, slot < 0 ? 0 : value_[SlotParam(slot)], v, 32);
      Text(x[0], 127.1f + y, "KNOB", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[0], 132.1f + y, KnobNameOf(d).c_str(), KnobNameOf(d).size() > 9 ? 2.2f : 3.0f, kText, ALIGN_CENTER, "600");
      Text(x[1], 127.1f + y, "SOURCE", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[1], 132.1f + y, slot < 0 ? "-" : v, strlen(v) > 9 ? 2.2f : 3.0f, kText, ALIGN_CENTER, "600");
      FormatParam(SLOT1_AMT, slot < 0 ? 0 : value_[SlotParam(slot) + 2], v, 32);
      Text(x[3], 127.1f + y, "DEPTH", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 132.1f + y, slot < 0 ? "-" : v, 3.0f, kText, ALIGN_CENTER, "600");
      return;
    }
    if (!Nth(section_, 0)) { Text(.5f * (x0 + x1), 131.0f + y, section_ == S_FX ? "TURN A KNOB = SOURCE. PAGE = MORE" : "TURN A KNOB TO SELECT ITS SOURCE", 3.0f, kText, ALIGN_CENTER, "600"); return; }
    int col = 0;
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      if (strncmp(panel::kKnobs[i].name, "display", 7)) continue;
      const Cable* k = Nth(section_, col++);
      if (!k) continue;
      const int p = Code(k, true), slot = SlotNumber(k);
      char l[32]; if (slot) snprintf(l, sizeof(l), "%s, SLOT %d", k->label, slot + 1); else snprintf(l, sizeof(l), "%s", k->label);
      const Ref r = RefOf(int(k - kCables), slot);
      if (r.source < 0) snprintf(v, sizeof(v), "-"); else FormatParam(r.source, value_[r.source], v, 32);
      Text(panel::kKnobs[i].x, 127.1f + y, l, 2.4f, p == shown_ ? kText : kDim, ALIGN_CENTER, "600");
      Text(panel::kKnobs[i].x, 132.1f + y, v, strlen(v) > 9 ? 2.6f : 3.3f, kText, ALIGN_CENTER, "600");
    }
  }

  // ---- the curve of the envelope or modulator, in the dots of the real display ----
  enum { ROWS = 29 };
  void CurveDisplay(float x0, float x1, float y) {
    const bool env = section_ == S_ENV;
    const int first = env ? ENV1_TYPE + env_ * kEnvStride : ModBase(), size = env ? kEnvStride : kModStride;
    std::vector<float> p(size);
    for (int i = 0; i < size; ++i) p[i] = See(first + i);
    if (!env && mod_ > 1) p[MOD1_CYCLE - MOD1_RATE] = 1;
    const int motion = env ? 0 : MotionNow(); const bool hears = !env && Listens(motion) && See(MOD1_FROM + mod_ * kMotionStride) > .5f;
    std::vector<float> key = p; key.push_back(float(motion)); key.push_back(hears); key.push_back(float(first)); key.push_back(value_[SEQ_TEMPO]);
    if (key != curve_key_) {
      const bool same = curve_key_.size() == key.size() && curve_key_[key.size() - 2] == key[key.size() - 2];
      float window = same ? window_ : 0;
      curve_key_ = key;
      if (env) DrawEnvelope(p.data(), ROWS, &curve_, &window); else { DrawModulator(p.data(), value_[SEQ_TEMPO], ROWS, &curve_, &window, motion, hears); wave_ = motion ? kMotionNames[motion] : WaveName(p.data()); }
      if (same && window != window_) scale_until_ = Clock() + 1.2;
      window_ = window;
    }
    const int shown = hold_ >= 0 && lock_to_ != NONE ? lock_to_ : shown_;
    const int type = env ? int(p[0]) : 0, at = env ? shown - first - 1 : -1;
    const int touched = at >= 0 && at < 18 && type < 2 ? at / 3 : -1;
    // Top line: what this is, and what was touched.
    char right[64] = "", t[48];
    std::string left = Title();
    if (hold_ >= 0) left = "STEP " + std::to_string(hold_ + 1) + ", " + left.substr(0, left.find(':'));
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (hold_ < 0 && !Fresh()) snprintf(right, sizeof(right), "PART %d", value_.part + 1);
    else if (shown == Level()) snprintf(right, sizeof(right), "LEVEL  %.0f %%", 100 * See(shown));
    else if (!env && shown >= MOD1_TYPE && shown <= LFO4_FROM) { char l[32], v[32]; DescribeAs(shown, See(shown), l, v); snprintf(right, sizeof(right), "%s  %s", l, v); }
    else if (shown >= first && shown < first + size) {
      char l[32], v[32]; DescribeAs(shown, See(shown), l, v);
      snprintf(right, sizeof(right), "%s  %s", l, v);
      if (at >= 0 && at < 18 && at % 3 == 1 && type != 1 && Dead(shown)) snprintf(right, sizeof(right), "KNOB %d: NO FUNCTION IN %s", at / 3 + 1, type == 3 ? "RADAR" : type ? "FUNCTION GEN" : "ADSR");
      if (type == 1 && touched >= 0 && at % 3 < 2) {           // what the block is, and what this does to it
        static const char* const knob[] = { "", "CURVE", "END LEVEL", "TIME", "", "GLIDE", "SHAPE" };
        const int block = int(p[1 + 3 * touched + 2]); const char* const name = block == 0 ? "RAMP" : block == 1 ? "STEP" : "HOLD";
        const SegmentUse use = KnobUse(p.data(), touched);
        if (use == USE_OFF) snprintf(right, sizeof(right), "INACTIVE: SEGMENTS = %d", int(value_[ENV1_COUNT + env_ * kEnvStride]));
        else if (at % 3 && use == USE_HELD) snprintf(right, sizeof(right), "KNOB %d: NO FUNCTION, TIME = GATE", touched + 1);
        else snprintf(right, sizeof(right), "%s %d %s  %s", name, touched + 1, at % 3 ? knob[use] : block ? "LEVEL" : "TIME", v);
      }
    }
    if (!right[0]) snprintf(right, sizeof(right), "PART %d", value_.part + 1);
    if (hold_ >= 0) { Box(x0 - 1, 117.7f + y, x1 - x0 + 2, 4.4f, .6f, kText); }
    const Color ink = hold_ >= 0 ? Color(12, 12, 12) : kText;
    Head(left, right, y, 120.9f, 3.0f, ink, hold_ < 0);
    // The curve, as large as LEVEL lets it be.
    const float level = std::max(0.0f, std::min(1.0f, See(Level()))); const int still = std::max(0, curve_.zero);
    auto At = [&](int v) { return still + int(lrintf((v - still) * level)); };
    const float dot = (x1 - x0) / Curve::WIDTH, bottom = 130.9f + y;
    auto Dots = [&](int x, int low, int high) { rect(x0 + x * dot, bottom - (high + 1) * dot, dot * 1.02f, (high - low + 1) * dot); };
    beginPath();
    if (curve_.zero >= 0) for (int x = 0; x < Curve::WIDTH; x += 4) Dots(x, curve_.zero, curve_.zero);
    for (int x = 1; x < Curve::WIDTH; ++x) if (curve_.segment[x] != curve_.segment[x - 1] && type < 2) for (int k = 0; k < ROWS; k += 3) Dots(x, k, k);
    if (curve_.key_up >= 0) for (int k = 0; k < ROWS; k += 2) Dots(curve_.key_up, k, k);
    fillColor(Shade(.34f)); fill();
    for (int bright = 0; bright < 2; ++bright) {
      const bool all = touched < 0 || (type == 1 && touched >= int(p[ENV1_COUNT - ENV1_TYPE]));
      beginPath();
      for (int x = 0; x < Curve::WIDTH; ++x) if (curve_.low[x] <= curve_.high[x] && (all || curve_.segment[x] == touched) == bool(bright)) Dots(x, std::max(0, At(curve_.low[x]) - (bright ? 1 : 0)), At(curve_.high[x]));
      fillColor(bright ? kText : Shade(.55f)); fill();
    }
    // Numbers of the segments, or what the time axis is.
    if (env && type < 2) {
      static const char* const adsr[6] = { "A", "D", "S", "R", "DELAY", "HOLD" };
      for (int x = 0; x < Curve::WIDTH;) {
        int end = x; while (end < Curve::WIDTH && curve_.segment[end] == curve_.segment[x]) ++end;
        const int s = curve_.segment[x];
        if (s >= 0 && x < 212 && end - x > (type == 0 && s > 3 ? 20 : 6)) {
          if (type) snprintf(t, sizeof(t), "%d", s + 1); else snprintf(t, sizeof(t), "%s", adsr[s]);
          Text(x0 + std::min(212.0f, .5f * (x + end)) * dot, 133.0f + y, t, 2.1f, s == touched ? kText : kDim, ALIGN_CENTER, "600");
        }
        x = end;
      }
    }
    if (curve_.key_up >= 0 && curve_.key_up < 225) Text(x0 + (curve_.key_up + 3) * dot, (type == 2 ? 133.1f : 124.3f) + y, "GATE LOW", 2.0f, kDim, ALIGN_LEFT, "600");
    if (curve_.num_next) Text(x1, 124.3f + y, "TRIG = NEXT STEP", 1.9f, kDim, ALIGN_RIGHT, "600");
    if (curve_.seconds < .1f) snprintf(t, sizeof(t), "WINDOW = %.0f ms", curve_.seconds * 1000); else if (curve_.seconds < 600) snprintf(t, sizeof(t), "WINDOW = %.3g s", curve_.seconds); else snprintf(t, sizeof(t), "WINDOW = %.0f min", curve_.seconds / 60);
    Text(x1, 133.0f + y, t, 2.1f, Clock() < scale_until_ ? kText : kDim, ALIGN_RIGHT, "600");
    if (!env) {
      const float hz = MotionHz(motion, p.data(), value_[SEQ_TEMPO]);
      if (hz < 1 / 120.0f) snprintf(t, sizeof(t), "%s = %.1f min", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "PERIOD" : "LENGTH", 1 / hz / 60);
      else if (hz < .1f) snprintf(t, sizeof(t), "%s = %.0f s", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "PERIOD" : "LENGTH", 1 / hz);
      else if (hz < 2) snprintf(t, sizeof(t), "%s = %.1f s", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "PERIOD" : "LENGTH", 1 / hz);
      else snprintf(t, sizeof(t), hz < 100 ? "%s = %.0f ms" : "%s = %.1f ms", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "PERIOD" : "LENGTH", 1000 / hz);
      Text(.5f * (x0 + x1), 133.1f + y, t, 2.1f, kDim, ALIGN_CENTER, "600");
    }
    BottomLine(y);
  }
  int Level() const { return section_ == S_ENV ? ENV1_LEVEL + env_ : mod_ < 2 ? MOD1_LEVEL + mod_ : LFO1_LEVEL + mod_ - 2; }
  // The four knobs below, in one line under a picture.
  void BottomLine(float y, int from = 0) {
    for (int i = from; i < 4; ++i) {
      const int p = DisplayKnob(i);
      if (p == NONE) continue;
      char l[32], v[32], t[80]; Describe(p, l, v); Column(p, l);
      if (hold_ >= 0 && lock_to_ != NONE && p <= LOCKV) { snprintf(l, sizeof(l), p <= LOCKR ? "RANDOM" : "VALUE"); if (p <= LOCKR) { const PatternLock* o = FindLock(p); snprintf(v, sizeof(v), "+/-%.0f %%", o ? 100 * o->random : 0.0f); } else { char unused[32]; DescribeAs(Target(p), See(Target(p)), unused, v); } }
      snprintf(t, sizeof(t), "%s %s", l, v);
      Cell(display_x_[i], 136.1f + y, t, 2.3f, 18.9f, shown_ == p ? kText : kDim);
    }
  }
  // The name under a display knob; empty: it has nothing to do now.
  static constexpr float kKnobNames = 173.7f;
  std::string KnobName(int k) const {
    const int p = DisplayKnob(k);
    char l[32], v[32];
    if (p == NONE || p == FIXED || hello_until_) return "";
    if (p == M_PLACE) return "SECTION";
    if (p == M_PAGE) return "PAGE";
    if (p == M_OPEN) return "OPEN";
    if (hold_ >= 0 && lock_to_ != NONE && p <= LOCKV) return p <= LOCKR ? "RANDOM" : Target(p) == CHAIN_ELSE ? "ELSE" : "VALUE";
    if (p == ROW) return "LINE";
    if (p == VROW) return "VOICE";
    if (p <= VOICE16_CUTOFF && p >= VOICE1_PAN) { static const char* const own[3] = { "PAN", "TUNE", "CUTOFF" }; return own[(p - VOICE1_PAN) % kOwnStride]; }
    if (p == FROM) return "SOURCE";
    if (p == TO) return "TO";
    if (p == GROUP) return "GROUP";
    if (p == WHAT) return "WHAT";
    if (p == LIST) return "PRESET";
    if (p == WORLD) return "COLLECTION";
    if (p == BACK) return "UNDO";
    if (p == PLACE) return "CURSOR";
    if (p == LETTER) return "LETTER";
    if (p == REPLACE) return "STORE";
    if (p == END) return "TO";
    if (p == FOLDER) return "OPEN";
    if (p == WFILE) return "BANK";
    if (p == RFOLDER) return "FOLDER";
    if (p == JOURNEY) return "BANK";
    if (p == F_ROWVALUE) return "VALUE";
    if (p == F_ROWRANDOM) return "RANDOM";
    if (section_ == S_MATRIX) return k == 1 ? "SOURCE" : "DEPTH";
    if (patch_) {
      if (OnPage()) { Describe(Shift(PageNow().p[k]), l, v); Column(Shift(PageNow().p[k]), l); return l; }
      if (Touched()) return k == 1 ? "SOURCE" : "DEPTH";
      const Cable* c = Nth(section_, k); return c ? c->label : "";
    }
    Describe(p, l, v); Column(p, l);
    return l;
  }
  int DisplayKnob(int k) const { for (int i = 0; i < Count(panel::kKnobs); ++i) if (!strncmp(panel::kKnobs[i].name, "display knob ", 13) && panel::kKnobs[i].name[13] == '1' + k) return KnobParam(i); return NONE; }

  void Text(float x, float y, const char* s, float size, Color c, int align, const char* font) {
    fontFace(font); fontSize(size * 1.2f); fillColor(c); textAlign(align | ALIGN_BASELINE); text(x, y, s, NULL);
  }
  // Over a display knob, but never past the ends of the line under the title, or into the next column.
  void Cell(float x, float y, const char* s, float size, float room, Color c) {
    float a = panel::kDisplayX - 36.5f, b = panel::kDisplayX + 36.5f;
    for (int i = 0; i < 4; ++i) { if (display_x_[i] < x - 1) a = .5f * (display_x_[i] + x) + .9f; else if (display_x_[i] > x + 1) { b = .5f * (display_x_[i] + x) + .3f; break; } }
    size = Fit(s, size, std::min(room, b - a)); const float half = .5f * Width(s);
    Text(std::min(std::max(x, a + half), b - half), y, s, size, c, ALIGN_CENTER, "600");
  }
  void Box(float x, float y, float w, float h, float r, Color c) { beginPath(); roundedRect(x, y, w, h, r); fillColor(c); fill(); }
  void Cap(int i, Color c) { beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 4.1f); fillColor(c); fill(); }

  // ---- parameters ----
  static const Name* Lookup(const char* n) {
    for (const Name& k : kNames) if (!strcmp(k.name, n)) return &k;
    return NULL;
  }
  int Shift(int p) const {
    if (p >= ENV1_TYPE && p < ENV1_TYPE + kEnvStride) return p + env_ * kEnvStride;
    if (p >= MOD1_RATE && p < MOD1_RATE + kModStride) return ModBase() + p - MOD1_RATE;
    if (p == ENV1_LEVEL) return p + env_;
    if (p == MOD1_TYPE || p == MOD1_FROM) return p + mod_ * kMotionStride;
    if (p == MOD1_LEVEL) return mod_ < 2 ? p + mod_ : LFO1_LEVEL + mod_ - 2;
    if (voice_eq_ && p >= EQ_LOW && p <= EQ_ON) return p == EQ_ON ? NONE : p < EQ_LOW_F ? p - EQ_LOW + VEQ_LOW : p - EQ_LOW_F + VEQ_LOW_F;
    return p;
  }
  int MotionNow() const { return int(See(MOD1_TYPE + mod_ * kMotionStride)); }      // what the modulator on the knobs is
  int ModBase() const { return mod_ < 2 ? MOD1_RATE + mod_ * kModStride : LFO1_RATE + (mod_ - 2) * kModStride; }
// MOD and LFO: the one of the group that was used last, and then the next. While a source is chosen: the source, the first and then the next.
  void Choose2(bool lfo) {
    const int first = lfo ? SRC_LFO1 : SRC_MOD1, count = lfo ? 4 : 2;
    auto After = [&](int source) { const int k = source - first; return first + (k >= 0 && k < count ? (k + 1) % count : 0); };
    if (section_ == S_MATRIX && picking_ == FROM) { const int next = After(Cell(FROM)); Put(CellParam(FROM), float(next)); group_ = std::max(1, GroupOf(FROM, next)); return; }      // the list stays open
    const int from = Feeds(); if (patch_ && PickSource(After(from >= 0 ? int(value_[from]) : 0))) return;
    const bool here = section_ == S_MOD && lfo == (mod_ > 1);
    Modulator(lfo ? 2 + (here ? mod_ - 1 : lfo_ - 2) % 4 : here ? 1 - mod_ : modulator_); Show(S_MOD); shown_ = NONE;
  }
  // ---- SOURCE: while it is on, the modulation knobs of its section choose the source instead of the depth ----
  static bool IsMover(int p) { return p <= MOVER && p > DEPTH; }
  static bool IsExtra(int p) { return p <= XDEPTH && p > LOCKV; }
  static bool IsSource(int p) { return p >= 0 ? kParams[p].kind == K_SOURCE : IsMover(p) || (p <= XSOURCE && p > LOCKV); }
  static bool IsDepth(int p) { return p <= DEPTH && p > XSOURCE; }
  static const Cable* Find(int p) { for (const Cable& c : kCables) if (p == c.source || p == c.depth) return &c; return NULL; }
  static const Cable* Nth(Section s, int n) { for (const Cable& c : kCables) if (c.section == s && !n--) return &c; return NULL; }
  // ---- the three slots of a modulation knob: the first is its own cable, the others are lines of the matrix ----
  struct Ref { int source, depth; };        // the parameters, or -1 while there is no such line
  Ref RefOf(int cable, int slot) const {
    const Cable& c = kCables[cable];
    if (!slot) return { c.source, c.depth };
    if (c.depth == FILTER_ENV && slot-- == 1) return { FILTER_MOD_SRC, FILTER_MOD };      // the filter has had two all the time
    const int d = DestOf(c.moves);
    for (int i = 0; i < kNumSlots; ++i) { const int s = SlotParam(i); if (int(value_[s + 1]) == d && !--slot) return { s, s + 2 }; }
    return { -1, -1 };
  }
  int SlotNumber(const Cable* c) const { return sel_[c - kCables]; }
  int Code(const Cable* c, bool source) const {
    const int k = int(c - kCables), j = sel_[k];
    if (!j || (c->depth == FILTER_ENV && j == 1)) { const Ref r = RefOf(k, j); return source ? r.source : r.depth; }
    return (source ? XSOURCE : XDEPTH) - 4 * k - j;
  }
  static int ExtraOf(int p) { return p <= XSOURCE ? XSOURCE - p : XDEPTH - p; }        // 4 x cable + slot
  Ref RefOf(int code) const { return RefOf(ExtraOf(code) / 4, ExtraOf(code) % 4); }
  void DescribeExtra(int code, char* text, int size) const {
    const Cable& c = kCables[ExtraOf(code) / 4]; const Ref r = RefOf(code);
    char v[32], d[32];
    if (r.source < 0 || value_[r.source] < .5f) { snprintf(text, size, "SLOT %d > %s: EMPTY", ExtraOf(code) % 4 + 1, c.to); return; }
    FormatParam(r.source, value_[r.source], v, 32); FormatParam(r.depth, value_[r.depth], d, 32);
    snprintf(text, size, "%s > %s  %s", v, c.to, d);
  }
  // A new line of the matrix for it. Its source is the first LFO until another one is chosen.
  void SetExtra(int code, int place) {
    const bool source = code <= XSOURCE;
    if (hold_ >= 0) { Say(source ? "SOURCE LOCK: SLOT 1 ONLY" : "NO SOURCE ASSIGNED"); return; }
    Ref r = RefOf(code);
    if (r.source < 0) {
      if (source && !place) return;
      const int i = FreeSlot(); if (i < 0) return;
      const int s = SlotParam(i), k = ExtraOf(code) / 4;
      Put(s, 0); Put(s + 2, 0); Put(s + 1, float(DestOf(kCables[k].moves)));
      r = { s, s + 2 };
      for (int j = 1; j < 3; ++j) if (RefOf(k, j).source == s) sel_[k] = j;        // it is the next one in the row
    }
    if (source && !place) { Put(r.depth, 0); Put(r.source, 0); Put(r.source + 1, 0); return; }
    if (source) Put(r.source, float(place));
    else { if (value_[r.source] < .5f) Put(r.source, SRC_LFO1); Put(r.depth, (place - 100) / 100.0f); }
  }
  // "A FM slot light", or with button "A FM slot": 1 + the cable, or 0.
  static int SlotLight(const char* n, bool button = false) {
    const char* end = strstr(n, " slot");
    if (!end || (end[5] == 0) != button) return 0;
    for (const Name& k : kNames) if (!strncmp(k.name, n, end - n) && !k.name[end - n]) if (const Cable* c = Find(k.param)) return 1 + int(c - kCables);
    return 0;
  }

  // In EFFECTS, EQ and MODULATOR every knob chooses what moves it, through a free slot. So do SPREAD and FX SEND. PAN has a source of its own.
  int Patch(const Name* n) const {
    const int p = Param(n), d = n && (Sourced(n->section) || p == AMP_SPREAD || p == AMP_FX) ? DestOf(p) : 0;
    if (d && drag_ == DEPTH - d) return drag_;
    if (!n) return p;
    const bool on = patch_ && n->section == section_;
    if (const Cable* c = Find(p == AMP_PAN && on && hold_ < 0 ? int(AMP_PAN_SRC) : p)) return on && drag_ != NONE && drag_ == Code(c, false) ? drag_ : Code(c, on);      // turned while pressed: how much
    return on && d && hold_ < 0 ? MOVER - d : on && n->section == S_MOD && hold_ < 0 ? int(NONE) : p;
  }
  static bool Sourced(Section s) { return s == S_FX || s == S_EQ || s == S_MOD; }      // every knob has a source, through a free slot
  int DestOf(int p) const {            // the destination that is this knob, or 0
    if (p == OSC_A_TUNE) p = OSC_A_FINE; else if (p == OSC_B_TUNE) p = OSC_B_FINE;
    p = value_.X(p);
    for (int i = 1; p >= 0 && i < kNumDestinations; ++i) if (kDestinations[i].param == p) return i;
    return 0;
  }
  const char* PlaceName(int slot) const { return slot == value_.motion ? "FX1" : "FX2"; }
  std::string DestName(int d) const {
    const int p = kDestinations[d].param, s = FxOf(p); const std::string t = kDestinations[d].name;
    if (p == FX_INTO) return value_[FX_ORDER] > .5f ? "INTO FX1" : "INTO FX2";
    if (p == VFX_MOVE && int(See(VFX_TYPE)) == VFX_MOUTH) return "FILTER 2 VOWEL";
    if (p == VFX_MOVE && int(See(VFX_TYPE)) == VFX_SPECTRAL) return "FILTER 2 FREQ";
    if (p == VFX_AMOUNT && int(See(VFX_TYPE)) == VFX_SPECTRAL) return "FILTER 2 AM";
    if (s < 0) return t;
    if (p == ToFx(s, FX_FREEZE) || p == ToFx(s, FX_SEED)) return std::string(PlaceName(s)) + (p == ToFx(s, FX_FREEZE) ? " FREEZE" : " TRIG");
    if (p == ToFx(s, FX_DRYWET)) return std::string(PlaceName(s)) + " MIX";
    return PlaceName(s) + t.substr(t.rfind(' '));
  }
  // On the SOURCES page the value has the name that its knob has with this effect.
  std::string KnobNameOf(int d) const {
    const int p = kDestinations[d].param, s = FxOf(p);
    if (s < 0 || s != value_.slot || p == ToFx(s, FX_FREEZE) || p == ToFx(s, FX_SEED)) return DestName(d);
    char l[32], v[32]; Describe(ToFx(0, p), l, v); return std::string(PlaceName(s)) + " " + l;
  }
  int SlotOf(int d) const {             // the first slot in use that moves it, or -1
    for (int i = 0; i < kNumSlots; ++i) { const int s = SlotParam(i); if (value_[s] > .5f && int(value_[s + 1]) == d) return i; }
    return -1;
  }
  int FreeSlot() {
    // First those that no other line opens: a new cable should not be moved by what was meant for an old one.
    for (int any = 0; any < 2; ++any) for (int i = 0; i < kNumSlots; ++i) { const int s = SlotParam(i); if ((value_[s] < .5f || value_[s + 1] < .5f) && (any || SlotOf(DestOf(s + 2)) < 0)) return i; }
    Say("ALL 32 LINES USED");
    return -1;
  }
  int Touched() const { return shown_ <= XDEPTH ? 0 : shown_ <= DEPTH ? DEPTH - shown_ : shown_ <= MOVER ? MOVER - shown_ : 0; }
  void Put(int p, float v) { Edit(p, true); Set(p, v); Edit(p, false); }
  // What moves knob d (place in the list of sources), or how much (0..100, 50 = nothing).
  void Mover(int d, int source) {
    int slot = SlotOf(d);
    if (slot < 0 && (!source || (slot = FreeSlot()) < 0)) return;
    const int s = SlotParam(slot);
    if (!source) { Put(s + 2, 0); Put(s, 0); Put(s + 1, 0); return; }
    if (int(value_[s + 1]) != d) { Put(s, 0); Put(s + 2, 0); Put(s + 1, float(d)); }
    Put(s, float(source));
  }
  void Amount(int d, int place) {
    if (SlotOf(d) < 0) Mover(d, SRC_MOD1);
    const int slot = SlotOf(d);
    if (slot >= 0) Put(SlotParam(slot) + 2, (place - 50) / 50.0f);
  }
  // A depth that is not zero, or that another line opens.
  bool Open(int depth) const { return fabsf(value_[depth]) >= .005f || SlotOf(DestOf(depth)) >= 0; }
  // "  < MOD 1, ENV 2": what moves this knob
  void MovedBy(int p, char* text, int size) const {
    int n = 0; char v[32]; std::string t;
    auto Add = [&](int source) { if (n++ < 2) { FormatParam(SLOT1_SRC, float(source), v, 32); t += (t.empty() ? "  < " : ", ") + std::string(v); } };
    for (const Cable& c : kCables) if (c.moves == p && int(value_[c.source]) != SRC_OFF && Open(c.depth)) Add(int(value_[c.source]));
    if (const int d = DestOf(p)) for (int i = 0; i < kNumSlots; ++i) { const int s = SlotParam(i); if (value_[s] > .5f && int(value_[s + 1]) == d && Open(s + 2)) Add(int(value_[s])); }
    if (n > 2) t += " +" + std::to_string(n - 2);
    snprintf(text, size, "%s", t.c_str());
  }
  // Which envelope or modulator feeds the input touched last, or -1.
  int Cabled(int first, int count) const {
    const int p = Feeds();
    const int s = p >= 0 ? int(value_[p]) - first : -1;
    return s >= 0 && s < count ? s : -1;
  }
  static bool IsModel(const char* n) { return (n[0] == 'A' || n[0] == 'B') && !strncmp(n + 1, " model", 6); }
  // The parameter that holds the source of the input touched last, or NONE.
  int Feeds() const {
    if (section_ == S_MATRIX) return RowSource();
    if (!patch_) return NONE;
    if (IsExtra(shown_)) return RefOf(shown_).source;
    if (const Cable* c = Find(shown_)) return c->source;
    const int d = Touched(); return d && SlotOf(d) >= 0 ? SlotParam(SlotOf(d)) : int(NONE);
  }
  int KnobLight(const char* n) const {                     // the light under a knob of EFFECTS or EQ, named after it
    const char* end = strstr(n, " source light");
    if (end) for (const Name& k : kNames) if (!strncmp(k.name, n, end - n) && !k.name[end - n]) { const int p = Edits(k); return p == NONE ? 0 : DestOf(Shift(p)); }
    return 0;
  }
  // "ENV 1 > TIMBRE  +40 %"
  void DescribeCable(const Cable* c, char* text, int size) const {
    char v[32], d[32];
    FormatParam(c->source, value_[c->source], v, 32); FormatParam(c->depth, value_[c->depth], d, 32);
    snprintf(text, size, "%s > %s  %s", v, c->to, d);
  }
  static Section SourceSection(const char* n) {
    static const struct { const char* name; Section s; } k[] = { { "A source", S_OSC_A }, { "mix source", S_MUL }, { "B source", S_OSC_B }, { "filter source", S_FILTER }, { "amp source", S_AMP }, { "fx source", S_FX }, { "eq source", S_EQ }, { "mod source", S_MOD } };
    for (const auto& i : k) if (!strcmp(n, i.name)) return i.s;
    return NUM_SECTIONS;
  }
  // While SOURCE is on, the buttons of the envelopes and modulators answer too.
  bool PickSource(int source) {
    if (section_ == S_MATRIX && picking_ == FROM) { Answered(FROM, source); return true; }
    if (!patch_) return false;
    const int d = Touched();
    if (IsExtra(shown_)) SetExtra(XSOURCE - ExtraOf(shown_), source);
    else if (const Cable* c = Find(shown_)) Pick(c->source, float(source));
    else if (d) Mover(d, source);
    else return false;
    return true;
  }
  // Click: the modulation knobs of the section choose sources. Again: off.
  void SourceButton(Section s) {
    if (patch_ && section_ == s) { patch_ = false; shown_ = NONE; return; }
    section_ = s; page_ = 0; shown_ = NONE; patch_ = true;
    if (Nth(s, 0)) shown_ = Code(Nth(s, 0), true);
  }

  int Param(const Name* n) const { return n ? Shift(Edits(*n)) : NONE; }
  // What a knob of EFFECTS edits with the effect that is chosen, or NONE.
  bool TwoSided(int p) const { return p == FX_PITCH || (p == FX_SIZE_RND && !(int(value_[FX_TYPE]) == FX_GRAINS)); }      // TILT is flat in the middle
  int FxKnob(int k) const { const int program = int(value_[FX_PROGRAM]); return FxKnobParam(k, int(value_[FX_TYPE]), program, int(value_[FX_QUALITY]), Oddcoast() && program >= FX_VELVET && !Misty() && !Silty() && !Nothing() && lush::Shifts(program - FX_VELVET)); }
  int Edits(const Name& n) const { return n.param >= FX_KNOB ? FxKnob(n.param - FX_KNOB) : n.param; }
  int KnobAt(float x, float y) const { for (int i = 0; i < Count(panel::kKnobs); ++i) if (hypotf(x - panel::kKnobs[i].x, y - panel::kKnobs[i].y) < panel::kKnobs[i].radius + 1) return i; return NONE; }
  // A knob that has nothing to do says why.
  bool NoJob(float x, float y) {
    const int i = KnobAt(x, y); const Name* const n = i == NONE ? NULL : knob_[i]; if (!n || Patch(n) != NONE) return false;
    if (n->section == S_FX) { Show(S_FX); if (Nothing()) message_ = "BYPASS. PRESS TYPE"; else { snprintf(slot_text_, sizeof(slot_text_), "NO FUNCTION WITH %s", NumKinds() > 1 ? KindName(fx_place_, ChoiceNow(), KindNow()).c_str() : Chosen2().name); message_ = slot_text_; } shown_ = NONE; return true; }
    if (n->section == S_MOD && patch_) { message_ = "NO SOURCE FOR LFO SHIFT"; shown_ = NONE; return true; }
    return false;
  }
  int KnobParam(int i) const { return HeldKnob(PlainKnob(i)); }
  // SOURCE in EFFECTS, and PAGE: the values without a knob choose their source with the display knobs.
  bool OnPage() const { return patch_ && section_ == S_FX && HasValues(page_ % NumPages()); }
  bool HasValues(int page) const { const char* const t = Pages(S_FX)[page].title; return !strncmp(t, "PARAMETERS", 10) || !strcmp(t, "RANDOMIZE"); }
  int PlainKnob(int i) const {
    const char* n = panel::kKnobs[i].name;
    if (!strncmp(n, "display knob ", 13)) {
      if (menu_) return n[13] == '1' ? M_PLACE : n[13] == '2' ? M_PAGE : M_OPEN;
      if (hold_ >= 0) return HoldKnob(n[13] - '1');
      if (section_ == S_STEPS) return NONE;
      if (section_ == S_MATRIX) return MatrixKnob(n[13] - '1');
      if (VoiceList()) return n[13] == '1' ? int(VROW) : OwnParam(n[13] - '1');
      if (OnPage()) { const int p = PageNow().p[n[13] - '1'], d = p >= 0 ? DestOf(Shift(p)) : 0; return d ? MOVER - d : int(NONE); }
      if (patch_ && Touched()) return n[13] == '2' ? MOVER - Touched() : n[13] == '4' ? DEPTH - Touched() : NONE;
      if (patch_) { const Cable* c = Nth(section_, n[13] - '1'); return c ? Code(c, true) : int(NONE); }
      const int p = PageNow().p[n[13] - '1'];
      return p >= 0 ? Shift(p) : p;
    }
    return Patch(knob_[i]);
  }
  float Norm(int p) const {
    if (Writes(p)) return std::max(0.0f, std::min(1.0f, drag_value_));
    if (p == F_NOTE && hold_ < 0 && !(Pat().step[NoteStep()].bits & T_NOTE)) return -1;
    if (p < NONE) return std::max(0, At(p)) / float(std::max(1, Items(p) - 1));
    return p < 0 ? -1.0f : (value_[p] - kParams[p].min) / (Top(p) - kParams[p].min);
  }
  bool HostTempo() const { return !alone_ && value_[SEQ_CLOCK] < .5f; }
  static bool IsRate(int p) { return p == MOD1_RATE || p == MOD2_RATE || (p >= LFO1_RATE && p < LFO1_RATE + kNumLfos * kModStride && (p - LFO1_RATE) % kModStride == 0); }
  // The modulator or LFO that this knob belongs to: what it is now. 0: a wave, or not one of their knobs.
  int MotionOf(int p) const {
    const int m = p >= MOD1_RATE && p < MOD1_RATE + 2 * kModStride ? (p - MOD1_RATE) / kModStride : p >= LFO1_RATE && p < LFO1_RATE + kNumLfos * kModStride ? 2 + (p - LFO1_RATE) / kModStride : -1;
    return m < 0 ? 0 : int(value_[MOD1_TYPE + m * kMotionStride]);
  }
  // SHAPE, SLOPE and SMOOTHNESS by what they do there.
  static void DescribeMotion(int motion, int knob, float v, char* label, char* value) {
    if (const char* const name = MotionKnob(motion, knob)) snprintf(label, 32, "%s", name);
    if (motion == MOTION_SH && knob == 1) { if (v > .995f) snprintf(value, 32, "LOOP 8"); else snprintf(value, 32, "%.0f %%", 100 * v * v * v); }
    if (motion == MOTION_SH && knob == 3) { const float x = 200 * v - 100; if (fabsf(x) < .5f) snprintf(value, 32, "HOLD"); else snprintf(value, 32, "%s %.0f %%", x < 0 ? "SLEW" : "DROOP", fabsf(x)); }
    if (motion == MOTION_FLURRY && knob == 1) { const int most = 1 + int(11 * v + .5f); snprintf(value, 32, most > 1 ? "1 TO %d" : "1", most); }
    if (motion == MOTION_SPRING && knob == 1) snprintf(value, 32, "%.1f", exp2f(4 * v));
    if (knob == 2 && motion != MOTION_SH && motion != MOTION_SPRING) { const float x = 200 * v - 100; snprintf(value, 32, "%+.0f %%", fabsf(x) < .5f ? 0.0f : x); }
  }
  // The ranges of the matrix leave room for later. Only what exists can be chosen.
  float Top(int p) const { return p == FRAME_TUNING && value_[p] < 1.5f ? TUNING_TAPE : TopOf(p); }      // AS BEFORE is only there where it was
  // Name and value. The envelope controls mean different things in the three types.
  void Describe(int p, char* label, char* value) const {
    if (p < NONE) { DescribeField(p, label, value); return; }
    if (FxOf(p) == 1) {      // of the effect that is not chosen
      const int as = value_.as; value_.slot ^= 1; value_.as = ToFx(0, as); Describe(ToFx(0, p), label, value); value_.slot ^= 1; value_.as = as; return;
    }
    if (p == FX_INTO) { snprintf(label, 32, "%s", value_[FX_ORDER] > .5f ? "INTO FX1" : "INTO FX2");
      if (FxIsEmpty(value_[FX_TYPE], value_[FX_PROGRAM]) || FxIsEmpty(value_[FX2_TYPE], value_[FX2_PROGRAM])) snprintf(value, 32, "N/A"); else FormatParam(p, value_[p], value, 32);
      return;
    }
    snprintf(label, 32, "%s", kParams[p].label);
    if (kParams[p].kind == K_DEST) snprintf(value, 32, "%s", DestName(int(value_[p])).c_str()); else FormatParam(p, value_[p], value, 32);
    // HARMONICS picks the bank of a clean wavetable: its name, or the two that it is between.
    if ((p == OSC_A_HARMONICS || p == OSC_B_HARMONICS) && Clean(p == OSC_B_HARMONICS)) {
      const float at = PlaceOf(value_[p]); const int k = int(at);
      if (at == k) snprintf(value, 32, "%d %.20s", k + 1, NameOfBank(k)); else snprintf(value, 32, "%.12s > %.12s", NameOfBank(k), NameOfBank(k + 1));
    }
    for (int b = 0; b < 2; ++b) if (RadioOn(b)) DescribeRadio(p - b * kOscStride, value_[p], b, label, value);
    for (int b = 0; b < 2; ++b) if (PianoOn(b)) DescribePiano(p - (p >= OSC_A_RADIO ? kRadioStride : kOscStride) * b, value_[p], b, label, value);
    for (int b = 0; b < 2; ++b) if (ShoalOn(b)) DescribeShoal(p - (p >= OSC_A_RADIO ? kRadioStride : kOscStride) * b, value_[p], label, value);
    if (p >= FX_TIME_RND && p <= FX_SHAPE_RND) { static const char* const w[] = { "RND TIME", "RND PITCH", "RND SIZE", "RND SHAPE" }; snprintf(label, 32, "%s", w[p - FX_TIME_RND]); }
    if (p == VFX_TYPE && See(p) < .5f) snprintf(value, 32, "OFF");
    if (p == BODY_STRIKE && int(See(BODY_TYPE)) == BODY_BOWED) snprintf(label, 32, "PRESSURE");
    if (p == BODY_HARD && int(See(BODY_TYPE)) == BODY_BOWED) snprintf(label, 32, "BOW NOISE");
    if (p == BODY_UNEVEN && int(See(BODY_TYPE)) == BODY_BOWED) snprintf(label, 32, "INSTABILITY");
    if (p == VFX_AMOUNT && int(See(VFX_TYPE)) == VFX_MOUTH) snprintf(label, 32, "MIX / GAIN");
    if (p == VFX_AMOUNT && int(See(VFX_TYPE)) == VFX_SPECTRAL) snprintf(label, 32, "SPECTRAL AM");
    if (p == VFX_MOVE && int(See(VFX_TYPE)) == VFX_SPECTRAL) { snprintf(label, 32, "CUTOFF"); if (value_[p] > .9995f) snprintf(value, 32, "BYPASS"); else snprintf(value, 32, "%.0f Hz", SpectralHz(value_[p])); }
    else if (p == VFX_MOVE) { if (int(See(VFX_TYPE)) == VFX_MOUTH) { static const char* const vowels[9] = { "U", "U-O", "O", "O-A", "A", "A-E", "E", "E-I", "I" }; snprintf(label, 32, "VOWEL"); snprintf(value, 32, "%s", vowels[int(lrintf(8 * value_[p]))]); } else { const bool lamp = int(See(VFX_TYPE)) != VFX_CLIMB; const float hz = lamp ? VibeHz(value_[p]) : ClimbHz(value_[p]); snprintf(value, 32, fabsf(hz) < .005f ? "0 Hz" : lamp ? "%.2f Hz" : "%+.2f Hz", hz); } }
    if (p == SEQ_TEMPO && HostTempo()) snprintf(value, 32, "HOST");
    if (Nothing() && FxOf(p) == 0) { snprintf(value, 32, p == FX_TYPE || p == FX_PROGRAM ? "BYPASS" : "N/A"); return; }
    if (Space()) DescribeSpace(p, label, value); else if (Oddcoast()) DescribeRewind(p, label, value); else if (DustySprings()) DescribeSprings(p, label, value); else if (Worn()) DescribeWorn(p, label, value);
    if (const char* const name = FxName(p)) snprintf(label, 32, "%s", name);
    if (IsRate(p)) {
      const int m = p - MOD1_RATE;
      float q[8]; for (int i = 0; i < 8; ++i) q[i] = value_[MOD1_RATE + m + i];
      const float hz = MotionHz(MotionOf(p), q, value_[SEQ_TEMPO]);
      if (q[MOD1_SYNC - MOD1_RATE] > .5f) snprintf(value, 32, "SYNC"); else if (hz < 1 / 120.0f) snprintf(value, 32, "%.1f min", 1 / hz / 60); else if (hz < .1f && MotionOf(p) == MOTION_MOON) snprintf(value, 32, "%.0f s", 1 / hz); else snprintf(value, 32, hz < 1 ? "%.2f Hz" : hz < 10 ? "%.1f Hz" : "%.0f Hz", hz);
    }
    if (p >= MOD1_TYPE && p <= LFO4_FROM && (p - MOD1_TYPE) % kMotionStride && value_[p] < .5f) snprintf(value, 32, int(value_[p - 1]) == MOTION_SPRING ? "IMPULSES" : "NOISE");      // it listens to nothing
    if (const int motion = MotionOf(p)) DescribeMotion(motion, (p < LFO1_RATE ? p - MOD1_RATE : p - LFO1_RATE) % kModStride, value_[p], label, value);
    if (p < ENV1_TYPE || p >= ENV1_TYPE + 3 * kEnvStride) return;
    const int e = (p - ENV1_TYPE) / kEnvStride, at = (p - ENV1_TYPE) % kEnvStride - 1, seg = at / 3;
    if (at < 0 || at >= 18) return;
    const int type = int(value_[ENV1_TYPE + e * kEnvStride]);
    const float v = value_[p];
    if (type == 0 && at % 3 < 2) {
      static const char* const t[6] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "DELAY", "HOLD" };
      static const char* const s[6] = { "ATTACK CURVE", "DECAY CURVE", "-", "RELEASE CURVE", "-", "-" };
      snprintf(label, 32, "%s", (at % 3 ? s : t)[seg]);
      if (at == 6) snprintf(value, 32, "%.0f %%", v * 100);
    } else if (type == 2 && at % 3 == 0) {
      static const char* const t[6] = { "TIME", "SLOPE", "SHAPE", "SMOOTHNESS", "ATTENUATION", "MODE" };
      snprintf(label, 32, "%s", t[seg]);
      if (seg == 5) snprintf(value, 32, "%s", v < .33f ? "GATED" : v < .67f ? "ONE SHOT" : "LOOP");
      else if (seg) snprintf(value, 32, "%.0f %%", v * 100);
    } else if (type == 3 && at % 3 == 0) {
      static const char* const t[6] = { "TIME", "SHAPE", "WARP", "BEND", "VARIATION", "MODE" };
      snprintf(label, 32, "%s", t[seg]);
      if (!seg) { const float s = ShapeSeconds(v); if (s < 1) snprintf(value, 32, "%.0f ms", s * 1000); else snprintf(value, 32, "%.1f s", s); }
      if (seg == 1) { int k; const float m = ShapeAt(v, &k); if (m > 0) snprintf(value, 32, "%s > %s", kShapeNames[k], kShapeNames[k + 1]); else snprintf(value, 32, "%s", kShapeNames[k]); }
      else if (seg == 2 || seg == 3) snprintf(value, 32, "%+.0f %%", v * 200 - 100);
      else if (seg == 4) snprintf(value, 32, "%.0f %%", v * 100);
      else if (seg == 5) { const int hold = ShapeHold(v); snprintf(value, 32, "%s", hold == HOLD_KEY ? "GATED" : hold == HOLD_ONCE ? "ONE SHOT" : "LOOP"); }
    } else if (type == 1 && at % 3 < 2) {
      const int kind = int(value_[p - at % 3 + 2]);
      if (at % 3 == 0 && kind) { snprintf(label, 32, "LEVEL %d", seg + 1); snprintf(value, 32, "%.0f %%", v * 100); }
      if (at % 3 == 1) {
        float q[kEnvStride]; for (int i = 0; i < kEnvStride; ++i) q[i] = value_[ENV1_TYPE + e * kEnvStride + i];
        const SegmentUse use = KnobUse(q, seg);
        static const char* const names[] = { "KNOB", "CURVE", "END LEVEL", "LENGTH", "KNOB", "GLIDE", "SHAPE" };
        snprintf(label, 32, "%s %d", names[use], seg + 1);
        if (use == USE_HELD) snprintf(value, 32, "GATE");
        if (use == USE_LENGTH) {
          const float s = EnvSeconds(v);
          if (s < 1) snprintf(value, 32, "%.0f ms", s * 1000); else snprintf(value, 32, "%.1f s", s);
        }
      }
    }
  }
  // The knobs of EFFECTS in the units of ODD COAST. Space: one of its programs beside REWIND.
  bool Oddcoast() const { return int(value_[FX_TYPE]) == FX_ODDCOAST; }
  bool Nothing() const { return FxIsEmpty(value_[FX_TYPE], value_[FX_PROGRAM]); }      // EMPTY
  bool Space() const { return Oddcoast() && value_[FX_PROGRAM] > .5f && !Nothing(); }
  bool Misty() const { return Oddcoast() && int(value_[FX_PROGRAM]) == FX_MIST; }
  bool Silty() const { return Oddcoast() && int(value_[FX_PROGRAM]) == FX_SILT; }
  // Ten programs and four lights: one light each for the first four, two neighbours and so on for the others.
  // The name of a mode, and the effect whose knobs are not on the panel now: "FX2: SPRING REVERB, AKG BX".
  std::string KindName(int place, int choice, int kind) const {
    const FxChoice& c = FxChoices(place)[choice];
    if (c.extra && kind == KindsOf(c) - 1) return Named(FX_PROGRAM, FX_REWIND);
    return c.programs ? Named(FX_PROGRAM, c.first + kind) : c.type == FX_WORN ? worn::kKindNames[c.first][kind] : c.type == FX_SPRINGS ? springs::kTankNames[kind] : Named(FX_QUALITY, kind);
  }
  std::string OtherFx() const {
    const int place = 1 - fx_place_, type = int(value_[FX2_TYPE]), program = int(value_[FX2_PROGRAM]), quality = int(value_[FX2_QUALITY]), i = ChoiceOf(place, type, program); const FxChoice& c = FxChoices(place)[i];
    return std::string(place == PLACE_MOTION ? "FX1: " : "FX2: ") + c.name + (KindsOf(c) > 1 ? ", " + KindName(place, i, KindOf(c, type, program, quality)) : "");
  }
  // What TYPE chooses from in each of the two places. The kinds of a type are in FX_QUALITY, or they are programs of ODD COAST, one after the other.
  // The last kind of DELAY is the first program of ODD COAST, REWIND: another stored type.
  struct FxChoice { const char* name; int type, first, kinds; bool programs, extra; };
  static const std::vector<FxChoice>& FxChoices(int place) {
    static const std::vector<FxChoice> k[2] = {
      { { "GRANULAR", FX_GRAINS, 0, 4, false, false }, { "DELAY", FX_WORN, worn::ECHOES, 0, false, true }, { "TAPE", FX_WORN, worn::REELS, 0, false, false }, { "VINYL", FX_WORN, worn::ROUGHS, 0, false, false },
        { "LO-FI", FX_WORN, worn::WRECKS, 0, false, false }, { "PITCH BEND", FX_WORN, worn::BENTS, 0, false, false }, { "BYPASS", FX_ODDCOAST, FX_EMPTY, 1, true, false } },
      { { "REVERB", FX_ODDCOAST, FX_VOID, 4, true, false }, { "PITCH REVERB", FX_ODDCOAST, FX_DAWN, 4, true, false }, { "DIFFUSE DELAY", FX_ODDCOAST, FX_SILT, 1, true, false }, { "SPRING REVERB", FX_SPRINGS, 0, 4, false, false }, { "BYPASS", FX_ODDCOAST, FX_EMPTY, 1, true, false } } };
    return k[place];
  }
  static int KindsOf(const FxChoice& c) { return (c.kinds ? c.kinds : worn::Kinds(c.first)) + c.extra; }
  static int KindOf(const FxChoice& c, int type, int program, int quality) {
    const int n = KindsOf(c); if (c.extra && type == FX_ODDCOAST) return n - 1;
    return std::max(0, std::min(n - 1 - c.extra, c.programs ? program - c.first : quality));
  }
  int ChoiceNow() const { return ChoiceOf(fx_place_, int(See(FX_TYPE)), int(See(FX_PROGRAM))); }
  static int ChoiceOf(int place, int type, int g) {
    const std::vector<FxChoice>& k = FxChoices(place);
    if (type == FX_ODDCOAST && g == FX_REWIND) { for (size_t i = 0; i < k.size(); ++i) if (k[i].extra) return int(i); return 0; }
    if (type == FX_WORN) g = g == worn::RECORDS ? int(worn::ROUGHS) : g == worn::JUNKS ? int(worn::WRECKS) : g;      // the old ones light up as what took their place
    for (size_t i = 0; i < k.size(); ++i) if (k[i].type == type && (type == FX_WORN ? g == k[i].first : type != FX_ODDCOAST || (g >= k[i].first && g < k[i].first + k[i].kinds))) return int(i);
    return 0;
  }
  const FxChoice& Chosen2() const { return FxChoices(fx_place_)[ChoiceNow()]; }
  int NumKinds() const { return KindsOf(Chosen2()); }
  int KindNow() const { return KindOf(Chosen2(), int(See(FX_TYPE)), int(See(FX_PROGRAM)), int(See(FX_QUALITY))); }
  void PutKind(int i) {
    const FxChoice& c = Chosen2(); const int last = c.extra ? NumKinds() - 1 : NONE;
    if ((i == last) != (KindNow() == last)) {      // another stored type, which a step cannot hold
      if (hold_ >= 0) { snprintf(slot_text_, sizeof(slot_text_), "NO STEP LOCK: %s", KindName(fx_place_, ChoiceNow(), last).c_str()); message_ = slot_text_; return; }
      if (i == last) PutPair(FX_ODDCOAST, FX_REWIND); else { Put(FX_QUALITY, float(i)); PutPair(float(c.type), float(c.first)); }
      EchoTime(); return;
    }
    if (i == last) return;
    if (c.programs) Pick(FX_PROGRAM, float(c.first + i)); else { Pick(FX_QUALITY, float(i)); EchoTime(); }
  }
  void NextKind() {
    const int n = NumKinds(); int i = (KindNow() + 1) % n;
    if (hold_ >= 0 && Chosen2().extra && i == n - 1) i = 0;
    PutKind(i);
  }
  // Two values that belong together. The one goes first that does not make a room out of what moves, or the other way round, and until both are there nothing else is chosen.
  void PutPair(float type, float program) {
    fx_auto_ = false; fx_kept_ = true;
    if (FxIsRoom(type, value_[FX_PROGRAM]) == (fx_place_ == PLACE_REVERB) && !FxIsEmpty(type, value_[FX_PROGRAM])) { Put(FX_TYPE, type); Put(FX_PROGRAM, program); } else { Put(FX_PROGRAM, program); Put(FX_TYPE, type); }
    fx_kept_ = false; Sync();
  }
  void PickEffect(int i) {
    const FxChoice& from = Chosen2(); if (from.extra || (from.programs && from.kinds > 1)) fx_last_[fx_place_][ChoiceNow()] = KindNow();
    const FxChoice& to = FxChoices(fx_place_)[i]; const int last = fx_last_[fx_place_][i];
    if (to.extra && last == KindsOf(to) - 1) PutPair(FX_ODDCOAST, FX_REWIND);
    else PutPair(float(to.type), to.type == FX_ODDCOAST || to.type == FX_WORN ? float(to.first + (to.programs && to.kinds > 1 ? last : 0)) : 0);
    EchoTime();
  }
  // The pages of knobs are the same in both, so they stay. ROUTING belongs to neither.
  void ShowKnobs() { Show(S_FX); if (hold_ < 0 && !strcmp(PageNow().title, "ROUTING")) page_ = 0; }
  void PickPlace(int place) { fx_auto_ = false; fx_place_ = place; Sync(); ShowKnobs(); shown_ = NONE; lock_to_ = NONE; }
  bool DustySprings() const { return int(value_[FX_TYPE]) == FX_SPRINGS; }
  bool Worn() const { return int(value_[FX_TYPE]) == FX_WORN; }
  int WornGroup() const { return std::min(std::max(int(value_[FX_PROGRAM]), 0), int(worn::kNumGroups) - 1); }
  // What ODD COAST and DELAY had is there again afterwards.
  void NextEffect() { PickEffect((ChoiceNow() + 1) % int(FxChoices(fx_place_).size())); if (hold_ < 0) shown_ = F_EFFECT; }
  // What a knob of EFFECTS really does with the effect that is chosen. The panel has the one name that fits most of them.
  const char* FxName(int p) const {
    if (Nothing()) return NULL;
    enum { BEADS, REWIND, ROOMS, SPRINGS, RECORD, JUNK, BENT, TAPE, LOOP, CLOUDS, REPEATS, SHIFTER, TUNER, CROWD };
    const int group = WornGroup(), kind = std::min(std::max(int(value_[FX_QUALITY]), 0), 3);
    const int k = Worn() ? group == worn::ECHOES ? SHIFTER + std::min(kind, 2) : worn::Turns(group) ? RECORD : group == worn::JUNKS || group == worn::WRECKS ? JUNK : group == worn::BENTS ? BENT : kind == 3 ? LOOP : TAPE : DustySprings() ? SPRINGS : Misty() ? CLOUDS : Silty() ? REPEATS : Space() ? ROOMS : Oddcoast() ? REWIND : BEADS;
    const bool wreck = Worn() && group == worn::WRECKS, old = Worn() && group == worn::JUNKS;
    static const char* const names[14][9] = {
      { "DENSITY", "SIZE", "SHAPE", "TIME", "PITCH", "FEEDBACK", "REVERB", "FREEZE", "TRIG" },
      { "REVERSE MIX", "SEGMENT", "CROSSFADE", "DELAY", "PITCH", "HF DECAY", "DECAY", "FREEZE", "RETRIGGER" },
      { "DIFFUSION", "SIZE", "ER / TAIL", "PRE-DELAY", "PITCH", "HF DECAY", "DECAY", "FREEZE", "CLEAR" },
      { "STRING MIX", "STRING DECAY", "BUZZ", "PRE-DELAY", "INTERVAL", "SHIFT FDBK", "SPRING DECAY", "FREEZE", "IMPULSE" },
      { "DAMAGE", "CLICK LENGTH", "WEAR", "WARP", "PITCH", "TRACKING", "RESONANCE", "LOCK GROOVE", "BRAKE" },
      { "DAMAGE", "FAULT LENGTH", "DRIVE", "WOW/FLUTTER", "PITCH", "NOISE", "CABINET", "BUFFER LOOP", "STUTTER" },
      { "BEND DEPTH", "BEND TIME", "REVERB TIME", "VIBRATO", "PITCH", "DISTORTION", "REVERB", "FREEZE", "PITCH DROP" },
      { "REC LEVEL", "WOW PERIOD", "HF LOSS", "WOW/FLUTTER", "SPEED", "HISS", "REVERB", "LOOP", "BRAKE" },
      { "GEN LOSS", "LOOP LENGTH", "REPEATS", "WOW/FLUTTER", "SPEED", "HISS", "REVERB", "LOOP", "ERASE" },
      { "PHASE NOISE", "BIN SPREAD", "GATE/ATTACK", "PRE-DELAY", "PITCH", "HF DECAY", "DECAY", "FREEZE", "CLEAR" },
      { "DIFFUSION", "DELAY", "DIFFUSE MIX", "PRE-DELAY", "PITCH", "HF DECAY", "DECAY", "FREEZE", "CLEAR" },
      { "DRIVE", "LOW CUT", "HIGH CUT", "DELAY", "FREQ SHIFT", "FEEDBACK", "REVERB", "FREEZE", "SELF-OSC" },
      { "DRIVE", "PEAK FREQ", "PEAK GAIN", "DELAY", "TUNE", "DECAY", "REVERB", "FREEZE", "SELF-OSC" },
      { "DETUNE", "TAPS", "DIFFUSION", "DELAY", "FREQ SHIFT", "FEEDBACK", "REVERB", "FREEZE", "SELF-OSC" } };
    static const char* const errors[] = { "FRAME ERRORS", "BIT ERRORS", "GSM BURSTS", "TUNE OFFSET" }, * const dirt[] = { "BAND LOSS", "SPEAKERPHONE", "BUZZ LEVEL", "STATIC" };
    switch (p) {
      case FX_DENSITY: return names[k][0]; case FX_SIZE: return names[k][1]; case FX_SHAPE: return names[k][2];
      case FX_TIME: return wreck ? errors[kind] : old && kind == 2 ? "SKIP RATE" : names[k][3];
      case FX_PITCH: return Space() && !Misty() && !Silty() && lush::Shifts(int(value_[FX_PROGRAM]) - FX_VELVET) && int(value_[FX_PROGRAM]) >= FX_VELVET ? "SHIFT" : names[k][4];
      case FX_FEEDBACK: return wreck ? dirt[kind] : names[k][5];
      case FX_REVERB: return (Worn() && group == worn::RECORDS && kind >= 2) || (Worn() && group == worn::ROUGHS && kind) ? "HORN" : names[k][6];
      case FX_FREEZE: return names[k][7];
      case FX_SEED: return wreck && kind == 2 ? "CALL" : names[k][8];
    }
    return NULL;
  }
  void DescribeEcho(int p, const float* v, char* label, char* value) const {
    const int n = 32, kind = worn::Kind(v); const bool tuned = kind == worn::ECHO_TUNED, crowd = kind == worn::ECHO_CROWD;
    const auto Percent = [&](float x) { snprintf(value, n, "%.0f %%", 100 * x); };
    const auto Hertz = [&](float x) { if (x < 1000) snprintf(value, n, "%.0f Hz", x); else snprintf(value, n, "%.1f kHz", x / 1000); };
    switch (p) {
      case FX_DENSITY: if (crowd) { const float c = worn::EchoCents(v); snprintf(value, n, c < 100 ? "%.0f cents" : "%.1f st", c < 100 ? c : c / 100); } else Percent(tuned ? worn::EchoBite(v) : logf(worn::EchoDrive(v) / .6f) / logf(7 / .6f)); break;
      case FX_TIME: {
        if (!tuned && !crowd && worn::EchoSynced(v)) { snprintf(value, n, "%s", worn::kBeatNames[worn::EchoBeat(v)]); break; }
        if (HostTempo()) v = Free(v);      // the song's tempo is not known here
        const float s = worn::EchoSeconds(v, value_[SEQ_TEMPO]);
        if (s <= 0) snprintf(value, n, "1 PERIOD"); else snprintf(value, n, s < .01f ? "%.1f ms" : "%.0f ms", 1000 * s); break; }
      case FX_PITCH: case FX_PITCH_RND: {
        if (p == FX_PITCH_RND) { snprintf(label, n, "FINE"); if (tuned) { snprintf(value, n, "%+.0f cents", 100 * v[p]); break; } }
        if (tuned) { const float x = v[FX_PITCH]; snprintf(value, n, fabsf(x) < .05f ? "0 st" : "%+.1f st", x); break; }
        const float hz = worn::EchoHz(v), a = fabsf(hz); if (a < .005f) snprintf(value, n, "0 Hz"); else snprintf(value, n, a < 1 ? "%+.2f Hz" : a < 10 ? "%+.1f Hz" : "%+.0f Hz", hz); break; }
      case FX_FEEDBACK: {
        if (tuned) { const float r = worn::EchoRing(v); if (r < 0) snprintf(value, n, "INFINITE"); else snprintf(value, n, r < 1 ? "%.2f s" : "%.1f s", r); break; }
        Percent(worn::EchoBack(v)); break; }
      case FX_SIZE: if (crowd) snprintf(value, n, "%.0f", worn::EchoHeads(v)); else if (tuned) snprintf(value, n, "x %.1f", worn::EchoPeak(v)); else { snprintf(value, n, "%.0f Hz", worn::EchoLowCut(v)); } break;
      case FX_SHAPE: if (crowd) Percent(worn::EchoMelt(v)); else if (tuned) snprintf(value, n, "%+.1f dB", worn::EchoPeakDb(v)); else Hertz(worn::EchoHighCut(v)); break;
      case FX_REVERB: Percent(worn::EchoRoom(v)); break;
      case FX_TIME_RND: if (tuned) break; snprintf(label, n, "SYNC"); snprintf(value, n, worn::EchoSynced(v) ? "ON" : "OFF"); break;
      case FX_SHAPE_RND: {
        if (tuned) { snprintf(label, n, "HARMONICS"); snprintf(value, n, worn::EchoHollow(v) ? "ODD" : "ALL"); break; }
        if (crowd) { snprintf(label, n, "TAP SLOPE"); const float x = worn::EchoSlope(v); snprintf(value, n, fabsf(x) < .005f ? "0 %%" : "%+.0f %%", 100 * x); break; } snprintf(label, n, "L/R SHIFT"); const float x = worn::EchoSides(v); snprintf(value, n, x < -.95f ? "DUAL" : x > .95f ? "EQUAL" : fabsf(x) < .05f ? "OPPOSITE" : x < 0 ? "DUAL %.0f %%" : "EQUAL %.0f %%", 100 * fabsf(x)); break; }
      default: break;
    }
  }
  static const float* Free(const float* p) { static float v[NUM_PARAMS]; std::copy(p, p + NUM_PARAMS, v); v[FX_TIME_RND] = -1; return v; }
  // SHIFT and CROWD want a delay that one hears, TUNED and the older effects want TIME fully left. Only a TIME that nobody has touched moves.
  void EchoTime() {
    if (hold_ >= 0) return;
    const float echo = .57f, rest = kParams[FX_TIME].def, now = value_[FX_TIME];
    const bool wants = Worn() && WornGroup() == worn::ECHOES && int(value_[FX_QUALITY]) != worn::ECHO_TUNED;
    if (wants && fabsf(now - rest) < .0001f) Put(FX_TIME, echo); else if (!wants && fabsf(now - echo) < .0001f) Put(FX_TIME, rest);
  }
  void DescribeWorn(int p, char* label, char* value) const {
    float v[NUM_PARAMS] = { 0 }; for (int i = FX_DENSITY; i < EQ_ON; ++i) v[i] = value_[i];
    v[FX_TYPE] = FX_WORN; v[FX_PROGRAM] = float(WornGroup());
    if (WornGroup() == worn::ECHOES) DescribeEcho(p, v, label, value);
    const int n = 32, group = WornGroup(), kind = worn::Kind(v); const bool echo = group == worn::ECHOES, turns = worn::Turns(group), disc = group == worn::JUNKS && kind == 2, reels = group == worn::REELS, loop = reels && kind == 3;
    const auto Percent = [&](float x) { snprintf(value, n, "%.0f %%", 100 * x); };
    const auto Times = [&](float x) { snprintf(value, n, "x %.2f", x); };
    switch (p) {
      case FX_TYPE: snprintf(value, n, "%s", worn::kGroupNames[group]); break;
      case FX_PROGRAM: snprintf(label, n, "TYPE"); snprintf(value, n, "%s", worn::kGroupNames[group]); break;
      case FX_QUALITY: snprintf(label, n, "MODE"); snprintf(value, n, "%s", worn::kKindNames[group][kind]); break;
      case FX_SIZE_RND: { const float t = worn::Tone(v); snprintf(label, n, "TILT"); snprintf(value, n, fabsf(t) < .05f ? "0 dB" : "%+.1f dB", t); break; }
      default: break;
    }
    if (!echo) switch (p) {
      case FX_DENSITY: Percent(worn::Amount(v)); break;
      case FX_TIME: Percent(worn::Wobble(v)); break;
      case FX_SIZE: if (turns) Percent(worn::Size(v) / .75f); else if (loop) snprintf(value, n, "%.1f s", worn::LoopSeconds(v)); else Times(worn::Size(v)); break;
      case FX_SHAPE: if (turns) Percent(worn::Shape(v)); else Times(worn::Shape(v)); break;
      case FX_PITCH: { const int s = int(roundf(worn::Semitones(v))); if (reels) snprintf(value, n, "x %.3g", exp2f(s / 12.0f)); else snprintf(value, n, s ? "%+d st" : "0 st", s); break; }
      case FX_FEEDBACK: if (disc) snprintf(value, n, "N/A"); else Percent(worn::Dirt(v)); break;
      case FX_REVERB: Percent(worn::Space(v)); break;
      case FX_TIME_RND: if (!turns) break; snprintf(label, n, "HISS"); if (worn::Noise(v) <= 0) snprintf(value, n, "OFF"); else Times(worn::Noise(v)); break;
      case FX_SHAPE_RND: if ((!turns && !reels) || loop) break; snprintf(label, n, "BRAKE TIME"); snprintf(value, n, "%.1f s", worn::StopSeconds(v)); break;
      case FX_PITCH_RND: if (!turns) break; snprintf(label, n, "FLUTTER"); Times(worn::Shiver(v)); break;
      default: break;
    }
  }
  void DescribeSprings(int p, char* label, char* value) const {
    float v[EQ_ON]; for (int i = FX_DENSITY; i < EQ_ON; ++i) v[i] = value_[i];
    const int n = 32;
    switch (p) {
      case FX_DENSITY: { const float h = springs::Haze(v); snprintf(value, n, "%.0f %%", 100 * h); break; }
      case FX_SIZE: snprintf(value, n, "%.1f s", springs::StringSeconds(v)); break;
      case FX_SHAPE: snprintf(value, n, "%.0f %%", 100 * springs::Buzz(v)); break;
      case FX_TIME: { const float s = springs::PreDelay(v); snprintf(value, n, "%.0f ms", s * 1000); break; }
      case FX_PITCH: { const int s = springs::Interval(v); snprintf(value, n, s ? "%+d st" : "0 st", s); break; }
      case FX_FEEDBACK: { const float s = springs::Shimmer(v); if (s < .005f) snprintf(value, n, "OFF"); else snprintf(value, n, "%.0f %%", 100 * s); break; }
      case FX_REVERB: snprintf(value, n, "x %.2f", springs::Length(v)); break;
      case FX_QUALITY: snprintf(label, n, "MODE"); snprintf(value, n, "%s", springs::kTankNames[std::min(std::max(int(v[p]), 0), springs::kNumTanks - 1)]); break;
      case FX_TIME_RND: snprintf(label, n, "NOISE"); if (v[p] <= 0) snprintf(value, n, "OFF"); else snprintf(value, n, "%.0f %%", 100 * springs::Dust(v)); break;
      case FX_SIZE_RND: { const float t = springs::Tone(v); snprintf(label, n, "TILT"); snprintf(value, n, fabsf(t) < .05f ? "0 dB" : "%+.1f dB", t); break; }
      case FX_SHAPE_RND: snprintf(label, n, "DRIVE"); snprintf(value, n, "x %.2f", springs::Drive(v)); break;
      case FX_PITCH_RND: snprintf(label, n, "DETUNE"); snprintf(value, n, "%.0f cents", springs::DetuneCents(v)); break;
      default: break;
    }
  }
  void DescribeRewind(int p, char* label, char* value) const {
    float v[EQ_ON]; for (int i = FX_DENSITY; i < EQ_ON; ++i) v[i] = value_[i];
    const int n = 32;
    switch (p) {
      case FX_DENSITY: { float back, forward; rewind::Balance(v, &back, &forward); snprintf(value, n, "%.0f %%", 100 * back / (back + forward)); break; }
      case FX_SIZE: { const float a = rewind::PieceSeconds(v, 0), b = rewind::PieceSeconds(v, 1); if (b < .995f) snprintf(value, n, "%.0f + %.0f ms", a * 1000, b * 1000); else snprintf(value, n, "%.2f + %.2f s", a, b); break; }
      case FX_SHAPE: { const float a = 1000 * rewind::EdgeSeconds(v, 0), b = 1000 * rewind::EdgeSeconds(v, 1); if (b - a < .5f) snprintf(value, n, a < 10 ? "%.1f ms" : "%.0f ms", a); else snprintf(value, n, "%.0f + %.0f ms", a, b); break; }
      case FX_TIME: { const float s = rewind::LagSeconds(v); if (s < 1) snprintf(value, n, "%.0f ms", s * 1000); else snprintf(value, n, "%.1f s", s); break; }
      case FX_REVERB: { const float s = rewind::DecaySeconds(v); snprintf(value, n, s < 10 ? "%.1f s" : "%.0f s", s); break; }
      case FX_FEEDBACK: { const float b = 100 * rewind::Bright(v); snprintf(value, n, fabsf(b) < .5f ? "0 %%" : "%+.0f %%", b); break; }
      case FX_PITCH_RND: snprintf(label, n, "DETUNE"); snprintf(value, n, "%.0f cents", rewind::DetuneCents(v)); break;
      default: break;
    }
  }
  void DescribeMist(int p, char* label, char* value) const {
    float v[EQ_ON]; for (int i = FX_DENSITY; i < EQ_ON; ++i) v[i] = value_[i];
    const int n = 32;
    switch (p) {
      case FX_DENSITY: { const float j = mist::Jump(v); snprintf(value, n, "%.0f %%", 100 * (j - .04f) / .96f); break; }
      case FX_SIZE: { const float s = mist::Spread(v); snprintf(value, n, "x %.2f", s); break; }
      case FX_SHAPE: { const float c = mist::Clear(v), s = mist::Swell(v); if (c > .005f) snprintf(value, n, "GATE %.0f %%", 100 * c); else if (s > .005f) snprintf(value, n, "ATTACK %.1f s", s); else snprintf(value, n, "OFF"); break; }
      case FX_TIME: { const float s = mist::PreDelay(v); snprintf(value, n, "%.0f ms", s * 1000); break; }
      case FX_REVERB: { const float s = mist::DecaySeconds(v); snprintf(value, n, s < 10 ? "%.1f s" : "%.0f s", s); break; }
      case FX_FEEDBACK: { const float b = 100 * mist::Bright(v); snprintf(value, n, fabsf(b) < .5f ? "0 %%" : "%+.0f %%", b); break; }
      case FX_SIZE_RND: { const float t = mist::Tone(v); snprintf(label, n, "TILT"); snprintf(value, n, fabsf(t) < .05f ? "0 dB" : "%+.1f dB", t); break; }
      case FX_SHAPE_RND: { const float w = mist::Width(v); snprintf(label, n, "WIDTH"); if (w < .005f) snprintf(value, n, "MONO"); else snprintf(value, n, "%.0f %%", 100 * w); break; }
      default: break;
    }
  }
  void DescribeSilt(int p, char* label, char* value) const {
    float v[EQ_ON]; for (int i = FX_DENSITY; i < EQ_ON; ++i) v[i] = value_[i];
    const int n = 32;
    switch (p) {
      case FX_DENSITY: { const float b = silt::Blur(v); snprintf(value, n, "%.0f %%", 100 * b); break; }
      case FX_SIZE: { const float s = silt::Beat(v); snprintf(value, n, s < .995f ? "%.0f ms" : "%.2f s", s < .995f ? 1000 * s : s); break; }
      case FX_SHAPE: { const float c = silt::Cloud(v); snprintf(value, n, "%.0f %%", 100 * c); break; }
      case FX_TIME: { const float s = silt::PreDelay(v); snprintf(value, n, "%.0f ms", s * 1000); break; }
      case FX_PITCH: snprintf(value, n, "N/A"); break;
      case FX_REVERB: { const float s = silt::DecaySeconds(v); snprintf(value, n, s < 10 ? "%.1f s" : "%.0f s", s); break; }
      case FX_FEEDBACK: { const float b = 100 * silt::Bright(v); snprintf(value, n, fabsf(b) < .5f ? "0 %%" : "%+.0f %%", b); break; }
      case FX_SIZE_RND: { const float t = silt::Tone(v); snprintf(label, n, "TILT"); snprintf(value, n, fabsf(t) < .05f ? "0 dB" : "%+.1f dB", t); break; }
      case FX_SHAPE_RND: { const float w = silt::Width(v); snprintf(label, n, "WIDTH"); if (w < .005f) snprintf(value, n, "MONO"); else snprintf(value, n, "%.0f %%", 100 * w); break; }
      case FX_PITCH_RND: { const float s = silt::Sway(v); snprintf(label, n, "MOD DEPTH"); if (s < .005f) snprintf(value, n, "OFF"); else snprintf(value, n, "x %.2f", s); break; }
      default: break;
    }
  }
  void DescribeSpace(int p, char* label, char* value) const {
    if (Silty()) { DescribeSilt(p, label, value); return; }
    if (Misty()) { DescribeMist(p, label, value); return; }
    float v[EQ_ON]; for (int i = FX_DENSITY; i < EQ_ON; ++i) v[i] = value_[i];
    const int n = 32, program = int(value_[FX_PROGRAM]), hall = program - FX_VELVET, which = std::min(program - FX_VOID, space::kNumSpaces - 1);
    switch (p) {
      case FX_DENSITY: { const float e = space::Echoes(v); snprintf(value, n, "%.0f %%", 100 * e); break; }
      case FX_SIZE: snprintf(value, n, "x %.2f", space::Scale(v)); break;
      case FX_SHAPE: { const float a = space::Near(v); if (fabsf(a) < .005f) snprintf(value, n, "0 %%"); else snprintf(value, n, "%s %.0f %%", a > 0 ? "ER" : "TAIL", 100 * fabsf(a)); break; }
      case FX_TIME: { const float s = space::PreDelay(v); snprintf(value, n, "%.0f ms", s * 1000); break; }
      case FX_PITCH: { const float s = hall >= 0 ? lush::Shift(v, hall) : 0; if (hall < 0 || !lush::Shifts(hall)) snprintf(value, n, "N/A"); else if (fabsf(s) < .005f) snprintf(value, n, "0 st"); else if (hall == lush::WILT) snprintf(value, n, "%+.0f ct", 100 * s); else snprintf(value, n, "%+.0f st", s); break; }
      case FX_REVERB: { const float s = hall >= 0 ? lush::DecaySeconds(v, hall) : space::DecaySeconds(v, which); snprintf(value, n, s < 10 ? "%.1f s" : "%.0f s", s); break; }
      case FX_FEEDBACK: { const float b = space::Bright(v); snprintf(value, n, fabsf(b) < .005f ? "0 %%" : "%+.0f %%", 100 * b); break; }
      case FX_SIZE_RND: { const float t = space::Tone(v); snprintf(label, n, "TILT"); snprintf(value, n, fabsf(t) < .05f ? "0 dB" : "%+.1f dB", t); break; }
      case FX_SHAPE_RND: { const float w = space::Width(v); snprintf(label, n, "WIDTH"); if (w < .005f) snprintf(value, n, "MONO"); else snprintf(value, n, "%.0f %%", 100 * w); break; }
      case FX_PITCH_RND: { const float m = hall >= 0 ? lush::Movement(v, hall) : space::Movement(v, which); snprintf(label, n, "MOD DEPTH"); if (m < .0005f) snprintf(value, n, "OFF"); else snprintf(value, n, "%.2f ms", m); break; }
      default: break;
    }
  }
  // The same for PIANO.
  void DescribePiano(int p, float v, bool b, char* label, char* value) const {
    const int n = 32;
    switch (p) {
      case OSC_A_RADIO: if (IsPiano(v)) { snprintf(label, n, "INSTRUMENT"); snprintf(value, n, "%s", kPianos[PianoKind(b)]); } break;
      case OSC_A_HARMONICS: snprintf(label, n, "WOW/FLUTTER"); snprintf(value, n, "%.0f %%", 100 * v); break;
      case OSC_A_TIMBRE: snprintf(label, n, "TILT"); snprintf(value, n, fabsf(v - .5f) < .005f ? "0 %%" : "%+.0f %%", 200 * v - 100); break;
      case OSC_A_MORPH: if (PianoKind(b) == 3) { snprintf(label, n, "DECAY"); snprintf(value, n, "%.0f %%", 100 * v); break; } snprintf(label, n, "MECHANICS"); snprintf(value, n, "%.0f %%", 100 * v); break;
      default: break;
    }
  }
  // And for SHOAL.
  void DescribeShoal(int p, float v, char* label, char* value) const {
    const int n = 32;
    switch (p) {
      case OSC_A_RADIO: if (IsShoal(v)) snprintf(label, n, "MODEL"); break;
      case OSC_A_HARMONICS: snprintf(label, n, "CHORD"); snprintf(value, n, "%s", kShoalChords[ShoalChord(v)]); break;
      case OSC_A_TIMBRE: { const float hz = ShoalHz(v, 60); snprintf(label, n, "CUTOFF"); if (hz < 1000) snprintf(value, n, "%.0f Hz AT C4", hz); else snprintf(value, n, "%.1f kHz AT C4", std::min(20.0f, hz * .001f)); break; }
      case OSC_A_MORPH: snprintf(label, n, "CONVERGENCE"); snprintf(value, n, "%.0f %%", 100 * v); break;
      case OSC_A_DECAY: snprintf(label, n, "SPECTRAL AM"); snprintf(value, n, "%.0f %%", 100 * v); break;
      case OSC_A_COLOUR: snprintf(label, n, "AM RATE"); snprintf(value, n, "%.0f %%", 100 * v); break;
      default: break;
    }
  }
  // What the knobs of an oscillator do while it has RADIO. p: as for OSC A.
  void DescribeRadio(int p, float v, bool b, char* label, char* value) const {
    const int n = 32;
    switch (p) {
      case OSC_A_TUNE: snprintf(label, n, "SPEED"); break;
      case OSC_A_HARMONICS: { const int i = StationSet::Place(v, StationCount()); const float off = v * StationCount() - i - .5f; const int next = i + (off < 0 ? -1 : 1);
        if (Dial() && fabsf(off) > .3f && next >= 0 && next < StationCount()) { snprintf(label, n, "%s", SceneOf(i, list_.set).name); snprintf(value, n, "%.13s > %.13s", NameOfStation(std::min(i, next)).c_str(), NameOfStation(std::max(i, next)).c_str()); break; }      // on the way
        snprintf(label, n, "%s", Dial() ? SceneOf(i, list_.set).name : "STATION"); const std::string key = Dial() ? KeyOf(i, list_.set) : ""; snprintf(value, n, "%d %.18s%s%s", i + 1, NameOfStation(i).c_str(), key.empty() ? "" : ", ", key.c_str()); break; }
      case OSC_A_TIMBRE: { const int i = StationSet::Place(See(b ? OSC_B_HARMONICS : OSC_A_HARMONICS), StationCount()); const float s = i < int(StationLengths().size()) ? StationLengths()[i] / 48000.0f * v : 0; snprintf(label, n, "START"); snprintf(value, n, "%d:%04.1f", int(s / 60), s - 60 * int(s / 60)); break; }
      case OSC_A_MORPH: { const float off = 200 * v - 100; snprintf(label, n, "TUNING"); if (fabsf(off) <= 10) snprintf(value, n, "%+.0f %%", off); else if (StationCount()) {      // whom it lets in
        const int i = Station(b), side = off < 0 ? -1 : 1, near = (i + side + StationCount()) % StationCount();
        snprintf(value, n, "%.0f %% %.18s", fabsf(off), NameOfStation(near).c_str()); } break; }
      default: break;
    }
  }
  void Set(int p, float v) {
    const ParamInfo& q = kParams[p];
    v = std::max(q.min, std::min(Top(p), v));
    if (IsStepped(q.kind)) v = roundf(v);
    if (p == VOICE_TOTAL) v = .5f * roundf(2 * v);
    if (v == value_[p]) return;
    Write(value_.part, p, v);
    // A new modulation is heard at once.
    if (v > 0) for (int i = 0; i < kNumSlots; ++i) {
      const int s = SlotParam(i);
      if ((p != s && p != s + 1) || value_[s] < .5f || value_[s + 1] < .5f || value_[s + 2] != 0) continue;
      const int to = kDestinations[int(value_[s + 1])].param;
      Write(value_.part, s + 2, to == FX_SEED || to == FX_FREEZE || to == FX2_SEED || to == FX2_FREEZE ? 1.0f : .3f);
    }
    if (p == VOICE_COUNT) ShareVoices();
  }
  // What the panel shows becomes v. Under way between two states that is a matter of both, see TurnBetween.
  void Write(int part, int p, float v) {
    ahead_.clear();
    const int host = value_.Host(p, part), end = value_.End(part, p);
    float here = value_.all[host], there = there_ ? there_->v[host] : 0;
    if (end == Values::HERE) here = v; else if (end == Values::THERE) there = v; else TurnBetween(p, v, value_.x, &here, &there);
    if (here != value_.all[host]) { value_.all[host] = here; setParameterValue(uint32_t(host), ToHost(p, here)); }
    if (there_ && there != there_->v[host]) {
      auto t = std::make_shared<There>(*there_); t->v[host] = there; there_ = t;
      char text[64]; snprintf(text, sizeof(text), "there %d %.9g", host, there); Tell(text); Dirty();
    }
    Sync();
  }
  void Dirty() { SetHost(kTouched, value_.all[kTouched] > .5f ? 0.0f : 1.0f); }       // music programs only look at parameters to see that a song has changed
  // Where the instrument is on the way: where the knob stands, or where something has moved it to.
  void Sync() {
    value_.there = there_.get();
    bool moved = false;
    if (there_) { const int d = DestOf(FRAME); for (int k = 0; k < kNumParts && !moved; ++k) for (int i = 0; i < kNumSlots; ++i) { const int q = SlotParam(i); moved |= value_.all[HostIndex(k, q)] > .5f && int(value_.all[HostIndex(k, q + 1)]) == d; } }
    value_.x = !there_ ? 0 : std::max(0.0f, std::min(1.0f, moved ? frame_now_ : value_.all[HostIndex(0, FRAME)]));
    value_.steps = value_.all[HostIndex(0, FRAME_STEPS)] > .5f;
    if (fx_kept_) return;
    // Which effect the knobs belong to. A song that only has one shows that one, until MOTION or REVERB is pressed.
    const int before = value_.slot; value_.slot = 0;
    const float t[4] = { value_[FX_TYPE], value_[FX_PROGRAM], value_[FX2_TYPE], value_[FX2_PROGRAM] };
    value_.motion = SlotOfPlace(PLACE_MOTION, t[0], t[1], t[2], t[3]);
    const auto None = [&](int place) { const int s = place == PLACE_MOTION ? value_.motion : 1 - value_.motion; return FxIsEmpty(t[2 * s], t[2 * s + 1]); };
    if (fx_auto_ && !seed_down_ && None(fx_place_) && !None(1 - fx_place_)) fx_place_ = 1 - fx_place_;
    value_.slot = fx_place_ == PLACE_MOTION ? value_.motion : 1 - value_.motion;
    if (seed_down_) value_.slot = before;      // POKE is let go where it was pressed
  }
  void Edit(int p, bool on) { editParameter(uint32_t(value_.Host(p)), on); }
  void SetHost(int host, float v) {
    if (value_.all[host] == v) return;
    if (host != SEQ_PLAY) ahead_.clear();
    value_.all[host] = v;
    int part, p; FromHost(host, &part, &p);
    editParameter(uint32_t(host), true); setParameterValue(uint32_t(host), ToHost(p, v)); editParameter(uint32_t(host), false);
    Sync();
  }
  // There are sixteen voices: what this part takes, the part with the most gives.
  void ShareVoices() {
    for (;;) {
      int sum = 0, most = -1;
      for (int k = 0; k < kNumParts; ++k) {
        const int n = int(value_.Of(k, VOICE_COUNT));
        sum += n;
        if (k != value_.part && (most < 0 || n > value_.Of(most, VOICE_COUNT))) most = k;
      }
      if (sum <= kNumVoices) return;
      Write(most, VOICE_COUNT, std::max(0.0f, value_.Of(most, VOICE_COUNT) - float(sum - kNumVoices)));
    }
  }
  // ---- the pattern ----
  int Chosen() const { return std::max(0, std::min(kNumPatterns - 1, int(value_[PATTERN]) - 1)); }
  // The steps that the panel shows: under way, those of the end that is nearer.
  const PartPattern& Pat(int part) const { return value_.Away(part) ? there_->pattern[part] : bank_.Get(Chosen(), part); }
  const PartPattern& Pat() const { return Pat(value_.part); }
  void Store(int i, int k, std::shared_ptr<const PartPattern> p) {
    if (i != Chosen() || !value_.Away(k)) { StoreHere(i, k, p); return; }
    ahead_.clear();
    auto t = std::make_shared<There>(*there_); t->pattern[k] = p ? *p : PartPattern(); there_ = t;
    Tell(("steps " + std::to_string(k) + " " + WritePattern(t->pattern[k])).c_str()); Dirty(); Sync();
  }
  void StoreHere(int i, int k, std::shared_ptr<const PartPattern> p) {
    if (p && p->empty()) p = nullptr;
    if (!p && !bank_.at[i][k]) return;
    ahead_.clear();
    bank_.at[i][k] = p;
    char key[24]; snprintf(key, sizeof(key), "pattern%d-%d", i + 1, k + 1);
    setState(key, p ? WritePattern(*p).c_str() : "");
    Dirty();
  }
  template <class F> void Change(F f) { auto p = std::make_shared<PartPattern>(Pat()); f(*p); Store(Chosen(), value_.part, p); }
  template <class F> void ChangeHeld(F f) { Change([&](PartPattern& p) { for (int step : holds_) f(p, step); }); }

  // A click on a step: off, normal, one-shot and off again, for what is chosen with TRIG. A step that goes off is
  // empty, but clicking on brings back what it had, until another step is clicked or the panel shows something else.
  struct Off { int place = NONE, step = NONE; PatternStep was; std::vector<PatternLock> locks; };
  int Place() const { return (Chosen() * kNumParts + value_.part) * 4 + bar_; }
  void ToggleStep(int step) {
    if (step >= Pat().length) { Say("STEP BEYOND LENGTH"); return; }
    if (off_.step != step || off_.place != Place()) off_.step = NONE;
    int text = help::NORMAL;
    Change([&](PartPattern& p) {
      PatternStep& q = p.step[step];
      auto Empty = [&] { return !q.bits && !p.HasLocks(step) && q.cv[0] == 0 && q.cv[1] == 0; };
      if (off_.step == step && Empty()) { q = off_.was; q.bits = 0; for (const PatternLock& l : off_.locks) p.Put(l); }
      off_.step = NONE;
      const PatternStep was = q;
      const int t = layer_ ? 1 << layer_ : int(T_ALL), once = (t & T_TRIGS) << kOnce;
      if ((q.bits & t) != t || (q.bits & once && (q.bits & once) != once)) q.bits = (unsigned char)((q.bits | t) & ~once);
      else if (!(q.bits & once)) { q.bits |= once; text = help::ONCE; }
      else {
        q.bits &= ~(t | once); text = help::OFF;
        if (layer_ && !Empty()) return;
        off_.place = Place(); off_.step = step; off_.was = was; off_.locks.clear();
        for (int i = 0; i < p.num_locks; ++i) if (p.lock[i].step == step) off_.locks.push_back(p.lock[i]);
        Wipe(p, step, 1);
      }
    });
    Explain(text, step + 1, LayerName());
    step_ = last_step_ = step;
  }
  const char* LayerName() const { static const char* const names[4] = { "ALL", "AMP", "FILTER", "MOD" }; return names[layer_]; }
  // To the engine, see Message in plugin.cc. The number makes every message another one.
  void Tell(const char* what) { setState("panel", (std::to_string(++told_) + " " + what).c_str()); }
  void Arm(int first, int count) { char t[48]; snprintf(t, sizeof(t), "arm %d %d %d %d", Chosen(), value_.part, first, count); Tell(t); }
  // The one-shots of a step that have played: T_AMP and so on.
  int Used(int step) const {
    if (used_[kUsedWords - 1] >> 3 != (value_.part | Chosen() << 3)) return 0;
    return (used_[step / 7] >> 3 * (step % 7) & 7) << 1;
  }
  bool AnyUsed() const { for (int i = 0; i < Pat().length; ++i) if (Pat().step[i].bits >> kOnce & Used(i)) return true; return false; }
  // PLAY/STOP. A start re-arms the one-shots; the music program's own start does not.
  void PlayStop() {
    if (value_[SEQ_PLAY] > .5f) { SetHost(SEQ_PLAY, 0); rec_ = false; if (AnyUsed()) Explain(help::PLAYED); return; }
    Tell("arm"); SetHost(SEQ_PLAY, 1);
    if (value_[SEQ_CLOCK] < .5f && !alone_) message_ = "HOST TEMPO";
  }

  // ---- the help line ----
  void Explain(int text, ...) { va_list a; va_start(a, text); vsnprintf(help_, sizeof(help_), help::kTexts[text], a); va_end(a); }
  const char* Hint() const {
    static char t[64]; const char* s = help_;
    if (!*s) {
      if (hold_ >= 0 && (lock_to_ == CHAIN_RANDOM || lock_to_ == CHAIN_CHANCE) && LockOf(lock_to_)) {       // in plain words
        char often[24], what[24]; const int when = LockOf(lock_to_)->when, percent = int(lrintf(100 * See(CHAIN_CHANCE)));
        FormatParam(SEQ_FILL_WHEN, float(when), often, sizeof(often)); FormatParam(CHAIN_ELSE, See(CHAIN_ELSE), what, sizeof(what));
        if (lock_to_ == CHAIN_CHANCE) { if (when) snprintf(t, sizeof(t), "STEP %d: P = %d %%, ELSE %s (%s)", hold_ + 1, percent, what, often); else snprintf(t, sizeof(t), "STEP %d: %d %% UNCHANGED, %d %% %s", hold_ + 1, percent, 100 - percent, what); }
        else snprintf(t, sizeof(t), when && when < W_ROUND ? "STEP %d: TRANSPOSE MAX %.0f st, P = %s" : when ? "STEP %d: TRANSPOSE MAX %.0f st, LOOP %s" : "STEP %d: TRANSPOSE MAX %.0f st, ALWAYS", hold_ + 1, 24 * See(CHAIN_RANDOM), often);
        return t;
      }
      if (hold_ >= 0) { snprintf(t, sizeof(t), help::kTexts[holds_.size() > 1 ? help::HOLDS : help::HOLD], hold_ + 1); s = t; }
      else if (patch_) s = help::kTexts[help::SOURCE];
      else if (section_ == S_RANDOM && page_ % NumPages() == 0 && See(CHAIN_RANDOM) < .005f) s = help::kTexts[help::RANDOM];
      else if (WavePage()) s = help::kTexts[!Clean(section_ == S_OSC_B) ? help::WAVES_ORIGINAL : Files().empty() ? help::WAVES_EMPTY : help::WAVES];
      else if (StationPage()) {
        StationLengths();
        if (sizes_.missing) { snprintf(t, sizeof(t), help::kTexts[help::STATIONS_GONE], sizes_.missing); return t; }
        s = help::kTexts[sizes_.cut ? help::STATIONS_CUT : list_.Older() ? help::STATIONS_OLDER : list_.files.empty() ? help::STATIONS_BUILT_IN : help::STATIONS];
      }
      else if (OnOsc() && page_ % NumPages() > (Piano() || OnShoal() || Radio())) s = "";
      else if (Piano()) s = help::kTexts[PianoKind(section_ == S_OSC_B) == 3 ? help::PIANO_DRUMS : help::PIANO];
      else if (OnShoal()) s = help::kTexts[page_ % NumPages() == 1 ? help::SHOAL_WATER : help::SHOAL];
      else if (Radio()) s = help::kTexts[value_[section_ == S_OSC_B ? OSC_B_DIAL : OSC_A_DIAL] > .5f ? help::RADIO : help::RADIO_LISTENS];
      else if (OnOsc()) s = help::kTexts[help::MODELS];
      else if (section_ == S_AMP && page_ % NumPages() == 1) { static const int k[] = { help::VACTROL_OLD, help::VACTROL_LIGHT, help::VACTROL_VCA, help::VACTROL_FILTERS, help::VACTROL_LIGHT, help::VACTROL_VCA, help::VACTROL_FILTERS }; s = help::kTexts[int(See(AMP_TYPE)) != 1 ? int(help::VACTROL_OFF) : k[std::min(std::max(int(See(AMP_VACTROL)), 0), 6)]]; }
      else if (section_ == S_FILTER && page_ % NumPages() == 0) { static const int k[] = { help::VFX_NONE, help::VFX_STAIR, help::VFX_THROAT, help::VFX_LAMP, help::VFX_LP }; s = help::kTexts[k[std::min(std::max(int(See(VFX_TYPE)), 0), 4)]]; }
      else if (section_ == S_FILTER && page_ % NumPages() == 2) s = help::kTexts[help::FILTER_MIX];
      else if (section_ == S_BODY) s = help::kTexts[See(BODY_TYPE) < .5f ? help::BODY_OFF : int(See(BODY_TYPE)) == BODY_BOWED ? help::BODY_BOW : page_ % NumPages() == 0 ? help::BODY : help::BODY_HIT];
      else if (section_ == S_FX && DustySprings() && page_ % NumPages() == 0) s = help::kTexts[help::STRINGS];
      else if (section_ == S_SCALE) s = help::kTexts[help::SCALE];
      else if (section_ == S_FILL && page_ % NumPages() == 0 && NoFill()) s = help::kTexts[help::FILL_ZERO];
      else if (section_ == S_FILL && int(value_[SEQ_FILL_LINE]) == DRUM_COIN) s = help::kTexts[help::FILL_COIN];
      else if (section_ == S_DEJA && NothingRandom()) s = help::kTexts[help::DEJA_IDLE];
      else if (section_ == S_SETUP && page_ % NumPages() == 0) s = help::kTexts[help::TWICE];
    }
    return s;
  }
  // How many voices sound now, and the most at once lately, as numbers and as a bar: does this music need them all?
  void Busy(float y) {
    const int all = VoicesOf(value_[VOICE_TOTAL]); char t[48];
    if (Clock() > most_time_ + 10) { most_ = count_; }
    snprintf(t, sizeof(t), "ACTIVE %d   PEAK %d   MAX %d", count_, most_, all);
    Text(panel::kDisplayX + 36.5f, 120.6f + y, t, 2.6f, kText, ALIGN_RIGHT, "600");
    for (int i = 0; i < all; ++i) { beginPath(); rect(panel::kDisplayX + 36.5f - 1.15f * (all - i), 121.4f + y, .85f, 1.3f); fillColor(i < count_ ? kText : i < most_ ? kDim : Shade(.2f)); fill(); }
  }
  // At the bottom: what is good to know now, and which page this is.
  void HelpLine(float y) {
    const char* const s = Hint(); int at = 0, of = 1; char t[32];
    if (hold_ < 0 && !patch_ && section_ != S_STEPS) Stops(&at, &of);
    if (*s) {
      if (of > 1) { snprintf(t, sizeof(t), "%d OF %d", at + 1, of); Text(panel::kDisplayX + 36.5f, 136.1f + y, t, 2.2f, kDim, ALIGN_RIGHT, "600"); Text(panel::kDisplayX - 36.5f, 136.1f + y, s, Fit(s, 2.3f, 64), Shade(.85f), ALIGN_LEFT, "600"); }
      else Text(panel::kDisplayX, 136.1f + y, s, 2.4f, Shade(.85f), ALIGN_CENTER, "600");
    }
    else if (of > 1) { snprintf(t, sizeof(t), "PAGE %d OF %d", at + 1, of); Text(panel::kDisplayX, 136.1f + y, t, 2.3f, kDim, ALIGN_CENTER, "600"); }
  }

  // ---- keys that are played: REC, or a step that is held ----
  // key + 128 x velocity (0 = let go) + 2048 x step + 131072 if the sequencer runs + 262144 x number of the event
  void Keys() {
    std::sort(events_.begin(), events_.end(), [&](int a, int b) { return ((a >> 18) - last_event_ - 1 & 31) < ((b >> 18) - last_event_ - 1 & 31); });
    for (int e : events_) { last_event_ = e >> 18 & 31; PlayedKey(e & 127, e >> 7 & 15, e >> 11 & 63, e >> 17 & 1); }
    if (!events_.empty()) repaint();
    events_.clear();
  }
  void PlayedKey(int key, int velocity, int at, bool runs) {
    const int length = Pat().length;
    at %= length;
    auto Same = [&](const Down& d) { return d.key == key; };
    const auto old = std::find_if(down_.begin(), down_.end(), Same);
    if (!velocity) {
      if (old == down_.end()) return;
      const Down d = *old; down_.erase(old);
      if (!rec_ || hold_ >= 0) return;
      if (runs && d.runs) { const int steps = (at - d.step + length) % length; Change([&](PartPattern& p) { p.step[d.step].length = steps ? float(steps) : .5f; }); }
      else if (!runs && down_.empty()) { step_ = (step_ + 1) % length; bar_ = step_ / 16; }
      return;
    }
    if (old != down_.end()) down_.erase(old);
    const int step = hold_ >= 0 ? hold_ : runs ? at : step_ % length;
    bool chord = false;
    for (const Down& d : down_) chord |= d.step == step;
    down_.push_back({ key, step, runs });
    if (hold_ < 0 && !rec_) return;
    const int note = std::max(-48, std::min(48, key - int(value_[SEQ_ROOT])));
    auto Write = [&](PartPattern& p, int n) {
      PatternStep& q = p.step[n];
      if (!chord || !(q.bits & T_NOTE)) { q.bits = T_ALL; q.note = (signed char)note; for (signed char& c : q.chord) c = 0; if (hold_ < 0) q.velocity = std::min(1.0f, velocity / 15.0f); return; }
      const int away = note - q.note;
      for (signed char& c : q.chord) { if (c == away || !away) return; if (!c) { c = (signed char)std::max(-48, std::min(48, away)); return; } }
    };
    if (hold_ >= 0) ChangeHeld(Write); else Change([&](PartPattern& p) { Write(p, step); });
    message_ = NULL;
  }

  bool Picking() const { return section_ == S_PART && hold_ < 0 && !menu_; }
  // MUTE, and Shift + click on a part in SETUP, which leaves the chosen part as it is.
  void MutePart(int k) {
    const uint32_t host = HostIndex(k, PART_MUTE); editParameter(host, true); Write(k, PART_MUTE, value_.Of(k, PART_MUTE) > .5f ? 0 : 1); editParameter(host, false);
    snprintf(slot_text_, sizeof(slot_text_), "PART %d %s", k + 1, value_.Of(k, PART_MUTE) > .5f ? "MUTED" : "UNMUTED"); message_ = slot_text_;
  }
  void SelectPart(int k) {
    LetGo(); value_.part = k; shown_ = NONE; patch_ = false; picking_ = NONE;
    if (section_ != S_STEPS && section_ != S_MATRIX) { section_ = S_PART; page_ = 0; }
    if (section_ == S_MATRIX) row_ = SLOTS;
    bar_ = std::min(bar_, (Pat().length - 1) / 16); step_ = 0;
    if (value_[VOICE_COUNT] < .5f) { section_ = S_PART; page_ = 0; message_ = "VOICES = 0"; }
  }
  void Step(int p) { Pick(p, See(p) >= Top(p) ? kParams[p].min : See(p) + 1); }

  // ---- steps are held: every knob, slider and button sets only them ----
  int HeldKnob(int p) const {
    if (hold_ >= 0 && IsExtra(p) && p > XSOURCE) { const Ref r = RefOf(p); return r.source < 0 || value_[r.source] < .5f ? p : LOCKV - r.depth; }      // slots 2 and 3 are lines of the matrix
    return hold_ < 0 || p < 0 || !IsLockable(p) ? p : LOCKV - p;
  }
  static int Target(int code) { return code <= LOCKR ? LOCKR - code : LOCKV - code; }
  const PatternLock* LockOf(int q) const { const int i = hold_ < 0 ? -1 : Pat().Find(hold_, value_.X(q)); return i < 0 ? NULL : &Pat().lock[i]; }
  // Does the step have its own value, or its own randomness, for this?
  const PatternLock* FindLock(int code) const { const PatternLock* l = LockOf(Target(code)); return l && (code <= LOCKR ? l->random > 0 : l->value >= 0) ? l : NULL; }
  bool OwnValue(int p) const { return p <= LOCKV ? FindLock(p) != NULL : IsField(p); }
  bool Trigs(int q) const { const PatternLock* l = LockOf(q); return l && l->value > .5f; }
  static float Place(int q, float v) { return xxl::PlaceOf(q, v); }
  // What a control shows now: the value of the step that is held, or the normal one.
  float See(int p) const {
    const PatternLock* l = hold_ >= 0 && IsLockable(p) ? LockOf(p) : NULL;
    return l && l->value >= 0 ? LockedValue(p, l->value) : value_[p];
  }
  // value, random or when below zero: as it was. With neither value nor randomness there is nothing left.
  static bool SetLock(PartPattern& p, int step, int q, float value, float random, int when) {
    const int i = p.Find(step, q);
    PatternLock l = i < 0 ? PatternLock{ short(step), short(q), -1, 0, W_ALWAYS } : p.lock[i];
    if (value >= 0) l.value = value;
    if (random >= 0) l.random = random;
    if (when >= 0) l.when = (unsigned char)when;
    if (l.value < 0 && l.random <= 0) { p.Drop(i); return true; }
    return p.Put(l);
  }
  void PutLock(int q, float value, float random, int when = -1) {
    bool room = true;
    ChangeHeld([&](PartPattern& p, int step) { room &= SetLock(p, step, value_.X(q), value, random, when); });
    if (!room) Say("LOCK LIMIT: 256 PER PATTERN");
  }
  void Unlock(int q) {
    ChangeHeld([&](PartPattern& p, int step) { p.Drop(p.Find(step, value_.X(q))); });
    lock_to_ = NONE; Say("LOCK REMOVED");
  }
  // A button has chosen value v.
  void Pick(int p, float v) {
    const int h = HeldKnob(p);
    Touch(h);
    if (h == p) Put(p, v); else PutLock(p, Place(p, v), -1);
  }
  void TrigHeld(int q) { const bool on = Trigs(q); ChangeHeld([&](PartPattern& p, int step) { if (on) p.Drop(p.Find(step, value_.X(q))); else SetLock(p, step, value_.X(q), 1, 0, -1); }); lock_to_ = on ? int(NONE) : q; shown_ = NONE; }
  void Hold(int step, bool too) {
    CloseList();
    if (step >= Pat().length) { Say("STEP BEYOND LENGTH"); return; }
    if (holds_.count(step)) { holds_.erase(step); if (holds_.empty()) { LetGo(); return; } hold_ = *holds_.begin(); return; }
    if (!too) { holds_.clear(); hold_page_ = 0; lock_to_ = NONE; }
    holds_.insert(step);
    hold_ = step_ = last_step_ = step; shown_ = NONE; message_ = NULL; patch_ = false;
  }
  void LetGo() { if (hold_ < 0) return; hold_ = NONE; holds_.clear(); lock_to_ = NONE; shown_ = NONE; if (section_ != S_STEPS) { section_ = S_STEPS; page_ = 0; } }
  int HoldKnob(int k) const {
    if (lock_to_ == CHAIN_CHANCE) { const int p[4] = { LOCKV - CHAIN_CHANCE, LOCKV - CHAIN_ELSE, F_DROP, F_LWHEN }; return p[k]; }      // and what becomes of it otherwise
    if (lock_to_ != NONE) { const int p[4] = { LOCKV - lock_to_, LOCKR - lock_to_, F_DROP, F_LWHEN }; return p[k]; }
    static const int pages[4][4] = { { F_NOTE, F_VEL, F_LEN, F_WHEN }, { F_CHORD1, F_CHORD2, F_CHORD3, F_MICRO }, { NONE, NONE, NONE, F_DROP }, { F_CV1, F_CV2, F_LEN, F_WHEN } };
    return pages[layer_ == 3 && !hold_page_ ? 3 : hold_page_][k];
  }

  // ---- what belongs to a step, as whole numbers from 0 ----
  static const std::vector<float>& Lengths() {
    static std::vector<float> v;
    if (v.empty()) { for (int i = 1; i <= 20; ++i) v.push_back(.05f * i); for (int i = 3; i <= 16; ++i) v.push_back(.5f * i); for (int i = 9; i <= 64; ++i) v.push_back(float(i)); v.push_back(kTie); }
    return v;
  }
  int NoteStep() const { return hold_ >= 0 ? hold_ : std::max(0, std::min(kMaxSteps - 1, last_step_)); }
  int FieldAt(int p) const {
    const PatternStep& q = Pat().step[NoteStep()];
    switch (p) {
      case F_NOTE: return q.note + 48;
      case F_VEL: return int(lrintf(q.velocity * 100));
      case F_LEN: { const std::vector<float>& v = Lengths(); if (q.length < 0) return int(v.size()) - 1; int i = 0; while (i < int(v.size()) - 2 && v[i] < q.length - .01f) ++i; return i; }
      case F_WHEN: return q.when;
      case F_CHORD1: case F_CHORD2: case F_CHORD3: return q.chord[F_CHORD1 - p] + 48;
      case F_MICRO: return q.micro + 50;
      case F_CV1: case F_CV2: return int(lrintf(q.cv[F_CV1 - p] * 100)) + 100;
      case F_LWHEN: { const PatternLock* l = lock_to_ == NONE ? NULL : LockOf(lock_to_); return l ? l->when : 0; }
      case F_LENGTH: return Pat().length - 1;
      case F_SPEED: return Rate(Pat().rate) / 3;
      case F_FEEL: return Rate(Pat().rate) % 3;
    }
    return 0;
  }
  // The speeds of a pattern, see DivBeats: 1/1 to 1/32, each straight, triplet and dotted. The place in this list.
  static constexpr int kRates[18] = { 0, 11, 10, 1, 13, 12, 2, 3, 14, 4, 5, 15, 7, 8, 6, 9, 17, 16 };
  static int Rate(int rate) { for (int i = 0; i < 18; ++i) if (kRates[i] == rate) return i; return 12; }
  static int FieldItems(int p) {
    switch (p) {
      case F_NOTE: case F_CHORD1: case F_CHORD2: case F_CHORD3: return 97;
      case F_VEL: case F_MICRO: return 101;
      case F_LEN: return int(Lengths().size());
      case F_WHEN: return W_ELSE;                // the others are only for values of a step
      case F_LWHEN: return kNumWhens;
      case F_CV1: case F_CV2: return 201;
      case F_LENGTH: return kMaxSteps;
      case F_SPEED: return 6;
      case F_FEEL: return 3;
    }
    return 1;
  }
  void SetField(int p, int i) {
    if (p == F_LENGTH) { Change([&](PartPattern& q) { q.length = i + 1; }); bar_ = std::min(bar_, i / 16); return; }
    if (p == F_SPEED || p == F_FEEL) { const int now = Rate(Pat().rate), to = p == F_SPEED ? 3 * i + now % 3 : now / 3 * 3 + i; Change([&](PartPattern& q) { q.rate = kRates[to]; }); return; }
    if (p == F_LWHEN) { if (lock_to_ != NONE) PutLock(lock_to_, FindLock(LOCKV - lock_to_) || FindLock(LOCKR - lock_to_) ? -1 : Place(lock_to_, See(lock_to_)), -1, i); return; }
    if (p == F_NOTE && hold_ < 0) {          // the knob NOTE: the step that was touched last
      const int step = NoteStep(); bar_ = step / 16;
      if (Pat().step[step].bits & T_NOTE && step < Pat().length) SetNote(step, i - 48);
      TellNote(step); return;
    }
    if (hold_ < 0 || p == F_DROP) return;
    ChangeHeld([&](PartPattern& all, int step) {
      PatternStep& q = all.step[step];
      switch (p) {
        case F_NOTE: q.note = (signed char)(i - 48); break;
        case F_VEL: q.velocity = std::max(.01f, i * .01f); break;
        case F_LEN: q.length = Lengths()[i]; break;
        case F_WHEN: q.when = (unsigned char)i; break;
        case F_CHORD1: case F_CHORD2: case F_CHORD3: q.chord[F_CHORD1 - p] = (signed char)(i - 48); break;
        case F_MICRO: q.micro = (signed char)(i - 50); break;
        case F_CV1: case F_CV2: q.cv[F_CV1 - p] = (i - 100) * .01f; break;
      }
      if (!q.bits && p != F_CV1 && p != F_CV2) q.bits = T_ALL;        // an empty step begins to play
    });
  }
  void DescribeField(int p, char* label, char* value) const {
    if (p == RFOLDER) { snprintf(label, 32, "FOLDER"); if (list_.files.empty()) snprintf(value, 32, list_.Older() ? "EARLIER SET" : "BUILT-IN"); else if (list_.folder.empty()) snprintf(value, 32, "RADIO"); else snprintf(value, 32, "%.14s", Shown(list_.folder).c_str()); return; }
    if (p == WFILE) { snprintf(label, 32, "BANK %d", BankAt() + 1); snprintf(value, 32, "%s", NameOfBank(BankAt())); return; }
    if (p == JOURNEY) { snprintf(label, 32, "BANK"); snprintf(value, 32, "%s", SceneOf(Station(section_ == S_OSC_B), list_.set).name); return; }
    if (p == WOPEN) { snprintf(label, 32, "FILES"); snprintf(value, 32, "OPEN"); return; }
    if (p == F_MODEL) { snprintf(label, 32, "MODEL"); const int i = At(p); snprintf(value, 32, "%s", i < 24 ? kModelNames[i] : i == 24 ? "WAV PLAYER" : i == 25 ? "PIANO" : "ADDITIVE"); return; }
    if (p == F_ENV) { snprintf(label, 32, "ENVELOPE"); snprintf(value, 32, "%d", env_ + 1); return; }
    if (p == F_MOD) { snprintf(label, 32, mod_ < 2 ? "MODULATOR" : "LFO"); snprintf(value, 32, "%d", mod_ < 2 ? mod_ + 1 : mod_ - 1); return; }
    if (p == F_HELP) { snprintf(label, 32, "HELP"); snprintf(value, 32, help_on_ ? "ON" : "OFF"); return; }
    if (p == F_EFFECT) { snprintf(label, 32, "TYPE"); snprintf(value, 32, "%s", Chosen2().name); return; }
    if (p == F_KIND) { Describe(int(See(FX_TYPE)) == FX_ODDCOAST ? FX_PROGRAM : FX_QUALITY, label, value); snprintf(label, 32, "MODE"); return; }
    if (p == F_OPENS) { Describe(AMP_VACTROL, label, value); return; }
    if (p == F_FILTER2) { Describe(VFX_TYPE, label, value); return; }
    if (p == F_PART) { snprintf(label, 32, "PART"); snprintf(value, 32, "%d", value_.part + 1); return; }
    const int i = FieldAt(p);
    static const char* const names[] = { "NOTE", "VELOCITY", "LENGTH", "WHEN", "CHORD 2", "CHORD 3", "CHORD 4", "MICROTIMING", "CV 1", "CV 2", "WHEN", "REMOVE", "LENGTH", "RATE", "SUBDIVISION" };
    snprintf(label, 32, "%s", p <= F_NOTE && p >= F_FEEL ? names[F_NOTE - p] : ""); value[0] = 0;
    switch (p) {
      case F_NOTE: if (Pat().step[NoteStep()].bits & T_NOTE || hold_ >= 0) FormatParam(SEQ_ROOT, value_[SEQ_ROOT] + i - 48, value, 32); else snprintf(value, 32, "-"); break;
      case F_VEL: snprintf(value, 32, "%d %%", i); break;
      case F_LEN: if (Lengths()[i] < 0) snprintf(value, 32, "TIE"); else snprintf(value, 32, "%.4g", Lengths()[i]); break;
      case F_WHEN: case F_LWHEN: FormatParam(SEQ_FILL_WHEN, float(i), value, 32); break;
      case F_CHORD1: case F_CHORD2: case F_CHORD3: if (i == 48) snprintf(value, 32, "-"); else FormatParam(SEQ_ROOT, value_[SEQ_ROOT] + Pat().step[std::max(0, hold_)].note + i - 48, value, 32); break;
      case F_MICRO: snprintf(value, 32, i == 50 ? "0 %%" : "%+d %%", i - 50); break;
      case F_CV1: case F_CV2: snprintf(value, 32, "%+d %%", i - 100); break;
      case F_DROP: snprintf(value, 32, "PRESS"); break;
      case F_LENGTH: snprintf(value, 32, "%d", i + 1); break;
      case F_SPEED: snprintf(value, 32, "1/%d", 1 << i); break;
      case F_FEEL: snprintf(value, 32, "%s", i == 0 ? "STRAIGHT" : i == 1 ? "TRIPLET" : "DOTTED"); break;
    }
  }

  // ---- COPY, PASTE, CLEAR: the steps that are held, the whole pattern while the list of patterns is shown, otherwise the bar ----
  enum { C_NOTHING, C_STEP, C_BAR, C_PATTERN };
  struct Copied { int kind = C_NOTHING; PatternStep step[16]; std::vector<PatternLock> locks; std::shared_ptr<const PartPattern> all[kNumParts]; };
  int What() const { return hold_ >= 0 ? C_STEP : section_ == S_PATTERN ? C_PATTERN : C_BAR; }
  void Copy() {
    copied_ = Copied(); copied_.kind = What();
    if (copied_.kind == C_PATTERN) { for (int k = 0; k < kNumParts; ++k) copied_.all[k] = Pat(k).empty() ? nullptr : std::make_shared<PartPattern>(Pat(k)); Say("PATTERN COPIED"); return; }
    const int first = copied_.kind == C_STEP ? hold_ : bar_ * 16, count = copied_.kind == C_STEP ? 1 : 16;
    const PartPattern& p = Pat();
    for (int i = 0; i < count; ++i) copied_.step[i] = p.step[first + i];
    for (int i = 0; i < p.num_locks; ++i) if (p.lock[i].step >= first && p.lock[i].step < first + count) { copied_.locks.push_back(p.lock[i]); copied_.locks.back().step -= short(first); }
    Say(count == 1 ? "STEP COPIED" : "BAR COPIED");
  }
  static void Wipe(PartPattern& p, int first, int count) {
    for (int i = first; i < first + count; ++i) p.step[i] = PatternStep();
    for (int i = p.num_locks; i--;) if (p.lock[i].step >= first && p.lock[i].step < first + count) p.Drop(i);
  }
  void Paste() {
    const int kind = copied_.kind, to = What();
    if (!kind) { Say("CLIPBOARD EMPTY"); return; }
    if (kind == C_PATTERN) { for (int k = 0; k < kNumParts; ++k) { Store(Chosen(), k, copied_.all[k]); char t[48]; snprintf(t, sizeof(t), "arm %d %d 0 %d", Chosen(), k, int(kMaxSteps)); Tell(t); } Say("PATTERN PASTED"); return; }
    if (kind != to) { Say(kind == C_STEP ? "CLIPBOARD = STEP: CLICK A STEP NUMBER" : "CLIPBOARD = BAR: SELECT A BAR"); return; }
    bool room = true;
    auto Put = [&](PartPattern& p, int first) {
      Wipe(p, first, kind == C_STEP ? 1 : 16);
      for (int i = 0; i < (kind == C_STEP ? 1 : 16); ++i) p.step[first + i] = copied_.step[i];
      for (PatternLock l : copied_.locks) { l.step += short(first); room &= p.Put(l); }
      p.length = std::max(p.length, kind == C_STEP ? 1 : first + 16);
    };
    if (kind == C_STEP) { ChangeHeld(Put); for (int step : holds_) Arm(step, 1); } else { Change([&](PartPattern& p) { Put(p, bar_ * 16); }); Arm(bar_ * 16, 16); }
    Say(!room ? "PASTED. LOCK LIMIT REACHED" : kind == C_STEP ? "STEP PASTED" : "BAR PASTED");
  }
  void Clear() {
    if (section_ == S_MATRIX && hold_ < 0) { if (!RowEmpty()) ClearRow(); return; }
    if (VoiceList()) { for (int k = 1; k < 4; ++k) Put(OwnParam(k), 0); Say("VOICE TRIM RESET"); return; }
    if (hold_ < 0 && section_ != S_STEPS && section_ != S_PATTERN) { Say("SELECT A BAR FIRST"); return; }      // never what is not on the display
    const int kind = What();
    if (kind == C_PATTERN) { for (int k = 0; k < kNumParts; ++k) Store(Chosen(), k, nullptr); Say("PATTERN CLEARED"); return; }
    if (kind == C_STEP) ChangeHeld([&](PartPattern& p, int step) { Wipe(p, step, 1); }); else Change([&](PartPattern& p) { Wipe(p, bar_ * 16, 16); });
    lock_to_ = NONE;
    Say(kind == C_STEP ? "STEP CLEARED" : "BAR CLEARED");
  }

  // ---- the pattern on the display ----
  static constexpr float kBoxTop = 123.7f, kBoxStep = 5.0f;
  void PickPattern(int i) { const int was = bar_; Put(PATTERN, float(i + 1)); bar_ = std::min(was, (Pat().length - 1) / 16); snprintf(slot_text_, sizeof(slot_text_), "PATTERN %d", i + 1); message_ = slot_text_; note_step_ = NONE; }
  // The eight parts: a number on the display, steps 1 to 8 or display knob 1.
  void PartDisplay(float x0, float x1, float y) {
    char t[64]; Right(t, sizeof(t));
    if (!message_ && (!Fresh() || !strncmp(t, "PART ", 5))) snprintf(t, sizeof(t), "STEP 1-8 = PART, SHIFT = MUTE");
    Head(Title(), t, y, 121.4f, 3.0f, kText, true);
    beginPath(); rect(x0, 122.6f + y, x1 - x0, .2f); fillColor(kLine); fill();
    const float w = (x1 - x0) / kNumParts;
    for (int k = 0; k < kNumParts; ++k) {
      const int voices = int(value_.Of(k, VOICE_COUNT)); const bool mute = value_.Of(k, PART_MUTE) > .5f, here = k == value_.part;
      if (here) Box(x0 + k * w + .3f, 123.5f + y, w - .6f, 9.7f, .6f, kText);
      const Color c = here ? Color(12, 12, 12) : voices ? kText : kLine;
      snprintf(t, sizeof(t), "%d", k + 1); Text(x0 + (k + .5f) * w, 128.6f + y, t, 5, c, ALIGN_CENTER, "600");
      if (mute) { Box(x0 + k * w + 1.0f, 129.9f + y, w - 2.0f, 2.9f, .4f, here ? Color(12, 12, 12) : kText); Text(x0 + (k + .5f) * w, 132.1f + y, "MUTED", 2.0f, here ? kText : Color(12, 12, 12), ALIGN_CENTER, "600"); continue; }
       if (voices) snprintf(t, sizeof(t), voices == 1 ? "1 VOICE" : "%d VOICES", voices); else snprintf(t, sizeof(t), "EMPTY");
      Text(x0 + (k + .5f) * w, 132.1f + y, t, 2.0f, c, ALIGN_CENTER, "600");
    }
    BottomLine(y);
  }
  // A click on a part, on the name of the pattern over the steps, or on a pattern.
  bool ClickList(float x, float y) {
    if (!OnDisplay(x, y) || hold_ >= 0 || patch_ || hello_until_) return false;
    const float a = (x - panel::kDisplayX + 36.5f) / 73, b = y - panel::kDisplayY + 126.25f;
    if (a < 0 || a >= 1) return false;
    if (section_ == S_PART && b > 123 && b < 133.5f) { if (shift_key_) MutePart(int(a * kNumParts)); else SelectPart(int(a * kNumParts)); return true; }
    if (section_ == S_STEPS && b < 122.3f && x > name_x0_ && x < name_x1_) { Show(S_PATTERN); shown_ = NONE; return true; }
    if (section_ == S_PATTERN && b > kBoxTop - 1 && b < kBoxTop + 2 * kBoxStep) { PickPattern(std::min(15, int(a * 8) + 8 * std::min(1, std::max(0, int((b - kBoxTop) / kBoxStep))))); return true; }
    return false;
  }
  void PatternDisplay(float x0, float x1, float y) {
    char left[64], t[32]; const PartPattern& p = Pat();
    if (section_ == S_PATTERN) {
      char right[64]; Right(right, sizeof(right)); if (!message_ && !strncmp(right, "PART ", 5)) snprintf(right, sizeof(right), "CLICK = PART. CLEAR = ALL");
      Head(Title(), right, y, 121.2f, 2.9f, kText, true);
      beginPath(); rect(x0, 122.6f + y, x1 - x0, .2f); fillColor(kLine); fill();
      for (int i = 0; i < kNumPatterns; ++i) {
        const float w = (x1 - x0) / 8, a = x0 + i % 8 * w, b = kBoxTop + i / 8 * kBoxStep + y;
        bool used = false; for (int k = 0; k < kNumParts; ++k) used |= bank_.at[i][k] != nullptr;
        if (i == Chosen()) Box(a + .4f, b, w - .8f, kBoxStep - .8f, .5f, kText);
        snprintf(t, sizeof(t), "%d", i + 1);
        Text(a + .5f * w, b + 3.15f, t, 3.0f, i == Chosen() ? Color(12, 12, 12) : used ? kText : kLine, ALIGN_CENTER, "600");
      }
      BottomLine(y);
      return;
    }
    static const char* const layers[4] = { "", "   AMP", "   FILTER", "   MOD" };
    char middle[24], after[24]; snprintf(left, sizeof(left), "PART %d", value_.part + 1); snprintf(middle, sizeof(middle), "PATTERN %d", Chosen() + 1); snprintf(after, sizeof(after), "BAR %d%s", bar_ + 1, layers[layer_]);
    if (!message_) note_step_ = NONE;
    { // The name of the pattern has a frame: a click opens the list of all sixteen.
      Text(x0, 120.9f + y, left, 2.8f, kText, ALIGN_LEFT, "600"); float at = x0 + Width(left) + 2;
      Text(at, 120.9f + y, middle, 2.8f, kText, ALIGN_LEFT, "600"); const float wide = Width(middle);
      beginPath(); roundedRect(at - .9f, 118.1f + y, wide + 1.8f, 3.5f, .5f); strokeWidth(.2f); strokeColor(kDim); stroke();
      name_x0_ = at - 1; name_x1_ = at + wide + 1;
      if (!message_ || (note_step_ < 0 && strlen(message_) < 18)) Text(at + wide + 2, 120.9f + y, after, 2.8f, kText, ALIGN_LEFT, "600"); }
    if (message_ && note_step_ >= 0) Text(x1, 121.5f + y, message_, strlen(message_) > 16 ? 2.2f : 4.6f, kText, ALIGN_RIGHT, "600");
    else Text(x1, 120.9f + y, message_ ? message_ : rec_ ? position_[value_.part] ? "REC: PLAY" : "REC: STEP INPUT" : layer_ ? "DRAG = NOTE" : "DRAG = NOTE, RIGHT-CLICK = HOLD", message_ && strlen(message_) < 24 ? 2.6f : 2.1f, message_ || rec_ ? kText : kDim, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 122.0f + y, x1 - x0, .2f); fillColor(kLine); fill();
    DrawSteps(x0, x1, kStepsTop + y, 10.7f, p, bar_ * 16, 16, false, NULL, 0);
    if (help_[0]) HelpLine(y);       // in place of the numbers of the steps
    else StepNumbers(x0, x1, 136.1f + y);
  }
  void StepNumbers(float x0, float x1, float y) { char t[8]; for (int i = 0; i < 16; i += 4) { snprintf(t, sizeof(t), "%d", bar_ * 16 + i + 1); Text(x0 + (i + .5f) * (x1 - x0) / 16, y, t, 1.9f, kDim, ALIGN_CENTER, "600"); } }

  // ---- the steps as a picture ----
  static constexpr float kStepsTop = 123.3f;
  // From step `first` on, `span` of them. round: the pattern starts again where it ends; otherwise a line shows the end, and what
  // comes after it is dark. out: what becomes of the notes, bright, in front of the steps as they were set.
  void DrawSteps(float x0, float x1, float top, float h, const PartPattern& p, int first, float span, bool round, const PreviewNote* out, int count, float swing = 0) {
    const int cells = int(ceilf(span));
    auto At = [&](int i) { return round ? (first + i) % p.length : first + i; };
    auto Notes = [&](const PatternStep& q, int* n) { int c = 0; n[c++] = q.note; for (int k : q.chord) if (k) n[c++] = q.note + k; return c; };
    // Whole octaves above and below the middle, so that the picture stays still while notes move.
    float lo = 1e9, hi = -1e9;
    for (int i = 0; i < cells; ++i) { const PatternStep& q = p.step[At(i)]; if (q.bits & T_NOTE) { int n[4]; for (int c = Notes(q, n); c--;) { lo = std::min(lo, float(n[c])); hi = std::max(hi, float(n[c])); } } }
    for (int i = 0; i < count; ++i) { lo = std::min(lo, out[i].pitch); hi = std::max(hi, out[i].pitch); }
    if (lo > hi) lo = hi = 0;
    const float middle = 12 * roundf((lo + hi) / 24); float reach = 6;
    while (middle - lo > reach || hi - middle > reach) reach += 6;
    if (note_drag_ >= 0) { reach = std::max(reach, note_reach_); } note_reach_ = reach;
    const float w = (x1 - x0) / span, row = h / (2 * reach + 1), thick = std::max(.9f, row);
    auto Y = [&](float pitch) { return std::min(top + h - thick, top + (middle + reach - pitch) * row); };
    for (int i = 0; i < cells; ++i) {
      const int step = At(i); const float late = .5f * swing * w, a = x0 + i * w + (i & 1 ? late : 0), z = x0 + (i + 1) * w + (i & 1 ? 0 : late), gap = std::min(.25f, .12f * w);
      const bool now = step == position_[value_.part] - 1;
      beginPath(); rect(a + gap, top, std::min(x1, z) - a - 2 * gap, h); fillColor(Shade(step >= p.length ? .04f : now ? .34f : step == note_drag_ ? .28f : step % 4 ? .1f : .17f)); fill();
    }
    for (int i = 0; i < cells; ++i) {
      const PatternStep& q = p.step[At(i)]; const float a = x0 + i * w;
      if (!q.bits) continue;
      const Color c = Shade(At(i) >= p.length ? .17f : out ? .33f : .45f + .55f * q.velocity);
      int n[4];
      if (q.bits & T_NOTE) for (int k = Notes(q, n); k--;) { beginPath(); rect(a + .3f * std::min(1.0f, w), Y(n[k]), std::max(.5f, std::min(x1, a + std::max(.25f, q.length < 0 ? 1.0f : q.length) * w) - a - .4f * std::min(1.0f, w)), thick); fillColor(c); fill(); }
      else { beginPath(); rect(a + .3f, top + h - 1, std::max(.5f, w - .6f), .7f); fillColor(At(i) >= p.length ? c : kDim); fill(); }
    }
    for (int i = 0; i < count; ++i) {
      const float a = std::max(x0, x0 + out[i].start * w), b = std::min(x1, x0 + (out[i].start + out[i].length) * w);
      if (a >= x1 || b <= x0) continue;
      beginPath(); rect(a + .3f * std::min(1.0f, w), Y(out[i].pitch), std::max(.5f, b - a - .3f * std::min(1.0f, w)), thick); fillColor(Shade(.5f + .5f * out[i].velocity)); fill();
    }
    // The end of the pattern.
    for (int i = 0; i <= cells; ++i) {
      const bool end = round ? i && i < cells && At(i) == 0 : first + i == p.length && (i < cells || section_ == S_LENGTH);
      if (end) { beginPath(); rect(std::min(x1, x0 + i * w + .3f) - .6f, top - .6f, .6f, h + 1.2f); fillColor(kText); fill(); }
    }
  }

  // FILL, DRUM X, DRUM Y, CHANCE, RANDOM, TIMING, DEJA VU, SWING, LENGTH and SPEED: what they do to the steps, while they turn.
  bool SeqSection() const { return (section_ >= S_FILL && section_ <= S_DEJA) || section_ == S_LENGTH || section_ == S_TEMPO; }
  static Section SeqHome(int p) { return p == SEQ_FILL || p == DRUM_X || p == DRUM_Y ? S_FILL : p == CHAIN_CHANCE ? S_CHANCE : p == CHAIN_RANDOM || p == RND_SPREAD || p == RND_BIAS || p == CHAIN_NOTES ? S_RANDOM : p == CHAIN_TIMING ? S_TIMING : p == RND_DEJAVU ? S_DEJA : p == SEQ_SWING || p == F_LENGTH ? S_LENGTH : p == F_SPEED ? S_TEMPO : NUM_SECTIONS; }
  int SeqKnob() const {
    if (SeqHome(turned_) == section_) return turned_;
    return section_ == S_FILL ? int(SEQ_FILL) : section_ == S_CHANCE ? int(CHAIN_CHANCE) : section_ == S_RANDOM ? int(CHAIN_RANDOM) : section_ == S_TIMING ? int(CHAIN_TIMING) : section_ == S_DEJA ? int(RND_DEJAVU) : section_ == S_LENGTH ? int(F_LENGTH) : int(F_SPEED);
  }
  // All four bars, once the end of the pattern is not in the bar on the buttons.
  bool AllBars() const { return section_ == S_LENGTH && SeqKnob() == F_LENGTH && (all_bars_ || (Pat().length - 1) / 16 != bar_); }
  void SeqDisplay(float x0, float x1, float y) {
    const int knob = SeqKnob();
    char right[64] = "", t[64]; const PartPattern& p = Pat();
    const bool chain = section_ >= S_CHANCE && section_ <= S_DEJA;
    Right(right, sizeof(right));
    if (message_ || strncmp(right, "PART ", 5)) {}
    else if (knob >= 0 && SlotOf(DestOf(knob)) >= 0 && DestOf(knob)) { MovedBy(knob, right, sizeof(right)); }
    else if (chain && value_[CHAIN_FOR] < 1.5f) snprintf(right, sizeof(right), "%s", ActsOn());
    else if (knob == F_SPEED) snprintf(right, sizeof(right), "%s", HostTempo() ? "HOST TEMPO" : "1 BAR, 4/4");
    Head(Title(), right, y, 121.4f, 3.0f, kText, true);
    const float top = kStepsTop + y, h = 7.6f, line = 133.3f + y;
    const char* hint = Hint();
    if (knob == F_LENGTH) {
      if (AllBars()) {
        all_bars_ = true;
        DrawSteps(x0, x1, top, h, p, 0, kMaxSteps, false, NULL, 0);
        for (int i = 0; i < 4; ++i) { snprintf(t, sizeof(t), "BAR %d", i + 1); Text(x0 + (i + .5f) * (x1 - x0) / 4, line, t, 2.0f, i * 16 < p.length ? kText : kLine, ALIGN_CENTER, "600"); if (i) { beginPath(); rect(x0 + i * (x1 - x0) / 4 - .1f, top, .2f, h); fillColor(kDim); fill(); } }
      } else { DrawSteps(x0, x1, top, h, p, bar_ * 16, 16, false, NULL, 0); StepNumbers(x0, x1, line); }
      BottomLine(y); return;
    }
    float q[NUM_PARAMS]; for (int i = 0; i < NUM_PARAMS; ++i) q[i] = value_[i];
    PreviewNote notes[128];
    if (knob == F_SPEED) {                 // four quarter notes: the faster, the more steps
      const float span = 4 / DivBeats(p.rate);
      DrawSteps(x0, x1, top, h, p, bar_ * 16, span, true, notes, Preview(q, p, bar_ * 16, span, notes, 128));
      for (int i = 0; i < 4; ++i) { beginPath(); rect(x0 + i * (x1 - x0) / 4, top + h, .25f, 2.4f); fillColor(kDim); fill(); snprintf(t, sizeof(t), "%d", i + 1); Text(x0 + i * (x1 - x0) / 4 + 1.6f, line, t, 2.1f, kDim, ALIGN_CENTER, "600"); }
      BottomLine(y); return;
    }
    // Without notes in this bar, or when the knobs are only for the keyboard: a note on every step, to see what would happen.
    bool any = false; for (int i = bar_ * 16; i < std::min(p.length, bar_ * 16 + 16); ++i) any |= (p.step[i].bits & T_NOTE) != 0;
    PartPattern example; const PartPattern* show = &p; int first = bar_ * 16;
    if (section_ != S_FILL && (!any || (chain && int(value_[CHAIN_FOR]) == 1))) {
      for (int i = 0; i < 16; ++i) { example.step[i].bits = T_ALL; example.step[i].length = .7f; }
      example.rate = p.rate; show = &example; first = 0; q[CHAIN_FOR] = 2;
      if (!hint[0]) hint = "PREVIEW: NOTE ON EVERY STEP";
    }
    bool room = false; for (int i = first; i < std::min(p.length, first + 16); ++i) room |= !p.step[i].bits;
    if (section_ == S_FILL && !room && !hint[0]) hint = "NO EMPTY STEPS: FILL INACTIVE";
    const float span = std::min(16, show->length - first);
    DrawSteps(x0, x1, top, h, *show, first, 16, false, notes, Preview(q, *show, first, span, notes, 128), knob == SEQ_SWING ? q[SEQ_SWING] : 0);
    if (section_ == S_DEJA && q[RND_DEJAVU] > .01f) for (int i = (int(q[CHAIN_LOOP]) - first % int(q[CHAIN_LOOP])) % int(q[CHAIN_LOOP]); i < 16; i += int(q[CHAIN_LOOP])) if (i) for (float a = 0; a < h; a += 1.4f) { beginPath(); rect(x0 + i * (x1 - x0) / 16 - .12f, top + a, .25f, .8f); fillColor(kText); fill(); }
    if (hint[0]) Text(panel::kDisplayX, line, hint, 2.3f, Shade(.85f), ALIGN_CENTER, "600"); else StepNumbers(x0, x1, line);
    BottomLine(y);
  }

  // ---- a step on the display: drag it up or down, and that is its note ----
  int StepAt(float x, float y) const {
    if (hold_ >= 0 || patch_ || !OnDisplay(x, y) || hello_until_ || y < panel::kDisplayY - 4 || !(section_ == S_STEPS || (SeqSection() && section_ != S_TEMPO && y < panel::kDisplayY + 7.2f))) return NONE;
    const float a = (x - panel::kDisplayX + 36.5f) / 73;
    if (a < 0 || a >= 1) return NONE;
    return AllBars() ? int(a * kMaxSteps) : bar_ * 16 + int(a * 16);
  }
  void TellNote(int step) {
    const PatternStep& q = Pat().step[step];
    if (step >= Pat().length) snprintf(slot_text_, sizeof(slot_text_), "STEP BEYOND LENGTH (%d)", Pat().length);
    else if (!(q.bits & T_NOTE)) snprintf(slot_text_, sizeof(slot_text_), "STEP %d: NO NOTE. CLICK BUTTON %d", step + 1, step % 16 + 1);
    else { char v[32]; FormatParam(SEQ_ROOT, value_[SEQ_ROOT] + q.note, v, 32); snprintf(slot_text_, sizeof(slot_text_), "STEP %d   %s", step + 1, v); }
    message_ = slot_text_; note_step_ = last_step_ = step;
  }
  void SetNote(int step, int note) {
    note = std::max(-48, std::min(48, note));
    if (Pat().step[step].note != note) Change([&](PartPattern& p) { p.step[step].note = (signed char)note; });
  }
  bool ClickNote(float x, float y, double at) {
    const int step = StepAt(x, y);
    if (step == NONE) return false;
    const bool all = AllBars();
    Show(S_STEPS); shown_ = NONE; bar_ = step / 16;
    if (all) return true;
    if (press_right_) { Hold(step, shift_key_); return true; }
    TellNote(step);
    if (step < Pat().length && Pat().step[step].bits & T_NOTE) { note_drag_ = step; drag_y_ = at; drag_value_ = Pat().step[step].note; }
    return true;
  }
  bool ScrollNote(float x, float y, float by, bool octave) {
    const int step = StepAt(x, y);
    if (step == NONE || AllBars()) return false;
    Show(S_STEPS); shown_ = NONE;
    if (step < Pat().length && Pat().step[step].bits & T_NOTE) SetNote(step, Pat().step[step].note + (by > 0 ? 1 : -1) * (octave ? 12 : 1));
    TellNote(step);
    return true;
  }

  void DescribeAs(int p, float v, char* label, char* value) const {       // as if the knob stood there
    value_.as = p; value_.as_value = v; Describe(p, label, value); value_.as = NONE;
  }
  // "TIMBRE  62 % +/-20 %  1 OF 2"
  void DescribeLock(const PatternLock& l, char* text, int size) const {
    char unused[32], v[32] = "", w[24] = "", when[36] = "";
    if (l.value >= 0) DescribeAs(value_.X(l.to), LockedValue(l.to, l.value), unused, v);
    if (l.random > 0) snprintf(w, sizeof(w), " +/-%.0f %%", l.random * 100);
    if (l.when) { when[0] = when[1] = ' '; FormatParam(SEQ_FILL_WHEN, l.when, when + 2, 32); }
    snprintf(text, size, "%s  %s%s%s", ShortName(value_.X(l.to)).c_str(), v, w, when);
  }
  std::string ShortName(int q) const {
    if (IsLineDepth(q)) { const Destination& d = kDestinations[int(value_[q - 1])]; return IsLineDepth(d.param) ? "LINE " + std::to_string(SlotOfDepth(q) + 1) + " DEPTH" : DestName(int(value_[q - 1])) + " DEPTH"; }
    if (FxOf(q) >= 0) {
      const bool other = FxOf(q) == 1; const int slot = value_.slot ^ int(other); value_.slot = slot;
      const char* const name = FxName(ToFx(0, q)); value_.slot = slot ^ int(other);
      if (name) return std::string(PlaceName(slot)) + " " + name;
      if (ToFx(0, q) == FX_QUALITY) return std::string(PlaceName(slot)) + " MODE";
      q = ToFx(0, q);
    }
    std::string t = kParams[q].name;
    if (!t.compare(0, 4, "Osc ")) t.erase(0, 4);
    if (!t.compare(0, 7, "Filter ")) t.erase(0, 7);
    if (!t.compare(0, 6, "Notes ")) t.erase(0, 6);
    for (char& c : t) c = char(toupper(c));
    return t;
  }
  void HoldDisplay(float x0, float x1, float y) {
    char left[64], right[80], t[96], l[32], v[32];
    const PartPattern& p = Pat();
    int count = 0; for (int i = 0; i < p.num_locks; ++i) count += p.lock[i].step == hold_;
    const int pages = count ? 3 : 2;
    if (hold_page_ >= pages) hold_page_ = 0;
    if (holds_.size() > 1) snprintf(left, sizeof(left), "PART %d - %d STEPS", value_.part + 1, int(holds_.size()));
    else snprintf(left, sizeof(left), "PART %d - STEP %d", value_.part + 1, hold_ + 1);
    if (lock_to_ != NONE && !(message_ && strlen(message_) > 18)) { const size_t n = strlen(left); snprintf(left + n, sizeof(left) - n, " - %s", ShortName(lock_to_).c_str()); }
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (lock_to_ != NONE) snprintf(right, sizeof(right), "PAGE = BACK");
    else if (hold_page_ == 2) snprintf(right, sizeof(right), "%d LOCK%s   3/3", count, count == 1 ? "" : "S");
    else snprintf(right, sizeof(right), "KNOBS LOCK %s   %d/%d", holds_.size() > 1 ? "THESE STEPS" : "THIS STEP", hold_page_ + 1, pages);
    Box(x0 - 1, 117.7f + y, x1 - x0 + 2, 5.2f, .6f, kText);       // turned around, so that nobody misses that a step is held
    Text(x0, 121.4f + y, left, 3.2f, Color(12, 12, 12), ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, strlen(right) > 20 ? 2.4f : 3.0f, Color(12, 12, 12), ALIGN_RIGHT, "600");
    if (hold_page_ == 2 && lock_to_ == NONE) {           // what this step does differently
      int n = 0;
      for (int i = 0; i < p.num_locks; ++i) if (p.lock[i].step == hold_) { if (n < 6) { DescribeLock(p.lock[i], t, sizeof(t)); HoldLine(n, t, x0, y); } ++n; }
      if (n > 6) { snprintf(t, sizeof(t), "+%d", n - 6); Text(x1, 131.0f + y, t, 2.2f, kDim, ALIGN_RIGHT, "600"); }
      Text(display_x_[3], 136.1f + y, "PRESS = CLEAR LOCKS", 2.1f, kDim, ALIGN_CENTER, "600");
      return;
    }
    for (int k = 0; k < 4; ++k) {
      const int q = HoldKnob(k);
      if (q == NONE) continue;
      if (q <= LOCKR) { const PatternLock* o = FindLock(q); snprintf(l, 32, "RANDOM"); snprintf(v, 32, "+/-%.0f %%", o ? 100 * o->random : 0.0f); }
      else if (q <= LOCKV) { char unused[32]; DescribeAs(Target(q), See(Target(q)), unused, v); snprintf(l, 32, Target(q) == CHAIN_ELSE ? "ELSE" : FindLock(q) ? "VALUE" : "NOT LOCKED"); }
      else Describe(q, l, v);
      Text(display_x_[k], 127.1f + y, l, 2.4f, shown_ == q ? kText : kDim, ALIGN_CENTER, "600");
      Text(display_x_[k], 132.1f + y, v, strlen(v) > 9 ? 2.5f : 3.6f, kText, ALIGN_CENTER, "600");
    }
    HelpLine(y);
  }
  void HoldLine(int i, const char* t, float x0, float y) { Text(x0 + 24.6f * (i % 3), (i < 3 ? 126.6f : 131.0f) + y, t, strlen(t) > 19 ? 2.0f : 2.4f, kText, ALIGN_LEFT, "600"); }

  // REC while the sequencer plays: a knob that is turned writes the steps that go by.
  bool Writes(int p) const { return rec_ && hold_ < 0 && drag_ == p && moved_ && position_[value_.part] > 0 && p >= 0 && IsLockable(p); }

  // ---- the modulation matrix ----
  // One list. First the 32 slots, in use or not. Then the cables of the panel that are in use, then the own values of the steps.
  // row_: 0 to 99 a cable, 100 and up a slot, 300 and up a lock.
  enum { SLOTS = 100, LOCKS = 300 };
  bool IsSlot() const { return row_ >= SLOTS && row_ < LOCKS; }
  int RowSource() const { return row_ >= LOCKS ? int(NONE) : IsSlot() ? SlotParam(row_ - SLOTS) : kCables[row_].source; }
  std::vector<int> Rows() const {
    std::vector<int> r;
    for (int i = 0; i < kNumSlots; ++i) r.push_back(SLOTS + i);
    for (int i = 0; i < Count(kCables); ++i)
      if (i == row_ || (int(value_[kCables[i].source]) != SRC_OFF && Open(kCables[i].depth))) r.push_back(i);
    const PartPattern& p = Pat();
    std::vector<int> locks; for (int i = 0; i < p.num_locks; ++i) locks.push_back(LOCKS + i);
    std::stable_sort(locks.begin(), locks.end(), [&](int a, int b) { return p.lock[a - LOCKS].step < p.lock[b - LOCKS].step; });
    r.insert(r.end(), locks.begin(), locks.end());
    return r;
  }
  // It opens where you want to be: the slot of the knob you touched, or the first empty one.
  void OpenMatrix(Section from) {
    int i = Touched() ? SlotOf(Touched()) : -1;
    for (int k = 0; k < kNumSlots && i < 0; ++k) if (value_[SlotParam(k)] < .5f && value_[SlotParam(k) + 1] < .5f && SlotOf(DestOf(SlotParam(k) + 2)) < 0) i = k;
    row_ = SLOTS + std::max(0, i); picking_ = NONE; on_depth_ = false;
    LetGo();
    from_ = from; section_ = S_MATRIX; page_ = 0; patch_ = false; shown_ = NONE;
  }
  int MatrixKnob(int k) const {
    if (k == 0) return ROW;
    if (row_ >= LOCKS) return k == 2 ? int(FIXED) : k == 1 ? int(F_ROWRANDOM) : int(F_ROWVALUE);
    if (picking_ != NONE && k < 3) return k == 1 ? int(GROUP) : picking_;
    if (IsSlot()) return k == 1 ? int(FROM) : k == 2 ? int(TO) : SlotParam(row_ - SLOTS) + 2;
    const Cable& c = kCables[row_];
    return k == 1 ? c.source : k == 2 ? int(FIXED) : c.depth;
  }

  // ---- the list to pick from, for FROM or TO of the chosen slot: sections on the left, what is in them on the right ----
  enum { LINES = 5 };
  const std::vector<Group>& Groups(int p) const { return p == TO ? DestinationGroups(value_.motion) : SourceGroups(); }
  int GroupOf(int p, int item) const { const std::vector<Group>& g = Groups(p); for (size_t i = 0; i < g.size(); ++i) for (int k : g[i].items) if (k == item) return int(i); return 0; }
  // The sections to choose from. The last ones, with lines that nobody uses, are left out.
  int NumGroups() const {
    if (picking_ != TO) return int(Groups(picking_).size());
    int n = 23;
    for (int i = 8; i < kNumSlots; ++i) if (value_[SlotParam(i)] > .5f || kDestinations[Cell(TO)].param == SlotParam(i) + 2) n = 23 + i / 8;
    return n;
  }
  int CellParam(int p) const { return SlotParam(row_ - SLOTS) + (p == TO); }
  int Cell(int p) const { return IsSlot() ? int(value_[CellParam(p)]) : 0; }
  void OpenList(int p) { if (!IsSlot()) return; picking_ = p; group_ = std::max(1, GroupOf(p, Cell(p))); message_ = NULL; }
  // An item was picked: on to the other side of the cable while that is empty.
  void Answered(int p, int item) {
    Put(CellParam(p), float(item));
    const int other = p == TO ? FROM : TO;
    picking_ = NONE;
    if (item && !Cell(other)) OpenList(other);
  }
  void CloseList() { picking_ = NONE; }
  // While the list is open, touching the panel answers too. Returns false where it means something else.
  bool Answer(float x, float y) {
    if (section_ != S_MATRIX || picking_ == NONE) return false;
    int p = NONE; Section at = NUM_SECTIONS;
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      const panel::Knob& k = panel::kKnobs[i];
      if (hypotf(x - k.x, y - k.y) >= k.radius + 1.0f) continue;
      if (!strncmp(k.name, "display", 7)) return false;
      p = Param(knob_[i]); at = knob_[i] ? knob_[i]->section : NUM_SECTIONS;
    }
    for (int i = 0; i < Count(panel::kSliders); ++i) {
      const panel::Spot& k = panel::kSliders[i];
      if (fabsf(x - k.x) < 3.6f && fabsf(y - k.y) < .5f * panel::kTravel + 3) { p = Param(slider_[i]); at = slider_[i]->section; }
    }
    int cap = NONE;
    for (int i = 0; i < Count(panel::kCaps); ++i) if (OnCap(x, y, panel::kCaps[i].name)) cap = i;
    const panel::Spot* const small = SmallButton(x, y);
    const char* n = cap != NONE ? panel::kCaps[cap].name : small ? small->name : "";
    if (picking_ == TO) {
      if (!strcmp(n, "fx freeze")) p = FX_FREEZE;
      if (!strcmp(n, "fx seed")) p = FX_SEED;
      if (p == NONE) return false;
      // An attenuverter: that of the slot its light is on. Slots 2 and 3 are lines.
      if (const Cable* c = Find(p)) { const int code = Code(c, false); if (IsExtra(code) && (p = RefOf(code).depth) < 0) { Say("SLOT EMPTY"); return true; } if (!IsExtra(code)) p = code; }
      if (IsSlot() && p == SlotParam(row_ - SLOTS) + 2) { Say("INVALID: LINE MODULATES ITSELF"); return true; }
      if (const int d = DestOf(p)) Answered(TO, d); else Say("NOT A DESTINATION");
      return true;
    }
    int from = at == S_ENV ? SRC_ENV1 + env_ : at == S_MOD ? (mod_ < 2 ? SRC_MOD1 + mod_ : SRC_LFO1 + mod_ - 2) : at == S_OSC_A ? SRC_OSC_A : at == S_OSC_B ? SRC_OSC_B : at == S_RANDOM ? SRC_SEQ_RANDOM : SRC_OFF;
    if (!strncmp(n, "step", 4)) from = SRC_STEP_CV1;
    if (from) Answered(FROM, from); else if (p != NONE) Say("NOT A SOURCE"); else return false;
    return true;
  }
  static constexpr float kGroupWidth = 19.5f;
  static float ItemWidth(const Group& g) { return int(g.items.size()) > 2 * LINES ? 18 : 26; }      // two or three columns of them
  int FirstGroup() const { return FirstLine(group_, NumGroups()); }
  void ListDisplay(float x0, float x1, float y) {
    const std::vector<Group>& groups = Groups(picking_);
    const bool to = picking_ == TO;
    char t[64], v[32];
    snprintf(t, sizeof(t), to ? "LINE %d   TO" : "LINE %d   SOURCE", row_ - SLOTS + 1);
    Text(x0 + 1, 120.6f + y, t, 2.6f, kText, ALIGN_LEFT, "600");
    Text(x1 - 1, 120.6f + y, message_ ? message_ : to && group_ >= 22 ? "MODULATES THE DEPTH OF THAT LINE" : to ? "SELECT, OR TOUCH THE DESTINATION" : "SELECT, OR TOUCH THE SOURCE", 2.3f, kDim, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 121.6f + y, x1 - x0, .2f); fillColor(kLine); fill();
    const int count = NumGroups(), top = FirstGroup(), now = Cell(picking_);
    for (int i = top; i < std::min(count, top + LINES); ++i) {
      const float line = kLineTop + y + (i - top) * kLineStep;
      const bool open = i == group_;
      if (open) Box(x0, line, kGroupWidth - 1.2f, kLineStep, .4f, kDim);
      Text(x0 + 1, line + 2.3f, groups[i].name, 2.5f, open ? Color(12, 12, 12) : kText, ALIGN_LEFT, "600");
    }
    if (count > LINES) { beginPath(); rect(x0 + kGroupWidth - .9f, kLineTop + y + LINES * kLineStep * top / count, .4f, LINES * kLineStep * LINES / count); fillColor(kLine); fill(); }
    const Group& g = groups[group_]; const float wide = ItemWidth(g);
    for (int i = 0; i < int(g.items.size()); ++i) {
      const float a = x0 + kGroupWidth + i / LINES * wide, line = kLineTop + y + i % LINES * kLineStep;
      const bool chosen = g.items[i] == now;
      if (to) snprintf(v, sizeof(v), "%s", DestName(g.items[i]).c_str()); else FormatParam(SLOT1_SRC, float(g.items[i]), v, 32);
      const char* s = v; const size_t n = strlen(g.prefix);
      if (n && !strncmp(v, g.prefix, n)) s += n;
      if (!g.items[i]) s = "NONE";
      const int line_depth = to ? kDestinations[g.items[i]].param : 0;
      bool none = false;
      if (to && IsLineDepth(line_depth)) {      // "3  A TIMBRE": what that line does now
        const int n = SlotOfDepth(line_depth), there = int(value_[line_depth - 1]);
        none = !there || value_[line_depth - 2] < .5f || n == row_ - SLOTS;
        snprintf(v, sizeof(v), "%d  %s", n + 1, n == row_ - SLOTS ? "THIS LINE" : !there ? "-" : DestName(there).c_str());
        s = v;
      }
      if (chosen) Box(a, line, wide - .8f, kLineStep, .4f, kText);
      Text(a + 1, line + 2.3f, s, 2.5f, chosen ? Color(12, 12, 12) : none ? kDim : kText, ALIGN_LEFT, "600");
    }
  }

  void ClearRow() {
    const std::vector<int> before = Rows(); const int at = At(ROW);
    picking_ = NONE;
    if (row_ >= LOCKS) { const int i = row_ - LOCKS; Change([&](PartPattern& p) { p.Drop(i); }); Say("LOCK REMOVED"); const std::vector<int> r = Rows(); row_ = r[std::min(at, int(r.size()) - 1)]; return; }
    else if (IsSlot()) { const int s = SlotParam(row_ - SLOTS); Put(s + 2, 0); Put(s, 0); Put(s + 1, 0); Say("LINE CLEARED"); return; }
    else { Put(kCables[row_].depth, 0); Say("DEPTH = 0"); }      // a cable keeps its source
    row_ = before[at + 1 < int(before.size()) ? at + 1 : at - 1];
  }
  static int FirstLine(int at, int count) { return std::max(0, std::min(count - LINES, at - LINES / 2)); }
  static constexpr float kLineStep = 2.95f, kLineTop = 122.3f;
  void MatrixDisplay(float x0, float x1, float y) {
    if (picking_ != NONE) { ListDisplay(x0, x1, y); return; }
    const float column[4] = { x0 + 1, x0 + kFromX, x0 + kToX, x0 + kDepthX };
    char t[64], v[32];
    if (message_) { Text(x0, 120.6f + y, message_, 2.6f, kText, ALIGN_LEFT, "600"); }
    else {
      snprintf(t, sizeof(t), "PART %d", value_.part + 1);
      Text(column[0], 120.6f + y, t, 2.6f, kText, ALIGN_LEFT, "600");
      Text(column[1], 120.6f + y, "SOURCE", 2.6f, kDim, ALIGN_LEFT, "600");
      Text(column[2], 120.6f + y, "TO", 2.6f, kDim, ALIGN_LEFT, "600");
      Text(column[3], 120.6f + y, "DEPTH", 2.6f, kDim, ALIGN_RIGHT, "600");
    }
    beginPath(); rect(x0, 121.6f + y, x1 - x0, .2f); fillColor(kLine); fill();
    const std::vector<int> rows = Rows();
    const int count = int(rows.size()), at = At(ROW), top = FirstLine(at, count);
    for (int i = top; i < std::min(count, top + LINES); ++i) {
      const float line = kLineTop + y + (i - top) * kLineStep, base = line + 2.3f;
      const bool chosen = i == at;
      if (chosen) Box(x0, line, x1 - x0, kLineStep, .4f, kText);
      if (chosen && !RowEmpty()) Text(x1 - 1.6f, base, "X", 2.5f, Color(12, 12, 12), ALIGN_CENTER, "600");      // click: remove
      const int r = rows[i];
      if (r >= LOCKS) {
        const PatternLock& l = Pat().lock[r - LOCKS];
        const Color c = chosen ? Color(12, 12, 12) : kText;
        snprintf(t, sizeof(t), "STEP %d", l.step + 1); Text(column[0], base, t, 2.5f, c, ALIGN_LEFT, "600");
        if (l.random > 0) snprintf(t, sizeof(t), "RANDOM %.0f %%", 100 * l.random); else if (l.when) FormatParam(SEQ_FILL_WHEN, l.when, t, sizeof(t)); else snprintf(t, sizeof(t), "LOCK");
        Text(column[1], base, t, 2.5f, c, ALIGN_LEFT, "600");
        Text(column[2], base, ShortName(value_.X(l.to)).c_str(), 2.5f, c, ALIGN_LEFT, "600");
        if (l.value >= 0) { char unused[32]; DescribeAs(value_.X(l.to), LockedValue(l.to, l.value), unused, v); Text(column[3], base, v, 2.5f, c, ALIGN_RIGHT, "600"); }
        continue;
      }
      const int source = r < 100 ? kCables[r].source : SlotParam(r - 100), depth = r < 100 ? kCables[r].depth : source + 2;
      const bool none = r >= SLOTS && value_[source] < .5f && value_[source + 1] < .5f;
      const Color c = chosen ? Color(12, 12, 12) : none ? kLine : kText;
      if (r < 100) snprintf(t, sizeof(t), "PANEL"); else snprintf(t, sizeof(t), "LINE %d", r - 99);
      Text(column[0], base, t, 2.5f, c, ALIGN_LEFT, "600");
      FormatParam(source, value_[source], v, 32);
      const bool empty = r >= 100 && value_[source] < .5f;
      Text(column[1], base, empty ? "-" : v, 2.5f, c, ALIGN_LEFT, "600");
      if (r < 100) {
        const Section s = kCables[r].section;
        snprintf(t, sizeof(t), "%s%s", s == S_OSC_A ? "A " : s == S_OSC_B ? "B " : s == S_AMP && kCables[r].depth != AMP_PAN_MOD ? "AMP " : "", kCables[r].to);
      }
      else if (value_[source + 1] < .5f) snprintf(t, sizeof(t), "-");
      else if (kParams[source + 1].kind == K_DEST) snprintf(t, sizeof(t), "%s", DestName(int(value_[source + 1])).c_str());
      else FormatParam(source + 1, value_[source + 1], t, sizeof(t));
      Text(column[2], base, t, 2.5f, c, ALIGN_LEFT, "600");
      if (none && !chosen) continue;
      FormatParam(depth, value_[depth], v, 32);
      Text(column[3], base, none ? "-" : v, 2.5f, c, ALIGN_RIGHT, "600");
      // Another line moves this depth: a light in the colour of its source.
      const int by = SlotOf(DestOf(depth));
      if (by >= 0) { beginPath(); circle(x0 + kDepthX - 11.2f, line + .5f * kLineStep, .75f); fillColor(*SourceColour(int(value_[SlotParam(by)]))); fill(); }
    }
    // Where in the list this is.
    beginPath(); rect(x1 + .5f, kLineTop + y + LINES * kLineStep * top / count, .5f, LINES * kLineStep * std::min(1.0f, float(LINES) / count)); fillColor(kLine); fill();
  }
  static constexpr float kFromX = 14, kToX = 34.5f, kDepthX = 69;
  bool RowEmpty() const { return IsSlot() && !Cell(FROM) && !Cell(TO) && fabsf(value_[SlotParam(row_ - SLOTS) + 2]) < .005f; }
  static bool OnDisplay(float x, float y) { return fabsf(x - panel::kDisplayX) <= 37.5f && y > panel::kDisplayY - 9 && y < panel::kDisplayY + 11.5f; }
  static int LineAt(float y) { return int(floorf((y - panel::kDisplayY + 126.25f - kLineTop) / kLineStep)); }
  // A click on the list. SOURCE and TO open their list, DEPTH is dragged, X empties the line. Returns false outside the display.
  bool ClickLine(float x, float y, double at) {
    if (section_ != S_MATRIX || !OnDisplay(x, y)) return false;
    const int line = LineAt(y); const float a = x - panel::kDisplayX + 36.5f;
    if (picking_ != NONE) {
      const std::vector<Group>& groups = Groups(picking_);
      if (line < 0 || line >= LINES) CloseList();
      else if (a < kGroupWidth) { if (FirstGroup() + line < NumGroups()) { group_ = FirstGroup() + line; if (!group_) Answered(picking_, 0); } }
      else { const int i = int((a - kGroupWidth) / ItemWidth(groups[group_])) * LINES + line; if (i < int(groups[group_].items.size())) {
        const int item = groups[group_].items[i];
        if (picking_ == TO && kDestinations[item].param == SlotParam(row_ - SLOTS) + 2) Say("INVALID: LINE MODULATES ITSELF"); else Answered(picking_, item);
      } }
      return true;
    }
    const std::vector<int> rows = Rows();
    const int i = FirstLine(At(ROW), int(rows.size())) + line;
    if (line < 0 || line >= LINES || i >= int(rows.size())) return true;
    const bool again = rows[i] == row_;
    row_ = rows[i]; on_depth_ = false;
    if (a > kDepthX + .8f) { if (again && !RowEmpty()) ClearRow(); }
    else if (a > kDepthX - 12) { on_depth_ = true; StartDrag(MatrixKnob(3), at); }
    else if (a >= kFromX - 1 && IsSlot()) OpenList(a < kToX - 1 ? FROM : TO);
    else if (a >= kFromX - 1 && row_ < SLOTS) { if (a < kToX - 1) StartDrag(kCables[row_].source, at); else Say("DESTINATION FIXED"); }
    return true;
  }
  void StartDrag(int p, double at) { drag_ = p; drag_y_ = at; drag_slider_ = waiting_ = moved_ = false; drag_item_ = item_; drag_value_ = Norm(p); shown_ = p; if (p >= 0) Edit(p, true); }
  // The wheel over the display: the lines, or the depth that was clicked. In the list the sections.
  bool ScrollMatrix(float x, float y, float by) {
    if (section_ != S_MATRIX || !OnDisplay(x, y)) return false;
    const int up = by > 0 ? 1 : -1;
    if (picking_ != NONE) { const int last = NumGroups() - 1, to = group_ - up; group_ = to < 1 ? last : to > last ? 1 : to; return true; }      // round and round: the lines are one step above OSC A
    const float a = x - panel::kDisplayX + 36.5f;
    const int p = MatrixKnob(3);
    if (on_depth_ && a > kDepthX - 12 && LineAt(y) == At(ROW) - FirstLine(At(ROW), Items(ROW))) { Edit(p, true); Turn(p, Norm(p) + by * .025f); Edit(p, false); }
    else Choose(ROW, At(ROW) - up);
    return true;
  }

  // ---- every voice by itself: the last page of SETUP ----
  // One line for each of the sixteen, with what is added to the part's own PAN, TUNE and CUTOFF. The dot: it sounds now.
  bool VoiceList() const { return section_ == S_SETUP && hold_ < 0 && !patch_ && page_ % NumPages() == 2; }
  int OwnParam(int k) const { return VOICE1_PAN + single_ * kOwnStride + k - 1; }
  int PartOf(int voice) const { for (int k = 0, n = 0; k < kNumParts; ++k) if ((n += int(value_.Of(k, VOICE_COUNT))) > voice) return k; return NONE; }
  static constexpr float kOwnX[4] = { 22, 37, 54, 71 };      // the right ends of the columns
  void VoicesDisplay(float x0, float x1, float y) {
    static const char* const heads[4] = { "PART", "PAN", "TUNE", "CUTOFF" };
    char t[64], v[32];
    Text(x0 + 1, 120.6f + y, message_ ? message_ : "VOICE TRIM", message_ ? 2.6f : 2.3f, kText, ALIGN_LEFT, "600");
    if (!message_) for (int k = 0; k < 4; ++k) Text(x0 + kOwnX[k], 120.6f + y, heads[k], 2.6f, k == cell_ ? kText : kDim, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 121.6f + y, x1 - x0, .2f); fillColor(kLine); fill();
    const Color black(12, 12, 12);
    const int top = FirstLine(single_, kNumVoices);
    for (int i = top; i < top + LINES; ++i) {
      const float line = kLineTop + y + (i - top) * kLineStep, base = line + 2.3f;
      const bool chosen = i == single_; const int part = PartOf(i);
      const Color c = chosen ? black : part == NONE ? kLine : kText;
      if (chosen) Box(x0, line, x1 - x0, kLineStep, .4f, kText);
      snprintf(t, sizeof(t), "%d", i + 1); Text(x0 + 1, base, t, 2.5f, c, ALIGN_LEFT, "600");
      if (sounding_ >> i & 1) { beginPath(); circle(x0 + 8, line + .5f * kLineStep, .8f); fillColor(c); fill(); }
      if (part == NONE) snprintf(t, sizeof(t), "-"); else snprintf(t, sizeof(t), "%d", part + 1);
      Text(x0 + kOwnX[0], base, t, 2.5f, c, ALIGN_RIGHT, "600");
      for (int k = 1; k < 4; ++k) {
        const int p = VOICE1_PAN + i * kOwnStride + k - 1; const float now = value_[p];
        const bool here = chosen && k == cell_;
        if (here) Box(x0 + kOwnX[k] - 13.6f, line + .25f, 14.4f, kLineStep - .5f, .3f, black);
        if (fabsf(now) < .005f) snprintf(v, sizeof(v), "-"); else FormatParam(p, now, v, 32);
        Text(x0 + kOwnX[k], base, v, 2.5f, here ? kText : c, ALIGN_RIGHT, "600");
      }
    }
    beginPath(); rect(x1 + .5f, kLineTop + y + LINES * kLineStep * top / kNumVoices, .5f, LINES * kLineStep * LINES / kNumVoices); fillColor(kLine); fill();
  }
  static int OwnColumn(float a) { return a < kOwnX[0] + 1 ? 0 : a < kOwnX[1] + 1 ? 1 : a < kOwnX[2] + 1 ? 2 : 3; }
  // A click chooses a value, a drag turns it. Twice, or the right button: back to nothing.
  bool ClickVoice(float x, float y, double at, uint32_t time) {
    if (!VoiceList() || !OnDisplay(x, y)) return false;
    const int line = LineAt(y), i = FirstLine(single_, kNumVoices) + line, k = OwnColumn(x - panel::kDisplayX + 36.5f);
    if (line < 0 || line >= LINES) return true;
    single_ = i;
    if (!k) return true;
    cell_ = k;
    const int p = OwnParam(k);
    const bool twice = p == last_click_ && time - last_time_ < 400;
    last_click_ = p; last_time_ = time;
    if (twice || press_right_) { Put(p, 0); shown_ = p; } else StartDrag(p, at);
    return true;
  }
  bool ScrollVoices(float x, float y, float by) {
    if (!VoiceList() || !OnDisplay(x, y)) return false;
    const int line = LineAt(y), k = OwnColumn(x - panel::kDisplayX + 36.5f);
    if (k && k == cell_ && FirstLine(single_, kNumVoices) + line == single_) { const int p = OwnParam(k); Edit(p, true); Turn(p, Norm(p) + by * .025f); Edit(p, false); }
    else Choose(VROW, single_ + (by > 0 ? -1 : 1));
    return true;
  }

  // ---- does a control do anything right now? ----
  // A knob above an envelope slider that has no job with this type.
  bool Dead(int p) const {
    if (FxOf(p) == 0 && Nothing()) return true;
    for (int b = 0; b < 2; ++b) if (p >= OSC_A_TUNE + b * kOscStride && p <= OSC_A_MORPH_MOD + b * kOscStride && RadioOn(b) && See(b ? OSC_B_DIAL : OSC_A_DIAL) < .5f) return true;      // it only listens
    if (p < ENV1_TYPE || p >= ENV1_TYPE + 3 * kEnvStride) return false;
    const int first = ENV1_TYPE + (p - ENV1_TYPE) / kEnvStride * kEnvStride, at = p - first - 1;
    if (at < 0 || at >= 18 || at % 3 != 1) return false;
    const int type = int(value_[first]), seg = at / 3;
    if (type != 1) return type >= 2 || seg == 2 || seg > 3;
    float q[kEnvStride]; for (int i = 0; i < kEnvStride; ++i) q[i] = value_[first + i];
    const SegmentUse use = KnobUse(q, seg);
    return use == USE_OFF || use == USE_HELD;
  }
  // Something in the matrix, or an own value of a step, moves this one.
  bool IsMoved(int p, int part) const {
    const int d = DestOf(p);
    for (int i = 0; d && i < kNumSlots; ++i) { const int s = SlotParam(i); if (value_.Of(part, s) > .5f && int(value_.Of(part, s + 1)) == d) return true; }
    const PartPattern& q = Pat(part);
    for (int i = 0; i < q.num_locks; ++i) if (q.lock[i].to == value_.X(p)) return true;
    return false;
  }
  bool IsZero(int p) const { return fabsf(value_[p]) < .005f && !IsMoved(p, value_.part); }
  bool NoFill() const { return IsZero(SEQ_FILL); }
  // Nothing is drawn by chance, so DEJA VU has nothing to repeat.
  bool NothingRandom() const {
    auto Draws = [](int when) { return when >= W_CHANCE && when < W_ROUND; };
    for (int p : { CHAIN_RANDOM, CHAIN_TIMING, CHAIN_VELOCITY, CHAIN_LENGTH, SEQ_FILL }) if (!IsZero(p)) return false;
    if (value_[CHAIN_CHANCE] < .995f || IsMoved(CHAIN_CHANCE, value_.part) || int(value_[ARP_MODE]) == ARP_RANDOM) return false;
    for (int p : { CHAIN_CHANCE_WHEN, CHAIN_RANDOM_WHEN, CHAIN_TIMING_WHEN, SEQ_FILL_WHEN, ARP_WHEN }) if (Draws(int(value_[p]))) return false;
    for (int i = 0; i < kNumSlots; ++i) { const int s = int(value_[SlotParam(i)]); if (s == SRC_SEQ_RANDOM || s == SRC_SEQ_SLIDE) return false; }
    const PartPattern& q = Pat();
    for (int i = 0; i < q.length; ++i) if (Draws(q.step[i].when)) return false;
    for (int i = 0; i < q.num_locks; ++i) if (q.lock[i].random > 0 || Draws(q.lock[i].when)) return false;
    return true;
  }

  // ---- the help mode: a box beside the control that the pointer rests on. The texts are in tips.h ----
  void Hover(float x, float y) {
    if (!help_on_) return;
    const char* n = NULL; float cx = 0, cy = 0, w = 0, h = 0;
    auto Is = [&](const char* name, float a, float b, float c, float d) { n = name; cx = a; cy = b; w = c; h = d; };
    for (const panel::Knob& k : panel::kKnobs) if (hypotf(x - k.x, y - k.y) < k.radius + 1) Is(k.name, k.x, k.y, k.ring + 1, k.ring + 1);
    for (const panel::Spot& k : panel::kSliders) if (fabsf(x - k.x) < 3.6f && fabsf(y - k.y) < .5f * panel::kTravel + 3) Is(k.name, k.x, k.y, 3.6f, .5f * panel::kTravel + 2);
    if (!n) for (const panel::Spot& k : panel::kCaps) if (hypotf(x - k.x, y - k.y) < 5.2f) Is(k.name, k.x, k.y, 5.2f, 5.2f);
    if (!n) if (const panel::Spot* k = SmallButton(x, y)) Is(k->name, k->x, k->y, 3.2f, 3.2f);
    if (OnTable(x, y) || (!n && OnTable(x, y, 7))) { repaint(); return; }
    if (tip_key_ == (n ? n : "")) return;
    const auto Fx = [](const std::string& k) { return k == "fx type" || k == "fx quality"; }; const bool stay = n && tip_open_ && Fx(tip_key_) && Fx(n);      // one table for both
    tip_key_ = n ? n : ""; tip_ = NULL; tip_time_ = Clock();
    if (Fx(tip_key_)) { for (const panel::Spot& b : panel::kButtons) if (!strcmp(b.name, "fx type")) cx = b.x; w = 15; }      // left of both buttons and the name of TYPE: a click on the table is not a press of them
    if (tip_key_ == "trig") { cx += 12; w += 12; }      // its lights stay in sight
    tip_x_ = cx; tip_y_ = cy; tip_w_ = w; tip_h_ = h;
    tip_says_ = tip_key_; tip_title_ = NULL;
    for (const Name& k : kNames) if (k.param >= FX_KNOB && tip_key_ == k.name) {      // the text of what the knob edits with this effect
      const int p = Edits(k); static const struct { int p; const char* name; } was[] = { { FX_DENSITY, "fx density" }, { FX_SIZE, "fx size" }, { FX_SHAPE, "fx shape" }, { FX_TIME, "fx time" }, { FX_PITCH, "fx pitch" }, { FX_FEEDBACK, "fx feedback" }, { FX_REVERB, "fx reverb" }, { FX_DRYWET, "fx dry/wet" }, { FX_SIZE_RND, "fx tilt" } };
      static const char* const print[kNumFxKnobs] = { "AMOUNT", "TIME", "FEEDBACK", "TONE", "PITCH", "MIX" }; tip_title_ = print[k.param - FX_KNOB];      // as on the panel
      tip_says_ = "fx tone"; for (const auto& w : was) if (w.p == p) tip_says_ = w.name;
    }
    if (n) { const std::string key = "|" + ((Oddcoast() || DustySprings() || Worn()) && !tip_says_.compare(0, 3, "fx ") ? (Misty() ? "mist" : Silty() ? "silt" : Space() ? (tip_says_ == "fx pitch" && int(value_[FX_PROGRAM]) > FX_VELVET ? "shifter" : "space") : Oddcoast() ? "oddcoast" : DustySprings() ? "springs" : WornGroup() == worn::RECORDS ? "oldrecord" : WornGroup() == worn::ROUGHS ? "record" : WornGroup() == worn::JUNKS ? "oldjunk" : WornGroup() == worn::WRECKS ? "junk" : WornGroup() == worn::BENTS ? "bent" : WornGroup() == worn::ECHOES ? int(value_[FX_QUALITY]) == worn::ECHO_TUNED ? "tuned" : int(value_[FX_QUALITY]) >= worn::ECHO_CROWD ? "crowd" : "shift" : "tape") + tip_says_.substr(2) : tip_says_) + "|", usual = "|" + tip_says_ + "|";
      for (const tips::Tip& t : tips::kTips) if (strstr(t.keys, key.c_str())) tip_ = &t;
      if (!tip_) for (const tips::Tip& t : tips::kTips) if (strstr(t.keys, usual.c_str())) tip_ = &t; }
    if (tip_open_) { tip_open_ = stay; repaint(); }
  }
  bool NoSend() const {
    for (int k = 0; k < kNumParts; ++k) if (value_.Of(k, VOICE_COUNT) > .5f && (value_.Of(k, AMP_FX) >= .005f || IsMoved(AMP_FX, k))) return false;
    return true;
  }
  // Is this line of the table true now, for the control under the pointer?
  bool Holds(tips::Now when) const {
    const char* const n = tip_key_.c_str();
    const int number = atoi(n + (strcspn(n, "0123456789"))), first = ENV1_TYPE + env_ * kEnvStride, type = int(value_[first]);
    auto Silent = [&](int level, int depth) { return IsZero(level) && IsZero(depth); };
    auto Unplugged = [&](bool empty) {
      for (int i = 0; i < Count(kNames); ++i) if (!strcmp(kNames[i].name, n)) if (const Cable* const c = Find(Param(&kNames[i]))) {
        const int k = int(c - kCables), j = sel_[k]; const Ref r = RefOf(k, j);
        const bool line = j > (c->depth == FILTER_ENV);
        return line == empty && (r.source < 0 || value_[r.source] < .5f);
      }
      return false;
    };
    float q[kEnvStride]; for (int i = 0; i < kEnvStride; ++i) q[i] = value_[first + i];
    const int seg = std::max(0, std::min(5, number - 1)), block = int(q[1 + 3 * seg + 2]);
    auto Use = [&](SegmentUse u) { return type == 1 && KnobUse(q, seg) == u; };
    auto Block = [&](int b) { return type == 1 && KnobUse(q, seg) != USE_OFF && block == b; };
    switch (when) {
      case tips::NO_MORE: return false;
      case tips::ALWAYS: return true;
      case tips::A_SILENT: return Silent(MUL_A, MUL_A_MOD) && Silent(MUL_AB, MUL_AB_MOD);
      case tips::B_SILENT: return Silent(MUL_B, MUL_B_MOD) && Silent(MUL_AB, MUL_AB_MOD);
      case tips::A_CLEAN: return Clean(false);
      case tips::B_CLEAN: return Clean(true);
      case tips::A_RADIO: return RadioOn(false);
      case tips::B_RADIO: return RadioOn(true);
      case tips::A_DRUMS: return PianoOn(false) && PianoKind(false) == 3;
      case tips::B_DRUMS: return PianoOn(true) && PianoKind(true) == 3;
      case tips::A_PIANO: return PianoOn(false);
      case tips::B_PIANO: return PianoOn(true);
      case tips::A_SHOAL: return ShoalOn(false);
      case tips::B_SHOAL: return ShoalOn(true);
      case tips::POST_SILENT: return Silent(MUL_POST, MUL_POST_MOD);
      case tips::NO_SOURCE: return Unplugged(false);
      case tips::EMPTY_SLOT: return Unplugged(true);
      case tips::AMP_0: case tips::AMP_1: case tips::AMP_2: case tips::AMP_3: return int(value_[AMP_TYPE]) == when - tips::AMP_0;
      case tips::LIGHT_BOTH: return int(value_[AMP_TYPE]) == 1 && OpensBoth();
      case tips::LIGHT_FILTERS: return int(value_[AMP_TYPE]) == 1 && (OpensBoth() || int(value_[AMP_VACTROL]) == VACTROL_FILTER || int(value_[AMP_VACTROL]) == CELLS_FILTER);
      case tips::AMP_BY_ENV1: return int(value_[AMP_ENV_SRC]) == SRC_ENV1;
      case tips::DRONES: return value_[AMP_LEVEL] >= .005f;
      case tips::DRY: return IsZero(FX_DRYWET);
      case tips::ADSR: return type == 0;
      case tips::TIDAL: return type == 2;
      case tips::SHAPES: return type == 3;
      case tips::ONLY_SLIDERS: return type >= 2;
      case tips::NOT_STAGES: return type != 1;
      case tips::BLOCK_OFF: return Use(USE_OFF);
      case tips::K_CURVE: return Use(USE_CURVE);
      case tips::K_END: return Use(USE_END);
      case tips::K_LENGTH: return Use(USE_LENGTH);
      case tips::K_HELD: return Use(USE_HELD);
      case tips::K_GLIDE: return Use(USE_GLIDE);
      case tips::K_OTHER: return Use(USE_OTHER);
      case tips::RAMP: return Block(0);
      case tips::STEP: return Block(1);
      case tips::HOLD: return Block(2);
      case tips::PLUGS: return patch_ && (Touched() || Find(shown_) || IsExtra(shown_));
      case tips::SYNCED: return value_[ModBase() + MOD1_SYNC - MOD1_RATE] > .5f;
      case tips::IS_LFO: return mod_ > 1;
      case tips::IS_SH: return MotionNow() == MOTION_SH;
      case tips::IS_ROAM: return MotionNow() == MOTION_ROAM;
      case tips::IS_PENDULUM: return MotionNow() == MOTION_PENDULUM;
      case tips::IS_FLURRY: return MotionNow() == MOTION_FLURRY;
      case tips::IS_SPRING: return MotionNow() == MOTION_SPRING;
      case tips::IS_MOON: return MotionNow() == MOTION_MOON;
      case tips::NO_SEND: return NoSend();
      case tips::NO_GRAINS: return fabsf(value_[FX_DENSITY] - .5f) < .03f && !IsMoved(FX_DENSITY, 0);
      case tips::IS_ODDCOAST: return Oddcoast() && !Space();
      case tips::IS_SPACE: return Space();
      case tips::IS_SPRINGS: return DustySprings();
      case tips::IS_RECORD: return Worn() && worn::Turns(WornGroup());
      case tips::IS_JUNK: return Worn() && (WornGroup() == worn::JUNKS || WornGroup() == worn::WRECKS);
      case tips::IS_TAPE: return Worn() && WornGroup() == worn::REELS;
      case tips::IS_ECHO: return Worn() && WornGroup() == worn::ECHOES;
      case tips::IS_BENT: return Worn() && WornGroup() == worn::BENTS;
      case tips::IS_DELAY: return value_[FX_SIZE] > .98f;
      case tips::SOURCE_ON: return patch_ && section_ == SourceSection(n);
      case tips::EQ_OFF: return !voice_eq_ && value_[EQ_ON] < .5f;
      case tips::EQ_MASTER: return !voice_eq_;
      case tips::EQ_VOICE: return voice_eq_;
      case tips::FILL_ZERO: return NoFill();
      case tips::COIN: return int(value_[SEQ_FILL_LINE]) == DRUM_COIN;
      case tips::ONLY_STEPS: return int(value_[CHAIN_FOR]) == 0;
      case tips::ONLY_KEYS: return int(value_[CHAIN_FOR]) == 1;
      case tips::NOTHING_RANDOM: return NothingRandom();
      case tips::RANDOM_ZERO: return IsZero(CHAIN_RANDOM);
      case tips::HOST_TEMPO: return HostTempo();
      case tips::NO_VOICES: return value_[VOICE_COUNT] < .5f;
      case tips::BAR_BEYOND: return (number - 1) * 16 >= Pat().length;
      case tips::STEP_BEYOND: return bar_ * 16 + number - 1 >= Pat().length;
      case tips::PICKS_PART: return Picking();
      case tips::IS_ONCE: return LookOf(bar_ * 16 + number - 1) == YELLOW;
      case tips::ARP_OFF_NOW: return value_[ARP_MODE] < .5f;
      case tips::HELD: return hold_ >= 0;
      case tips::PATTERNS: return section_ == S_PATTERN;
      case tips::LINES_SHOWN: return section_ == S_MATRIX;
      case tips::VOICES_SHOWN: return VoiceList();
      case tips::STEPS_SHOWN: return section_ == S_STEPS;
      case tips::NO_COPY: return !copied_.kind;
      case tips::WAITS: { bool runs = false; for (int p : position_) runs |= p > 0; return HostTempo() && value_[SEQ_PLAY] > .5f && !runs; }
    }
    return false;
  }
  // Lines of at most this width.
  std::vector<std::string> Wrap(const char* s, float size, float wide) {
    std::vector<std::string> lines(1); std::string word;
    fontFace("600"); fontSize(size * 1.2f);
    for (;; ++s) {
      if (*s && *s != ' ') { word += *s; continue; }
      const std::string longer = lines.back().empty() ? word : lines.back() + " " + word;
      if (Width(longer) > wide && !lines.back().empty()) lines.push_back(word); else lines.back() = longer;
      word.clear();
      if (!*s) return lines;
    }
  }
  // ---- the help box of a control that steps through a list: all of it as a table, with what is chosen now in yellow. The sentences are in lists.h ----
  enum { L_NONE, L_FX, L_MODEL, L_STATIONS, L_ENV, L_AMP, L_FILTER2, L_MOTION, L_BODY, L_OTHER };
  struct Entry { std::string name; bool now; std::vector<std::pair<std::string, bool>> modes; };
  struct ListPart { std::string title; std::vector<Entry> rows; bool off = false; int place = NONE; };      // off: the unit that TYPE and MODE do not step through now. place: its names can be clicked
  // modes: a type in each line, its modes beside it. Otherwise names in columns of `deep` lines. flow: the modes are text, one after the other.
  struct Table { std::vector<ListPart> groups; std::vector<std::pair<std::string, bool>> notes; float wide, first, step; int deep; bool modes, flow; };
  int ListOf(int* param) const {
    *param = NONE; const char* const n = tip_key_.c_str();
    if (!strcmp(n, "fx type") || !strcmp(n, "fx quality")) return L_FX;
    if (!strcmp(n, "envelope type")) return L_ENV;
    if (!strcmp(n, "amp behaviour")) return L_AMP;
    if (tip_key_.size() > 8 && !strncmp(n + 1, " model ", 7)) return L_MODEL;
    if (!strcmp(n + !!*n, " harmonics")) return RadioOn(*n == 'B') && list_.files.empty() ? L_STATIONS : L_NONE;
    if (strncmp(n, "display knob ", 13)) return L_NONE;
    const int p = *param = DisplayKnob(n[13] - '1');
    if (p == F_MODEL) return L_MODEL;
    if (p == F_EFFECT || p == F_KIND) return L_FX;
    if (p == F_OPENS) return L_AMP;
    if (p == F_FILTER2) return L_FILTER2;
    if (p == JOURNEY) return list_.files.empty() ? L_STATIONS : L_NONE;
    if (p < 0 || p >= NUM_PARAMS) return L_NONE;
    switch (kParams[p].kind) { case K_ENVTYPE: return L_ENV; case K_AMPTYPE: case K_VACTROL: return L_AMP; case K_VFX: return L_FILTER2; case K_MOTION: return L_MOTION; case K_BODY: return L_BODY; default: break; }
    if (!IsStepped(kParams[p].kind)) return L_NONE;
    const int count = int(StepTop(p) - kParams[p].min) + 1; if (count < 2 || count > 32) return L_NONE;
    int words = 0; for (int i = 0; i < count; ++i) { char v[64]; FormatParam(p, kParams[p].min + i, v, sizeof(v)); words += isalpha(static_cast<unsigned char>(v[0])) != 0; }
    return 2 * words > count ? L_OTHER : L_NONE;      // a row of numbers says nothing
  }
  bool IsList() const { int p; return tip_ && ListOf(&p) != L_NONE; }
  static std::string Named(int p, int i) { char v[64]; FormatParam(p, float(i), v, sizeof(v)); return v; }
  template <int N> static const char* About(const lists::Text (&t)[N], int i) { for (const lists::Text& k : t) if (k.value == i) return k.text; return NULL; }
  static const char* AboutFx(int type, int program, int quality) { for (const lists::Fx& k : lists::kFx) if (k.type == type && k.program == program && k.quality == quality) return k.text; return NULL; }
  static void Note(Table& t, const std::string& name, const char* text) { if (text) t.notes.push_back({ name + ": " + text, true }); }
  // Names in columns: the values of one parameter. Those that are no longer offered are there as long as one of them is used.
  template <int N> void Names(Table& t, const char* title, int p, const lists::Text (&about)[N], int count, int gone, int end) const {
    const int now = int(See(p)); t.groups.push_back({ title, {} });
    for (int i = 0; i < count; ++i) if (i < gone || i >= end || i == now) t.groups[0].rows.push_back({ i ? Named(p, i) : t.groups[0].title == "MODULATOR TYPE" ? Named(p, 0) : "OFF", i == now, {} });
    t.deep = 4; t.wide = 400; t.step = 130; for (const Entry& e : t.groups[0].rows) if (e.now) Note(t, e.name, About(about, now));
  }
  Table MakeList(int kind, int p) const {
    Table t = { {}, {}, 470, 90, 86, 8, true, false };
    if (kind == L_FX) {
      t.wide = 560; t.first = 112; t.step = 105;
      for (int k = 0; k < 2; ++k) {
        const int place = k ? PLACE_REVERB : PLACE_MOTION; const std::vector<FxChoice>& all = FxChoices(place); const bool here = place == fx_place_;
        const int type = int(value_[here ? FX_TYPE : FX2_TYPE]), program = int(value_[here ? FX_PROGRAM : FX2_PROGRAM]), other = here ? NONE : ChoiceOf(place, type, program);
        t.groups.push_back({ std::string(k ? "FX2" : "FX1") + (here ? ": TYPE and MODE step through this list" : ": click a name, or press FX" + std::to_string(k + 1)), {}, !here, place });
        for (int i = 0; i < int(all.size()); ++i) {
          const FxChoice& c = all[i]; const bool now = here && i == ChoiceNow(); const int kinds = KindsOf(c), group = c.type == FX_WORN ? c.first : lists::ANY;
          const bool rewind = now && c.extra && KindNow() == kinds - 1, old = now && !rewind && c.type == FX_WORN && WornGroup() != c.first;      // VINYL and LO-FI as they were at first
          Entry e = { c.name, now, {} };
          if (kinds > 1) for (int m = 0; m < kinds; ++m) e.modes.push_back({ KindName(place, i, m), (now && !old && m == KindNow()) || (i == other && m == KindOf(c, type, program, int(value_[FX2_QUALITY]))) });
          if (old) e.modes.push_back({ worn::kKindNames[WornGroup()][std::max(0, std::min(3, int(See(FX_QUALITY))))], true });
          if (now) {
            if (!c.programs) Note(t, c.name, AboutFx(c.type, group, lists::ANY)); else if (kinds == 1) Note(t, c.name, AboutFx(c.type, c.first, lists::ANY));
            if (kinds > 1 && !old) Note(t, e.modes[KindNow()].first, rewind ? AboutFx(FX_ODDCOAST, FX_REWIND, lists::ANY) : c.programs ? AboutFx(c.type, c.first + KindNow(), lists::ANY) : AboutFx(c.type, group, KindNow()));
          }
          e.now |= i == other; t.groups.back().rows.push_back(e);
        }
      }
    } else if (kind == L_MODEL) {
      const bool b = p == NONE ? tip_key_[0] == 'B' : section_ == S_OSC_B; const int now = RadioOn(b) ? 24 : PianoOn(b) ? 25 : ShoalOn(b) ? 26 : int(See(b ? OSC_B_MODEL : OSC_A_MODEL));
      t.modes = false; t.wide = 500; t.step = 118; t.groups.push_back({ b ? "MODEL OF OSC B" : "MODEL OF OSC A", {} });
      for (int i = 0; i < 27; ++i) t.groups[0].rows.push_back({ i < 24 ? std::to_string(i + 1) + " " + kModelNames[i] : i == 24 ? "WAV PLAYER" : i == 25 ? "PIANO" : "ADDITIVE", i == now, {} });
      const std::string& name = t.groups[0].rows[now].name; Note(t, now < 24 ? name.substr(name.find(' ') + 1) : name, lists::kModels[now].text);
      std::string s = lists::kModels[now].knobs; const char* const knobs[3][2] = { { "H: ", "HARMONICS: " }, { "T: ", "TIMBRE: " }, { "M: ", "MORPH: " } };
      for (const auto& k : knobs) { const size_t at = s.find(k[0]); if (at != std::string::npos) s.replace(at, 3, k[1]); }
      t.notes.push_back({ s, false });
    } else if (kind == L_STATIONS) {
      const bool b = p == NONE ? tip_key_[0] == 'B' : section_ == S_OSC_B; const int now = Station(b);
      int banks; const Scene* const s = Scenes(list_.set, &banks); const bool dial = Dial() || list_.set == SET_44 || list_.set == SET_46;
      t.wide = 600; t.flow = true; t.groups.push_back({ b ? "STATIONS OF OSC B" : "STATIONS OF OSC A", {} });
      for (int i = 0; i < StationCount(); ++i) {
        if (!i || (dial && JourneyOf(i, list_.set) != JourneyOf(i - 1, list_.set))) t.groups[0].rows.push_back({ dial ? s[JourneyOf(i, list_.set)].name : "EARLIER", false, {} });
        Entry& e = t.groups[0].rows.back(); e.modes.push_back({ NameOfStation(i), i == now }); e.now |= i == now;
      }
    } else if (kind == L_ENV) {
      const int base = ENV1_TYPE + env_ * kEnvStride, now = int(See(base)); t.groups.push_back({ "TYPE OF ENVELOPE " + std::to_string(env_ + 1), {} });
      for (int i = 0; i < 4; ++i) {
        Entry e = { Named(ENV1_TYPE, i), i == now, {} }; int at = -1;
        if (i == 1) for (int m = 0; m < 3; ++m) e.modes.push_back({ Named(ENV1_SEG1, m), false });
        if (i == 2) { const float v = See(base + 16); at = v < .33f ? 0 : v < .67f ? 1 : 2; for (const char* m : { "GATED", "ONE SHOT", "LOOP" }) e.modes.push_back({ m, false }); }
        if (i == 3) { at += ShapeAt(See(base + 4), &at) > .5f ? 1 : 0; for (const char* m : kShapeNames) e.modes.push_back({ m, false }); }
        if (i == now) { Note(t, e.name, About(lists::kEnv, i)); if (at >= 0) { e.modes[at].second = true; if (i == 3) Note(t, e.modes[at].first, lists::kCurves[at]); } }
        t.groups[0].rows.push_back(e);
      }
    } else if (kind == L_AMP) {
      const int now = int(See(AMP_TYPE)), circuit = int(See(AMP_VACTROL)); t.groups.push_back({ "AMP TYPE", {} });
      for (int i = 0; i < 4; ++i) {
        Entry e = { Named(AMP_TYPE, i), i == now, {} }; if (i == now) Note(t, e.name, About(lists::kAmp, i));
        if (i == 1) for (int v : { int(CELLS_BOTH), int(CELLS_VOLUME), int(CELLS_FILTER), int(VACTROL_ORIGINAL), int(VACTROL_BOTH), int(VACTROL_VOLUME), int(VACTROL_FILTER) })
          if (v == VACTROL_ORIGINAL || v >= CELLS_BOTH || v == circuit) { e.modes.push_back({ Named(AMP_VACTROL, v), now == 1 && v == circuit }); if (e.modes.back().second) Note(t, e.modes.back().first, About(lists::kCircuits, v)); }
        t.groups[0].rows.push_back(e);
      }
    } else {
      t.modes = false;
      if (kind == L_FILTER2) Names(t, "FILTER 2", VFX_TYPE, lists::kFilter2, kNumVoiceFilters, VFX_CLIMB, VFX_VIBE);
      else if (kind == L_MOTION) Names(t, "MODULATOR TYPE", p, lists::kMotions, kNumMotions, 99, 99);
      else if (kind == L_BODY) Names(t, "RESONATOR", p, lists::kBodies, kNumBodies, 99, 99);
      else {
        char label[64] = "", value[64] = ""; Describe(p, label, value); const int min = int(kParams[p].min), count = int(StepTop(p)) - min + 1;
        t.groups.push_back({ label, {} }); for (int i = 0; i < count; ++i) t.groups[0].rows.push_back({ Named(p, min + i), min + i == int(See(p)), {} });
        t.deep = count <= 4 ? 4 : std::max(4, (count + 3) / 4); t.step = 0; t.wide = 0;      // as wide as the names
      }
    }
    return t;
  }
  // The table of the effects can be clicked: the pointer may go to it, and what lies under it does not feel the mouse.
  bool OnTable(float x, float y, float around = 0) const { return help_on_ && tip_open_ && tip_ && table_.w > 0 && x > table_.x - around && x < table_.x + table_.w + around && y > table_.y - around && y < table_.y + table_.h + around; }
  void ClickTable() {
    for (const auto& n : table_names_) if (Over(n.first)) {
      Remember(); LetGo(); PickPlace(n.first.what); PickEffect(n.first.i); if (n.second != NONE && NumKinds() > 1) PutKind(n.second);
      shown_ = NONE; message_ = NULL; Freshen(); return;
    }
  }
  void ListBox(int kind, int p) {
    const Color yellow(255, 214, 30), white(255, 255, 255), grey(195, 203, 208), far(128, 136, 141), far_now(170, 146, 40);
    const float unit = std::max(float(getScaleFactor()), 3.5f * scale_ / 17), in = 14, line = 16.5f;
    Table t = MakeList(kind, p);
    save(); resetTransform(); scale(unit, unit);
    auto Size = [&](float s) { fontFace("600"); fontSize(s * 1.2f); };
    if (!t.step) { Size(12); for (const Entry& e : t.groups[0].rows) t.step = std::max(t.step, Width(e.name) + 18); t.wide = std::max(220.0f, 2 * in + t.step * ((t.groups[0].rows.size() + t.deep - 1) / t.deep)); }
    struct Piece { float x, y; std::string s; float size; Color color; int place = NONE, i = 0, mode = NONE; }; std::vector<Piece> out; float y = 9;
    for (const ListPart& g : t.groups) {
      out.push_back({ in, y += 16, g.title, 13.5f, g.off ? far : white }); y += 2;
      if (!t.modes) { for (size_t i = 0; i < g.rows.size(); ++i) out.push_back({ in + i / t.deep * t.step, y + (i % t.deep + 1) * line, g.rows[i].name, 12, g.rows[i].now ? yellow : grey }); y += std::min(t.deep, int(g.rows.size())) * line; }
      else for (const Entry& e : g.rows) {
        const int at = int(&e - g.rows.data());
        out.push_back({ in, y += line, e.name, 12, g.off ? e.now ? far_now : far : e.now ? yellow : white, g.place, at });
        Size(12); const float space = Width("a a") - Width("aa"); float x = t.first;
        for (size_t i = 0; i < e.modes.size(); ++i) {
          const std::string s = e.modes[i].first + (t.flow && i + 1 < e.modes.size() ? "," : "");
          if (t.flow) { const float w = Width(s); if (x + w > t.wide - 2 * in) { x = t.first; y += line; } out.push_back({ in + x, y, s, 12, e.modes[i].second ? yellow : grey }); x += w + space; }
          else { if (i && i % 4 == 0) y += line; out.push_back({ in + t.first + i % 4 * t.step, y, s, 12, g.off ? e.modes[i].second ? far_now : far : e.modes[i].second ? yellow : grey, g.place, at, int(i) }); }
        }
      }
      y += 3;
    }
    const float rule = y + 5; if (!t.notes.empty()) y += 8;
    for (const auto& n : t.notes) for (const std::string& l : Wrap(n.first.c_str(), 12.5f, t.wide - 2 * in)) out.push_back({ in, y += line, l, 12.5f, n.second ? yellow : grey });
    const float height = y + 9;
    // Left of the control, or right, above or below. Where there is no room it is moved in from the edge.
    const float ww = getWidth() / unit, wh = getHeight() / unit, mm = scale_ / unit, px = left_ / unit, py = top_ / unit;
    float x = px + (tip_x_ + tip_w_ + 2) * mm, top = py + (tip_y_ - tip_h_) * mm;
    if (x + t.wide > ww - 6) x = px + (tip_x_ - tip_w_ - 2) * mm - t.wide;
    if (x < 6) { x = std::max(6.0f, std::min(ww - t.wide - 6, px + tip_x_ * mm - t.wide / 2)); top = py + (tip_y_ + tip_h_ + 2) * mm; if (top + height > wh - 6) top = py + (tip_y_ - tip_h_ - 2) * mm - height; }
    top = std::max(6.0f, std::min(wh - height - 6, top));
    Box(x - 1.5f, top - 1.5f, t.wide + 3, height + 3, 7.5f, Color(232, 234, 235)); Box(x, top, t.wide, height, 6, Color(29, 33, 36));
    if (!t.notes.empty()) Box(x + in, top + rule, t.wide - 2 * in, .8f, 0, Color(84, 92, 97));
    auto Mm = [&](float a, float b, float w, float h) { return Zone{ (a * unit - left_) / scale_, (b * unit - top_) / scale_, w * unit / scale_, h * unit / scale_, 0, 0, "" }; };
    table_names_.clear(); table_ = kind == L_FX ? Mm(x, top, t.wide, height) : Zone{ 0, 0, 0, 0, 0, 0, "" };
    for (const Piece& k : out) {
      Color c = k.color;
      if (k.place != NONE) { Zone z = Mm(x + k.x - 4, top + k.y - 12.5f, (k.mode == NONE ? t.first : t.step) - 2, line); z.what = k.place; z.i = k.i; table_names_.push_back({ z, k.mode }); if (Over(z)) { Box(x + k.x - 4, top + k.y - 12.5f, (k.mode == NONE ? t.first : t.step) - 2, line, 3, Color(66, 74, 79)); c = white; } }
      Text(x + k.x, top + k.y, k.s.c_str(), k.size, c, ALIGN_LEFT, "600");
    }
    restore();
  }
  // Everything in units of which the box is 330 wide. Letters about 17 high, also in a small window.
  void Tooltip() {
    if (!help_on_ || !tip_open_ || !tip_) return;
    { int p; if (const int list = ListOf(&p)) { ListBox(list, p); return; } }
    if (drag_ != NONE) return;
    const float unit = std::max(float(getScaleFactor()), 3.5f * scale_ / 17), width = 330, in = 15, wide = width - 2 * in;
    const Color yellow(255, 214, 30), white(255, 255, 255), grey(195, 203, 208);
    const tips::Line* now = NULL;
    for (const tips::Line& l : tip_->now) if (l.when == tips::NO_MORE) break; else if (Holds(l.when)) { now = &l; break; }
    const bool curve = !strncmp(tip_key_.c_str(), "segment", 7) && !strstr(tip_key_.c_str(), "type");
    static const char* const five[] = { "fx density", "fx size", "fx shape", "fx time", "fx pitch" };
    int grain = NONE; if (!Oddcoast() && !DustySprings() && !Worn()) for (int i = 0; i < 5; ++i) if (tip_says_ == five[i]) grain = i;
    save();
    resetTransform();
    scale(unit, unit);
    struct Part { std::vector<std::string> lines; Color color; float size; };
    std::vector<Part> parts;
    parts.push_back({ Wrap(tip_->text, 14, wide), white, 14 });
    if (now) parts.push_back({ Wrap(now->text, 14, wide), yellow, 14 });
    if (tip_->more) parts.push_back({ Wrap(tip_->more, 12.5f, wide), grey, 12.5f });
    float height = 40;
    for (const Part& p : parts) height += p.lines.size() * p.size * 1.55f + 6;
    if (curve) height += 74;
    if (grain != NONE) height += 158;
    height += 4;
    // Right of the control, or left, or below. Never on top of it.
    const float ww = getWidth() / unit, wh = getHeight() / unit, mm = scale_ / unit, px = left_ / unit, py = top_ / unit;
    float x = px + (tip_x_ + tip_w_ + 2) * mm, y = py + (tip_y_ - tip_h_) * mm;
    if (x + width > ww - 6) x = px + (tip_x_ - tip_w_ - 2) * mm - width;
    if (x < 6) { x = std::max(6.0f, std::min(ww - width - 6, px + tip_x_ * mm - width / 2)); y = py + (tip_y_ + tip_h_ + 2) * mm; if (y + height > wh - 6) y = py + (tip_y_ - tip_h_ - 2) * mm - height; }
    y = std::max(6.0f, std::min(wh - height - 6, y));
    Box(x - 1.5f, y - 1.5f, width + 3, height + 3, 7.5f, Color(232, 234, 235));
    Box(x, y, width, height, 6, Color(29, 33, 36));
    const char* const title = tip_title_ ? tip_title_ : tip_->title;
    Text(x + in, y + 28, title, 17, white, ALIGN_LEFT, "600");
    if (tip_->from) { const float at = x + in + Width(title) + 7; char from[32]; snprintf(from, sizeof(from), "from %s", tip_->from); Text(at, y + 28, from, 12, Color(170, 176, 180), ALIGN_LEFT, "600"); }
    float at = y + 34;
    for (const Part& p : parts) { for (const std::string& l : p.lines) Text(x + in, at += p.size * 1.55f, l.c_str(), p.size, p.color, ALIGN_LEFT, "600"); at += 6; }
    if (curve) TipCurve(x + in, at + 8, wide, 58);
    if (grain != NONE) Grains(x + in, at + 4, grain);
    restore();
  }
  // The envelope, with the part that this control belongs to.
  void TipCurve(float x, float y, float w, float h) {
    float p[kEnvStride]; for (int i = 0; i < kEnvStride; ++i) p[i] = value_[ENV1_TYPE + env_ * kEnvStride + i];
    const int seg = tip_key_[8] - '1', type = int(p[0]);
    float window = section_ == S_ENV && hold_ < 0 ? window_ : 0;
    DrawEnvelope(p, ROWS, &tip_curve_, &window);
    const float dx = w / Curve::WIDTH, dy = h / ROWS;
    const bool all = type >= 2 || (type == 1 && seg >= int(p[ENV1_COUNT - ENV1_TYPE]));
    for (int bright = 0; bright < 2; ++bright) {
      beginPath();
      for (int i = 0; i < Curve::WIDTH; ++i) if (tip_curve_.low[i] <= tip_curve_.high[i] && (all || tip_curve_.segment[i] == seg) == bool(bright))
        rect(x + i * dx, y + h - (tip_curve_.high[i] + 1) * dy - bright, dx * 1.05f, (tip_curve_.high[i] - tip_curve_.low[i] + 1) * dy + 2 * bright);
      fillColor(Color(255, 214, 30, bright ? 1.0f : .42f)); fill();
    }
  }
  // What the five grain knobs do. Above: what was recorded, up to now, and the piece that is cut from it. Below: what comes out.
  void Grains(float x0, float y0, int hot) {
    enum { DENSITY, SIZE, SHAPE, TIME, PITCH };
    const Color yellow(255, 214, 30), white(255, 255, 255);
    auto Ink = [&](int k, float alpha = 1) { return hot == k ? white : Color(255, 214, 30, alpha * .8f); };
    auto Wave = [](float x, float f) { return sinf(x * .9f * f) * .55f + sinf(x * 2.3f * f + 1) * .3f + sinf(x * .31f * f) * .3f; };
    const float density = Norm(FX_DENSITY), size = Norm(FX_SIZE), shape = Norm(FX_SHAPE), time = Norm(FX_TIME), pitch = value_[FX_PITCH];
    const bool back = size < 1 / 3.0f; const float middle = y0 + 38, now = 262, length = 12 + 74 * (back ? 1 - 3 * size : 1.5f * (size - 1 / 3.0f)), from = std::max(4.0f, now - time * 170 - length);
    beginPath();
    for (float x = 0; x <= now; x += 1.5f) { const float y = middle - 17 * Wave(x / 3, 1); if (x == 0) moveTo(x0 + x, y); else lineTo(x0 + x, y); }
    strokeWidth(1.1f); strokeColor(Color(255, 214, 30, .42f)); stroke();
    beginPath(); rect(x0 + now, middle - 22, 1.6f, 44); fillColor(yellow); fill();
    Text(x0 + now + 5, middle + 4, "NOW", 9.5f, yellow, ALIGN_LEFT, "600");
    beginPath(); rect(x0 + from, middle - 20, length, 40); fillColor(Color(255, 214, 30, hot == SIZE ? .36f : .18f)); fill();
    strokeWidth(hot == SIZE ? 2 : 1); strokeColor(Ink(SIZE)); stroke();
    Text(x0 + std::max(24.0f, std::min(now - 30, from + length / 2)), middle - 25, back ? "SIZE, REVERSED" : "SIZE", 9.5f, Ink(SIZE), ALIGN_CENTER, "600");
    if (now - from - length > 5) {
      const float y = middle + 25, a = x0 + from + length, b = x0 + now;
      beginPath(); moveTo(a, y); lineTo(b, y); moveTo(a, y - 3); lineTo(a, y + 3); moveTo(b, y - 3); lineTo(b, y + 3); strokeWidth(hot == TIME ? 2 : 1); strokeColor(Ink(TIME)); stroke();
      Text(std::min(b - 12, .5f * (a + b)), y + 13, "TIME", 9.5f, Ink(TIME), ALIGN_CENTER, "600");
    }
    const bool none = fabsf(density - .5f) < .03f; const int count = none ? 0 : int(1.5f + fabsf(density - .5f) * 14);
    const float floor = y0 + 143, high = 32, wide = std::min(62.0f, 10 + length * .6f);
    Text(x0, y0 + 102, none ? "DENSITY = 0: NO GRAINS" : size > .98f ? "DELAY LINE" : density > .5f ? "OUTPUT, RANDOM" : "OUTPUT, PERIODIC", 9.5f, hot == DENSITY ? white : yellow, ALIGN_LEFT, "600");
    // The edges: hard, fading out, soft, swelling, and everything in between.
    auto Edge = [&](float u) {
      const float s = shape * 3; const int i = std::min(2, int(s)); const float t = s - i;
      const float soft = .5f - .5f * cosf(2 * float(M_PI) * u), hard = std::min(1.0f, std::min(u, 1 - u) * 50), out = std::min(1.0f, u * 50) * (1 - u) * (1 - u), in = u * u * std::min(1.0f, (1 - u) * 50);
      const float kind[4] = { hard, out, soft, in };
      return kind[i] + t * (kind[i + 1] - kind[i]);
    };
    for (int i = 0; i < count; ++i) {
      float a = count > 1 ? i * (300 - wide) / (count - 1) : 100; if (density > .5f) a += sinf(i * 7.3f) * 300 / count * .35f;
      a = x0 + std::max(0.0f, std::min(300 - wide, a));
      beginPath(); moveTo(a, floor); for (int j = 0; j <= 30; ++j) lineTo(a + wide * j / 30, floor - high * Edge(j / 30.0f)); lineTo(a + wide, floor); closePath();
      fillColor(Color(255, 214, 30, .2f)); fill(); strokeWidth(hot == SHAPE ? 2 : .7f); strokeColor(Ink(SHAPE)); stroke();
      beginPath();
      for (int j = 0; j <= 40; ++j) { const float u = j / 40.0f, y = floor - high * .5f * Edge(u) * (1 + Wave((back ? 1 - u : u) * wide / 3, exp2f(pitch / 24))) ; if (!j) moveTo(a, y); else lineTo(a + wide * u, y); }
      strokeWidth(1.1f); strokeColor(Ink(PITCH)); stroke();
    }
  }

  // ---- wavetables ----
  // The eight banks belong to the whole instrument. HARMONICS of an oscillator goes through them, and on the page WAVETABLE
  // the display knob BANK puts a file in the place where HARMONICS is.
  bool WaveModel(bool b) const { return int(value_[b ? OSC_B_MODEL : OSC_A_MODEL]) == kWavetable && !RadioOn(b) && !PianoOn(b) && !ShoalOn(b); }
  bool Clean(bool b) const { return WaveModel(b) && value_[b ? OSC_B_WAVES : OSC_A_WAVES] > .5f; }
  int NumPages() const { return std::max(1, int(Pages(section_).size())); }
  Page PageNow() const { const std::vector<Page> v = Pages(section_); return v.empty() ? Page{ "STEPS", { NONE, NONE, NONE, NONE } } : v[page_ % v.size()]; }
  // Where BANK and WAVES are, and where FOLDER is.
  bool OnOsc() const { return section_ == S_OSC_A || section_ == S_OSC_B; }
  bool WavePage() const { return OnOsc() && WaveModel(section_ == S_OSC_B) && !patch_ && hold_ < 0 && page_ % NumPages() < 2; }
  // The pages of a section, as they are now: a page without anything on it is not there. Envelope and modulator entries
  // are for number 1; the shown number is added (Shift).
  std::vector<Page> Pages(Section s) const {
    switch (s) {
      case S_OSC_A: case S_OSC_B: {
        const bool b = s == S_OSC_B, radio = RadioOn(b), piano = PianoOn(b), shoal = ShoalOn(b), other = radio || piano || shoal, wave = WaveModel(b), clean = Clean(b);
        const int o = b * kOscStride, q = b * kRadioStride;
        std::vector<Page> v = { { "MAIN", { F_MODEL, radio && Dial() ? int(JOURNEY) : other ? int(NONE) : int(OSC_MODELS), radio ? int(RFOLDER) : clean ? int(WFILE) : int(NONE), radio || clean ? int(WOPEN) : int(NONE) } } };
        if (radio) v.push_back({ "WAV PLAYER", { OSC_A_RADIO + q, OSC_A_PLAYS + q, OSC_A_DIAL + q, OSC_A_KEYS + q } });
        if (piano) v.push_back({ "PIANO", { OSC_A_RADIO + q, NONE, NONE, NONE } });
        if (shoal) v.push_back({ "ADDITIVE", { OSC_A_DECAY + o, OSC_A_COLOUR + o, NONE, NONE } });
        if (wave) v.push_back({ "WAVETABLE", { b ? OSC_B_WAVES : OSC_A_WAVES, NONE, NONE, NONE } });
        v.push_back({ "TUNING", { OSC_A_FINE + o, other ? int(NONE) : OSC_A_SUB + o, radio ? int(NONE) : OSC_A_DRIFT + o, VOICE_GLIDE } });
        if (!other) v.push_back({ "LPG", { OSC_A_TRIG + o, OSC_A_DECAY + o, OSC_A_COLOUR + o, NONE } });
        v.push_back({ "TIMBRE", { OSC_A_TUNE + o, OSC_A_HARMONICS + o, OSC_A_TIMBRE + o, OSC_A_MORPH + o } });
        v.push_back({ "DEPTHS", { OSC_A_TIMBRE_MOD + o, OSC_A_FM + o, OSC_A_MORPH_MOD + o, NONE } });
        v.push_back({ "SOURCES", { OSC_A_TIMBRE_SRC + o, OSC_A_FM_SRC + o, OSC_A_MORPH_SRC + o, NONE } });
        return v;
      }
      case S_MUL: return { { "LEVELS", { MUL_A, MUL_B, MUL_AB, MUL_POST } }, { "DEPTHS", { MUL_A_MOD, MUL_B_MOD, MUL_AB_MOD, MUL_POST_MOD } }, { "SOURCES", { MUL_A_SRC, MUL_B_SRC, MUL_AB_SRC, MUL_POST_SRC } } };
      case S_BODY: return { { "MODEL", { BODY_TYPE, BODY_MIX, BODY_TUNE, BODY_RING } }, { "EXCITATION", { BODY_STRIKE, BODY_HARD, BODY_PLACE, BODY_UNEVEN } } };
      case S_FILTER: return { { "FILTER 2", { F_FILTER2, VFX_AMOUNT, VFX_MOVE, NONE } }, { "FILTER 1", { FILTER_FREQ, FILTER_RESO, FILTER_MODE, FILTER_KEY } }, { "FOLD / DRIVE / DRY MIX", { FILTER_FOLD, FILTER_DRIVE, FILTER_DRY, NONE } }, { "FILTER 1 MOD", { FILTER_ENV, FILTER_ENV_SRC, NONE, NONE } } };
      case S_AMP: return { { "MAIN", { AMP_TYPE, AMP_RESPONSE, AMP_PAN, AMP_SPREAD } }, { "VACTROL", { F_OPENS, AMP_HIT, AMP_MATERIAL, AMP_MEMORY } }, { "LEVELS", { AMP_ENV, AMP_VEL, AMP_MOD, AMP_LEVEL } }, { "SOURCES", { AMP_ENV_SRC, AMP_MOD_SRC, AMP_PAN_MOD, AMP_PAN_SRC } }, { "OUTPUT LEVEL", { SOUND_LEVEL, PART_LEVEL, NONE, NONE } } };
      case S_FX: {
        const Page routing = { "ROUTING", { PART_GOES, AMP_FX, FX_ORDER, FX_INTO } };
        if (Nothing()) return { { "MAIN", { F_EFFECT, NONE, NONE, NONE } }, routing };
        std::vector<Page> v = { { "MAIN", { F_EFFECT, NumKinds() > 1 ? int(F_KIND) : int(NONE), AMP_FX, FX_DRYWET } }, routing, { "PARAMETERS 1", { FX_DENSITY, FX_SIZE, FX_SHAPE, FX_TIME } }, { "PARAMETERS 2", { FX_PITCH, FX_FEEDBACK, FX_REVERB, NONE } } };
        // Four more: how much the grains differ from each other, and in the other effects what they have beside the knobs.
        const int group = WornGroup(); const bool turns = Worn() && worn::Turns(group), loop = Worn() && group == worn::REELS && int(value_[FX_QUALITY]) == 3, grains = !Worn() && !Oddcoast() && !DustySprings(), echo = Worn() && group == worn::ECHOES; const int kind = int(value_[FX_QUALITY]);
        const bool time = grains || DustySprings() || turns || (echo && kind != worn::ECHO_TUNED), size = !Oddcoast() || Space(), shape = grains || DustySprings() || Space() || turns || (Worn() && group == worn::REELS && !loop) || echo, pitch = (!Worn() || turns || echo) && !Misty();
        v.push_back({ grains ? "RANDOMIZE" : "PARAMETERS 3", { time ? int(FX_TIME_RND) : int(NONE), size ? int(FX_SIZE_RND) : int(NONE), shape ? int(FX_SHAPE_RND) : int(NONE), pitch ? int(FX_PITCH_RND) : int(NONE) } });
        v.push_back({ "FREEZE / TRIG", { FX_FREEZE, FX_SEED, NONE, NONE } });
        return v;
      }
      case S_EQ: return { { "GAIN", { EQ_LOW, EQ_LOMID, EQ_HIMID, EQ_HIGH } }, { "FREQUENCIES", { EQ_LOW_F, EQ_LOMID_F, EQ_HIMID_F, EQ_HIGH_F } }, { "Q", { EQ_LOMID_Q, EQ_HIMID_Q, EQ_ON, VOLUME } } };
      case S_ENV: {
        const int type = int(See(ENV1_TYPE + env_ * kEnvStride));
        std::vector<Page> v = { { "MAIN", { F_ENV, ENV1_TYPE, NONE, ENV1_LEVEL } } };
        if (type == 1) v.push_back({ "MULTISTAGE", { ENV1_COUNT, ENV1_LOOP_FROM, ENV1_LOOP_TO, NONE } });
        v.push_back({ "SLIDERS 1-4", { ENV1_TIME1, ENV1_TIME2, ENV1_TIME3, ENV1_TIME4 } }); v.push_back({ "SLIDERS 5-6", { ENV1_TIME5, ENV1_TIME6, NONE, NONE } });
        if (type == 0) v.push_back({ "CURVES", { ENV1_SHAPE1, ENV1_SHAPE2, NONE, ENV1_SHAPE4 } });
        if (type == 1) {
          v.push_back({ "CURVES 1-4", { ENV1_SHAPE1, ENV1_SHAPE2, ENV1_SHAPE3, ENV1_SHAPE4 } }); v.push_back({ "CURVES 5-6", { ENV1_SHAPE5, ENV1_SHAPE6, NONE, NONE } });
          v.push_back({ "RAMP / STEP / HOLD 1-4", { ENV1_SEG1, ENV1_SEG2, ENV1_SEG3, ENV1_SEG4 } }); v.push_back({ "RAMP / STEP / HOLD 5-6", { ENV1_SEG5, ENV1_SEG6, NONE, NONE } });
        }
        return v;
      }
      case S_MOD: return { { "MAIN", { MOD1_SYNC, MOD1_RANGE, MOD1_CYCLE, MOD1_LEVEL } }, { "TYPE", { MOD1_TYPE, Listens(MotionNow()) ? int(MOD1_FROM) : int(NONE), NONE, NONE } }, { MotionNow() ? "PARAMETERS" : "WAVEFORM", { MOD1_RATE, MOD1_SHAPE, MOD1_SLOPE, MOD1_SMOOTH } }, { "PHASE", { MOD1_SHIFT, NONE, NONE, NONE } } };
      case S_SOUNDS: return { { "SAVE", { WHAT, PLACE, LETTER, REPLACE } }, { "LOAD", { WHAT, LIST, setups_ ? int(NONE) : int(WORLD), BACK } }, { "FRAME", { WHAT, END, FRAME, FRAME_STEPS } }, { "FRAME TUNING", { FRAME_TUNING, NONE, NONE, NONE } }, { "FOLDER", { FOLDER, NONE, NONE, NONE } } };
      case S_PATTERN: case S_LENGTH: return { { "PATTERN", { PATTERN, F_LENGTH, SEQ_SWING, NONE } } };
      case S_TEMPO: return { { "RATE / CLOCK", { F_SPEED, F_FEEL, SEQ_TEMPO, SEQ_CLOCK } } };
      case S_FILL: return { { "FILL", { SEQ_FILL, DRUM_X, DRUM_Y, SEQ_FILL_LINE } }, { "CHAOS", { DRUM_CHAOS, SEQ_FILL_WHEN, NONE, NONE } } };
      case S_KEYS: return { { "KEYBOARD", { SEQ_KEYS, SEQ_FOLLOW, PART_MUTE, NONE } } };
      case S_ARP: return { { "ARP", { ARP_MODE, ARP_SPEED, ARP_RANGE, ARP_WHEN } } };
      case S_CHANCE: return { { "CHANCE", { CHAIN_CHANCE, CHAIN_ELSE, CHAIN_CHANCE_WHEN, CHAIN_FOR } } };
      case S_RANDOM: return { { "RANDOM", { CHAIN_RANDOM, RND_SPREAD, RND_BIAS, CHAIN_NOTES } }, { "RANDOM VEL / LEN", { CHAIN_VELOCITY, CHAIN_LENGTH, CHAIN_RANDOM_WHEN, NONE } } };
      case S_TIMING: return { { "JITTER", { CHAIN_TIMING, CHAIN_TIMING_WHEN, NONE, NONE } } };
      case S_DEJA: return { { "DEJA VU", { RND_DEJAVU, CHAIN_LOOP, NONE, NONE } } };
      case S_SCALE: return { { "SCALE", { RND_SCALE, SEQ_ROOT, NONE, NONE } } };
      case S_PART: return { { "PART / HELP", { F_PART, PART_LEVEL, VOICE_COUNT, F_HELP } } };
      case S_SETUP: return { { "POLYPHONY", { VOICE_MODE, VOICE_COUNT, VOICE_DETUNE, VOICE_TOTAL } }, { "MIDI", { PART_CHANNEL, VOICE_BEND, VOICE_WHEEL, NONE } }, { "VOICE TRIM", { VROW, NONE, NONE, NONE } } };      // the last: see VoicesDisplay
      case S_MATRIX: return { { "ROUTINGS", { ROW, NONE, FIXED, NONE } } };      // see MatrixKnob
      default: return {};
    }
  }
  static float PlaceOf(float harmonics) { WaveSet s; s.count = WaveSet::kMax; return s.Place(harmonics); }
  int BankAt() const { return int(lrintf(PlaceOf(value_[section_ == S_OSC_B ? OSC_B_HARMONICS : OSC_A_HARMONICS]))); }
  const char* NameOfBank(int i) const { return waves_.at[i] ? waves_.at[i]->name.c_str() : BankName(i); }
  const std::vector<std::string>& Files() const {          // looks again now and then: files can be added while the window is open
    if (Clock() - files_time_ > 2) { files_ = library::ListWaves(); files_time_ = Clock(); }
    return files_;
  }
  static std::string Stem(const std::string& file) { const std::string s = CleanName(file.substr(0, file.size() - 4)); return s.empty() ? "WAVES" : s; }
  int FileAt() const {             // 0: built in. -1: in the song, but not in the folder
    const auto& w = waves_.at[BankAt()];
    if (!w) return 0;
    const auto& f = Files();
    for (size_t i = 0; i < f.size(); ++i) if (Stem(f[i]) == w->name) return int(i) + 1;
    return -1;
  }
  void PickWaves(int i) {
    const std::vector<std::string> files = Files();
    const int way = i < FileAt() ? -1 : 1;
    for (; i > 0 && i <= int(files.size()); i += way) {        // over files that are something else
      std::string bytes;
      const auto w = std::make_shared<WaveFile>();
      const std::string& file = files[i - 1];
      if (library::ReadWaves(file, &bytes) && ReadWave(bytes, file.substr(0, file.size() - 4), w.get())) { StoreWaves(BankAt(), w); return; }
    }
    if (i) Say("NOT A WAVETABLE FILE"); else StoreWaves(BankAt(), nullptr);
  }
  void StoreWaves(int i, std::shared_ptr<const WaveFile> w) {
    if (!w && !waves_.at[i]) return;
    ahead_.clear();
    waves_.at[i] = w;
    char key[16]; snprintf(key, sizeof(key), "waves%d", i + 1);
    setState(key, w ? WriteWave(*w).c_str() : "");
    Dirty();
  }

  // ---- RADIO ----
  // The recordings belong to the whole instrument, as the banks do. The display knob FOLDER takes all of a folder at once.
  bool RadioOn(bool b) const { return IsRadio(See(b ? OSC_B_RADIO : OSC_A_RADIO)); }
  bool PianoOn(bool b) const { return IsPiano(See(b ? OSC_B_RADIO : OSC_A_RADIO)); }
  int PianoKind(bool b) const { return std::max(0, std::min(3, int(See(b ? OSC_B_RADIO : OSC_A_RADIO)) - PIANO_GRAND)); }
  bool Piano() const { return (section_ == S_OSC_A || section_ == S_OSC_B) && PianoOn(section_ == S_OSC_B); }
  bool ShoalOn(bool b) const { return IsShoal(See(b ? OSC_B_RADIO : OSC_A_RADIO)); }
  bool OnShoal() const { return (section_ == S_OSC_A || section_ == S_OSC_B) && ShoalOn(section_ == S_OSC_B); }
  bool Radio() const { return (section_ == S_OSC_A || section_ == S_OSC_B) && RadioOn(section_ == S_OSC_B); }
  bool StationPage() const { return Radio() && !patch_ && hold_ < 0 && page_ % NumPages() == 0; }
  int StationCount() const { return list_.Count(); }
  bool Dial() const { return list_.files.empty() && IsDial(list_.set); }      // the list of today, or one of the two dials before it: HARMONICS glides from one station to the next
  int Station(bool b) const { return StationSet::Place(See(b ? OSC_B_HARMONICS : OSC_A_HARMONICS), StationCount()); }
  static std::string Shown(const std::string& name) { std::string s = CleanName(name); for (char& c : s) c = char(toupper(c)); return s.empty() ? "?" : s; }
  std::string NameOfStation(int i) const { if (list_.files.empty()) return BuiltInName(i, list_.set); const std::string& f = list_.files[i]; return Shown(f.substr(0, f.size() > 4 ? f.size() - 4 : f.size())); }
  const std::vector<int>& StationLengths() const { if (!sized_) { sizes_ = stations::Measure(list_); sized_ = true; } return sizes_.length; }
  const std::vector<std::string>& Folders() const { if (Clock() - folders_time_ > 2) { folders_ = stations::Folders(); folders_time_ = Clock(); } return folders_; }
  // Sounds count on all that are built in. An older song keeps the stations it had, as long as somebody listens to them.
  bool UsesRadio() const { for (int k = 0; k < kNumParts; ++k) for (int p : { OSC_A_RADIO, OSC_B_RADIO }) if (IsRadio(value_.all[HostIndex(k, p)]) || (there_ && IsRadio(there_->v[HostIndex(k, p)]))) return true; return false; }
  bool Outdated() const { return list_.Older() && !UsesRadio(); }
  void AllStations() { if (Outdated()) StoreStations(StationList()); }
  // The list of today for an older song, or an earlier one. Everybody goes on hearing the same stations, under their new numbers, or what is most like those that are gone.
  static void Widen(std::vector<float>* v, Bank* bank, std::shared_ptr<const There>* there, StationList* list, int to = SET_ALL) {
    if (!list->Older() || list->set == to) return;
    for (int k = 0; k < kNumParts; ++k) ToAllStations(v->data(), k, list->set, bank, to);
    if (*there) {
      auto t = std::make_shared<There>(**there); t->ToAllStations(list->set, to);
      *there = t;
    }
    *list = StationList(); list->set = to;
  }
  void Widen(int to = SET_ALL) {
    std::vector<float> v(value_.all, value_.all + kNumHost); Bank bank = bank_; StationList list = list_; std::shared_ptr<const There> there = there_;
    Widen(&v, &bank, &there, &list, to); Apply(v, bank, waves_, list, there);
  }
  static bool WithRadio(const std::vector<float>& v, int part) { return IsRadio(v[HostIndex(part, OSC_A_RADIO)]) || IsRadio(v[HostIndex(part, OSC_B_RADIO)]); }
  int FolderAt() const {             // 0: built in. -1: in the song, but not on this computer, or the stations of an older song
    if (list_.files.empty()) return list_.Older() ? -1 : 0;
    const auto& f = Folders();
    for (size_t i = 0; i < f.size(); ++i) if (f[i] == list_.folder) return int(i) + 1;
    return -1;
  }
  void PickFolder(int i) {
    if (list_.Older() && !i) { Widen(); return; }
    StationList l;
    if (i > 0 && i < int(Folders().size()) + 1) { l = stations::Fill(Folders()[i - 1]); if (l.files.empty()) { Say("NO READABLE WAV FILES"); return; } }
    StoreStations(l);
  }
  void StoreStations(const StationList& l) {
    ahead_.clear();
    if (l == list_) setState("radio", l.files.empty() ? "" : "*");      // the same names: read the files again
    list_ = l; sized_ = false;
    setState("radio", WriteStations(l).c_str());
    Dirty();
  }

  // ---- presets ----
  // SAVE asks for a name, a second press stores. PAGE: load, then the folder. Only the four display knobs, SAVE and PAGE
  // are needed, so that the hardware can work the same way with its card.
  library::Kind Kind() const { return setups_ ? library::SETUP : library::SOUND; }
  int Slot() const { return setups_ ? kNumParts : value_.part; }        // names are kept for each part and for the whole
  bool Naming() const { return section_ == S_SOUNDS && page_ == 0 && !patch_; }
  void OpenPresets(int page) {
    ReleaseAll();
    LetGo(); section_ = S_SOUNDS; patch_ = false; page_ = page; shown_ = NONE;
    Refresh();
  }
  void Refresh() {
    mine_ = library::List(Kind());
    item_ = -1; confirm_ = false;
    for (size_t i = 0; i < mine_.size(); ++i) if (SameName(mine_[i], own_[Slot()])) item_ = int(i);
    Suggest();
  }
  // Your own preset keeps its name. Anything else gets one that is not taken yet.
  void Suggest() {
    const int slot = Slot();
    name_ = own_[slot];
    if (name_.empty() || Mine(name_) < 0) {
      const std::string base = base_[slot].empty() ? setups_ ? "My setup" : "My sound" : CleanName(base_[slot]);
      for (int n = base_[slot].empty() ? 1 : 2;; ++n) {
        const std::string number = " " + std::to_string(n);
        name_ = base.substr(0, kMaxName - number.size()) + number;
        if (Mine(name_) < 0) break;
      }
    }
    place_ = int(name_.size()) - 1; typed_ = false;
  }
  int Mines() const { return !mine_.empty(); }      // your own sounds are a collection too, the first, if there are any
  int Mine(const std::string& name) const { for (size_t i = 0; i < mine_.size(); ++i) if (SameName(mine_[i], name)) return int(i); return -1; }

  bool OpensBoth() const { const int v = int(value_[AMP_VACTROL]); return v == VACTROL_BOTH || v == CELLS_BOTH; }
  int Items(int p) const {
    if (p <= LOCKR || p == F_ROWVALUE || p == F_ROWRANDOM) return 101;
    if (p <= F_NOTE && p >= F_FEEL) return FieldItems(p);
    if (p <= LOCKV) { const int q = Target(p); return IsStepped(kParams[q].kind) ? int(StepTop(q) - kParams[q].min) + 1 : 1001; }
    if (p <= XSOURCE) return NUM_SLOT_SOURCES;
    if (p <= XDEPTH) return 201;
    if (p <= DEPTH) return 101;
    if (p <= MOVER) return NUM_SLOT_SOURCES;
    switch (p) {
      case WHAT: return 2;
      case LIST: return int(mine_.size()) + (setups_ ? NumSetups() - 1 : NumListed());
      case WORLD: return Mines() + kNumWorlds;
      case END: return Ends() + int(mine_.size()) + (setups_ ? NumSetups() - 1 : NumListed());
      case BACK: return int(past_.size() + ahead_.size()) + 1;
      case PLACE: return kMaxName;
      case LETTER: return int(sizeof(kLetters)) - 1;
      case REPLACE: return int(mine_.size()) + 1;
      case ROW: return int(Rows().size());
      case VROW: return kNumVoices;
      case F_PART: return kNumParts;
      case F_MODEL: return 27;
      case F_ENV: return 3;
      case F_MOD: return mod_ < 2 ? 2 : 4;
      case F_HELP: return 2;
      case F_EFFECT: return int(FxChoices(fx_place_).size());
      case F_KIND: return NumKinds();
      case F_FILTER2: return kNumVoiceFilters - VFX_VIBE + 1;      // BARBER-POLE and FORMANT only stay where they were used
      case F_OPENS: return kNumVactrols - CELLS_BOTH + 1;      // the first circuit only stays where it was used
      case M_PLACE: return NUM_PLACES;
      case M_PAGE: return int(Stops(light_).size());
      case WFILE: return int(Files().size()) + 1;
      case RFOLDER: return int(Folders().size()) + 1;
      case JOURNEY: { int n; Scenes(list_.set, &n); return n; }
      case FROM: return NUM_SLOT_SOURCES;
      case TO: return kNumDestinations;
      case GROUP: return NumGroups();
    }
    return 1;
  }
  int At(int p) const {
    if (p <= LOCKV) {
      const int q = Target(p);
      if (p <= LOCKR) { const PatternLock* l = FindLock(p); return l ? int(lrintf(100 * l->random)) : 0; }
      return int(lrintf((See(q) - kParams[q].min) / (StepTop(q) - kParams[q].min) * (Items(p) - 1)));
    }
    if (p == F_ROWVALUE || p == F_ROWRANDOM) { const int i = row_ - LOCKS; if (i < 0 || i >= Pat().num_locks) return 0; const PatternLock& l = Pat().lock[i]; return int(lrintf(100 * (p == F_ROWRANDOM ? l.random : std::max(0.0f, l.value)))); }
    if (p <= F_NOTE && p >= F_FEEL) return FieldAt(p);
    if (IsExtra(p)) { const Ref r = RefOf(p); return p <= XSOURCE ? r.source < 0 ? 0 : int(value_[r.source]) : r.depth < 0 ? 100 : int(lrintf(100 + 100 * value_[r.depth])); }
    if (p <= MOVER) {
      const int slot = SlotOf(p <= DEPTH ? DEPTH - p : MOVER - p);
      return p <= DEPTH ? slot < 0 ? 50 : int(lrintf(50 + 50 * value_[SlotParam(slot) + 2])) : slot < 0 ? 0 : int(value_[SlotParam(slot)]);
    }
    switch (p) {
      case WHAT: return setups_;
      case LIST: return item_;
      case WORLD: return item_ < 0 ? -1 : item_ < int(mine_.size()) ? 0 : Mines() + WorldOf(item_ - int(mine_.size()));
      case END: return EndAt();
      case BACK: return At();
      case PLACE: return place_;
      case LETTER: { const char* c = place_ < int(name_.size()) ? strchr(kLetters, name_[place_]) : NULL; return c && *c ? int(c - kLetters) : 0; }
      case REPLACE: return Mine(name_) + 1;
      case ROW: { const std::vector<int> r = Rows(); return int(std::find(r.begin(), r.end(), row_) - r.begin()); }
      case VROW: return single_;
      case F_PART: return value_.part;
      case F_MODEL: { const bool b = section_ == S_OSC_B; return RadioOn(b) ? 24 : PianoOn(b) ? 25 : ShoalOn(b) ? 26 : int(See(b ? OSC_B_MODEL : OSC_A_MODEL)); }
      case F_ENV: return env_;
      case F_MOD: return mod_ < 2 ? mod_ : mod_ - 2;
      case F_HELP: return help_on_;
      case F_EFFECT: return ChoiceNow();
      case F_KIND: return KindNow();
      case F_FILTER2: return std::max(int(See(VFX_TYPE)) - VFX_VIBE + 1, 0);
      case F_OPENS: { const int v = int(See(AMP_VACTROL)); return v >= CELLS_BOTH ? v - CELLS_BOTH : v > 0 ? v - 1 : kNumVactrols - CELLS_BOTH; }      // the one of Streams last
      case M_PLACE: return light_;
      case M_PAGE: return light_page_;
      case WFILE: return FileAt();
      case RFOLDER: return FolderAt();
      case JOURNEY: return JourneyOf(Station(section_ == S_OSC_B), list_.set);
      case FROM: case TO: { const std::vector<int> r = InOrder(Groups(p)); return int(std::find(r.begin(), r.end(), Cell(p)) - r.begin()); }
      case GROUP: return group_;
    }
    return 0;
  }
  void Choose(int p, int i) {
    i = std::max(0, std::min(Items(p) - 1, i));
    confirm_ = false;
    if (i == At(p) && p != FIXED) return;
    if (p <= LOCKV) { const int q = Target(p); const float x = p > LOCKR && IsStepped(kParams[q].kind) ? Place(q, kParams[q].min + i) : i / float(Items(p) - 1); PutLock(Target(p), p <= LOCKR ? -1 : x, p <= LOCKR ? x : -1); return; }
    if (p == F_ROWVALUE || p == F_ROWRANDOM) { const int n = row_ - LOCKS; if (n >= 0 && n < Pat().num_locks) Change([&](PartPattern& q) { (p == F_ROWRANDOM ? q.lock[n].random : q.lock[n].value) = i * .01f; }); return; }
    if (p <= F_NOTE && p >= F_FEEL) { SetField(p, i); return; }
    if (IsExtra(p)) { SetExtra(p, i); return; }
    if (p <= DEPTH) { Amount(DEPTH - p, i); return; }
    if (p <= MOVER) { Mover(MOVER - p, i); return; }
    switch (p) {
      case VROW: single_ = i; break;
      case WFILE: PickWaves(i); break;
      case RFOLDER: PickFolder(i); break;
      case JOURNEY: { int n; const int q = section_ == S_OSC_B ? OSC_B_HARMONICS : OSC_A_HARMONICS; Edit(q, true); Turn(q, (Scenes(list_.set, &n)[i].first + .5f) / StationCount()); Edit(q, false); break; }
      case F_PART: SelectPart(i); break;
      case F_MODEL: PickModel(i); break;
      case F_ENV: env_ = i; break;
      case F_MOD: Modulator(mod_ < 2 ? i : i + 2); break;
      case F_HELP: SetHelp(i); break;
      case F_EFFECT: PickEffect(i); break;
      case F_KIND: PutKind(i); break;
      case F_FILTER2: Put(VFX_TYPE, i ? float(VFX_VIBE + i - 1) : 0.0f); break;
      case F_OPENS: Put(AMP_VACTROL, i < kNumVactrols - CELLS_BOTH ? float(CELLS_BOTH + i) : 0.0f); break;
      case M_PLACE: light_ = i; light_page_ = 0; break;
      case M_PAGE: light_page_ = i; break;
      case ROW: row_ = Rows()[i]; picking_ = NONE; on_depth_ = false; break;
      case FROM: case TO: if (IsSlot()) { const int v = InOrder(Groups(p))[i]; Put(CellParam(p), float(v)); if (picking_ != NONE) group_ = GroupOf(p, v); } break;
      case GROUP: group_ = i; Put(CellParam(picking_), float(Groups(picking_)[i].items[0])); break;
      case FIXED: Say("DESTINATION FIXED"); break;
      case WHAT: setups_ = i; Refresh(); break;
      case LIST: item_ = i; if (!setups_ || drag_ == NONE) LoadItem(); break;        // a dragged setup waits for the release
      case WORLD: item_ = i < Mines() ? 0 : int(mine_.size()) + WorldFirst(i - Mines()); LoadItem(); break;
      case END: PickEnd(i); break;
      case BACK: if (i < At(BACK)) Back(); else Forward(); break;
      case PLACE: place_ = i; break;
      case LETTER:
        Plain();
        if (int(name_.size()) <= place_) name_.resize(place_ + 1, ' ');
        name_[place_] = kLetters[i]; typed_ = true;
        break;
      case REPLACE: if (i) { name_ = mine_[i - 1]; place_ = std::min(kMaxName, int(name_.size())) - 1; } else { own_[Slot()].clear(); Suggest(); } break;
    }
  }
  // The same as the buttons of the panel do, one after the other.
  void PickModel(int i) {
    const bool b = section_ == S_OSC_B; const int radio = b ? OSC_B_RADIO : OSC_A_RADIO;
    if (i < 24) { Put(radio, 0); Put(b ? OSC_B_MODEL : OSC_A_MODEL, float(i)); return; }
    if (i == 24) AllStations();
    Put(radio, i == 24 ? b ? 2.0f : 1.0f : i == 25 ? float(PIANO_GRAND) : float(kShoal));
  }
  void SetHelp(bool on) { help_on_ = on; tip_ = NULL; tip_open_ = false; library::KeepHelp(on); if (on) message_ = "TOOLTIPS ON"; }
  void Click(int p) {             // the knob is pressed, not turned
    if (OnMap(p)) { Open(light_, light_page_); return; }
    if (p == REPLACE) { Save(); return; }
    if (p == F_MODEL || p == F_ENV || p == F_MOD || p == F_HELP || p == F_EFFECT || p == F_KIND || p == F_OPENS || p == F_FILTER2) { Choose(p, (At(p) + 1) % Items(p)); return; }
    if (p == F_DROP) { if (lock_to_ == CHAIN_CHANCE) ChangeHeld([&](PartPattern& q, int step) { q.Drop(q.Find(step, CHAIN_ELSE)); }); if (lock_to_ != NONE) Unlock(lock_to_); else { ChangeHeld([&](PartPattern& q, int step) { for (int i = q.num_locks; i--;) if (q.lock[i].step == step) q.Drop(i); }); hold_page_ = 0; } }
    else if (p == GROUP || (picking_ != NONE && (p == FROM || p == TO))) CloseList();
    else if (p == FROM || p == TO) OpenList(p);
    else if (IsMover(p) || (p <= XSOURCE && p > LOCKV)) Choose(p, (At(p) + 1) % NUM_SLOT_SOURCES);
    else if (IsField(p)) Choose(p, FieldRest(p));
    else if (p == WHAT) Choose(p, !setups_);
    else if (p == LIST && item_ >= 0) LoadItem();
    else if (p == WORLD) Choose(p, (At(p) + 1) % Items(p));
    else if (p == END) PickEnd(0);
    else if (p == BACK) Back();
    else if (p == PLACE) Choose(p, (place_ + 1) % std::min(kMaxName, int(name_.size()) + 1));
    else if (p == FOLDER || p == WOPEN) library::OpenFolder();
    else if (p == WFILE) Choose(p, 0);
    else if (p == RFOLDER) { folders_time_ = -100; if (list_.Older()) Choose(p, 0); else if (!list_.files.empty() && FolderAt() >= 0) PickFolder(FolderAt()); }      // reads it again
  }
  // What a knob goes back to when it is pressed.
  static int FieldRest(int p) { return p == F_NOTE || (p <= F_CHORD1 && p >= F_CHORD3) ? 48 : p == F_VEL ? 80 : p == F_LEN ? 9 : p == F_MICRO ? 50 : p == F_CV1 || p == F_CV2 ? 100 : 0; }
  void Plain() { for (char& c : name_) if (c & 128) c = '_'; }      // names of files can have other letters, the knob has not

  // ---- FRAMES: the other end. TO picks it: nothing, another part or this setup as it is now, one of yours, or the factory's. ----
  int Ends() const { return setups_ ? 2 : 1 + kNumParts; }
  std::string EndName(int i) const {
    if (i <= 0) return "";
    if (i < Ends()) return setups_ ? "This one" : "Part " + std::to_string(i);
    i -= Ends();
    return i < int(mine_.size()) ? mine_[i] : (i -= int(mine_.size()), setups_ ? SetupName(i + 1) : kPresets[Listed(i)].name);
  }
  int EndAt() const {
    const std::string name = there_ ? there_->name[Slot()] : "";
    if (name.empty()) return 0;
    if (EndName(end_at_) == name) return end_at_;
    for (int i = 1; i < Items(END); ++i) if (EndName(i) == name) return i;
    return 0;
  }
  void SetThere(std::shared_ptr<const There> t) {
    if (t && t->empty()) t = nullptr;
    if (t == there_) return;
    there_ = t; setState("frame", t ? WriteThere(*t).c_str() : ""); Dirty(); Sync();
  }
  static std::shared_ptr<const There> ReadEnd(const std::string& text) { auto t = std::make_shared<There>(); return ReadThere(ThereIn(text), t.get()) ? t : nullptr; }
  void PickEnd(int i) {
    const int k = value_.part, file = i - Ends(), factory = file - int(mine_.size());
    std::vector<float> v(value_.all, value_.all + kNumHost); std::string text;
    if (file >= 0 && factory < 0 && !library::Read(Kind(), mine_[file], &text)) { Say("READ ERROR"); return; }
    auto t = there_ ? std::make_shared<There>(*there_) : std::make_shared<There>(); StationList from;
    if (setups_) {
      Bank bank = bank_; StationList list = list_; Waves waves = waves_;
      if (!i) { SetThere(nullptr); return; }
      if (factory >= 0) { bank = Bank(); LoadSetup(factory + 1, v.data(), &bank); list = StationList(); list.set = SetupStations(factory + 1); waves = Waves(); }
      else if (file >= 0 && !ReadSetup(text, v.data(), &bank, &waves, &list)) { Say("READ ERROR"); return; }
      if (!(list == list_) && !UsesRadio()) StoreStations(list);      // there is one list of stations for both ends, and nobody listens here
      *t = There(); t->whole = true; std::copy(v.begin(), v.end(), t->v);
      const int at = std::max(0, std::min(kNumPatterns - 1, int(v[PATTERN]) - 1));
      for (int j = 0; j < kNumParts; ++j) t->pattern[j] = bank.Get(at, j);
      if (list.files.empty() && list_.files.empty() && (IsDial(list_.set) || list_.set == SET_53)) t->ToAllStations(list.set, list_.set);
      t->name[kNumParts] = EndName(i);
    } else {
      if (i && i < Ends()) { for (int j = 0; j < kNumSound; ++j) { const int p = SoundParam(j); if (IsPartParam(p)) v[HostIndex(k, p)] = value_.all[HostIndex(i - 1, p)]; } }
      else if (factory >= 0) LoadListed(factory, k, v.data());
      else if (i && !ReadSound(text, k, v.data(), &from)) { Say("READ ERROR"); return; }
      if (i >= Ends() && WithRadio(v, k) && list_.files.empty()) {      // a part of this song has the stations of this song
        const int was = list_.set == SET_44 || list_.set == SET_46 ? list_.set : SET_53, to = list_.Older() && KeepsStations(v.data(), k, from.set, nullptr, was) ? was : SET_ALL;
        ToAllStations(v.data(), k, from.set, nullptr, to);
        if (list_.Older()) { Widen(to); t = there_ ? std::make_shared<There>(*there_) : std::make_shared<There>(); }
      }
      if (!t->whole) { if (i) t->parts |= 1u << k; else t->parts &= ~(1u << k); }
      for (int j = 0; j < kNumSound; ++j) { const int p = SoundParam(j); if (p != VOICE_COUNT && p != FX_SEED && p != FX2_SEED && (IsPartParam(p) || !k)) t->v[HostIndex(k, p)] = v[HostIndex(k, p)]; }
      if (i && t->whole && t->v[HostIndex(k, VOICE_COUNT)] < .5f) t->v[HostIndex(k, VOICE_COUNT)] = value_.all[HostIndex(k, VOICE_COUNT)];
      t->name[k] = EndName(i);
    }
    end_at_ = i;
    if (i && value_[FRAME_TUNING] > TUNING_TAPE) Put(FRAME_TUNING, TUNING_IN_KEY);      // a new way is not an old one
    SetThere(t);
  }

  void LoadItem() {
    // A sound goes to the end that is nearer.
    if (!setups_ && there_ && value_.End(value_.part, OSC_A_TUNE) != Values::HERE && value_.x >= .5f) { const int i = item_; Remember(); PickEnd(Ends() + i); Say("LOADED AT FRAME 100 %"); return; }
    std::shared_ptr<const There> there = there_;
    std::vector<float> v(value_.all, value_.all + kNumHost);
    const int count = int(mine_.size()), slot = Slot();
    const bool mine = item_ < count;
    Bank bank = bank_; Waves waves = waves_; StationList list = list_, from;
    if (mine) {
      std::string text;
      if (!library::Read(Kind(), mine_[item_], &text) || !(setups_ ? ReadSetup(text, v.data(), &bank, &waves, &list) : ReadSound(text, value_.part, v.data(), &from))) { Say("READ ERROR"); return; }
      if (setups_) there = ReadEnd(text);
    }
    else if (setups_) { auto end = std::make_shared<There>(); LoadSetup(item_ - count + 1, v.data(), &bank, end.get()); waves = Waves(); list = StationList(); list.set = SetupStations(item_ - count + 1); there = nullptr; if (!end->empty()) there = end; }
    else { LoadListed(item_ - count, value_.part, v.data()); from = StationList(); from.set = StationsOfListed(item_ - count, value_.part, v.data()); }
    if (!setups_ && list.files.empty() && WithRadio(v, value_.part)) {
      const int at = value_.part; bool others;
      std::vector<float> all(value_.all, value_.all + kNumHost);
      const int to = StationsWith(v.data(), at, from.set, all.data(), list.set, bank, there_ != nullptr, &others);
      if (to == SET_ALL && !KeepsStations(v.data(), at, from.set)) Say("STATION TUNED TO A4 = 440 HZ");
      ToAllStations(v.data(), at, from.set, nullptr, to); Widen(&all, &bank, &there, &list, to);
      if (!others) { list = StationList(); list.set = to; }
      for (int k = 0; k < kNumParts; ++k) if (k != value_.part) for (int p = 0; p < kNumHost; ++p) { int part, q; FromHost(p, &part, &q); if (part == k && IsPartParam(q)) v[p] = all[p]; }
    }
    Remember();
    LetGo(); fx_auto_ = true;
    Apply(v, bank, waves, list, there); if (setups_) Tell("arm");
    bar_ = step_ = 0;
    if (setups_) for (int i = 0; i <= kNumParts; ++i) { own_[i].clear(); base_[i].clear(); }
    own_[slot] = mine ? mine_[item_] : "";
    base_[slot] = mine ? "" : setups_ ? SetupName(item_ - count + 1) : kPresets[Listed(item_ - count)].name;
  }
  void Apply(const std::vector<float>& v, const Bank& bank, const Waves& waves, const StationList& list, const std::shared_ptr<const There>& there) {
    SetThere(there);
    if (!(list == list_)) StoreStations(list);
    for (int i = 0; i < WaveSet::kMax; ++i) if (waves_.at[i] != waves.at[i]) StoreWaves(i, waves.at[i]);
    for (int p = 0; p < kNumHost; ++p) if (p != kTouched) SetHost(p, v[p]);
    for (int i = 0; i < kNumPatterns; ++i) for (int k = 0; k < kNumParts; ++k) if (bank_.at[i][k] != bank.at[i][k]) StoreHere(i, k, bank.at[i][k]);
  }

  // UNDO goes back through what was there before each touch: knobs, steps and presets alike.
  struct Moment { std::vector<float> v; Bank bank; Waves waves; StationList list; std::shared_ptr<const There> there; std::string own[kNumParts + 1], base[kNumParts + 1]; };
  Moment Now() const { Moment m; m.v.assign(value_.all, value_.all + kNumHost); m.v[SEQ_PLAY] = m.v[FX_SEED] = m.v[HostIndex(0, FX2_SEED)] = m.v[kTouched] = 0; m.bank = bank_; m.waves = waves_; m.list = list_; m.there = there_; for (int i = 0; i <= kNumParts; ++i) { m.own[i] = own_[i]; m.base[i] = base_[i]; } return m; }
  // Music programs send values back slightly rounded.
  static bool Same(const Moment& a, const Moment& b) {
    if (a.v.size() != b.v.size() || !(a.list == b.list)) return false;
    if (a.there != b.there && (!a.there || !b.there || WriteThere(*a.there) != WriteThere(*b.there))) return false;
    for (int i = 0; i < kNumHost; ++i) if (a.v[i] != b.v[i]) { int part, p; FromHost(i, &part, &p); if (fabsf(a.v[i] - b.v[i]) > 1e-4f * (kParams[p].max - kParams[p].min)) return false; }
    for (int i = 0; i < WaveSet::kMax; ++i) {
      const auto &p = a.waves.at[i], &q = b.waves.at[i];
      if (p != q && (!p || !q || p->name != q->name || p->raw != q->raw)) return false;
    }
    for (int i = 0; i < kNumPatterns; ++i) for (int k = 0; k < kNumParts; ++k) {
      const auto &p = a.bank.at[i][k], &q = b.bank.at[i][k];
      if (p != q && (!p || !q || WritePattern(*p) != WritePattern(*q))) return false;
    }
    return true;
  }
  int At() const { return int(past_.size()); }
  void Remember() {
    Moment m = Now();
    if (!past_.empty() && Same(past_.back(), m)) return;
    past_.push_back(std::move(m));
    if (past_.size() > 100) past_.erase(past_.begin());
  }
  void Back() {
    const Moment m = Now();
    while (!past_.empty() && Same(past_.back(), m)) past_.pop_back();
    if (past_.empty()) { Say("NOTHING TO UNDO"); return; }
    std::vector<Moment> ahead = std::move(ahead_);
    const Moment to = past_.back(); past_.pop_back();
    Recall(to);
    ahead.push_back(m); ahead_ = std::move(ahead);
    Say("UNDONE");
  }
  void Forward() {
    if (ahead_.empty()) return;
    std::vector<Moment> ahead = std::move(ahead_);
    past_.push_back(Now());
    const Moment to = ahead.back(); ahead.pop_back();
    Recall(to); ahead_ = std::move(ahead);
  }
  void Recall(const Moment& m) {
    std::vector<float> v = m.v;
    off_.step = NONE;
    v[SEQ_PLAY] = value_.all[SEQ_PLAY]; v[FX_SEED] = value_.all[FX_SEED]; v[HostIndex(0, FX2_SEED)] = value_.all[HostIndex(0, FX2_SEED)];
    Apply(v, m.bank, m.waves, m.list, m.there);
    for (int k = 0; k <= kNumParts; ++k) { own_[k] = m.own[k]; base_[k] = m.base[k]; }
    if (section_ == S_SOUNDS) { const int page = page_; Refresh(); page_ = page; }
    for (auto i = holds_.begin(); i != holds_.end();) if (*i >= Pat().length) i = holds_.erase(i); else ++i;
    if (hold_ >= 0 && !holds_.count(hold_)) { if (holds_.empty()) LetGo(); else hold_ = *holds_.begin(); }
    if (row_ >= LOCKS) row_ = SLOTS;
    lock_to_ = NONE; bar_ = std::min(bar_, (Pat().length - 1) / 16);
  }

  void Save() {
    const std::string name = Mine(name_) >= 0 ? name_ : CleanName(name_);      // a name that is a file already is fine as it is
    const int old = Mine(name);
    if (name.empty()) { Say("NAME REQUIRED"); return; }
    if (old >= 0 && !confirm_) { confirm_ = true; Say("OVERWRITE? PRESS AGAIN"); return; }
    confirm_ = false;
    const std::string file = old >= 0 ? mine_[old] : name;
    // A sound: the one of the end that is nearer. A setup has both ends.
    std::vector<float> v(value_.all, value_.all + kNumHost);
    if (!setups_ && there_ && value_.x >= .5f) for (int i = 0; i < kNumSound; ++i) { const int p = SoundParam(i), h = HostIndex(value_.part, p); if (value_.End(value_.part, p) != Values::HERE) v[h] = there_->v[h]; }
    if (!library::Write(Kind(), file, setups_ ? WriteSetup(v.data(), bank_, waves_, list_) + (there_ ? WriteThere(*there_) : "") : WriteSound(v.data(), value_.part, list_))) { Say("NOT SAVED: WRITE ERROR"); return; }
    own_[Slot()] = file; base_[Slot()].clear();
    Refresh();
    page_ = 1;                   // the computer keyboard plays again
    saved_until_ = Clock() + 2.5; message_ = NULL;
    if (open_) { ReadEntries(setups_); kind_ = setups_; world_[kind_] = "USER"; Show("", false); ToWorldOf(kind_); }
  }
  void Say(const char* s) { message_ = s; }
  static double Clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

  void PresetDisplay(float x0, float x1, float y) {
    const float* const x = display_x_;
    char right[64] = "", t[48];
    const char* const kind = setups_ ? "SETUP" : "SOUND";
    const bool saved = Clock() < saved_until_;
    Right(right, sizeof(right));
    if (message_) {}
    else if (page_ == 0) snprintf(right, sizeof(right), "PRESS KNOB 4 = STORE");
    else if (page_ == 2) snprintf(right, sizeof(right), "%s", !there_ ? "TO = STATE AT 100 %" : value_.x <= 0 ? "START STATE" : value_.x >= 1 ? "END STATE" : "INTERPOLATED");
    else if (page_ == 1 && !saved && setups_) snprintf(right, sizeof(right), "REPLACES ALL PARTS");
    Head(Title(), right, y, 121.4f, 3.2f, kText, true);
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    if (page_ == 2) { FrameDisplay(x0, x1, y); return; }
    if (page_ == 3) {
      static const char* const what[3] = { "KEY MOVES BY FIFTHS, ONE NOTE AT A TIME", "BOTH STATES SLIDE TO A COMMON PITCH", "PITCHES OF BOTH STATES UNCHANGED" };
      const int i = int(value_[FRAME_TUNING]);
      Text(x[0], 127.1f + y, "TUNING", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[0], 132.1f + y, i == TUNING_IN_KEY ? "IN KEY" : i == TUNING_TAPE ? "TAPE" : "OFF", 3.3f, kText, ALIGN_CENTER, "600");
      Text(x1, 132.1f + y, what[i], 2.6f, kText, ALIGN_RIGHT, "600");
      return;
    }
    if (page_ == 4) {
      Text(x[0], 127.1f + y, "PRESS", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[0], 132.1f + y, "OPEN", 3.3f, kText, ALIGN_CENTER, "600");
      std::string f = library::Folder();
      if (f.size() > 38) f = "..." + f.substr(f.size() - 35);
      Text(x1, 132.1f + y, f.c_str(), 2.6f, kText, ALIGN_RIGHT, "600");
      return;
    }
    if (saved) {          // nobody should have to wonder
      Box(x0, 125.2f + y, 73, 10.4f, 1, kText);
      snprintf(t, sizeof(t), "SAVED:  %.32s", own_[Slot()].c_str());
      Text(.5f * (x0 + x1), 131.9f + y, t, 4.2f, Color(12, 12, 12), ALIGN_CENTER, "600");
      return;
    }
    Text(x[0], 127.1f + y, "WHAT", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[0], 132.1f + y, kind, 3.3f, kText, ALIGN_CENTER, "600");
    const float middle = .5f * (x[1] + x[2]);
    if (page_ == 0) {
      Text(x[1], 127.1f + y, "CURSOR", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[2], 127.1f + y, "LETTER", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 127.1f + y, "STORE AS", 2.4f, kDim, ALIGN_CENTER, "600");
      const int at = Mine(name_);
      if (at >= 0) snprintf(t, sizeof(t), "%d/%d", at + 1, int(mine_.size())); else snprintf(t, sizeof(t), "NEW");
      Text(x[3], 132.1f + y, t, 3.3f, kText, ALIGN_CENTER, "600");
      // The name with a line under the letter that the knob changes.
      const std::string s = name_.substr(0, 40);
      const float size = Fit(s, 3.6f, 37), width = Width(s), start = middle - .5f * width;
      Text(start, 132.1f + y, s.c_str(), size, kText, ALIGN_LEFT, "600");
      const bool inside = place_ < int(s.size());
      const float a = start + (inside ? Width(s.substr(0, place_)) : width), b = inside ? start + Width(s.substr(0, place_ + 1)) : a + 2;
      beginPath(); rect(a, 134.6f + y, std::max(.8f, b - a), .45f); fillColor(kText); fill();
    } else {
      const int count = int(mine_.size()), factory = Items(LIST) - count;
      std::string s = "Turn to choose";
      if (item_ < 0) snprintf(t, sizeof(t), "%d USER, %d FACTORY", count, factory);
      else if (item_ < count) { snprintf(t, sizeof(t), "USER %d/%d", item_ + 1, count); s = mine_[item_]; }
      else if (setups_) { snprintf(t, sizeof(t), "FACTORY %d/%d", item_ - count + 1, factory); s = SetupName(item_ - count + 1); }
      else { const int at = item_ - count, w = WorldOf(at), from = WorldFirst(w); snprintf(t, sizeof(t), "%s  %d/%d", WorldName(w), at - from + 1, WorldFirst(w + 1) - from); s = kPresets[Listed(at)].name; }
      Text(middle, 127.1f + y, t, 2.4f, kDim, ALIGN_CENTER, "600");
      Text(middle, 132.1f + y, s.c_str(), Fit(s, 3.6f, 37), kText, ALIGN_CENTER, "600");
      const int back = int(ahead_.size());
      if (back) snprintf(t, sizeof(t), "%d STEPS", back); else snprintf(t, sizeof(t), past_.empty() ? "-" : "PRESS");
      Text(x[3], 127.1f + y, "UNDO", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 132.1f + y, t, 3.3f, kText, ALIGN_CENTER, "600");
    }
  }
  // What is at both ends, and where the instrument is between them.
  void FrameDisplay(float x0, float x1, float y) {
    const float* const x = display_x_;
    char t[32]; const int slot = Slot();
    static const char* const names[4] = { "WHAT", "TO", "FRAME", "STEPS" };
    for (int i = 0; i < 4; ++i) Text(x[i], 127.1f + y, names[i], 2.4f, kDim, ALIGN_CENTER, "600");
    Text(x[0], 131.2f + y, setups_ ? "SETUP" : "SOUND", 3.3f, kText, ALIGN_CENTER, "600");
    std::string to = there_ ? there_->name[slot] : ""; if (to.empty()) to = there_ && there_->whole && !setups_ ? "as setup" : "-";
    Text(x[1], 131.2f + y, to.c_str(), Fit(to, 3.3f, 19), kText, ALIGN_CENTER, "600");
    snprintf(t, sizeof(t), "%.0f %%", 100 * value_[FRAME]); Text(x[2], 131.2f + y, t, 3.3f, kText, ALIGN_CENTER, "600");
    Text(x[3], 131.2f + y, there_ && !there_->whole ? "-" : value_.steps ? "MORPH" : "FIXED", 3.0f, kText, ALIGN_CENTER, "600");
    const float a = x0, b = x1, at = a + (b - a) * value_.x;
    beginPath(); rect(a, 134.3f + y, b - a, .25f); fillColor(kLine); fill();
    if (!there_) return;
    beginPath(); rect(a, 134.1f + y, at - a, .65f); fillColor(kText); fill();
    beginPath(); rect(std::max(a, at - .45f), 133.2f + y, .9f, 2.4f); fillColor(kText); fill();
  }
  float Width(const std::string& s) { Rectangle<float> box; return s.empty() ? 0 : textBounds(0, 0, s.c_str(), NULL, box); }
  float Fit(const std::string& s, float size, float room) {
    fontFace("600"); fontSize(size * 1.2f); textAlign(ALIGN_LEFT | ALIGN_BASELINE);
    const float w = Width(s);
    if (w > room) { size *= room / w; fontSize(size * 1.2f); }
    return size;
  }

  // Text from the computer keyboard, also inside a music program while a name is being written.
  bool NameKey(uint key) {
    if (!Naming()) return false;
    if (key != kKeyEnter) confirm_ = false;
    message_ = NULL;
    if (key == kKeyEnter) Save();
    else if (key == kKeyEscape) { section_ = S_STEPS; page_ = 0; }
    else if (key == kKeyBackspace && !Echo(key)) { Plain(); if (!typed_) { name_.clear(); place_ = 0; } else if (place_ > 0 && place_ <= int(name_.size())) name_.erase(--place_, 1); typed_ = true; }
    else if (key == kKeyDelete && !Echo(key)) { Plain(); if (place_ < int(name_.size())) name_.erase(place_, 1); typed_ = true; }
    else if (key == kKeyLeft) { place_ = std::max(0, place_ - 1); typed_ = true; }
    else if (key == kKeyRight) { place_ = std::min(std::min(kMaxName - 1, int(name_.size())), place_ + 1); typed_ = true; }
    else return key >= 32 && key < 127 && (key != 32 || typed_);      // the letter itself comes as text. Space first: play
    repaint();
    return true;
  }
  // Some music programs send a key twice, directly and through the plugin interface.
  bool Echo(uint key) { const double t = Clock(); const bool echo = key == echo_key_ && t - echo_time_ < .012; echo_key_ = key; echo_time_ = t; return echo; }
  bool onCharacterInput(const CharacterInputEvent& ev) override {
    const uint c = ev.character;
    if (field_) return !(ev.mod & (kModifierControl | kModifierSuper)) && BrowserText(c);
    if (!Naming() || c < 32 || c > 126 || (c == 32 && !typed_) || !strchr(kLetters, int(c)) || Echo(c)) return false;
    if (ev.mod & (kModifierControl | kModifierSuper)) return false;
    Plain();
    if (!typed_) { name_.clear(); place_ = 0; typed_ = true; }        // the first letter replaces the suggestion
    if (name_.size() < size_t(kMaxName)) { place_ = std::min(place_, int(name_.size())); name_.insert(size_t(place_++), 1, char(c)); }
    confirm_ = false; message_ = NULL;
    repaint();
    return true;
  }

  // ---- the browser: a strip above the panel, always there, and a drawer that unfolds from it ----
  // In millimetres of the panel, so above its top edge everything is negative. Where the music program does not make the window
  // higher, the drawer lies over the top of the panel instead.
  static constexpr float kStrip = 8, kDrawer = 47, kRow = 4.05f;
  enum { LINES_OF_LIST = 9, COLUMNS_OF_LIST = 3 };
  struct Module { std::string label, value, key; };                    // key: what the search looks for when it is clicked. Empty: nothing
  struct Listing {
    bool mine; int at; std::string name, world;                        // at: the place in the factory's list. Your own are found by name
    bool known = false; std::vector<Module> modules; std::string words, about;       // filled in later: see Know
  };
  struct Zone { float x, y, w, h; int what, i; std::string text; };      // what can be clicked, as it was drawn. The last one on top
  enum { Z_TOGGLE, Z_BACK, Z_ON, Z_REVERT, Z_INIT, Z_KIND, Z_WORLD, Z_FIND, Z_CLEAR, Z_ENTRY, Z_STAR, Z_MODULE, Z_RENAME, Z_NAME, Z_DELETE };
  enum { NO_FIELD, FIND, NEW_NAME };

  static std::string Capitals(std::string s) { for (char& c : s) c = char(toupper((unsigned char)c)); return s; }
  void ReadEntries(int kind) {
    std::vector<Listing>& all = entries_[kind];
    std::vector<Listing> v;
    for (const std::string& n : library::List(kind ? library::SETUP : library::SOUND)) { Listing e; e.mine = true; e.at = -1; e.name = n; e.world = "USER"; v.push_back(e); }
    if (all.empty()) {
      std::vector<Listing> f;
      if (kind) for (int i = 1; i < NumSetups(); ++i) { Listing e; e.mine = false; e.at = i - 1; e.name = SetupName(i); e.world = "SETUPS"; f.push_back(e); }
      else for (int i = 0; i < NumListed(); ++i) { Listing e; e.mine = false; e.at = i; e.name = kPresets[Listed(i)].name; e.world = WorldName(WorldOf(i)); f.push_back(e); }
      for (Listing& e : f) Know(kind, &e);      // some milliseconds, once
      v.insert(v.end(), f.begin(), f.end());
    }
    else for (Listing& e : all) if (!e.mine) v.push_back(std::move(e));
    all.swap(v);
  }
  // The modules on the way of the sound, read from its values.
  static std::string OscOf(const float* v, int part, bool b, const StationList& list, std::string* key) {
    const int radio = int(v[HostIndex(part, b ? OSC_B_RADIO : OSC_A_RADIO)]);
    if (IsRadio(radio)) {
      const int i = StationSet::Place(v[HostIndex(part, b ? OSC_B_HARMONICS : OSC_A_HARMONICS)], list.Count());
      std::string s = list.files.empty() ? BuiltInName(i, list.set) : i >= 0 && i < int(list.files.size()) ? Stem(list.files[i]) : "";
      *key = s.empty() ? "WAV PLAYER" : s = Capitals(s);
      return s.empty() ? "WAV PLAYER" : std::string("WAV PLAYER") + ": " + s;
    }
    char t[32] = "";
    FormatParam(radio ? (b ? OSC_B_RADIO : OSC_A_RADIO) : b ? OSC_B_MODEL : OSC_A_MODEL, v[HostIndex(part, radio ? (b ? OSC_B_RADIO : OSC_A_RADIO) : b ? OSC_B_MODEL : OSC_A_MODEL)], t, sizeof(t));
    *key = t;
    return IsPiano(float(radio)) ? std::string("PIANO") + ": " + t : t;
  }
  static std::string EffectOf(float type, float program) {
    int g = int(program);
    if (FxIsEmpty(type, program)) return "";
    if (int(type) == FX_ODDCOAST && g == FX_REWIND) return Named(FX_PROGRAM, FX_REWIND);
    if (int(type) == FX_WORN) g = g == worn::RECORDS ? int(worn::ROUGHS) : g == worn::JUNKS ? int(worn::WRECKS) : g;
    for (int place = 0; place < 2; ++place) for (const FxChoice& c : FxChoices(place)) if (c.type == int(type) && (c.type == FX_WORN ? g == c.first : c.type != FX_ODDCOAST || (g >= c.first && g < c.first + c.kinds))) return c.name;
    return "";
  }
  void Know(int kind, Listing* e) {
    if (e->known) return;
    e->known = true;
    std::vector<float> v(kNumHost); StationList list; std::string text;
    for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); v[i] = DefaultOf(part, p); }
    bool good = true;
    if (e->mine) {
      Bank bank;
      good = library::Read(kind ? library::SETUP : library::SOUND, e->name, &text) && (kind ? ReadSetup(text, v.data(), &bank, nullptr, &list) : ReadSound(text, 0, v.data(), &list));
    }
    else if (kind) { Bank bank; There end; LoadSetup(e->at + 1, v.data(), &bank, &end); list.set = SetupStations(e->at + 1); if (!end.empty()) e->world = "FRAME"; }
    else { LoadListed(e->at, 0, v.data()); list.set = StationsOfListed(e->at, 0, v.data()); }
    auto Add = [&](const std::string& label, const std::string& value, const std::string& key) { e->modules.push_back({ label, value, key }); };
    if (!good) { e->about = "READ ERROR"; e->words = Capitals(e->name); return; }
    int voices = 0, parts = 0;
    std::string words;
    for (int k = 0; k < (kind ? int(kNumParts) : 1); ++k) {
      auto Of = [&](int p) { return v[HostIndex(k, p)]; };
      char t[32]; std::string key[2], name[2];
      const int count = int(Of(VOICE_COUNT));
      if (kind && !count) continue;
      voices += count; ++parts;
      const bool rm = fabsf(Of(MUL_AB)) >= .005f;
      for (int b = 0; b < 2; ++b) if (rm || fabsf(Of(b ? MUL_B : MUL_A)) >= .005f) name[b] = OscOf(v.data(), k, b, list, &key[b]);
      std::string body; if (Of(BODY_TYPE) > .5f) { FormatParam(BODY_TYPE, Of(BODY_TYPE), t, sizeof(t)); body = t; }
      if (kind) {
        snprintf(t, sizeof(t), "PART %d, %d %s", k + 1, count, count == 1 ? "VOICE" : "VOICES");
        const std::string first = !key[0].empty() ? key[0] : !key[1].empty() ? key[1] : body;
        Add(t, first.empty() ? "NO OSC" : first, first);
        for (const std::string& s : { name[0], name[1], body }) words += "|" + s;
        if (rm) words += "|RING MOD";
        continue;
      }
      for (int b = 0; b < 2; ++b) if (!name[b].empty()) Add(b ? "OSC B" : "OSC A", name[b], key[b]);
      if (rm) Add("MIX", "RING MOD", "RING MOD");
      if (!body.empty()) Add("RESONATOR", body, body);
      if (Of(VFX_TYPE) > .5f) { FormatParam(VFX_TYPE, Of(VFX_TYPE), t, sizeof(t)); Add("FILTER 2", t, t); }
      FormatParam(AMP_TYPE, Of(AMP_TYPE), t, sizeof(t)); Add("AMP", t, t);
    }
    auto At = [&](int p) { return v[HostIndex(0, p)]; };
    for (int place = 0; place < 2; ++place) {
      const int slot = SlotOfPlace(place, At(FX_TYPE), At(FX_PROGRAM), At(FX2_TYPE), At(FX2_PROGRAM));
      const std::string s = EffectOf(At(slot ? FX2_TYPE : FX_TYPE), At(slot ? FX2_PROGRAM : FX_PROGRAM));
      if (!s.empty()) Add(place ? "FX2" : "FX1", s, s);
    }
    for (const Module& m : e->modules) words += "|" + m.value;
    e->words = Capitals(e->name + "|" + e->world + words + "|");
    if (kind) e->about = std::to_string(parts) + (parts == 1 ? " PART, " : " PARTS, ") + std::to_string(voices) + (voices == 1 ? " VOICE" : " VOICES");
  }
  static std::string FavouriteKey(int kind, const Listing& e) { return std::string(kind ? "setup " : "sound ") + (e.mine ? "user " + e.name : kind ? "factory " + e.name : "factory " + std::to_string(Listed(e.at))); }      // a factory sound can get another name, never another place
  bool Favourite(int kind, const Listing& e) const { return favourites_.count(FavouriteKey(kind, e)) > 0; }
  void SetFavourite(const std::string& key, bool on) {
    favourites_ = library::Favourites();            // another window may have added some
    if (on) favourites_.insert(key); else favourites_.erase(key);
    if (!library::KeepFavourites(favourites_)) note_ = "NOT SAVED: WRITE ERROR";
  }

  bool InWorld(int kind, const Listing& e, const std::string& world) const { return world == "FAVOURITES" ? Favourite(kind, e) : e.world == world; }
  std::vector<std::string> Worlds(int kind) const {
    std::vector<std::string> v = { "FAVOURITES", "USER" };
    for (const Listing& e : entries_[kind]) if (std::find(v.begin(), v.end(), e.world) == v.end()) v.push_back(e.world);
    return v;
  }
  // What the middle shows: a collection, or what the search finds in all of them.
  std::vector<int> Found() {
    std::vector<int> r;
    std::vector<Listing>& all = entries_[kind_];
    const std::string q = Capitals(find_);
    for (size_t i = 0; i < all.size(); ++i) {
      bool yes = true;
      if (q.find_first_not_of(' ') == std::string::npos) yes = InWorld(kind_, all[i], world_[kind_]);
      else if (whole_) yes = all[i].words.find("|" + q + "|") != std::string::npos || all[i].words.find(": " + q + "|") != std::string::npos;
      else for (size_t a = 0; yes && (a = q.find_first_not_of(' ', a)) != std::string::npos;) { const size_t b = std::min(q.find(' ', a), q.size()); yes = (all[i].known ? all[i].words : Capitals(all[i].name + "|USER")).find(q.substr(a, b - a)) != std::string::npos; a = b; }
      if (yes) r.push_back(int(i));
    }
    return r;
  }
  // The preset that plays: in the part on the panel, or else the setup.
  int KindShown() const { return Named(value_.part).empty() && !Named(kNumParts).empty(); }
  const std::string& Named(int slot) const { return own_[slot].empty() ? base_[slot] : own_[slot]; }
  int Current(int kind) const {
    const int slot = kind ? int(kNumParts) : value_.part;
    const std::vector<Listing>& all = entries_[kind];
    for (size_t i = 0; i < all.size(); ++i) if (all[i].mine ? SameName(all[i].name, own_[slot]) : own_[slot].empty() && all[i].name == base_[slot]) return int(i);
    return -1;
  }
  void LoadEntry(int kind, int i) {
    const Listing e = entries_[kind][i];
    note_.clear(); sure_ = false; message_ = NULL;
    if (open_ && !changed_) { before_ = Now(); changed_ = true; }
    setups_ = kind; Refresh();
    item_ = e.mine ? Mine(e.name) : int(mine_.size()) + e.at;
    if (item_ < 0) { note_ = "READ ERROR"; ReadEntries(kind); return; }
    LoadItem(); Suggest();
  }
  void StepEntry(int by) {
    const int kind = open_ ? kind_ : KindShown();
    if (entries_[kind].empty() || !open_) ReadEntries(kind);
    std::vector<int> v;
    if (open_) v = Found(); else for (size_t i = 0; i < entries_[kind].size(); ++i) v.push_back(int(i));
    if (v.empty()) return;
    const int n = int(v.size()), now = int(std::find(v.begin(), v.end(), Current(kind)) - v.begin()), to = now == n ? by > 0 ? 0 : n - 1 : (now + by + n) % n;
    LoadEntry(kind, v[to]);
    const int column = to / LINES_OF_LIST;
    if (column < column_) column_ = column; else if (column >= column_ + COLUMNS_OF_LIST) column_ = column - COLUMNS_OF_LIST + 1;
  }

  float Above() const { return kStrip + (open_ ? kDrawer : 0); }
  void Constrain() { setGeometryConstraints(830, uint(lrintf(830 * (panel::kHeight + Above()) / panel::kWidth)), true); }
  void OpenBrowser(bool on) {
    if (on == open_) return;
    const double was = getWidth();
    open_ = on; Field(NO_FIELD); note_.clear(); sure_ = false; zones_.clear(); tip_ = NULL; tip_key_.clear(); tip_open_ = false;
    if (on) {
      kind_ = KindShown();
      favourites_ = library::Favourites();
      ReadEntries(0); ReadEntries(1);
      if (!inited_ || !Same(after_, Now())) { changed_ = inited_ = false; before_ = Moment(); }
      find_.clear();
      for (int k = 0; k < 2; ++k) ToWorldOf(k);
      closed_ = was;
    }
    else if (inited_ && !Same(after_, Now())) changed_ = inited_ = false;
    double w = on || fabs(was - opened_to_) > 8 ? was : closed_, screen_w, screen_h;      // back to what it was, if nobody has changed it since
    const double tall = (panel::kHeight + Above()) / panel::kWidth;
    if (on && ScreenSize(&screen_w, &screen_h)) w = std::max(830.0, std::min(w, .92 * screen_h / tall));
    const int higher = int(w * tall) - int(getHeight());
    Constrain();
    // The program without a host can keep the panel where it is, as far as the screen has room above it.
    if (alone_) { const DGL_NAMESPACE::Point<int> at = getWindow().getOffset(); if (on) moved_up_ = std::max(0, std::min(at.getY() - 40, higher)); if (moved_up_) getWindow().setOffset(at.getX(), at.getY() + (on ? -moved_up_ : moved_up_)); }
    setSize(uint(w), uint(lrint(w * tall)));
    if (on) opened_to_ = uint(w);
    repaint();
  }
  void ToWorldOf(int kind) {
    const int i = Current(kind);
    column_ = 0;
    if (i >= 0) { const Listing& e = entries_[kind][i]; if (world_[kind].empty() || !InWorld(kind, e, world_[kind])) world_[kind] = e.world; }
    else if (world_[kind].empty()) world_[kind] = kind ? "SETUPS" : "CLOSE";
    if (kind != kind_ || i < 0) return;
    int n = 0; for (int k = 0; k < i; ++k) n += InWorld(kind, entries_[kind][k], world_[kind]);
    column_ = std::max(0, n / LINES_OF_LIST - COLUMNS_OF_LIST + 1);
  }
  // INIT SOUND: the sound Init on this part, its patterns stay. INIT SETUP: everything as in a new instance. REVERT goes back to what was there just before.
  void Init(bool setup) {
    const Moment was = Now();
    if (!inited_ || !Same(after_, was)) before_ = was;      // pressed twice: still what was there before the first
    const int k = value_.part;
    std::vector<float> v(value_.all, value_.all + kNumHost); Bank bank = bank_; Waves waves = waves_; StationList list = list_; std::shared_ptr<const There> there = there_;
    if (setup) { for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); v[i] = DefaultOf(part, p); } bank = Bank(); waves = Waves(); list = StationList(); there = nullptr; }
    else {
      for (int i = 0; i < NumListed(); ++i) if (!strcmp(kPresets[Listed(i)].name, "Init")) { LoadListed(i, k, v.data()); break; }
      if (there_) {      // at both ends of FRAME
        auto t = std::make_shared<There>(*there_);
        t->name[k].clear();
        if (t->whole) for (int i = 0; i < kNumSound; ++i) { const int h = HostIndex(k, SoundParam(i)); t->v[h] = v[h]; } else t->parts &= ~(1u << k);
        if (t->empty()) there = nullptr; else there = t;
      }
    }
    Remember(); ahead_.clear(); LetGo(); fx_auto_ = true;
    Apply(v, bank, waves, list, there);
    bar_ = step_ = 0;
    if (setup) for (int i = 0; i <= kNumParts; ++i) { own_[i].clear(); base_[i].clear(); }
    own_[setup ? int(kNumParts) : k].clear(); base_[setup ? int(kNumParts) : k] = "Init";
    if (section_ == S_SOUNDS) Refresh();
    after_ = Now(); inited_ = changed_ = true;
    note_.clear(); sure_ = false; message_ = NULL;
    if (open_) { kind_ = setup; Show("", false); ToWorldOf(kind_); }
  }
  void Revert() {
    if (!changed_ || before_.v.empty()) return;
    Remember();
    Recall(before_); ahead_.clear(); changed_ = inited_ = false; kind_ = KindShown(); Show("", false);
    for (int k = 0; k < 2; ++k) ToWorldOf(k);
  }

  // ---- drawing it ----
  bool Over(const Zone& z) const { return mouse_x_ >= z.x && mouse_x_ < z.x + z.w && mouse_y_ >= z.y && mouse_y_ < z.y + z.h; }
  // Returns whether the pointer is there.
  bool Put(float x, float y, float w, float h, int what, int i = 0, const std::string& text = "") { zones_.push_back({ x, y, w, h, what, i, text }); return Over(zones_.back()); }
  void Clipped(float x, float y, float room, const std::string& s, float size, Color c, const char* font) { scissor(x, y - 1.3f * size, room, 1.8f * size); Text(x, y, s.c_str(), size, c, ALIGN_LEFT, font); resetScissor(); }
  void Arrow(float x, float y, float dx, float dy, Color c) { beginPath(); moveTo(x + dx, y + dy); lineTo(x - dx - dy, y - dy + dx); lineTo(x - dx + dy, y - dy - dx); closePath(); fillColor(c); fill(); }
  void Star(float x, float y, bool full, Color c) {
    beginPath();
    for (int i = 0; i < 10; ++i) { const float a = float(M_PI) * i / 5, r = i & 1 ? .55f : 1.25f; if (i) lineTo(x + r * sinf(a), y - r * cosf(a)); else moveTo(x, y - r); }
    closePath();
    if (full) { fillColor(c); fill(); } else { strokeColor(c); strokeWidth(.2f); stroke(); }
  }
  float TextWidth(const std::string& s, float size, const char* font) { fontFace(font); fontSize(size * 1.2f); textAlign(ALIGN_LEFT | ALIGN_BASELINE); return Width(s); }
  // A line of text that is being written, with its end in sight.
  void Writing(float x, float y, float room, const std::string& s, float size, Color c) {
    const float w = s.empty() ? 0 : TextWidth(s, size, "500"), off = std::max(0.0f, w - room + 1);
    scissor(x, y - 1.3f * size, room, 1.8f * size); if (!s.empty()) Text(x - off, y, s.c_str(), size, c, ALIGN_LEFT, "500"); resetScissor();
    if (blink_) Box(x - off + w + .25f, y - size, .3f, size * 1.25f, 0, c);
  }
  void Browser() {
    const Color ink(35, 41, 45), dim(91, 101, 107), white(255, 255, 255), teal(20, 133, 138), field(246, 247, 247), line(155, 163, 168), grey(181, 187, 192), strip(58, 62, 69), yellow(255, 214, 30);
    zones_.clear();
    const float s = cover_ || !open_ ? -kStrip : -kStrip - kDrawer, W = panel::kWidth;
    const int shown = KindShown(), slot = shown ? int(kNumParts) : value_.part;
    char t[64];
    beginPath(); rect(0, s, W, kStrip); fillColor(strip); fill();
    if (shown) snprintf(t, sizeof(t), "SETUP"); else snprintf(t, sizeof(t), "PART %d", value_.part + 1);
    Text(5, s + 5.1f, t, 2.9f, grey, ALIGN_LEFT, "600");
    const std::string& name = Named(slot);
    bool on = Put(17, s, 92, kStrip, Z_TOGGLE);
    Clipped(18, s + 5.3f, 90, name.empty() ? "-" : name, 3.5f, yellow, "600");
    on = Put(110, s, 8, kStrip, Z_BACK); Arrow(114, s + 4, -1.3f, 0, on ? yellow : Color(241, 241, 238));
    on = Put(119, s, 8, kStrip, Z_ON); Arrow(123, s + 4, 1.3f, 0, on ? yellow : Color(241, 241, 238));
    if (changed_ && (open_ || inited_)) { on = Put(130, s, 17, kStrip, Z_REVERT); Text(138.5f, s + 5.1f, "REVERT", 2.9f, on ? yellow : Color(241, 241, 238), ALIGN_CENTER, "600"); }
    for (int i = 0; i < 2; ++i) { const float x = 152 + 26.f * i; on = Put(x, s, 24, kStrip, Z_INIT, i); Text(x + 12, s + 5.1f, i ? "INIT SETUP" : "INIT SOUND", 2.9f, on ? yellow : Color(241, 241, 238), ALIGN_CENTER, "600"); }
    on = Put(W - 29, s, 29, kStrip, Z_TOGGLE); Text(W - 10, s + 5.1f, "BROWSER", 2.9f, on ? yellow : Color(241, 241, 238), ALIGN_RIGHT, "600"); Arrow(W - 6.5f, s + 4, 0, open_ ? 1.1f : -1.1f, on ? yellow : Color(241, 241, 238));
    if (!open_) return;

    const float d = s + kStrip, top = d + 8.4f;
    beginPath(); rect(0, d, W, kDrawer); fillColor(Color(223, 226, 228)); fill();
    beginPath(); rect(0, d + kDrawer - .5f, W, .5f); rect(77, d, .2f, kDrawer); rect(287, d, .2f, kDrawer); fillColor(line); fill();
    const std::vector<Listing>& all = entries_[kind_];
    const int now = Current(kind_);
    const bool searching = find_.find_first_not_of(' ') != std::string::npos;
    // Left: what kind, and the collections.
    for (int k = 0; k < 2; ++k) {
      const float x = 3 + 17.5f * k; on = Put(x, d + 1.8f, 16.5f, 5.2f, Z_KIND, k);
      if (k == kind_) Box(x, d + 1.8f, 16.5f, 5.2f, 2.6f, Color(43, 48, 52)); else if (on) Box(x, d + 1.8f, 16.5f, 5.2f, 2.6f, Color(207, 212, 215));
      Text(x + 8.25f, d + 5.4f, k ? "SETUPS" : "SOUNDS", 2.9f, k == kind_ ? white : ink, ALIGN_CENTER, "600");
    }
    const std::vector<std::string> worlds = Worlds(kind_);
    const int lines = std::max(int(LINES_OF_LIST), int(worlds.size() + 1) / 2); const float step = kRow * LINES_OF_LIST / lines;
    for (size_t i = 0; i < worlds.size(); ++i) {
      const float x = 3 + 36.5f * (int(i) / lines), y = top + step * (int(i) % lines);
      const bool is = !searching && worlds[i] == world_[kind_];
      on = Put(x, y, 34.5f, step, Z_WORLD, 0, worlds[i]);
      if (is || on) Box(x, y, 34.5f, step, .8f, is ? teal : Color(207, 212, 215));
      int n = 0; for (const Listing& e : all) n += InWorld(kind_, e, worlds[i]);
      Text(x + 1.2f, y + .5f * step + 1.05f, worlds[i].c_str(), 2.95f, is ? white : ink, ALIGN_LEFT, "500");
      Text(x + 33.3f, y + .5f * step + .9f, std::to_string(n).c_str(), 2.4f, is ? white : dim, ALIGN_RIGHT, "500");
    }
    // The middle: the search and the names.
    Put(80, d + 1.8f, 190, 5.2f, Z_FIND);
    Box(80, d + 1.8f, 190, 5.2f, .8f, field_ == FIND ? teal : line); Box(80.2f, d + 2, 189.6f, 4.8f, .7f, field);
    if (field_ == FIND) Writing(81.8f, d + 5.35f, 180, find_, 2.9f, ink); else Clipped(81.8f, d + 5.35f, 180, find_.empty() ? "Search name or module" : find_, 2.9f, find_.empty() ? dim : ink, "500");
    if (!find_.empty()) { on = Put(264, d + 1.8f, 6, 5.2f, Z_CLEAR); beginPath(); moveTo(266.2f, d + 3.4f); lineTo(268.2f, d + 5.4f); moveTo(268.2f, d + 3.4f); lineTo(266.2f, d + 5.4f); strokeColor(on ? ink : dim); strokeWidth(.35f); stroke(); }
    const std::vector<int> v = Found();
    const int count = int(v.size()), columns = (count + LINES_OF_LIST - 1) / LINES_OF_LIST;
    column_ = std::max(0, std::min(column_, columns - COLUMNS_OF_LIST));
    Text(284.5f, d + 5.35f, std::to_string(count).c_str(), 2.9f, ink, ALIGN_RIGHT, "600");
    if (!count) Text(81.2f, top + 3, searching ? "No match" : world_[kind_] == "FAVOURITES" ? "Click the star beside a name" : "SAVE stores here", 2.95f, dim, ALIGN_LEFT, "500");
    for (int i = column_ * LINES_OF_LIST; i < count && i < (column_ + COLUMNS_OF_LIST) * LINES_OF_LIST; ++i) {
      const Listing& e = all[v[i]];
      const float x = 80 + 68.7f * (i / LINES_OF_LIST - column_), y = top + kRow * (i % LINES_OF_LIST), w = 66.8f;
      const bool is = v[i] == now, star = Favourite(kind_, e);
      on = Put(x, y, w, kRow, Z_ENTRY, v[i]);
      if (is || on) Box(x, y, w, kRow, .8f, is ? teal : Color(207, 212, 215));
      on = Put(x, y, 4.6f, kRow, Z_STAR, v[i]);
      Star(x + 2.6f, y + 2.05f, star, is ? white : star || on ? Color(200, 104, 20) : Color(150, 158, 163));
      const float more = searching ? TextWidth(e.world, 2.2f, "500") + 2 : 0;
      Clipped(x + 5.2f, y + 3.05f, w - 6 - more, e.name, 3, is ? white : ink, "500");
      if (searching) Text(x + w - 1.2f, y + 2.95f, e.world.c_str(), 2.2f, is ? white : dim, ALIGN_RIGHT, "500");
    }
    if (columns > COLUMNS_OF_LIST) { const float w = 204.2f; Box(80, d + 45.3f, w, .6f, .3f, Color(200, 205, 208)); Box(80 + w * column_ / columns, d + 45.3f, w * COLUMNS_OF_LIST / columns, .6f, .3f, dim); }
    // Right: what the chosen one is made of.
    const float x0 = 290, x1 = W - 4;
    if (now < 0) { Text(x0, d + 6, kind_ ? Named(kNumParts) == "Init" ? "Init" : "No setup loaded" : "No sound loaded", 3.2f, dim, ALIGN_LEFT, "500"); if (!note_.empty()) Text(x0, d + 43.8f, note_.c_str(), 2.7f, note_[0] == 'M' ? dim : Color(176, 42, 36), ALIGN_LEFT, "600"); return; }
    Know(kind_, &entries_[kind_][now]);
    const Listing& e = all[now];
    if (field_ == NEW_NAME) { Put(x0, d + 1.8f, x1 - x0, 6.4f, Z_NAME); Box(x0, d + 1.8f, x1 - x0, 6.4f, .8f, teal); Box(x0 + .2f, d + 2, x1 - x0 - .4f, 6, .7f, field); Writing(x0 + 1.4f, d + 6.3f, x1 - x0 - 3, new_name_, 3.7f, ink); }
    else Clipped(x0, d + 6.4f, x1 - x0, e.name, 4.2f, ink, "600");
    Text(x0, d + 11.6f, (e.world + (e.about.empty() ? "" : "   " + e.about)).c_str(), 2.6f, dim, ALIGN_LEFT, "500");
    float x = x0, y = d + 14.4f;
    for (const Module& m : e.modules) {
      const float w = std::max(TextWidth(m.label, 2.1f, "500"), TextWidth(m.value, 2.95f, "600")) + 3, h = 8.2f;
      if (x > x0 && x + w > x1) { x = x0; y += h + 1.2f; }
      on = !m.key.empty() && Put(x, y, w, h, Z_MODULE, 0, m.key);
      Box(x, y, w, h, .8f, on ? teal : line); Box(x + .2f, y + .2f, w - .4f, h - .4f, .7f, on ? white : field);
      Text(x + 1.5f, y + 3.1f, m.label.c_str(), 2.1f, dim, ALIGN_LEFT, "500"); Text(x + 1.5f, y + 6.6f, m.value.c_str(), 2.95f, ink, ALIGN_LEFT, "600");
      x += w + 1;
    }
    if (e.mine) {
      on = Put(x0 - 1, d + 40, 16, 5.4f, Z_RENAME); Text(x0, d + 43.8f, field_ == NEW_NAME ? "STORE" : "RENAME", 2.7f, on ? teal : ink, ALIGN_LEFT, "600");
      on = Put(x0 + 17, d + 40, 32, 5.4f, Z_DELETE); Text(x0 + 18, d + 43.8f, sure_ ? "DELETE? CLICK AGAIN" : "DELETE", 2.7f, sure_ ? Color(176, 42, 36) : on ? teal : ink, ALIGN_LEFT, "600");
    }
    if (!note_.empty()) Text(x1, d + 43.8f, note_.c_str(), 2.7f, Color(176, 42, 36), ALIGN_RIGHT, "600");
  }

  // ---- using it ----
  bool OnBrowser(float y) const { return y < (cover_ ? kDrawer : 0); }
  void Field(int f) { if (f && !field_) ReleaseAll(); field_ = f; }
  void Show(const std::string& q, bool whole) { find_ = q; whole_ = whole; column_ = 0; }
  bool ClickBrowser(float x, float y) {
    if (!OnBrowser(y)) { Field(NO_FIELD); sure_ = false; return false; }
    mouse_x_ = x; mouse_y_ = y;
    const Zone* hit = NULL; for (const Zone& z : zones_) if (Over(z)) hit = &z;
    if (!hit) { Field(NO_FIELD); sure_ = false; return true; }
    const Zone z = *hit;
    if (z.what != Z_DELETE) { sure_ = false; note_.clear(); }
    if (z.what != Z_FIND && z.what != Z_CLEAR && z.what != Z_NAME && z.what != Z_RENAME) Field(NO_FIELD);
    switch (z.what) {
      case Z_TOGGLE: OpenBrowser(!open_); break;
      case Z_BACK: StepEntry(-1); break;
      case Z_ON: StepEntry(1); break;
      case Z_REVERT: Revert(); break;
      case Z_INIT: Init(z.i != 0); break;
      case Z_KIND: if (kind_ != z.i) { kind_ = z.i; Show("", false); ToWorldOf(kind_); } break;
      case Z_WORLD: world_[kind_] = z.text; Show("", false); break;
      case Z_FIND: Field(FIND); break;
      case Z_CLEAR: Show("", false); break;
      case Z_ENTRY: LoadEntry(kind_, z.i); break;
      case Z_STAR: { const Listing& e = entries_[kind_][z.i]; SetFavourite(FavouriteKey(kind_, e), !Favourite(kind_, e)); break; }
      case Z_MODULE: Show(z.text, true); break;
      case Z_RENAME: if (field_ == NEW_NAME) Rename(); else if (const int i = Current(kind_); i >= 0) { new_name_ = entries_[kind_][i].name; Field(NEW_NAME); } break;
      case Z_DELETE: if (sure_) Delete(); else sure_ = true; break;
    }
    return true;
  }
  bool ScrollBrowser(float y, float by) {
    if (!OnBrowser(y)) return false;
    scrolled_ += by;
    if (const int n = int(scrolled_)) { scrolled_ -= n; column_ = std::max(0, column_ - n); repaint(); }      // drawing finds the end
    return true;
  }
  // Every part that has this preset follows its new name.
  void Renamed(int kind, const std::string& from, const std::string& to) {
    for (int i = kind ? int(kNumParts) : 0; i < (kind ? kNumParts + 1 : int(kNumParts)); ++i) if (SameName(own_[i], from)) own_[i] = to;
    const std::string was = (kind ? "setup user " : "sound user ") + from;
    favourites_ = library::Favourites();
    if (favourites_.count(was)) { SetFavourite(was, false); if (!to.empty()) SetFavourite((kind ? "setup user " : "sound user ") + to, true); }
    ReadEntries(kind); if (setups_ == (kind != 0)) Refresh();
  }
  void Rename() {
    const int i = Current(kind_); const std::string to = CleanName(new_name_);
    if (i < 0 || !entries_[kind_][i].mine) { Field(NO_FIELD); return; }
    const std::string from = entries_[kind_][i].name;
    if (to == from) { Field(NO_FIELD); return; }
    if (to.empty()) { note_ = "NAME REQUIRED"; return; }
    for (const Listing& e : entries_[kind_]) if (e.mine && SameName(e.name, to) && !SameName(from, to)) { note_ = "NAME IN USE"; return; }
    if (!library::Rename(kind_ ? library::SETUP : library::SOUND, from, to)) { note_ = "NOT RENAMED: WRITE ERROR"; return; }
    Field(NO_FIELD); Renamed(kind_, from, to);
  }
  void Delete() {
    const int i = Current(kind_);
    sure_ = false;
    if (i < 0 || !entries_[kind_][i].mine) return;
    const std::string name = entries_[kind_][i].name;
    if (!library::Delete(kind_ ? library::SETUP : library::SOUND, name)) { note_ = "NOT DELETED: WRITE ERROR"; return; }
    Renamed(kind_, name, ""); note_ = "MOVED TO FOLDER DELETED";
  }
  bool BrowserKey(uint key) {
    std::string& s = field_ == FIND ? find_ : new_name_;
    if (field_) {
      if (key == kKeyEnter) { if (field_ == FIND) Field(NO_FIELD); else if (!Echo(key)) Rename(); }
      else if (key == kKeyEscape) { if (field_ == FIND && !find_.empty() && !Echo(key)) Show("", false); else Field(NO_FIELD); }
      else if (key == kKeyBackspace) { if (!Echo(key) && !s.empty()) { while (s.size() > 1 && (s.back() & 0xC0) == 0x80) s.pop_back(); s.pop_back(); whole_ = false; column_ = 0; } }
      else if (field_ == FIND && (key == kKeyUp || key == kKeyDown)) { if (!Echo(key)) StepEntry(key == kKeyUp ? -1 : 1); }
      else return key >= 32 && key < 127;      // the letter itself comes as text
    }
    else if (key == kKeyUp || key == kKeyDown) { if (!Echo(key)) StepEntry(key == kKeyUp ? -1 : 1); }
    else if (key == kKeyEscape) OpenBrowser(false);
    else return false;
    repaint();
    return true;
  }
  bool BrowserText(uint c) {
    if (c < 32 || c > 126 || (field_ == NEW_NAME && !strchr(kLetters, int(c))) || Echo(c)) return false;
    if (field_ == FIND) { if (find_.size() < 60) { if (whole_) find_.clear(); find_ += char(c); whole_ = false; column_ = 0; } }
    else if (new_name_.size() < size_t(kMaxName)) new_name_ += char(c);
    note_.clear(); repaint();
    return true;
  }
  // The names of what is loaded are a part of the song, so that the strip knows them when the window opens again.
  std::string Names() const { std::string s; for (int i = 0; i <= kNumParts; ++i) if (!Named(i).empty()) s += std::to_string(i) + (own_[i].empty() ? " f " : " u ") + Named(i) + "\n"; return s; }
  void ReadNames(const std::string& text) {
    for (int i = 0; i <= kNumParts; ++i) { own_[i].clear(); base_[i].clear(); }
    for (size_t at = 0; at < text.size();) {
      const size_t end = std::min(text.find('\n', at), text.size());
      if (end > at + 4 && text[at] >= '0' && text[at] <= '0' + kNumParts) (text[at + 2] == 'u' ? own_ : base_)[text[at] - '0'] = text.substr(at + 4, end - at - 4);
      at = end + 1;
    }
    names_ = Names();
  }

  // ---- the program without a host opens as it was left ----
  void Session() {
    const Moment m = Now();
    if (session_.v.empty()) {          // the sound engine has read the values already, only the names are missing
      std::string text;
      if (library::ReadSession(&text))
        for (size_t at = 0; !text.compare(at, 5, "#own ") || !text.compare(at, 5, "#fac "); ) {
          const size_t end = text.find('\n', at);
          if (end == std::string::npos || end < at + 7) break;
          const int slot = text[at + 5] - '0';
          if (slot >= 0 && slot <= kNumParts) (text[at + 1] == 'o' ? own_ : base_)[slot] = text.substr(at + 7, end - at - 7);
          at = end + 1;
        }
      session_ = Now();
      return;
    }
    bool same = Same(m, session_);
    for (int i = 0; i <= kNumParts; ++i) same = same && m.own[i] == session_.own[i] && m.base[i] == session_.base[i];
    if (same) return;
    std::string names;
    for (int i = 0; i <= kNumParts; ++i) if (!own_[i].empty()) names += "#own " + std::to_string(i) + " " + own_[i] + "\n";
    for (int i = 0; i <= kNumParts; ++i) if (own_[i].empty() && !base_[i].empty()) names += "#fac " + std::to_string(i) + " " + base_[i] + "\n";      // after the others, where an older version stops reading
    if (library::WriteSession(names + WriteSetup(m.v.data(), m.bank, m.waves, m.list) + (m.there ? WriteThere(*m.there) : ""))) session_ = m;
  }

  // ---- mouse ----
  // Finds the control under the pointer. Returns its parameter, or NONE.
  int Hit(float x, float y, Section* s, bool* slider) const {
    *slider = false;
    for (const panel::Spot& k : panel::kLeds)
      if (hypotf(x - k.x, y - k.y) < 1.7f) { if (!strcmp(k.name, "pan source light")) { *s = S_AMP; return AMP_PAN_SRC; } if (const int d = KnobLight(k.name)) { *s = !strncmp(k.name, "eq ", 3) ? S_EQ : k.name[0] == 'm' ? S_MOD : !strncmp(k.name, "fx ", 3) ? S_FX : S_AMP; return MOVER - d; } }
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      const panel::Knob& k = panel::kKnobs[i];
      if (hypotf(x - k.x, y - k.y) < k.radius + 1.0f) { *s = knob_[i] ? knob_[i]->section : section_; return KnobParam(i); }
    }
    for (int i = 0; i < Count(panel::kSliders); ++i) {
      const panel::Spot& k = panel::kSliders[i];
      if (fabsf(x - k.x) < 3.6f && fabsf(y - k.y) < .5f * panel::kTravel + 3) { *slider = true; *s = slider_[i]->section; return HeldKnob(Patch(slider_[i])); }
    }
    // A value on the display is the knob below it.
    if (OnDisplay(x, y) && !menu_ && (hold_ >= 0 || (section_ != S_MATRIX && !VoiceList() && section_ != S_STEPS)) && !hello_until_) {
      const bool picture = HeldCurve() || (hold_ < 0 && (section_ == S_ENV || section_ == S_MOD || section_ == S_PART || section_ == S_PATTERN || SeqSection()));      // only its bottom line has values
      if (y < panel::kDisplayY + (picture ? 7.2f : -2)) return NONE;
      int near = 0;
      for (int i = 1; i < 4; ++i) if (fabsf(x - display_x_[i]) < fabsf(x - display_x_[near])) near = i;
      if (hold_ < 0 && section_ == S_SOUNDS && page_ == 1 && (near == 1 || near == 2)) near = !setups_ && item_ >= 0 && y < panel::kDisplayY + 2 ? 2 : 1;      // the collection is the line above the name
      if (hold_ < 0 && section_ == S_SOUNDS && ((page_ == 0 && (near == 1 || near == 2)) || (page_ >= 3 && near))) return NONE;
      for (int i = 0; i < Count(panel::kKnobs); ++i) if (!strncmp(panel::kKnobs[i].name, "display knob ", 13) && panel::kKnobs[i].name[13] == '1' + near) return KnobParam(i);
    }
    return NONE;
  }
  // Another section leaves SOURCE, but its lights stay.
  void Hello() { acts_until_ = slots_until_ = 0; if (hello_until_) { hello_until_ = 0; repaint(); } }
  void Touch(int p) { shown_ = p; Freshen(); if (SeqHome(p) != NUM_SECTIONS) { if (p != turned_) all_bars_ = false; turned_ = p; } if (hold_ >= 0 && p <= LOCKV && p > LOCKR && !(lock_to_ == CHAIN_CHANCE && Target(p) == CHAIN_ELSE)) lock_to_ = Target(p); }
  void Show(Section s) { if (s != section_) { picking_ = NONE; all_bars_ = false; section_ = s; page_ = 0; patch_ = false; } }

  bool onMouse(const MouseEvent& ev) override {
    if (ev.press) { Hello(); help_[0] = 0; }
    const float x = PanelX(ev.pos.getX()), y = PanelY(ev.pos.getY());
    if (ev.press && (ev.button == kMouseButtonLeft || ev.button == kMouseButtonRight) && ClickBrowser(x, y)) { repaint(); return true; }
    if (ev.press && OnTable(x, y)) { if (ev.button == kMouseButtonLeft) ClickTable(); repaint(); return true; }
    if (!ev.press) {
      if (seed_down_) { seed_down_ = false; Set(FX_SEED, 0); Edit(FX_SEED, false); if (Clock() - seed_time_ >= 1.5) seed_runs_ = true; Sync(); message_ = Worn() && WornGroup() == worn::ECHOES ? "TRIG: FEEDBACK RESTORED" : Space() ? Misty() ? "TRIG: CLEARED" : Silty() ? "TRIG: CLEARED" : "TRIG: CLEARED" : Oddcoast() ? "TRIG: RETRIGGERED" : DustySprings() ? "TRIG: IMPULSE" : Worn() ? (worn::Turns(WornGroup()) ? "TRIG: BRAKE RELEASED" : WornGroup() == worn::WRECKS && int(value_[FX_QUALITY]) == 2 ? "TRIG: GSM CALL" : WornGroup() == worn::WRECKS ? "TRIG: STUTTER RELEASED" : WornGroup() == worn::JUNKS ? "TRIG: STUTTER RELEASED" : WornGroup() == worn::REELS ? (int(value_[FX_QUALITY]) == 3 ? "TRIG: LOOP ERASED" : "TRIG: BRAKE RELEASED") : "TRIG: PITCH RELEASED") : seed_runs_ ? "TRIG: LATCHED" : value_[FX_SIZE] > .98f ? "TRIG: TAP TEMPO" : "TRIG: MANUAL GRAIN TRIGGER"; repaint(); return true; }
      if (mouse_key_ != NONE) { Release(mouse_key_); mouse_key_ = NONE; repaint(); return true; }
      if (note_drag_ != NONE) { note_drag_ = NONE; repaint(); return true; }
      if (press_ >= 0) { ToggleStep(press_); press_ = NONE; repaint(); return true; }
      if (drag_ == NONE) return false;
      const int p = drag_;
      drag_ = NONE;
      if (p >= 0) Edit(p, false);
      Freshen();
      if (waiting_ && !moved_) {        // pressed, not turned
        if (pressed_from_ >= 0 && !IsSource(pressed_from_)) { Put(pressed_from_, kParams[pressed_from_].def); shown_ = pressed_from_; }
        waiting_ = false; repaint(); return true;
      }
      waiting_ = false;
      if (p >= 0) {}
      else {
        if (!moved_) Click(p); else if (p == LIST && setups_ && item_ != drag_item_ && item_ >= 0) LoadItem();
        repaint();
      }
      return true;
    }
    if (ev.button != kMouseButtonLeft && ev.button != kMouseButtonRight) return false;
    message_ = NULL; saved_until_ = 0;
    Remember();
    if (ClickMap(x, y)) { repaint(); return true; }
    if (Answer(x, y)) { repaint(); return true; }
    Section s = section_; bool slider;
    int p = Hit(x, y, &s, &slider);
    if (menu_ && !OnMap(p) && !OnCap(x, y, "menu") && !OnCap(x, y, "page")) menu_ = false;
    if (PickSlot(x, y)) { Freshen(); repaint(); return true; }
    if (p == NONE && NoJob(x, y)) { repaint(); return true; }
    // The right button, or Ctrl, is the knob pressed: back to its normal value. In EFFECTS and EQ it sets how much its source moves it, when it is turned like that.
    press_right_ = ev.button == kMouseButtonRight || ev.mod & kModifierControl;
    pressed_from_ = p;
    if (p != NONE) {
      Show(s); if (patch_ && KnobAt(x, y) != NONE && knob_[KnobAt(x, y)]) page_ = 0;      // a knob of the panel: back from the pages
      const uint32_t now = ev.time;
      const bool twice = p == last_click_ && now - last_time_ < 400;
      last_click_ = p; last_time_ = now;
      Touch(p);
      const int d = p >= 0 && Sourced(s) ? DestOf(p) : 0;
      if (p <= LOCKV) { if (twice || press_right_) { if (p <= LOCKR) PutLock(Target(p), -1, 0); else Unlock(Target(p)); repaint(); return true; } }
      if (p == ROW && (twice || press_right_)) ClearRow();
      else if (IsExtra(p) && (twice || (press_right_ && !(patch_ && p <= XSOURCE)))) { SetExtra(p, p <= XSOURCE ? 0 : 100); }
      else if (p <= MOVER && p > XDEPTH && twice) { Mover(p <= DEPTH ? DEPTH - p : MOVER - p, 0); Say("REMOVED"); }
      else if (p <= F_NOTE && p >= F_FEEL && p != F_DROP && (twice || press_right_)) Choose(p, p == F_LENGTH ? 15 : p == F_SPEED ? 4 : FieldRest(p));
      else if (p >= 0 && (twice || (press_right_ && !d && !(patch_ && IsSource(p))))) Put(p, kParams[p].def);
      else {
        // With SOURCE on, the same for every knob that has a source: turned while pressed it is how much.
        if (press_right_) { const Cable* const c = patch_ && IsSource(p) ? Find(p) : NULL; p = d ? DEPTH - d : IsMover(p) ? DEPTH - (MOVER - p) : c ? c->depth : patch_ && p <= XSOURCE && p > LOCKV ? XDEPTH - ExtraOf(p) : p; }
        waiting_ = press_right_ && p != pressed_from_;
        drag_ = p; drag_y_ = ev.pos.getY(); drag_slider_ = slider; moved_ = false; drag_item_ = item_;
        drag_value_ = Norm(p);
        if (!waiting_ || patch_) shown_ = p;
        if (p >= 0) Edit(p, true);
      }
      repaint();
      return true;
    }
    confirm_ = false;
    shift_key_ = ev.mod & kModifierShift;
    for (int i = 0, k = 0; i < Count(panel::kLeds); ++i) if (const panel::Spot& l = panel::kLeds[i]; !strcmp(l.name, "pattern light")) { if (x > l.x - 2 && x < l.x + 5 && fabsf(y - l.y) < 1.5f) { LetGo(); if (section_ == S_PATTERN) Show(S_STEPS); PickPattern(k); repaint(); return true; } ++k; }
    if (ClickList(x, y)) { repaint(); return true; }
    if (ClickNote(x, y, ev.pos.getY())) { repaint(); return true; }
    if (ClickLine(x, y, ev.pos.getY()) || ClickVoice(x, y, ev.pos.getY(), ev.time)) { repaint(); return true; }
    shift_key_ = ev.mod & kModifierShift;
    for (const panel::Spot& b : panel::kCaps)          // the right button on a step, or a click on its number: hold it. With Shift one more
      if (!Picking() && !strncmp(b.name, "step ", 5) && fabsf(x - b.x) < 5 && y - b.y < 10 && (y - b.y > 5.2f || (press_right_ && y - b.y > -5.2f))) { Show(S_STEPS); Hold(bar_ * 16 + atoi(b.name + 5) - 1, shift_key_); repaint(); return true; }
    for (int i = 0, k = 0; i < Count(panel::kLeds); ++i) if (const panel::Spot& l = panel::kLeds[i]; !strcmp(l.name, "trig light")) { if (x > l.x - 2 && x < l.x + 9 && fabsf(y - l.y) < 1.8f) { PickLayer(k); repaint(); return true; } ++k; }
    if (Button(x, y)) { Freshen(); repaint(); return true; }
    if (fabsf(x - panel::kDisplayX) < 40 && y > panel::kDisplayY + 13 && y < panel::kDisplayY + 30) { hello_until_ = -1; repaint(); return true; }      // the name on the panel: the version
    return false;
  }

  static bool OnCap(float x, float y, const char* name) {
    for (const panel::Spot& b : panel::kCaps) if (!strcmp(b.name, name)) return hypotf(x - b.x, y - b.y) <= 5.2f;
    return false;
  }
  // The small button under the mouse: the nearest one, also a little beside it and on its name.
  static const panel::Spot* SmallButton(float x, float y) {
    const panel::Spot* best = NULL;
    float near = 4;
    for (const panel::Spot& b : panel::kButtons) if (hypotf(x - b.x, y - b.y) < near) { near = hypotf(x - b.x, y - b.y); best = &b; }
    if (best) return best;
    for (const panel::Spot& b : panel::kButtons) {
      const std::string n = b.name;
      const float dx = x - b.x, dy = y - b.y;
      auto Ends = [&](const char* t) { const size_t k = strlen(t); return n.size() > k && !n.compare(n.size() - k, k, t); };
      if (n == "fx type" || n == "fx quality" ? (n == "fx type" ? -dx : dx) > 0 && (n == "fx type" ? -dx : dx) < 14 && fabsf(dy) < 2
        : n == "fx freeze" || n == "mod range" || n == "eq voice" ? fabsf(dx) < 5 && dy > -5.5f && dy < 5.2f
        : n == "fx seed" || n == "mod cycle" || n == "eq master" ? fabsf(dx) < 5 && dy > -5.2f && dy < 5.5f
        : n == "fx source" || n == "mod source" || n == "eq source" ? fabsf(dx) < 5.5f && dy < 0 && dy > -7.8f
        : n.compare(0, 8, "fx place") == 0 ? fabsf(dx) < 3.5f && dy < 0 && dy > -7.8f
        : n.compare(0, 9, "envelope ") == 0 && n[9] < '4' ? dx > -3 && dx < 6.8f && dy > -5.8f && dy < 2
        : n == "envelope type" ? fabsf(dx) < 4 && dy < 0 && dy > -5.5f
        : Ends(" slot") ? dx > 0 && dx < (n[0] == 'm' ? 8 : 10) && dy > -1.6f && dy < (n[0] == 'a' ? 3.2f : 2)
        : n == "mix source" || n == "amp source" ? dx < 0 && dx > -15 && fabsf(dy) < 2
        : Ends(" source") ? dx > -6.5f && dx < 15 && fabsf(dy) < 2
        : n.compare(0, 7, "choose ") == 0 ? fabsf(dx) < 3.2f && dy < 0 && dy > -7.8f : false) return &b;
    }
    return NULL;
  }
  // The SLOT buttons, and the light of each: the next slot.
  bool PickSlot(float x, float y) {
    int at = 0;
    if (const panel::Spot* b = SmallButton(x, y)) at = SlotLight(b->name, true);
    for (const panel::Spot& b : panel::kLeds) if (!at && hypotf(x - b.x, y - b.y) < 1.7f) at = SlotLight(b.name);
    if (!at) return false;
    const int k = at - 1, j = sel_[k] = (sel_[k] + 1) % 3;
    const Cable& c = kCables[k];
    Section was = section_;
    Show(c.section);
    if (was != c.section) patch_ = false;
    const Ref r = RefOf(k, j);
    char v[32] = "EMPTY", d[32] = "";
    if (r.source >= 0 && value_[r.source] > .5f) { FormatParam(r.source, value_[r.source], v, 32); FormatParam(r.depth, value_[r.depth], d, 32); }
    snprintf(slot_text_, sizeof(slot_text_), "%s, SLOT %d: %s %s", c.to, j + 1, v, d);
    shown_ = Code(&c, patch_); message_ = slot_text_; slots_of_ = k; slots_until_ = Clock() + 3;
    if (strcmp(v, "EMPTY")) Explain(help::SLOT_USED, j + 1, v); else if (!patch_) Explain(help::SLOT_EMPTY, j + 1);
    return true;
  }
  void NoRadio(int model) { const int radio = model == OSC_A_MODEL ? OSC_A_RADIO : OSC_B_RADIO; if (See(radio) > .5f) { Pick(radio, 0); shown_ = model; } }
  // What a step triggers: everything, AMP, FILTER or MOD. Also while a step is held.
  void PickLayer(int i) { layer_ = i; hold_page_ = 0; lock_to_ = NONE; if (hold_ < 0) Show(S_STEPS); shown_ = NONE; if (layer_) Explain(help::LAYER, LayerName()); else Explain(help::ALL); }
  bool Button(float x, float y) {
    const int e = env_ * kEnvStride;
    // Model symbols and lights: teal left, pink right, amber on the light between them.
    int led = 0;
    for (int i = 0; i < Count(panel::kLeds); ++i) {
      const panel::Spot& s = panel::kLeds[i];
      if (!IsModel(s.name)) continue;
      const int row = led++ % 8;
      if (fabsf(y - s.y) > 2.6f || fabsf(x - s.x) > 6) continue;
      const int bank = x < s.x - 1.3f ? 0 : x > s.x + 1.3f ? 1 : 2, p = s.name[0] == 'A' ? OSC_A_MODEL : OSC_B_MODEL;
      Show(s.name[0] == 'A' ? S_OSC_A : S_OSC_B); shown_ = p;
      Pick(p, float(bank * 8 + row)); NoRadio(p);
      return true;
    }
    if (const panel::Spot* const small = SmallButton(x, y)) {
      const panel::Spot& b = *small;
      const std::string n = b.name;
      const Section from = SourceSection(b.name);
      if (hold_ >= 0 && (n == "fx freeze" || n == "fx seed")) { TrigHeld(n == "fx freeze" ? FX_FREEZE : FX_SEED); return true; }
      if (from != NUM_SECTIONS) SourceButton(from);
      else if (n == "fx freeze") { Show(S_FX); Step(FX_FREEZE); }
      else if (n == "fx seed") { Show(S_FX); if (Nothing()) { message_ = "BYPASS. PRESS TYPE"; return true; } shown_ = FX_SEED; seed_down_ = true; seed_runs_ = false; seed_time_ = Clock(); Edit(FX_SEED, true); Set(FX_SEED, 1); }
      else if (n.compare(1, 6, " model") == 0) {
        // Left: next model of the teal bank, and RADIO, PIANO and SHOAL after the last of them. Right: through the pink and the amber bank.
        const int p = n[0] == 'A' ? OSC_A_MODEL : OSC_B_MODEL, now = int(See(p));
        const bool left = n.find("1-8") != std::string::npos;
        Show(n[0] == 'A' ? S_OSC_A : S_OSC_B); shown_ = p;
        const int radio = p == OSC_A_MODEL ? OSC_A_RADIO : OSC_B_RADIO;
        if (left && now == 7 && See(radio) < .5f) { page_ = 0; AllStations(); Pick(radio, p == OSC_A_MODEL ? 1 : 2); shown_ = NONE; }
        else if (left && IsRadio(See(radio))) { page_ = 0; Pick(radio, hold_ < 0 ? float(PIANO_GRAND) : 0); shown_ = NONE; }
        else if (left && hold_ < 0 && IsPiano(See(radio))) { page_ = 0; Pick(radio, float(kShoal)); shown_ = NONE; }
        else { Pick(p, float(left ? (now < 8 ? (now + 1) % 8 : 0) : (now >= 8 && now < 23 ? now + 1 : 8))); NoRadio(p); }
      }
      else if (n == "amp behaviour") { Show(S_AMP); Step(AMP_TYPE); page_ = int(See(AMP_TYPE)) == 1; }      // the page with the settings of the vactrol
      else if (n == "envelope type") { Show(S_ENV); page_ = 0; Step(ENV1_TYPE + e); }
      else if (n.compare(0, 9, "envelope ") == 0) { const int i = n[9] - '1'; if (!PickSource(SRC_ENV1 + i)) { env_ = i; Show(S_ENV); shown_ = NONE; } }
      else if (n.compare(0, 8, "segment ") == 0) {
        Show(S_ENV);
        if (See(ENV1_TYPE + e) == 1) Step(ENV1_SEG1 + e + 3 * (n[8] - '1')); else message_ = "SEGMENT TYPES: MULTISTAGE ONLY";
      }
      else if (n.compare(0, 7, "choose ") == 0) Choose2(n == "choose lfo");
      else if (n == "mod range") { Show(S_MOD); Step(ModBase() + MOD1_RANGE - MOD1_RATE); }
      else if (n == "mod cycle") { Show(S_MOD); if (mod_ > 1) message_ = "LFO: ALWAYS FREE-RUNNING"; else Step(ModBase() + MOD1_CYCLE - MOD1_RATE); }
      else if (n == "eq voice" || n == "eq master") { voice_eq_ = n == "eq voice"; Show(S_EQ); shown_ = NONE; }
      else if (n == "fx place motion" || n == "fx place reverb") PickPlace(n == "fx place reverb" ? PLACE_REVERB : PLACE_MOTION);
      else if (n == "fx quality") {
        ShowKnobs(); if (hold_ < 0) shown_ = F_KIND;
        if (NumKinds() < 2) message_ = Nothing() ? "BYPASS. PRESS TYPE" : "THIS TYPE HAS ONE MODE";
        else { NextKind(); if (hold_ < 0) shown_ = F_KIND; }
      }
      else if (n == "fx type") { ShowKnobs(); NextEffect(); }
      return true;
    }
    for (const panel::Spot& b : panel::kCaps) {
      if (hypotf(x - b.x, y - b.y) > 5.2f) continue;
      const std::string n = b.name;
      if (hold_ >= 0) {
        if (n == "page") { if (lock_to_ != NONE) lock_to_ = NONE; else ++hold_page_; shown_ = NONE; return true; }      // HoldDisplay knows how many there are
        static const char* const stay[] = { "step ", "trig", "copy", "paste", "clear", "undo", "play", "rec" };
        bool stays = false; for (const char* k : stay) stays |= !n.compare(0, strlen(k), k);
        if (!stays) LetGo();
      }
      if (n == "page") {
        if (menu_) { Open(light_, light_page_); return true; }
        if (patch_ && section_ == S_FX && !Nothing()) { const int of = NumPages(); int i = page_ % of + 1; while (i < of && !HasValues(i)) ++i; page_ = i < of ? i : 0; }
        else if (patch_) patch_ = false;
        else if (section_ == S_MATRIX) { if (picking_ != NONE) CloseList(); else Choose(ROW, At(ROW) + LINES); }
        else if (section_ == S_STEPS) bar_ = (bar_ + 1) % ((Pat().length + 15) / 16);
        else { int at, of; Stops(&at, &of); Open(PlaceNow(), (at + 1) % of); }
        shown_ = NONE;
      }
      else if (n == "menu") Menu();
      else if (n == "load" || n == "save") { const int page = n == "load"; if (section_ == S_SOUNDS && page_ == page) Show(S_STEPS); else OpenPresets(page); }
      else if (n == "matrix") { if (section_ == S_MATRIX) Show(from_); else OpenMatrix(section_); }
      else if (n == "setup") { Show(section_ == S_PART || section_ == S_SETUP ? S_STEPS : S_PART); shown_ = NONE; }
      else if (n == "undo") Back();
      else if (n == "copy") Copy();
      else if (n == "paste") Paste();
      else if (n == "clear") Clear();
      else if (n.compare(0, 5, "step ") == 0 && Picking()) { const int k = atoi(n.c_str() + 5) - 1; if (k < kNumParts) { if (shift_key_) MutePart(k); else SelectPart(k); } }
      else if (n.compare(0, 5, "step ") == 0) { Show(S_STEPS); shown_ = NONE; press_ = bar_ * 16 + atoi(n.c_str() + 5) - 1; press_time_ = Clock(); }
      else if (n == "trig") PickLayer((layer_ + 1) % 4);
      else if (n.compare(0, 4, "bar ") == 0) {
        Show(S_STEPS); shown_ = NONE; bar_ = n[4] - '1';
        if (bar_ * 16 >= Pat().length) { snprintf(slot_text_, sizeof(slot_text_), "STEP BEYOND LENGTH (%d)", Pat().length); message_ = slot_text_; }
      }
      else if (n == "scale") { if (section_ == S_SCALE) Show(S_STEPS); else Show(S_SCALE); shown_ = NONE; }
      else if (n == "mute") MutePart(value_.part);
      else if (n == "notes from") { Show(S_CHANCE); Put(CHAIN_FOR, float((int(value_[CHAIN_FOR]) + 1) % 3)); shown_ = NONE; acts_until_ = Clock() + 3; }
      else if (n == "pattern") { if (section_ == S_PATTERN) Show(S_STEPS); shown_ = NONE; PickPattern(Chosen() < 4 ? (Chosen() + 1) % 4 : 0); }
      else if (n == "arp") { Show(S_ARP); shown_ = NONE; if (value_[ARP_MODE] < .5f) message_ = "ARP OFF: TURN DIRECTION"; }
      else if (n == "play") PlayStop();
      else if (n == "rec") { rec_ = !rec_; down_.clear(); step_ = bar_ * 16; if (rec_ && hold_ < 0) Show(S_STEPS); shown_ = NONE; }
      return true;
    }
    return false;
  }

  // ---- playing without a MIDI keyboard ----
  // A key is a character of the computer keyboard, or 1000 and up for a step button.
  void Press(int key, int note) {
    if (note < 0 || note > 127) return;
    for (const Held& h : held_) if (h.key == key) return;      // the computer repeats keys that are held
    int channel = int(value_[PART_CHANNEL]);
    for (int c = 1; !channel && c <= 16; ++c) {                // a part set to ALL plays the channels no other part has
      bool taken = false;
      for (int k = 0; k < kNumParts; ++k) taken |= int(value_.Of(k, PART_CHANNEL)) == c;
      if (!taken) channel = c;
    }
    const Held h = { key, note, channel ? channel - 1 : 0 };
    held_.push_back(h);
    sendNote(uint8_t(h.channel), uint8_t(note), 100);
    static const char* const names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    snprintf(note_text_, sizeof(note_text_), "NOTE %s%d", names[note % 12], note / 12 - 1);
    message_ = note_text_;
  }
  void Release(int key) {
    for (size_t i = 0; i < held_.size(); ++i) if (held_[i].key == key) {
      sendNote(uint8_t(held_[i].channel), uint8_t(held_[i].note), 0);
      held_.erase(held_.begin() + i);
      return;
    }
  }
  void ReleaseAll() { while (!held_.empty()) Release(held_.back().key); mouse_key_ = NONE; }

  // Only without a host. In a music program the computer keyboard belongs to that program.
  bool onKeyboard(const KeyboardEvent& ev) override {
    if (field_ || (open_ && ev.press && !Naming())) {
      if (!ev.press) return true;
      if (ev.mod & (kModifierControl | kModifierSuper)) return false;
      if (BrowserKey(ev.key) || field_) return true;
    }
    if (Naming()) { if (!ev.press) return true; if (ev.mod & (kModifierControl | kModifierSuper)) return false; return NameKey(ev.key); }
    if (!alone_) return false;
    const int key = ev.key < 128 ? tolower(int(ev.key)) : 0;
    static const char piano[] = "awsedftgyhujkolp";
    const char* at = key ? strchr(piano, key) : NULL;
    if (!ev.press) { if (at) Release(key); return at != NULL; }
    if (ev.mod & (kModifierControl | kModifierAlt | kModifierSuper)) return false;
    if (at) Press(key, 12 * octave_ + int(at - piano));
    else if (key == 'z' || key == 'x') {
      octave_ = std::max(1, std::min(8, octave_ + (key == 'x' ? 1 : -1)));
      snprintf(note_text_, sizeof(note_text_), "KEYS FROM C%d", octave_ - 1);
      message_ = note_text_;
    }
    else return false;
    repaint();
    return true;
  }
  void uiFocus(bool focus, CrossingMode) override { if (!focus) ReleaseAll(); }
  void uiIdle() override {
    if (press_ >= 0 && Clock() - press_time_ > .4) { Hold(press_, shift_key_); press_ = NONE; repaint(); }       // the mouse cannot hold a step and turn a knob: it stays held
    Keys();
    if (const bool on = int64_t(Clock() * 5) & 1; on != blink_) { blink_ = on; if (Pat().num_locks || Waits() || field_) repaint(); }
    if (const bool t = field_ || Naming(); t != typing_ && !alone_) { typing_ = t; if (t) getWindow().focus(); else GiveBackFocus(getWindow().getNativeWindowHandle()); }      // a click alone does not bring the keys here on Windows
    if (std::string n = Names(); n != names_) { names_ = n; setState("names", n.c_str()); }
    if (open_) { const double until = Clock() + .004; for (int k = 0; k < 2; ++k) for (Listing& e : entries_[k]) if (!e.known && Clock() < until) Know(k, &e); }
    if (const bool on = int64_t(Clock() * 2) & 1; on != slow_) { slow_ = on; if (AnyUsed()) repaint(); }
    if (off_.step != NONE && off_.place != Place()) off_.step = NONE;
    if (const int now = Chosen() * kNumParts + value_.part; now != shows_) { shows_ = now; char t[48]; snprintf(t, sizeof(t), "show %d %d", Chosen(), value_.part); Tell(t); }
    if (help_on_ && tip_ && !tip_open_ && drag_ == NONE && press_ < 0 && Clock() - tip_time_ > .45) { tip_open_ = true; repaint(); }
    if (drag_ >= 0 && Writes(drag_) && position_[value_.part] - 1 != written_) { Turn(drag_, drag_value_); repaint(); }
          // about every 3 seconds: has a MIDI keyboard been plugged in or removed?
    if (alone_ && ++idle_ >= (session_.v.empty() ? 10 : 100)) { idle_ = 0; requestMIDI(); Session(); }
    if (acts_until_ > 0 && Clock() > acts_until_) { acts_until_ = 0; repaint(); }
    if (slots_until_ > 0 && Clock() > slots_until_) { slots_until_ = 0; repaint(); }
    if (fresh_until_ > 0 && Clock() > fresh_until_ && drag_ == NONE) { fresh_until_ = 0; repaint(); }
    if (scale_until_ > 0 && Clock() > scale_until_) { scale_until_ = 0; repaint(); }
    if (hello_until_ > 0 && Clock() > hello_until_) { hello_until_ = 0; repaint(); }
    if (saved_until_ > 0 && Clock() > saved_until_) { saved_until_ = 0; repaint(); }
  }

  void Turn(int p, float norm) {
    norm = std::max(0.0f, std::min(1.0f, norm));
    if (p < NONE) Choose(p, int(norm * (Items(p) - 1) + .5f));
    else if (Writes(p)) {
      written_ = position_[value_.part] - 1;
      bool room = true; const int step = written_;
      if (IsStepped(kParams[p].kind)) norm = Place(p, kParams[p].min + roundf(norm * (Top(p) - kParams[p].min)));
      Change([&](PartPattern& q) { room = SetLock(q, step, p, norm, -1, -1); });
      char t[64], unused[32], v[32]; DescribeAs(p, LockedValue(p, norm), unused, v); snprintf(t, sizeof(t), "%.24s %s", ShortName(p).c_str(), room ? v : "LOCK LIMIT");
      snprintf(lock_text_, sizeof(lock_text_), "STEP %d: %s", written_ + 1, t); message_ = lock_text_;
    }
    else Set(p, kParams[p].min + norm * (Top(p) - kParams[p].min));
  }

  bool onMotion(const MotionEvent& ev) override {
    const float was_y = mouse_y_; mouse_x_ = PanelX(ev.pos.getX()); mouse_y_ = PanelY(ev.pos.getY());
    if (OnBrowser(mouse_y_) || OnBrowser(was_y)) repaint();
    if (OnBrowser(mouse_y_) && drag_ == NONE && note_drag_ == NONE && press_ < 0) { Hover(-999, -999); hover_ = NONE; return false; }
    Hover(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()));
    if (press_ >= 0) return true;
    if (note_drag_ != NONE) {             // a semitone for every 1.3 mm of the panel, the whole height is an octave
      drag_value_ = std::max(-48.0f, std::min(48.0f, drag_value_ + float(drag_y_ - ev.pos.getY()) / (1.3f * scale_))); drag_y_ = ev.pos.getY();
      SetNote(note_drag_, int(lrintf(drag_value_))); TellNote(note_drag_); repaint(); return true;
    }
    if (drag_ == NONE && section_ == S_SOUNDS) return false;       // its messages stay
    if (drag_ != NONE) {
      const bool stations = (drag_ == OSC_A_HARMONICS || drag_ == OSC_B_HARMONICS) && RadioOn(drag_ == OSC_B_HARMONICS) && Dial();
      const float full = drag_slider_ ? panel::kTravel * scale_ : stations ? kStationPixels * StationCount() : 180;
      const bool fine = ev.mod & kModifierShift;
      const float before = drag_value_;
      drag_value_ += float(drag_y_ - ev.pos.getY()) / full * (fine ? .1f : 1.0f);
      if ((waiting_ || drag_ < NONE) && !moved_ && fabs(drag_y_ - ev.pos.getY()) < 3) { drag_value_ = before; return true; }
      drag_y_ = ev.pos.getY(); moved_ = true; shown_ = drag_;
      drag_value_ = std::max(-.05f, std::min(1.05f, drag_value_));
      Turn(drag_, stations && !fine ? (StationSet::Place(drag_value_, StationCount()) + .5f) / StationCount() : drag_value_);      // from the middle of one to the middle of the next
      repaint();
      return true;
    }
    Section s; bool slider;
    const int p = Hit(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), &s, &slider);
    if ((p >= 0 || p <= LOCKV || IsExtra(p)) && p != hover_) { shown_ = p; message_ = NULL; Freshen(); repaint(); }
    hover_ = p;
    return false;
  }

  bool onScroll(const ScrollEvent& ev) override {
    if (OnTable(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()))) return true;
    Hello(); help_[0] = 0; if (!IsList()) { tip_open_ = false; tip_time_ = Clock() + .4; }      // not in the way while something turns
    if (ScrollBrowser(PanelY(ev.pos.getY()), float(ev.delta.getY() != 0 ? ev.delta.getY() : -ev.delta.getX()))) return true;
    Section s = section_; bool slider;
    const int p = Hit(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), &s, &slider);
    if (ev.delta.getY() == 0) return false;
    if (menu_ && OnDisplay(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()))) { light_ = (light_ + (ev.delta.getY() > 0 ? NUM_PLACES - 1 : 1)) % NUM_PLACES; light_page_ = 0; repaint(); return true; }
    if (!OnMap(p)) menu_ = false;
    const bool same = p == last_scroll_ && Clock() - scroll_time_ <= 1;
    if (!same) Remember();
    last_scroll_ = p; scroll_time_ = Clock();
    if (p == NONE && ScrollNote(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), float(ev.delta.getY()), ev.mod & kModifierShift)) { repaint(); return true; }
    if (p == NONE && (ScrollMatrix(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), float(ev.delta.getY())) || ScrollVoices(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), float(ev.delta.getY())))) { message_ = NULL; repaint(); return true; }
    if (p == NONE && NoJob(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()))) { repaint(); return true; }
    if (p == NONE) return false;
    Show(s); Touch(p); message_ = NULL;
    const bool fine = ev.mod & kModifierShift;
    if (p < NONE) { saved_until_ = 0; Choose(p, At(p) + (ev.delta.getY() > 0 ? 1 : -1) * (Items(p) == 1001 ? fine ? 4 : 25 : IsExtra(p) && IsDepth(p) ? fine ? 1 : 5 : 1)); }
    else {
      Edit(p, true);
      if (IsStepped(kParams[p].kind)) Set(p, value_[p] + (ev.delta.getY() > 0 ? 1 : -1));
      else if (p == VOICE_TOTAL) Set(p, value_[p] + (ev.delta.getY() > 0 ? .5f : -.5f));
      else if ((p == OSC_A_HARMONICS || p == OSC_B_HARMONICS) && RadioOn(p == OSC_B_HARMONICS) && Dial() && fine) Turn(p, std::max(.5f, std::min(StationCount() - .5f, Norm(p) * StationCount() + float(ev.delta.getY()) * .1f)) / StationCount());      // between two stations
      else if ((p == OSC_A_HARMONICS || p == OSC_B_HARMONICS) && RadioOn(p == OSC_B_HARMONICS) && !fine && StationCount()) {      // one click, one station, and none is left out
        rest_ = same ? rest_ + float(ev.delta.getY()) : float(ev.delta.getY());
        if (const int by = int(rest_)) { rest_ -= by; Turn(p, (std::max(0, std::min(StationCount() - 1, StationSet::Place(Norm(p), StationCount()) + by)) + .5f) / StationCount()); }
      }
      else Turn(p, Norm(p) + float(ev.delta.getY()) * (fine ? .004f : .025f));
      Edit(p, false);
    }
    repaint();
    return true;
  }

 private:
  float PanelX(double x) const { return (float(x) - left_) / scale_; }
  float PanelY(double y) const { return (float(y) - top_) / scale_; }

  // The panel shows one part at a time: value_[p] is parameter p of that part.
  struct Values {
    float all[kNumHost]; int part = 0;
    // On the way between two states, see core/frames.h: the other one, and how far. The panel shows what is heard.
    const There* there = nullptr; float x = 0; bool steps = true;
    mutable int as = -1; mutable float as_value = 0;      // as if one knob stood somewhere else
    // EFFECTS has one set of knobs for two effects. Everywhere in this window FX_ is the one that is chosen and FX2_ the other one: X says which
    // parameter that is, and the other way round. slot: the chosen one, motion: the one that is MOTION.
    mutable int slot = 0; int motion = 0;
    int X(int p) const { const int of = slot ? FxOf(p) : -1; return of < 0 ? p : ToFx(1 - of, p); }
    enum { HERE, BOTH, THERE };
    int Host(int p, int part) const { return HostIndex(p == PATTERN ? 0 : part, X(p)); }      // all parts change their pattern together
    int Host(int p) const { return Host(p, part); }
    bool Empty(int k, bool far) const { return (far ? there->v : all)[HostIndex(k, VOICE_COUNT)] < .5f; }
    // Which end says where a knob stands: one of them, or both.
    int End(int k, int p) const {
      if (!there || StaysHere(p)) return HERE;
      const int near = x < .5f ? HERE : THERE, h = Host(p, k);
      if (there->whole && IsPartParam(p) && p != VOICE_COUNT && p != PART_MUTE && p != PART_LEVEL) { const bool a = Empty(k, false), b = Empty(k, true); if (a && !b) return THERE; if (b && !a) return HERE; }      // it plays at one end only
      if (!Travels(*there, k, p, steps)) return HERE;
      if ((p >= SLOT1_SRC && p < VEQ_LOW_F) || (p >= SLOT9_SRC && p < SEQ_BRANCH) || (p >= SLOT17_SRC && p < CHAIN_FOR)) {      // a line of the matrix glides if it is the same cable
        const int s = h - (p - (p < VEQ_LOW_F ? SLOT1_SRC : p < SEQ_BRANCH ? SLOT9_SRC : SLOT17_SRC)) % kSlotStride;
        return all[s] == there->v[s] && all[s + 1] == there->v[s + 1] && h == s + 2 ? BOTH : near;
      }
      return IsStepped(kParams[p].kind) && p != SEQ_TEMPO ? near : BOTH;
    }
    float Of(int k, int p) const {
      const int h = Host(p, k);
      if (!there) return all[h];
      const int end = End(k, p);
      return end == HERE ? all[h] : end == THERE ? there->v[h] : Between(p, all[h], there->v[h], x);
    }
    float operator[](int p) const { return p == as ? as_value : Of(part, p); }
    // Are the steps of a part those of the other end?
    bool Away(int k) const { return there && there->whole && !Empty(k, true) && (Empty(k, false) || (steps && x >= .5f)); }
  } value_;
  NanoImage panel_;
  std::shared_ptr<const There> there_; float frame_now_ = 0; int end_at_ = 0;      // FRAMES: the other end, or null, where the engine says it is, and the place of its name in the list
  double hello_until_ = -1;      // the name on the display: 2.5 seconds from the first picture, or until something is touched
  double acts_until_ = 0, slots_until_ = 0; int slots_of_ = 0;      // SLOT was pressed: the display lists the three
  bool voice_eq_ = false;      // the EQ knobs: the voices of the part, or the sum of all
  const Name* knob_[Count(panel::kKnobs)];
  const Name* slider_[Count(panel::kSliders)];
  const bool alone_;         // the program without a host
  float scale_ = 3.2f, left_ = 0, top_ = 0;
  // The browser: whether it is open, and lies over the panel; widths of the window before and with it; what it lists (sounds, setups), and the way back.
  bool typing_ = false, open_ = false, cover_ = false, changed_ = false, inited_ = false, sure_ = false, whole_ = false; double closed_ = 0, opened_to_ = 0; int moved_up_ = 0;
  std::vector<Listing> entries_[2]; std::set<std::string> favourites_; std::vector<Zone> zones_; Moment before_, after_;
  int kind_ = 0, column_ = 0, field_ = NO_FIELD; std::string world_[2], find_, new_name_, note_, names_;
  float mouse_x_ = -999, mouse_y_ = 999, scrolled_ = 0;
  double screen_ = 0; int opened_ = 0, drawn_ = 0;      // widths: of the screen, the window at first, the window now
  struct Held { int key, note, channel; };
  std::vector<Held> held_;
  int octave_ = 5, mouse_key_ = NONE, idle_ = 0;
  char note_text_[24];
  Section section_ = S_STEPS;
  int page_ = 0, env_ = 0, mod_ = 0, shown_ = NONE, sounding_ = 0, count_ = 0, most_ = 0;
  double most_time_ = 0;       // most_: how many voices sounded at once, kept for ten seconds
  int last_step_ = 0, note_drag_ = NONE, note_step_ = NONE, turned_ = NONE; float note_reach_ = 6; bool all_bars_ = false;      // the step whose note is dragged, the one the message is about, and the last of the ten sequencer knobs
  int step_ = 0, position_[kNumParts] = { 0 }, press_ = NONE, bar_ = 0, layer_ = 0;      // the steps of this bar are on the buttons, and this is what they set: 0 everything, then AMP, FILTER, MOD
  Bank bank_; Copied copied_;
  const int kTouched = HostIndex(kNumParts - 1, LOCK64_RANDOM);      // a parameter without any use since 0.12
  int sel_[Count(kCables)] = { 0 };                     // which slot each modulation knob has
  struct Down { int key, step; bool runs; };
  std::vector<Down> down_; std::vector<int> events_; int event_[8] = { 0 }, last_event_ = 0;
  enum { kUsedWords = 10 };
  int used_[kUsedWords] = { 0 }, told_ = 0, shows_ = NONE;      // one-shots that have played: see UsedWord in plugin.cc
  Off off_; char help_[64] = "";
  int playing_ = 0; float name_x0_ = 0, name_x1_ = 0;      // the pattern that sounds, from 1; where the pattern's name is on the display
  bool blink_ = false, slow_ = false; char slot_text_[96]; int last_scroll_ = NONE; double scroll_time_ = 0; float rest_ = 0;
  bool patch_ = false;       // SOURCE is on, in the section that is shown
  bool rec_ = false, press_right_ = false;
  // Presets: what the list shows, the name being written, what each part came from, and the way back.
  bool setups_ = false, confirm_ = false, typed_ = false, moved_ = false;
  std::vector<std::string> mine_;
  int item_ = -1, drag_item_ = -1, place_ = 0;
  std::string name_, own_[kNumParts + 1], base_[kNumParts + 1];
  Waves waves_; mutable std::vector<std::string> files_; mutable double files_time_ = -100;       // the user's wavetable banks
  StationList list_; mutable stations::Sizes sizes_; mutable bool sized_ = false; mutable std::vector<std::string> folders_; mutable double folders_time_ = -100;      // the recordings for RADIO
  std::vector<Moment> past_, ahead_;
  Moment session_;
  double saved_until_ = 0, echo_time_ = 0; uint echo_key_ = 0;
  float display_x_[4];
  int hold_ = NONE, written_ = NONE, hold_page_ = 0, lock_to_ = NONE; std::set<int> holds_;       // the steps that are held, the one on the display, and the knob whose value it shows
  double press_time_ = 0; char lock_text_[96];
  int picking_ = NONE, group_ = 1; bool on_depth_ = false;       // the matrix: FROM or TO while its list is open, the section shown there, and whether the wheel turns the depth
  int pressed_ = 0;       // pressed_: what the sequencer presses, bit 0 SEED, bit 1 FREEZE
  int pressed_from_ = NONE; bool waiting_ = false;            // a knob is pressed, and nobody knows yet if it will be turned
  bool help_on_ = false, tip_open_ = false; const tips::Tip* tip_ = NULL; const char* tip_title_ = NULL; Zone table_ = { 0, 0, 0, 0, 0, 0, "" }; std::vector<std::pair<Zone, int>> table_names_; std::string tip_key_, tip_says_; float tip_x_ = 0, tip_y_ = 0, tip_w_ = 0, tip_h_ = 0; double tip_time_ = 0;      // the control under the pointer: centre and half its size
  Curve tip_curve_;
  int single_ = 0, cell_ = 1;      // the list of voices: the line, and the column the wheel turns
  int row_ = 100; Section from_ = S_OSC_A;        // the matrix: the line that is chosen, and where PAGE goes back to
  float window_ = 0; double scale_until_ = 0;      // the seconds across the picture, and until when their new value is bright
  Curve curve_; std::vector<float> curve_key_; const char* wave_ = "";
  // The two effects: which place the knobs belong to, whether a song may still choose that, and the last kind of each type that has its kinds as programs.
  int fx_place_ = PLACE_MOTION; bool fx_auto_ = true, fx_kept_ = false; int fx_last_[2][8] = {};
  bool seed_down_ = false, seed_runs_ = true; double seed_time_ = 0;      // like the button of Beads, see core/effects.cc
  bool shift_key_ = false, drag_slider_ = false;
  const char* message_ = NULL;
  bool menu_ = false; int light_ = 0, light_page_ = 0, modulator_ = 0, lfo_ = 2;      // MENU: the map is open, its light and the page below it, and the last of MOD 1-2 and LFO 1-4
  double fresh_until_ = 0; int hover_ = NONE;      // until when the display names what was touched
  int drag_ = NONE, last_click_ = NONE;
  double drag_y_ = 0;
  float drag_value_ = 0;
  uint32_t last_time_ = 0;
  DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XxlUi)
};

UI* createUI() { return new XxlUi(); }

END_NAMESPACE_DISTRHO
