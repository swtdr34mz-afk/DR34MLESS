/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The panel, DR34MLESS's own: one gunmetal chassis between black aluminium rails, every section a plate sunk into it -
 * the two layers' rows (VCO, VCF, VCA, TOUCH; layer I amber, layer II cyan), below them the program (its amber
 * display, the keys), the name, VOLUME, PHONES, POWER and the master row (PITCH, FEET, SUB OSCILLATOR, BALANCE, TOUCH
 * RESPONSE, KEYBOARD CONTROL, GLIDE & SUSTAIN), at the bottom the effects (RING MODULATOR, CHORUS, TREMOLO, SPACE,
 * PRESSURE, PERFORMANCE). The coat, the rails, the plates, the print and the slots are one picture (drawn again only
 * when the window grows); the caps, the switches, the knob's line and the display are drawn as they move. */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "Art.h"
#include <cmath>
#include <algorithm>
#include "../common/SwtdPicture.h"

using namespace dd_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
constexpr float PRINT = 1.6f;   /* the panel's print, well up from the original's: readable on a 1080p screen (the window at ~71 %) */
const Colour C_PRINT(0xffe6e4de), C_COAT(0xff23272d), C_EXP(0xff23272d);
/* the two layers' colours (the caps' inlays, their plates' tabs), the master's, the effects' */
const Colour C_AMBER(0xffffa94d), C_CYAN(0xff4fd2e4), C_IVORY(0xffe9e4d6), C_ROSE(0xfff2607a);
constexpr float CHEEK = 70.0f, MAIN_H = 1000.0f, EXP_Y = 1012.0f;
constexpr float ROW_LEN = 150.0f, EXP_LEN = 76.0f;
juce::Image *coatImg = nullptr, *expImg = nullptr, *woodImg[4] = { nullptr, nullptr, nullptr, nullptr };
float coatScale = 0;

juce::uint32 hashOf(const juce::String &s, int x, int y) { return (juce::uint32)(s.hashCode() ^ (x * 31 + y * 7919)) * 2654435761u; }

/* the OLED's font: 5 x 7 dots, ASCII 32 .. 126, a column a byte, the top dot the lowest bit */
const uint8_t F57[95][5] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x5F, 0x00, 0x00 }, { 0x00, 0x07, 0x00, 0x07, 0x00 }, { 0x14, 0x7F, 0x14, 0x7F, 0x14 },
    { 0x24, 0x2A, 0x7F, 0x2A, 0x12 }, { 0x23, 0x13, 0x08, 0x64, 0x62 }, { 0x36, 0x49, 0x56, 0x20, 0x50 }, { 0x00, 0x08, 0x07, 0x03, 0x00 },
    { 0x00, 0x1C, 0x22, 0x41, 0x00 }, { 0x00, 0x41, 0x22, 0x1C, 0x00 }, { 0x2A, 0x1C, 0x7F, 0x1C, 0x2A }, { 0x08, 0x08, 0x3E, 0x08, 0x08 },
    { 0x00, 0x80, 0x70, 0x30, 0x00 }, { 0x08, 0x08, 0x08, 0x08, 0x08 }, { 0x00, 0x00, 0x60, 0x60, 0x00 }, { 0x20, 0x10, 0x08, 0x04, 0x02 },
    { 0x3E, 0x51, 0x49, 0x45, 0x3E }, { 0x00, 0x42, 0x7F, 0x40, 0x00 }, { 0x72, 0x49, 0x49, 0x49, 0x46 }, { 0x21, 0x41, 0x49, 0x4D, 0x33 },
    { 0x18, 0x14, 0x12, 0x7F, 0x10 }, { 0x27, 0x45, 0x45, 0x45, 0x39 }, { 0x3C, 0x4A, 0x49, 0x49, 0x31 }, { 0x41, 0x21, 0x11, 0x09, 0x07 },
    { 0x36, 0x49, 0x49, 0x49, 0x36 }, { 0x46, 0x49, 0x49, 0x29, 0x1E }, { 0x00, 0x00, 0x14, 0x00, 0x00 }, { 0x00, 0x40, 0x34, 0x00, 0x00 },
    { 0x00, 0x08, 0x14, 0x22, 0x41 }, { 0x14, 0x14, 0x14, 0x14, 0x14 }, { 0x00, 0x41, 0x22, 0x14, 0x08 }, { 0x02, 0x01, 0x59, 0x09, 0x06 },
    { 0x3E, 0x41, 0x5D, 0x59, 0x4E }, { 0x7C, 0x12, 0x11, 0x12, 0x7C }, { 0x7F, 0x49, 0x49, 0x49, 0x36 }, { 0x3E, 0x41, 0x41, 0x41, 0x22 },
    { 0x7F, 0x41, 0x41, 0x41, 0x3E }, { 0x7F, 0x49, 0x49, 0x49, 0x41 }, { 0x7F, 0x09, 0x09, 0x09, 0x01 }, { 0x3E, 0x41, 0x41, 0x51, 0x73 },
    { 0x7F, 0x08, 0x08, 0x08, 0x7F }, { 0x00, 0x41, 0x7F, 0x41, 0x00 }, { 0x20, 0x40, 0x41, 0x3F, 0x01 }, { 0x7F, 0x08, 0x14, 0x22, 0x41 },
    { 0x7F, 0x40, 0x40, 0x40, 0x40 }, { 0x7F, 0x02, 0x1C, 0x02, 0x7F }, { 0x7F, 0x04, 0x08, 0x10, 0x7F }, { 0x3E, 0x41, 0x41, 0x41, 0x3E },
    { 0x7F, 0x09, 0x09, 0x09, 0x06 }, { 0x3E, 0x41, 0x51, 0x21, 0x5E }, { 0x7F, 0x09, 0x19, 0x29, 0x46 }, { 0x26, 0x49, 0x49, 0x49, 0x32 },
    { 0x03, 0x01, 0x7F, 0x01, 0x03 }, { 0x3F, 0x40, 0x40, 0x40, 0x3F }, { 0x1F, 0x20, 0x40, 0x20, 0x1F }, { 0x3F, 0x40, 0x38, 0x40, 0x3F },
    { 0x63, 0x14, 0x08, 0x14, 0x63 }, { 0x03, 0x04, 0x78, 0x04, 0x03 }, { 0x61, 0x59, 0x49, 0x4D, 0x43 }, { 0x00, 0x7F, 0x41, 0x41, 0x41 },
    { 0x02, 0x04, 0x08, 0x10, 0x20 }, { 0x00, 0x41, 0x41, 0x41, 0x7F }, { 0x04, 0x02, 0x01, 0x02, 0x04 }, { 0x40, 0x40, 0x40, 0x40, 0x40 },
    { 0x00, 0x03, 0x07, 0x08, 0x00 }, { 0x20, 0x54, 0x54, 0x78, 0x40 }, { 0x7F, 0x28, 0x44, 0x44, 0x38 }, { 0x38, 0x44, 0x44, 0x44, 0x28 },
    { 0x38, 0x44, 0x44, 0x28, 0x7F }, { 0x38, 0x54, 0x54, 0x54, 0x18 }, { 0x00, 0x08, 0x7E, 0x09, 0x02 }, { 0x18, 0xA4, 0xA4, 0x9C, 0x78 },
    { 0x7F, 0x08, 0x04, 0x04, 0x78 }, { 0x00, 0x44, 0x7D, 0x40, 0x00 }, { 0x20, 0x40, 0x40, 0x3D, 0x00 }, { 0x7F, 0x10, 0x28, 0x44, 0x00 },
    { 0x00, 0x41, 0x7F, 0x40, 0x00 }, { 0x7C, 0x04, 0x78, 0x04, 0x78 }, { 0x7C, 0x08, 0x04, 0x04, 0x78 }, { 0x38, 0x44, 0x44, 0x44, 0x38 },
    { 0xFC, 0x18, 0x24, 0x24, 0x18 }, { 0x18, 0x24, 0x24, 0x18, 0xFC }, { 0x7C, 0x08, 0x04, 0x04, 0x08 }, { 0x48, 0x54, 0x54, 0x54, 0x24 },
    { 0x04, 0x04, 0x3F, 0x44, 0x24 }, { 0x3C, 0x40, 0x40, 0x20, 0x7C }, { 0x1C, 0x20, 0x40, 0x20, 0x1C }, { 0x3C, 0x40, 0x30, 0x40, 0x3C },
    { 0x44, 0x28, 0x10, 0x28, 0x44 }, { 0x4C, 0x90, 0x90, 0x90, 0x7C }, { 0x44, 0x64, 0x54, 0x4C, 0x44 }, { 0x00, 0x08, 0x36, 0x41, 0x00 },
    { 0x00, 0x00, 0x77, 0x00, 0x00 }, { 0x00, 0x41, 0x36, 0x08, 0x00 }, { 0x02, 0x01, 0x02, 0x04, 0x02 },
};

