/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* DR34MLESS's MPC skin, drawn with the VST3's own art (src/Art.cpp: the gunmetal powder coat lit by the desk lamp,
 * the machined slider caps in their slots, the dark keys; the panel's fonts, print and layer colours): each page laid
 * out as sections side by side, then cut up: its background (the coat, the plates, their names, the slots and their
 * scales, the maker's tag) and every control at every value (a slider's film strip; a switch's two looks; a choice of
 * up to four as a key each, longer ones a key that steps). manifest.json says what each picture is, where it goes and
 * which MPC parameter it shows, for make_skin.py. With --preview, a picture of each page as the MPC shows it, with the
 * function keys under it, instead.
 *
 *   LAYER I   VCO, VCF;  again: I VCA (VCA, INITIAL, AFTER)                         (function key 1)
 *   LAYER II  the same for layer II                                                (2)
 *   MASTER    PITCH, MASTER, PORTA / SUSTAIN;  again: TOUCH (response, keyboard, swell)   (3)
 *   SUB OSC   the sub oscillator, the wheels                                        (4)
 *   FX        RING MOD, CHORUS, TREMOLO;  again: SPACE                              (5)
 *   VOICES    voices, LOW SPLIT, INIT, tune;  again: MENU                           (6)
 *
 * A page is laid out at 2/3 of the MPC's 1280 x 628 and drawn at 1.5x.
 *
 *   dr34mless_skin_render <out folder> [--preview] [factory sound]                                            */
#include "../../src/PluginEditor.h"
#include "../../src/Art.h"
#include "../../dsp/presets.h"
#include "BinaryData.h"
#include <vector>

using juce::Colour;
using juce::Rectangle;
namespace {
constexpr int TW = 1280, TH = 628;
constexpr float S = 1.5f, W = TW / S, H = TH / S;
constexpr int P_INIT = -2;               /* the MPC plugin's own INIT */

int mpcIndex(int p)                      /* (mpc/plugin/src/Dr34mlessMpc.cpp) */
{
    if (p == P_INIT) return DD_NPARAM;
    return p == P_VOLUME ? 0 : p < P_VOLUME ? p + 1 : p;
}

const Colour C_PRINT(0xffe6e4de), C_COAT(0xff23272d);
const Colour C_AMBER(0xffffa94d), C_CYAN(0xff4fd2e4), C_IVORY(0xffe9e4d6), C_ROSE(0xfff2607a);
const Colour C_READ(0xffffb85c);         /* the display's amber */

enum Kind { SLIDER, TOGGLE, RADIO, CYCLE, PRESS };
struct Ctl { int p; Kind k; const char *label; int cap = -1; };   /* cap: dd_art::CapColour; -1: the layer's */
struct Sec { const char *title; Colour acc; std::vector<Ctl> c; };
struct Page { const char *name; int key, sub; std::vector<Sec> s; std::vector<std::vector<int>> q; };

using namespace dd_art;
const char *KEYS[6] = { "LAYER I", "LAYER II", "MASTER", "SUB OSC", "FX", "VOICES" };
const char *SUBS[6] = { "I VCA", "II VCA", "TOUCH", "", "SPACE", "MENU" };

Page layerPage(int l)
{
    auto L = [l](int p) { return LP(l, p); };
    Colour acc = l ? C_CYAN : C_AMBER;
    return { KEYS[l], l, 0, {
        { "VCO", acc, { { L(LP_PWM_SPEED), SLIDER, "SPEED", CAP_STEEL }, { L(LP_PWM), SLIDER, "PWM" }, { L(LP_PW), SLIDER, "PW" },
                        { L(LP_NOISE), SLIDER, "NOISE", CAP_STEEL }, { L(LP_SQUARE), TOGGLE, "SQUARE" }, { L(LP_SAW), TOGGLE, "SAW" } } },
        { "VCF", acc, { { L(LP_HPF), SLIDER, "HPF" }, { L(LP_RESH), SLIDER, "RES H", CAP_ROSE }, { L(LP_LPF), SLIDER, "LPF" },
                        { L(LP_RESL), SLIDER, "RES L", CAP_ROSE }, { L(LP_IL), SLIDER, "IL", CAP_DARK }, { L(LP_AL), SLIDER, "AL", CAP_DARK },
                        { L(LP_FA), SLIDER, "A", CAP_DARK }, { L(LP_FD), SLIDER, "D", CAP_DARK }, { L(LP_FR), SLIDER, "R" } } } },
      { { L(LP_PWM_SPEED), L(LP_PWM), L(LP_PW), L(LP_NOISE) }, { L(LP_HPF), L(LP_RESH), L(LP_LPF), L(LP_RESL) },
        { L(LP_IL), L(LP_AL), L(LP_FA), L(LP_FD) }, { L(LP_FR), -1, -1, -1 } } };
}
Page vcaPage(int l)
{
    auto L = [l](int p) { return LP(l, p); };
    Colour acc = l ? C_CYAN : C_AMBER;
    return { SUBS[l], l, 1, {
        { "VCA", acc, { { L(LP_VCF_LEVEL), SLIDER, "VCF LEVEL", CAP_STEEL }, { L(LP_SINE), SLIDER, "SINE", CAP_STEEL },
                        { L(LP_A), SLIDER, "A", CAP_STEEL }, { L(LP_D), SLIDER, "D", CAP_DARK }, { L(LP_S), SLIDER, "S", CAP_DARK },
                        { L(LP_R), SLIDER, "R" }, { L(LP_LEVEL), SLIDER, "LEVEL", CAP_STEEL } } },
        { "INITIAL", acc, { { L(LP_IBRIL), SLIDER, "BRILLIANCE" }, { L(LP_ILEVEL), SLIDER, "LEVEL", CAP_STEEL } } },
        { "AFTER", acc, { { L(LP_ABRIL), SLIDER, "BRILLIANCE" }, { L(LP_ALEVEL), SLIDER, "LEVEL", CAP_STEEL } } } },
      { { L(LP_VCF_LEVEL), L(LP_SINE), L(LP_LEVEL), -1 }, { L(LP_A), L(LP_D), L(LP_S), L(LP_R) },
        { L(LP_IBRIL), L(LP_ILEVEL), L(LP_ABRIL), L(LP_ALEVEL) } } };
}

std::vector<Page> pages()
{
    return {
        layerPage(0), vcaPage(0), layerPage(1), vcaPage(1),
        { "MASTER", 2, 0, {
            { "PITCH", C_IVORY, { { P_COARSE, SLIDER, "COARSE", CAP_IVORY }, { P_FINE, SLIDER, "FINE", CAP_IVORY },
                                  { P_DETUNE, SLIDER, "DETUNE II", CAP_IVORY }, { P_FEET1, SLIDER, "FEET I", CAP_AMBER },
                                  { P_FEET2, SLIDER, "FEET II", CAP_CYAN } } },
            { "MASTER", C_IVORY, { { P_MIX, SLIDER, "MIX I/II", CAP_IVORY }, { P_BRIL, SLIDER, "BRIL.", CAP_IVORY },
                                   { P_RESO, SLIDER, "RESO.", CAP_ROSE }, { P_VOLUME, SLIDER, "VOLUME", CAP_STEEL } } },
            { "PORTA / SUSTAIN", C_IVORY, { { P_PORTA, SLIDER, "PORTA", CAP_STEEL }, { P_SUSTAIN, SLIDER, "SUSTAIN", CAP_STEEL },
                                            { P_GLISS, RADIO, "PORTA MODE" }, { P_PLAYBACK, RADIO, "PLAYBACK" } } } },
          { { P_COARSE, P_FINE, P_DETUNE, -1 }, { P_MIX, P_BRIL, P_RESO, P_VOLUME }, { P_PORTA, P_SUSTAIN, -1, -1 } } },
        { "TOUCH", 2, 1, {
            { "TOUCH RESPONSE", C_ROSE, { { P_TR_PBEND, SLIDER, "INIT BEND", CAP_ROSE }, { P_TR_SPEED, SLIDER, "AFT SPEED", CAP_ROSE },
                                          { P_TR_VCO, SLIDER, "AFT VCO", CAP_ROSE }, { P_TR_VCF, SLIDER, "AFT VCF", CAP_ROSE } } },
            { "KEYBOARD CONTROL", C_IVORY, { { P_KB_BLO, SLIDER, "BRIL LOW", CAP_IVORY }, { P_KB_BHI, SLIDER, "BRIL HIGH", CAP_IVORY },
                                             { P_KB_LLO, SLIDER, "LEVEL LOW", CAP_STEEL }, { P_KB_LHI, SLIDER, "LEVEL HIGH", CAP_STEEL } } },
            { "PRESSURE", C_ROSE, { { P_SWELL_TIME, SLIDER, "SWELL TIME", CAP_STEEL }, { P_SWELL_DEPTH, SLIDER, "SWELL DEPTH", CAP_STEEL },
                                    { P_TOUCH, RADIO, "PRESSURE FROM" } } } },
          { { P_TR_PBEND, P_TR_SPEED, P_TR_VCO, P_TR_VCF }, { P_KB_BLO, P_KB_BHI, P_KB_LLO, P_KB_LHI }, { P_SWELL_TIME, P_SWELL_DEPTH, -1, -1 } } },
        { "SUB OSC", 3, 0, {
            { "SUB OSCILLATOR", C_IVORY, { { P_LFO_WAVE, SLIDER, "FUNCTION", CAP_IVORY }, { P_LFO_SPEED, SLIDER, "SPEED", CAP_IVORY },
                                           { P_LFO_VCO, SLIDER, "VCO", CAP_STEEL }, { P_LFO_VCF, SLIDER, "VCF", CAP_STEEL },
                                           { P_LFO_VCA, SLIDER, "VCA", CAP_STEEL }, { P_LFO_SYNC, CYCLE, "SYNC" } } },
            { "WHEELS", C_IVORY, { { P_MOD_DEST, CYCLE, "MOD WHEEL" }, { P_MOD_POL, RADIO, "POLARITY" }, { P_BEND, CYCLE, "BEND" },
                                   { P_RIB_RANGE, CYCLE, "RIBBON" } } } },
          { { P_LFO_SPEED, P_LFO_VCO, P_LFO_VCF, P_LFO_VCA }, { P_LFO_WAVE, -1, -1, -1 } } },
        { "FX", 4, 0, {
            { "RING MOD", C_ROSE, { { P_RING, SLIDER, "DEPTH", CAP_ROSE }, { P_RING_SPEED, SLIDER, "SPEED", CAP_STEEL },
                                    { P_RING_ATK, SLIDER, "ATTACK", CAP_DARK }, { P_RING_DEC, SLIDER, "DECAY", CAP_DARK } } },
            { "CHORUS", C_ROSE, { { P_CH_SPEED, SLIDER, "SPEED", CAP_STEEL }, { P_CH_DEPTH, SLIDER, "DEPTH", CAP_ROSE },
                                  { P_CHORUS, TOGGLE, "CHORUS" } } },
            { "TREMOLO", C_ROSE, { { P_TREM_SPEED, SLIDER, "SPEED", CAP_STEEL }, { P_TREM_DEPTH, SLIDER, "DEPTH", CAP_ROSE },
                                   { P_TREM, TOGGLE, "TREMOLO" } } } },
          { { P_RING, P_RING_SPEED, P_RING_ATK, P_RING_DEC }, { P_CH_SPEED, P_CH_DEPTH, P_TREM_SPEED, P_TREM_DEPTH } } },
        { "SPACE", 4, 1, {
            { "SPACE", C_ROSE, { { P_SP_PRE, SLIDER, "PRE-DELAY", CAP_STEEL }, { P_SP_SIZE, SLIDER, "SIZE", CAP_STEEL },
                                 { P_SP_DECAY, SLIDER, "DECAY", CAP_DARK }, { P_SP_DAMP, SLIDER, "DAMPING", CAP_DARK },
                                 { P_SP_MIX, SLIDER, "MIX", CAP_ROSE }, { P_SPACE, TOGGLE, "SPACE" } } } },
          { { P_SP_PRE, P_SP_SIZE, P_SP_DECAY, P_SP_DAMP }, { P_SP_MIX, -1, -1, -1 } } },
        { "VOICES", 5, 0, {
            { "VOICES", C_IVORY, { { P_DRIFT, SLIDER, "DRIFT", CAP_STEEL }, { P_VCM, SLIDER, "VCM", CAP_IVORY },
                                   { P_VMODE, RADIO, "MODE" }, { P_VOICES, CYCLE, "VOICES" } } },
            { "LOW SPLIT", C_IVORY, { { P_SPLIT_NOTE, SLIDER, "POINT", CAP_IVORY }, { P_SPLIT, RADIO, "OCTAVE" } } },
            { "TUNE", C_IVORY, { { P_TUNE, SLIDER, "MASTER", CAP_STEEL }, { P_INIT, PRESS, "INIT" } } } },
          { { P_DRIFT, P_VCM, P_SPLIT_NOTE, P_TUNE } } },
        { "MENU", 5, 1, {
            { "ENVELOPES", C_IVORY, { { P_ATK_MAX, CYCLE, "ATTACK MAX" }, { P_DR_MAX, CYCLE, "DEC/REL MAX" } } },
            { "FILTER / PWM", C_IVORY, { { P_HPF_MOD, RADIO, "HPF ENVELOPE" }, { P_PWM_MODE, RADIO, "PWM LFOS" } } },
            { "SUB OSC", C_IVORY, { { P_LFO_DEPTH, RADIO, "DEPTH" }, { P_LFO_MODE, RADIO, "MODE" } } },
            { "KEYBOARD", C_IVORY, { { P_PRESET_VOL, SLIDER, "PRESET VOL", CAP_STEEL }, { P_KB_WIDTH, CYCLE, "TRACKING" } } } },
          { { P_PRESET_VOL, -1, -1, -1 } } },
    };
}

float V[DD_NPARAM + 1];                  /* the values drawn (INIT at the end) */
float &val(int p) { return V[p == P_INIT ? DD_NPARAM : p]; }
const dd_param_t *info(int p) { return p < 0 ? nullptr : dd_param_info(p); }
int nchoices(int p) { auto *i = info(p); return i && i->kind == PK_CHOICE ? i->count : 0; }
bool topMin(int p) { auto *i = info(p); return i && i->top_min; }
float pmax(int p) { return p < 0 ? 1.0f : dd_param_max(p); }
juce::String vtext(int p) { return p < 0 ? juce::String() : ddValueText(p, V[p]); }
juce::uint32 seedOf(int p, int salt) { return (juce::uint32)(p * 2654435761u) ^ (juce::uint32)(salt * 40503u); }

/* ------------------------------------------------------------------------------- the geometry --- */
constexpr float TRACK_Y = 70.0f, TRACK = 248.0f, INSET = 8.0f;   /* a slider's slot */
constexpr float CAPK = 0.94f;            /* the caps a little smaller than the panel's: they sit closer here */
constexpr float COL = 56.0f, DETENT_W = 44.0f, BCOL = 100.0f, CELL_H = 48.0f;   /* a key: ~10 mm on a 7" screen */
constexpr float GROUP_GAP = 14.0f, GROUP_LABEL = 16.0f;
inline bool detentNames(int p) { int n = nchoices(p); return n > 0 && n <= 8; }

float capY(int p)                        /* the cap's centre for the value drawn */
{
    float f = V[p] / pmax(p);
    if (topMin(p)) f = 1.0f - f;
    return TRACK_Y + TRACK - INSET - (TRACK - 2.0f * INSET) * f;
}

struct Item {
    enum IK { ISLIDER, ITOGGLE, IRADIO, ICYCLE, IPRESS } k;
    int p, choice = 0;
    juce::String label;
    Rectangle<float> r;                  /* in the page's units (x 1.5 on the MPC) */
    Colour acc;
    int cap = CAP_STEEL;
    float cx = 0;                        /* a slider's slot centre */
};
struct Plate { Rectangle<float> r; juce::String title; Colour acc; };
struct Txt { Rectangle<float> r; juce::String s; };
struct Layout { std::vector<Item> items; std::vector<Plate> plates; std::vector<Txt> texts; float grow = 1; };

float secWidth(const Sec &s)
{
    float w = 0;
    bool buttons = false;
    for (auto &c : s.c) {
        if (c.k == SLIDER) w += COL + (detentNames(c.p) ? DETENT_W : 0.0f);
        else buttons = true;
    }
    return w + (buttons ? BCOL : 0.0f) + 16.0f;
}

Layout layout(const Page &pg)
{
    Layout L;
    float need = 0;
    for (auto &s : pg.s) need += secWidth(s);
    const float gap = 8.0f, avail = W - 16.0f - gap * (float)(pg.s.size() - 1);
    /* room to spare: the columns wider (up to 30 % more), the rest round the sections */
    float grow = juce::jlimit(0.85f, 1.3f, avail / need), spare = avail - need * grow;
    L.grow = grow;
    float x = 8.0f + spare * 0.5f;
    const float ptop = 8.0f, pbot = H - 24.0f;
    for (auto &s : pg.s) {
        float w = secWidth(s) * grow;
        L.plates.push_back({ { x, ptop, w, pbot - ptop }, s.title, s.acc });
        float cx = x + 8.0f * grow;
        std::vector<const Ctl *> bt;
        for (auto &c : s.c) {
            if (c.k != SLIDER) { bt.push_back(&c); continue; }
            float cw = COL * grow;
            Item it{ Item::ISLIDER, c.p };
            it.label = c.label; it.acc = s.acc;
            it.cap = c.cap >= 0 ? c.cap : (s.acc == C_CYAN ? CAP_CYAN : CAP_AMBER);
            it.cx = cx + cw * 0.5f;
            it.r = { it.cx - CAP_W * CAPK * 0.5f - 2.0f, TRACK_Y - CAP_FY * CAPK - 6.0f, CAP_W * CAPK + 4.0f,
                     TRACK + CAP_H * CAPK + 6.0f };
            L.items.push_back(it);
            cx += cw + (detentNames(c.p) ? DETENT_W * grow : 0.0f);
        }
        /* the keys: a column at the section's right, a cell each (a choice of up to four: a key each) */
        float bw = BCOL * grow - 8.0f, bx = x + w - 10.0f * grow - bw;
        if (bt.size() == s.c.size()) bx = x + (w - bw) * 0.5f;   /* (keys only: in the middle) */
        else bx = (cx + x + w - bw) * 0.5f;                       /* (else between the last slider and the edge) */
        /* the keys' block in the middle of the slots' height (keys only: of the plate's), an even pitch, a gap and a
         * small name over each choice's group; smaller only when it would not fit */
        int cells = 0;
        float extra = 0;
        for (size_t i = 0; i < bt.size(); i++) {
            auto *c = bt[i];
            cells += c->k == RADIO && nchoices(c->p) <= 4 ? nchoices(c->p) : 1;
            if (c->k == RADIO && juce::String(c->label).isNotEmpty()) extra += GROUP_LABEL;
            if (i) extra += GROUP_GAP;
        }
        const bool keysOnly = bt.size() == s.c.size();
        const float top = keysOnly ? ptop + 34.0f : TRACK_Y - 6.0f, bottom = keysOnly ? pbot - 14.0f : TRACK_Y + TRACK + 6.0f;
        float pitch = juce::jmin(CELL_H + 8.0f, (bottom - top - extra) / (float)juce::jmax(1, cells));
        float by = top + (bottom - top - (pitch * (float)cells + extra)) * 0.5f;
        bool firstGroup = true;
        for (auto *c : bt) {
            if (!firstGroup) by += GROUP_GAP;
            firstGroup = false;
            if (c->k == RADIO && nchoices(c->p) <= 4) {
                if (juce::String(c->label).isNotEmpty()) { L.texts.push_back({ { bx, by, bw, GROUP_LABEL - 3.0f }, c->label }); by += GROUP_LABEL; }
                for (int k = 0; k < nchoices(c->p); k++) {
                    Item it{ Item::IRADIO, c->p, k };
                    it.label = info(c->p)->choice[k]; it.acc = s.acc;
                    it.r = { bx, by, bw, pitch - 8.0f };
                    L.items.push_back(it);
                    by += pitch;
                }
                continue;
            }
            Item it{ c->k == TOGGLE ? Item::ITOGGLE : c->k == PRESS ? Item::IPRESS : Item::ICYCLE, c->p };
            it.label = c->label; it.acc = s.acc;
            it.r = { bx, by, bw, pitch - 8.0f };
            L.items.push_back(it);
            by += pitch;
        }
        x += w + gap;
    }
    return L;
}

/* --------------------------------------------------------------------------------- the looks --- */
juce::Font font(float h) { return dd_ui::Fonts::get().label(h); }

void print(juce::Graphics &g, const juce::String &s, Rectangle<float> r, float size, Colour c = C_PRINT,
           juce::Justification j = juce::Justification::centred)
{
    g.setFont(font(size));
    g.setColour(Colour(0x70000000)); g.drawFittedText(s, r.translated(0.5f, 0.7f).toNearestInt(), j, 1, 0.8f);
    g.setColour(c); g.drawFittedText(s, r.toNearestInt(), j, 1, 0.8f);
}

/* a key: dark rubber in a bezel (the panel's), its LED in the section's colour on the left */
void drawKey(juce::Graphics &g, Rectangle<float> r, bool on, const juce::String &label, const juce::String &value,
             Colour acc, juce::uint32 seed)
{
    auto b = r.reduced(2.0f);
    float rr = 5.0f;
    g.setColour(Colour(0x90000000)); g.fillRoundedRectangle(b.translated(0.0f, 2.0f).expanded(1.0f), rr + 1.0f);
    g.setColour(Colour(0xff08090a)); g.fillRoundedRectangle(b.expanded(1.5f), rr + 1.5f);
    auto k = on ? b.reduced(1.0f).translated(0.0f, 0.8f) : b;
    juce::ColourGradient body(Colour(on ? 0xff25282e : 0xff3a3e45), k.getCentreX(), k.getY(), Colour(0xff121417), k.getCentreX(), k.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(k, rr);
    juce::Random rn((juce::int64)seed);
    {
        float a = on ? 0.035f : 0.05f + 0.04f * rn.nextFloat();   /* (the dome: a soft sheen, no edge) */
        juce::ColourGradient sheen(Colour(0xffffffff).withAlpha(a), 0, k.getY(), Colour(0x00ffffff), 0, k.getY() + k.getHeight() * 0.55f, false);
        g.setGradientFill(sheen); g.fillRoundedRectangle(k.reduced(1.0f), rr);
    }
    g.setColour(Colour(0x30ffffff)); g.drawRoundedRectangle(k.reduced(0.5f), rr, 0.6f);
    {
        juce::Graphics::ScopedSaveState ss(g);   /* (the LED's glow stays on its key) */
        juce::Path clip; clip.addRoundedRectangle(k.reduced(1.0f), rr);
        g.reduceClipRegion(clip);
        led(g, { k.getX() + 13.0f, k.getCentreY() }, 3.4f, acc, on ? 1.0f : 0.0f);
    }
    auto t = k.withTrimmedLeft(22.0f).reduced(3.0f, 0.0f);
    if (value.isEmpty()) print(g, label, t, 15.0f, on ? C_PRINT : C_PRINT.withAlpha(0.78f));
    else {
        print(g, label, t.withHeight(t.getHeight() * 0.48f).translated(0, 2.0f), 11.5f, C_PRINT.withAlpha(0.72f));
        print(g, value, t.withTrimmedTop(t.getHeight() * 0.46f).translated(0, -1.0f), 15.5f, C_READ);
    }
}

void drawItem(juce::Graphics &g, const Item &it)
{
    switch (it.k) {
    case Item::ISLIDER: {
        float y = capY(it.p);
        auto img = cap((CapColour)it.cap, seedOf(it.p, 7), S * 2.0f, it.cx * 2.8f, y * 2.4f);
        g.drawImage(img, Rectangle<float>(it.cx - CAP_FX * CAPK, y - CAP_FY * CAPK, CAP_W * CAPK, CAP_H * CAPK),
                    juce::RectanglePlacement::stretchToFit);
        break;
    }
    case Item::ITOGGLE: drawKey(g, it.r, val(it.p) > 0.5f, it.label, {}, it.acc, seedOf(it.p, 3)); break;
    case Item::IPRESS: drawKey(g, it.r, val(it.p) > 0.5f, it.label, {}, Colour(0xffff6a3d), seedOf(it.p, 3)); break;
    case Item::IRADIO: drawKey(g, it.r, (int)std::lround(V[it.p]) == it.choice, it.label, {}, it.acc, seedOf(it.p, it.choice)); break;
    case Item::ICYCLE: drawKey(g, it.r, false, it.label, vtext(it.p), it.acc, seedOf(it.p, 5)); break;
    }
}

/* the page without its controls: the coat, the plates and their names, the slots and scales, the names, the tag */
void drawBackground(juce::Graphics &g, const Layout &L, const juce::Image &tag, int pageNo)
{
    Light lamp = LAMP;                   /* (the panel's lamp, brought to the page's size) */
    const float k = W / 2400.0f;
    lamp.lx *= k; lamp.ly *= k; lamp.lz *= k; lamp.vx *= k; lamp.vy *= k; lamp.vz *= k;
    std::vector<Rectangle<float>> wear = { { 60.0f + 90.0f * (float)pageNo, 290, 220, 90 } };
    std::vector<Print> prints = { { { 120.0f + 61.0f * (float)pageNo, 330 }, 6.0f, 0.4f, (juce::uint32)(31 + pageNo) },
                                  { { 640.0f - 37.0f * (float)pageNo, 120 }, 5.5f, -0.6f, (juce::uint32)(57 + pageNo) } };
    g.drawImage(paint((int)std::ceil(W), (int)std::ceil(H), S, C_COAT, 0x9a0u + (juce::uint32)pageNo * 17u, lamp, wear, prints, nullptr, 0.7f),
                Rectangle<float>(0, 0, std::ceil(W), std::ceil(H)), juce::RectanglePlacement::stretchToFit);
    for (auto &pl : L.plates) {
        auto r = pl.r;
        g.setColour(Colour(0x2e000000)); g.fillRoundedRectangle(r, 5.0f);
        juce::ColourGradient top(Colour(0x60000000), 0, r.getY(), Colour(0x00000000), 0, r.getY() + 7, false);
        g.setGradientFill(top); g.fillRoundedRectangle(r.withHeight(8.0f), 5.0f);
        g.setColour(Colour(0x1effffff)); g.drawLine(r.getX() + 5, r.getBottom() - 0.5f, r.getRight() - 5, r.getBottom() - 0.5f, 1.0f);
        g.setColour(Colour(0x80000000)); g.drawRoundedRectangle(r, 5.0f, 1.0f);
        auto hb = r.withHeight(24.0f).reduced(1.0f, 1.0f);
        g.setColour(Colour(0x40000000)); g.fillRoundedRectangle(hb, 4.0f);
        g.setColour(pl.acc.withAlpha(0.85f)); g.fillRect(hb.getX() + 8.0f, hb.getBottom() - 2.0f, hb.getWidth() - 16.0f, 1.2f);
        g.setFont(dd_ui::Fonts::get().heading(16.0f).withExtraKerningFactor(0.14f));
        g.setColour(Colour(0x70000000)); g.drawText(pl.title, hb.translated(0.6f, 0.8f), juce::Justification::centred);
        g.setColour(pl.acc); g.drawText(pl.title, hb, juce::Justification::centred);
    }
    for (auto &it : L.items) {
        if (it.k != Item::ISLIDER) continue;
        Rectangle<float> t(it.cx - 4.0f, TRACK_Y, 8.0f, TRACK);
        slot(g, t.expanded(1.0f, 5.0f));
        auto tr = t.reduced(0.0f, INSET);
        const dd_param_t *d = info(it.p);
        g.setColour(C_PRINT.withAlpha(0.7f));
        int n = nchoices(it.p);
        if (n > 0 && n <= 8) {
            for (int i = 0; i < n; i++) {
                float y = tr.getBottom() - tr.getHeight() * (float)i / (float)(n - 1);
                g.drawLine(tr.getX() - 13.0f, y, tr.getX() - 5.0f, y, 1.0f);
                int c = d->top_min ? n - 1 - i : i;
                print(g, d->choice[c], { tr.getRight() + 16.0f, y - 7.0f, DETENT_W + 4.0f, 14.0f }, 12.0f, C_PRINT.withAlpha(0.9f),
                      juce::Justification::centredLeft);
            }
        } else {
            for (int i = 0; i <= 10; i++) {
                float y = tr.getBottom() - tr.getHeight() * (float)i / 10.0f;
                bool major = i == 0 || i == 10 || i == 5;
                g.drawLine(tr.getX() - (major ? 15.0f : 11.0f), y, tr.getX() - 5.0f, y, major ? 1.1f : 0.8f);
            }
        }
        float ny = TRACK_Y + TRACK + CAP_H * CAPK - CAP_FY * CAPK + 2.0f;
        float cw = COL * L.grow - 2.0f;
        print(g, it.label, { it.cx - cw * 0.5f, ny, cw, 16.0f }, 13.0f);
    }
    for (auto &t : L.texts) print(g, t.s, t.r, 11.5f, C_PRINT.withAlpha(0.72f));
    /* the bottom strip: the name in the layers' colours left, the maker's tag right */
    g.setColour(C_AMBER); g.fillRect(14.0f, H - 17.0f, 3.0f, 12.0f);
    g.setColour(C_CYAN); g.fillRect(19.0f, H - 17.0f, 3.0f, 12.0f);
    g.setFont(dd_ui::Fonts::get().logo(15.0f));
    g.setColour(C_PRINT.withAlpha(0.85f)); g.drawText("DR34MLESS", Rectangle<float>(27, H - 20, 140, 17), juce::Justification::centredLeft);
    if (tag.isValid()) {
        float th = 11.0f, tw = th * (float)tag.getWidth() / (float)tag.getHeight();
        g.setOpacity(0.85f);
        g.drawImage(tag, Rectangle<float>(W - 14.0f - tw, H - 16.0f, tw, th), juce::RectanglePlacement::centred);
        g.setOpacity(1.0f);
    }
}

/* ---------------------------------------------------------------------------- cutting a page up --- */
Rectangle<int> toMpc(Rectangle<float> r)
{
    int x0 = juce::jlimit(0, TW, (int)std::lround(r.getX() * S)), y0 = juce::jlimit(0, TH, (int)std::lround(r.getY() * S));
    int x1 = juce::jlimit(0, TW, (int)std::lround(r.getRight() * S)), y1 = juce::jlimit(0, TH, (int)std::lround(r.getBottom() * S));
    return { x0, y0, x1 - x0, y1 - y0 };
}
juce::Image piece(const juce::Image &bg, const Item &it, Rectangle<int> R)
{
    juce::Image im(juce::Image::ARGB, R.getWidth(), R.getHeight(), true);
    juce::Graphics g(im);
    g.drawImageAt(bg.getClippedImage(R), 0, 0);
    g.reduceClipRegion(0, 0, R.getWidth(), R.getHeight());
    g.addTransform(juce::AffineTransform::scale(S).translated((float)-R.getX(), (float)-R.getY()));
    drawItem(g, it);
    return im;
}
bool writePng(const juce::Image &img, const juce::File &f)
{
    f.deleteFile();
    juce::FileOutputStream out(f);
    return out.openedOk() && juce::PNGImageFormat().writeImageToStream(img, out);
}
juce::var rectVar(Rectangle<int> r) { return juce::Array<juce::var>{ r.getX(), r.getY(), r.getWidth(), r.getHeight() }; }
int framesOf(int p, int h)               /* a film strip: a frame a value, at most 9800 pixels tall */
{
    int most = juce::jmax(2, juce::jmin(128, 9800 / juce::jmax(1, h)));
    int n = nchoices(p);
    return n > 0 ? juce::jmin(n, most) : most;
}

juce::var cutPage(const Page &pg, int pageNo, const juce::File &dir, const juce::Image &tag)
{
    Layout L = layout(pg);
    juce::String name = juce::String(pg.name).toLowerCase().replace(" ", "");
    juce::Image bg(juce::Image::ARGB, TW, TH, true);
    {
        juce::Graphics g(bg);
        g.addTransform(juce::AffineTransform::scale(S));
        drawBackground(g, L, tag, pageNo);
    }
    int n = 0;
    auto save = [&](const juce::Image &img, const juce::String &what) {
        juce::String f = name + "_" + juce::String(n++).paddedLeft('0', 3) + "_" + what + ".png";
        writePng(img, dir.getChildFile(f));
        return f;
    };
    juce::String bgName = name + "_panel.png";
    writePng(bg, dir.getChildFile(bgName));
    juce::Array<juce::var> list;
    std::vector<bool> radioDone(L.items.size(), false);
    for (size_t i = 0; i < L.items.size(); i++) {
        auto it = L.items[i];
        int p = it.p, mpc = mpcIndex(p);
        float keep = val(p);
        auto *o = new juce::DynamicObject();
        o->setProperty("mpc", mpc);
        juce::Array<juce::var> names;
        if (nchoices(p) > 0)
            for (int k = 0; k < nchoices(p); k++) names.add(juce::String(info(p)->choice[k]));
        else if (p == P_INIT || info(p)->kind == PK_SWITCH) names = { "OFF", "ON" };
        o->setProperty("names", names);
        auto R = toMpc(it.r);
        if (it.k == Item::ISLIDER) {
            int frames = framesOf(p, R.getHeight()), steps = nchoices(p) > 0 ? nchoices(p) : 128;
            juce::Image strip(juce::Image::ARGB, R.getWidth(), R.getHeight() * frames, true);
            {
                juce::Graphics g(strip);
                for (int f = 0; f < frames; f++) {
                    float t = (float)f / (float)(frames - 1);
                    V[p] = nchoices(p) > 0 ? (float)std::lround(t * (float)(nchoices(p) - 1)) : t;
                    g.drawImageAt(piece(bg, it, R), 0, f * R.getHeight());
                }
            }
            o->setProperty("kind", "knob");
            o->setProperty("fader", true);
            o->setProperty("bipolar", info(p)->kind == PK_BIPOLAR);
            o->setProperty("invert", topMin(p));
            o->setProperty("steps", steps);
            o->setProperty("frames", frames);
            o->setProperty("rect", rectVar(R));
            o->setProperty("strip", save(strip, "slider_p" + juce::String(mpc)));
        } else if (it.k == Item::IRADIO) {
            if (radioDone[i]) { delete o; continue; }
            o->setProperty("kind", "leds");
            o->setProperty("steps", nchoices(p));
            juce::Array<juce::var> rows;
            for (size_t j = i; j < L.items.size(); j++) {
                auto &jt = L.items[j];
                if (jt.k != Item::IRADIO || jt.p != p) continue;
                radioDone[j] = true;
                auto RJ = toMpc(jt.r);
                auto *ro = new juce::DynamicObject();
                ro->setProperty("rect", rectVar(RJ));
                V[p] = (float)jt.choice;
                ro->setProperty("on", save(piece(bg, jt, RJ), "radio_p" + juce::String(mpc) + "_" + juce::String(jt.choice) + "_on"));
                V[p] = (float)((jt.choice + 1) % nchoices(p));
                ro->setProperty("off", save(piece(bg, jt, RJ), "radio_p" + juce::String(mpc) + "_" + juce::String(jt.choice) + "_off"));
                rows.add(juce::var(ro));
            }
            o->setProperty("rows", rows);
        } else {
            int steps = it.k == Item::ICYCLE ? nchoices(p) : 2;
            o->setProperty("kind", "button");
            o->setProperty("steps", steps);
            o->setProperty("rect", rectVar(R));
            juce::Array<juce::var> rs;
            for (int v = 0; v < steps; v++) {
                val(p) = (float)v;
                auto *ro = new juce::DynamicObject();
                ro->setProperty("a", v);
                ro->setProperty("b", v);
                ro->setProperty("next", (v + 1) % steps);
                ro->setProperty("image", save(piece(bg, it, R), "button_p" + juce::String(mpc) + "_" + juce::String(v)));
                rs.add(juce::var(ro));
            }
            o->setProperty("ranges", rs);
        }
        val(p) = keep;
        list.add(juce::var(o));
    }
    auto *po = new juce::DynamicObject();
    po->setProperty("name", juce::String(pg.name));
    po->setProperty("key", pg.key);
    po->setProperty("sub", pg.sub);
    po->setProperty("background", bgName);
    po->setProperty("controls", list);
    juce::Array<juce::var> q;
    for (auto &grp : pg.q) {
        juce::Array<juce::var> gi;
        for (int p : grp) gi.add(p < 0 ? -1 : mpcIndex(p));
        q.add(gi);
    }
    po->setProperty("qlinks", q);
    std::printf("%-9s %d controls, %d pictures\n", pg.name, list.size(), n + 1);
    return juce::var(po);
}

/* the MPC's function keys under the screen (the MPC draws these itself: for the preview only) */
void drawKeys(juce::Graphics &g, const Page &pg, float y)
{
    g.setColour(Colour(0xff0b0b0c)); g.fillRect(0.0f, y, (float)TW, 72.0f);
    float kw = (float)TW / 6.0f;
    for (int k = 0; k < 6; k++) {
        Rectangle<float> r(kw * (float)k + 6, y + 10, kw - 12, 52);
        bool on = k == pg.key;
        g.setColour(on ? Colour(0xffff5b2e) : Colour(0xff26272b)); g.fillRoundedRectangle(r, 6.0f);
        juce::String t = on && pg.sub ? SUBS[k] : KEYS[k];
        g.setColour(on ? Colour(0xff1a0a05) : Colour(0xffc9cacc)); g.setFont(dd_ui::Fonts::get().heading(22.0f));
        g.drawText(t, r.withTrimmedBottom(14), juce::Justification::centred);
        if (juce::String(SUBS[k]).isNotEmpty()) {
            juce::String alt = juce::String::fromUTF8("2\xc3\x97: ") + (on && pg.sub ? KEYS[k] : SUBS[k]);
            g.setColour(on ? Colour(0xff4a1a0a) : Colour(0xff8c8e92)); g.setFont(font(15.0f));
            g.drawText(alt, r.withTrimmedTop(30), juce::Justification::centred);
        }
    }
}
} // namespace

int main(int argc, char **argv)
{
    if (argc < 2) {
        std::fprintf(stderr, "usage: dr34mless_skin_render <out folder> [--preview] [factory sound]\n");
        return 2;
    }
    juce::ScopedJuceInitialiser_GUI init;
    juce::SharedResourcePointer<dd_ui::UiResources> res;
    juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    dir.createDirectory();
    bool preview = argc > 2 && juce::String(argv[2]) == "--preview";
    int prog = argc > (preview ? 3 : 2) ? atoi(argv[preview ? 3 : 2]) : 0;
    dd_preset_values(prog, V);
    V[DD_NPARAM] = 0;
    auto tag = juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
    auto all = pages();
    if (preview) {
        int i = 0;
        for (auto &pg : all) {
            Layout L = layout(pg);
            juce::Image img(juce::Image::ARGB, TW, TH + 72, true);
            juce::Graphics g(img);
            {
                juce::Graphics::ScopedSaveState ss(g);
                g.addTransform(juce::AffineTransform::scale(S));
                drawBackground(g, L, tag, i);
                for (auto &it : L.items) drawItem(g, it);
            }
            drawKeys(g, pg, (float)TH);
            writePng(img, dir.getChildFile(juce::String(++i) + "-" + juce::String(pg.name).replace(" ", "_") + ".png"));
        }
        return 0;
    }
    juce::Array<juce::var> list;
    int i = 0;
    for (auto &pg : all) list.add(cutPage(pg, i++, dir, tag));
    auto *root = new juce::DynamicObject();
    root->setProperty("pages", list);
    /* Program (Track) mode: the MPC's own program knobs, Q-Link 1 bottom left */
    juce::Array<juce::var> prog16;
    for (int p : std::initializer_list<int>{ LP(0, LP_LPF), LP(0, LP_RESL), LP(1, LP_LPF), LP(1, LP_RESL),
                                             P_BRIL, P_RESO, P_MIX, P_LFO_SPEED,
                                             LP(0, LP_A), LP(0, LP_R), LP(1, LP_A), LP(1, LP_R),
                                             P_LFO_VCO, P_LFO_VCF, P_SP_MIX, P_VOLUME })
        prog16.add(mpcIndex(p));
    root->setProperty("program", prog16);
    dir.getChildFile("manifest.json").replaceWithText(juce::JSON::toString(juce::var(root)));
    return 0;
}
