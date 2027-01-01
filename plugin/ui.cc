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

#include "core/curves.h"
#include "core/preview.h"
#include "core/modulation.h"
#include "core/params.h"
#include "core/pattern.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "plugin/help.h"
#include "plugin/tips.h"
#include "plugin/library.h"
#include "plugin/res/layout.h"

extern const unsigned char res_panel_png[], res_500_ttf[], res_600_ttf[];
extern const unsigned int res_panel_png_size, res_500_ttf_size, res_600_ttf_size;

bool ScreenSize(double* w, double* h);   // screen.cc

START_NAMESPACE_DISTRHO

using namespace xxl;

template <class T, int N> constexpr int Count(const T (&)[N]) { return N; }

static const Color kOrange(240, 120, 0), kTeal(0, 165, 173), kPink(224, 48, 106), kAmber(240, 160, 32), kBlue(60, 111, 224), kWarm(255, 176, 77), kRed(255, 42, 42), kGreen(31, 168, 80), kYellow(255, 205, 0);

// The display: one colour on matte black, in three strengths like a real screen of this kind.
static const int kScreen[3] = { 255, 214, 30 };         // yellow, as in the panel drawing. White: { 240, 243, 245 }
static Color Shade(float s) { return Color(int(kScreen[0] * s), int(kScreen[1] * s), int(kScreen[2] * s)); }
static const Color kText = Shade(1), kDim = Shade(.64f), kLine = Shade(.48f);

struct Page { const char* title; int p[4]; };
enum Section { S_OSC_A, S_MUL, S_OSC_B, S_FILTER, S_AMP, S_ENV, S_MOD, S_FX, S_EQ, S_SOUNDS, S_STEPS, S_FILL, S_CHANCE, S_RANDOM, S_TIMING, S_DEJA, S_LENGTH, S_TEMPO, S_ARP, S_PATTERN, S_PART, S_SETUP, S_MATRIX, S_SCALE, NUM_SECTIONS };
// The preset pages use the display knobs for other things than parameters.
enum { NONE = -1, WHAT = -2, LIST = -3, BACK = -4, PLACE = -5, LETTER = -6, REPLACE = -7, FOLDER = -8, ROW = -9, FIXED = -10, FROM = -11,
  TO = -13, GROUP = -14,       // the source and the destination of the chosen slot, in the order of the lists below, and the section of the list
  // What belongs to the step that is held, to one of its own values, and to the pattern.
  F_NOTE = -101, F_VEL = -102, F_LEN = -103, F_WHEN = -104, F_CHORD1 = -105, F_CHORD2 = -106, F_CHORD3 = -107, F_MICRO = -108, F_CV1 = -109, F_CV2 = -110,
  F_LWHEN = -111, F_DROP = -112, F_LENGTH = -113, F_SPEED = -114, F_FEEL = -115, F_ROWVALUE = -116, F_ROWRANDOM = -117,
  F_PART = -119,               // the part that the panel shows
  VROW = -118,                 // the line of the list of voices under SETUP
  // A modulation of a knob in EFFECTS or EQ, kept in a free slot of the matrix. Minus the number of the destination.
  MOVER = -1000, DEPTH = -2000,
  // Slot 2 and 3 of a modulation knob: lines of the matrix too. Minus 4 x the number of the cable, and the slot.
  XDEPTH = -3000, XSOURCE = -4000,
  // While a step is held: its own value for a knob, or its own randomness. Minus the number of the parameter.
  LOCKV = -10000, LOCKR = -20000 };
static bool IsField(int p) { return p <= F_NOTE && p >= F_DROP; }
static const char kLetters[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_+&'()#";

// Pages of each section. Envelope and modulator entries are for number 1; the shown number is added.
static const std::vector<Page> kPages[NUM_SECTIONS] = {
  { { "OSC A", { OSC_A_FINE, OSC_A_SUB, OSC_A_DRIFT, VOICE_GLIDE } }, { "OSC A - TRIGGER", { OSC_A_TRIG, OSC_A_DECAY, OSC_A_COLOUR, NONE } }, { "OSC A - MOD SOURCES", { OSC_A_TIMBRE_SRC, OSC_A_FM_SRC, OSC_A_MORPH_SRC, NONE } } },
  { { "MIX / RM - VCA CV SOURCES", { MUL_A_SRC, MUL_B_SRC, MUL_AB_SRC, MUL_POST_SRC } } },
  { { "OSC B", { OSC_B_FINE, OSC_B_SUB, OSC_B_DRIFT, VOICE_GLIDE } }, { "OSC B - TRIGGER", { OSC_B_TRIG, OSC_B_DECAY, OSC_B_COLOUR, NONE } }, { "OSC B - MOD SOURCES", { OSC_B_TIMBRE_SRC, OSC_B_FM_SRC, OSC_B_MORPH_SRC, NONE } } },
  { { "FILTER", { FILTER_FOLD, NONE, NONE, NONE } } },
  { { "AMP", { AMP_ENV_SRC, AMP_MOD_SRC, AMP_PAN_MOD, AMP_PAN_SRC } } },
  { { "ENVELOPE", { ENV1_COUNT, ENV1_LOOP_FROM, ENV1_LOOP_TO, ENV1_TYPE } } },
  { { "MODULATOR", { MOD1_SYNC, MOD1_RANGE, MOD1_CYCLE, NONE } } },
  { { "EFFECTS - RANDOM", { FX_TIME_RND, FX_SIZE_RND, FX_SHAPE_RND, FX_PITCH_RND } } },
  { { "MASTER EQ", { EQ_LOW_F, EQ_LOMID_F, EQ_HIMID_F, EQ_HIGH_F } }, { "MASTER EQ", { EQ_LOMID_Q, EQ_HIMID_Q, EQ_ON, VOLUME } } },
  { { "SAVE", { WHAT, PLACE, LETTER, REPLACE } }, { "LOAD", { WHAT, LIST, NONE, BACK } }, { "PRESET FOLDER", { FOLDER, NONE, NONE, NONE } } },
  { { "STEPS", { NONE, NONE, NONE, NONE } } },          // see PatternDisplay and HoldKnob
  { { "FILL", { SEQ_FILL_LINE, DRUM_CHAOS, NONE, SEQ_FILL_WHEN } } },
  { { "CHANCE", { CHAIN_ELSE, NONE, NONE, CHAIN_CHANCE_WHEN } } },
  { { "RANDOM", { CHAIN_VELOCITY, CHAIN_LENGTH, NONE, CHAIN_RANDOM_WHEN } } },
  { { "JITTER", { NONE, NONE, NONE, CHAIN_TIMING_WHEN } } },
  { { "DEJA VU", { CHAIN_LOOP, NONE, NONE, NONE } } },
  { { "LENGTH AND SWING", { NONE, NONE, NONE, NONE } } },
  { { "RATE", { F_FEEL, SEQ_TEMPO, SEQ_CLOCK, NONE } } },
  { { "ARPEGGIATOR", { ARP_MODE, ARP_SPEED, ARP_RANGE, ARP_WHEN } } },
  { { "PATTERN", { PATTERN, NONE, NONE, NONE } } },
  { { "PART", { F_PART, PART_LEVEL, VOICE_COUNT, PART_CHANNEL } } },
  { { "VOICES", { VOICE_MODE, VOICE_COUNT, VOICE_DETUNE, VOICE_GLIDE } }, { "MIDI", { PART_CHANNEL, VOICE_BEND, VOICE_WHEEL, NONE } }, { "KEYS AND SEQUENCER", { SEQ_KEYS, SEQ_FOLLOW, NONE, NONE } }, { "EVERY VOICE", { VROW, NONE, NONE, NONE } } },      // the last: see VoicesDisplay
  { { "MODULATION", { ROW, NONE, FIXED, NONE } } },      // see MatrixKnob
  { { "SCALE AND ROOT", { RND_SCALE, SEQ_ROOT, NONE, NONE } } },
};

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
    { "PLAYING", "", { SRC_VELOCITY, SRC_KEY, SRC_WHEEL, SRC_PRESSURE, SRC_RANDOM } }, { "AUDIO", "", { SRC_FOLLOWER, SRC_OSC_A, SRC_OSC_B } },
    { "SEQUENCER", "SEQ ", { SRC_STEP_CV1, SRC_STEP_CV2, SRC_STEP_GATE, SRC_STEP_RAMP, SRC_POSITION, SRC_BRANCH, SRC_SEQ_RANDOM, SRC_SEQ_SLIDE, SRC_SEQ_NOTE, SRC_SEQ_VELOCITY } } };
  return g;
}
static int GroupOfDestination(int i) {
  const int p = kDestinations[i].param;
  static const struct { int first, last, group; } k[] = { { MUL_A, MUL_POST_SRC, 2 }, { FILTER_FREQ, FILTER_MOD_SRC, 4 }, { AMP_ENV, AMP_FX, 5 }, { AMP_RESPONSE, AMP_RESPONSE, 5 }, { OSC_A_TUNE, OSC_B_TUNE - 1, 1 }, { OSC_B_TUNE, OSC_B_TUNE + kOscStride - 1, 3 }, { VEQ_LOW, VEQ_HIGH, 15 }, { VEQ_LOW_F, VEQ_HIGH_F, 15 },
    { ENV1_TYPE, ENV2_TYPE - 1, 6 }, { ENV2_TYPE, ENV3_TYPE - 1, 7 }, { ENV3_TYPE, ENV3_TYPE + kEnvStride - 1, 8 }, { MOD1_RATE, MOD2_RATE - 1, 9 }, { MOD2_RATE, MOD2_RATE + kModStride - 1, 10 },
    { LFO1_RATE, LFO2_RATE - 1, 11 }, { LFO2_RATE, LFO3_RATE - 1, 12 }, { LFO3_RATE, LFO4_RATE - 1, 13 }, { LFO4_RATE, LFO4_RATE + kModStride - 1, 14 },
    { ALL_CHANCE, ALL_TRANSPOSE, 16 }, { CHAIN_CHANCE, CHAIN_TIMING, 16 }, { SEQ_FILL, SEQ_FILL, 16 }, { SEQ_SWING, SEQ_SWING, 16 }, { DRUM_X, DRUM_CHAOS, 16 }, { RND_SPREAD, RND_DEJAVU, 16 }, { EQ_LOW, EQ_HIGH_F, 18 }, { FX_DENSITY, FX_SEED, 17 } };
  for (const auto& b : k) if (p >= b.first && p <= b.last) return b.group;
  return i ? 5 : 0;
}
// What only the sequencers before 0.12 had. Old songs may still have it in a slot, where it does nothing.
static bool IsGone(int i) {
  static const int gone[] = { ALL_CHANCE, KEYS_CHANCE, SEQ_LENGTH, SEQ_RATE, RND_STEPS, RND_JITTER, RND_GATE_BIAS, RND_WIDTH, DRUM_FILL1, DRUM_FILL2, DRUM_FILL3 };
  for (int p : gone) if (kDestinations[i].param == p) return true;
  return false;
}
static const std::vector<Group>& DestinationGroups() {
  static std::vector<Group> g;
  if (g.empty()) {
    g = { { "NONE", "", {} }, { "OSC A", "A ", {} }, { "MIX / RM", "", {} }, { "OSC B", "B ", {} }, { "FILTER", "", {} }, { "AMP, PART", "", {} }, { "ENV 1", "ENV 1 ", {} }, { "ENV 2", "ENV 2 ", {} }, { "ENV 3", "ENV 3 ", {} },
      { "MOD 1", "MOD 1 ", {} }, { "MOD 2", "MOD 2 ", {} }, { "LFO 1", "LFO 1 ", {} }, { "LFO 2", "LFO 2 ", {} }, { "LFO 3", "LFO 3 ", {} }, { "LFO 4", "LFO 4 ", {} }, { "VOICE EQ", "VOICE ", {} }, { "SEQUENCER", "NOTE ", {} }, { "EFFECTS", "FX ", {} }, { "MASTER EQ", "MASTER ", {} } };
    for (int i = 0; i < kNumDestinations; ++i) if (!IsGone(i)) g[GroupOfDestination(i)].items.push_back(i);
    // The sequencer: first its knobs, from left to right.
    static const int knobs[] = { SEQ_FILL, DRUM_X, DRUM_Y, CHAIN_CHANCE, CHAIN_RANDOM, CHAIN_TIMING, RND_DEJAVU, SEQ_SWING };
    auto Place = [](int i) { int n = 0; while (n < Count(knobs) && knobs[n] != kDestinations[i].param) ++n; return n; };
    for (Group& k : g) if (!strcmp(k.name, "SEQUENCER")) std::stable_sort(k.items.begin(), k.items.end(), [&](int a, int b) { return Place(a) < Place(b); });
  }
  return g;
}
static std::vector<int> InOrder(const std::vector<Group>& g) { std::vector<int> r; for (const Group& k : g) r.insert(r.end(), k.items.begin(), k.items.end()); return r; }

