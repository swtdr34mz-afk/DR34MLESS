/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* STUDIO: the same synth, made for a mouse. One layer at a time (LAYER I, LAYER II) or both together (I + II: every
 * layer control moves both, each keeping its distance from the other - the second layer's place shown as a thin
 * inner ring). The filters as a curve (the band-pass of HPF and LPF: drag a point sideways for the cutoff, up and
 * down for the resonance; the shaded band is where the filter envelope takes them), the CS-80's filter envelope and
 * the VCA's ADSR as shapes to drag, the touch response as one matrix (velocity and pressure against what they move),
 * SWELL (pressure made by holding a key), the sub oscillator, the glide; on the right the five knobs one plays with
 * and the expander; along the bottom the RIBBON (touch it anywhere and slide: the CS-80's way). */
#include "PluginEditor.h"
#include "curves.h"
#include <cmath>

using namespace dd_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
const Colour BG(0xff111215), CARD(0xff191a1e), CARD2(0xff1e2025), EDGE(0xff2a2c33), TXT(0xffe7e9ee), DIM(0xff8b909a), FAINT(0xff3a3d45);
const Colour C_OSC(0xffe8e4d8), C_FLT(0xff38c172), C_ENV(0xfff2c230), C_VCA(0xff9db6cf), C_TOUCH(0xffe5483e), C_LFO(0xffb48cf2),
    C_GLIDE(0xff5fc4d8), C_PERF(0xfff2f0ea), C_FX(0xff6fb0ff);

/* a flat button */
class FlatButton : public juce::Component
{
public:
    FlatButton(juce::String t, std::function<void()> f) : text(std::move(t)), onClick(std::move(f)) {}
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(down ? Colour(0xff2c2f36) : hover ? Colour(0xff25272d) : CARD2); g.fillRoundedRectangle(r, 8.0f);
        g.setColour(EDGE); g.drawRoundedRectangle(r, 8.0f, 1.2f);
        g.setColour(TXT); g.setFont(Fonts::get().heading(20.0f));
        g.drawText(text, r, juce::Justification::centred);
    }
    void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
    void mouseDown(const juce::MouseEvent &) override { down = true; repaint(); if (onClick) onClick(); }
    void mouseUp(const juce::MouseEvent &) override { down = false; repaint(); }
    juce::String text;
    std::function<void()> onClick;
    bool hover = false, down = false;
};

float bipolarOf(int i) { return dd_param_info(i)->kind == PK_BIPOLAR; }
} // namespace