/* a wave's little picture (the FUNCTION slider, the VCO's switches) */
void wavePath(juce::Graphics &g, const juce::String &w, juce::Rectangle<float> r, float th)
{
    juce::Path p;
    float x0 = r.getX(), x1 = r.getRight(), y0 = r.getY(), y1 = r.getBottom(), ym = r.getCentreY();
    if (w == "~sine") {
        for (int i = 0; i <= 24; i++) { float t = (float)i / 24.0f; float x = x0 + (x1 - x0) * t, y = ym - std::sin(t * 2 * PI) * (y1 - y0) * 0.5f; if (i == 0) p.startNewSubPath(x, y); else p.lineTo(x, y); }
    } else if (w == "~saw") { p.startNewSubPath(x0, y1); p.lineTo(x1, y0); p.lineTo(x1, y1); }
    else if (w == "~ramp") { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo(x1, y1); }
    else if (w == "~square") { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo((x0 + x1) * 0.5f, y0); p.lineTo((x0 + x1) * 0.5f, y1); p.lineTo(x1, y1); p.lineTo(x1, y0); }
    else if (w == "~pulse") { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo(x0 + (x1 - x0) * 0.4f, y0); p.lineTo(x0 + (x1 - x0) * 0.4f, y1); p.lineTo(x1, y1); }
    else if (w == "~sawup") { p.startNewSubPath(x0, y1); p.lineTo(x1, y0); }
    g.strokePath(p, juce::PathStrokeType(th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
} // namespace

void dd_ui::releasePanelImages()
{
    delete coatImg; coatImg = nullptr; delete expImg; expImg = nullptr;
    for (auto *&w : woodImg) { delete w; w = nullptr; }
    coatScale = 0;
}

/* --------------------------------------------------------------------------------- slider --- */
CsSlider::CsSlider(Shell &s, std::function<int()> t, juce::String l, int c, float trackLen)
    : Control(s, std::move(t), std::move(l)), colour(c), len(trackLen), variant(hashOf(label, 0, 0)) {}
juce::Rectangle<float> CsSlider::track() const { return { (float)getWidth() * 0.5f - 3.5f, TOP, 7.0f, len }; }
float CsSlider::panelPos() const { float f = norm(); return dd_param_info(index())->top_min ? 1.0f - f : f; }
/* (the cap's centre travels the slot but for its ends: it stops where its body meets them) */
float CsSlider::posOf(float f) const { return TOP + INSET + (len - 2 * INSET) * (1.0f - f); }
void CsSlider::paint(juce::Graphics &g)
{
    auto t = track();
    float y = posOf(panelPos());
    float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
    float sc = juce::jlimit(1.0f, 4.0f, std::ceil(phys * 2.0f) / 2.0f);
    auto img = bare ? dd_art::bareStem(variant + (juce::uint32)getX(), sc, (float)getX() + t.getCentreX(), (float)getY() + y)
                    : dd_art::cap((dd_art::CapColour)colour, variant + (juce::uint32)getX() * 13u + (juce::uint32)getY(), sc,
                                  (float)getX() + t.getCentreX(), (float)getY() + y);
    g.drawImage(img, juce::Rectangle<float>(t.getCentreX() - dd_art::CAP_FX, y - dd_art::CAP_FY, dd_art::CAP_W, dd_art::CAP_H),
                juce::RectanglePlacement::stretchToFit);
}
void CsSlider::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; if (valueEntry(e)) { menuClick = true; return; } startPos = panelPos(); begin(); }
void CsSlider::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float sens = len * (e.mods.isShiftDown() ? 5.0f : 1.0f);
    float f = juce::jlimit(0.0f, 1.0f, startPos - (float)e.getDistanceFromDragStartY() / sens);
    setNorm(dd_param_info(index())->top_min ? 1.0f - f : f);
}
void CsSlider::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void CsSlider::mouseDoubleClick(const juce::MouseEvent &e) { if (!e.mods.isPopupMenu()) resetToDefault(); }
void CsSlider::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    bool inv = dd_param_info(index())->top_min;
    float d = (w.isReversed ? -w.deltaY : w.deltaY) * (inv ? -1.0f : 1.0f);
    begin();
    if (dd_param_info(index())->kind == PK_CHOICE) { if (d != 0) setValue(value() + (d > 0 ? 1.0f : -1.0f)); }
    else setValue(value() + d * 0.04f);
    end();
}

/* ------------------------------------------------------------------------------ the switch --- */
void CsSwitch::paint(juce::Graphics &g)
{
    bool down = value() > 0.5f;
    if (downIsFirst) down = !down;
    dd_art::slide(g, getLocalBounds().toFloat().reduced(3.0f), down, hashOf(label, getX(), getY()));
}
void CsSwitch::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    begin(); setValue(value() > 0.5f ? 0.0f : 1.0f); end();
    repaint();
}

/* ---------------------------------------------------------------------------- the knob --- */
void VolumeKnob::paint(juce::Graphics &g)
{
    float R = diameter * 0.5f, cx = (float)getWidth() * 0.5f, cy = (float)getHeight() * 0.5f;
    float a = -0.75f * PI + 1.5f * PI * norm();
    float sx = std::sin(a), sy = -std::cos(a), r0 = R * 0.45f, r1 = R * 0.8f;
    g.setColour(Colour(0x90000000));
    g.drawLine(cx + sx * r0 - 0.5f, cy + sy * r0 + 0.8f, cx + sx * r1 - 0.5f, cy + sy * r1 + 0.8f, 4.0f);
    g.setColour(Colour(0xfff1efe8));
    g.drawLine(cx + sx * r0, cy + sy * r0, cx + sx * r1, cy + sy * r1, 3.0f);
}
void VolumeKnob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; if (valueEntry(e)) { menuClick = true; return; } startV = value(); begin(); }
void VolumeKnob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    setValue(startV - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 220.0f));
}
void VolumeKnob::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void VolumeKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { begin(); setValue(value() + w.deltaY * 0.05f); end(); }

void RoundButton::paint(juce::Graphics &g)
{
    /* a key: dark rubber in a bezel, its top a little domed; pressed, it sinks and darkens */
    auto b = getLocalBounds().toFloat().reduced(3.0f);
    float rr = std::min(b.getWidth(), b.getHeight()) * 0.28f;
    g.setColour(Colour(0x90000000)); g.fillRoundedRectangle(b.translated(0.0f, 2.0f).expanded(1.0f), rr + 1.0f);
    g.setColour(Colour(0xff08090a)); g.fillRoundedRectangle(b.expanded(1.5f), rr + 1.5f);
    auto k = down ? b.reduced(1.0f).translated(0.0f, 0.8f) : b;
    juce::ColourGradient body(Colour(down ? 0xff202328 : 0xff3a3e45), k.getCentreX(), k.getY(), Colour(0xff121417), k.getCentreX(), k.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(k, rr);
    juce::Random rn((juce::int64)label.hashCode());
    g.setColour(Colour(0xffffffff).withAlpha(down ? 0.04f : 0.07f + 0.05f * rn.nextFloat())); g.fillRoundedRectangle(k.withHeight(k.getHeight() * 0.4f).reduced(2.0f, 1.0f), rr * 0.8f);
    g.setColour(Colour(0x30ffffff)); g.drawRoundedRectangle(k.reduced(0.5f), rr, 0.6f);
}

/* ----------------------------------------------------------------------------- LOW SPLIT --- */
SplitBlock::SplitBlock(Shell &s, float octX, float ptX, float ledY, float btnY, float readY)
    : shell(s), ox(octX), px(ptX), ly(ledY), ry(readY)
{
    for (auto *b : { &oct, &point }) addAndMakeVisible(b);
    oct.setBounds((int)std::lround(ox - 22), (int)std::lround(btnY - 22), 44, 44);
    point.setBounds((int)std::lround(px - 22), (int)std::lround(btnY - 22), 44, 44);
    oct.onPress = [this] {
        int v = ((int)std::lround(shell.proc.value(P_SPLIT)) + 1) % 4;
        shell.proc.setValue(P_SPLIT, (float)v);
        if (v == SP_OFF) shell.proc.splitLearn.store(false);
        tick();
    };
    point.onPress = [this] {
        auto &p = shell.proc;
        if (p.splitLearn.load()) { p.splitLearn.store(false); tick(); return; }
        if ((int)std::lround(p.value(P_SPLIT)) == SP_OFF) p.setValue(P_SPLIT, (float)SP_OCT1);   /* (arming it turns it on) */
        p.splitLearn.store(true);
        tick();
    };
}

void SplitBlock::paint(juce::Graphics &g)
{
    int sp = (int)std::lround(shell.proc.value(P_SPLIT));
    for (int i = 0; i < 4; i++)
        dd_art::led(g, { ox + ((float)i - 1.5f) * LED_DX, ly }, 4.2f, juce::Colour(0xffff9a3a), i == sp ? 1.0f : 0.0f);
    /* the readout: a small amber window */
    juce::Rectangle<float> r(px - 34, ry - 13, 68, 26);
    g.setColour(juce::Colour(0xff050506)); g.fillRoundedRectangle(r.expanded(2.0f), 4.0f);
    g.setColour(juce::Colour(0xff160c04)); g.fillRoundedRectangle(r, 3.0f);
    bool learn = shell.proc.splitLearn.load(), blinkOn = (juce::Time::getMillisecondCounter() / 300) % 2 == 0;
    char t[32] = "";
    dd_value_text(P_SPLIT_NOTE, shell.proc.value(P_SPLIT_NOTE), t, sizeof t);
    juce::String s = learn ? (blinkOn ? juce::String("KEY?") : juce::String()) : juce::String(t);
    float a = sp == SP_OFF && !learn ? 0.35f : 1.0f;
    g.setFont(Fonts::get().label(17.0f));
    g.setColour(juce::Colour(0x50ff9a3a).withMultipliedAlpha(a)); g.drawText(s, r.translated(0.0f, 0.6f).expanded(1.0f), juce::Justification::centred);
    g.setColour(juce::Colour(0xffffb85c).withMultipliedAlpha(a)); g.drawText(s, r, juce::Justification::centred);
    dd_art::oledGlass(g, r);
}

void SplitBlock::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    if (w.deltaY == 0 || e.position.x < px - 50) return;
    float v = juce::jlimit(0.0f, dd_param_max(P_SPLIT_NOTE), shell.proc.value(P_SPLIT_NOTE) + ((float) swtd::wheelSteps(this, w)));
    shell.proc.setValue(P_SPLIT_NOTE, v);
    tick();
}