struct Name { const char* name; int param; Section section; };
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
  { "mod rate", MOD1_RATE, S_MOD }, { "mod shape", MOD1_SHAPE, S_MOD }, { "mod slope", MOD1_SLOPE, S_MOD }, { "mod smoothness", MOD1_SMOOTH, S_MOD }, { "mod shift", MOD1_SHIFT, S_MOD },
  { "fx density", FX_DENSITY, S_FX }, { "fx size", FX_SIZE, S_FX }, { "fx shape", FX_SHAPE, S_FX }, { "fx time", FX_TIME, S_FX }, { "fx pitch", FX_PITCH, S_FX },
  { "fx feedback", FX_FEEDBACK, S_FX }, { "fx dry/wet", FX_DRYWET, S_FX }, { "fx reverb", FX_REVERB, S_FX },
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
    if (alone_) { std::string text; std::vector<float> v(kNumHost); if (library::ReadSession(&text)) ReadSetup(text, v.data(), &bank_); }      // as the sound engine has done
    help_on_ = library::HelpOn();
    library::Folder();           // brings the presets along from before the change of name
    setGeometryConstraints(830, 358, true);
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
    if (o < 0) value_.all[i] = v;
    else if (o == 0) sounding_ = n;
    else if (o <= kNumParts) position_[o - 1] = n;
    else if (o == 1 + kNumParts) pressed_ = n;
    else if (o == 2 + kNumParts + 8 + kUsedWords) playing_ = n;
    else if (o >= 2 + kNumParts + 8) used_[std::min(o - 10 - kNumParts, int(kUsedWords) - 1)] = n;
    else { if (n && n != event_[(o - 2 - kNumParts) % 8]) { event_[(o - 2 - kNumParts) % 8] = n; events_.push_back(n); } return; }      // in uiIdle, when all of them are here
    repaint();
  }
  void stateChanged(const char* key, const char* text) override {
    int i, k;
    if (sscanf(key, "pattern%d-%d", &i, &k) != 2 || i < 1 || i > kNumPatterns || k < 1 || k > kNumParts) return;
    auto p = std::make_shared<PartPattern>();
    bank_.at[i - 1][k - 1] = ReadPattern(text, p.get()) && !p->empty() ? p : nullptr;
    repaint();
  }

  // ---- drawing ----
  void onNanoDisplay() override {
    if (!getContext()) return;      // no 3D graphics on this computer: an empty window, but sound
    const float w = getWidth(), h = getHeight();
    drawn_ = int(w);
    // One scale and one offset for everything. A window of another shape gets an even border.
    scale_ = std::min(w / panel::kWidth, h / panel::kHeight);
    left_ = .5f * (w - scale_ * panel::kWidth); top_ = .5f * (h - scale_ * panel::kHeight);
    beginPath(); rect(0, 0, w, h); fillColor(Color(232, 234, 235)); fill();
    translate(left_, top_);
    scale(scale_, scale_);
    beginPath(); rect(0, 0, panel::kWidth, panel::kHeight);
    fillPaint(imagePattern(0, 0, panel::kWidth, panel::kHeight, 0, panel_, 1)); fill();


    // Rings: all lit dots in one path. While a step is held, the knobs that step has its own value for are the bright ones.
    for (int own = hold_ < 0; own < 2; ++own) {
    beginPath();
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      const panel::Knob& k = panel::kKnobs[i];
      const int p = KnobParam(i);
      const float n = Norm(p);
      if (!strncmp(k.name, "display knob ", 13) && KnobName(k.name[13] - '1').empty()) continue;
      if (n < 0 || (hold_ >= 0 && own != OwnValue(p)) || Dead(Param(knob_[i]))) continue;
      const bool bipolar = p >= VOICE1_PAN || (k.bipolar && p > LOCKR) || IsDepth(p) || (p >= F_MICRO && p <= F_CHORD1) || p == F_NOTE || p == F_CV1 || p == F_CV2;
      const int last = int(n * (k.leds - 1) + .5f), mid = (k.leds - 1) / 2;
      const int a = IsSource(p) ? last : bipolar ? std::min(mid, last) : 0, b = IsSource(p) ? last : bipolar ? std::max(mid, last) : last;
      for (int j = a; j <= b; ++j) {
        const float t = (-135.0f + 270.0f * j / (k.leds - 1)) * float(M_PI) / 180;
        circle(k.x + k.ring * sinf(t), k.y - k.ring * cosf(t), .85f);
      }
    }
    fillColor(own ? kOrange : Color(246, 190, 130)); fill();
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
      if (!strncmp(n, "layer ", 6)) { if (!layer_ || LayerOf(n) == layer_) Cap(i, kRed); }
      if (!strncmp(n, "bar ", 4)) BarCap(i, atoi(n + 4) - 1);
      if (Is("part") && Picking()) Cap(i, kWarm);
      if (Is("help") && help_on_) Cap(i, kTeal);
      if (Is("scale") && section_ == S_SCALE) Cap(i, kWarm);
      const bool held = hold_ >= 0;
      if (Is("mute") && value_[PART_MUTE] > .5f) Cap(i, kRed);
      if (Is("arp") && value_[ARP_MODE] > .5f) Cap(i, kTeal);
      if (Is("matrix") && section_ == S_MATRIX) Cap(i, kWarm);
      if (Is("setup") && section_ == S_SETUP) Cap(i, kWarm);
      if (Is("play") && value_[SEQ_PLAY] > .5f) Cap(i, kTeal);
      if (Is("rec") && rec_) Cap(i, kRed);
      if (Is("fx freeze") && (held ? Trigs(FX_FREEZE) : value_[FX_FREEZE] > .5f || pressed_ & 2)) Cap(i, kTeal);
      if (Is("fx seed") && (held ? Trigs(FX_SEED) : value_[FX_SEED] > .5f || pressed_ & 1)) Cap(i, kOrange);
      if (Is("load") && section_ == S_SOUNDS && page_) Cap(i, kWarm);
      if (Is("save") && section_ == S_SOUNDS && !page_) Cap(i, confirm_ ? kRed : kWarm);
      if (Is("paste") && copied_.kind) Dot(i, 0, kWarm);
    }
    Display();
    Tooltip();
  }

  void Dot(int i, float dy, Color c) { beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y + dy, 1.5f); fillColor(c); fill(); }
  static int LayerOf(const char* n) { return n[6] == 'a' ? n[7] == 'l' ? 0 : 1 : n[6] == 'f' ? 2 : 3; }
  // One sequence, in the colors of a Monomachine, and one-shots as on an Octatrack. Red: the step has the trigger that is
  // chosen under TRIG SELECT. Yellow: it has it as a one-shot. Green: it has only something else. With ALL: red or yellow for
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
    if (Picking()) { if (n < kNumParts) PartCap(i, n); else Cap(i, Color(205, 208, 211)); return; }
    const int step = bar_ * 16 + n;
    if (step >= p.length) Cap(i, Color(205, 208, 211));
    const bool held = holds_.count(step) > 0, next = rec_ && step == step_ && !position_[value_.part];
    const Look look = LookOf(step);
    if (look != DARK && !(p.HasLocks(step) && !held && blink_)) { const Color c = look == GREEN ? kGreen : look == RED ? kRed : kYellow; Cap(i, step < p.length ? c : Color(c, Color(205, 208, 211), .72f)); }
    if (step == position_[value_.part] - 1) {
      beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 2.5f); fillColor(Color(255, 255, 255)); fill();
      beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 1.9f); fillColor(kTeal); fill();
    }
    if (held || next) { beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 5.0f); strokeWidth(1.1f); strokeColor(held ? Color(25, 29, 32) : kRed); stroke(); }
  }
  void BarCap(int i, int n) {
    if (n * 16 >= Pat().length) Cap(i, n == bar_ ? Color(225, 205, 175) : Color(205, 208, 211)); else if (n == bar_) Cap(i, kWarm);
    if (position_[value_.part] && (position_[value_.part] - 1) / 16 == n) Dot(i, 0, kTeal);
  }
  void PartCap(int i, int n) {
    if (n == value_.part) Cap(i, kWarm); else if (value_.all[HostIndex(n, VOICE_COUNT)] < .5f) Cap(i, Color(205, 208, 211));
    if (value_.all[HostIndex(n, PART_MUTE)] > .5f) Dot(i, 0, kRed); else if (position_[n] && !bank_.Get(Chosen(), n).empty()) Dot(i, 0, kTeal);
  }

  static const Color* SourceColour(int from) { return from == SRC_OFF ? NULL : from <= SRC_ENV3 ? &kTeal : from <= SRC_MOD2 ? &kPink : from >= SRC_LFO1 && from <= SRC_LFO4 ? &kBlue : &kAmber; }
  // PATTERN: the one that plays is full, and the one that waits for its turn blinks.
  bool Waits() const { return playing_ > 0 && position_any() && playing_ != Chosen() + 1; }
  bool position_any() const { for (int n : position_) if (n) return true; return false; }
  void Leds() {
    int seen[9] = { 0 }, light = 0;
    for (int i = 0; i < Count(panel::kLeds); ++i) {
      const panel::Spot& s = panel::kLeds[i];
      const char* n = s.name;
      const Color* c = NULL;
      if (!strcmp(n, "pattern light")) { const int k = light++; if (k == (Waits() ? playing_ - 1 : Chosen()) || (k == Chosen() && blink_)) c = &kWarm; if (c) { beginPath(); circle(s.x, s.y, 1.2f); fillColor(*c); fill(); strokeWidth(.25f); strokeColor(Color(29, 33, 36)); stroke(); } continue; }
      const Section at = SourceSection(n);
      if (at != NUM_SECTIONS) { if (patch_ && section_ == at) c = &kTeal; }
      else if (int slot = SlotLight(n)) {              // teal: envelope, pink: modulator, blue: LFO, amber: played or heard. Full with a dark rim: the slot the knob has now. Faint: also in use
        const int k = (slot - 1) / 4, j = (slot - 1) % 4;
        const Ref r = RefOf(k, j);
        c = r.source < 0 ? NULL : SourceColour(int(See(r.source)));
        const bool on = sel_[k] == j;
        if (!on && !c) continue;
        beginPath(); circle(s.x, s.y, on ? 1.2f : 1.05f); fillColor(!c ? Color(195, 201, 204) : on ? *c : Faint(*c, .38f)); fill();
        strokeWidth(on ? .3f : .2f); strokeColor(on ? Color(29, 33, 36) : *c); stroke();
        continue;
      }
      else if (const int d = KnobLight(n)) { const int slot = SlotOf(d); if (slot >= 0) c = SourceColour(int(value_[SlotParam(slot)])); }
      else if (IsModel(n)) {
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
      else if (!strncmp(n, "choose ", 7)) {
        const int m = ModOf(n), from = Cabled(SRC_MOD1, 2), lfo = Cabled(SRC_LFO1, 4);
        if (m == (from >= 0 ? from : lfo >= 0 ? lfo + 2 : mod_)) c = m < 2 ? &kPink : &kBlue;
      }
      else if (!strcmp(n, "mod range")) { if (See(ModBase() + MOD1_RANGE - MOD1_RATE) > .5f) c = &kAmber; }
      else if (!strcmp(n, "mod cycle")) { if (mod_ > 1 || See(ModBase() + MOD1_CYCLE - MOD1_RATE) > .5f) c = &kAmber; }
      else if (!strcmp(n, "eq voice")) { if (voice_eq_) c = &kTeal; }
      else if (!strcmp(n, "eq master")) { if (!voice_eq_) c = &kTeal; }
      else if (!strcmp(n, "fx quality")) { if (seen[7]++ == int(See(FX_QUALITY))) c = &kTeal; }
      else if (!strcmp(n, "fx type")) { if (!seen[8]++) c = &kTeal; }
      else if (!strcmp(n, "notes from")) { const int from = int(value_[CHAIN_FOR]); if (seen[6]++ ? from != 0 : from != 1) { beginPath(); circle(s.x, s.y, 1.6f); fillColor(kTeal); fill(); } }
      if (!c) continue;
      beginPath(); circle(s.x, s.y, !strncmp(n, "choose", 6) || (!strncmp(n, "envelope ", 9) && n[9] < '4') ? 1.15f : 1.4f); fillColor(*c); fill();
    }
  }

  const char* ActsOn() const { const int f = int(value_[CHAIN_FOR]); return f == 0 ? "STEPS ONLY" : f == 1 ? "MIDI ONLY" : "STEPS AND MIDI"; }
  void Display() {
    const float x0 = panel::kDisplayX - 36.5f, x1 = panel::kDisplayX + 36.5f, y = panel::kDisplayY - 126.25f;
    if (hello_until_ < 0) hello_until_ = Clock() + 2.5;
    if (Clock() < hello_until_) {
      Text(panel::kDisplayX, 128.9f + y, "AMBROSIA", 9.0f, kText, ALIGN_CENTER, "600");
      Text(panel::kDisplayX, 135.0f + y, XXL_VERSION, 2.6f, kDim, ALIGN_CENTER, "600");
      return;
    }
    if (Clock() < acts_until_) {
      Text(panel::kDisplayX, 123.0f + y, "CHANCE, RANDOM, JITTER AND DEJA VU ACT ON", 2.9f, kText, ALIGN_CENTER, "600");
      Text(panel::kDisplayX, 132.3f + y, ActsOn(), 6.2f, kText, ALIGN_CENTER, "600");
      return;
    }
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
    const std::vector<Page>& pages = kPages[section_];
    const Page& page = pages[page_ % pages.size()];
    char left[64], right[64] = "";
    if (section_ == S_EQ && voice_eq_) snprintf(left, sizeof(left), "VOICE EQ, PART %d", value_.part + 1);
    else if (section_ == S_PART) snprintf(left, sizeof(left), "PART %d", value_.part + 1);
    else snprintf(left, sizeof(left), "%s", page.title);
    if (section_ != S_PART && section_ != S_EQ) { char t[64]; snprintf(t, sizeof(t), "P%d  %.50s", value_.part + 1, left); snprintf(left, sizeof(left), "%s", t); }
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (const Cable* c = Find(shown_)) DescribeCable(c, right, sizeof(right));
    else if (IsExtra(shown_)) DescribeExtra(shown_, right, sizeof(right));
    else if (shown_ >= 0 || shown_ == F_LENGTH || shown_ == F_SPEED || shown_ == F_FEEL) {
      char v[32], l[32], by[40]; Describe(shown_, l, v); MovedBy(shown_, by, sizeof(by));
      snprintf(right, sizeof(right), "%s  %s%s", l, v, by);
    } else if (const int d = Touched()) {       // it was turned while pressed
      const int slot = SlotOf(d); char v[32] = "-", how[32] = "";
      if (slot >= 0) { FormatParam(SLOT1_SRC, value_[SlotParam(slot)], v, 32); FormatParam(SLOT1_AMT, value_[SlotParam(slot) + 2], how, 32); }
      snprintf(right, sizeof(right), "%s < %s  %s", kDestinations[d].name, v, how);
    } else if (section_ == S_OSC_A || section_ == S_OSC_B)
      snprintf(right, sizeof(right), "%s", kModelNames[int(value_[section_ == S_OSC_A ? OSC_A_MODEL : OSC_B_MODEL])]);
    if (section_ == S_SETUP && !right[0]) snprintf(right, sizeof(right), "AMBROSIA %s", XXL_VERSION);      // where the hardware shows it too
    Text(x0, 121.4f + y, left, 3.2f, kText, ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, 3.2f, kText, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    int col = 0;
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      if (strncmp(panel::kKnobs[i].name, "display", 7)) continue;
      const int p = Shift(page.p[col++]);
      if (p == NONE) continue;
      char v[32], l[32];
      Describe(p, l, v);
      const float x = panel::kKnobs[i].x;
      Text(x, 127.1f + y, l, 2.4f, kDim, ALIGN_CENTER, "600");
      Text(x, 132.1f + y, v, strlen(v) > 9 ? 2.6f : 3.3f, kText, ALIGN_CENTER, "600");
    }
    HelpLine(y);
  }

  bool HeldCurve() const { return hold_ >= 0 && lock_to_ != NONE && ((section_ == S_ENV && lock_to_ >= ENV1_TYPE + env_ * kEnvStride && lock_to_ < ENV1_TYPE + (env_ + 1) * kEnvStride) || (section_ == S_MOD && lock_to_ >= ModBase() && lock_to_ < ModBase() + kModStride)); }

  void PatchDisplay(float x0, float x1, float y) {
    char left[64], right[64] = "TURN = CHOOSE THE SOURCE", v[32];
    const char* name = section_ == S_OSC_A ? "OSC A" : section_ == S_OSC_B ? "OSC B" : section_ == S_MUL ? "MIX / RM" : section_ == S_FILTER ? "FILTER" : section_ == S_AMP ? "AMP" : section_ == S_FX ? "EFFECTS" : voice_eq_ ? "VOICE EQ" : "MASTER EQ";
    snprintf(left, sizeof(left), "P%d  %s", value_.part + 1, name);
    const Cable* c = Find(shown_);
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (IsExtra(shown_)) DescribeExtra(shown_, right, sizeof(right));
    else if (c) DescribeCable(c, right, sizeof(right));       // where it comes from, where it goes, how much
    else if (shown_ >= 0) { char l[32]; Describe(shown_, l, v); snprintf(right, sizeof(right), "%s  %s", l, v); }
    Text(x0, 121.4f + y, left, 3.2f, kText, ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, 3.2f, kText, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    HelpLine(y);
    if (const int d = Touched()) {         // any other knob: what moves it, and how much
      const int slot = SlotOf(d);
      const float* const x = display_x_;
      FormatParam(SLOT1_SRC, slot < 0 ? 0 : value_[SlotParam(slot)], v, 32);
      Text(x[0], 127.1f + y, "KNOB", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[0], 132.1f + y, kDestinations[d].name, strlen(kDestinations[d].name) > 9 ? 2.2f : 3.0f, kText, ALIGN_CENTER, "600");
      Text(x[1], 127.1f + y, "MOVED BY", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[1], 132.1f + y, slot < 0 ? "-" : v, strlen(v) > 9 ? 2.2f : 3.0f, kText, ALIGN_CENTER, "600");
      FormatParam(SLOT1_AMT, slot < 0 ? 0 : value_[SlotParam(slot) + 2], v, 32);
      Text(x[3], 127.1f + y, "HOW MUCH", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 132.1f + y, slot < 0 ? "-" : v, 3.0f, kText, ALIGN_CENTER, "600");
      return;
    }
    if (!Nth(section_, 0)) { Text(.5f * (x0 + x1), 131.0f + y, "TURN A KNOB TO PICK WHAT MOVES IT", 3.0f, kText, ALIGN_CENTER, "600"); return; }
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
    std::vector<float> key = p; key.push_back(float(first)); key.push_back(value_[SEQ_TEMPO]);
    if (key != curve_key_) {
      const bool same = curve_key_.size() == key.size() && curve_key_[key.size() - 2] == key[key.size() - 2];
      float window = same ? window_ : 0;
      curve_key_ = key;
      if (env) DrawEnvelope(p.data(), ROWS, &curve_, &window); else { DrawModulator(p.data(), value_[SEQ_TEMPO], ROWS, &curve_, &window); wave_ = WaveName(p.data()); }
      if (same && window != window_) scale_until_ = Clock() + 1.2;
      window_ = window;
    }
    const int shown = hold_ >= 0 && lock_to_ != NONE ? lock_to_ : shown_;
    const int type = env ? int(p[0]) : 0, at = env ? shown - first - 1 : -1;
    const int touched = at >= 0 && at < 18 && type < 2 ? at / 3 : -1;
    // Top line: what this is, and what was touched.
    char left[64], right[64] = "", part[8] = "", t[48];
    snprintf(part, sizeof(part), "P%d  ", value_.part + 1);
    if (!env) snprintf(left, sizeof(left), mod_ < 2 ? "%sMOD %d   %s" : "%sLFO %d   %s", part, mod_ < 2 ? mod_ + 1 : mod_ - 1, wave_);
    else snprintf(left, sizeof(left), "%sENV %d   %s", part, env_ + 1, type == 0 ? "ADSR" : type == 1 ? "STAGES" : "TIDAL");
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (shown >= first && shown < first + size) {
      char l[32], v[32]; DescribeAs(shown, See(shown), l, v);
      snprintf(right, sizeof(right), "%s  %s", l, v);
      if (at >= 0 && at < 18 && at % 3 == 1 && type != 1 && Dead(shown)) snprintf(right, sizeof(right), "KNOB %d: NOTHING IN %s", at / 3 + 1, type ? "TIDAL" : "ADSR");
      if (type == 1 && touched >= 0 && at % 3 < 2) {           // what the block is, and what this does to it
        static const char* const knob[] = { "", "CURVE", "END LEVEL", "TIME", "", "GLIDE", "SHAPE" };
        const int block = int(p[1 + 3 * touched + 2]); const char* const name = block == 0 ? "RAMP" : block == 1 ? "STEP" : "HOLD";
        const SegmentUse use = KnobUse(p.data(), touched);
        if (use == USE_OFF) snprintf(right, sizeof(right), "NOT USED: SEGMENTS IS %d", int(value_[ENV1_COUNT + env_ * kEnvStride]));
        else if (at % 3 && use == USE_HELD) snprintf(right, sizeof(right), "KNOB %d: NOTHING, THE KEY HOLDS IT", touched + 1);
        else snprintf(right, sizeof(right), "%s %d %s  %s", name, touched + 1, at % 3 ? knob[use] : block ? "LEVEL" : "TIME", v);
      }
    }
    if (hold_ >= 0) { snprintf(t, sizeof(t), "STEP %d  ", hold_ + 1); memmove(left + strlen(t), left, sizeof(left) - strlen(t)); memcpy(left, t, strlen(t)); left[sizeof(left) - 1] = 0; Box(x0 - 1, 117.7f + y, x1 - x0 + 2, 4.4f, .6f, kText); }
    const Color ink = hold_ >= 0 ? Color(12, 12, 12) : kText;
    Text(x0, 120.9f + y, left, 3.0f, ink, ALIGN_LEFT, "600");
    Text(x1, 120.9f + y, right, 3.0f, ink, ALIGN_RIGHT, "600");
    // The curve.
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
      for (int x = 0; x < Curve::WIDTH; ++x) if (curve_.low[x] <= curve_.high[x] && (all || curve_.segment[x] == touched) == bool(bright)) Dots(x, std::max(0, curve_.low[x] - (bright ? 1 : 0)), curve_.high[x]);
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
    if (curve_.key_up >= 0 && curve_.key_up < 225) Text(x0 + (curve_.key_up + 3) * dot, (type == 2 ? 133.1f : 124.3f) + y, "KEY UP", 2.0f, kDim, ALIGN_LEFT, "600");
    if (curve_.num_next) Text(x1, 124.3f + y, "NOTE = NEXT STEP", 1.9f, kDim, ALIGN_RIGHT, "600");
    if (curve_.seconds < .1f) snprintf(t, sizeof(t), "SCREEN = %.0f ms", curve_.seconds * 1000); else snprintf(t, sizeof(t), "SCREEN = %.3g s", curve_.seconds);
    Text(x1, 133.0f + y, t, 2.1f, Clock() < scale_until_ ? kText : kDim, ALIGN_RIGHT, "600");
    if (!env) {
      const float hz = ModHz(p.data(), value_[SEQ_TEMPO]);
      if (hz < .1f) snprintf(t, sizeof(t), "%s = %.0f s", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "1 CYCLE" : "LENGTH", 1 / hz);
      else if (hz < 2) snprintf(t, sizeof(t), "%s = %.1f s", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "1 CYCLE" : "LENGTH", 1 / hz);
      else snprintf(t, sizeof(t), hz < 100 ? "%s = %.0f ms" : "%s = %.1f ms", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "1 CYCLE" : "LENGTH", 1000 / hz);
      Text(.5f * (x0 + x1), 133.1f + y, t, 2.1f, kDim, ALIGN_CENTER, "600");
    }
    BottomLine(y, env && type != 1 && hold_ < 0 ? 3 : 0);
  }
  // The four knobs below, in one line under a picture.
  void BottomLine(float y, int from = 0) {
    for (int i = from; i < 4; ++i) {
      const int p = DisplayKnob(i);
      if (p == NONE) continue;
      char l[32], v[32], t[80]; Describe(p, l, v);
      if (hold_ >= 0 && lock_to_ != NONE && p <= LOCKV) { snprintf(l, sizeof(l), p <= LOCKR ? "RANDOM" : "VALUE"); if (p <= LOCKR) { const PatternLock* o = FindLock(p); snprintf(v, sizeof(v), "+/-%.0f %%", o ? 100 * o->random : 0.0f); } else { char unused[32]; DescribeAs(Target(p), See(Target(p)), unused, v); } }
      snprintf(t, sizeof(t), "%s %s", l, v);
      Text(display_x_[i], 136.1f + y, t, strlen(t) > 14 ? 2.0f : 2.3f, shown_ == p ? kText : kDim, ALIGN_CENTER, "600");
    }
  }
  // The name under a display knob; empty: it has nothing to do now.
  static constexpr float kKnobNames = 173.7f;
  std::string KnobName(int k) const {
    const int p = DisplayKnob(k);
    char l[32], v[32];
    if (p == NONE || p == FIXED || hello_until_) return "";
    if (hold_ < 0 && !patch_ && section_ == S_ENV && k < 3 && value_[ENV1_TYPE + env_ * kEnvStride] != 1) return "";      // only STAGES has these
    if (hold_ >= 0 && lock_to_ != NONE && p <= LOCKV) return p <= LOCKR ? "RANDOM" : Target(p) == CHAIN_ELSE ? "ELSE" : "VALUE";
    if (p == ROW) return "LINE";
    if (p == VROW) return "VOICE";
    if (p <= VOICE16_CUTOFF && p >= VOICE1_PAN) { static const char* const own[3] = { "PAN", "TUNE", "CUTOFF" }; return own[(p - VOICE1_PAN) % kOwnStride]; }
    if (p == FROM) return "SOURCE";
    if (p == TO) return "TO";
    if (p == GROUP) return "GROUP";
    if (p == WHAT) return "WHAT";
    if (p == LIST) return "PRESET";
    if (p == BACK) return "UNDO";
    if (p == PLACE) return "CURSOR";
    if (p == LETTER) return "LETTER";
    if (p == REPLACE) return "REPLACE";
    if (p == FOLDER) return "OPEN";
    if (p == F_ROWVALUE) return "VALUE";
    if (p == F_ROWRANDOM) return "RANDOM";
    if (section_ == S_MATRIX) return k == 1 ? "SOURCE" : "DEPTH";
    if (patch_) {
      if (Touched()) return k == 1 ? "MOVED BY" : "HOW MUCH";
      const Cable* c = Nth(section_, k); return c ? c->label : "";
    }
    Describe(p, l, v);
    return l;
  }
  int DisplayKnob(int k) const { for (int i = 0; i < Count(panel::kKnobs); ++i) if (!strncmp(panel::kKnobs[i].name, "display knob ", 13) && panel::kKnobs[i].name[13] == '1' + k) return KnobParam(i); return NONE; }

  void Text(float x, float y, const char* s, float size, Color c, int align, const char* font) {
    fontFace(font); fontSize(size * 1.2f); fillColor(c); textAlign(align | ALIGN_BASELINE); text(x, y, s, NULL);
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
    if (voice_eq_ && p >= EQ_LOW && p <= EQ_ON) return p == EQ_ON ? NONE : p < EQ_LOW_F ? p - EQ_LOW + VEQ_LOW : p - EQ_LOW_F + VEQ_LOW_F;
    return p;
  }
  int ModBase() const { return mod_ < 2 ? MOD1_RATE + mod_ * kModStride : LFO1_RATE + (mod_ - 2) * kModStride; }
  static int ModOf(const char* n) { return n[7] == 'm' ? n[11] - '1' : n[11] - '1' + 2; }        // "choose mod 1", "choose lfo 1"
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
    if (hold_ >= 0) { Say("A STEP CAN ONLY SET SLOT 1"); return; }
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
  // "A FM slot 2 light": 1 + 4 x cable + slot, or 0. "A FM slot": the button, slot 0.
  static int SlotLight(const char* n, bool button = false) {
    const char* end = strstr(n, " slot");
    if (!end || (end[5] == 0) != button) return 0;
    for (const Name& k : kNames) if (!strncmp(k.name, n, end - n) && !k.name[end - n]) if (const Cable* c = Find(k.param)) return 1 + 4 * int(c - kCables) + (button ? 0 : end[6] - '1');
    return 0;
  }

  // In EFFECTS and EQ every knob chooses what moves it, through a free slot.
  int Patch(const Name* n) const {
    const int p = Param(n), d = n && (n->section == S_FX || n->section == S_EQ) ? DestOf(p) : 0;
    if (d && drag_ == DEPTH - d) return drag_;
    if (!n) return p;
    const bool on = patch_ && n->section == section_;
    if (const Cable* c = Find(p)) return on && drag_ != NONE && drag_ == Code(c, false) ? drag_ : Code(c, on);      // turned while pressed: how much
    return on && d && hold_ < 0 ? MOVER - d : p;
  }
  static int DestOf(int p) {            // the destination that is this knob, or 0
    if (p == OSC_A_TUNE) p = OSC_A_FINE; else if (p == OSC_B_TUNE) p = OSC_B_FINE;
    for (int i = 1; p >= 0 && i < kNumDestinations; ++i) if (kDestinations[i].param == p) return i;
    return 0;
  }
  int SlotOf(int d) const {             // the first slot in use that moves it, or -1
    for (int i = 0; i < kNumSlots; ++i) { const int s = SlotParam(i); if (value_[s] > .5f && int(value_[s + 1]) == d) return i; }
    return -1;
  }
  int FreeSlot() {
    for (int i = 0; i < kNumSlots; ++i) { const int s = SlotParam(i); if (value_[s] < .5f || value_[s + 1] < .5f) return i; }
    Say("ALL 32 LINES ARE IN USE");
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
  // "  < MOD 1, ENV 2": what moves this knob
  void MovedBy(int p, char* text, int size) const {
    int n = 0; char v[32]; std::string t;
    auto Add = [&](int source) { if (n++ < 2) { FormatParam(SLOT1_SRC, float(source), v, 32); t += (t.empty() ? "  < " : ", ") + std::string(v); } };
    for (const Cable& c : kCables) if (c.moves == p && int(value_[c.source]) != SRC_OFF && fabsf(value_[c.depth]) >= .005f) Add(int(value_[c.source]));
    if (const int d = DestOf(p)) for (int i = 0; i < kNumSlots; ++i) { const int s = SlotParam(i); if (value_[s] > .5f && int(value_[s + 1]) == d && fabsf(value_[s + 2]) >= .005f) Add(int(value_[s])); }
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
    if (end) for (const Name& k : kNames) if (!strncmp(k.name, n, end - n) && !k.name[end - n]) return DestOf(Shift(k.param));
    return 0;
  }
  // "ENV 1 > TIMBRE  +40 %"
  void DescribeCable(const Cable* c, char* text, int size) const {
    char v[32], d[32];
    FormatParam(c->source, value_[c->source], v, 32); FormatParam(c->depth, value_[c->depth], d, 32);
    snprintf(text, size, "%s > %s  %s", v, c->to, d);
  }
  static Section SourceSection(const char* n) {
    static const struct { const char* name; Section s; } k[] = { { "A source", S_OSC_A }, { "mix source", S_MUL }, { "B source", S_OSC_B }, { "filter source", S_FILTER }, { "amp source", S_AMP }, { "fx source", S_FX }, { "eq source", S_EQ } };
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

  int Param(const Name* n) const { return n ? Shift(n->param) : NONE; }
  int KnobParam(int i) const { return HeldKnob(PlainKnob(i)); }
  int PlainKnob(int i) const {
    const char* n = panel::kKnobs[i].name;
    if (!strncmp(n, "display knob ", 13)) {
      if (hold_ >= 0) return HoldKnob(n[13] - '1');
      if (section_ == S_STEPS) return NONE;
      if (section_ == S_MATRIX) return MatrixKnob(n[13] - '1');
      if (VoiceList()) return n[13] == '1' ? int(VROW) : OwnParam(n[13] - '1');
      if (patch_ && Touched()) return n[13] == '2' ? MOVER - Touched() : n[13] == '4' ? DEPTH - Touched() : NONE;
      if (patch_) { const Cable* c = Nth(section_, n[13] - '1'); return c ? Code(c, true) : int(NONE); }
      const int p = kPages[section_][page_ % kPages[section_].size()].p[n[13] - '1'];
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
  // The ranges of the matrix leave room for later. Only what exists can be chosen.
  static float Top(int p) { return TopOf(p); }
  // Name and value. The envelope controls mean different things in the three types.
  void Describe(int p, char* label, char* value) const {
    if (p < NONE) { DescribeField(p, label, value); return; }
    snprintf(label, 32, "%s", kParams[p].label);
    FormatParam(p, value_[p], value, 32);
    if (p == SEQ_TEMPO && HostTempo()) snprintf(value, 32, "FROM SONG");
    if (IsRate(p)) {
      const int m = p - MOD1_RATE;
      float q[8]; for (int i = 0; i < 8; ++i) q[i] = value_[MOD1_RATE + m + i];
      const float hz = ModHz(q, value_[SEQ_TEMPO]);
      if (q[MOD1_SYNC - MOD1_RATE] > .5f) snprintf(value, 32, "SYNCED"); else snprintf(value, 32, hz < 1 ? "%.2f Hz" : hz < 10 ? "%.1f Hz" : "%.0f Hz", hz);
    }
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
      static const char* const t[6] = { "TIME", "SLOPE", "SHAPE", "SMOOTHNESS", "REDUCE", "MODE" };
      snprintf(label, 32, "%s", t[seg]);
      if (seg == 5) snprintf(value, 32, "%s", v < .33f ? "GATED" : v < .67f ? "ONE SHOT" : "LOOP");
      else if (seg) snprintf(value, 32, "%.0f %%", v * 100);
    } else if (type == 1 && at % 3 < 2) {
      const int kind = int(value_[p - at % 3 + 2]);
      if (at % 3 == 0 && kind) { snprintf(label, 32, "LEVEL %d", seg + 1); snprintf(value, 32, "%.0f %%", v * 100); }
      if (at % 3 == 1) {
        float q[kEnvStride]; for (int i = 0; i < kEnvStride; ++i) q[i] = value_[ENV1_TYPE + e * kEnvStride + i];
        const SegmentUse use = KnobUse(q, seg);
        static const char* const names[] = { "KNOB", "CURVE", "END LEVEL", "LENGTH", "KNOB", "GLIDE", "SHAPE" };
        snprintf(label, 32, "%s %d", names[use], seg + 1);
        if (use == USE_HELD) snprintf(value, 32, "HELD BY KEY");
        if (use == USE_LENGTH) {
          const float s = EnvSeconds(v);
          if (s < 1) snprintf(value, 32, "%.0f ms", s * 1000); else snprintf(value, 32, "%.1f s", s);
        }
      }
    }
  }
  void Set(int p, float v) {
    const ParamInfo& q = kParams[p];
    v = std::max(q.min, std::min(Top(p), v));
    if (IsStepped(q.kind)) v = roundf(v);
    if (v == value_[p]) return;
    ahead_.clear();
    value_[p] = v;
    setParameterValue(uint32_t(value_.Host(p)), v);
    // A new modulation is heard at once.
    if (v > 0) for (int i = 0; i < kNumSlots; ++i) {
      const int s = SlotParam(i);
      if ((p != s && p != s + 1) || value_[s] < .5f || value_[s + 1] < .5f || value_[s + 2] != 0) continue;
      const int to = kDestinations[int(value_[s + 1])].param;
      SetHost(HostIndex(value_.part, s + 2), to == FX_SEED || to == FX_FREEZE ? 1.0f : .3f);
    }
    if (p == VOICE_COUNT) ShareVoices();
  }
  void Edit(int p, bool on) { editParameter(uint32_t(value_.Host(p)), on); }
  void SetHost(int host, float v) {
    if (value_.all[host] == v) return;
    if (host != SEQ_PLAY) ahead_.clear();
    value_.all[host] = v;
    editParameter(uint32_t(host), true); setParameterValue(uint32_t(host), v); editParameter(uint32_t(host), false);
  }
  // There are sixteen voices: what this part takes, the part with the most gives.
  void ShareVoices() {
    for (;;) {
      int sum = 0, most = -1;
      for (int k = 0; k < kNumParts; ++k) {
        const int n = int(value_.all[HostIndex(k, VOICE_COUNT)]);
        sum += n;
        if (k != value_.part && (most < 0 || n > value_.all[HostIndex(most, VOICE_COUNT)])) most = k;
      }
      if (sum <= kNumVoices) return;
      const int h = HostIndex(most, VOICE_COUNT);
      SetHost(h, std::max(0.0f, value_.all[h] - float(sum - kNumVoices)));
    }
  }
  // ---- the pattern ----
  int Chosen() const { return std::max(0, std::min(kNumPatterns - 1, int(value_[PATTERN]) - 1)); }
  const PartPattern& Pat() const { return bank_.Get(Chosen(), value_.part); }
  void Store(int i, int k, std::shared_ptr<const PartPattern> p) {
    if (p && p->empty()) p = nullptr;
    if (!p && !bank_.at[i][k]) return;
    ahead_.clear();
    bank_.at[i][k] = p;
    char key[24]; snprintf(key, sizeof(key), "pattern%d-%d", i + 1, k + 1);
    setState(key, p ? WritePattern(*p).c_str() : "");
    SetHost(kTouched, value_.all[kTouched] > .5f ? 0.0f : 1.0f);       // music programs only look at parameters to see that a song has changed
  }
  template <class F> void Change(F f) { auto p = std::make_shared<PartPattern>(Pat()); f(*p); Store(Chosen(), value_.part, p); }
  template <class F> void ChangeHeld(F f) { Change([&](PartPattern& p) { for (int step : holds_) f(p, step); }); }

  // A click on a step: off, normal, one-shot and off again, for what is chosen under TRIG SELECT. A step that goes off is
  // empty, but clicking on brings back what it had, until another step is clicked or the panel shows something else.
  struct Off { int place = NONE, step = NONE; PatternStep was; std::vector<PatternLock> locks; };
  int Place() const { return (Chosen() * kNumParts + value_.part) * 4 + bar_; }
  void ToggleStep(int step) {
    if (step >= Pat().length) { Say("THE PATTERN IS SHORTER: TURN LENGTH"); return; }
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
  void Tell(const char* what) { char t[64]; snprintf(t, sizeof(t), "%d %s", ++told_, what); setState("panel", t); }
  void Arm(int first, int count) { char t[48]; snprintf(t, sizeof(t), "arm %d %d %d %d", Chosen(), value_.part, first, count); Tell(t); }
  // The one-shots of a step that have played: T_AMP and so on.
  int Used(int step) const {
    if (used_[kUsedWords - 1] >> 3 != (value_.part | Chosen() << 3)) return 0;
    return (used_[step / 7] >> 3 * (step % 7) & 7) << 1;
  }
  bool AnyUsed() const { for (int i = 0; i < Pat().length; ++i) if (Pat().step[i].bits >> kOnce & Used(i)) return true; return false; }
  void Stop() {
    bool runs = false; for (int n : position_) runs |= n > 0;
    const bool arm = value_[SEQ_PLAY] < .5f || !runs;
    SetHost(SEQ_PLAY, 0); rec_ = false;
    if (!arm) { if (AnyUsed()) Explain(help::PLAYED); return; }
    Tell("arm");
    for (const auto& row : bank_.at) for (const auto& p : row) if (p) for (const PatternStep& q : p->step) if (q.bits & T_ONCE) { Explain(help::ARMED); return; }
  }

  // ---- the help line ----
  void Explain(int text, ...) { va_list a; va_start(a, text); vsnprintf(help_, sizeof(help_), help::kTexts[text], a); va_end(a); }
  const char* Hint() const {
    static char t[64]; const char* s = help_;
    if (!*s) {
      if (hold_ >= 0 && (lock_to_ == CHAIN_RANDOM || lock_to_ == CHAIN_CHANCE) && LockOf(lock_to_)) {       // in plain words
        char often[24], what[24]; const int when = LockOf(lock_to_)->when, percent = int(lrintf(100 * See(CHAIN_CHANCE)));
        FormatParam(SEQ_FILL_WHEN, float(when), often, sizeof(often)); FormatParam(CHAIN_ELSE, See(CHAIN_ELSE), what, sizeof(what));
        if (lock_to_ == CHAIN_CHANCE) { if (when) snprintf(t, sizeof(t), "STEP %d: %d %% AS IT IS, ELSE %s (%s)", hold_ + 1, percent, what, often); else snprintf(t, sizeof(t), "STEP %d: %d %% AS IT IS, %d %% %s", hold_ + 1, percent, 100 - percent, what); }
        else snprintf(t, sizeof(t), when && when < W_ROUND ? "STEP %d JUMPS UP TO %.0f SEMITONES, %s OF THE TIME" : when ? "STEP %d JUMPS UP TO %.0f SEMITONES, ROUND %s" : "STEP %d JUMPS UP TO %.0f SEMITONES, EVERY TIME", hold_ + 1, 24 * See(CHAIN_RANDOM), often);
        return t;
      }
      if (hold_ >= 0) { snprintf(t, sizeof(t), help::kTexts[holds_.size() > 1 ? help::HOLDS : help::HOLD], hold_ + 1); s = t; }
      else if (patch_) s = help::kTexts[help::SOURCE];
      else if (section_ == S_RANDOM && See(CHAIN_RANDOM) < .005f) s = help::kTexts[help::RANDOM];
      else if (section_ == S_SCALE) s = help::kTexts[help::SCALE];
      else if (section_ == S_FILL && NoFill()) s = help::kTexts[help::FILL_ZERO];
      else if (section_ == S_FILL && int(value_[SEQ_FILL_LINE]) == DRUM_COIN) s = help::kTexts[help::FILL_COIN];
      else if (section_ == S_DEJA && NothingRandom()) s = help::kTexts[help::DEJA_IDLE];
      else if (section_ == S_SETUP && page_ % 4 == 0) s = help::kTexts[help::VOICES];
    }
    return s;
  }
  void HelpLine(float y) {
    const char* const s = Hint();
    if (*s) Text(panel::kDisplayX, 136.1f + y, s, 2.4f, Shade(.85f), ALIGN_CENTER, "600");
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

  bool Picking() const { return part_pick_ && section_ == S_PART && hold_ < 0; }
  void SelectPart(int k) {
    LetGo(); value_.part = k; shown_ = NONE; part_pick_ = false; patch_ = false; picking_ = NONE;
    if (section_ != S_STEPS && section_ != S_MATRIX) { section_ = S_PART; page_ = 0; }
    if (section_ == S_MATRIX) row_ = SLOTS;
    bar_ = std::min(bar_, (Pat().length - 1) / 16); step_ = 0;
    if (value_[VOICE_COUNT] < .5f) { section_ = S_PART; page_ = 0; message_ = "NO VOICES YET: TURN VOICES"; }
  }
  void Step(int p) { Pick(p, See(p) >= Top(p) ? kParams[p].min : See(p) + 1); }

  // ---- steps are held: every knob, slider and button sets only them ----
  int HeldKnob(int p) const { return hold_ < 0 || p < 0 || !IsLockable(p) ? p : LOCKV - p; }
  static int Target(int code) { return code <= LOCKR ? LOCKR - code : LOCKV - code; }
  const PatternLock* LockOf(int q) const { const int i = hold_ < 0 ? -1 : Pat().Find(hold_, q); return i < 0 ? NULL : &Pat().lock[i]; }
  // Does the step have its own value, or its own randomness, for this?
  const PatternLock* FindLock(int code) const { const PatternLock* l = LockOf(Target(code)); return l && (code <= LOCKR ? l->random > 0 : l->value >= 0) ? l : NULL; }
  bool OwnValue(int p) const { return p <= LOCKV ? FindLock(p) != NULL : IsField(p); }
  bool Trigs(int q) const { const PatternLock* l = LockOf(q); return l && l->value > .5f; }
  static float Place(int q, float v) { return (v - kParams[q].min) / (Top(q) - kParams[q].min); }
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
    ChangeHeld([&](PartPattern& p, int step) { room &= SetLock(p, step, q, value, random, when); });
    if (!room) Say("ALL 256 VALUES OF THE PATTERN ARE IN USE");
  }
  void Unlock(int q) {
    ChangeHeld([&](PartPattern& p, int step) { p.Drop(p.Find(step, q)); });
    lock_to_ = NONE; Say("AS THE KNOB AGAIN");
  }
  // A button has chosen value v.
  void Pick(int p, float v) {
    const int h = HeldKnob(p);
    Touch(h);
    if (h == p) Put(p, v); else PutLock(p, Place(p, v), -1);
  }
  void TrigHeld(int q) { const bool on = Trigs(q); ChangeHeld([&](PartPattern& p, int step) { if (on) p.Drop(p.Find(step, q)); else SetLock(p, step, q, 1, 0, -1); }); lock_to_ = on ? int(NONE) : q; shown_ = NONE; }
  void Hold(int step, bool too) {
    CloseList();
    if (step >= Pat().length) { Say("THE PATTERN IS SHORTER: TURN LENGTH"); return; }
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
    if (p == F_PART) { snprintf(label, 32, "PART"); snprintf(value, 32, "%d", value_.part + 1); return; }
    const int i = FieldAt(p);
    static const char* const names[] = { "NOTE", "VELOCITY", "LENGTH", "WHEN", "CHORD 2", "CHORD 3", "CHORD 4", "EARLY / LATE", "CV 1", "CV 2", "WHEN", "REMOVE", "LENGTH", "RATE", "FEEL" };
    snprintf(label, 32, "%s", p <= F_NOTE && p >= F_FEEL ? names[F_NOTE - p] : ""); value[0] = 0;
    switch (p) {
      case F_NOTE: if (Pat().step[NoteStep()].bits & T_NOTE || hold_ >= 0) FormatParam(SEQ_ROOT, value_[SEQ_ROOT] + i - 48, value, 32); else snprintf(value, 32, "-"); break;
      case F_VEL: snprintf(value, 32, "%d %%", i); break;
      case F_LEN: if (Lengths()[i] < 0) snprintf(value, 32, "TIE"); else snprintf(value, 32, "%.4g", Lengths()[i]); break;
      case F_WHEN: case F_LWHEN: FormatParam(SEQ_FILL_WHEN, float(i), value, 32); break;
      case F_CHORD1: case F_CHORD2: case F_CHORD3: if (i == 48) snprintf(value, 32, "-"); else FormatParam(SEQ_ROOT, value_[SEQ_ROOT] + Pat().step[std::max(0, hold_)].note + i - 48, value, 32); break;
      case F_MICRO: if (i == 50) snprintf(value, 32, "ON TIME"); else snprintf(value, 32, "%d %% %s", abs(i - 50), i < 50 ? "EARLY" : "LATE"); break;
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
    if (copied_.kind == C_PATTERN) { for (int k = 0; k < kNumParts; ++k) copied_.all[k] = bank_.at[Chosen()][k]; Say("THE PATTERN IS COPIED"); return; }
    const int first = copied_.kind == C_STEP ? hold_ : bar_ * 16, count = copied_.kind == C_STEP ? 1 : 16;
    const PartPattern& p = Pat();
    for (int i = 0; i < count; ++i) copied_.step[i] = p.step[first + i];
    for (int i = 0; i < p.num_locks; ++i) if (p.lock[i].step >= first && p.lock[i].step < first + count) { copied_.locks.push_back(p.lock[i]); copied_.locks.back().step -= short(first); }
    Say(count == 1 ? "THE STEP IS COPIED" : "THE BAR IS COPIED");
  }
  static void Wipe(PartPattern& p, int first, int count) {
    for (int i = first; i < first + count; ++i) p.step[i] = PatternStep();
    for (int i = p.num_locks; i--;) if (p.lock[i].step >= first && p.lock[i].step < first + count) p.Drop(i);
  }
  void Paste() {
    const int kind = copied_.kind, to = What();
    if (!kind) { Say("NOTHING COPIED YET"); return; }
    if (kind == C_PATTERN) { for (int k = 0; k < kNumParts; ++k) { Store(Chosen(), k, copied_.all[k]); char t[48]; snprintf(t, sizeof(t), "arm %d %d 0 %d", Chosen(), k, int(kMaxSteps)); Tell(t); } Say("THE PATTERN IS PASTED"); return; }
    if (kind != to) { Say(kind == C_STEP ? "A STEP IS COPIED: CLICK THE NUMBER OF ONE" : "A BAR IS COPIED: CHOOSE ONE"); return; }
    bool room = true;
    auto Put = [&](PartPattern& p, int first) {
      Wipe(p, first, kind == C_STEP ? 1 : 16);
      for (int i = 0; i < (kind == C_STEP ? 1 : 16); ++i) p.step[first + i] = copied_.step[i];
      for (PatternLock l : copied_.locks) { l.step += short(first); room &= p.Put(l); }
      p.length = std::max(p.length, kind == C_STEP ? 1 : first + 16);
    };
    if (kind == C_STEP) { ChangeHeld(Put); for (int step : holds_) Arm(step, 1); } else { Change([&](PartPattern& p) { Put(p, bar_ * 16); }); Arm(bar_ * 16, 16); }
    Say(!room ? "PASTED, BUT NOT ALL VALUES HAD ROOM" : kind == C_STEP ? "THE STEP IS PASTED" : "THE BAR IS PASTED");
  }
  void Clear() {
    if (section_ == S_MATRIX && hold_ < 0) { if (!RowEmpty()) ClearRow(); return; }
    if (VoiceList()) { for (int k = 1; k < 4; ++k) Put(OwnParam(k), 0); Say("THIS VOICE PLAYS AS THE PART SAYS"); return; }
    if (hold_ < 0 && section_ != S_STEPS && section_ != S_PATTERN) { Say("PRESS BAR 1 TO 4 TO SEE THE STEPS FIRST"); return; }      // never what is not on the display
    const int kind = What();
    if (kind == C_PATTERN) { for (int k = 0; k < kNumParts; ++k) Store(Chosen(), k, nullptr); Say("THE PATTERN IS EMPTY"); return; }
    if (kind == C_STEP) ChangeHeld([&](PartPattern& p, int step) { Wipe(p, step, 1); }); else Change([&](PartPattern& p) { Wipe(p, bar_ * 16, 16); });
    lock_to_ = NONE;
    Say(kind == C_STEP ? "THE STEP IS EMPTY" : "THE BAR IS EMPTY");
  }

  // ---- the pattern on the display ----
  static constexpr float kBoxTop = 124.6f, kBoxStep = 5.6f;
  void PickPattern(int i) { const int was = bar_; Put(PATTERN, float(i + 1)); bar_ = std::min(was, (Pat().length - 1) / 16); snprintf(slot_text_, sizeof(slot_text_), "PATTERN %d", i + 1); message_ = slot_text_; note_step_ = NONE; }
  // The eight parts: a number on the display, steps 1 to 8 or display knob 1.
  void PartDisplay(float x0, float x1, float y) {
    char t[64], l[32], v[32]; snprintf(t, sizeof(t), "PART %d", value_.part + 1);
    Text(x0, 121.4f + y, t, 3.2f, kText, ALIGN_LEFT, "600");
    if (shown_ >= 0 && !message_) { Describe(shown_, l, v); snprintf(t, sizeof(t), "%s  %s", l, v); }
    Text(x1, 121.4f + y, message_ ? message_ : shown_ >= 0 ? t : part_pick_ ? "CLICK A PART, OR STEP 1 TO 8" : "CLICK A PART", message_ || shown_ >= 0 ? 3.2f : 2.5f, message_ || shown_ >= 0 ? kText : kDim, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 122.6f + y, x1 - x0, .2f); fillColor(kLine); fill();
    const float w = (x1 - x0) / kNumParts;
    for (int k = 0; k < kNumParts; ++k) {
      const int voices = int(value_.all[HostIndex(k, VOICE_COUNT)]); const bool mute = value_.all[HostIndex(k, PART_MUTE)] > .5f, here = k == value_.part;
      if (here) Box(x0 + k * w + .3f, 123.5f + y, w - .6f, 9.7f, .6f, kText);
      const Color c = here ? Color(12, 12, 12) : voices ? kText : kLine;
      snprintf(t, sizeof(t), "%d", k + 1); Text(x0 + (k + .5f) * w, 128.6f + y, t, 5, c, ALIGN_CENTER, "600");
      if (mute) snprintf(t, sizeof(t), "MUTED"); else if (voices) snprintf(t, sizeof(t), voices == 1 ? "1 VOICE" : "%d VOICES", voices); else snprintf(t, sizeof(t), "EMPTY");
      Text(x0 + (k + .5f) * w, 132.1f + y, t, 2.0f, c, ALIGN_CENTER, "600");
    }
    BottomLine(y);
  }
  // A click on a part, on the name of the pattern over the steps, or on a pattern.
  bool ClickList(float x, float y) {
    if (!OnDisplay(x, y) || hold_ >= 0 || patch_ || hello_until_) return false;
    const float a = (x - panel::kDisplayX + 36.5f) / 73, b = y - panel::kDisplayY + 126.25f;
    if (a < 0 || a >= 1) return false;
    if (section_ == S_PART && b > 123 && b < 133.5f) { SelectPart(int(a * kNumParts)); return true; }
    if (section_ == S_STEPS && b < 122.3f && x > name_x0_ && x < name_x1_) { Show(S_PATTERN); shown_ = NONE; return true; }
    if (section_ == S_PATTERN && b > kBoxTop - 1 && b < kBoxTop + 2 * kBoxStep) { PickPattern(std::min(15, int(a * 8) + 8 * int((b - kBoxTop + 1) / (kBoxStep + .5f)))); return true; }
    return false;
  }
  void PatternDisplay(float x0, float x1, float y) {
    char left[64], t[32]; const PartPattern& p = Pat();
    if (section_ == S_PATTERN) {
      snprintf(left, sizeof(left), "PATTERN %d", Chosen() + 1);
      Text(x0, 121.4f + y, left, 3.2f, kText, ALIGN_LEFT, "600");
      Text(x1, 121.4f + y, message_ ? message_ : "CLICK A NUMBER.  CLEAR = ALL 8 PARTS", 2.6f, message_ ? kText : kDim, ALIGN_RIGHT, "600");
      beginPath(); rect(x0, 123.0f + y, x1 - x0, .2f); fillColor(kLine); fill();
      for (int i = 0; i < kNumPatterns; ++i) {
        const float w = (x1 - x0) / 8, a = x0 + i % 8 * w, b = kBoxTop + i / 8 * kBoxStep + y;
        bool used = false; for (int k = 0; k < kNumParts; ++k) used |= bank_.at[i][k] != nullptr;
        if (i == Chosen()) Box(a + .4f, b, w - .8f, kBoxStep - .8f, .5f, kText);
        snprintf(t, sizeof(t), "%d", i + 1);
        Text(a + .5f * w, b + 3.5f, t, 3.2f, i == Chosen() ? Color(12, 12, 12) : used ? kText : kLine, ALIGN_CENTER, "600");
      }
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
    else Text(x1, 120.9f + y, message_ ? message_ : rec_ ? position_[value_.part] ? "REC: PLAY" : "REC: ONE STEP AT A TIME" : layer_ ? "DRAG = ITS NOTE" : "DRAG = NOTE, RIGHT-CLICK = HOLD", message_ && strlen(message_) < 24 ? 2.6f : 2.1f, message_ || rec_ ? kText : kDim, ALIGN_RIGHT, "600");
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
    char left[64], right[64] = "", l[32], v[32], t[64]; const PartPattern& p = Pat();
    Describe(knob, l, v);
    snprintf(left, sizeof(left), "P%d  %s  %s%s", value_.part + 1, l, v, knob == F_LENGTH ? p.length == 1 ? " STEP" : " STEPS" : "");
    const bool chain = section_ >= S_CHANCE && section_ <= S_DEJA;
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (knob >= 0 && SlotOf(DestOf(knob)) >= 0 && DestOf(knob)) { MovedBy(knob, right, sizeof(right)); }
    else if (chain && value_[CHAIN_FOR] < 1.5f) snprintf(right, sizeof(right), "%s", ActsOn());
    else if (knob == F_SPEED) snprintf(right, sizeof(right), "%s", HostTempo() ? "THE SONG SETS THE TEMPO" : "ONE BAR OF 4 BEATS");
    Text(x0, 121.6f + y, left, 4.4f, kText, ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, strlen(right) > 24 ? 2.0f : 2.4f, message_ ? kText : kDim, ALIGN_RIGHT, "600");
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
      if (!hint[0]) hint = "EXAMPLE, WITH A NOTE ON EVERY STEP";
    }
    bool room = false; for (int i = first; i < std::min(p.length, first + 16); ++i) room |= !p.step[i].bits;
    if (section_ == S_FILL && !room && !hint[0]) hint = "FILL PLAYS BETWEEN STEPS, AND HERE ALL ARE SET";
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
    if (step >= Pat().length) snprintf(slot_text_, sizeof(slot_text_), "LENGTH IS %d: TURN IT UP", Pat().length);
    else if (!(q.bits & T_NOTE)) snprintf(slot_text_, sizeof(slot_text_), "STEP %d HAS NO NOTE: CLICK BUTTON %d", step + 1, step % 16 + 1);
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
    float& now = const_cast<XxlUi*>(this)->value_[p];
    const float keep = now; now = v; Describe(p, label, value); now = keep;
  }
  // "TIMBRE  62 % +/-20 %  1 OF 2"
  void DescribeLock(const PatternLock& l, char* text, int size) const {
    char unused[32], v[32] = "", w[24] = "", when[36] = "";
    if (l.value >= 0) DescribeAs(l.to, LockedValue(l.to, l.value), unused, v);
    if (l.random > 0) snprintf(w, sizeof(w), " +/-%.0f %%", l.random * 100);
    if (l.when) { when[0] = when[1] = ' '; FormatParam(SEQ_FILL_WHEN, l.when, when + 2, 32); }
    snprintf(text, size, "%s  %s%s%s", ShortName(l.to).c_str(), v, w, when);
  }
  static std::string ShortName(int q) {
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
    else if (hold_page_ == 2) snprintf(right, sizeof(right), "%d OWN VALUE%s   3/3", count, count == 1 ? "" : "S");
    else snprintf(right, sizeof(right), "KNOBS SET %s   %d/%d", holds_.size() > 1 ? "THESE STEPS" : "ONLY THIS STEP", hold_page_ + 1, pages);
    Box(x0 - 1, 117.7f + y, x1 - x0 + 2, 5.2f, .6f, kText);       // turned around, so that nobody misses that a step is held
    Text(x0, 121.4f + y, left, 3.2f, Color(12, 12, 12), ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, strlen(right) > 20 ? 2.4f : 3.0f, Color(12, 12, 12), ALIGN_RIGHT, "600");
    if (hold_page_ == 2 && lock_to_ == NONE) {           // what this step does differently
      int n = 0;
      for (int i = 0; i < p.num_locks; ++i) if (p.lock[i].step == hold_) { if (n < 6) { DescribeLock(p.lock[i], t, sizeof(t)); HoldLine(n, t, x0, y); } ++n; }
      if (n > 6) { snprintf(t, sizeof(t), "+%d", n - 6); Text(x1, 131.0f + y, t, 2.2f, kDim, ALIGN_RIGHT, "600"); }
      Text(display_x_[3], 136.1f + y, "PRESS = REMOVE ALL", 2.1f, kDim, ALIGN_CENTER, "600");
      return;
    }
    for (int k = 0; k < 4; ++k) {
      const int q = HoldKnob(k);
      if (q == NONE) continue;
      if (q <= LOCKR) { const PatternLock* o = FindLock(q); snprintf(l, 32, "RANDOM"); snprintf(v, 32, "+/-%.0f %%", o ? 100 * o->random : 0.0f); }
      else if (q <= LOCKV) { char unused[32]; DescribeAs(Target(q), See(Target(q)), unused, v); snprintf(l, 32, Target(q) == CHAIN_ELSE ? "ELSE" : FindLock(q) ? "VALUE" : "AS THE KNOB"); }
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
      if (i == row_ || (int(value_[kCables[i].source]) != SRC_OFF && fabsf(value_[kCables[i].depth]) >= .005f)) r.push_back(i);
    const PartPattern& p = Pat();
    std::vector<int> locks; for (int i = 0; i < p.num_locks; ++i) locks.push_back(LOCKS + i);
    std::stable_sort(locks.begin(), locks.end(), [&](int a, int b) { return p.lock[a - LOCKS].step < p.lock[b - LOCKS].step; });
    r.insert(r.end(), locks.begin(), locks.end());
    return r;
  }
  // It opens where you want to be: the slot of the knob you touched, or the first empty one.
  void OpenMatrix(Section from) {
    int i = Touched() ? SlotOf(Touched()) : -1;
    for (int k = 0; k < kNumSlots && i < 0; ++k) if (value_[SlotParam(k)] < .5f && value_[SlotParam(k) + 1] < .5f) i = k;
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
  static const std::vector<Group>& Groups(int p) { return p == TO ? DestinationGroups() : SourceGroups(); }
  static int GroupOf(int p, int item) { const std::vector<Group>& g = Groups(p); for (size_t i = 0; i < g.size(); ++i) for (int k : g[i].items) if (k == item) return int(i); return 0; }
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
    const char* n = cap == NONE ? "" : panel::kCaps[cap].name;
    if (picking_ == TO) {
      if (!strcmp(n, "fx freeze")) p = FX_FREEZE;
      if (!strcmp(n, "fx seed")) p = FX_SEED;
      if (p == NONE) return false;
      if (const int d = DestOf(p)) Answered(TO, d); else Say("THIS ONE CANNOT BE MOVED");
      return true;
    }
    int from = at == S_ENV ? SRC_ENV1 + env_ : at == S_MOD ? (mod_ < 2 ? SRC_MOD1 + mod_ : SRC_LFO1 + mod_ - 2) : at == S_OSC_A ? SRC_OSC_A : at == S_OSC_B ? SRC_OSC_B : at == S_RANDOM ? SRC_SEQ_RANDOM : SRC_OFF;
    if (!strncmp(n, "step", 4)) from = SRC_STEP_CV1;
    if (from) Answered(FROM, from); else if (p != NONE) Say("THIS ONE IS NOT A SOURCE"); else return false;
    return true;
  }
  static constexpr float kGroupWidth = 19.5f;
  static float ItemWidth(const Group& g) { return int(g.items.size()) > 2 * LINES ? 18 : 26; }      // two or three columns of them
  int FirstGroup() const { return FirstLine(group_, int(Groups(picking_).size())); }
  void ListDisplay(float x0, float x1, float y) {
    const std::vector<Group>& groups = Groups(picking_);
    const bool to = picking_ == TO;
    char t[64], v[32];
    snprintf(t, sizeof(t), to ? "LINE %d   TO" : "LINE %d   SOURCE", row_ - SLOTS + 1);
    Text(x0 + 1, 120.6f + y, t, 2.6f, kText, ALIGN_LEFT, "600");
    Text(x1 - 1, 120.6f + y, message_ ? message_ : to ? "CHOOSE, OR TOUCH THE KNOB ITSELF" : "CHOOSE, OR TOUCH ENVELOPES, MODULATOR...", 2.3f, kDim, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 121.6f + y, x1 - x0, .2f); fillColor(kLine); fill();
    const int count = int(groups.size()), top = FirstGroup(), now = Cell(picking_);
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
      if (to) snprintf(v, sizeof(v), "%s", kDestinations[g.items[i]].name); else FormatParam(SLOT1_SRC, float(g.items[i]), v, 32);
      const char* s = v; const size_t n = strlen(g.prefix);
      if (n && !strncmp(v, g.prefix, n)) s += n;
      if (!g.items[i]) s = "NOTHING";
      if (chosen) Box(a, line, wide - .8f, kLineStep, .4f, kText);
      Text(a + 1, line + 2.3f, s, 2.5f, chosen ? Color(12, 12, 12) : kText, ALIGN_LEFT, "600");
    }
  }

  void ClearRow() {
    const std::vector<int> before = Rows(); const int at = At(ROW);
    picking_ = NONE;
    if (row_ >= LOCKS) { const int i = row_ - LOCKS; Change([&](PartPattern& p) { p.Drop(i); }); Say("REMOVED FROM THE STEP"); const std::vector<int> r = Rows(); row_ = r[std::min(at, int(r.size()) - 1)]; return; }
    else if (IsSlot()) { const int s = SlotParam(row_ - SLOTS); Put(s + 2, 0); Put(s, 0); Put(s + 1, 0); Say("THE LINE IS EMPTY"); return; }
    else { Put(kCables[row_].depth, 0); Say("DEPTH IS ZERO"); }      // a cable keeps its source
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
        if (l.random > 0) snprintf(t, sizeof(t), "RANDOM %.0f %%", 100 * l.random); else if (l.when) FormatParam(SEQ_FILL_WHEN, l.when, t, sizeof(t)); else snprintf(t, sizeof(t), "ITS OWN");
        Text(column[1], base, t, 2.5f, c, ALIGN_LEFT, "600");
        Text(column[2], base, ShortName(l.to).c_str(), 2.5f, c, ALIGN_LEFT, "600");
        if (l.value >= 0) { char unused[32]; DescribeAs(l.to, LockedValue(l.to, l.value), unused, v); Text(column[3], base, v, 2.5f, c, ALIGN_RIGHT, "600"); }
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
      else FormatParam(source + 1, value_[source + 1], t, sizeof(t));
      Text(column[2], base, t, 2.5f, c, ALIGN_LEFT, "600");
      if (none && !chosen) continue;
      FormatParam(depth, value_[depth], v, 32);
      Text(column[3], base, none ? "-" : v, 2.5f, c, ALIGN_RIGHT, "600");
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
      else if (a < kGroupWidth) { if (FirstGroup() + line < int(groups.size())) { group_ = FirstGroup() + line; if (!group_) Answered(picking_, 0); } }
      else { const int i = int((a - kGroupWidth) / ItemWidth(groups[group_])) * LINES + line; if (i < int(groups[group_].items.size())) Answered(picking_, groups[group_].items[i]); }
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
    else if (a >= kFromX - 1 && row_ < SLOTS) { if (a < kToX - 1) StartDrag(kCables[row_].source, at); else Say("THIS KNOB'S TARGET IS FIXED"); }
    return true;
  }
  void StartDrag(int p, double at) { drag_ = p; drag_y_ = at; drag_slider_ = waiting_ = moved_ = false; drag_item_ = item_; drag_value_ = Norm(p); shown_ = p; if (p >= 0) Edit(p, true); }
  // The wheel over the display: the lines, or the depth that was clicked. In the list the sections.
  bool ScrollMatrix(float x, float y, float by) {
    if (section_ != S_MATRIX || !OnDisplay(x, y)) return false;
    const int up = by > 0 ? 1 : -1;
    if (picking_ != NONE) { group_ = std::max(1, std::min(int(Groups(picking_).size()) - 1, group_ - up)); return true; }
    const float a = x - panel::kDisplayX + 36.5f;
    const int p = MatrixKnob(3);
    if (on_depth_ && a > kDepthX - 12 && LineAt(y) == At(ROW) - FirstLine(At(ROW), Items(ROW))) { Edit(p, true); Turn(p, Norm(p) + by * .025f); Edit(p, false); }
    else Choose(ROW, At(ROW) - up);
    return true;
  }

  // ---- every voice by itself: the last page of SETUP ----
  // One line for each of the sixteen, with what is added to the part's own PAN, TUNE and CUTOFF. The dot: it sounds now.
  bool VoiceList() const { return section_ == S_SETUP && hold_ < 0 && !patch_ && page_ % 4 == 3; }
  int OwnParam(int k) const { return VOICE1_PAN + single_ * kOwnStride + k - 1; }
  int PartOf(int voice) const { for (int k = 0, n = 0; k < kNumParts; ++k) if ((n += int(value_.all[HostIndex(k, VOICE_COUNT)])) > voice) return k; return NONE; }
  static constexpr float kOwnX[4] = { 22, 37, 54, 71 };      // the right ends of the columns
  void VoicesDisplay(float x0, float x1, float y) {
    static const char* const heads[4] = { "PART", "PAN", "TUNE", "CUTOFF" };
    char t[64], v[32];
    Text(x0 + 1, 120.6f + y, message_ ? message_ : "VOICE", 2.6f, kText, ALIGN_LEFT, "600");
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
    if (p < ENV1_TYPE || p >= ENV1_TYPE + 3 * kEnvStride) return false;
    const int first = ENV1_TYPE + (p - ENV1_TYPE) / kEnvStride * kEnvStride, at = p - first - 1;
    if (at < 0 || at >= 18 || at % 3 != 1) return false;
    const int type = int(value_[first]), seg = at / 3;
    if (type != 1) return type == 2 || seg == 2 || seg > 3;
    float q[kEnvStride]; for (int i = 0; i < kEnvStride; ++i) q[i] = value_[first + i];
    const SegmentUse use = KnobUse(q, seg);
    return use == USE_OFF || use == USE_HELD;
  }
  // Something in the matrix, or an own value of a step, moves this one.
  bool IsMoved(int p, int part) const {
    const int d = DestOf(p);
    for (int i = 0; d && i < kNumSlots; ++i) { const int s = SlotParam(i); if (value_.all[HostIndex(part, s)] > .5f && int(value_.all[HostIndex(part, s + 1)]) == d) return true; }
    const PartPattern& q = bank_.Get(Chosen(), part);
    for (int i = 0; i < q.num_locks; ++i) if (q.lock[i].to == p) return true;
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
    if (tip_key_ == (n ? n : "")) return;
    tip_key_ = n ? n : ""; tip_ = NULL; tip_time_ = Clock();
    tip_x_ = cx; tip_y_ = cy; tip_w_ = w; tip_h_ = h;
    if (n) { const std::string key = "|" + tip_key_ + "|"; for (const tips::Tip& t : tips::kTips) if (strstr(t.keys, key.c_str())) tip_ = &t; }
    if (tip_open_) { tip_open_ = false; repaint(); }
  }
  bool NoSend() const {
    for (int k = 0; k < kNumParts; ++k) if (value_.all[HostIndex(k, VOICE_COUNT)] > .5f && (value_.all[HostIndex(k, AMP_FX)] >= .005f || IsMoved(AMP_FX, k))) return false;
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
      case tips::POST_SILENT: return Silent(MUL_POST, MUL_POST_MOD);
      case tips::NO_SOURCE: return Unplugged(false);
      case tips::EMPTY_SLOT: return Unplugged(true);
      case tips::AMP_0: case tips::AMP_1: case tips::AMP_2: case tips::AMP_3: return int(value_[AMP_TYPE]) == when - tips::AMP_0;
      case tips::AMP_BY_ENV1: return int(value_[AMP_ENV_SRC]) == SRC_ENV1;
      case tips::DRONES: return value_[AMP_LEVEL] >= .005f;
      case tips::DRY: return IsZero(FX_DRYWET);
      case tips::ADSR: return type == 0;
      case tips::TIDAL: return type == 2;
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
      case tips::NO_SEND: return NoSend();
      case tips::NO_GRAINS: return fabsf(value_[FX_DENSITY] - .5f) < .03f && !IsMoved(FX_DENSITY, 0);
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
  // Everything in units of which the box is 330 wide. Letters about 17 high, also in a small window.
  void Tooltip() {
    if (!help_on_ || !tip_open_ || !tip_ || drag_ != NONE) return;
    const float unit = std::max(float(getScaleFactor()), 3.5f * scale_ / 17), width = 330, in = 15, wide = width - 2 * in;
    const Color yellow(255, 214, 30), white(255, 255, 255), grey(195, 203, 208);
    const tips::Line* now = NULL;
    for (const tips::Line& l : tip_->now) if (l.when == tips::NO_MORE) break; else if (Holds(l.when)) { now = &l; break; }
    const bool curve = !strncmp(tip_key_.c_str(), "segment", 7) && !strstr(tip_key_.c_str(), "type");
    static const char* const five[] = { "fx density", "fx size", "fx shape", "fx time", "fx pitch" };
    int grain = NONE; for (int i = 0; i < 5; ++i) if (tip_key_ == five[i]) grain = i;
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
    Text(x + in, y + 28, tip_->title, 17, white, ALIGN_LEFT, "600");
    if (tip_->from) { const float at = x + in + Width(tip_->title) + 7; char from[32]; snprintf(from, sizeof(from), "from %s", tip_->from); Text(at, y + 28, from, 12, Color(170, 176, 180), ALIGN_LEFT, "600"); }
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
    const bool all = type == 2 || (type == 1 && seg >= int(p[ENV1_COUNT - ENV1_TYPE]));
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
    Text(x0 + std::max(24.0f, std::min(now - 30, from + length / 2)), middle - 25, back ? "SIZE, BACKWARDS" : "SIZE", 9.5f, Ink(SIZE), ALIGN_CENTER, "600");
    if (now - from - length > 5) {
      const float y = middle + 25, a = x0 + from + length, b = x0 + now;
      beginPath(); moveTo(a, y); lineTo(b, y); moveTo(a, y - 3); lineTo(a, y + 3); moveTo(b, y - 3); lineTo(b, y + 3); strokeWidth(hot == TIME ? 2 : 1); strokeColor(Ink(TIME)); stroke();
      Text(std::min(b - 12, .5f * (a + b)), y + 13, "TIME", 9.5f, Ink(TIME), ALIGN_CENTER, "600");
    }
    const bool none = fabsf(density - .5f) < .03f; const int count = none ? 0 : int(1.5f + fabsf(density - .5f) * 14);
    const float floor = y0 + 143, high = 32, wide = std::min(62.0f, 10 + length * .6f);
    Text(x0, y0 + 102, none ? "NO GRAINS: DENSITY IS IN THE MIDDLE" : size > .98f ? "A DELAY: IT REPEATS WHAT YOU PLAY" : density > .5f ? "WHAT COMES OUT, AT RANDOM" : "WHAT COMES OUT, AT A STEADY PULSE", 9.5f, hot == DENSITY ? white : yellow, ALIGN_LEFT, "600");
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
  int Mine(const std::string& name) const { for (size_t i = 0; i < mine_.size(); ++i) if (SameName(mine_[i], name)) return int(i); return -1; }

  int Items(int p) const {
    if (p <= LOCKR || p == F_ROWVALUE || p == F_ROWRANDOM) return 101;
    if (p <= F_NOTE && p >= F_FEEL) return FieldItems(p);
    if (p <= LOCKV) { const int q = Target(p); return IsStepped(kParams[q].kind) ? int(Top(q) - kParams[q].min) + 1 : 1001; }
    if (p <= XSOURCE) return NUM_SLOT_SOURCES;
    if (p <= XDEPTH) return 201;
    if (p <= DEPTH) return 101;
    if (p <= MOVER) return NUM_SLOT_SOURCES;
    switch (p) {
      case WHAT: return 2;
      case LIST: return int(mine_.size()) + (setups_ ? kNumSetups - 1 : kNumPresets);
      case BACK: return int(past_.size() + ahead_.size()) + 1;
      case PLACE: return kMaxName;
      case LETTER: return int(sizeof(kLetters)) - 1;
      case REPLACE: return int(mine_.size()) + 1;
      case ROW: return int(Rows().size());
      case VROW: return kNumVoices;
      case F_PART: return kNumParts;
      case FROM: return NUM_SLOT_SOURCES;
      case TO: return kNumDestinations;
      case GROUP: return int(Groups(picking_).size());
    }
    return 1;
  }
  int At(int p) const {
    if (p <= LOCKV) {
      const int q = Target(p);
      if (p <= LOCKR) { const PatternLock* l = FindLock(p); return l ? int(lrintf(100 * l->random)) : 0; }
      return int(lrintf(Place(q, See(q)) * (Items(p) - 1)));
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
      case BACK: return At();
      case PLACE: return place_;
      case LETTER: { const char* c = place_ < int(name_.size()) ? strchr(kLetters, name_[place_]) : NULL; return c && *c ? int(c - kLetters) : 0; }
      case REPLACE: return Mine(name_) + 1;
      case ROW: { const std::vector<int> r = Rows(); return int(std::find(r.begin(), r.end(), row_) - r.begin()); }
      case VROW: return single_;
      case F_PART: return value_.part;
      case FROM: case TO: { const std::vector<int> r = InOrder(Groups(p)); return int(std::find(r.begin(), r.end(), Cell(p)) - r.begin()); }
      case GROUP: return group_;
    }
    return 0;
  }
  void Choose(int p, int i) {
    i = std::max(0, std::min(Items(p) - 1, i));
    confirm_ = false;
    if (i == At(p) && p != FIXED) return;
    if (p <= LOCKV) { const float x = i / float(Items(p) - 1); PutLock(Target(p), p <= LOCKR ? -1 : x, p <= LOCKR ? x : -1); return; }
    if (p == F_ROWVALUE || p == F_ROWRANDOM) { const int n = row_ - LOCKS; if (n >= 0 && n < Pat().num_locks) Change([&](PartPattern& q) { (p == F_ROWRANDOM ? q.lock[n].random : q.lock[n].value) = i * .01f; }); return; }
    if (p <= F_NOTE && p >= F_FEEL) { SetField(p, i); return; }
    if (IsExtra(p)) { SetExtra(p, i); return; }
    if (p <= DEPTH) { Amount(DEPTH - p, i); return; }
    if (p <= MOVER) { Mover(MOVER - p, i); return; }
    switch (p) {
      case VROW: single_ = i; break;
      case F_PART: { const bool pick = part_pick_; SelectPart(i); part_pick_ = pick; break; }
      case ROW: row_ = Rows()[i]; picking_ = NONE; on_depth_ = false; break;
      case FROM: case TO: if (IsSlot()) { const int v = InOrder(Groups(p))[i]; Put(CellParam(p), float(v)); if (picking_ != NONE) group_ = GroupOf(p, v); } break;
      case GROUP: group_ = i; Put(CellParam(picking_), float(Groups(picking_)[i].items[0])); break;
      case FIXED: Say("THIS KNOB'S TARGET IS FIXED"); break;
      case WHAT: setups_ = i; Refresh(); break;
      case LIST: item_ = i; if (!setups_ || drag_ == NONE) LoadItem(); break;        // a dragged setup waits for the release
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
  void Click(int p) {             // the knob is pressed, not turned
    if (p == F_DROP) { if (lock_to_ == CHAIN_CHANCE) ChangeHeld([&](PartPattern& q, int step) { q.Drop(q.Find(step, CHAIN_ELSE)); }); if (lock_to_ != NONE) Unlock(lock_to_); else { ChangeHeld([&](PartPattern& q, int step) { for (int i = q.num_locks; i--;) if (q.lock[i].step == step) q.Drop(i); }); hold_page_ = 0; } }
    else if (p == GROUP || (picking_ != NONE && (p == FROM || p == TO))) CloseList();
    else if (p == FROM || p == TO) OpenList(p);
    else if (IsMover(p) || (p <= XSOURCE && p > LOCKV)) Choose(p, (At(p) + 1) % NUM_SLOT_SOURCES);
    else if (IsField(p)) Choose(p, FieldRest(p));
    else if (p == WHAT) Choose(p, !setups_);
    else if (p == LIST && item_ >= 0) LoadItem();
    else if (p == BACK) Back();
    else if (p == PLACE) Choose(p, (place_ + 1) % std::min(kMaxName, int(name_.size()) + 1));
    else if (p == FOLDER) library::OpenFolder();
  }
  // What a knob goes back to when it is pressed.
  static int FieldRest(int p) { return p == F_NOTE || (p <= F_CHORD1 && p >= F_CHORD3) ? 48 : p == F_VEL ? 80 : p == F_LEN ? 9 : p == F_MICRO ? 50 : p == F_CV1 || p == F_CV2 ? 100 : 0; }
  void Plain() { for (char& c : name_) if (c & 128) c = '_'; }      // names of files can have other letters, the knob has not

  void LoadItem() {
    std::vector<float> v(value_.all, value_.all + kNumHost);
    const int count = int(mine_.size()), slot = Slot();
    const bool mine = item_ < count;
    Bank bank = bank_;
    if (mine) {
      std::string text;
      if (!library::Read(Kind(), mine_[item_], &text) || !(setups_ ? ReadSetup(text, v.data(), &bank) : ReadSound(text, value_.part, v.data()))) { Say("FILE CANNOT BE READ"); return; }
    }
    else if (setups_) LoadSetup(item_ - count + 1, v.data(), &bank);
    else LoadSound(item_ - count, value_.part, v.data());
    Remember();
    LetGo();
    Apply(v, bank); if (setups_) Tell("arm");
    bar_ = step_ = 0;
    if (setups_) for (int i = 0; i <= kNumParts; ++i) { own_[i].clear(); base_[i].clear(); }
    own_[slot] = mine ? mine_[item_] : "";
    base_[slot] = mine ? "" : setups_ ? SetupName(item_ - count + 1) : kPresets[item_ - count].name;
  }
  void Apply(const std::vector<float>& v, const Bank& bank) {
    for (int p = 0; p < kNumHost; ++p) if (p != kTouched) SetHost(p, v[p]);
    for (int i = 0; i < kNumPatterns; ++i) for (int k = 0; k < kNumParts; ++k) if (bank_.at[i][k] != bank.at[i][k]) Store(i, k, bank.at[i][k]);
  }

  // UNDO goes back through what was there before each touch: knobs, steps and presets alike.
  struct Moment { std::vector<float> v; Bank bank; std::string own[kNumParts + 1], base[kNumParts + 1]; };
  Moment Now() const { Moment m; m.v.assign(value_.all, value_.all + kNumHost); m.v[SEQ_PLAY] = m.v[FX_SEED] = m.v[kTouched] = 0; m.bank = bank_; for (int i = 0; i <= kNumParts; ++i) { m.own[i] = own_[i]; m.base[i] = base_[i]; } return m; }
  // Music programs send values back slightly rounded.
  static bool Same(const Moment& a, const Moment& b) {
    if (a.v.size() != b.v.size()) return false;
    for (int i = 0; i < kNumHost; ++i) if (a.v[i] != b.v[i]) { int part, p; FromHost(i, &part, &p); if (fabsf(a.v[i] - b.v[i]) > 1e-4f * (kParams[p].max - kParams[p].min)) return false; }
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
    v[SEQ_PLAY] = value_.all[SEQ_PLAY]; v[FX_SEED] = value_.all[FX_SEED];
    Apply(v, m.bank);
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
    if (name.empty()) { Say("GIVE IT A NAME"); return; }
    if (old >= 0 && !confirm_) { confirm_ = true; Say("SAVE AGAIN = REPLACE"); return; }
    confirm_ = false;
    const std::string file = old >= 0 ? mine_[old] : name;
    if (!library::Write(Kind(), file, setups_ ? WriteSetup(value_.all, bank_) : WriteSound(value_.all, value_.part))) { Say("NOT SAVED: CANNOT WRITE"); return; }
    own_[Slot()] = file; base_[Slot()].clear();
    Refresh();
    page_ = 1;                   // the computer keyboard plays again
    saved_until_ = Clock() + 2.5; message_ = NULL;
  }
  void Say(const char* s) { message_ = s; }
  static double Clock() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

  void PresetDisplay(float x0, float x1, float y) {
    const float* const x = display_x_;
    char left[64], right[64] = "", t[48];
    const char* const kind = setups_ ? "SETUP" : "SOUND";
    if (page_ == 2) snprintf(left, sizeof(left), "PRESET FOLDER");
    else if (value_.part && !setups_) snprintf(left, sizeof(left), "P%d  %s SOUND", value_.part + 1, page_ ? "LOAD" : "SAVE");
    else snprintf(left, sizeof(left), "%s %s", page_ ? "LOAD" : "SAVE", kind);
    const bool saved = Clock() < saved_until_;
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (page_ == 0) snprintf(right, sizeof(right), "%s", Mine(name_) >= 0 ? "SAVE AGAIN = REPLACE" : "SAVE AGAIN = STORE");
    else if (page_ == 1) snprintf(right, sizeof(right), !saved && setups_ ? "REPLACES ALL PARTS" : "");
    Text(x0, 121.4f + y, left, 3.2f, kText, ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, 3.2f, kText, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    if (page_ == 2) {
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
      Text(x[1], 127.1f + y, "CURSOR", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[2], 127.1f + y, "LETTER", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 127.1f + y, "REPLACE", 2.4f, kDim, ALIGN_CENTER, "600");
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
      if (item_ < 0) snprintf(t, sizeof(t), "%d YOURS, %d FACTORY", count, factory);
      else if (item_ < count) { snprintf(t, sizeof(t), "YOURS %d/%d", item_ + 1, count); s = mine_[item_]; }
      else { snprintf(t, sizeof(t), "FACTORY %d/%d", item_ - count + 1, factory); s = setups_ ? SetupName(item_ - count + 1) : kPresets[item_ - count].name; }
      Text(middle, 127.1f + y, t, 2.4f, kDim, ALIGN_CENTER, "600");
      Text(middle, 132.1f + y, s.c_str(), Fit(s, 3.6f, 37), kText, ALIGN_CENTER, "600");
      const int back = int(ahead_.size());
      if (back) snprintf(t, sizeof(t), "%d BACK", back); else snprintf(t, sizeof(t), past_.empty() ? "-" : "PRESS");
      Text(x[3], 127.1f + y, "UNDO", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 132.1f + y, t, 3.3f, kText, ALIGN_CENTER, "600");
    }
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
    if (!Naming() || c < 32 || c > 126 || (c == 32 && !typed_) || !strchr(kLetters, int(c)) || Echo(c)) return false;
    if (ev.mod & (kModifierControl | kModifierSuper)) return false;
    Plain();
    if (!typed_) { name_.clear(); place_ = 0; typed_ = true; }        // the first letter replaces the suggestion
    if (name_.size() < size_t(kMaxName)) { place_ = std::min(place_, int(name_.size())); name_.insert(size_t(place_++), 1, char(c)); }
    confirm_ = false; message_ = NULL;
    repaint();
    return true;
  }

  // ---- the program without a host opens as it was left ----
  void Session() {
    const Moment m = Now();
    if (session_.v.empty()) {          // the sound engine has read the values already, only the names are missing
      std::string text;
      if (library::ReadSession(&text))
        for (size_t at = 0; !text.compare(at, 5, "#own "); ) {
          const size_t end = text.find('\n', at);
          if (end == std::string::npos || end < at + 7) break;
          const int slot = text[at + 5] - '0';
          if (slot >= 0 && slot <= kNumParts) own_[slot] = text.substr(at + 7, end - at - 7);
          at = end + 1;
        }
      session_ = Now();
      return;
    }
    bool same = Same(m, session_);
    for (int i = 0; i <= kNumParts; ++i) same = same && m.own[i] == session_.own[i];
    if (same) return;
    std::string names;
    for (int i = 0; i <= kNumParts; ++i) if (!own_[i].empty()) names += "#own " + std::to_string(i) + " " + own_[i] + "\n";
    if (library::WriteSession(names + WriteSetup(m.v.data(), m.bank))) session_ = m;
  }

  // ---- mouse ----
  // Finds the control under the pointer. Returns its parameter, or NONE.
  int Hit(float x, float y, Section* s, bool* slider) const {
    *slider = false;
    for (const panel::Spot& k : panel::kLeds)
      if (const int d = hypotf(x - k.x, y - k.y) < 1.7f ? KnobLight(k.name) : 0) { *s = k.name[0] == 'e' ? S_EQ : S_FX; return MOVER - d; }
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      const panel::Knob& k = panel::kKnobs[i];
      if (hypotf(x - k.x, y - k.y) < k.radius + 1.0f) { *s = knob_[i] ? knob_[i]->section : section_; return KnobParam(i); }
    }
    for (int i = 0; i < Count(panel::kSliders); ++i) {
      const panel::Spot& k = panel::kSliders[i];
      if (fabsf(x - k.x) < 3.6f && fabsf(y - k.y) < .5f * panel::kTravel + 3) { *slider = true; *s = slider_[i]->section; return HeldKnob(Patch(slider_[i])); }
    }
    // A value on the display is the knob below it.
    if (OnDisplay(x, y) && (hold_ >= 0 || (section_ != S_MATRIX && !VoiceList() && section_ != S_STEPS && section_ != S_PATTERN)) && !hello_until_ && !(hold_ < 0 && section_ == S_SOUNDS && page_ % 3 != 1)) {
      const bool picture = HeldCurve() || (hold_ < 0 && (section_ == S_ENV || section_ == S_MOD || SeqSection()));      // only its bottom line has values
      if (y < panel::kDisplayY + (picture ? 7.2f : -2)) return NONE;
      int near = 0;
      for (int i = 1; i < 4; ++i) if (fabsf(x - display_x_[i]) < fabsf(x - display_x_[near])) near = i;
      if (hold_ < 0 && section_ == S_SOUNDS && near == 2) near = 1;
      for (int i = 0; i < Count(panel::kKnobs); ++i) if (!strncmp(panel::kKnobs[i].name, "display knob ", 13) && panel::kKnobs[i].name[13] == '1' + near) return KnobParam(i);
    }
    return NONE;
  }
  // Another section leaves SOURCE, but its lights stay.
  void Hello() { acts_until_ = 0; if (hello_until_) { hello_until_ = 0; repaint(); } }
  void Touch(int p) { shown_ = p; if (SeqHome(p) != NUM_SECTIONS) { if (p != turned_) all_bars_ = false; turned_ = p; } if (hold_ >= 0 && p <= LOCKV && p > LOCKR && !(lock_to_ == CHAIN_CHANCE && Target(p) == CHAIN_ELSE)) lock_to_ = Target(p); }
  void Show(Section s) { if (s != section_) { picking_ = NONE; all_bars_ = false; section_ = s; page_ = 0; patch_ = false; } }

  bool onMouse(const MouseEvent& ev) override {
    if (ev.press) { Hello(); help_[0] = 0; }
    const float x = PanelX(ev.pos.getX()), y = PanelY(ev.pos.getY());
    if (!ev.press) {
      if (seed_down_) { seed_down_ = false; Set(FX_SEED, 0); Edit(FX_SEED, false); if (Clock() - seed_time_ >= 1.5) seed_runs_ = true; message_ = seed_runs_ ? "SEED: RUNS BY ITSELF" : value_[FX_SIZE] > .98f ? "SEED: TAP THE TIME" : "SEED: HOLD TO PLAY GRAINS"; repaint(); return true; }
      if (mouse_key_ != NONE) { Release(mouse_key_); mouse_key_ = NONE; repaint(); return true; }
      if (note_drag_ != NONE) { note_drag_ = NONE; repaint(); return true; }
      if (press_ >= 0) { ToggleStep(press_); press_ = NONE; repaint(); return true; }
      if (drag_ == NONE) return false;
      const int p = drag_;
      drag_ = NONE;
      if (p >= 0) Edit(p, false);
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
    if (Answer(x, y)) { repaint(); return true; }
    if (PickSlot(x, y)) { repaint(); return true; }
    Section s = section_; bool slider;
    int p = Hit(x, y, &s, &slider);
    // The right button, or Ctrl, is the knob pressed: back to its normal value. In EFFECTS and EQ it sets how much its source moves it, when it is turned like that.
    press_right_ = ev.button == kMouseButtonRight || ev.mod & kModifierControl;
    pressed_from_ = p;
    if (p != NONE) {
      Show(s);
      const uint32_t now = ev.time;
      const bool twice = p == last_click_ && now - last_time_ < 400;
      last_click_ = p; last_time_ = now;
      Touch(p);
      const int d = p >= 0 && (s == S_FX || s == S_EQ) ? DestOf(p) : 0;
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
    if (!OnCap(x, y, "save")) confirm_ = false;
    shift_key_ = ev.mod & kModifierShift;
    for (int i = 0, k = 0; i < Count(panel::kLeds); ++i) if (const panel::Spot& l = panel::kLeds[i]; !strcmp(l.name, "pattern light")) { if (fabsf(x - l.x) < 1.3f && fabsf(y - l.y) < 1.5f) { LetGo(); if (section_ == S_PATTERN) Show(S_STEPS); PickPattern(k); repaint(); return true; } ++k; }
    if (ClickList(x, y)) { repaint(); return true; }
    if (ClickNote(x, y, ev.pos.getY())) { repaint(); return true; }
    if (ClickLine(x, y, ev.pos.getY()) || ClickVoice(x, y, ev.pos.getY(), ev.time)) { repaint(); return true; }
    shift_key_ = ev.mod & kModifierShift;
    for (const panel::Spot& b : panel::kCaps)          // the right button on a step, or a click on its number: hold it. With Shift one more
      if (!Picking() && !strncmp(b.name, "step ", 5) && fabsf(x - b.x) < 5 && y - b.y < 10 && (y - b.y > 5.2f || (press_right_ && y - b.y > -5.2f))) { Show(S_STEPS); Hold(bar_ * 16 + atoi(b.name + 5) - 1, shift_key_); repaint(); return true; }
    if (Button(x, y)) { repaint(); return true; }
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
      if (Ends(" slot") ? dx > 0 && dx < (n[0] == 'm' ? 8 : 10) && dy > -1.6f && dy < (n[0] == 'a' ? 3.2f : 2)
        : n == "mix source" || n == "amp source" ? dx < 0 && dx > -15 && fabsf(dy) < 2
        : n == "eq source" ? fabsf(dx) < 6 && dy > 0 && dy < 6.5f
        : Ends(" source") || n == "mod range" || n == "mod cycle" ? dx > -6.5f && dx < 15 && fabsf(dy) < 2
        : n.compare(0, 7, "choose ") == 0 ? fabsf(dx) < 3.2f && dy < 0 && dy > -7.8f : false) return &b;
    }
    return NULL;
  }
  // The SLOT buttons, and the three lights of a knob.
  bool PickSlot(float x, float y) {
    int at = 0;
    if (const panel::Spot* b = SmallButton(x, y)) if (const int k = SlotLight(b->name, true)) { at = k; sel_[(k - 1) / 4] = (sel_[(k - 1) / 4] + 1) % 3; }
    for (const panel::Spot& b : panel::kLeds) if (fabsf(x - b.x) < 1.27f && y - b.y > -1.25f && y - b.y < 2) if (const int k = SlotLight(b.name)) { at = k; sel_[(k - 1) / 4] = (k - 1) % 4; }
    if (!at) return false;
    const int k = (at - 1) / 4, j = sel_[k];
    const Cable& c = kCables[k];
    Section was = section_;
    Show(c.section);
    if (was != c.section) patch_ = false;
    const Ref r = RefOf(k, j);
    char v[32] = "EMPTY", d[32] = "";
    if (r.source >= 0 && value_[r.source] > .5f) { FormatParam(r.source, value_[r.source], v, 32); FormatParam(r.depth, value_[r.depth], d, 32); }
    snprintf(slot_text_, sizeof(slot_text_), "%s, SLOT %d: %s %s", c.to, j + 1, v, d);
    shown_ = Code(&c, patch_); message_ = slot_text_;
    if (strcmp(v, "EMPTY")) Explain(help::SLOT_USED, j + 1, v); else if (!patch_) Explain(help::SLOT_EMPTY, j + 1);
    return true;
  }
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
      Pick(p, float(bank * 8 + row));
      return true;
    }
    if (const panel::Spot* const small = SmallButton(x, y)) {
      const panel::Spot& b = *small;
      const std::string n = b.name;
      const Section from = SourceSection(b.name);
      if (from != NUM_SECTIONS) SourceButton(from);
      else if (n.compare(1, 6, " model") == 0) {
        // Left: next model of the teal bank. Right: through the pink and the amber bank.
        const int p = n[0] == 'A' ? OSC_A_MODEL : OSC_B_MODEL, now = int(See(p));
        const bool left = n.find("1-8") != std::string::npos;
        Show(n[0] == 'A' ? S_OSC_A : S_OSC_B); shown_ = p;
        Pick(p, float(left ? (now < 8 ? (now + 1) % 8 : 0) : (now >= 8 && now < 23 ? now + 1 : 8)));
      }
      else if (n == "amp behaviour") { Show(S_AMP); Step(AMP_TYPE); }
      else if (n == "envelope type") { Show(S_ENV); Step(ENV1_TYPE + e); }
      else if (n.compare(0, 9, "envelope ") == 0) { const int i = n[9] - '1'; if (!PickSource(SRC_ENV1 + i)) { env_ = i; Show(S_ENV); shown_ = NONE; } }
      else if (n.compare(0, 8, "segment ") == 0) {
        Show(S_ENV);
        if (See(ENV1_TYPE + e) == 1) Step(ENV1_SEG1 + e + 3 * (n[8] - '1')); else message_ = "SEGMENT TYPES: STAGES ONLY";
      }
      else if (n.compare(0, 7, "choose ") == 0) { const int i = ModOf(b.name); if (!PickSource(i < 2 ? SRC_MOD1 + i : SRC_LFO1 + i - 2)) { mod_ = i; Show(S_MOD); shown_ = NONE; } }
      else if (n == "mod range") { Show(S_MOD); Step(ModBase() + MOD1_RANGE - MOD1_RATE); }
      else if (n == "mod cycle") { Show(S_MOD); if (mod_ > 1) message_ = "AN LFO ALWAYS RUNS"; else Step(ModBase() + MOD1_CYCLE - MOD1_RATE); }
      else if (n == "eq voice" || n == "eq master") { voice_eq_ = n == "eq voice"; Show(S_EQ); shown_ = NONE; }
      else if (n == "fx quality") { Show(S_FX); Step(FX_QUALITY); }
      else if (n == "fx type") { Show(S_FX); shown_ = NONE; message_ = "GRAINS IS THE ONLY TYPE YET"; }
      return true;
    }
    for (const panel::Spot& b : panel::kCaps) {
      if (hypotf(x - b.x, y - b.y) > 5.2f) continue;
      const std::string n = b.name;
      if (hold_ >= 0) {
        if (n == "fx freeze") { TrigHeld(FX_FREEZE); return true; }
        if (n == "fx seed") { TrigHeld(FX_SEED); return true; }
        if (n == "page") { if (lock_to_ != NONE) lock_to_ = NONE; else ++hold_page_; shown_ = NONE; return true; }      // HoldDisplay knows how many there are
        static const char* const stay[] = { "step ", "layer ", "copy", "paste", "clear", "undo", "play", "stop", "rec", "help" };
        bool stays = false; for (const char* k : stay) stays |= !n.compare(0, strlen(k), k);
        if (!stays) LetGo();
      }
      if (n == "fx freeze") { Show(S_FX); Step(FX_FREEZE); }
      else if (n == "fx seed") { Show(S_FX); shown_ = FX_SEED; seed_down_ = true; seed_runs_ = false; seed_time_ = Clock(); Edit(FX_SEED, true); Set(FX_SEED, 1); }
      else if (n == "page") {
        if (patch_) patch_ = false;
        else if (section_ == S_MATRIX) { if (picking_ != NONE) CloseList(); else Choose(ROW, At(ROW) + LINES); }
        else if (section_ == S_SOUNDS) { if (page_) OpenPresets(3 - page_); }
        else if (section_ == S_STEPS) bar_ = (bar_ + 1) % ((Pat().length + 15) / 16);
        else page_ = (page_ + 1) % int(kPages[section_].size());
        shown_ = NONE;
      }
      else if (n == "save") { if (Naming()) Save(); else OpenPresets(0); }
      else if (n == "load") { if (section_ == S_SOUNDS && page_ == 1) Show(S_STEPS); else OpenPresets(1); }
      else if (n == "matrix") { if (section_ == S_MATRIX) Show(from_); else OpenMatrix(section_); }
      else if (n == "setup") { if (section_ == S_SETUP) Show(S_STEPS); else Show(S_SETUP); shown_ = NONE; }
      else if (n == "undo") Back();
      else if (n == "copy") Copy();
      else if (n == "paste") Paste();
      else if (n == "clear") Clear();
      else if (n.compare(0, 5, "step ") == 0 && Picking()) { const int k = atoi(n.c_str() + 5) - 1; if (k < kNumParts) SelectPart(k); }
      else if (n.compare(0, 5, "step ") == 0) { Show(S_STEPS); shown_ = NONE; press_ = bar_ * 16 + atoi(n.c_str() + 5) - 1; press_time_ = Clock(); }
      else if (n.compare(0, 6, "layer ") == 0) { layer_ = LayerOf(b.name); hold_page_ = 0; lock_to_ = NONE; if (hold_ < 0) Show(S_STEPS); shown_ = NONE; if (layer_) Explain(help::LAYER, LayerName()); else Explain(help::ALL); }
      else if (n.compare(0, 4, "bar ") == 0) {
        Show(S_STEPS); shown_ = NONE; bar_ = n[4] - '1';
        if (bar_ * 16 >= Pat().length) { snprintf(slot_text_, sizeof(slot_text_), "LENGTH IS %d: TURN IT UP", Pat().length); message_ = slot_text_; }
      }
      else if (n == "part") { const bool again = Picking(); Show(again ? S_STEPS : S_PART); part_pick_ = !again; shown_ = NONE; }
      else if (n == "help") { help_on_ = !help_on_; tip_ = NULL; tip_open_ = false; library::KeepHelp(help_on_); message_ = help_on_ ? "HELP IS ON: POINT AT ANYTHING" : "HELP IS OFF"; }
      else if (n == "scale") { if (section_ == S_SCALE) Show(S_STEPS); else Show(S_SCALE); shown_ = NONE; }
      else if (n == "mute") { Put(PART_MUTE, value_[PART_MUTE] > .5f ? 0 : 1); snprintf(slot_text_, sizeof(slot_text_), "PART %d %s", value_.part + 1, value_[PART_MUTE] > .5f ? "IS MUTED" : "SOUNDS"); message_ = slot_text_; }
      else if (n == "notes from") { Show(S_CHANCE); Put(CHAIN_FOR, float((int(value_[CHAIN_FOR]) + 1) % 3)); shown_ = NONE; acts_until_ = Clock() + 3; }
      else if (n == "pattern") { if (section_ == S_PATTERN) Show(S_STEPS); shown_ = NONE; PickPattern(Chosen() < 4 ? (Chosen() + 1) % 4 : 0); }
      else if (n == "arp") { Show(S_ARP); shown_ = NONE; if (value_[ARP_MODE] < .5f) message_ = "TURN MODE TO START IT"; }
      else if (n == "play") {
        SetHost(SEQ_PLAY, 1);
        if (value_[SEQ_CLOCK] < .5f && !alone_) message_ = "FOLLOWS THE SONG";
      }
      else if (n == "stop") Stop();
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
      for (int k = 0; k < kNumParts; ++k) taken |= int(value_.all[HostIndex(k, PART_CHANNEL)]) == c;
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
    if (const bool on = int64_t(Clock() * 5) & 1; on != blink_) { blink_ = on; if (Pat().num_locks || Waits()) repaint(); }
    if (const bool on = int64_t(Clock() * 2) & 1; on != slow_) { slow_ = on; if (AnyUsed()) repaint(); }
    if (off_.step != NONE && off_.place != Place()) off_.step = NONE;
    if (const int now = Chosen() * kNumParts + value_.part; now != shows_) { shows_ = now; char t[48]; snprintf(t, sizeof(t), "show %d %d", Chosen(), value_.part); Tell(t); }
    if (help_on_ && tip_ && !tip_open_ && drag_ == NONE && press_ < 0 && Clock() - tip_time_ > .45) { tip_open_ = true; repaint(); }
    if (drag_ >= 0 && Writes(drag_) && position_[value_.part] - 1 != written_) { Turn(drag_, drag_value_); repaint(); }
          // about every 3 seconds: has a MIDI keyboard been plugged in or removed?
    if (alone_ && ++idle_ >= 100) { idle_ = 0; requestMIDI(); Session(); }
    if (acts_until_ > 0 && Clock() > acts_until_) { acts_until_ = 0; repaint(); }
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
      Change([&](PartPattern& q) { room = SetLock(q, step, p, norm, -1, -1); });
      char t[64], unused[32], v[32]; DescribeAs(p, LockedValue(p, norm), unused, v); snprintf(t, sizeof(t), "%.24s %s", ShortName(p).c_str(), room ? v : "NO ROOM");
      snprintf(lock_text_, sizeof(lock_text_), "STEP %d: %s", written_ + 1, t); message_ = lock_text_;
    }
    else Set(p, kParams[p].min + norm * (Top(p) - kParams[p].min));
  }

  bool onMotion(const MotionEvent& ev) override {
    Hover(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()));
    if (press_ >= 0) return true;
    if (note_drag_ != NONE) {             // a semitone for every 1.3 mm of the panel, the whole height is an octave
      drag_value_ = std::max(-48.0f, std::min(48.0f, drag_value_ + float(drag_y_ - ev.pos.getY()) / (1.3f * scale_))); drag_y_ = ev.pos.getY();
      SetNote(note_drag_, int(lrintf(drag_value_))); TellNote(note_drag_); repaint(); return true;
    }
    if (drag_ == NONE && section_ == S_SOUNDS) return false;       // its messages stay
    if (drag_ != NONE) {
      const float full = drag_slider_ ? panel::kTravel * scale_ : 180;
      const bool fine = ev.mod & kModifierShift;
      const float before = drag_value_;
      drag_value_ += float(drag_y_ - ev.pos.getY()) / full * (fine ? .1f : 1.0f);
      if (waiting_ && !moved_ && fabs(drag_y_ - ev.pos.getY()) < 3) { drag_value_ = before; return true; }
      drag_y_ = ev.pos.getY(); moved_ = true; shown_ = drag_;
      drag_value_ = std::max(-.05f, std::min(1.05f, drag_value_));
      Turn(drag_, drag_value_);
      repaint();
      return true;
    }
    Section s; bool slider;
    const int p = Hit(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), &s, &slider);
    if ((p >= 0 || p <= LOCKV || IsExtra(p)) && p != shown_) { shown_ = p; message_ = NULL; repaint(); }
    return false;
  }

  bool onScroll(const ScrollEvent& ev) override {
    Hello(); help_[0] = 0; tip_open_ = false; tip_time_ = Clock() + .4;      // not in the way while something turns
    Section s = section_; bool slider;
    const int p = Hit(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), &s, &slider);
    if (ev.delta.getY() == 0) return false;
    if (p != last_scroll_ || Clock() - scroll_time_ > 1) Remember();
    last_scroll_ = p; scroll_time_ = Clock();
    if (p == NONE && ScrollNote(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), float(ev.delta.getY()), ev.mod & kModifierShift)) { repaint(); return true; }
    if (p == NONE && (ScrollMatrix(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), float(ev.delta.getY())) || ScrollVoices(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), float(ev.delta.getY())))) { message_ = NULL; repaint(); return true; }
    if (p == NONE) return false;
    Show(s); Touch(p); message_ = NULL;
    const bool fine = ev.mod & kModifierShift;
    if (p < NONE) { saved_until_ = 0; Choose(p, At(p) + (ev.delta.getY() > 0 ? 1 : -1) * (Items(p) == 1001 ? fine ? 4 : 25 : IsExtra(p) && IsDepth(p) ? fine ? 1 : 5 : 1)); }
    else {
      Edit(p, true);
      if (IsStepped(kParams[p].kind)) Set(p, value_[p] + (ev.delta.getY() > 0 ? 1 : -1));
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
    int Host(int p) const { return HostIndex(p == PATTERN ? 0 : part, p); }      // all parts change their pattern together
    float& operator[](int p) { return all[Host(p)]; }
    float operator[](int p) const { return all[Host(p)]; }
  } value_;
  NanoImage panel_;
  double hello_until_ = -1;      // the name on the display: 2.5 seconds from the first picture, or until something is touched
  double acts_until_ = 0;
  bool voice_eq_ = false;      // the EQ knobs: the voices of the part, or the sum of all
  const Name* knob_[Count(panel::kKnobs)];
  const Name* slider_[Count(panel::kSliders)];
  const bool alone_;         // the program without a host
  float scale_ = 3.2f, left_ = 0, top_ = 0;
  double screen_ = 0; int opened_ = 0, drawn_ = 0;      // widths: of the screen, the window at first, the window now
  struct Held { int key, note, channel; };
  std::vector<Held> held_;
  int octave_ = 5, mouse_key_ = NONE, idle_ = 0;
  char note_text_[24];
  Section section_ = S_STEPS;
  int page_ = 0, env_ = 0, mod_ = 0, shown_ = NONE, sounding_ = 0;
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
  int playing_ = 0; bool part_pick_ = false; float name_x0_ = 0, name_x1_ = 0;      // the pattern that sounds, from 1; steps 1 to 8 are parts; where the pattern's name is on the display
  bool blink_ = false, slow_ = false; char slot_text_[96]; int last_scroll_ = NONE; double scroll_time_ = 0;
  bool patch_ = false;       // SOURCE is on, in the section that is shown
  bool rec_ = false, press_right_ = false;
  // Presets: what the list shows, the name being written, what each part came from, and the way back.
  bool setups_ = false, confirm_ = false, typed_ = false, moved_ = false;
  std::vector<std::string> mine_;
  int item_ = -1, drag_item_ = -1, place_ = 0;
  std::string name_, own_[kNumParts + 1], base_[kNumParts + 1];
  std::vector<Moment> past_, ahead_;
  Moment session_;
  double saved_until_ = 0, echo_time_ = 0; uint echo_key_ = 0;
  float display_x_[4];
  int hold_ = NONE, written_ = NONE, hold_page_ = 0, lock_to_ = NONE; std::set<int> holds_;       // the steps that are held, the one on the display, and the knob whose value it shows
  double press_time_ = 0; char lock_text_[96];
  int picking_ = NONE, group_ = 1; bool on_depth_ = false;       // the matrix: FROM or TO while its list is open, the section shown there, and whether the wheel turns the depth
  int pressed_ = 0;       // pressed_: what the sequencer presses, bit 0 SEED, bit 1 FREEZE
  int pressed_from_ = NONE; bool waiting_ = false;            // a knob is pressed, and nobody knows yet if it will be turned
  bool help_on_ = false, tip_open_ = false; const tips::Tip* tip_ = NULL; std::string tip_key_; float tip_x_ = 0, tip_y_ = 0, tip_w_ = 0, tip_h_ = 0; double tip_time_ = 0;      // the control under the pointer: centre and half its size
  Curve tip_curve_;
  int single_ = 0, cell_ = 1;      // the list of voices: the line, and the column the wheel turns
  int row_ = 100; Section from_ = S_OSC_A;        // the matrix: the line that is chosen, and where PAGE goes back to
  float window_ = 0; double scale_until_ = 0;      // the seconds across the picture, and until when their new value is bright
  Curve curve_; std::vector<float> curve_key_; const char* wave_ = "";
  bool seed_down_ = false, seed_runs_ = true; double seed_time_ = 0;      // like the button of Beads, see core/effects.cc
  bool shift_key_ = false, drag_slider_ = false;
  const char* message_ = NULL;
  int drag_ = NONE, last_click_ = NONE;
  double drag_y_ = 0;
  float drag_value_ = 0;
  uint32_t last_time_ = 0;
  DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XxlUi)
};

UI* createUI() { return new XxlUi(); }

END_NAMESPACE_DISTRHO