/* ----------------------------------------------------------------------------------- knob --- */
SKnob::SKnob(Shell &s, std::function<int()> t, juce::String l, Colour c, float d) : Control(s, std::move(t), std::move(l)), colour(c), diameter(d) {}
void SKnob::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    float cx = (float)getWidth() * 0.5f, R = diameter * 0.5f, cy = R + 8.0f;
    const float a0 = -0.75f * PI, a1 = 0.75f * PI;
    bool bip = bipolarOf(index());
    float f = norm();
    /* the track, the value's arc (from the middle for a bipolar one) */
    juce::Path tr; tr.addCentredArc(cx, cy, R, R, 0, a0, a1, true);
    g.setColour(FAINT); g.strokePath(tr, juce::PathStrokeType(big ? 7.0f : 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    float av = a0 + (a1 - a0) * f, from = bip ? 0.0f : a0;
    juce::Path va; va.addCentredArc(cx, cy, R, R, 0, std::min(from, av), std::max(from, av), true);
    g.setColour(colour); g.strokePath(va, juce::PathStrokeType(big ? 7.0f : 5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    /* both layers: the other one's place, an inner ring */
    if (linked && index() >= 0 && index() < P_MASTER) {
        int o = index() < LP_COUNT ? index() + LP_COUNT : index() - LP_COUNT;
        float m = dd_param_max(o), fo = m > 0 ? shell.proc.value(o) / m : 0;
        float ao = a0 + (a1 - a0) * fo;
        juce::Path oa; oa.addCentredArc(cx, cy, R - 9.0f, R - 9.0f, 0, std::min(from, ao), std::max(from, ao), true);
        g.setColour(colour.withAlpha(shell.layer() == EL_BOTH ? 0.75f : 0.3f));
        g.strokePath(oa, juce::PathStrokeType(2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    /* the body */
    float br = R - (big ? 16.0f : 12.0f);
    juce::ColourGradient body(Colour(0xff34373e), cx, cy - br, Colour(0xff17181c), cx, cy + br, false);
    g.setGradientFill(body); g.fillEllipse(cx - br, cy - br, br * 2, br * 2);
    g.setColour(Colour(0x50000000)); g.drawEllipse(cx - br, cy - br, br * 2, br * 2, 1.0f);
    float px = cx + std::sin(av) * br * 0.72f, py = cy - std::cos(av) * br * 0.72f;
    g.setColour(TXT); g.drawLine(cx + std::sin(av) * br * 0.25f, cy - std::cos(av) * br * 0.25f, px, py, big ? 3.5f : 2.5f);
    /* name and value */
    g.setFont(F.heading(big ? 21.0f : 16.5f));
    g.setColour(TXT.withAlpha(0.92f));
    g.drawText(label, juce::Rectangle<float>(0, cy + R + 4.0f, (float)getWidth(), big ? 24.0f : 20.0f), juce::Justification::centred);
    g.setFont(F.ui(big ? 18.0f : 15.0f));
    g.setColour(DIM);
    juce::String vt = valueText ? valueText() : ddValueText(index(), value());
    g.drawText(vt, juce::Rectangle<float>(0, cy + R + (big ? 27.0f : 22.0f), (float)getWidth(), 18.0f), juce::Justification::centred);
}
void SKnob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = norm(); begin(); }
void SKnob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float d = (float)(e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY());
    setNorm(startV + d / (e.mods.isShiftDown() ? 1200.0f : 260.0f));
}
void SKnob::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void SKnob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    begin();
    if (dd_param_info(index())->kind == PK_CHOICE) { if (w.deltaY != 0) setValue(value() + (w.deltaY > 0 ? 1.0f : -1.0f)); }
    else setNorm(norm() + w.deltaY * 0.04f);
    end();
}

/* --------------------------------------------------------------------------------- choice --- */
SChoice::SChoice(Shell &s, std::function<int()> t, juce::String l, juce::StringArray n, Colour c)
    : Control(s, std::move(t), std::move(l)), names(std::move(n)), colour(c) {}
void SChoice::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto r = getLocalBounds().toFloat().reduced(1.0f);
    int n = names.size();
    int cur = (int)std::lround(value());
    bool toggle = n == 1;
    g.setColour(CARD2); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(EDGE); g.drawRoundedRectangle(r, 8.0f, 1.2f);
    for (int k = 0; k < (toggle ? 1 : n); k++) {
        auto c = vertical ? r.withHeight(r.getHeight() / (float)n).withY(r.getY() + r.getHeight() * (float)k / (float)n)
                          : r.withWidth(r.getWidth() / (float)n).withX(r.getX() + r.getWidth() * (float)k / (float)n);
        bool on = toggle ? cur > 0 : k == cur;
        if (on) { g.setColour(colour.withAlpha(0.22f)); g.fillRoundedRectangle(c.reduced(3.0f), 6.0f); g.setColour(colour); g.drawRoundedRectangle(c.reduced(3.0f), 6.0f, 1.4f); }
        auto nm = names[k];
        g.setColour(on ? TXT : DIM);
        if (nm.startsWith("~")) {
            /* a wave's picture */
            auto w = c.withSizeKeepingCentre(std::min(30.0f, c.getWidth() - 10), std::min(16.0f, c.getHeight() - 8));
            juce::Path p;
            float x0 = w.getX(), x1 = w.getRight(), y0 = w.getY(), y1 = w.getBottom(), ym = w.getCentreY();
            if (nm == "~sine") for (int i = 0; i <= 24; i++) { float t = (float)i / 24.0f; float x = x0 + (x1 - x0) * t, y = ym - std::sin(t * 2 * PI) * (y1 - y0) * 0.5f; if (!i) p.startNewSubPath(x, y); else p.lineTo(x, y); }
            else if (nm == "~saw") { p.startNewSubPath(x0, y1); p.lineTo(x1, y0); p.lineTo(x1, y1); }
            else if (nm == "~ramp") { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo(x1, y1); }
            else if (nm == "~square") { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo(ym > 0 ? (x0 + x1) * 0.5f : x0, y0); p.lineTo((x0 + x1) * 0.5f, y1); p.lineTo(x1, y1); p.lineTo(x1, y0); }
            g.strokePath(p, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        } else {
            g.setFont(F.heading(n > 4 ? 15.5f : 18.0f));
            g.drawText(nm, c, juce::Justification::centred);
        }
    }
}
void SChoice::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    int n = names.size();
    begin();
    if (n == 1) setValue(value() > 0.5f ? 0.0f : 1.0f);
    else {
        float f = vertical ? e.position.y / (float)getHeight() : e.position.x / (float)getWidth();
        setValue((float)juce::jlimit(0, n - 1, (int)(f * (float)n)));
    }
    end();
    repaint();
}

/* ---------------------------------------------------------------------------- filter graph --- */
juce::Rectangle<float> FilterGraph::plot() const { return getLocalBounds().toFloat().reduced(46.0f, 20.0f).withTrimmedBottom(14.0f); }
float FilterGraph::hz2x(float hz) const { auto p = plot(); return p.getX() + p.getWidth() * std::log(hz / 20.0f) / std::log(1000.0f); }
float FilterGraph::x2hz(float x) const { auto p = plot(); return 20.0f * std::pow(1000.0f, (x - p.getX()) / p.getWidth()); }
static float magDb(float f, float hpHz, float hq, float lpHz, float lq)
{
    float w = f / hpHz, w2 = w * w;
    float hp = w2 / std::sqrt((1 - w2) * (1 - w2) + (w / hq) * (w / hq));
    float v = f / lpHz, v2 = v * v;
    float lp = 1.0f / std::sqrt((1 - v2) * (1 - v2) + (v / lq) * (v / lq));
    return 20.0f * std::log10(std::max(1e-6f, hp * lp));
}
void FilterGraph::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto &P = shell.proc;
    auto p = plot();
    g.setColour(Colour(0xff121317)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);
    /* the grid: octaves, decibels */
    g.setFont(F.ui(14.0f));
    for (float hz : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f }) {
        float x = hz2x(hz);
        g.setColour(Colour(0xff23252b)); g.drawLine(x, p.getY(), x, p.getBottom(), 1.0f);
        g.setColour(DIM.withAlpha(0.8f));
        g.drawText(hz >= 1000 ? juce::String(hz / 1000.0f, 0) + "k" : juce::String((int)hz), juce::Rectangle<float>(x - 30, p.getBottom() + 4, 60, 16), juce::Justification::centred);
    }
    auto y4 = [&](float db) { return p.getY() + p.getHeight() * (18.0f - db) / 60.0f; };
    for (float db : { 12.0f, 0.0f, -12.0f, -24.0f, -36.0f }) {
        g.setColour(db == 0 ? Colour(0xff30333a) : Colour(0xff1f2126)); g.drawLine(p.getX(), y4(db), p.getRight(), y4(db), 1.0f);
        g.setColour(DIM.withAlpha(0.7f));
        g.drawText(juce::String((int)db), juce::Rectangle<float>(p.getX() - 42, y4(db) - 8, 36, 16), juce::Justification::centredRight);
    }
    int lay = shell.layer() == EL_II ? 1 : 0;
    auto curve = [&](int l, float envOct, bool fill, Colour c, float th) {
        float hp = dc_hpf(P.value(LP(l, LP_HPF))) * std::exp2(0.5f * envOct), lpz = dc_lpf(P.value(LP(l, LP_LPF))) * std::exp2(envOct);
        float hq = dc_q(juce::jlimit(0.0f, 1.0f, P.value(LP(l, LP_RESH)) + P.value(P_RESO))) * 0.9f, lq = dc_q(juce::jlimit(0.0f, 1.0f, P.value(LP(l, LP_RESL)) + P.value(P_RESO)));
        juce::Path path;
        for (int i = 0; i <= 240; i++) {
            float x = p.getX() + p.getWidth() * (float)i / 240.0f;
            float db = juce::jlimit(-42.0f, 20.0f, magDb(x2hz(x), hp, hq, lpz, lq));
            if (i == 0) path.startNewSubPath(x, y4(db)); else path.lineTo(x, y4(db));
        }
        if (fill) {
            juce::Path f2 = path; f2.lineTo(p.getRight(), p.getBottom()); f2.lineTo(p.getX(), p.getBottom()); f2.closeSubPath();
            g.setGradientFill(juce::ColourGradient(c.withAlpha(0.28f), 0, p.getY(), c.withAlpha(0.02f), 0, p.getBottom(), false));
            g.fillPath(f2);
        }
        g.setColour(c); g.strokePath(path, juce::PathStrokeType(th));
    };
    g.saveState();
    g.reduceClipRegion(p.toNearestInt());
    /* the envelope's reach: where IL and AL take the curve */
    {
        float il = dc_il(P.value(LP(lay, LP_IL))), al = dc_al(P.value(LP(lay, LP_AL)));
        float lpz = dc_lpf(P.value(LP(lay, LP_LPF)));
        float xa = hz2x(lpz * std::exp2(il)), xb = hz2x(lpz * std::exp2(al));
        g.setColour(C_ENV.withAlpha(0.07f)); g.fillRect(juce::Rectangle<float>(xa, p.getY(), std::max(1.0f, xb - xa), p.getHeight()));
        g.setColour(C_ENV.withAlpha(0.35f));
        g.drawLine(xa, p.getY(), xa, p.getBottom(), 1.0f); g.drawLine(xb, p.getY(), xb, p.getBottom(), 1.0f);
        g.setFont(F.ui(14.0f));
        if (il < -0.05f) g.drawText("IL", juce::Rectangle<float>(xa + 4, p.getY() + 4, 30, 16), juce::Justification::left);
        if (al > 0.05f) g.drawText("AL", juce::Rectangle<float>(xb + 4, p.getY() + 4, 30, 16), juce::Justification::left);
    }
    if (shell.layer() != EL_BOTH) curve(1 - lay, 0, false, DIM.withAlpha(0.45f), 1.5f);
    else curve(1, 0, true, C_FLT.withAlpha(0.6f), 2.0f);
    curve(lay, 0, true, C_FLT, 3.0f);
    g.restoreState();
    /* the two points */
    for (int h = 0; h < 2; h++) {
        float hz = h == 0 ? dc_hpf(P.value(LP(lay, LP_HPF))) : dc_lpf(P.value(LP(lay, LP_LPF)));
        float res = P.value(LP(lay, h == 0 ? LP_RESH : LP_RESL));
        float x = juce::jlimit(p.getX(), p.getRight(), hz2x(hz)), y = y4(-3.0f + res * 18.0f);
        float r = hover == h || drag == h ? 13.0f : 10.0f;
        g.setColour(BG); g.fillEllipse(x - r - 3, y - r - 3, (r + 3) * 2, (r + 3) * 2);
        g.setColour(h == 0 ? C_OSC : C_FLT); g.fillEllipse(x - r, y - r, r * 2, r * 2);
        g.setColour(BG); g.setFont(F.heading(13.0f));
        g.drawText(h == 0 ? "H" : "L", juce::Rectangle<float>(x - r, y - r, r * 2, r * 2), juce::Justification::centred);
    }
    g.setColour(DIM); g.setFont(F.ui(15.0f));
    g.drawText("DRAG: SIDEWAYS CUTOFF, UP / DOWN RESONANCE", juce::Rectangle<float>(p.getX(), p.getY() + 4.0f, p.getWidth() - 8.0f, 18), juce::Justification::centredRight);
}
void FilterGraph::mouseMove(const juce::MouseEvent &e)
{
    auto &P = shell.proc;
    int lay = shell.layer() == EL_II ? 1 : 0;
    auto p = plot();
    int h = -1;
    float best = 30.0f;
    for (int k = 0; k < 2; k++) {
        float hz = k == 0 ? dc_hpf(P.value(LP(lay, LP_HPF))) : dc_lpf(P.value(LP(lay, LP_LPF)));
        float res = P.value(LP(lay, k == 0 ? LP_RESH : LP_RESL));
        float x = juce::jlimit(p.getX(), p.getRight(), hz2x(hz)), y = p.getY() + p.getHeight() * (18.0f - (-3.0f + res * 18.0f)) / 60.0f;
        float d = e.position.getDistanceFrom({ x, y });
        if (d < best) { best = d; h = k; }
    }
    if (h != hover) { hover = h; repaint(); }
}
void FilterGraph::mouseDown(const juce::MouseEvent &e)
{
    mouseMove(e);
    drag = hover;
    if (drag < 0) {
        /* (a click on the curve's left half takes the HPF, the right the LPF) */
        auto &P = shell.proc;
        int lay = shell.layer() == EL_II ? 1 : 0;
        float hx = hz2x(dc_hpf(P.value(LP(lay, LP_HPF)))), lx = hz2x(dc_lpf(P.value(LP(lay, LP_LPF))));
        drag = std::abs(e.position.x - hx) < std::abs(e.position.x - lx) ? 0 : 1;
    }
    int lay = shell.layer() == EL_II ? 1 : 0;
    int pc = LP(lay, drag == 0 ? LP_HPF : LP_LPF), pr = LP(lay, drag == 0 ? LP_RESH : LP_RESL);
    if (e.mods.isPopupMenu()) { shell.showHostMenu(pc); drag = -1; return; }
    for (int q : { pc, pr }) { shell.proc.param(q)->beginChangeGesture(); if (shell.layer() == EL_BOTH) shell.proc.param(q + LP_COUNT)->beginChangeGesture(); }
    mouseDrag(e);
}
void FilterGraph::mouseDrag(const juce::MouseEvent &e)
{
    if (drag < 0) return;
    auto &P = shell.proc;
    int lay = shell.layer() == EL_II ? 1 : 0;
    auto p = plot();
    int pc = LP(lay, drag == 0 ? LP_HPF : LP_LPF), pr = LP(lay, drag == 0 ? LP_RESH : LP_RESL);
    float hz = x2hz(juce::jlimit(p.getX(), p.getRight(), e.position.x));
    float v = drag == 0 ? std::log2(hz / 12.0f) / 10.0f : std::log2(hz / 30.0f) / 10.0f;
    float db = 18.0f - (e.position.y - p.getY()) / p.getHeight() * 60.0f;
    float r = juce::jlimit(0.0f, 1.0f, (db + 3.0f) / 18.0f);
    auto set = [&](int i, float nv) {
        float old = P.value(i);
        P.setValue(i, nv);
        if (shell.layer() == EL_BOTH) P.setValue(i + LP_COUNT, P.value(i + LP_COUNT) + (P.value(i) - old));
        shell.touched(i);
    };
    set(pc, juce::jlimit(0.0f, 1.0f, v));
    set(pr, r);
    repaint();
}
void FilterGraph::mouseUp(const juce::MouseEvent &)
{
    if (drag < 0) return;
    int lay = shell.layer() == EL_II ? 1 : 0;
    int pc = LP(lay, drag == 0 ? LP_HPF : LP_LPF), pr = LP(lay, drag == 0 ? LP_RESH : LP_RESL);
    for (int q : { pc, pr }) { shell.proc.param(q)->endChangeGesture(); if (shell.layer() == EL_BOTH) shell.proc.param(q + LP_COUNT)->endChangeGesture(); }
    drag = -1;
}
void FilterGraph::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    mouseMove(e);
    if (hover < 0) return;
    int lay = shell.layer() == EL_II ? 1 : 0;
    int pr = LP(lay, hover == 0 ? LP_RESH : LP_RESL);
    shell.proc.param(pr)->beginChangeGesture();
    shell.proc.setValue(pr, shell.proc.value(pr) + w.deltaY * 0.05f);
    shell.proc.param(pr)->endChangeGesture();
    shell.touched(pr);
    repaint();
}