void SplitBlock::tick()
{
    int sp = (int)std::lround(shell.proc.value(P_SPLIT)), nt = (int)std::lround(shell.proc.value(P_SPLIT_NOTE));
    int bl = shell.proc.splitLearn.load() ? (int)((juce::Time::getMillisecondCounter() / 300) % 2) : -1;
    if (sp != shownSplit || nt != shownNote || bl != shownBlink) { shownSplit = sp; shownNote = nt; shownBlink = bl; repaint(); }
}

/* ---------------------------------------------------------------------------------- OLED --- */
void Oled::clear() { memset(fb, 0, sizeof fb); }
void Oled::fill(int x, int y, int w, int h, uint8_t v)
{
    for (int j = std::max(0, y); j < std::min(DH, y + h); j++)
        for (int i = std::max(0, x); i < std::min(DW, x + w); i++) fb[j][i] = v;
}
void Oled::frame(int x, int y, int w, int h) { fill(x, y, w, 1); fill(x, y + h - 1, w, 1); fill(x, y, 1, h); fill(x + w - 1, y, 1, h); }
void Oled::text(int x, int y, const juce::String &s, int scale, bool inverse)
{
    for (int k = 0; k < s.length(); k++) {
        juce::juce_wchar ch = s[k];
        if (ch < 32 || ch > 126) ch = '?';
        const uint8_t *col = F57[ch - 32];
        for (int cx = 0; cx < 6; cx++)
            for (int cy = 0; cy < 8; cy++) {
                bool on = cx < 5 && (col[cx] >> cy) & 1;
                if (inverse) on = !on;
                if (!on && !inverse) continue;
                for (int sy = 0; sy < scale; sy++)
                    for (int sx = 0; sx < scale; sx++) {
                        int px = x + (k * 6 + cx) * scale + sx, py = y + cy * scale + sy;
                        if (px >= 0 && px < DW && py >= 0 && py < DH) fb[py][px] = on ? 1 : 0;
                    }
            }
    }
}

void Oled::compose()
{
    clear();
    auto &P = shell.proc;
    juce::uint32 now = juce::Time::getMillisecondCounter();
    int prog = P.currentPatch();
    if (shell.message.isNotEmpty() && now - shell.messageAt < 1800) {
        text(2, 4, "MESSAGE");
        fill(0, 13, DW, 1);
        auto m = shell.message.toUpperCase();
        text(2, 22, m.substring(0, 21));
        if (m.length() > 21) text(2, 32, m.substring(21, 42));
        return;
    }
    bool spy = shell.lastTouched >= 0 && now - shell.touchedAt < 1600 && shell.view() == 0;
    if (spy) {
        int i = shell.lastTouched;
        juce::String nm = juce::String(dd_param_info(i)->name).toUpperCase();
        fill(0, 0, DW, 10); text(2, 1, nm.substring(0, 21), 1, true);
        juce::String val = ddValueText(i, P.value(i)).toUpperCase();
        text(2, 18, val.substring(0, 10), 2);
        auto kind = dd_param_info(i)->kind;
        float m = dd_param_max(i), f = m > 0 ? P.value(i) / m : 0;
        if (kind == PK_SLIDER || kind == PK_BIPOLAR) {
            frame(2, 44, DW - 4, 9);
            fill(4, 46, (int)std::lround(juce::jlimit(0.0f, 1.0f, f) * (float)(DW - 8)), 5);
            if (kind == PK_BIPOLAR) fill(DW / 2, 42, 1, 13);
        } else if (kind == PK_CHOICE) {
            int n = dd_param_info(i)->count, k = (int)std::lround(P.value(i));
            float w = (float)(DW - 4) / (float)n;
            for (int q = 0; q < n; q++) {
                int x0 = 2 + (int)(w * (float)q), x1 = 2 + (int)(w * (float)(q + 1)) - 2;
                if (q == k) fill(x0, 44, x1 - x0, 9); else frame(x0, 47, x1 - x0, 3);
            }
        }
        return;
    }
    /* the patch: its bank and number, the voices playing, its name */
    juce::String bank = prog < DD_NPRESETS ? "FCTRY" : "USER";
    int num = prog < DD_NPRESETS ? prog : prog - DD_NPRESETS + 1;
    text(2, 1, bank);
    text(38, 1, juce::String(num).paddedLeft('0', 3));
    for (int v = 0; v < DD_NVOICE; v++) {
        int x = 74 + v * 6;
        if (P.voiceMeter[v].load() > 0.002f) fill(x, 2, 5, 6); else frame(x, 2, 5, 6);
    }
    fill(0, 11, DW, 1);
    juce::String name = P.currentName().toUpperCase();
    if (name.length() <= 10) text(64 - name.length() * 6, 17, name, 2);
    else { text(64 - juce::jmin(21, name.length()) * 3, 21, name.substring(0, 21)); }
    juce::String cat = prog < DD_NPRESETS ? juce::String(DD_PRESETS[prog].category) : "USER";
    text(64 - cat.length() * 3, 37, cat);
    fill(0, 52, DW, 1);
    /* what the four buttons under it do now */
    text(3, 56, "NEXT"); text(35, 56, "PREV"); text(67, 56, "LIST"); text(99, 56, "MENU");
}

bool Oled::refresh()
{
    compose();
    if (memcmp(fb, shown, sizeof fb) == 0) return false;
    memcpy(shown, fb, sizeof fb);
    return true;
}

void Oled::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(Colour(0xff030406)); g.fillRect(r);
    float dw = r.getWidth() / (float)DW, dh = r.getHeight() / (float)DH;
    /* the dots: amber, as a vacuum-fluorescent display glows, a soft bloom round the lit ones */
    for (int y = 0; y < DH; y++)
        for (int x = 0; x < DW; x++)
            if (shown[y][x]) {
                g.setColour(Colour(0x38ff9a3a));
                g.fillRect(r.getX() + (float)x * dw - dw * 0.35f, r.getY() + (float)y * dh - dh * 0.35f, dw * 1.7f, dh * 1.7f);
            }
    for (int y = 0; y < DH; y++)
        for (int x = 0; x < DW; x++)
            if (shown[y][x]) {
                g.setColour(Colour(0xffffb85c));
                g.fillRect(r.getX() + (float)x * dw + dw * 0.08f, r.getY() + (float)y * dh + dh * 0.08f, dw * 0.84f, dh * 0.84f);
            }
    dd_art::oledGlass(g, r);
    dd_art::glassScratch(g, { r.getX() + r.getWidth() * 0.12f, r.getBottom() - 4 }, { r.getX() + r.getWidth() * 0.58f, r.getY() + 6 }, 0.5f, 0x6A55u);
    dd_art::glassScratch(g, { r.getX() + r.getWidth() * 0.13f, r.getBottom() - 4.5f }, { r.getX() + r.getWidth() * 0.585f, r.getY() + 6.5f }, 0.5f, 0x6A57u);
    dd_art::glassScratch(g, { r.getX() + r.getWidth() * 0.66f, r.getY() + r.getHeight() * 0.62f }, { r.getX() + r.getWidth() * 0.83f, r.getY() + r.getHeight() * 0.48f }, -0.3f, 0x6A56u);
}

void Oled::mouseDown(const juce::MouseEvent &) { shell.choosePatch(this); }
void Oled::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    if (w.deltaY != 0) shell.stepPatch((-swtd::wheelSteps(this, w)));
}

/* ---------------------------------------------------------------------------------- panel --- */
PanelView::PanelView(Shell &s) : oled(s), shell(s)
{
    setSize(Shell::W, Shell::H);
    build();
    /* PHONE: the phone remote's QR code, in the expander beside STUDIO VIEW (in the studio: MENU > PHONE REMOTE) */
    phone = shell.proc.remote.makeButton(juce::Colour(0xffdedfe0), juce::Colour(0xff1c1d20));
    phone->setBounds(phoneArea().toNearestInt());
    addAndMakeVisible(*phone);
    tag = swtd::soft(juce::ImageCache::getFromMemory(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize));
}
PanelView::~PanelView()
{
    abortUpgrade.store(true);
    if (upgrader.joinable()) upgrader.join();
}

