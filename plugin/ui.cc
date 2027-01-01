// The approved front panel as a plugin window. The drawing is a picture; lights, sliders and display are drawn on top.
#include "DistrhoUI.hpp"
#include "DistrhoPluginUtils.hpp"
#include "DistrhoStandaloneUtils.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include "core/curves.h"
#include "core/modulation.h"
#include "core/params.h"
#include "core/preset_file.h"
#include "core/presets.h"
#include "plugin/library.h"
#include "plugin/res/layout.h"

extern const unsigned char res_panel_png[], res_500_ttf[], res_600_ttf[];
extern const unsigned int res_panel_png_size, res_500_ttf_size, res_600_ttf_size;

bool ScreenSize(double* w, double* h);   // screen.cc

START_NAMESPACE_DISTRHO

using namespace xxl;

template <class T, int N> constexpr int Count(const T (&)[N]) { return N; }

static const Color kOrange(240, 120, 0), kTeal(0, 165, 173), kPink(224, 48, 106), kAmber(240, 160, 32), kRed(255, 42, 42);

// The display: one colour on matte black, in three strengths like a real screen of this kind.
static const int kScreen[3] = { 255, 214, 30 };         // yellow, as in the panel drawing. White: { 240, 243, 245 }
static Color Shade(float s) { return Color(int(kScreen[0] * s), int(kScreen[1] * s), int(kScreen[2] * s)); }
static const Color kText = Shade(1), kDim = Shade(.64f), kLine = Shade(.48f);