/* --------------------------------------------------------------------------- envelope graph --- */
juce::Rectangle<float> EnvGraph::plot() const { return getLocalBounds().toFloat().reduced(24.0f, 26.0f); }
/* the handles: each moves one parameter sideways (a time) and one up and down (a level), or -1 */
std::vector<EnvGraph::Pt> EnvGraph::handles() const
{
    auto &P = shell.proc;
    int l = shell.layer() == EL_II ? 1 : 0;
    auto p = plot();
    float seg = p.getWidth() * 0.23f;                    /* (a time slider's whole travel) */
    std::vector<Pt> h;
    if (isFilter) {
        float il = P.value(LP(l, LP_IL)), al = P.value(LP(l, LP_AL));
        float ym = p.getCentreY(), half = p.getHeight() * 0.5f;
        float xa = p.getX() + 6 + P.value(LP(l, LP_FA)) * seg, xd = xa + 10 + P.value(LP(l, LP_FD)) * seg;
        float xs = p.getRight() - seg - 16, xr = xs + 10 + P.value(LP(l, LP_FR)) * seg;
        h.push_back({ { p.getX() + 6, ym + il * half }, -1, LP(l, LP_IL) });
        h.push_back({ { xa, ym - al * half }, LP(l, LP_FA), LP(l, LP_AL) });
        h.push_back({ { xd, ym }, LP(l, LP_FD), -1 });
        h.push_back({ { xs, ym }, -1, -1 });
        h.push_back({ { xr, ym + il * half }, LP(l, LP_FR), LP(l, LP_IL) });
    } else {
        float s = P.value(LP(l, LP_S));
        float xa = p.getX() + 6 + P.value(LP(l, LP_A)) * seg, xd = xa + 10 + P.value(LP(l, LP_D)) * seg;
        float xs = p.getRight() - seg - 16, xr = xs + 10 + P.value(LP(l, LP_R)) * seg;
        h.push_back({ { p.getX() + 6, p.getBottom() }, -1, -1 });
        h.push_back({ { xa, p.getY() }, LP(l, LP_A), -1 });
        h.push_back({ { xd, p.getBottom() - s * p.getHeight() }, LP(l, LP_D), LP(l, LP_S) });
        h.push_back({ { xs, p.getBottom() - s * p.getHeight() }, -1, LP(l, LP_S) });
        h.push_back({ { xr, p.getBottom() }, LP(l, LP_R), -1 });
    }
    return h;
}
void EnvGraph::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto p = plot();
    Colour c = isFilter ? C_ENV : C_VCA;
    g.setColour(Colour(0xff121317)); g.fillRoundedRectangle(getLocalBounds().toFloat(), 10.0f);
    auto h = handles();
    if (isFilter) {
        /* the cutoff sliders' line: the envelope's sustain */
        float ym = p.getCentreY();
        g.setColour(DIM.withAlpha(0.6f));
        juce::Path dash; dash.startNewSubPath(p.getX(), ym); dash.lineTo(p.getRight(), ym);
        float dl[2] = { 8.0f, 6.0f };
        juce::PathStrokeType(1.2f).createDashedStroke(dash, dash, dl, 2);
        g.fillPath(dash);
        g.setFont(F.ui(14.0f));
        g.drawText("CUTOFF (THE SLIDERS)", juce::Rectangle<float>(p.getRight() - 220, ym - 20, 216, 16), juce::Justification::centredRight);
        g.setColour(DIM.withAlpha(0.5f));
        g.drawText("+5", juce::Rectangle<float>(p.getX() - 22, p.getY() - 8, 20, 16), juce::Justification::centredRight);
        g.drawText("-5", juce::Rectangle<float>(p.getX() - 22, p.getBottom() - 8, 20, 16), juce::Justification::centredRight);
    }
    /* the shape: the attack straight, the decay and release curved */
    juce::Path s;
    s.startNewSubPath(h[0].p);
    s.lineTo(h[1].p);
    auto curveTo = [&](juce::Point<float> a, juce::Point<float> b) {
        for (int i = 1; i <= 24; i++) {
            float t = (float)i / 24.0f, e = 1.0f - std::exp(-4.0f * t);
            s.lineTo(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * e / (1.0f - std::exp(-4.0f)));
        }
    };
    curveTo(h[1].p, h[2].p);
    s.lineTo(h[3].p);
    curveTo(h[3].p, h[4].p);
    juce::Path fill = s;
    float base = isFilter ? p.getCentreY() : p.getBottom();
    fill.lineTo(h[4].p.x, base); fill.lineTo(h[0].p.x, base); fill.closeSubPath();
    g.setColour(c.withAlpha(0.13f)); g.fillPath(fill);
    g.setColour(c); g.strokePath(s, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    /* the key: held, let go */
    g.setColour(DIM.withAlpha(0.5f)); g.setFont(F.ui(14.0f));
    g.drawText("KEY DOWN", juce::Rectangle<float>(h[0].p.x, p.getBottom() + 6, 120, 16), juce::Justification::left);
    g.drawText("KEY UP", juce::Rectangle<float>(h[3].p.x - 4, p.getBottom() + 6, 120, 16), juce::Justification::left);
    g.drawLine(h[3].p.x, p.getY(), h[3].p.x, p.getBottom() + 4, 1.0f);
    for (size_t k = 0; k < h.size(); k++) {
        if (h[k].px < 0 && h[k].py < 0) continue;
        float r = hover == (int)k || drag == (int)k ? 11.0f : 8.0f;
        g.setColour(BG); g.fillEllipse(h[k].p.x - r - 3, h[k].p.y - r - 3, (r + 3) * 2, (r + 3) * 2);
        g.setColour(c); g.fillEllipse(h[k].p.x - r, h[k].p.y - r, r * 2, r * 2);
    }
}
void EnvGraph::mouseMove(const juce::MouseEvent &e)
{
    auto h = handles();
    int best = -1; float bd = 26.0f;
    for (size_t k = 0; k < h.size(); k++) {
        if (h[k].px < 0 && h[k].py < 0) continue;
        float d = e.position.getDistanceFrom(h[k].p);
        if (d < bd) { bd = d; best = (int)k; }
    }
    if (best != hover) { hover = best; repaint(); }
}
void EnvGraph::mouseDown(const juce::MouseEvent &e)
{
    mouseMove(e);
    drag = hover;
    if (drag < 0) return;
    auto h = handles()[(size_t)drag];
    if (e.mods.isPopupMenu()) { shell.showHostMenu(h.px >= 0 ? h.px : h.py); drag = -1; return; }
    startX = e.position.x; startY = e.position.y;
    startVx = h.px >= 0 ? shell.proc.value(h.px) : 0; startVy = h.py >= 0 ? shell.proc.value(h.py) : 0;
    for (int q : { h.px, h.py }) if (q >= 0) { shell.proc.param(q)->beginChangeGesture(); if (shell.layer() == EL_BOTH) shell.proc.param(q + LP_COUNT)->beginChangeGesture(); }
}
void EnvGraph::mouseDrag(const juce::MouseEvent &e)
{
    if (drag < 0) return;
    auto h = handles()[(size_t)drag];
    auto p = plot();
    auto &P = shell.proc;
    auto set = [&](int i, float nv) {
        float old = P.value(i);
        P.setValue(i, juce::jlimit(0.0f, 1.0f, nv));
        if (shell.layer() == EL_BOTH) P.setValue(i + LP_COUNT, P.value(i + LP_COUNT) + (P.value(i) - old));
        shell.touched(i);
    };
    float k = e.mods.isShiftDown() ? 0.2f : 1.0f;
    if (h.px >= 0) set(h.px, startVx + (e.position.x - startX) / (p.getWidth() * 0.23f) * k);
    if (h.py >= 0) {
        float dy = (e.position.y - startY) / (isFilter ? p.getHeight() * 0.5f : p.getHeight()) * k;
        bool il = isFilter && (h.py % LP_COUNT) == LP_IL;
        set(h.py, startVy + (il ? dy : -dy));
    }
    repaint();
}
void EnvGraph::mouseUp(const juce::MouseEvent &)
{
    if (drag < 0) return;
    auto h = handles()[(size_t)drag];
    for (int q : { h.px, h.py }) if (q >= 0) { shell.proc.param(q)->endChangeGesture(); if (shell.layer() == EL_BOTH) shell.proc.param(q + LP_COUNT)->endChangeGesture(); }
    drag = -1;
}