CsSlider *PanelView::slider(std::function<int()> t, const juce::String &label, float x, float y, int colour, float len,
                            const juce::String &top, const juce::String &bottom)
{
    auto *s = new CsSlider(shell, std::move(t), label, colour, len);
    owned.emplace_back(s); addAndMakeVisible(s); sliders.push_back(s); controls.push_back(s);
    s->setBounds((int)std::lround(x - 30), (int)std::lround(y - CsSlider::TOP), 60, (int)(CsSlider::TOP + len + 34));
    const dd_param_t *d = dd_param_info(s->index());
    juce::String tp = top.isNotEmpty() ? top : juce::String(d->top ? d->top : "");
    juce::String bt = bottom.isNotEmpty() ? bottom : juce::String(d->bottom ? d->bottom : "");
    float sz = len < 120 ? 14.0f : 15.0f;
    text(x, y - 52.0f, tp, sz);
    /* (the small print under a fader and its name below it: a clear line's space between the two, not stacked) */
    text(x, y + len + 14.0f, bt, len < 120 ? sz - 2.0f : sz);
    text(x, y + len + (len < 120 ? 34.0f : 39.0f), label, sz + 1.5f);
    return s;
}

CsSwitch *PanelView::sw(std::function<int()> t, float x, float y, const juce::String &label)
{
    auto *s = new CsSwitch(shell, std::move(t), label);
    owned.emplace_back(s); addAndMakeVisible(s); switches.push_back(s); controls.push_back(s);
    s->setBounds((int)std::lround(x - 15), (int)std::lround(y - 26), 30, 52);
    return s;
}