struct Page { const char* title; int p[4]; };
enum Section { S_OSC_A, S_MUL, S_OSC_B, S_FILTER, S_AMP, S_ENV, S_MOD, S_FX, S_EQ, S_VOICES, S_SOUNDS, S_STEPS, S_BRANCH, S_RANDOM, S_DRUMS, S_PART, S_MIDI, S_MATRIX, NUM_SECTIONS };
// The preset pages use the display knobs for other things than parameters.
enum { NONE = -1, WHAT = -2, LIST = -3, BACK = -4, PLACE = -5, LETTER = -6, REPLACE = -7, FOLDER = -8, ROW = -9, FIXED = -10 };
static const char kLetters[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_+&'()#";

// Pages of each section. Envelope, modulator and step entries are for number 1; the shown number is added.
static const std::vector<Page> kPages[NUM_SECTIONS] = {
  { { "OSC A", { OSC_A_FINE, OSC_A_SUB, OSC_A_DRIFT, VOICE_GLIDE } }, { "OSC A - TRIGGER", { OSC_A_TRIG, OSC_A_DECAY, OSC_A_COLOUR, NONE } }, { "OSC A - MOD SOURCES", { OSC_A_TIMBRE_SRC, OSC_A_FM_SRC, OSC_A_MORPH_SRC, NONE } } },
  { { "MIX / RM - VCA CV SOURCES", { MUL_A_SRC, MUL_B_SRC, MUL_AB_SRC, MUL_POST_SRC } } },
  { { "OSC B", { OSC_B_FINE, OSC_B_SUB, OSC_B_DRIFT, VOICE_GLIDE } }, { "OSC B - TRIGGER", { OSC_B_TRIG, OSC_B_DECAY, OSC_B_COLOUR, NONE } }, { "OSC B - MOD SOURCES", { OSC_B_TIMBRE_SRC, OSC_B_FM_SRC, OSC_B_MORPH_SRC, NONE } } },
  { { "FILTER", { FILTER_FOLD, FILTER_ENV_SRC, FILTER_MOD, FILTER_MOD_SRC } } },
  { { "AMP", { AMP_ENV_SRC, AMP_MOD_SRC, AMP_PAN_MOD, AMP_PAN_SRC } } },
  { { "ENVELOPE", { ENV1_COUNT, ENV1_LOOP_FROM, ENV1_LOOP_TO, ENV1_TYPE } } },
  { { "MODULATOR", { MOD1_SYNC, MOD1_RANGE, MOD1_CYCLE, NONE } } },
  { { "EFFECTS - RANDOM", { FX_TIME_RND, FX_SIZE_RND, FX_SHAPE_RND, FX_PITCH_RND } } },
  { { "MASTER EQ", { EQ_LOW_F, EQ_LOMID_F, EQ_HIMID_F, EQ_HIGH_F } }, { "MASTER EQ", { EQ_LOMID_Q, EQ_HIMID_Q, EQ_ON, VOLUME } } },
  { { "VOICES", { VOICE_MODE, VOICE_COUNT, VOICE_DETUNE, VOICE_GLIDE } }, { "PLAYING", { VOICE_BEND, VOICE_WHEEL, NONE, NONE } } },
  { { "SAVE", { WHAT, PLACE, LETTER, REPLACE } }, { "LOAD", { WHAT, LIST, NONE, BACK } }, { "PRESET FOLDER", { FOLDER, NONE, NONE, NONE } } },
  { { "STEP", { STEP1_NOTE, STEP1_VEL, STEP1_GATE, STEP1_ON } }, { "STEP", { STEP1_CHANCE, STEP1_BRANCH, NONE, NONE } }, { "SEQUENCE", { SEQ_LENGTH, SEQ_RATE, SEQ_SWING, SEQ_ROOT } }, { "SEQUENCE", { SEQ_KEYS, SEQ_CLOCK, NONE, NONE } } },
  { { "BRANCH", { STEP1_CHANCE, STEP1_BRANCH, STEP1_NOTE, STEP1_VEL } } },
  { { "RANDOM", { RND_LINES, RND_GATES, RND_GATE_BIAS, RND_WIDTH } }, { "RANDOM - NOTES", { RND_SCALE, RND_RANGE, SEQ_ROOT, SEQ_KEYS } }, { "RANDOM", { SEQ_CLOCK, NONE, NONE, NONE } } },
  { { "DRUMS", { SEQ_RATE, SEQ_ROOT, SEQ_KEYS, SEQ_CLOCK } } },
  { { "PART", { PART_LEVEL, VOICE_COUNT, PART_CHANNEL, NONE } } },
  { { "MIDI", { PART_CHANNEL, SEQ_KEYS, VOICE_BEND, VOICE_WHEEL } } },
  { { "MODULATION", { ROW, NONE, FIXED, NONE } } },      // see MatrixKnob
};

// The modulation inputs: what feeds each of them, how much of it, and what they go to. Like a patch cable with an
// attenuverter. SOURCE in a section shows and changes the first, the knobs themselves the second.
struct Cable { int source, depth; Section section; const char* label; const char* to; };
static const Cable kCables[] = {
  { OSC_A_TIMBRE_SRC, OSC_A_TIMBRE_MOD, S_OSC_A, "TIMBRE", "TIMBRE" }, { OSC_A_FM_SRC, OSC_A_FM, S_OSC_A, "FM", "FM" }, { OSC_A_MORPH_SRC, OSC_A_MORPH_MOD, S_OSC_A, "MORPH", "MORPH" },
  { MUL_A_SRC, MUL_A_MOD, S_MUL, "A", "VCA A" }, { MUL_B_SRC, MUL_B_MOD, S_MUL, "B", "VCA B" }, { MUL_AB_SRC, MUL_AB_MOD, S_MUL, "RM", "VCA RM" }, { MUL_POST_SRC, MUL_POST_MOD, S_MUL, "POST", "VCA POST" },
  { OSC_B_TIMBRE_SRC, OSC_B_TIMBRE_MOD, S_OSC_B, "TIMBRE", "TIMBRE" }, { OSC_B_FM_SRC, OSC_B_FM, S_OSC_B, "FM", "FM" }, { OSC_B_MORPH_SRC, OSC_B_MORPH_MOD, S_OSC_B, "MORPH", "MORPH" },
  { FILTER_ENV_SRC, FILTER_ENV, S_FILTER, "ENV", "CUTOFF" }, { FILTER_MOD_SRC, FILTER_MOD, S_FILTER, "MOD", "CUTOFF" },
  { AMP_ENV_SRC, AMP_ENV, S_AMP, "ENV", "LEVEL" }, { AMP_MOD_SRC, AMP_MOD, S_AMP, "MOD", "LEVEL" }, { AMP_PAN_SRC, AMP_PAN_MOD, S_AMP, "PAN", "PAN" },
};

struct Name { const char* name; int param; Section section; };
static const Name kNames[] = {
#define OSC(L) { #L " frequency", OSC_##L##_TUNE, S_OSC_##L }, { #L " harmonics", OSC_##L##_HARMONICS, S_OSC_##L }, { #L " timbre", OSC_##L##_TIMBRE, S_OSC_##L }, \
  { #L " morph", OSC_##L##_MORPH, S_OSC_##L }, { #L " timbre mod", OSC_##L##_TIMBRE_MOD, S_OSC_##L }, { #L " FM", OSC_##L##_FM, S_OSC_##L }, { #L " morph mod", OSC_##L##_MORPH_MOD, S_OSC_##L }
  OSC(A), OSC(B),
  { "multiply A gain", MUL_A, S_MUL }, { "multiply A mod", MUL_A_MOD, S_MUL }, { "multiply B gain", MUL_B, S_MUL }, { "multiply B mod", MUL_B_MOD, S_MUL },
  { "multiply A x B gain", MUL_AB, S_MUL }, { "multiply A x B mod", MUL_AB_MOD, S_MUL }, { "multiply POST gain", MUL_POST, S_MUL }, { "multiply POST mod", MUL_POST_MOD, S_MUL },
  { "filter frequency", FILTER_FREQ, S_FILTER }, { "filter resonance", FILTER_RESO, S_FILTER }, { "filter mode", FILTER_MODE, S_FILTER },
  { "filter envelope", FILTER_ENV, S_FILTER }, { "filter key tracking", FILTER_KEY, S_FILTER }, { "filter drive", FILTER_DRIVE, S_FILTER },
  { "amp response", AMP_RESPONSE, S_AMP }, { "pan", AMP_PAN, S_AMP }, { "stereo spread", AMP_SPREAD, S_AMP }, { "effects send", AMP_FX, S_AMP },
  { "amp ENV", AMP_ENV, S_AMP }, { "amp VEL", AMP_VEL, S_AMP }, { "amp MOD", AMP_MOD, S_AMP }, { "amp LEVEL", AMP_LEVEL, S_AMP },
#define SEG(n) { "segment " #n " shape", ENV1_SHAPE##n, S_ENV }, { "segment " #n " time", ENV1_TIME##n, S_ENV }
  SEG(1), SEG(2), SEG(3), SEG(4), SEG(5), SEG(6),
  { "mod rate", MOD1_RATE, S_MOD }, { "mod shape", MOD1_SHAPE, S_MOD }, { "mod slope", MOD1_SLOPE, S_MOD }, { "mod smoothness", MOD1_SMOOTH, S_MOD }, { "mod shift", MOD1_SHIFT, S_MOD },
  { "fx density", FX_DENSITY, S_FX }, { "fx size", FX_SIZE, S_FX }, { "fx shape", FX_SHAPE, S_FX }, { "fx time", FX_TIME, S_FX }, { "fx pitch", FX_PITCH, S_FX },
  { "fx feedback", FX_FEEDBACK, S_FX }, { "fx dry/wet", FX_DRYWET, S_FX }, { "fx reverb", FX_REVERB, S_FX },
  { "eq hi mid", EQ_HIMID, S_EQ }, { "eq high", EQ_HIGH, S_EQ }, { "eq lo mid", EQ_LOMID, S_EQ }, { "eq low", EQ_LOW, S_EQ }, { "volume", VOLUME, S_EQ }, { "tempo", SEQ_TEMPO, S_STEPS },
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
    library::Folder();           // brings the presets along from before the change of name
    setGeometryConstraints(830, 358, true);
    // Follow the scaling of the screen, but never start larger than the screen.
    double s = getScaleFactor(), screen_w, screen_h;
    if (ScreenSize(&screen_w, &screen_h)) s = std::min(s, std::min(.94 * screen_w / DISTRHO_UI_DEFAULT_WIDTH, .86 * screen_h / DISTRHO_UI_DEFAULT_HEIGHT));
    s = std::max(s, 830.0 / DISTRHO_UI_DEFAULT_WIDTH);
    if (fabs(s - 1) > .01) setSize(uint(DISTRHO_UI_DEFAULT_WIDTH * s), uint(DISTRHO_UI_DEFAULT_HEIGHT * s));
    if (alone_) requestMIDI();
  }

  ~XxlUi() override { if (alone_ && !session_.v.empty()) Session(); }

 protected:
  void parameterChanged(uint32_t i, float v) override {
    const int o = int(i) - kNumHost, n = int(v + .5f);
    if (o < 0) value_.all[i] = v;
    else if (o == 0) sounding_ = n;
    else if (o <= kNumParts) position_[o - 1] = n;
    else { if (rec_ && n != last_key_) Record(n % 128); last_key_ = n; }
    repaint();
  }

  // ---- drawing ----
  void onNanoDisplay() override {
    if (!getContext()) return;      // no 3D graphics on this computer: an empty window, but sound
    const float w = getWidth(), h = getHeight();
    // One scale and one offset for everything. A window of another shape gets an even border.
    scale_ = std::min(w / panel::kWidth, h / panel::kHeight);
    left_ = .5f * (w - scale_ * panel::kWidth); top_ = .5f * (h - scale_ * panel::kHeight);
    beginPath(); rect(0, 0, w, h); fillColor(Color(232, 234, 235)); fill();
    translate(left_, top_);
    scale(scale_, scale_);
    beginPath(); rect(0, 0, panel::kWidth, panel::kHeight);
    fillPaint(imagePattern(0, 0, panel::kWidth, panel::kHeight, 0, panel_, 1)); fill();

    // Rings: all lit dots in one path.
    beginPath();
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      const panel::Knob& k = panel::kKnobs[i];
      const float n = Norm(KnobParam(i));
      if (n < 0) continue;
      const int last = int(n * (k.leds - 1) + .5f), mid = (k.leds - 1) / 2;
      const int a = IsSource(KnobParam(i)) ? last : k.bipolar ? std::min(mid, last) : 0, b = k.bipolar ? std::max(mid, last) : last;
      for (int j = a; j <= b; ++j) {
        const float t = (-135.0f + 270.0f * j / (k.leds - 1)) * float(M_PI) / 180;
        circle(k.x + k.ring * sinf(t), k.y - k.ring * cosf(t), .85f);
      }
    }
    fillColor(kOrange); fill();

    for (int i = 0; i < Count(panel::kSliders); ++i) {
      const panel::Spot& s = panel::kSliders[i];
      const int p = Patch(Param(slider_[i]));
      const float y = s.y + (.5f - Norm(p)) * panel::kTravel;
      Box(s.x - 2.4f, y - 1.7f, 4.8f, 3.4f, .6f, Color(43, 48, 52));
      Box(s.x - 1.7f, y - .5f, 3.4f, 1, .4f, IsSource(p) ? kTeal : kRed);
    }
    Leds();
    for (int i = 0; i < Count(panel::kCaps); ++i) {
      const char* n = panel::kCaps[i].name;
      if (!strncmp(n, "step ", 5)) StepCap(i, atoi(n + 5) - 1);
      const int mode = int(value_[SEQ_MODE]);
      if (!strcmp(n, "steps") && mode == 1) Cap(i, kOrange);
      if (!strcmp(n, "random") && mode == 2) Cap(i, kTeal);
      if (!strcmp(n, "drums") && mode == 3) Cap(i, kPink);
      if (!strcmp(n, "branch") && branch_) Cap(i, kAmber);
      if (!strcmp(n, "part") && pick_) Cap(i, kTeal);
      if (!strcmp(n, "midi") && section_ == S_MIDI) Cap(i, kTeal);
      if (!strcmp(n, "play") && value_[SEQ_PLAY] > .5f) Cap(i, kTeal);
      if (!strcmp(n, "rec") && rec_) Cap(i, kRed);
      if (!strcmp(n, "fx freeze") && value_[FX_FREEZE] > .5f) Cap(i, kTeal);
      if (!strcmp(n, "fx seed") && value_[FX_SEED] > .5f) Cap(i, kOrange);
      if (!strcmp(n, "shift") && fine_) Cap(i, kOrange);
      if (!strcmp(n, "voices") && section_ == S_VOICES) Cap(i, kTeal);
      if (!strcmp(n, "save") && section_ == S_SOUNDS) Cap(i, confirm_ ? kAmber : kTeal);
    }
    Display();
  }

  // The sixteen buttons show the part choice, the steps, the running position or the sounding voices.
  void StepCap(int i, int n) {
    const int mode = int(value_[SEQ_MODE]), at = position_[value_.part] - 1;
    if (pick_) {
      if (n < kNumParts && (n == value_.part || value_.all[HostIndex(n, VOICE_COUNT)] > .5f)) Cap(i, n == value_.part ? kTeal : kOrange);
      return;
    }
    if (mode == 0) { if (sounding_ >> n & 1) Cap(i, kOrange); return; }
    if (mode == 1) {
      const int s = n * kStepStride;
      if (value_[STEP1_ON + s] > .5f) Cap(i, branch_ ? (value_[STEP1_CHANCE + s] > 0 ? kAmber : Color(214, 190, 150)) : kOrange);
      else if (n >= value_[SEQ_LENGTH]) Cap(i, Color(205, 208, 211));
      if (n == step_ && (section_ == S_STEPS || section_ == S_BRANCH)) {
        beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 4.8f); strokeWidth(.6f); strokeColor(Color(43, 48, 52)); stroke();
      }
    }
    if (n == at) { beginPath(); circle(panel::kCaps[i].x, panel::kCaps[i].y, 2.2f); fillColor(kTeal); fill(); }
  }

  void Leds() {
    int seen[9] = { 0 };
    for (int i = 0; i < Count(panel::kLeds); ++i) {
      const panel::Spot& s = panel::kLeds[i];
      const char* n = s.name;
      const Color* c = NULL;
      const Section at = SourceSection(n);
      if (at != NUM_SECTIONS) { if (patch_ && section_ == at) c = &kTeal; }
      else if (const Cable* k = SourceLight(n)) {      // teal: envelope, pink: modulator, amber: played or heard
        const int from = int(value_[k->source]);
        if (from != SRC_OFF) c = from <= SRC_ENV3 ? &kTeal : from <= SRC_MOD2 ? &kPink : &kAmber;
      }
      else if (IsModel(n)) {
        const int m = int(value_[n[0] == 'A' ? OSC_A_MODEL : OSC_B_MODEL]);
        static const Color* bank[3] = { &kTeal, &kPink, &kAmber };
        if (seen[n[0] - 'A']++ == m % 8) c = bank[m / 8];
      } else if (!strcmp(n, "amp type")) { if (seen[2]++ == int(value_[AMP_TYPE])) c = &kTeal; }
      else if (!strcmp(n, "segment type")) {
        const int j = seen[3]++, e = env_ * kEnvStride;
        static const Color* type[3] = { &kTeal, &kAmber, &kPink };
        if (value_[ENV1_TYPE + e] == 1 && j < value_[ENV1_COUNT + e]) c = type[int(value_[ENV1_SEG1 + e + 3 * j])];
      }
      else if (!strcmp(n, "envelope number")) { const int from = Cabled(SRC_ENV1, 3); if (seen[4]++ == (from >= 0 ? from : env_)) c = &kTeal; }
      else if (!strcmp(n, "envelope type")) { if (seen[5]++ == int(value_[ENV1_TYPE + env_ * kEnvStride])) c = &kTeal; }
      else if (!strcmp(n, "mod")) {
        const int j = seen[6]++, m = mod_ * kModStride;
        if (j == 0 && value_[MOD1_RANGE + m] > .5f) c = &kAmber;
        if (j == 1 && value_[MOD1_CYCLE + m] > .5f) c = &kAmber;
        const int from = Cabled(SRC_MOD1, 2);
        if (j == 2) c = (from >= 0 ? from : mod_) ? &kPink : &kTeal;
      }
      else if (!strcmp(n, "eq target")) { if (seen[8]++ == (voice_eq_ ? 0 : 1)) c = &kTeal; }
      else if (!strcmp(n, "fx quality")) { if (seen[7]++ == int(value_[FX_QUALITY])) c = &kTeal; }
      if (!c) continue;
      beginPath(); circle(s.x, s.y, 1.15f); fillColor(*c); fill();
    }
  }

  void Display() {
    const float x0 = panel::kDisplayX - 36.5f, x1 = panel::kDisplayX + 36.5f, y = panel::kDisplayY - 126.25f;
    if (hello_until_ < 0) hello_until_ = Clock() + 2.5;
    if (Clock() < hello_until_) {
      Text(panel::kDisplayX, 128.9f + y, "AMBROSIA", 9.0f, kText, ALIGN_CENTER, "600");
      Text(panel::kDisplayX, 135.0f + y, XXL_VERSION, 2.6f, kDim, ALIGN_CENTER, "600");
      return;
    }
    if (patch_) { PatchDisplay(x0, x1, y); return; }
    if (section_ == S_MATRIX) { MatrixDisplay(x0, x1, y); return; }
    if (section_ == S_SOUNDS) { PresetDisplay(x0, x1, y); return; }
    if (section_ == S_ENV || section_ == S_MOD) { CurveDisplay(x0, x1, y); return; }
    const std::vector<Page>& pages = kPages[section_];
    const Page& page = pages[page_ % pages.size()];
    char left[64], right[64] = "";
    if (section_ == S_ENV) snprintf(left, sizeof(left), "ENVELOPE %d", env_ + 1);
    else if (section_ == S_MOD) snprintf(left, sizeof(left), "MODULATOR %d", mod_ + 1);
    else if (section_ == S_EQ && voice_eq_) snprintf(left, sizeof(left), "VOICE EQ, PART %d", value_.part + 1);
    else if (section_ == S_PART) snprintf(left, sizeof(left), "PART %d", value_.part + 1);
    else if (section_ == S_BRANCH || (section_ == S_STEPS && page.p[0] >= STEP1_ON)) snprintf(left, sizeof(left), "%s %d", page.title, step_ + 1);
    else snprintf(left, sizeof(left), "%s", page.title);
    if (value_.part && section_ != S_PART && section_ != S_EQ) { char t[64]; snprintf(t, sizeof(t), "P%d  %.50s", value_.part + 1, left); snprintf(left, sizeof(left), "%s", t); }
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (const Cable* c = Find(shown_)) DescribeCable(c, right, sizeof(right));
    else if (shown_ >= 0) {
      char v[32], l[32]; Describe(shown_, l, v);
      snprintf(right, sizeof(right), "%s  %s", l, v);
    } else if (section_ == S_OSC_A || section_ == S_OSC_B)
      snprintf(right, sizeof(right), "%s", kModelNames[int(value_[section_ == S_OSC_A ? OSC_A_MODEL : OSC_B_MODEL])]);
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
      Text(x, 128.3f + y, l, 2.4f, kDim, ALIGN_CENTER, "600");
      Text(x, 133.8f + y, v, strlen(v) > 9 ? 2.6f : 3.3f, kText, ALIGN_CENTER, "600");
    }
  }

  void PatchDisplay(float x0, float x1, float y) {
    char left[64], right[64] = "PAGE = ALL MODULATIONS", v[32];
    const char* name = section_ == S_OSC_A ? "OSC A" : section_ == S_OSC_B ? "OSC B" : section_ == S_MUL ? "MIX / RM" : section_ == S_FILTER ? "FILTER" : "AMP";
    if (value_.part) snprintf(left, sizeof(left), "P%d  %s", value_.part + 1, name); else snprintf(left, sizeof(left), "%s", name);
    const Cable* c = Find(shown_);
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (c) DescribeCable(c, right, sizeof(right));       // where it comes from, where it goes, how much
    else if (shown_ >= 0) { char l[32]; Describe(shown_, l, v); snprintf(right, sizeof(right), "%s  %s", l, v); }
    Text(x0, 121.4f + y, left, 3.2f, kText, ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, 3.2f, kText, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    int col = 0;
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      if (strncmp(panel::kKnobs[i].name, "display", 7)) continue;
      const Cable* k = Nth(section_, col++);
      if (!k) continue;
      FormatParam(k->source, value_[k->source], v, 32);
      Text(panel::kKnobs[i].x, 128.3f + y, k->label, 2.4f, k == c ? kText : kDim, ALIGN_CENTER, "600");
      Text(panel::kKnobs[i].x, 133.8f + y, v, strlen(v) > 9 ? 2.6f : 3.3f, kText, ALIGN_CENTER, "600");
    }
  }

  // ---- the curve of the envelope or modulator, in the dots of the real display ----
  enum { ROWS = 29 };
  void CurveDisplay(float x0, float x1, float y) {
    const bool env = section_ == S_ENV;
    const int first = env ? ENV1_TYPE + env_ * kEnvStride : MOD1_RATE + mod_ * kModStride, size = env ? kEnvStride : kModStride;
    std::vector<float> p(size);
    for (int i = 0; i < size; ++i) p[i] = value_[first + i];
    std::vector<float> key = p; key.push_back(float(first)); key.push_back(value_[SEQ_TEMPO]);
    if (key != curve_key_) {
      curve_key_ = key;
      if (env) DrawEnvelope(p.data(), ROWS, &curve_); else { DrawModulator(p.data(), value_[SEQ_TEMPO], ROWS, &curve_); wave_ = WaveName(p.data()); }
    }
    const int type = env ? int(p[0]) : 0, at = env ? shown_ - first - 1 : -1;
    const int touched = at >= 0 && at < 18 && type < 2 ? at / 3 : -1;
    // Top line: what this is, and what was touched.
    char left[64], right[64] = "", part[8] = "", t[48];
    if (value_.part) snprintf(part, sizeof(part), "P%d  ", value_.part + 1);
    if (!env) snprintf(left, sizeof(left), "%sMOD %d   %s", part, mod_ + 1, wave_);
    else if (type == 1 && touched >= 0) snprintf(left, sizeof(left), "%sENV %d   %d %s", part, env_ + 1, touched + 1, p[1 + 3 * touched + 2] < .5f ? "RAMP" : p[1 + 3 * touched + 2] < 1.5f ? "STEP" : "HOLD");
    else snprintf(left, sizeof(left), "%sENV %d   %s", part, env_ + 1, type == 0 ? "ADSR" : type == 1 ? "STAGES" : "TIDAL");
    if (message_) snprintf(right, sizeof(right), "%s", message_);
    else if (shown_ >= first && shown_ < first + size) {
      char l[32], v[32]; Describe(shown_, l, v);
      snprintf(right, sizeof(right), "%s  %s", l, v);
      if (type == 1 && touched >= 0 && at % 3 < 2) {           // the other control of the same segment
        static const char* const knob[] = { "UNUSED", "CURVE", "END LEVEL", "LENGTH", "NO EFFECT", "GLIDE", "SHAPE" };
        const SegmentUse use = KnobUse(p.data(), touched);
        if (use == USE_OFF) snprintf(right, sizeof(right), "NOT USED: SEGMENTS IS %d", int(value_[ENV1_COUNT + env_ * kEnvStride]));
        else if (at % 3 == 0) snprintf(right, sizeof(right), "%s  %s     KNOB: %s", l, v, knob[use]);
        else snprintf(right, sizeof(right), "%s  %s     SLIDER: %s", l, v, p[1 + 3 * touched + 2] < .5f ? "TIME" : "LEVEL");
      }
    }
    Text(x0, 120.9f + y, left, 3.0f, kText, ALIGN_LEFT, "600");
    Text(x1, 120.9f + y, right, 3.0f, kText, ALIGN_RIGHT, "600");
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
        if (s >= 0 && (!curve_.num_next || x + end < 380) && end - x > (type == 0 && s > 3 ? 20 : 6)) {
          if (type) snprintf(t, sizeof(t), "%d", s + 1); else snprintf(t, sizeof(t), "%s", adsr[s]);
          Text(x0 + .5f * (x + end) * dot, 133.0f + y, t, 2.1f, s == touched ? kText : kDim, ALIGN_CENTER, "600");
        }
        x = end;
      }
    }
    if (curve_.key_up >= 0 && curve_.key_up < 225) Text(x0 + (curve_.key_up + 3) * dot, (type == 2 ? 133.1f : 124.3f) + y, "KEY UP", 2.0f, kDim, ALIGN_LEFT, "600");
    if (curve_.num_next) Text(x1, 133.0f + y, "NOTE = NEXT STEP", 1.9f, kDim, ALIGN_RIGHT, "600");
    if (!env) {
      const float hz = ModHz(p.data(), value_[SEQ_TEMPO]);
      if (hz < .1f) snprintf(t, sizeof(t), "%s = %.0f s", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "1 CYCLE" : "LENGTH", 1 / hz);
      else if (hz < 2) snprintf(t, sizeof(t), "%s = %.1f s", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "1 CYCLE" : "LENGTH", 1 / hz);
      else snprintf(t, sizeof(t), hz < 100 ? "%s = %.0f ms" : "%s = %.1f ms", p[MOD1_CYCLE - MOD1_RATE] > .5f ? "1 CYCLE" : "LENGTH", 1000 / hz);
      Text(.5f * (x0 + x1), 133.1f + y, t, 2.1f, kDim, ALIGN_CENTER, "600");
    }
    // Bottom line: the four knobs below.
    const Page& page = kPages[section_][0];
    for (int i = 0; i < 4; ++i) {
      if (page.p[i] == NONE || (env && type != 1 && i < 3)) continue;
      char l[32], v[32]; Describe(Shift(page.p[i]), l, v);
      snprintf(t, sizeof(t), "%s %s", l, v);
      Text(display_x_[i], 136.1f + y, t, 2.3f, shown_ == Shift(page.p[i]) ? kText : kDim, ALIGN_CENTER, "600");
    }
  }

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
    if (p >= MOD1_RATE && p < MOD1_RATE + kModStride) return p + mod_ * kModStride;
    if (voice_eq_ && p >= EQ_LOW && p <= EQ_ON) return p == EQ_ON ? NONE : p < EQ_LOW_F ? p - EQ_LOW + VEQ_LOW : p - EQ_LOW_F + VEQ_LOW_F;
    if (p >= STEP1_ON && p < STEP1_ON + kStepStride) return p + step_ * kStepStride;
    return p;
  }
  // ---- SOURCE: while it is on, the modulation knobs of its section choose the source instead of the depth ----
  static bool IsSource(int p) { return p >= 0 && kParams[p].kind == K_SOURCE; }
  static const Cable* Find(int p) { for (const Cable& c : kCables) if (p == c.source || p == c.depth) return &c; return NULL; }
  static const Cable* Nth(Section s, int n) { for (const Cable& c : kCables) if (c.section == s && !n--) return &c; return NULL; }
  int Patch(int p) const { const Cable* c = patch_ && p >= 0 ? Find(p) : NULL; return c && c->section == section_ ? c->source : p; }
  // Which envelope or modulator feeds the input touched last, or -1.
  int Cabled(int first, int count) const {
    const Cable* c = patch_ ? Find(shown_) : NULL;
    const int s = c ? int(value_[c->source]) - first : -1;
    return s >= 0 && s < count ? s : -1;
  }
  static bool IsModel(const char* n) { return (n[0] == 'A' || n[0] == 'B') && !strncmp(n + 1, " model", 6); }
  // The light under a depth knob, named after it: "A FM source light".
  static const Cable* SourceLight(const char* n) {
    const char* end = strstr(n, " source light");
    if (!end) return NULL;
    for (const Name& k : kNames) if (!strncmp(k.name, n, end - n) && !k.name[end - n]) return Find(k.param);
    return NULL;
  }
  // "ENV 1 > TIMBRE  +40 %"
  void DescribeCable(const Cable* c, char* text, int size) const {
    char v[32], d[32];
    FormatParam(c->source, value_[c->source], v, 32); FormatParam(c->depth, value_[c->depth], d, 32);
    snprintf(text, size, "%s > %s  %s", v, c->to, d);
  }
  static Section SourceSection(const char* n) {
    static const struct { const char* name; Section s; } k[] = { { "A source", S_OSC_A }, { "mix source", S_MUL }, { "B source", S_OSC_B }, { "filter source", S_FILTER }, { "amp source", S_AMP } };
    for (const auto& i : k) if (!strcmp(n, i.name)) return i.s;
    return NUM_SECTIONS;
  }
  // The envelope and modulator buttons choose too: the first press picks number 1, the next ones go on from there.
  bool PickSource(int first, int count) {
    const Cable* c = patch_ ? Find(shown_) : NULL;
    if (!c) return false;
    const int now = int(value_[c->source]) - first;
    const float v = float(first + (now >= 0 && now < count ? (now + 1) % count : 0));
    Edit(c->source, true); Set(c->source, v); Edit(c->source, false);
    return true;
  }
  // Click: on. Click again: off.
  void SourceButton(Section s) {
    if (fine_ || shift_key_) { fine_ = false; OpenMatrix(s); return; }        // SHIFT + SOURCE
    const bool off = patch_ && section_ == s;
    section_ = s; page_ = 0; shown_ = NONE;
    patch_ = !off;
    if (patch_) shown_ = Nth(s, 0)->source;
  }

  int Param(const Name* n) const { return n ? Shift(n->param) : NONE; }
  int KnobParam(int i) const {
    const char* n = panel::kKnobs[i].name;
    if (!strncmp(n, "display knob ", 13)) {
      if (section_ == S_MATRIX) return MatrixKnob(n[13] - '1');
      if (patch_) { const Cable* c = Nth(section_, n[13] - '1'); return c ? c->source : NONE; }
      const int p = kPages[section_][page_ % kPages[section_].size()].p[n[13] - '1'];
      return p >= 0 ? Shift(p) : p;
    }
    if (SeqKnob(i)) {      // RATE SPREAD BIAS STEPS JITTER DEJA VU LENGTH / SWING MAP X MAP Y CHAOS FILL 1-3
      static const int set[3][7] = { { SEQ_RATE, NONE, NONE, NONE, NONE, NONE, SEQ_LENGTH },
        { SEQ_RATE, RND_SPREAD, RND_BIAS, RND_STEPS, RND_JITTER, RND_DEJAVU, SEQ_LENGTH },
        { SEQ_SWING, DRUM_X, DRUM_Y, DRUM_CHAOS, DRUM_FILL1, DRUM_FILL2, DRUM_FILL3 } };
      int n = 0;
      for (int j = 0; j < i; ++j) n += SeqKnob(j);
      return set[std::max(0, int(value_[SEQ_MODE]) - 1)][n];
    }
    return Patch(Param(knob_[i]));
  }
  static bool SeqKnob(int i) { return !strncmp(panel::kKnobs[i].name, "random ", 7); }
  Section SeqSection() const { const int m = int(value_[SEQ_MODE]); return m == 2 ? S_RANDOM : m == 3 ? S_DRUMS : branch_ ? S_BRANCH : S_STEPS; }
  float Norm(int p) const {
    if (p < NONE) return std::max(0, At(p)) / float(std::max(1, Items(p) - 1));
    return p < 0 ? -1.0f : (value_[p] - kParams[p].min) / (Top(p) - kParams[p].min);
  }
  // The ranges of the matrix leave room for later. Only what exists can be chosen.
  static float Top(int p) {
    if (p >= SLOT1_SRC && p < VEQ_LOW_F) { const int k = (p - SLOT1_SRC) % kSlotStride; if (k == 0) return NUM_SOURCES - 1; if (k == 1) return float(kNumDestinations - 1); }
    return kParams[p].max;
  }
  // Name and value. The envelope controls mean different things in the three types.
  void Describe(int p, char* label, char* value) const {
    snprintf(label, 32, "%s", kParams[p].label);
    FormatParam(p, value_[p], value, 32);
    if (p == MOD1_RATE || p == MOD2_RATE) {
      const int m = p == MOD1_RATE ? 0 : kModStride;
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
      static const char* const t[6] = { "TIME", "SLOPE", "SHAPE", "SMOOTH", "REDUCE", "MODE" };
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
    value_[p] = v;
    setParameterValue(HostIndex(value_.part, p), v);
    if (p == VOICE_COUNT) ShareVoices();
  }
  void Edit(int p, bool on) { editParameter(uint32_t(HostIndex(value_.part, p)), on); }
  void SetHost(int host, float v) {
    if (value_.all[host] == v) return;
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
  void Record(int note) {
    const int s = step_ * kStepStride;
    SetHost(HostIndex(value_.part, STEP1_ON + s), 1);
    SetHost(HostIndex(value_.part, STEP1_NOTE + s), std::max(-36.0f, std::min(36.0f, note - value_[SEQ_ROOT])));
    step_ = (step_ + 1) % std::max(1, int(value_[SEQ_LENGTH]));
  }
  void SelectPart(int k) {
    value_.part = k; pick_ = false; shown_ = NONE; section_ = S_PART; patch_ = false; page_ = 0;
    if (value_[VOICE_COUNT] < .5f) message_ = "NO VOICES YET: TURN VOICES";
  }
  void Step(int p) { Edit(p, true); Set(p, value_[p] >= kParams[p].max ? kParams[p].min : value_[p] + 1); Edit(p, false); shown_ = p; }
  // ---- the modulation matrix ----
  // One list: first the cables of the panel that are in use, then the free slots. Rows 0 to 99 are in kCables, 100 and up slots.
  std::vector<int> Rows() const {
    std::vector<int> r;
    for (int i = 0; i < Count(kCables); ++i)
      if (i == row_ || (int(value_[kCables[i].source]) != SRC_OFF && fabsf(value_[kCables[i].depth]) >= .005f)) r.push_back(i);
    for (int i = 0; i < kNumSlots; ++i) r.push_back(100 + i);
    return r;
  }
  void OpenMatrix(Section from) {
    row_ = -1;
    const std::vector<int> r = Rows();
    for (int i : r) if (row_ < 0 && i < 100 && kCables[i].section == from) row_ = i;       // start at the section of the button
    if (row_ < 0) row_ = r[0];
    from_ = from; section_ = S_MATRIX; page_ = 0; patch_ = false; shown_ = NONE;
  }
  int MatrixKnob(int k) const {
    if (k == 0) return ROW;
    if (row_ >= 100) return SLOT1_SRC + (row_ - 100) * kSlotStride + k - 1;
    const Cable& c = kCables[row_];
    return k == 1 ? c.source : k == 2 ? int(FIXED) : c.depth;
  }
  void ClearRow() {
    for (int k = 1; k < 4; ++k) {
      const int p = MatrixKnob(k);
      if (p < 0 || (row_ < 100 && k == 1)) continue;      // a cable keeps its source, only the depth goes to zero
      Edit(p, true); Set(p, 0); Edit(p, false);
    }
    Say(row_ < 100 ? "DEPTH IS ZERO" : "SLOT IS EMPTY");
  }
  enum { LINES = 5 };
  int FirstLine(int at, int count) const { return std::max(0, std::min(count - LINES, at - LINES / 2)); }
  static constexpr float kLineStep = 2.95f, kLineTop = 122.3f;
  void MatrixDisplay(float x0, float x1, float y) {
    const float column[4] = { x0 + 1, display_x_[1] - 8, display_x_[2] - 8, x1 - 1 };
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
      const int r = rows[i];
      const int source = r < 100 ? kCables[r].source : SLOT1_SRC + (r - 100) * kSlotStride, depth = r < 100 ? kCables[r].depth : source + 2;
      const bool used = r < 100 || (value_[source] > .5f && value_[source + 1] > .5f && fabsf(value_[depth]) >= .005f);
      const Color c = chosen ? Color(12, 12, 12) : used ? kText : kLine;
      if (r < 100) snprintf(t, sizeof(t), "PANEL"); else snprintf(t, sizeof(t), "SLOT %d", r - 99);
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
      FormatParam(depth, value_[depth], v, 32);
      Text(column[3], base, v, 2.5f, c, ALIGN_RIGHT, "600");
    }
    // Where in the list this is.
    beginPath(); rect(x1 + .7f, kLineTop + y + LINES * kLineStep * top / count, .5f, LINES * kLineStep * std::min(1.0f, float(LINES) / count)); fillColor(kLine); fill();
  }
  // A click on a line of the list. Returns false outside it.
  bool ClickLine(float x, float y) {
    const int line = int(floorf((y - panel::kDisplayY + 126.25f - kLineTop) / kLineStep));
    if (section_ != S_MATRIX || fabsf(x - panel::kDisplayX) > 37.5f || line < 0 || line >= LINES) return false;
    const std::vector<int> rows = Rows();
    const int i = FirstLine(At(ROW), int(rows.size())) + line;
    if (i < int(rows.size())) row_ = rows[i];
    return true;
  }

  // ---- presets ----
  // SAVE asks for a name, a second press stores. PAGE: load, then the folder. Only the four display knobs, SAVE and PAGE
  // are needed, so that the hardware can work the same way with its card.
  library::Kind Kind() const { return setups_ ? library::SETUP : library::SOUND; }
  int Slot() const { return setups_ ? kNumParts : value_.part; }        // names are kept for each part and for the whole
  bool Naming() const { return section_ == S_SOUNDS && page_ == 0 && !patch_; }
  void OpenPresets(int page) {
    ReleaseAll();
    section_ = S_SOUNDS; patch_ = pick_ = false; page_ = page; shown_ = NONE;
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
    switch (p) {
      case WHAT: return 2;
      case LIST: return int(mine_.size()) + (setups_ ? kNumSetups - 1 : kNumPresets);
      case BACK: return int(past_.size()) + 1;
      case PLACE: return kMaxName;
      case LETTER: return int(sizeof(kLetters)) - 1;
      case REPLACE: return int(mine_.size()) + 1;
      case ROW: return int(Rows().size());
    }
    return 1;
  }
  int At(int p) const {
    switch (p) {
      case WHAT: return setups_;
      case LIST: return item_;
      case BACK: return At();
      case PLACE: return place_;
      case LETTER: { const char* c = place_ < int(name_.size()) ? strchr(kLetters, name_[place_]) : NULL; return c && *c ? int(c - kLetters) : 0; }
      case REPLACE: return Mine(name_) + 1;
      case ROW: { const std::vector<int> r = Rows(); return int(std::find(r.begin(), r.end(), row_) - r.begin()); }
    }
    return 0;
  }
  void Choose(int p, int i) {
    i = std::max(0, std::min(Items(p) - 1, i));
    confirm_ = false;
    if (i == At(p) && p != FIXED) return;
    switch (p) {
      case ROW: row_ = Rows()[i]; break;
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
    if (p == WHAT) Choose(p, !setups_);
    else if (p == LIST && item_ >= 0) LoadItem();
    else if (p == BACK) Back();
    else if (p == PLACE) Choose(p, (place_ + 1) % std::min(kMaxName, int(name_.size()) + 1));
    else if (p == FOLDER) library::OpenFolder();
  }
  void Plain() { for (char& c : name_) if (c & 128) c = '_'; }      // names of files can have other letters, the knob has not

  void LoadItem() {
    std::vector<float> v(value_.all, value_.all + kNumHost);
    const int count = int(mine_.size()), slot = Slot();
    const bool mine = item_ < count;
    if (mine) {
      std::string text;
      if (!library::Read(Kind(), mine_[item_], &text) || !(setups_ ? ReadSetup(text, v.data()) : ReadSound(text, value_.part, v.data()))) { Say("FILE CANNOT BE READ"); return; }
    }
    else if (setups_) LoadSetup(item_ - count + 1, v.data());
    else LoadSound(item_ - count, value_.part, v.data());
    Remember();
    Apply(v);
    loaded_ = Now();
    if (setups_) for (int i = 0; i <= kNumParts; ++i) { own_[i].clear(); base_[i].clear(); }
    own_[slot] = mine ? mine_[item_] : "";
    base_[slot] = mine ? "" : setups_ ? SetupName(item_ - count + 1) : kPresets[item_ - count].name;
  }
  void Apply(const std::vector<float>& v) { for (int p = 0; p < kNumHost; ++p) SetHost(p, v[p]); }

  // The way back. Before a preset replaces something that was changed by hand, that is kept. At() is the place in this
  // history, and its end means what sounds now.
  struct Moment { std::vector<float> v; std::string own[kNumParts + 1], base[kNumParts + 1]; };
  Moment Now() const { Moment m; m.v.assign(value_.all, value_.all + kNumHost); m.v[SEQ_PLAY] = 0; m.v[FX_SEED] = 0; for (int i = 0; i <= kNumParts; ++i) { m.own[i] = own_[i]; m.base[i] = base_[i]; } return m; }
  // Music programs send values back slightly rounded.
  static bool Same(const Moment& a, const Moment& b) {
    if (a.v.size() != b.v.size()) return false;
    for (int i = 0; i < kNumHost; ++i) { int part, p; FromHost(i, &part, &p); if (fabsf(a.v[i] - b.v[i]) > 1e-4f * (kParams[p].max - kParams[p].min)) return false; }
    return true;
  }
  int At() const { return now_ < int(past_.size()) && Same(past_[now_], Now()) ? now_ : int(past_.size()); }
  void Remember() {
    const Moment m = Now();
    if (At() < int(past_.size()) || Same(m, loaded_)) { now_ = int(past_.size()); return; }       // kept already, or a preset as it is
    past_.push_back(m);
    if (past_.size() > 30) past_.erase(past_.begin());
    now_ = int(past_.size());
  }
  void Back() {
    int at = At();
    if (at == int(past_.size())) {
      const bool kept = !past_.empty() && Same(past_.back(), Now());
      if (!at || (at == 1 && kept)) { Say("NOTHING TO UNDO"); return; }
      if (kept) --at; else past_.push_back(Now());
    }
    if (!at) { Say("NOTHING OLDER"); return; }
    Recall(at - 1);
  }
  void Forward() { if (At() + 1 < int(past_.size())) Recall(At() + 1); }
  void Recall(int i) {
    now_ = i;
    const Moment m = past_[i];
    std::vector<float> v = m.v;
    v[SEQ_PLAY] = value_.all[SEQ_PLAY];
    Apply(v);
    for (int k = 0; k <= kNumParts; ++k) { own_[k] = m.own[k]; base_[k] = m.base[k]; }
    const int page = page_; Refresh(); page_ = page;
    Say(i + 1 == int(past_.size()) ? "NEWEST" : "EARLIER SOUND IS BACK");
  }

  void Save() {
    const std::string name = Mine(name_) >= 0 ? name_ : CleanName(name_);      // a name that is a file already is fine as it is
    const int old = Mine(name);
    if (name.empty()) { Say("GIVE IT A NAME"); return; }
    if (old >= 0 && !confirm_) { confirm_ = true; Say("SAVE AGAIN = REPLACE"); return; }
    confirm_ = false;
    const std::string file = old >= 0 ? mine_[old] : name;
    if (!library::Write(Kind(), file, setups_ ? WriteSetup(value_.all) : WriteSound(value_.all, value_.part))) { Say("NOT SAVED: CANNOT WRITE"); return; }
    own_[Slot()] = file; base_[Slot()].clear();
    loaded_ = Now();             // safe in a file, so browsing need not keep it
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
    else if (page_ == 0) snprintf(right, sizeof(right), "%s", Mine(name_) >= 0 ? "SAVE = REPLACE   PAGE = LOAD" : "SAVE = STORE   PAGE = LOAD");
    else if (page_ == 1) snprintf(right, sizeof(right), !saved && setups_ ? "REPLACES ALL PARTS" : "");
    Text(x0, 121.4f + y, left, 3.2f, kText, ALIGN_LEFT, "600");
    Text(x1, 121.4f + y, right, 3.2f, kText, ALIGN_RIGHT, "600");
    beginPath(); rect(x0, 123.5f + y, 73, .2f); fillColor(kLine); fill();
    if (page_ == 2) {
      Text(x[0], 128.3f + y, "PRESS", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[0], 133.8f + y, "OPEN", 3.3f, kText, ALIGN_CENTER, "600");
      std::string f = library::Folder();
      if (f.size() > 38) f = "..." + f.substr(f.size() - 35);
      Text(x1, 133.8f + y, f.c_str(), 2.6f, kText, ALIGN_RIGHT, "600");
      return;
    }
    if (saved) {          // nobody should have to wonder
      Box(x0, 125.2f + y, 73, 10.4f, 1, kText);
      snprintf(t, sizeof(t), "SAVED:  %.32s", own_[Slot()].c_str());
      Text(.5f * (x0 + x1), 131.9f + y, t, 4.2f, Color(12, 12, 12), ALIGN_CENTER, "600");
      return;
    }
    Text(x[0], 128.3f + y, "WHAT", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[0], 133.8f + y, kind, 3.3f, kText, ALIGN_CENTER, "600");
    const float middle = .5f * (x[1] + x[2]);
    if (page_ == 0) {
      Text(x[1], 128.3f + y, "CURSOR", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[2], 128.3f + y, "LETTER", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 128.3f + y, "REPLACE", 2.4f, kDim, ALIGN_CENTER, "600");
      const int at = Mine(name_);
      if (at >= 0) snprintf(t, sizeof(t), "%d/%d", at + 1, int(mine_.size())); else snprintf(t, sizeof(t), "NEW");
      Text(x[3], 133.8f + y, t, 3.3f, kText, ALIGN_CENTER, "600");
      // The name with a line under the letter that the knob changes.
      const std::string s = name_.substr(0, 40);
      const float size = Fit(s, 3.6f, 37), width = Width(s), start = middle - .5f * width;
      Text(start, 133.8f + y, s.c_str(), size, kText, ALIGN_LEFT, "600");
      const bool inside = place_ < int(s.size());
      const float a = start + (inside ? Width(s.substr(0, place_)) : width), b = inside ? start + Width(s.substr(0, place_ + 1)) : a + 2;
      beginPath(); rect(a, 134.6f + y, std::max(.8f, b - a), .45f); fillColor(kText); fill();
    } else {
      const int count = int(mine_.size()), factory = Items(LIST) - count;
      std::string s = "Turn to choose";
      if (item_ < 0) snprintf(t, sizeof(t), "%d YOURS, %d FACTORY", count, factory);
      else if (item_ < count) { snprintf(t, sizeof(t), "YOURS %d/%d", item_ + 1, count); s = mine_[item_]; }
      else { snprintf(t, sizeof(t), "FACTORY %d/%d", item_ - count + 1, factory); s = setups_ ? SetupName(item_ - count + 1) : kPresets[item_ - count].name; }
      Text(middle, 128.3f + y, t, 2.4f, kDim, ALIGN_CENTER, "600");
      Text(middle, 133.8f + y, s.c_str(), Fit(s, 3.6f, 37), kText, ALIGN_CENTER, "600");
      const int back = int(past_.size()) - At();
      const bool any = !past_.empty();
      if (back) snprintf(t, sizeof(t), "%d BACK", back); else snprintf(t, sizeof(t), any ? "PRESS" : "-");
      Text(x[3], 128.3f + y, "UNDO", 2.4f, kDim, ALIGN_CENTER, "600"); Text(x[3], 133.8f + y, t, 3.3f, kText, ALIGN_CENTER, "600");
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
    else if (key == kKeyEscape) { section_ = S_OSC_A; page_ = 0; }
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
      session_ = loaded_ = Now();
      return;
    }
    bool same = Same(m, session_);
    for (int i = 0; i <= kNumParts; ++i) same = same && m.own[i] == session_.own[i];
    if (same) return;
    std::string names;
    for (int i = 0; i <= kNumParts; ++i) if (!own_[i].empty()) names += "#own " + std::to_string(i) + " " + own_[i] + "\n";
    if (library::WriteSession(names + WriteSetup(m.v.data()))) session_ = m;
  }

  // ---- mouse ----
  // Finds the control under the pointer. Returns its parameter, or NONE.
  int Hit(float x, float y, Section* s, bool* slider) const {
    *slider = false;
    for (const panel::Spot& k : panel::kLeds)      // a source light can be turned like a knob
      if (const Cable* c = hypotf(x - k.x, y - k.y) < 1.7f ? SourceLight(k.name) : NULL) { *s = c->section; return c->source; }
    for (int i = 0; i < Count(panel::kKnobs); ++i) {
      const panel::Knob& k = panel::kKnobs[i];
      if (hypotf(x - k.x, y - k.y) < k.radius + 1.0f) { *s = SeqKnob(i) || (knob_[i] && knob_[i]->param == SEQ_TEMPO) ? SeqSection() : knob_[i] ? knob_[i]->section : section_; return KnobParam(i); }
    }
    for (int i = 0; i < Count(panel::kSliders); ++i) {
      const panel::Spot& k = panel::kSliders[i];
      if (fabsf(x - k.x) < 3.6f && fabsf(y - k.y) < .5f * panel::kTravel + 3) { *slider = true; *s = slider_[i]->section; return Patch(Param(slider_[i])); }
    }
    return NONE;
  }
  // Another section leaves SOURCE, but its lights stay.
  void Hello() { if (hello_until_) { hello_until_ = 0; repaint(); } }
  void Show(Section s) { if (s != section_) { section_ = s; page_ = 0; patch_ = false; } }

  bool onMouse(const MouseEvent& ev) override {
    if (ev.press) Hello();
    const float x = PanelX(ev.pos.getX()), y = PanelY(ev.pos.getY());
    if (!ev.press) {
      if (seed_down_) { seed_down_ = false; Set(FX_SEED, 0); Edit(FX_SEED, false); if (Clock() - seed_time_ >= 1.5) seed_runs_ = true; message_ = seed_runs_ ? "SEED: RUNS BY ITSELF" : value_[FX_SIZE] > .98f ? "SEED: TAP THE TIME" : "SEED: HOLD TO PLAY GRAINS"; repaint(); return true; }
      if (mouse_key_ != NONE) { Release(mouse_key_); mouse_key_ = NONE; repaint(); return true; }
      if (press_ >= 0) {          // a step button: a click switches, a drag has changed the value
        if (step_drag_ != NONE) Edit(step_drag_, false);
        else if (branch_) { const int c = STEP1_CHANCE + press_ * kStepStride; Edit(c, true); Set(c, value_[c] > 0 ? 0 : .5f); Edit(c, false); shown_ = c; }
        else { const int o = STEP1_ON + press_ * kStepStride; Edit(o, true); Set(o, value_[o] > .5f ? 0 : 1); Edit(o, false); }
        press_ = step_drag_ = NONE;
        repaint();
        return true;
      }
      if (drag_ == NONE) return false;
      const int p = drag_;
      drag_ = NONE;
      if (p >= 0) Edit(p, false);
      else {
        if (!moved_) Click(p); else if (p == LIST && setups_ && item_ != drag_item_ && item_ >= 0) LoadItem();
        repaint();
      }
      return true;
    }
    if (ev.button != 1 && ev.button != 3) return false;
    message_ = NULL; saved_until_ = 0;
    Section s = section_; bool slider;
    const int p = Hit(x, y, &s, &slider);
    if (p != NONE) {
      Show(s);
      const uint32_t now = ev.time;
      const bool twice = p == last_click_ && now - last_time_ < 400;
      last_click_ = p; last_time_ = now;
      shown_ = p;
      if (p == ROW && (twice || ev.button == 3)) ClearRow();
      else if (p >= 0 && (twice || ev.button == 3)) {     // a press of the knob: back to the default
        Edit(p, true); Set(p, kParams[p].def); Edit(p, false);
      } else {
        drag_ = p; drag_y_ = ev.pos.getY(); drag_slider_ = slider; moved_ = false; drag_item_ = item_;
        drag_value_ = Norm(p);
        if (p >= 0) Edit(p, true);
      }
      repaint();
      return true;
    }
    if (!OnCap(x, y, "save")) confirm_ = false;
    if (ClickLine(x, y)) { repaint(); return true; }
    press_y_ = ev.pos.getY(); press_right_ = ev.button == 3; shift_key_ = ev.mod & kModifierShift;
    if (Button(x, y)) { repaint(); return true; }
    return false;
  }

  static bool OnCap(float x, float y, const char* name) {
    for (const panel::Spot& b : panel::kCaps) if (!strcmp(b.name, name)) return hypotf(x - b.x, y - b.y) <= 5.2f;
    return false;
  }
  bool Button(float x, float y) {
    const int e = env_ * kEnvStride, m = mod_ * kModStride;
    // Model symbols and lights: teal left, pink right, amber on the light between them.
    int led = 0;
    for (int i = 0; i < Count(panel::kLeds); ++i) {
      const panel::Spot& s = panel::kLeds[i];
      if (!IsModel(s.name)) continue;
      const int row = led++ % 8;
      if (fabsf(y - s.y) > 2.6f || fabsf(x - s.x) > 6) continue;
      const int bank = x < s.x - 1.3f ? 0 : x > s.x + 1.3f ? 1 : 2, p = s.name[0] == 'A' ? OSC_A_MODEL : OSC_B_MODEL;
      Show(s.name[0] == 'A' ? S_OSC_A : S_OSC_B); shown_ = p;
      Edit(p, true); Set(p, bank * 8 + row); Edit(p, false);
      return true;
    }
    for (const panel::Spot& b : panel::kButtons) {
      if (hypotf(x - b.x, y - b.y) > 3.2f) continue;
      const std::string n = b.name;
      const Section from = SourceSection(b.name);
      if (from != NUM_SECTIONS) SourceButton(from);
      else if (n.compare(1, 6, " model") == 0) {
        // Left: next model of the teal bank. Right: through the pink and the amber bank.
        const int p = n[0] == 'A' ? OSC_A_MODEL : OSC_B_MODEL, now = int(value_[p]);
        const bool left = n.find("1-8") != std::string::npos;
        Show(n[0] == 'A' ? S_OSC_A : S_OSC_B); shown_ = p;
        Edit(p, true); Set(p, left ? (now < 8 ? (now + 1) % 8 : 0) : (now >= 8 && now < 23 ? now + 1 : 8)); Edit(p, false);
      }
      else if (n == "amp behaviour") { Show(S_AMP); Step(AMP_TYPE); }
      else if (n == "envelope select" && PickSource(SRC_ENV1, 3)) {}
      else if (n == "mod mod 1 2" && PickSource(SRC_MOD1, 2)) {}
      else if (n == "envelope select") { env_ = (env_ + 1) % 3; Show(S_ENV); shown_ = NONE; }
      else if (n == "envelope type") { Show(S_ENV); Step(ENV1_TYPE + e); }
      else if (n.compare(0, 8, "segment ") == 0) {
        Show(S_ENV);
        if (value_[ENV1_TYPE + e] == 1) Step(ENV1_SEG1 + e + 3 * (n[8] - '1')); else message_ = "SEGMENT TYPES: STAGES ONLY";
      }
      else if (n == "mod range") { Show(S_MOD); Step(MOD1_RANGE + m); }
      else if (n == "mod cycle") { Show(S_MOD); Step(MOD1_CYCLE + m); }
      else if (n == "mod mod 1 2") { mod_ ^= 1; Show(S_MOD); shown_ = NONE; }
      else if (n == "eq target") { voice_eq_ = !voice_eq_; Show(S_EQ); shown_ = NONE; }
      else if (n == "fx quality") { Show(S_FX); Step(FX_QUALITY); }
      return true;
    }
    for (const panel::Spot& b : panel::kCaps) {
      if (hypotf(x - b.x, y - b.y) > 5.2f) continue;
      const std::string n = b.name;
      if (n == "fx freeze") { Show(S_FX); Step(FX_FREEZE); }
      else if (n == "fx seed") { Show(S_FX); shown_ = FX_SEED; seed_down_ = true; seed_runs_ = false; seed_time_ = Clock(); Edit(FX_SEED, true); Set(FX_SEED, 1); }
      else if (n == "shift") { fine_ = !fine_; message_ = fine_ ? "FINE STEPS ON" : "FINE STEPS OFF"; }
      else if (n == "page") { if (patch_) { OpenMatrix(section_); return true; } else if (section_ == S_MATRIX) { Show(from_); } else if (section_ == S_SOUNDS) OpenPresets((page_ + 1) % 3); else page_ = (page_ + 1) % int(kPages[section_].size()); shown_ = NONE; }
      else if (n == "save") { if (Naming()) Save(); else OpenPresets(0); }
      else if (n == "voices") { Show(S_VOICES); shown_ = NONE; }
      else if (n.compare(0, 5, "step ") == 0) StepButton(atoi(n.c_str() + 5) - 1);
      else if (n == "steps") Mode(1);
      else if (n == "random") Mode(2);
      else if (n == "drums") Mode(3);
      else if (n == "branch") {
        branch_ = !branch_; shown_ = NONE;
        if (value_[SEQ_MODE] == 1) Show(SeqSection()); else if (branch_) message_ = "BRANCHES WORK ON STEPS";
      }
      else if (n == "part") { pick_ = !pick_; Show(S_PART); shown_ = NONE; if (pick_) message_ = "CHOOSE WITH 1 TO 8"; }
      else if (n == "midi") { Show(S_MIDI); shown_ = NONE; }
      else if (n == "play") {
        SetHost(SEQ_PLAY, 1);
        if (value_[SEQ_CLOCK] < .5f && !alone_) message_ = "FOLLOWS THE SONG";
      }
      else if (n == "stop") { SetHost(SEQ_PLAY, 0); rec_ = false; }
      else if (n == "rec") {
        rec_ = !rec_;
        if (rec_) { if (value_[SEQ_MODE] != 1) SetHost(HostIndex(value_.part, SEQ_MODE), 1); Show(S_STEPS); shown_ = NONE; step_ = 0; message_ = "PLAY NOTES INTO THE STEPS"; }
      }
      return true;
    }
    return false;
  }

  // Lit and shown: a second press switches the sequencer off.
  void Mode(int m) {
    const bool shown = section_ == S_STEPS || section_ == S_BRANCH || section_ == S_RANDOM || section_ == S_DRUMS;
    const bool off = int(value_[SEQ_MODE]) == m && shown;
    if (off || int(value_[SEQ_MODE]) != m) SetHost(HostIndex(value_.part, SEQ_MODE), off ? 0.0f : float(m));
    section_ = SeqSection(); patch_ = false; page_ = 0; shown_ = NONE;
    if (off) message_ = "SEQUENCER OFF";
  }
  void StepButton(int n) {
    if (pick_) { if (n < kNumParts) SelectPart(n); return; }
    if (value_[SEQ_MODE] == 0) {        // no sequencer: the buttons are the white keys of a keyboard
      static const int white[7] = { 0, 2, 4, 5, 7, 9, 11 };
      mouse_key_ = 1000 + n;
      Press(mouse_key_, 12 * (octave_ + n / 7) + white[n % 7]);
      return;
    }
    if (value_[SEQ_MODE] != 1) { message_ = "PRESS STEPS FIRST"; return; }
    step_ = n;
    Show(branch_ ? S_BRANCH : S_STEPS);
    if (branch_ ? false : page_ > 1) page_ = 0;
    shown_ = (branch_ ? STEP1_CHANCE : STEP1_NOTE) + n * kStepStride;
    if (!press_right_) press_ = n;
  }
  void DragStep(double y) {
    const int p = (branch_ ? STEP1_CHANCE : STEP1_NOTE) + press_ * kStepStride;
    if (step_drag_ == NONE) {
      if (fabs(y - press_y_) < 5) return;
      step_drag_ = p; step_start_ = value_[p];
      Edit(p, true);
      SetHost(HostIndex(value_.part, STEP1_ON + press_ * kStepStride), 1);
    }
    Set(p, step_start_ + float(press_y_ - y) * (branch_ ? 1 / 150.0f : 1 / 7.0f));
    shown_ = p;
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
  void uiIdle() override {          // about every 3 seconds: has a MIDI keyboard been plugged in or removed?
    if (alone_ && ++idle_ >= 100) { idle_ = 0; requestMIDI(); Session(); }
    if (hello_until_ > 0 && Clock() > hello_until_) { hello_until_ = 0; repaint(); }
    if (saved_until_ > 0 && Clock() > saved_until_) { saved_until_ = 0; repaint(); }
  }

  void Turn(int p, float norm) {
    norm = std::max(0.0f, std::min(1.0f, norm));
    if (p < NONE) Choose(p, int(norm * (Items(p) - 1) + .5f));
    else Set(p, kParams[p].min + norm * (Top(p) - kParams[p].min));
  }

  bool onMotion(const MotionEvent& ev) override {
    if (press_ >= 0) { DragStep(ev.pos.getY()); repaint(); return true; }
    if (drag_ == NONE && section_ == S_SOUNDS) return false;       // its messages stay
    if (drag_ != NONE) {
      const float full = drag_slider_ ? panel::kTravel * scale_ : 180;
      const bool fine = fine_ || (ev.mod & kModifierShift);
      drag_value_ += float(drag_y_ - ev.pos.getY()) / full * (fine ? .1f : 1.0f);
      drag_y_ = ev.pos.getY(); moved_ = true;
      drag_value_ = std::max(-.05f, std::min(1.05f, drag_value_));
      Turn(drag_, drag_value_);
      repaint();
      return true;
    }
    Section s; bool slider;
    const int p = Hit(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), &s, &slider);
    if (p >= 0 && p != shown_) { shown_ = p; message_ = NULL; repaint(); }
    return false;
  }

  bool onScroll(const ScrollEvent& ev) override {
    Hello();
    Section s = section_; bool slider;
    const int p = Hit(PanelX(ev.pos.getX()), PanelY(ev.pos.getY()), &s, &slider);
    if (p == NONE || ev.delta.getY() == 0) return false;
    Show(s); shown_ = p; message_ = NULL;
    const bool fine = fine_ || (ev.mod & kModifierShift);
    if (p < NONE) { saved_until_ = 0; Choose(p, At(p) + (ev.delta.getY() > 0 ? 1 : -1)); }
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
    float& operator[](int p) { return all[HostIndex(part, p)]; }
    float operator[](int p) const { return all[HostIndex(part, p)]; }
  } value_;
  NanoImage panel_;
  double hello_until_ = -1;      // the name on the display: 2.5 seconds from the first picture, or until something is touched
  bool voice_eq_ = false;      // the EQ knobs: the voices of the part, or the sum of all
  const Name* knob_[Count(panel::kKnobs)];
  const Name* slider_[Count(panel::kSliders)];
  const bool alone_;         // the program without a host
  float scale_ = 3.2f, left_ = 0, top_ = 0;
  struct Held { int key, note, channel; };
  std::vector<Held> held_;
  int octave_ = 5, mouse_key_ = NONE, idle_ = 0;
  char note_text_[24];
  Section section_ = S_OSC_A;
  int page_ = 0, env_ = 0, mod_ = 0, shown_ = NONE, sounding_ = 0;
  int step_ = 0, position_[kNumParts] = { 0 }, last_key_ = 0, press_ = NONE, step_drag_ = NONE;
  bool patch_ = false;       // SOURCE is on, in the section that is shown
  bool branch_ = false, pick_ = false, rec_ = false, press_right_ = false;
  double press_y_ = 0; float step_start_ = 0;
  // Presets: what the list shows, the name being written, what each part came from, and the way back.
  bool setups_ = false, confirm_ = false, typed_ = false, moved_ = false;
  std::vector<std::string> mine_;
  int item_ = -1, drag_item_ = -1, place_ = 0, now_ = 0;
  std::string name_, own_[kNumParts + 1], base_[kNumParts + 1];
  std::vector<Moment> past_;
  Moment loaded_, session_;
  double saved_until_ = 0, echo_time_ = 0; uint echo_key_ = 0;
  float display_x_[4];
  int row_ = 100; Section from_ = S_OSC_A;        // the matrix: the line that is chosen, and where PAGE goes back to
  Curve curve_; std::vector<float> curve_key_; const char* wave_ = "";
  bool seed_down_ = false, seed_runs_ = true; double seed_time_ = 0;      // like the button of Beads, see core/effects.cc
  bool fine_ = false, shift_key_ = false, drag_slider_ = false;
  const char* message_ = NULL;
  int drag_ = NONE, last_click_ = NONE;
  double drag_y_ = 0;
  float drag_value_ = 0;
  uint32_t last_time_ = 0;
  DISTRHO_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(XxlUi)
};

UI* createUI() { return new XxlUi(); }

END_NAMESPACE_DISTRHO