/* ----------------------------------------------------------------------------------- ribbon --- */
void Ribbon::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto r = getLocalBounds().toFloat().reduced(2.0f);
    juce::ColourGradient body(Colour(0xff26282e), 0, r.getY(), Colour(0xff121316), 0, r.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(r, 10.0f);
    g.setColour(EDGE); g.drawRoundedRectangle(r, 10.0f, 1.2f);
    /* its ribs */
    for (float x = r.getX() + 14; x < r.getRight() - 10; x += 9.0f) {
        g.setColour(Colour(0x10ffffff)); g.drawLine(x, r.getY() + 10, x, r.getBottom() - 10, 1.0f);
    }
    float v = shell.proc.value(P_RIBBON);
    shownV = v;
    float range = DC_RIB[juce::jlimit(0, 4, (int)std::lround(shell.proc.value(P_RIB_RANGE)))];
    float x = r.getCentreX() + (v - 0.5f) * r.getWidth();
    g.setColour(C_PERF.withAlpha(0.12f)); g.fillRect(juce::Rectangle<float>(std::min(x, r.getCentreX()), r.getY() + 4, std::abs(x - r.getCentreX()), r.getHeight() - 8));
    g.setColour(C_PERF); g.fillRoundedRectangle(juce::Rectangle<float>(x - 3, r.getY() + 6, 6, r.getHeight() - 12), 3.0f);
    g.setFont(F.heading(20.0f)); g.setColour(DIM);
    g.drawText("RIBBON", r.reduced(20, 0), juce::Justification::centredLeft);
    g.setFont(F.ui(17.0f));
    juce::String st = juce::String(dc_bip(v) * range, 1) + " ST";
    g.drawText("TOUCH ANYWHERE AND SLIDE  /  +-" + juce::String((int)range) + " SEMITONES  /  " + st, r.reduced(20, 0), juce::Justification::centredRight);
}
void Ribbon::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { shell.showHostMenu(P_RIBBON); return; }
    startX = e.position.x; startV = 0.5f;
    shell.proc.param(P_RIBBON)->beginChangeGesture();
    shell.proc.setValue(P_RIBBON, 0.5f);
}
void Ribbon::mouseDrag(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    /* (the CS-80's: where one first touches is the note; sliding away bends it) */
    shell.proc.setValue(P_RIBBON, juce::jlimit(0.0f, 1.0f, startV + (e.position.x - startX) / (float)getWidth()));
    repaint();
}
void Ribbon::mouseUp(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    shell.proc.setValue(P_RIBBON, 0.5f);
    shell.proc.param(P_RIBBON)->endChangeGesture();
    repaint();
}