void PanelView::build()
{
    auto G = [](int p) { return [p] { return p; }; };
    auto L = [](int l, int p) { return [l, p] { return LP(l, p); }; };
    using namespace dd_art;

    /* ====================================================== the two layers ============ */
    const float colW = 78.0f, gapW = 34.0f;
    float secX[5];
    for (int l = 0; l < 2; l++) {
        float y0 = 22.0f + (float)l * 296.0f;
        float trackY = y0 + 76.0f;
        float x = 150.0f;
        auto col = [&](float w = -1.0f) { if (w < 0) w = colW; float c = x + w * 0.5f; x += w; return c; };
        const dd_art::CapColour ACC = l ? CAP_CYAN : CAP_AMBER;
        texts.push_back({ { 104, y0 + 148 }, juce::String("@") + (l ? "II" : "I"), 34.0f, 1, 0 });
        /* VCO */
        secX[0] = x;
        slider(L(l, LP_PWM_SPEED), "SPEED", col(), trackY, CAP_STEEL, ROW_LEN);
        slider(L(l, LP_PWM), "PWM", col(), trackY, ACC, ROW_LEN);
        slider(L(l, LP_PW), "PW", col(), trackY, ACC, ROW_LEN);
        {
            float c = col(66.0f);
            sw(L(l, LP_SQUARE), c, trackY + 82, "SQUARE")->downIsFirst = true;   /* (ON is printed above: on = lever up, as the effects) */
            text(c, trackY + 16, "ON", 12.5f);
            texts.push_back({ { c, trackY + 140 }, "~pulse", 14.0f, 1, 0 });
        }
        {
            float c = col(66.0f);
            sw(L(l, LP_SAW), c, trackY + 82, "SAW")->downIsFirst = true;   /* (ON is printed above: on = lever up, as the effects) */
            text(c, trackY + 16, "ON", 12.5f);
            texts.push_back({ { c, trackY + 140 }, "~sawup", 14.0f, 1, 0 });
        }
        slider(L(l, LP_NOISE), "NOISE", col(), trackY, CAP_STEEL, ROW_LEN);
        x += gapW; secX[1] = x;
        /* VCF */
        slider(L(l, LP_HPF), "HPF", col(), trackY, ACC, ROW_LEN);
        slider(L(l, LP_RESH), "RESH", col(), trackY, CAP_ROSE, ROW_LEN);
        slider(L(l, LP_LPF), "LPF", col(), trackY, ACC, ROW_LEN);
        slider(L(l, LP_RESL), "RESL", col(), trackY, CAP_ROSE, ROW_LEN);
        slider(L(l, LP_IL), "IL", col(), trackY, CAP_DARK, ROW_LEN);
        slider(L(l, LP_AL), "AL", col(), trackY, CAP_DARK, ROW_LEN);
        slider(L(l, LP_FA), "A", col(), trackY, CAP_DARK, ROW_LEN);
        auto *fd = slider(L(l, LP_FD), "D", col(), trackY, CAP_DARK, ROW_LEN);
        if (l == 1) fd->bare = true;                    /* (lost on some stage) */
        slider(L(l, LP_FR), "R", col(), trackY, ACC, ROW_LEN);
        x += gapW; secX[2] = x;
        /* VCA */
        slider(L(l, LP_VCF_LEVEL), "VCF LEVEL", col(), trackY, CAP_STEEL, ROW_LEN);
        slider(L(l, LP_SINE), "~sine", col(), trackY, CAP_STEEL, ROW_LEN);
        slider(L(l, LP_A), "A", col(), trackY, CAP_STEEL, ROW_LEN);
        slider(L(l, LP_D), "D", col(), trackY, CAP_DARK, ROW_LEN);
        slider(L(l, LP_S), "S", col(), trackY, CAP_DARK, ROW_LEN);
        slider(L(l, LP_R), "R", col(), trackY, ACC, ROW_LEN);
        slider(L(l, LP_LEVEL), "LEVEL", col(), trackY, CAP_STEEL, ROW_LEN);
        x += gapW; secX[3] = x;
        /* TOUCH RESPONSE: INITIAL, AFTER */
        float ti = x;
        slider(L(l, LP_IBRIL), "BRILLIANCE", col(), trackY, ACC, ROW_LEN, " ");
        slider(L(l, LP_ILEVEL), "LEVEL", col(), trackY, CAP_STEEL, ROW_LEN, " ");
        float ta = x;
        slider(L(l, LP_ABRIL), "BRILLIANCE", col(), trackY, ACC, ROW_LEN, " ");
        slider(L(l, LP_ALEVEL), "LEVEL", col(), trackY, CAP_STEEL, ROW_LEN, " ");
        secX[4] = x;
        brackets.push_back({ ti + 10, ti + 2 * colW - 10, y0 + 26, "INITIAL", false });
        brackets.push_back({ ta + 10, ta + 2 * colW - 10, y0 + 26, "AFTER", false });
    }
    /* the sections: a plate each, both rows; its name on a tab down its left edge, in its layer's colour */
    const char *secN[4] = { "VCO", "VCF", "VCA", "TOUCH" };
    for (int l = 0; l < 2; l++)
        for (int k = 0; k < 4; k++) {
            float y0 = 22.0f + (float)l * 296.0f;
            float x0 = k == 0 ? 132.0f : secX[k] - gapW * 0.5f + 3.0f, x1 = k < 3 ? secX[k + 1] - gapW * 0.5f - 3.0f : secX[4] + 14.0f;
            juce::Rectangle<float> r(x0, y0 + 6, x1 - x0, 278);
            plates.push_back({ r, l ? C_CYAN : C_AMBER, secN[k], true, { x0, y0 + 6, 16, 278 } });
            if (l == 0) {   /* (the section zoom: a section's tab zooms both rows of it) */
                topSections.push_back({ { x0 - 4, 24, x1 - x0 + 8, 588 }, { x0, y0 + 6, 16, 278 } });
            }
        }
    /* ====================================================== the master row ============ */
    {
        float y0 = 636.0f, trackY = y0 + 104.0f;
        float x = 498.0f;     /* (the program, the name and VOLUME on the left) */
        const float cw = 60.0f, gw = 22.0f;
        auto col = [&](float w = -1.0f) { if (w < 0) w = cw; float c = x + w * 0.5f; x += w; return c; };
        auto group = [&](float a, float b, const juce::String &s) { brackets.push_back({ a + 6, b - 6, y0 + 24, s, false }); };
        float a = x;
        slider(G(P_COARSE), "COARSE", col(), trackY, CAP_DARK, ROW_LEN, "-", "+");
        slider(G(P_FINE), "FINE", col(), trackY, CAP_DARK, ROW_LEN, "-", "+");
        x += 6;
        slider(G(P_DETUNE), "DETUNE II", col(70), trackY, CAP_STEEL, ROW_LEN, "-", "+");
        group(a, x, "PITCH");
        x += gw; a = x;
        auto *f1 = slider(G(P_FEET1), "I", col(74), trackY, CAP_STEEL, ROW_LEN, " ", " ");
        auto *f2 = slider(G(P_FEET2), "II", col(74), trackY, CAP_STEEL, ROW_LEN, " ", " ");
        group(a, x, "FEET");
        detents.push_back({ f1, { "16'", "8'", "5 1/3'", "4'", "2 2/3'", "2'" } });
        detents.push_back({ f2, {} });
        x += gw; a = x;
        auto *fn = slider(G(P_LFO_WAVE), "FUNCTION", col(84), trackY, CAP_DARK, ROW_LEN, " ", " ");
        detents.push_back({ fn, { "~sine", "~saw", "~ramp", "~square", "RND", "EXT" } });
        slider(G(P_LFO_SPEED), "SPEED", col(), trackY, CAP_STEEL, ROW_LEN);
        slider(G(P_LFO_VCO), "VCO", col(), trackY, CAP_STEEL, ROW_LEN);
        slider(G(P_LFO_VCF), "VCF", col(), trackY, CAP_IVORY, ROW_LEN);
        slider(G(P_LFO_VCA), "VCA", col(), trackY, CAP_STEEL, ROW_LEN);
        group(a, x, "SUB OSCILLATOR");
        x += gw; a = x;
        slider(G(P_MIX), "MIX", col(), trackY, CAP_DARK, ROW_LEN);
        slider(G(P_BRIL), "BRIL.", col(), trackY, CAP_IVORY, ROW_LEN, "-", "+");
        slider(G(P_RESO), "RESO.", col(), trackY, CAP_ROSE, ROW_LEN);
        group(a, x, "BALANCE");
        x += gw; a = x;
        float tpb = x;
        slider(G(P_TR_PBEND), "P.BEND", col(), trackY, CAP_STEEL, ROW_LEN);
        float tso = x;
        slider(G(P_TR_SPEED), "SPEED", col(), trackY, CAP_STEEL, ROW_LEN);
        slider(G(P_TR_VCO), "VCO", col(), trackY, CAP_IVORY, ROW_LEN);
        slider(G(P_TR_VCF), "VCF", col(), trackY, CAP_IVORY, ROW_LEN);
        group(a, x, "TOUCH RESPONSE");
        brackets.push_back({ tpb + 6, tpb + cw - 6, y0 + 330, "INITIAL", true });
        brackets.push_back({ tso + 6, x - 6, y0 + 330, "SUB OSC AFTER", true });
        x += gw; a = x;
        float kb = x;
        slider(G(P_KB_BLO), "LOW", col(), trackY, CAP_IVORY, ROW_LEN);
        slider(G(P_KB_BHI), "HIGH", col(), trackY, CAP_IVORY, ROW_LEN);
        float kl = x;
        slider(G(P_KB_LLO), "LOW", col(), trackY, CAP_STEEL, ROW_LEN);
        auto *kh = slider(G(P_KB_LHI), "HIGH", col(), trackY, CAP_STEEL, ROW_LEN);
        kh->bare = true;
        group(a, x, "KEYBOARD CONTROL");
        texts.push_back({ { kb + cw, y0 + 52 }, "BRILLIANCE", 12.5f, 1, 0 });
        texts.push_back({ { kl + cw, y0 + 52 }, "LEVEL", 12.5f, 1, 0 });
        x += gw; a = x;
        float pc = col(70);
        slider(G(P_PORTA), "PORT/GLISS", pc, trackY, CAP_STEEL, ROW_LEN);
        {
            auto *s = sw(G(P_GLISS), x + 20, trackY + ROW_LEN - 20, "P/G");
            (void)s;
            text(x + 20, trackY + ROW_LEN - 60, "P", 13.0f); text(x + 20, trackY + ROW_LEN + 20, "G", 13.0f);
            x += 44;
        }
        x += 10;
        float sc = col(70);
        slider(G(P_SUSTAIN), "SUSTAIN", sc, trackY, CAP_AMBER, ROW_LEN);
        {
            sw(G(P_PLAYBACK), x + 20, trackY + ROW_LEN - 20, "I/II");
            text(x + 20, trackY + ROW_LEN - 60, "I", 13.0f); text(x + 20, trackY + ROW_LEN + 20, "II", 13.0f);
            x += 44;
        }
        group(a, x, "GLIDE & SUSTAIN");
    }

    /* ======================================= the program, the name, VOLUME (on the left) ===== */
    text(232, 742, "PROGRAM", 14.0f);
    addAndMakeVisible(oled);
    oled.setBounds(120, 758, 224, 112);
    {
        const char *names[6] = { "WRITE", "INIT", "NEXT", "PREV", "LIST", "MENU" };
        for (int k = 0; k < 6; k++) {
            auto *b = new RoundButton(names[k]);
            owned.emplace_back(b); addAndMakeVisible(b);
            float cx = 135.0f + (float)k * 39.0f;
            b->setBounds((int)cx - 16, 922, 32, 26);
            text(cx, 908, names[k], 10.5f);
            switch (k) {
            case 0: b->onPress = [this] { shell.startWrite(&oled); }; break;
            case 1: b->onPress = [this] { shell.proc.loadPatch(DD_PRESET_INIT); shell.say("INIT"); }; break;
            case 2: b->onPress = [this] { shell.stepPatch(1); }; break;
            case 3: b->onPress = [this] { shell.stepPatch(-1); }; break;
            case 4: b->onPress = [this] { shell.choosePatch(&oled); }; break;
            case 5: b->onPress = [this] { shell.settingsMenu(&oled); }; break;
            }
        }
    }
    {
        auto *k = new VolumeKnob(shell, G(P_VOLUME), 76.0f);
        owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
        k->setBounds(412 - 52, 800 - 52, 104, 104);
        text(412, 742, "VOLUME", 14.0f);
    }
    text(386, 902, "PHONES", 12.0f);
    text(446, 902, "POWER", 12.0f);
    {   /* the POWER switch (drawn on the face; this is where it is pressed) */
        struct PowerSwitch : juce::Component {
            std::function<void()> onPress;
            void mouseDown(const juce::MouseEvent &) override { if (onPress) onPress(); }
        };
        auto *pw = new PowerSwitch();
        owned.emplace_back(pw); addAndMakeVisible(pw);
        pw->setMouseCursor(juce::MouseCursor::PointingHandCursor);
        pw->setTitle("power on/off");
        pw->onPress = [this] { shell.proc.powerOn.store(!shell.proc.powerOn.load()); repaint(); };
        pw->setBounds(420, 914, 52, 52);
    }

    /* ====================================================== the effects row =========== */
    {
        float trackY = EXP_Y + 98.0f, x = 130.0f;
        const float cw = 64.0f, gw = 40.0f;
        auto col = [&](float w = -1.0f) { if (w < 0) w = cw; float c = x + w * 0.5f; x += w; return c; };
        auto group = [&](float a, float b, const juce::String &s) { brackets.push_back({ a + 6, b - 6, EXP_Y + 26, s, false }); };
        float a = x;
        slider(G(P_RING), "DEPTH", col(), trackY, CAP_ROSE, EXP_LEN);
        slider(G(P_RING_SPEED), "SPEED", col(), trackY, CAP_STEEL, EXP_LEN);
        slider(G(P_RING_ATK), "ATTACK", col(), trackY, CAP_DARK, EXP_LEN);
        slider(G(P_RING_DEC), "DECAY", col(), trackY, CAP_DARK, EXP_LEN);
        group(a, x, "RING MODULATOR");
        x += gw; a = x;
        { float c = col(54); sw(G(P_CHORUS), c, trackY + 50, "CHORUS")->downIsFirst = true;   /* (ON is printed above: on = lever up) */ text(c, trackY + 6, "ON", 12.0f); }
        slider(G(P_CH_SPEED), "SPEED", col(), trackY, CAP_STEEL, EXP_LEN);
        slider(G(P_CH_DEPTH), "DEPTH", col(), trackY, CAP_STEEL, EXP_LEN);
        group(a, x, "CHORUS");
        x += gw; a = x;
        { float c = col(54); sw(G(P_TREM), c, trackY + 50, "TREMOLO")->downIsFirst = true;   /* (ON is printed above: on = lever up) */ text(c, trackY + 6, "ON", 12.0f); }
        slider(G(P_TREM_SPEED), "SPEED", col(), trackY, CAP_STEEL, EXP_LEN);
        slider(G(P_TREM_DEPTH), "DEPTH", col(), trackY, CAP_STEEL, EXP_LEN);
        group(a, x, "TREMOLO");
        x += gw; a = x;
        { float c = col(54); sw(G(P_SPACE), c, trackY + 50, "SPACE")->downIsFirst = true;   /* (ON is printed above: on = lever up) */ text(c, trackY + 6, "ON", 12.0f); }
        slider(G(P_SP_PRE), "PRE-DELAY", col(70), trackY, CAP_DARK, EXP_LEN);
        slider(G(P_SP_SIZE), "SIZE", col(), trackY, CAP_STEEL, EXP_LEN);
        slider(G(P_SP_DECAY), "DECAY", col(), trackY, CAP_AMBER, EXP_LEN);
        slider(G(P_SP_DAMP), "DAMPING", col(), trackY, CAP_IVORY, EXP_LEN);
        slider(G(P_SP_MIX), "MIX", col(), trackY, CAP_ROSE, EXP_LEN);
        group(a, x, "SPACE");
        x += gw; a = x;
        auto *ts = slider(G(P_TOUCH), "SOURCE", col(96), trackY, CAP_DARK, EXP_LEN, " ", " ");
        detents.push_back({ ts, { "CHAN", "LAST", "SWELL", "MPE" } });
        slider(G(P_SWELL_TIME), "SWELL", col(), trackY, CAP_STEEL, EXP_LEN);
        slider(G(P_SWELL_DEPTH), "DEPTH", col(), trackY, CAP_IVORY, EXP_LEN);
        group(a, x, "PRESSURE");
        x += gw; a = x;
        slider(G(P_RIBBON), "RIBBON", col(), trackY, CAP_STEEL, EXP_LEN, "UP", "DOWN");
        slider(G(P_TUNE), "TUNE", col(), trackY, CAP_DARK, EXP_LEN, "+", "-");
        group(a, x, "PERFORMANCE");
        /* LOW SPLIT: two keys, the octave's lamps, the split point's readout */
        x += gw; a = x;
        {
            float c1 = col(104), c2 = col(112), top = EXP_Y + 40.0f;
            float ledY = trackY - 14.0f, btnY = trackY + 52.0f, readY = trackY - 14.0f;
            const char *ln[4] = { "OFF", "0", "-1", "-2" };
            for (int i = 0; i < 4; i++) text(c1 + ((float)i - 1.5f) * SplitBlock::LED_DX, ledY - 22.0f, ln[i], 11.0f);
            text(c1, btnY + 42.0f, "OCTAVE", 15.5f);
            text(c2, btnY + 42.0f, "SPLIT POINT", 15.5f);
            text(c2, readY - 22.0f, "LEARN", 11.0f);
            split = std::make_unique<SplitBlock>(shell, c1 - a, c2 - a, ledY - top, btnY - top, readY - top);
            split->setBounds((int)a, (int)top, (int)(x - a), 190);
            addAndMakeVisible(*split);
        }
        group(a, x, "LOW SPLIT");
        /* the view: a button with its lamp */
        auto *b = new RoundButton("STUDIO");
        owned.emplace_back(b); addAndMakeVisible(b);
        b->setBounds(2200 - 22, (int)EXP_Y + 108, 44, 44);
        b->onPress = [this] { shell.setView(1); };
        text(2200, EXP_Y + 92, "STUDIO VIEW", 13.0f);
        text(2200, EXP_Y + 176, "EDIT ON SCREEN", 11.0f);
    }
}

/* ------------------------------------------------------------------------------------ face --- */
static juce::Image mainCoat(float s, const std::atomic<bool> *abort)
{
    /* one chassis, top to bottom: the hands' wear by the program and over the layers, fingerprints */
    std::vector<juce::Rectangle<float>> wear = { { 120, 740, 360, 220 }, { 150, 470, 600, 120 }, { 900, 760, 700, 120 }, { 1400, EXP_Y + 60, 400, 80 } };
    std::vector<dd_art::Print> prints = { { { 380, 880 }, 9.0f, 0.4f, 11 }, { { 460, 700 }, 8.5f, -0.3f, 12 }, { { 620, 600 }, 8.0f, 1.2f, 13 },
                                           { { 1320, 300 }, 8.0f, 0.1f, 14 }, { { 2260, 900 }, 9.5f, 0.8f, 15 }, { { 300, EXP_Y + 40 }, 8.5f, -0.8f, 22 } };
    auto L = dd_art::LAMP; L.lx -= CHEEK; L.vx -= CHEEK;
    return dd_art::paint((int)(Shell::W - 2 * CHEEK), (int)Shell::H, s, C_COAT, 0x9a0u, L, wear, prints, abort, 0.7f);
}
static void makeImages(float s, const std::atomic<bool> *abort, juce::Image out[6])
{
    out[0] = mainCoat(s, abort);
    if (abort && abort->load()) return;
    out[1] = out[0];
    out[2] = dd_art::rail((int)CHEEK, (int)Shell::H, s, 0x3a1u, 0, 0, abort);
    out[3] = dd_art::rail((int)CHEEK, (int)Shell::H, s, 0x3b7u, Shell::W - CHEEK, 0, abort);
    out[4] = out[2]; out[5] = out[3];
}
static void keepImages(juce::Image in[6], float s)
{
    delete coatImg; delete expImg;
    coatImg = new juce::Image(in[0]); expImg = new juce::Image(in[1]);
    for (int k = 0; k < 4; k++) { delete woodImg[k]; woodImg[k] = new juce::Image(in[2 + k]); }
    coatScale = s;
}

void PanelView::composeFace(float s)
{
    faceScale = s;
    face = swtd::picture(juce::Image::ARGB, (int)std::lround(Shell::W * s), (int)std::lround(Shell::H * s), true);
    juce::Graphics fg(face);
    fg.addTransform(juce::AffineTransform::scale(s));
    paintFace(fg);
}

void PanelView::renderFaceNow(float s)
{
    if (coatImg == nullptr || coatScale < s - 0.01f) { juce::Image im[6]; makeImages(s, nullptr, im); keepImages(im, s); }
    composeFace(s);
}

void PanelView::startUpgrade(float s)
{
    if (upgrader.joinable()) upgrader.join();
    upgrading = true;
    juce::Component::SafePointer<PanelView> self(this);
    upgrader = std::thread([this, self, s] {
        auto *im = new juce::Image[6];
        makeImages(s, &abortUpgrade, im);
        if (abortUpgrade.load() || !im[5].isValid()) { delete[] im; return; }
        juce::MessageManager::callAsync([self, im, s] {
            if (self != nullptr) {
                if (s > coatScale) keepImages(im, s);
                self->composeFace(coatScale);
                self->upgrading = false;
                self->repaint();
            }
            delete[] im;
        });
    });
}