/* ------------------------------------------------------------------------------------ STUDIO --- */
StudioView::StudioView(Shell &s) : shell(s)
{
    setSize(Shell::W, Shell::H);
    build();
}

SKnob *StudioView::knob(std::function<int()> t, const juce::String &label, float cx, float cy, float d, Colour c, bool layer)
{
    auto *k = new SKnob(shell, std::move(t), label, c, d);
    k->linked = layer;
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
    float w = std::max(d + 40.0f, 116.0f);
    k->setBounds((int)std::lround(cx - w * 0.5f), (int)std::lround(cy - d * 0.5f - 8.0f), (int)w, (int)(d + 60.0f));
    return k;
}
SChoice *StudioView::choice(std::function<int()> t, const juce::String &label, juce::StringArray names, juce::Rectangle<float> r, Colour c, bool layer)
{
    auto *k = new SChoice(shell, std::move(t), label, std::move(names), c);
    k->linked = layer;
    owned.emplace_back(k); addAndMakeVisible(k); controls.push_back(k);
    k->setBounds(r.toNearestInt());
    if (label.isNotEmpty()) labels.push_back({ r.withY(r.getY() - 24.0f).withHeight(20.0f), label, 16.0f, DIM, 0 });
    return k;
}
juce::Component *StudioView::button(const juce::String &text, juce::Rectangle<float> r, std::function<void()> f)
{
    auto *b = new FlatButton(text, std::move(f));
    owned.emplace_back(b); addAndMakeVisible(b);
    b->setBounds(r.toNearestInt());
    return b;
}