void PanelView::paintFace(juce::Graphics &g)
{
    auto &F = Fonts::get();
    g.fillAll(Colour(0xff060607));
    g.drawImage(*coatImg, juce::Rectangle<float>(CHEEK, 0, Shell::W - 2 * CHEEK, (float)Shell::H), juce::RectanglePlacement::stretchToFit);
    /* the night outside: the city's light falls in through a window - cold from the left, warm from the right - and
       lies faintly on the metal (never on the controls: they are drawn over it) */
    {
        juce::ColourGradient cool(Colour(0x1c3fb6d0), CHEEK, Shell::H * 0.85f, Colour(0x003fb6d0), CHEEK + 900.0f, Shell::H * 0.3f, true);
        g.setGradientFill(cool); g.fillRect(CHEEK, 0.0f, Shell::W - 2 * CHEEK, (float)Shell::H);
        juce::ColourGradient warm(Colour(0x16ff8a3c), Shell::W - CHEEK, 60.0f, Colour(0x00ff8a3c), Shell::W - CHEEK - 1000.0f, 500.0f, true);
        g.setGradientFill(warm); g.fillRect(CHEEK, 0.0f, Shell::W - 2 * CHEEK, (float)Shell::H);
    }
    g.setColour(Colour(0x30ffffff)); g.drawLine(CHEEK, 1.0f, Shell::W - CHEEK, 1.0f, 1.2f);
    g.setColour(Colour(0xa0000000)); g.drawLine(CHEEK, Shell::H - 1.0f, Shell::W - CHEEK, Shell::H - 1.0f, 2.0f);
    /* the rails, standing a little proud: their shadow on the panel */
    g.setOpacity(1.0f);   /* (an image takes the last colour's alpha: the part must not be see-through) */
    g.drawImage(*woodImg[0], juce::Rectangle<float>(0, 0, CHEEK, (float)Shell::H), juce::RectanglePlacement::stretchToFit);
    g.drawImage(*woodImg[1], juce::Rectangle<float>(Shell::W - CHEEK, 0, CHEEK, (float)Shell::H), juce::RectanglePlacement::stretchToFit);
    {
        juce::ColourGradient sl(Colour(0x90000000), CHEEK, 0, Colour(0x00000000), CHEEK + 22, 0, false);
        g.setGradientFill(sl); g.fillRect(CHEEK, 0.0f, 22.0f, (float)Shell::H);
        juce::ColourGradient sr(Colour(0x50000000), Shell::W - CHEEK, 0, Colour(0x00000000), Shell::W - CHEEK - 14, 0, false);
        g.setGradientFill(sr); g.fillRect(Shell::W - CHEEK - 14, 0.0f, 14.0f, (float)Shell::H);
    }
    for (float y : { 40.0f, Shell::H * 0.5f, Shell::H - 40.0f }) {
        dd_art::screw(g, { CHEEK * 0.5f, y }, 6.0f, (juce::uint32)(y * 3 + 1), false);
        dd_art::screw(g, { Shell::W - CHEEK * 0.5f, y }, 6.0f, (juce::uint32)(y * 5 + 2), false);
    }
    /* screws: the panel's, black */
    for (auto p : { juce::Point<float>(86, 22), juce::Point<float>(2314, 22), juce::Point<float>(86, 1218), juce::Point<float>(2314, 1218),
                    juce::Point<float>(86, 624), juce::Point<float>(2314, 624) })
        dd_art::screw(g, p, 5.5f, (juce::uint32)(p.x * 7 + p.y));

    /* the plates: each section sunk a little into the chassis (darker, its upper edge in shadow, its lower edge
       catching the lamp); the layers' with their name down a coloured tab, the master's and the effects' under a
       header band - the master ivory, the effects rose */
    {
        auto plate = [&](juce::Rectangle<float> r, juce::Colour acc, const juce::String &title, bool vertical) {
            g.setColour(Colour(0x2e000000)); g.fillRoundedRectangle(r, 5.0f);
            juce::ColourGradient top(Colour(0x60000000), 0, r.getY(), Colour(0x00000000), 0, r.getY() + 7, false);
            g.setGradientFill(top); g.fillRoundedRectangle(r.withHeight(8.0f), 5.0f);
            g.setColour(Colour(0x1effffff)); g.drawLine(r.getX() + 5, r.getBottom() - 0.5f, r.getRight() - 5, r.getBottom() - 0.5f, 1.0f);
            g.setColour(Colour(0x80000000)); g.drawRoundedRectangle(r, 5.0f, 1.0f);
            if (vertical) {
                auto t = r.withWidth(16.0f);
                g.setColour(acc.withAlpha(0.9f)); g.fillRect(t.getX() + 1.5f, t.getY() + 10.0f, 2.5f, t.getHeight() - 20.0f);
                juce::Graphics::ScopedSaveState ss(g);
                g.addTransform(juce::AffineTransform::rotation(-PI * 0.5f, t.getCentreX(), t.getCentreY()));
                auto rt = juce::Rectangle<float>(t.getCentreX() - t.getHeight() * 0.5f, t.getCentreY() - 8.0f, t.getHeight(), 16.0f).translated(0.0f, 3.0f);
                g.setFont(F.heading(13.0f * PRINT).withExtraKerningFactor(0.18f));
                g.setColour(Colour(0x70000000)); g.drawText(title, rt.translated(0.6f, 0.8f), juce::Justification::centred);
                g.setColour(acc); g.drawText(title, rt, juce::Justification::centred);
            } else if (title.isNotEmpty()) {
                auto hb = r.withHeight(24.0f).reduced(1.0f, 1.0f);
                g.setColour(Colour(0x40000000)); g.fillRoundedRectangle(hb, 4.0f);
                g.setColour(acc.withAlpha(0.85f)); g.fillRect(hb.getX() + 8.0f, hb.getBottom() - 2.0f, hb.getWidth() - 16.0f, 1.2f);
                g.setFont(F.heading(12.5f * PRINT).withExtraKerningFactor(0.14f));
                g.setColour(Colour(0x70000000)); g.drawText(title, hb.translated(0.6f, 0.8f), juce::Justification::centred);
                g.setColour(acc); g.drawText(title, hb, juce::Justification::centred);
            }
        };
        for (auto &pl : plates) plate(pl.r, pl.accent, pl.title, pl.vertical);
        for (auto &b : brackets) {
            if (b.down || b.y < 630.0f) continue;        /* (the layers' INITIAL and AFTER stay brackets) */
            float foot = b.y < EXP_Y ? 984.0f : Shell::H - 4.0f;
            plate({ b.x0 - 14, b.y - 16, b.x1 - b.x0 + 28, foot - (b.y - 16) }, b.y < EXP_Y ? C_IVORY : C_ROSE, b.s, false);
        }
        /* the program's corner: a plate of its own */
        plate({ 104, 652, 384, 332 }, C_IVORY, "", false);
    }
    /* the print: frames, lines, brackets, names, scales - white, each a hair off its place */
    g.setColour(C_PRINT.withAlpha(0.88f));
    for (auto &f : frames) g.drawRoundedRectangle(f.r, f.corner, 1.6f);
    for (auto &l : lines) {
        if (l.l.getStartY() != l.l.getEndY()) { g.drawLine(l.l, l.w); continue; }
        /* (a horizontal line: broken where a section's name sits on it) */
        std::vector<std::pair<float, float>> gaps;
        for (auto &t : texts)
            if (t.s.startsWith("#") && std::abs(t.at.y - l.l.getStartY()) < 1.0f) {
                float w = juce::GlyphArrangement::getStringWidth(F.heading(t.size * PRINT), t.s.substring(1)) + 24.0f;
                gaps.push_back({ t.at.x - w * 0.5f, t.at.x + w * 0.5f });
            }
        std::sort(gaps.begin(), gaps.end());
        float x = l.l.getStartX();
        for (auto &gp : gaps) { if (gp.first > x) g.drawLine(x, l.l.getStartY(), gp.first, l.l.getStartY(), l.w); x = std::max(x, gp.second); }
        if (x < l.l.getEndX()) g.drawLine(x, l.l.getStartY(), l.l.getEndX(), l.l.getStartY(), l.w);
    }
    auto drawText = [&](const juce::String &s, juce::Rectangle<float> r, juce::Justification j, float size, float alpha, float room = 1.0e6f) {
        juce::uint32 h = hashOf(s, (int)r.getX(), (int)r.getY());
        auto hj = [h](int sh) { return ((float)((h >> sh) & 255) / 255.0f) * 2.0f - 1.0f; };
        juce::Graphics::ScopedSaveState ss(g);
        g.addTransform(juce::AffineTransform::translation(hj(11) * 0.25f, hj(19) * 0.2f));
        /* (the print a size up from the original's, so it reads at the window's size; a name with little room beside
           it grows only as far as it fits, never smaller than the original) */
        auto font = [&](float k) { return size >= 15.0f ? F.heading(size * k) : F.label(size * k); };
        /* (all names at the same height; one with too little room is squeezed sideways, and only below 62 % of its
           width does it get smaller too) */
        room = std::min(room, r.getWidth());
        float w = juce::GlyphArrangement::getStringWidth(font(PRINT), s);
        auto f = font(PRINT);
        if (w > room) {
            const float sq = room / w;
            f = sq >= 0.62f ? f.withHorizontalScale(sq) : font(PRINT * sq / 0.62f).withHorizontalScale(0.62f);
        }
        g.setFont(f);
        g.setColour(Colour(0x60000000)); g.drawText(s, r.translated(-0.4f, 0.8f), j);
        g.setColour(C_PRINT.withAlpha(alpha * (0.86f + 0.12f * (float)((h >> 9) & 255) / 255.0f)));
        g.drawText(s, r, j);
    };
    for (auto &t : texts) {
        if (t.s.trim().isEmpty()) continue;
        if (t.s.startsWith("~")) {
            juce::Rectangle<float> r(t.at.x - 10, t.at.y - 6, 20, 12);
            g.setColour(Colour(0x60000000)); wavePath(g, t.s, r.translated(-0.4f, 0.8f), 1.6f);
            g.setColour(C_PRINT.withAlpha(0.9f)); wavePath(g, t.s, r, 1.6f);
            continue;
        }
        if (t.s.startsWith("@")) {
            /* a layer's numeral, in its colour */
            juce::String s = t.s.substring(1);
            Colour acc = s == "I" ? C_AMBER : C_CYAN;
            g.setFont(F.logo(t.size * 1.2f));
            juce::Rectangle<float> r(t.at.x - 30, t.at.y - 24, 60, 48);
            g.setColour(Colour(0x70000000)); g.drawText(s, r.translated(0.8f, 1.2f), juce::Justification::centred);
            g.setColour(acc); g.drawText(s, r, juce::Justification::centred);
            continue;
        }
        if (t.s.startsWith("#")) {
            /* a section's name on a line: the line broken for it */
            juce::String s = t.s.substring(1);
            drawText(s, { t.at.x - 160, t.at.y - 12, 320, 24 }, juce::Justification::centred, t.size, 0.95f);
            continue;
        }
        auto just = t.just == 1 ? juce::Justification::centred : t.just == 2 ? juce::Justification::centredRight : juce::Justification::centredLeft;
        /* (a centred name gets the room to its nearest neighbour on the same line, up to 180) */
        float room = 180.0f;
        if (t.just == 1)
            for (auto &o : texts)
                if (&o != &t && o.just == 1 && !o.s.startsWith("#") && std::abs(o.at.y - t.at.y) < 4.0f && o.at.x != t.at.x)
                    room = std::min(room, std::abs(o.at.x - t.at.x) - 6.0f);
        juce::Rectangle<float> r = t.just == 1 ? juce::Rectangle<float>(t.at.x - 90, t.at.y - 12, 180, 24)
                                 : t.just == 2 ? juce::Rectangle<float>(t.at.x - 180, t.at.y - 12, 180, 24) : juce::Rectangle<float>(t.at.x, t.at.y - 12, 180, 24);
        drawText(t.s, r, just, t.size, 0.92f, room);
    }
    for (auto &b : brackets) {
        if (!b.down && b.y >= 630.0f) continue;     /* (the master's and the effects' are their plates' headers) */
        float w = juce::GlyphArrangement::getStringWidth(F.label(13.0f * PRINT), b.s);
        float cx = (b.x0 + b.x1) * 0.5f, tick = b.down ? -7.0f : 7.0f;
        g.setColour(C_PRINT.withAlpha(0.8f));
        g.drawLine(b.x0, b.y, cx - w * 0.5f - 6, b.y, 1.2f); g.drawLine(cx + w * 0.5f + 6, b.y, b.x1, b.y, 1.2f);
        g.drawLine(b.x0, b.y, b.x0, b.y + tick, 1.2f); g.drawLine(b.x1, b.y, b.x1, b.y + tick, 1.2f);
        drawText(b.s, { cx - 120, b.y - 12, 240, 24 }, juce::Justification::centred, 13.0f, 0.92f);
    }
    /* it has been played, carried, set up on stages: a corner knocked (the paint gone), a few scratches - one long one
       where a cable or a case caught it, hairlines near the hands' places - a knock in a cheek, the print worn where
       thumbs rest */
    dd_art::chip(g, { CHEEK, Shell::H - 40, 52, 40 }, 2, 0xC41Bu);
    dd_art::chip(g, { Shell::W - CHEEK - 22, 0, 22, 18 }, 1, 0xC43Bu);
    dd_art::scratch(g, { 262, 975 }, -0.21f, 230.0f, 0.6f, 0.85f, 0x5C01u);
    dd_art::scratch(g, { 1468, 30 }, 0.28f, 74.0f, -0.4f, 0.55f, 0x5C02u);
    dd_art::scratch(g, { 2140, 790 }, 2.6f, 36.0f, 0.3f, 0.4f, 0x5C03u);
    dd_art::scratch(g, { 2165, 802 }, 2.75f, 22.0f, 0.2f, 0.3f, 0x5C04u);
    dd_art::scratch(g, { 1206, 560 }, 1.35f, 48.0f, 0.5f, 0.45f, 0x5C05u);
    dd_art::scratch(g, { 690, EXP_Y + 200 }, -0.05f, 120.0f, 0.2f, 0.5f, 0x5C06u);
    {
        /* the print rubbed thin where thumbs rest: specks of the coat over a few names */
        juce::Random rr(0x7AB);
        for (auto c : { juce::Point<float>(189, 258), juce::Point<float>(555, 258), juce::Point<float>(1168, 554), juce::Point<float>(1352, 920) })
            for (int k = 0; k < 26; k++) {
                float x = c.x + (rr.nextFloat() - 0.5f) * 56.0f, y = c.y + (rr.nextFloat() - 0.5f) * 14.0f, s2 = 0.6f + rr.nextFloat() * 1.6f;
                g.setColour(C_COAT.withAlpha(0.55f + 0.4f * rr.nextFloat())); g.fillEllipse(x, y, s2, s2 * 0.7f);
            }
    }
    /* the slots, their scales; the detents' names */
    for (auto *s : sliders) {
        auto t = s->track().translated((float)s->getX(), (float)s->getY());
        dd_art::slot(g, t.expanded(1.0f, 5.0f));
        t = t.reduced(0.0f, CsSlider::INSET);
        const dd_param_t *d = dd_param_info(s->index());
        g.setColour(C_PRINT.withAlpha(0.7f));
        if (d->kind == PK_CHOICE) {
            int n = d->count;
            for (int i = 0; i < n; i++) {
                float y = t.getBottom() - t.getHeight() * (float)i / (float)(n - 1);
                g.drawLine(t.getX() - 14.0f, y, t.getX() - 5.0f, y, 1.0f);
                g.drawLine(t.getRight() + 5.0f, y, t.getRight() + 9.0f, y, 1.0f);
            }
        } else {
            for (int i = 0; i <= 10; i++) {
                float y = t.getBottom() - t.getHeight() * (float)i / 10.0f;
                bool major = i == 0 || i == 10 || i == 5;
                g.drawLine(t.getX() - (major ? 17.0f : 12.0f), y, t.getX() - 5.0f, y, major ? 1.1f : 0.8f);
            }
        }
    }
    for (auto &dt : detents) {
        auto t = dt.s->track().translated((float)dt.s->getX(), (float)dt.s->getY()).reduced(0.0f, CsSlider::INSET);
        int n = (int)dt.names.size();
        const dd_param_t *d = dd_param_info(dt.s->index());
        for (int i = 0; i < n; i++) {
            /* (top_min: the first at the top) */
            int k = d->top_min ? i : n - 1 - i;
            float y = t.getY() + t.getHeight() * (float)i / (float)(n - 1);
            auto &nm = dt.names[(size_t)k];
            if (nm.startsWith("~")) {
                juce::Rectangle<float> r(t.getRight() + 13, y - 5, 18, 10);
                g.setColour(C_PRINT.withAlpha(0.9f)); wavePath(g, nm, r, 1.4f);
            } else drawText(nm, { t.getRight() + 12, y - 8, 70, 16 }, juce::Justification::centredLeft, 11.5f, 0.9f);
        }
    }
    /* the switches' frames are their own; the OLED's window */
    {
        auto ob = oled.getBounds().toFloat();
        auto bez = ob.expanded(8.0f, 8.0f);
        dd_art::recess(g, bez, 4.0f, 4.0f);
        g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(bez, 4.0f);
        g.setColour(Colour(0x22ffffff)); g.drawRoundedRectangle(bez.reduced(0.8f), 3.5f, 0.7f);
    }
    /* VOLUME: the knob's body (its line is the control's), a scale round it */
    for (auto *c : controls)
        if (auto *k = dynamic_cast<VolumeKnob *>(c)) {
            auto b = k->getBounds().toFloat();
            float d = k->diameter, cx = b.getCentreX(), cy = b.getCentreY(), size = d + 30.0f;
            for (int i = 0; i <= 10; i++) {
                float a = -0.75f * PI + 1.5f * PI * (float)i / 10.0f, R = d * 0.5f + 10.0f;
                bool major = i == 0 || i == 5 || i == 10;
                g.setColour(C_PRINT.withAlpha(major ? 0.85f : 0.5f));
                float r1 = R + (major ? 7.0f : 4.0f);
                g.drawLine(cx + std::sin(a) * R, cy - std::cos(a) * R, cx + std::sin(a) * r1, cy - std::cos(a) * r1, major ? 1.4f : 1.0f);
            }
            g.setOpacity(1.0f);   /* (an image takes the last colour's alpha: the part must not be see-through) */
            g.drawImage(dd_art::knob(d, 0xD0D0u, faceScale), juce::Rectangle<float>(cx - size * 0.5f, cy - size * 0.5f, size, size), juce::RectanglePlacement::stretchToFit);
        }
    dd_art::jack(g, { 386, 940 }, 17.0f);
    dd_art::powerButton(g, { 424, 918, 44, 44 });
    dd_art::led(g, { 446, 912 }, 2.6f, Colour(0xffffa94d), 1.0f);
    /* the name: two stripes in the layers' colours, the name, what it is */
    {
        g.setColour(C_AMBER); g.fillRect(122.0f, 668.0f, 6.0f, 46.0f);
        g.setColour(C_CYAN); g.fillRect(132.0f, 668.0f, 6.0f, 46.0f);
        g.setFont(F.logo(42.0f));
        juce::Rectangle<float> r(148, 664, 330, 40);
        g.setColour(Colour(0x70000000)); g.drawText("DR34MLESS", r.translated(-0.6f, 1.2f), juce::Justification::centredLeft);
        g.setColour(C_PRINT); g.drawText("DR34MLESS", r, juce::Justification::centredLeft);
        drawText("8-VOICE DUAL-LAYER SYNTHESIZER", { 150, 700, 330, 18 }, juce::Justification::centredLeft, 12.0f, 0.85f);
    }
    if (tag.isValid()) {
        float th = 15.0f, tw = th * (float)tag.getWidth() / (float)tag.getHeight();
        g.setOpacity(0.8f);
        g.drawImage(tag, juce::Rectangle<float>(2200.0f - tw * 0.5f, Shell::H - 40.0f, tw, th), juce::RectanglePlacement::centred);
        g.setOpacity(1.0f);
    }
}