void StudioView::build()
{
    auto G = [](int p) { return [p] { return p; }; };
    auto L = [this](int p) { return [this, p] { return shell.lp(p); }; };
    const float KD = 64.0f;

    /* ---- the bar ---- */
    presetBox = { 360, 18, 620, 62 };
    button("<", { 360, 18, 62, 62 }, [this] { shell.stepPatch(-1); });
    button(">", { 918, 18, 62, 62 }, [this] { shell.stepPatch(1); });
    choice(G(P_EDIT_LAYER), {}, { "LAYER I", "LAYER II", "I + II" }, { 1010, 18, 420, 62 }, C_PERF);
    choice(G(P_TOUCH), {}, { "CHANNEL", "LAST", "SWELL", "MPE" }, { 1460, 18, 440, 62 }, C_TOUCH);
    labels.push_back({ { 1460, 82, 440, 18 }, "PRESSURE FROM", 14.0f, DIM, 1 });
    labels.push_back({ { 1010, 82, 420, 18 }, "THE LAYER THESE CONTROLS MOVE", 14.0f, DIM, 1 });
    button("MENU", { 1926, 18, 120, 62 }, [this] { shell.settingsMenu(this); });
    button("WRITE", { 2056, 18, 120, 62 }, [this] { shell.startWrite(this); });
    button("PANEL", { 2186, 18, 190, 62 }, [this] { shell.setView(0); });

    /* ---- OSCILLATOR ---- */
    cards.push_back({ { 24, 116, 616, 320 }, "OSCILLATOR", C_OSC });
    choice(L(LP_SAW), {}, { "SAW" }, { 48, 166, 130, 52 }, C_OSC, true);
    choice(L(LP_SQUARE), {}, { "PULSE" }, { 190, 166, 130, 52 }, C_OSC, true);
    {
        auto *f = choice([this] { return shell.layer() == EL_II ? P_FEET2 : P_FEET1; }, {}, { "16'", "8'", "5 1/3'", "4'", "2 2/3'", "2'" },
                         { 340, 166, 280, 52 }, C_OSC);
        (void)f;
        labels.push_back({ { 340, 220, 280, 18 }, "FEET", 14.0f, DIM, 1 });
    }
    knob(L(LP_PW), "PW", 96, 290, KD, C_OSC, true);
    knob(L(LP_PWM), "PWM", 222, 290, KD, C_OSC, true);
    knob(L(LP_PWM_SPEED), "PWM SPEED", 348, 290, KD, C_OSC, true);
    knob(L(LP_NOISE), "NOISE", 474, 290, KD, C_OSC, true);
    knob(G(P_DETUNE), "DETUNE II", 588, 290, 52, C_OSC, false);

    /* ---- FILTERS ---- */
    cards.push_back({ { 660, 116, 1200, 320 }, "FILTERS  /  HPF > LPF", C_FLT });
    fg = new FilterGraph(shell);
    owned.emplace_back(fg); addAndMakeVisible(fg);
    fg->setBounds(680, 156, 860, 264);
    knob(L(LP_HPF), "HPF", 1620, 216, KD, C_OSC, true);
    knob(L(LP_RESH), "RES H", 1770, 216, KD, C_TOUCH, true);
    knob(L(LP_LPF), "LPF", 1620, 350, KD, C_FLT, true);
    knob(L(LP_RESL), "RES L", 1770, 350, KD, C_TOUCH, true);

    /* ---- FILTER ENVELOPE ---- */
    cards.push_back({ { 24, 456, 916, 320 }, "FILTER ENVELOPE  /  IL  AL  A  D  R", C_ENV });
    feg = new EnvGraph(shell, true);
    owned.emplace_back(feg); addAndMakeVisible(feg);
    feg->setBounds(44, 496, 560, 264);
    knob(L(LP_IL), "IL", 670, 546, 56, C_ENV, true);
    knob(L(LP_AL), "AL", 790, 546, 56, C_ENV, true);
    knob(L(LP_FA), "A", 640, 680, 52, C_ENV, true);
    knob(L(LP_FD), "D", 750, 680, 52, C_ENV, true);
    knob(L(LP_FR), "R", 860, 680, 52, C_ENV, true);

    /* ---- VCA ---- */
    cards.push_back({ { 960, 456, 900, 320 }, "VCA  /  SINE, LEVEL", C_VCA });
    aeg = new EnvGraph(shell, false);
    owned.emplace_back(aeg); addAndMakeVisible(aeg);
    aeg->setBounds(980, 496, 460, 264);
    knob(L(LP_A), "A", 1500, 546, 52, C_VCA, true);
    knob(L(LP_D), "D", 1610, 546, 52, C_VCA, true);
    knob(L(LP_S), "S", 1720, 546, 52, C_VCA, true);
    knob(L(LP_R), "R", 1820, 546, 52, C_VCA, true);
    knob(L(LP_VCF_LEVEL), "VCF LEVEL", 1530, 680, 52, C_FLT, true);
    knob(L(LP_SINE), "SINE", 1660, 680, 52, C_OSC, true);
    knob(L(LP_LEVEL), "LEVEL", 1790, 680, 52, C_PERF, true);

    /* ---- TOUCH ---- */
    cards.push_back({ { 24, 796, 1076, 304 }, "TOUCH RESPONSE", C_TOUCH });
    {
        const float x0 = 210, cw = 116, r1 = 896, r2 = 1016;
        const char *cols[5] = { "BRILLIANCE", "LEVEL", "BEND / LFO SPEED", "VIBRATO", "WAH" };
        for (int c = 0; c < 5; c++) labels.push_back({ { x0 + cw * (float)c - cw * 0.5f, 834, cw, 20 }, cols[c], 15.0f, DIM, 1 });
        labels.push_back({ { 44, r1 - 12, 140, 24 }, "VELOCITY", 19.0f, TXT, 0 });
        labels.push_back({ { 44, r2 - 12, 140, 24 }, "PRESSURE", 19.0f, TXT, 0 });
        labels.push_back({ { 44, r1 + 10, 160, 18 }, "(INITIAL)", 14.0f, DIM, 0 });
        labels.push_back({ { 44, r2 + 10, 160, 18 }, "(AFTER)", 14.0f, DIM, 0 });
        knob(L(LP_IBRIL), "", x0, r1, 50, C_FLT, true);
        knob(L(LP_ILEVEL), "", x0 + cw, r1, 50, C_VCA, true);
        knob(G(P_TR_PBEND), "", x0 + cw * 2, r1, 50, C_OSC, false);
        knob(L(LP_ABRIL), "", x0, r2, 50, C_FLT, true);
        knob(L(LP_ALEVEL), "", x0 + cw, r2, 50, C_VCA, true);
        knob(G(P_TR_SPEED), "", x0 + cw * 2, r2, 50, C_LFO, false);
        knob(G(P_TR_VCO), "", x0 + cw * 3, r2, 50, C_LFO, false);
        knob(G(P_TR_VCF), "", x0 + cw * 4, r2, 50, C_LFO, false);
        /* SWELL */
        labels.push_back({ { 820, 834, 260, 20 }, "SWELL", 17.0f, C_TOUCH, 1 });
        knob(G(P_SWELL_TIME), "TIME", 880, 920, 56, C_TOUCH, false);
        knob(G(P_SWELL_DEPTH), "DEPTH", 1010, 920, 56, C_TOUCH, false);
        labels.push_back({ { 800, 1030, 290, 18 }, "PRESSURE MADE BY HOLDING A KEY", 13.5f, DIM, 1 });
        labels.push_back({ { 800, 1050, 290, 18 }, "(PRESSURE FROM: SWELL)", 13.5f, DIM, 1 });
    }

    /* ---- SUB OSCILLATOR ---- */
    cards.push_back({ { 1120, 796, 450, 304 }, "SUB OSCILLATOR", C_LFO });
    choice(G(P_LFO_WAVE), {}, { "~sine", "~saw", "~ramp", "~square", "RND", "EXT" }, { 1140, 846, 410, 50 }, C_LFO);
    knob(G(P_LFO_SPEED), "SPEED", 1190, 980, 50, C_LFO, false);
    knob(G(P_LFO_VCO), "VCO", 1290, 980, 50, C_LFO, false);
    knob(G(P_LFO_VCF), "VCF", 1390, 980, 50, C_LFO, false);
    knob(G(P_LFO_VCA), "VCA", 1490, 980, 50, C_LFO, false);

    /* ---- GLIDE, SUSTAIN, VOICES ---- */
    cards.push_back({ { 1590, 796, 270, 304 }, "GLIDE  /  VOICES", C_GLIDE });
    knob(G(P_PORTA), "GLIDE", 1660, 880, 50, C_GLIDE, false);
    knob(G(P_SUSTAIN), "SUSTAIN", 1790, 880, 50, C_GLIDE, false);
    choice(G(P_GLISS), {}, { "PORTA", "GLISS" }, { 1610, 966, 230, 40 }, C_GLIDE);
    choice(G(P_VMODE), {}, { "POLY", "MONO", "UNI" }, { 1610, 1012, 230, 40 }, C_GLIDE);
    choice(G(P_PLAYBACK), {}, { "SUST I", "SUST II" }, { 1610, 1058, 230, 36 }, C_GLIDE);

    /* ---- PERFORMANCE, the expander ---- */
    cards.push_back({ { 1880, 116, 496, 984 }, "PERFORMANCE", C_PERF });
    {
        float cx = 1990;
        auto big = [&](int p, const char *n, float y, Colour c) { auto *k = knob(G(p), n, cx, y, 104, c, false); k->big = true; return k; };
        big(P_BRIL, "BRILLIANCE", 236, C_FLT);
        big(P_RESO, "RESONANCE", 418, C_TOUCH);
        auto *mix = big(P_MIX, "MIX I / II", 600, C_PERF);
        mix->valueText = [this] { float v = shell.proc.value(P_MIX); return "I " + juce::String((int)std::lround(std::min(1.0f, 2 * (1 - v)) * 100)) + "  II " + juce::String((int)std::lround(std::min(1.0f, 2 * v) * 100)); };
        big(P_DRIFT, "DRIFT", 782, C_OSC);
        big(P_SP_MIX, "SPACE", 964, C_FX);
        /* the voices, the expander */
        voicesBox = { 2110, 170, 246, 60 };
        labels.push_back({ { 2110, 146, 246, 18 }, "VOICES", 14.0f, DIM, 1 });
        float x2 = 2235;
        choice(G(P_SPACE), {}, { "SPACE 224" }, { 2120, 270, 230, 46 }, C_FX);
        knob(G(P_SP_SIZE), "SIZE", x2 - 60, 380, 48, C_FX, false);
        knob(G(P_SP_DECAY), "DECAY", x2 + 60, 380, 48, C_FX, false);
        knob(G(P_SP_DAMP), "DAMP", x2 - 60, 494, 48, C_FX, false);
        knob(G(P_SP_PRE), "PRE", x2 + 60, 494, 48, C_FX, false);
        choice(G(P_CHORUS), {}, { "CHORUS" }, { 2120, 586, 230, 46 }, C_FX);
        knob(G(P_CH_SPEED), "SPEED", x2 - 60, 690, 48, C_FX, false);
        knob(G(P_CH_DEPTH), "DEPTH", x2 + 60, 690, 48, C_FX, false);
        choice(G(P_TREM), {}, { "TREMOLO" }, { 2120, 782, 230, 46 }, C_FX);
        knob(G(P_TREM_SPEED), "SPEED", x2 - 60, 886, 48, C_FX, false);
        knob(G(P_TREM_DEPTH), "DEPTH", x2 + 60, 886, 48, C_FX, false);
        knob(G(P_RING), "RING MOD", x2 - 60, 1000, 48, C_TOUCH, false);
        knob(G(P_RING_SPEED), "RING SPEED", x2 + 60, 1000, 48, C_TOUCH, false);
    }

    /* ---- the ribbon ---- */
    ribbon = new Ribbon(shell);
    owned.emplace_back(ribbon); addAndMakeVisible(ribbon);
    ribbon->setBounds(24, 1120, 2352, 100);
}

void StudioView::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto &P = shell.proc;
    g.fillAll(BG);
    /* a little depth: light from the top */
    g.setGradientFill(juce::ColourGradient(Colour(0x0cffffff), 0, 0, Colour(0x00ffffff), 0, 400, false));
    g.fillRect(getLocalBounds());
    /* the bar */
    g.setFont(F.logo(48.0f)); g.setColour(TXT);
    g.drawText("DR34MLESS", juce::Rectangle<float>(28, 14, 300, 50), juce::Justification::centredLeft);
    g.setFont(F.heading(15.0f)); g.setColour(DIM);
    g.drawText("STUDIO  /  SWTDR34MZ", juce::Rectangle<float>(30, 62, 300, 20), juce::Justification::centredLeft);
    {
        auto r = presetBox.withTrimmedLeft(70).withTrimmedRight(70);
        g.setColour(CARD2); g.fillRoundedRectangle(r, 8.0f);
        g.setColour(EDGE); g.drawRoundedRectangle(r, 8.0f, 1.2f);
        int prog = P.getCurrentProgram();
        g.setFont(F.ui(15.0f)); g.setColour(DIM);
        juce::String cat = prog < DD_NPRESETS ? juce::String(DD_PRESETS[prog].category) : "USER";
        g.drawText(cat, r.reduced(16, 6), juce::Justification::topLeft);
        g.setFont(F.heading(30.0f)); g.setColour(TXT);
        g.drawText(P.getProgramName(prog), r.reduced(16, 4).withTrimmedTop(14), juce::Justification::centredLeft);
        g.setFont(F.ui(15.0f)); g.setColour(DIM);
        g.drawText(juce::String(prog < DD_NPRESETS ? prog : prog - DD_NPRESETS + 1).paddedLeft('0', 3), r.reduced(16, 6), juce::Justification::topRight);
    }
    /* the line under the bar: what was moved last */
    if (flash.isNotEmpty() && juce::Time::getMillisecondCounter() - flashAt < 2500) {
        g.setFont(F.ui(17.0f)); g.setColour(C_ENV);
        g.drawText(flash, juce::Rectangle<float>(430, 84, 480, 22), juce::Justification::centred);
    }
    /* the cards */
    for (auto &c : cards) {
        g.setColour(CARD); g.fillRoundedRectangle(c.r, 14.0f);
        g.setColour(EDGE); g.drawRoundedRectangle(c.r, 14.0f, 1.2f);
        g.setColour(c.c); g.fillRoundedRectangle(juce::Rectangle<float>(c.r.getX() + 18, c.r.getY() + 14, 4, 18), 2.0f);
        g.setFont(F.heading(19.0f)); g.setColour(TXT);
        g.drawText(c.title, juce::Rectangle<float>(c.r.getX() + 30, c.r.getY() + 10, c.r.getWidth() - 40, 26), juce::Justification::centredLeft);
        /* the layer these controls move */
        if (c.title.startsWith("OSC") || c.title.startsWith("FILT") || c.title.startsWith("VCA") || c.title.startsWith("TOUCH")) {
            int l = shell.layer();
            juce::String t = l == EL_I ? "LAYER I" : l == EL_II ? "LAYER II" : "I + II";
            g.setFont(F.heading(15.0f)); g.setColour(l == EL_BOTH ? C_ENV : DIM);
            g.drawText(t, juce::Rectangle<float>(c.r.getRight() - 150, c.r.getY() + 12, 132, 22), juce::Justification::centredRight);
        }
    }
    for (auto &l : labels) {
        g.setFont(l.size >= 17.0f ? F.heading(l.size) : F.ui(l.size)); g.setColour(l.c);
        g.drawText(l.s, l.r, l.just == 1 ? juce::Justification::centred : juce::Justification::centredLeft);
    }
    /* the voices */
    for (int v = 0; v < DD_NVOICE; v++) {
        float lv = P.voiceMeter[v].load();
        auto r = juce::Rectangle<float>(voicesBox.getX() + (float)v * 31.0f, voicesBox.getY() + 14, 24, 32);
        g.setColour(FAINT); g.fillRoundedRectangle(r, 5.0f);
        if (lv > 0.002f) { g.setColour(C_FLT.withAlpha(0.25f + 0.75f * juce::jlimit(0.0f, 1.0f, lv))); g.fillRoundedRectangle(r, 5.0f); }
    }
}