void PanelView::paint(juce::Graphics &g)
{
    float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
    float need = juce::jlimit(1.0f, 3.0f, std::ceil(phys * 2.0f) / 2.0f);
    if (!face.isValid()) {
        float s0 = juce::jmin(need, 1.5f);
        if (coatImg == nullptr || coatScale < s0 - 0.01f) { juce::Image im[6]; makeImages(s0, nullptr, im); keepImages(im, s0); }
        composeFace(coatScale);
    }
    if (need > faceScale + 0.01f && !upgrading) {
        if (coatScale >= need - 0.01f) composeFace(coatScale);
        else startUpgrade(need);
    }
    g.drawImage(face, juce::Rectangle<float>(0, 0, (float)Shell::W, (float)Shell::H), juce::RectanglePlacement::stretchToFit);
}

void PanelView::paintOverChildren(juce::Graphics &g)
{
    if (shell.proc.powerOn.load()) return;
    /* POWER off: every light out, the panel in the dark - only the switch itself to be found */
    g.saveState();
    g.excludeClipRegion(juce::Rectangle<int>(420, 914, 52, 52));
    g.setColour(juce::Colour(0xc0000000));
    g.fillRect(getLocalBounds());
    g.restoreState();
}

void PanelView::tick()
{
    if (split) split->tick();
    for (auto *c : controls) if (c->changed()) c->repaint();
    if (oled.refresh()) oled.repaint();
}

/* the section zoom's sections: the upper panel's four (both rows), then every named group of the master row and the
   expander (its bracket, down to its frame's foot) */
std::vector<szoom::Section> PanelView::zoomSections() const
{
    auto out = topSections;
    for (auto &b : brackets) {
        if (b.down || b.y < 630.0f) continue;
        float foot = b.y < EXP_Y ? 984.0f : EXP_Y + 220.0f;
        float tw = juce::GlyphArrangement::getStringWidth(Fonts::get().label(13.0f * PRINT), b.s) + 16.0f, cx = (b.x0 + b.x1) * 0.5f;
        out.push_back({ { b.x0 - 14, b.y - 16, b.x1 - b.x0 + 28, foot - (b.y - 16) }, { cx - tw * 0.5f, b.y - 12, tw, 24 } });
    }
    return out;
}