void StudioView::mouseDown(const juce::MouseEvent &e)
{
    if (presetBox.withTrimmedLeft(70).withTrimmedRight(70).contains(e.position)) {
        for (auto &o : owned) (void)o;
        shell.choosePatch(this);
    }
}

void StudioView::tick()
{
    for (auto *c : controls) if (c->changed()) c->repaint();
    auto &P = shell.proc;
    /* the graphs: drawn again when what they show changed */
    juce::String fsig, esig, asig;
    for (int l = 0; l < 2; l++) {
        for (int q : { LP_HPF, LP_RESH, LP_LPF, LP_RESL, LP_IL, LP_AL }) fsig << P.value(LP(l, q)) << ",";
        for (int q : { LP_IL, LP_AL, LP_FA, LP_FD, LP_FR }) esig << P.value(LP(l, q)) << ",";
        for (int q : { LP_A, LP_D, LP_S, LP_R }) asig << P.value(LP(l, q)) << ",";
    }
    fsig << P.value(P_RESO) << shell.layer(); esig << shell.layer(); asig << shell.layer();
    if (fsig != fg->sig) { fg->sig = fsig; fg->repaint(); }
    if (esig != feg->sig) { feg->sig = esig; feg->repaint(); }
    if (asig != aeg->sig) { aeg->sig = asig; aeg->repaint(); }
    if (P.value(P_RIBBON) != ribbon->shownV) ribbon->repaint();
    int prog = P.getCurrentProgram();
    int vs = 0;
    for (int v = 0; v < DD_NVOICE; v++) vs = vs * 3 + (P.voiceMeter[v].load() > 0.002f ? 1 + (P.voiceMeter[v].load() > 0.4f) : 0);
    static juce::uint32 lastFlash = 0;
    bool flashChange = flashAt != lastFlash || (flash.isNotEmpty() && juce::Time::getMillisecondCounter() - flashAt > 2500 && juce::Time::getMillisecondCounter() - flashAt < 2600);
    if (prog != shownProgram || vs != shownVoices || flashChange) {
        shownProgram = prog; shownVoices = vs; lastFlash = flashAt;
        repaint(0, 0, Shell::W, 112);
        repaint(voicesBox.toNearestInt().expanded(4));
    }
    /* the layer changed: every card's corner, every control */
    static int lastLayer = -1;
    if (shell.layer() != lastLayer) { lastLayer = shell.layer(); repaint(); }
}
