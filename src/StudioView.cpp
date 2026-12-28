/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* STUDIO: the same synth, made for a mouse - and for the night it was made for. Behind smoked glass the city: haze lit
 * amber from the left and cold cyan from the right, towers with their windows, more far off in the haze, rain, the grain of
 * film. On the glass the instrument, its parts in panels with HUD corners: the filters and the envelopes on phosphor
 * screens (a fine grid, scan lines, each curve glowing), knobs machined round a dark glass centre with a light that
 * runs round their scale, the live signal on its own screen, the voices as eight lamps, the ribbon along the bottom.
 * Everything drawn as vectors at the screen's own resolution.
 *
 * What it does: one layer at a time (LAYER I, LAYER II) or both together (I + II: every layer control moves both,
 * each keeping its distance - the second layer's place a thin inner ring). The filters as a curve (drag a point
 * sideways for the cutoff, up and down for the resonance; the amber band: where the filter envelope takes them), the
 * IL/AL filter envelope and the VCA's ADSR as shapes to drag, the touch response as one matrix, SWELL, the sub
 * oscillator, the glide; on the right the five knobs one plays with and the expander; the RIBBON (touch anywhere and
 * slide: the old ribbons' way). */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "curves.h"
#include <cmath>
#include "../common/SwtdPicture.h"

using namespace dd_ui;
using juce::Colour;

namespace {
constexpr float PI = 3.14159265f;
const Colour TXT(0xffe6ecf2), DIM(0xff7a8592), GLASS(0xb80b0f15), GLASS2(0xc80e131a), EDGE(0xff222a33), WHITE(0xffffffff);
const Colour C_OSC(0xffdfe8f2), C_FLT(0xff3fe0ff), C_ENV(0xffffb347), C_VCA(0xff8fb8ff), C_TOUCH(0xffff4f6d), C_LFO(0xffb48cff),
    C_GLIDE(0xff42ffc8), C_PERF(0xfff4efe6), C_FX(0xff5ab8ff);

juce::Font mono(float h) { return juce::Font(juce::FontOptions(Fonts::get().mono).withHeight(h)).withExtraKerningFactor(0.04f); }

/* a line that glows: wide and faint under, bright and thin on top */
void glowStroke(juce::Graphics &g, const juce::Path &p, Colour c, float core, float spread = 1.0f)
{
    auto st = [&](float w) { return juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour(c.withAlpha(0.05f)); g.strokePath(p, st(core * 7.0f * spread));
    g.setColour(c.withAlpha(0.11f)); g.strokePath(p, st(core * 3.6f * spread));
    g.setColour(c.withAlpha(0.95f)); g.strokePath(p, st(core));
    g.setColour(WHITE.withAlpha(0.35f)); g.strokePath(p, st(core * 0.35f));
}
void glowText(juce::Graphics &g, const juce::String &s, juce::Rectangle<float> r, juce::Justification j, Colour c, float glow = 1.0f)
{
    for (int k = 0; k < 4; k++) {
        float o = 1.2f + (float)k * 1.4f;
        g.setColour(c.withAlpha(0.05f * glow));
        g.drawText(s, r.translated(o, 0), j); g.drawText(s, r.translated(-o, 0), j);
        g.drawText(s, r.translated(0, o), j); g.drawText(s, r.translated(0, -o), j);
    }
    g.setColour(c); g.drawText(s, r, j);
}

/* a phosphor screen: a deep teal-black, scan lines, dark at its edges; then the glass over it */
void screen(juce::Graphics &g, juce::Rectangle<float> r, Colour tint)
{
    juce::ColourGradient bg(Colour(0xff08141a).interpolatedWith(tint, 0.05f), r.getCentreX(), r.getCentreY(), Colour(0xff020507), r.getX(), r.getY(), true);
    g.setGradientFill(bg); g.fillRoundedRectangle(r, 6.0f);
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.toNearestInt());
    for (float y = r.getY() + 1.5f; y < r.getBottom(); y += 3.0f) { g.setColour(Colour(0x0affffff)); g.fillRect(r.getX(), y, r.getWidth(), 0.6f); }
    g.setColour(Colour(0x30000000)); g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 2.0f);
}
void screenGlass(juce::Graphics &g, juce::Rectangle<float> r)
{
    juce::ColourGradient sh(Colour(0x12ffffff), r.getX(), r.getY(), Colour(0x00ffffff), r.getX() + r.getWidth() * 0.35f, r.getY() + r.getHeight() * 0.6f, false);
    g.setGradientFill(sh); g.fillRoundedRectangle(r, 6.0f);
    g.setColour(Colour(0xff2a3642)); g.drawRoundedRectangle(r, 6.0f, 1.0f);
    g.setColour(Colour(0x22ffffff)); g.drawLine(r.getX() + 8, r.getY() + 0.8f, r.getRight() - 8, r.getY() + 0.8f, 0.6f);
}
void corners(juce::Graphics &g, juce::Rectangle<float> r, Colour c, float len, float th)
{
    g.setColour(c);
    auto L = [&](float x, float y, float dx, float dy) { g.drawLine(x, y, x + dx * len, y, th); g.drawLine(x, y, x, y + dy * len, th); };
    L(r.getX(), r.getY(), 1, 1); L(r.getRight(), r.getY(), -1, 1); L(r.getX(), r.getBottom(), 1, -1); L(r.getRight(), r.getBottom(), -1, -1);
}

/* a glass button */
class GlassButton : public juce::Component
{
public:
    GlassButton(juce::String t, std::function<void()> f, Colour c) : text(std::move(t)), onClick(std::move(f)), colour(c) {}
    void paint(juce::Graphics &g) override
    {
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        g.setColour(GLASS2); g.fillRoundedRectangle(r, 5.0f);
        if (hover || down) { g.setColour(colour.withAlpha(down ? 0.18f : 0.08f)); g.fillRoundedRectangle(r, 5.0f); }
        g.setColour(hover ? colour.withAlpha(0.7f) : EDGE.brighter(0.25f)); g.drawRoundedRectangle(r, 5.0f, 1.1f);
        corners(g, r.reduced(3.0f), colour.withAlpha(hover ? 0.9f : 0.45f), 6.0f, 1.2f);
        g.setFont(Fonts::get().heading(21.0f));
        if (hover) glowText(g, text, r, juce::Justification::centred, TXT, 0.8f);
        else { g.setColour(TXT.withAlpha(0.85f)); g.drawText(text, r, juce::Justification::centred); }
    }
    void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
    void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
    void mouseDown(const juce::MouseEvent &) override { down = true; repaint(); if (onClick) onClick(); }
    void mouseUp(const juce::MouseEvent &) override { down = false; repaint(); }
    juce::String text;
    std::function<void()> onClick;
    Colour colour;
    bool hover = false, down = false;
};

/* the signal: the last few milliseconds out, steadied on a rising zero crossing; the voices under it */
class Scope : public juce::Component
{
public:
    explicit Scope(DdProcessor &p) : proc(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override
    {
        auto b = getLocalBounds().toFloat();
        auto r = b.withTrimmedBottom(54.0f);
        screen(g, r, C_FLT);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(r.toNearestInt());
            for (int k = 1; k < 8; k++) { float x = r.getX() + r.getWidth() * (float)k / 8.0f; g.setColour(C_FLT.withAlpha(0.06f)); g.drawLine(x, r.getY(), x, r.getBottom(), 0.6f); }
            for (int k = 1; k < 4; k++) { float y = r.getY() + r.getHeight() * (float)k / 4.0f; g.setColour(C_FLT.withAlpha(k == 2 ? 0.14f : 0.06f)); g.drawLine(r.getX(), y, r.getRight(), y, 0.6f); }
            const int N = 400, S = DdProcessor::SCOPE;
            int at = proc.scopeAt.load();
            int start = (at - N - 600 + 2 * S) % S;
            for (int k = 0; k < 600; k++) {
                int i0 = (start + k) % S, i1 = (start + k + 1) % S;
                if (proc.scope[i0] <= 0.0f && proc.scope[i1] > 0.0f) { start = i1; break; }
            }
            float peak = 0.05f;
            for (int k = 0; k < N; k++) peak = std::max(peak, std::abs(proc.scope[(start + k) % S]));
            float gain = 0.42f / std::max(0.12f, peak);
            juce::Path p;
            for (int k = 0; k < N; k++) {
                float x = r.getX() + r.getWidth() * (float)k / (float)(N - 1);
                float y = r.getCentreY() - proc.scope[(start + k) % S] * gain * r.getHeight();
                if (!k) p.startNewSubPath(x, y); else p.lineTo(x, y);
            }
            glowStroke(g, p, C_FLT, 1.8f);
        }
        screenGlass(g, r);
        g.setFont(mono(13.0f)); g.setColour(C_FLT.withAlpha(0.7f));
        g.drawText("SIGNAL", r.reduced(10, 6), juce::Justification::topLeft);
        /* eight lamps */
        for (int v = 0; v < DD_NVOICE; v++) {
            float lv = juce::jlimit(0.0f, 1.0f, proc.voiceMeter[v].load());
            float w = (b.getWidth() - 7 * 8.0f) / 8.0f;
            juce::Rectangle<float> c(b.getX() + (float)v * (w + 8.0f), b.getBottom() - 40.0f, w, 22.0f);
            g.setColour(Colour(0xff0a0e13)); g.fillRoundedRectangle(c, 3.0f);
            g.setColour(EDGE); g.drawRoundedRectangle(c, 3.0f, 1.0f);
            if (lv > 0.002f) {
                auto lit = c.reduced(3.0f).withTrimmedRight((1.0f - lv) * (c.getWidth() - 6.0f));
                g.setColour(C_GLIDE.withAlpha(0.12f)); g.fillRoundedRectangle(c.expanded(3.0f), 5.0f);
                g.setColour(C_GLIDE.withAlpha(0.4f + 0.6f * lv)); g.fillRoundedRectangle(lit, 2.0f);
            }
            g.setFont(mono(11.0f)); g.setColour(DIM);
            g.drawText(juce::String(v + 1), juce::Rectangle<float>(c.getX(), c.getBottom() + 2, c.getWidth(), 14), juce::Justification::centred);
        }
    }
private:
    DdProcessor &proc;
};

/* the sub oscillator's lamp: it beats with it */
class LfoLamp : public juce::Component
{
public:
    explicit LfoLamp(DdProcessor &p) : proc(p) { setInterceptsMouseClicks(false, false); }
    void paint(juce::Graphics &g) override
    {
        float v = 0.5f + 0.5f * proc.lfoMeter.load();
        auto c = getLocalBounds().toFloat().getCentre();
        float r = 6.0f;
        g.setColour(C_LFO.withAlpha(0.18f * v)); g.fillEllipse(c.x - r * 2.6f, c.y - r * 2.6f, r * 5.2f, r * 5.2f);
        g.setColour(C_LFO.withAlpha(0.25f + 0.75f * v)); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
        g.setColour(WHITE.withAlpha(0.5f * v)); g.fillEllipse(c.x - r * 0.4f, c.y - r * 0.6f, r * 0.7f, r * 0.5f);
        shown = v;
    }
    float shown = -1;
private:
    DdProcessor &proc;
};

float bipolarOf(int i) { return dd_param_info(i)->kind == PK_BIPOLAR; }

/* the city behind the glass */
juce::Image makeBackdrop(float s)
{
    const int W = Shell::W, H = Shell::H;
    juce::Image img = swtd::picture(juce::Image::RGB, (int)std::lround(W * s), (int)std::lround(H * s), false);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(s));
    juce::Random rn(0xB1ADE);
    g.setGradientFill(juce::ColourGradient(Colour(0xff03050a), 0, 0, Colour(0xff0a0f18), 0, (float)H, false));
    g.fillAll();
    auto haze = [&](float x, float y, float r, Colour c) {
        juce::ColourGradient h(c, x, y, c.withAlpha(0.0f), x + r, y, true);
        g.setGradientFill(h); g.fillEllipse(x - r, y - r * 0.55f, r * 2, r * 1.1f);
    };
    haze(260, 1180, 1100, Colour(0x50ff7a1e));      /* the refinery fires */
    haze(2250, 140, 1200, Colour(0x3a1ec8ff));      /* cold light from the towers */
    haze(1500, 1260, 900, Colour(0x26ff2f7a));      /* neon somewhere below */
    haze(1100, 650, 1400, Colour(0x14406080));
    auto towers = [&](float base, float maxH, Colour body, float lit, int seed) {
        juce::Random r2(seed);
        float x = -20;
        while (x < (float)W + 40) {
            float w = 40 + r2.nextFloat() * 120, h = maxH * (0.25f + 0.75f * r2.nextFloat() * r2.nextFloat());
            juce::Rectangle<float> t(x, base - h, w, h + 400);
            g.setColour(body); g.fillRect(t);
            if (r2.nextFloat() > 0.6f) { g.setColour(body.brighter(0.05f)); g.fillRect(t.getCentreX() - 1.5f, t.getY() - 40, 3.0f, 40.0f); }
            for (float wy = t.getY() + 8; wy < base; wy += 9.0f)
                for (float wx = t.getX() + 6; wx < t.getRight() - 6; wx += 7.0f)
                    if (r2.nextFloat() < lit) {
                        Colour wc = r2.nextFloat() > 0.3f ? Colour(0xffffc27a) : Colour(0xff8fe6ff);
                        g.setColour(wc.withAlpha(0.15f + 0.45f * r2.nextFloat())); g.fillRect(wx, wy, 2.4f, 1.6f);
                    }
            x += w + r2.nextFloat() * 30;
        }
    };
    /* far off, through the haze: a third row of towers, barely there */
    towers(1180, 860, Colour(0xff0c1018), 0.03f, 37);
    towers(1260, 620, Colour(0xff070a10), 0.05f, 11);
    towers(1300, 380, Colour(0xff05070b), 0.08f, 23);
    /* the warning lights on the roofs */
    for (auto p : { juce::Point<float>(1418, 640), juce::Point<float>(1890, 690), juce::Point<float>(2210, 610) }) {
        juce::ColourGradient f(Colour(0x70ff4a3a), p.x, p.y, Colour(0x00ff4a3a), p.x + 10, p.y, true);
        g.setGradientFill(f); g.fillEllipse(p.x - 10, p.y - 10, 20, 20);
        g.setColour(Colour(0xffff6a50)); g.fillEllipse(p.x - 1.5f, p.y - 1.5f, 3, 3);
    }
    for (int k = 0; k < 2600; k++) {
        float x = rn.nextFloat() * (float)(W + 200) - 100, y = rn.nextFloat() * (float)H, len = 18 + rn.nextFloat() * 50;
        g.setColour(Colour(0xffcfe8ff).withAlpha(0.02f + 0.05f * rn.nextFloat()));
        g.drawLine(x, y, x - len * 0.18f, y + len, 0.5f + rn.nextFloat() * 0.5f);
    }
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
        juce::Random gr(77);
        for (int y = 0; y < bd.height; y++)
            for (int x = 0; x < bd.width; x++) {
                auto c = bd.getPixelColour(x, y);
                int n = gr.nextInt(15) - 7;
                bd.setPixelColour(x, y, Colour((juce::uint8)juce::jlimit(0, 255, c.getRed() + n), (juce::uint8)juce::jlimit(0, 255, c.getGreen() + n),
                                               (juce::uint8)juce::jlimit(0, 255, c.getBlue() + n)));
            }
    }
    return img;
}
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
    float av = a0 + (a1 - a0) * f, from = bip ? 0.0f : a0;
    /* the scale: fine ticks round it, lit where the value has passed */
    int nt = big ? 49 : 33;
    for (int k = 0; k < nt; k++) {
        float t = (float)k / (float)(nt - 1), a = a0 + (a1 - a0) * t;
        bool major = k % 8 == 0;
        bool lit = bip ? (a >= std::min(from, av) && a <= std::max(from, av)) : t <= f;
        float r0 = R + 5.0f, r1 = R + (major ? 11.0f : 8.0f);
        g.setColour(lit ? colour.withAlpha(major ? 0.95f : 0.7f) : Colour(0xff3a4652).withAlpha(major ? 0.9f : 0.6f));
        g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, major ? 1.3f : 0.8f);
    }
    /* the light running round it */
    juce::Path tr; tr.addCentredArc(cx, cy, R, R, 0, a0, a1, true);
    g.setColour(Colour(0xff151b22)); g.strokePath(tr, juce::PathStrokeType(big ? 5.0f : 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs(av - from) > 0.01f) {
        juce::Path va; va.addCentredArc(cx, cy, R, R, 0, std::min(from, av), std::max(from, av), true);
        glowStroke(g, va, colour, big ? 3.2f : 2.4f);
    }
    /* both layers: the other one's place, an inner ring */
    if (linked && index() >= 0 && index() < P_MASTER) {
        int o = index() < LP_COUNT ? index() + LP_COUNT : index() - LP_COUNT;
        float m = dd_param_max(o), fo = m > 0 ? shell.proc.value(o) / m : 0;
        float ao = a0 + (a1 - a0) * fo;
        if (std::abs(ao - from) > 0.01f) {
            juce::Path oa; oa.addCentredArc(cx, cy, R - 7.0f, R - 7.0f, 0, std::min(from, ao), std::max(from, ao), true);
            g.setColour(colour.withAlpha(shell.layer() == EL_BOTH ? 0.75f : 0.28f));
            g.strokePath(oa, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    /* the body: a machined ring (fine knurling, the light on its top edge), a dark glass centre */
    float br = R - (big ? 13.0f : 10.0f);
    g.setColour(Colour(0x90000000)); g.fillEllipse(cx - br - 2, cy - br + 3, br * 2 + 4, br * 2 + 4);
    juce::ColourGradient ring(Colour(0xff5b6570), cx, cy - br, Colour(0xff13171c), cx, cy + br, false);
    g.setGradientFill(ring); g.fillEllipse(cx - br, cy - br, br * 2, br * 2);
    int knurl = big ? 90 : 60;
    for (int k = 0; k < knurl; k++) {
        float a = (float)k / (float)knurl * 2 * PI;
        float lit = 0.5f + 0.5f * std::cos(a);
        g.setColour(k % 2 ? Colour(0x30000000) : Colour::greyLevel(0.5f + 0.4f * lit).withAlpha(0.12f + 0.12f * lit));
        g.drawLine(cx + std::sin(a) * br * 0.86f, cy - std::cos(a) * br * 0.86f, cx + std::sin(a) * br * 0.99f, cy - std::cos(a) * br * 0.99f, 0.6f);
    }
    float cr = br * 0.8f;
    juce::ColourGradient cap(Colour(0xff222a33), cx, cy - cr, Colour(0xff07090c), cx, cy + cr, false);
    g.setGradientFill(cap); g.fillEllipse(cx - cr, cy - cr, cr * 2, cr * 2);
    g.setColour(Colour(0x40000000)); g.drawEllipse(cx - cr, cy - cr, cr * 2, cr * 2, 1.0f);
    juce::ColourGradient spec(Colour(0x22ffffff), cx, cy - cr, Colour(0x00ffffff), cx, cy, false);
    g.setGradientFill(spec); g.fillEllipse(cx - cr * 0.75f, cy - cr * 0.95f, cr * 1.5f, cr * 0.9f);
    g.setColour(colour.withAlpha(0.06f)); g.fillEllipse(cx - cr * 0.6f, cy - cr * 0.6f, cr * 1.2f, cr * 1.2f);
    /* its pointer: a bright line, a dot of light at its tip */
    float px = cx + std::sin(av) * cr * 0.78f, py = cy - std::cos(av) * cr * 0.78f;
    g.setColour(TXT.withAlpha(0.9f));
    g.drawLine(cx + std::sin(av) * cr * 0.3f, cy - std::cos(av) * cr * 0.3f, px, py, big ? 2.2f : 1.6f);
    g.setColour(colour.withAlpha(0.35f)); g.fillEllipse(px - 4, py - 4, 8, 8);
    g.setColour(colour); g.fillEllipse(px - 1.8f, py - 1.8f, 3.6f, 3.6f);
    if (label.isNotEmpty()) {
        g.setFont(F.heading(big ? 21.0f : 16.5f));
        g.setColour(TXT.withAlpha(0.92f));
        g.drawText(label, juce::Rectangle<float>(0, cy + R + 10.0f, (float)getWidth(), big ? 24.0f : 20.0f), juce::Justification::centred);
    }
    g.setFont(mono(big ? 15.5f : 13.0f));
    g.setColour(colour.withAlpha(0.8f).interpolatedWith(DIM, 0.35f));
    juce::String vt = valueText ? valueText() : ddValueText(index(), value());
    g.drawText(vt, juce::Rectangle<float>(0, cy + R + (label.isNotEmpty() ? (big ? 33.0f : 28.0f) : 12.0f), (float)getWidth(), 18.0f), juce::Justification::centred);
}
void SKnob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; if (valueEntry(e)) { menuClick = true; return; } startV = norm(); begin(); }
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
    if (dd_param_info(index())->kind == PK_CHOICE) { if (w.deltaY != 0) setValue(value() + ((float) swtd::wheelSteps(this, w))); }
    else setNorm(norm() + w.deltaY * 0.04f);
    end();
}

/* --------------------------------------------------------------------------------- choice --- */
SChoice::SChoice(Shell &s, std::function<int()> t, juce::String l, juce::StringArray n, Colour c)
    : Control(s, std::move(t), std::move(l)), names(std::move(n)), colour(c) {}
void SChoice::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto r = getLocalBounds().toFloat().reduced(1.5f);
    int n = names.size();
    int cur = (int)std::lround(value());
    bool toggle = n == 1;
    g.setColour(GLASS2); g.fillRoundedRectangle(r, 5.0f);
    g.setColour(EDGE.brighter(0.2f)); g.drawRoundedRectangle(r, 5.0f, 1.0f);
    for (int k = 0; k < (toggle ? 1 : n); k++) {
        auto c = vertical ? r.withHeight(r.getHeight() / (float)n).withY(r.getY() + r.getHeight() * (float)k / (float)n)
                          : r.withWidth(r.getWidth() / (float)n).withX(r.getX() + r.getWidth() * (float)k / (float)n);
        if (k > 0 && !vertical) { g.setColour(EDGE); g.drawLine(c.getX(), c.getY() + 8, c.getX(), c.getBottom() - 8, 1.0f); }
        bool on = toggle ? cur > 0 : k == cur;
        auto in = c.reduced(3.0f);
        if (on) {
            juce::ColourGradient lit(colour.withAlpha(0.05f), 0, in.getY(), colour.withAlpha(0.24f), 0, in.getBottom(), false);
            g.setGradientFill(lit); g.fillRoundedRectangle(in, 4.0f);
            juce::Path bar; bar.startNewSubPath(in.getX() + 8, in.getBottom() - 1.5f); bar.lineTo(in.getRight() - 8, in.getBottom() - 1.5f);
            glowStroke(g, bar, colour, 2.0f);
        }
        auto nm = names[k];
        Colour tc = on ? TXT : DIM;
        if (nm.startsWith("~")) {
            auto w = in.withSizeKeepingCentre(std::min(30.0f, in.getWidth() - 10), std::min(16.0f, in.getHeight() - 14)).translated(0, -2);
            juce::Path p;
            float x0 = w.getX(), x1 = w.getRight(), y0 = w.getY(), y1 = w.getBottom(), ym = w.getCentreY();
            if (nm == "~sine") for (int i = 0; i <= 24; i++) { float t = (float)i / 24.0f; float x = x0 + (x1 - x0) * t, y = ym - std::sin(t * 2 * PI) * (y1 - y0) * 0.5f; if (!i) p.startNewSubPath(x, y); else p.lineTo(x, y); }
            else if (nm == "~saw") { p.startNewSubPath(x0, y1); p.lineTo(x1, y0); p.lineTo(x1, y1); }
            else if (nm == "~ramp") { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo(x1, y1); }
            else if (nm == "~square") { p.startNewSubPath(x0, y1); p.lineTo(x0, y0); p.lineTo((x0 + x1) * 0.5f, y0); p.lineTo((x0 + x1) * 0.5f, y1); p.lineTo(x1, y1); p.lineTo(x1, y0); }
            if (on) glowStroke(g, p, colour, 1.8f, 0.6f);
            else { g.setColour(tc); g.strokePath(p, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
        } else {
            g.setFont(F.heading(n > 4 ? 16.0f : 19.0f));
            if (on) glowText(g, nm, in.translated(0, -1), juce::Justification::centred, tc, 0.6f);
            else { g.setColour(tc); g.drawText(nm, in.translated(0, -1), juce::Justification::centred); }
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
    auto &P = shell.proc;
    auto p = plot();
    auto b = getLocalBounds().toFloat();
    screen(g, b, C_FLT);
    g.setFont(mono(12.5f));
    for (float hz : { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f }) {
        float x = hz2x(hz);
        g.setColour(C_FLT.withAlpha(0.08f)); g.drawLine(x, p.getY(), x, p.getBottom(), 0.6f);
        g.setColour(C_FLT.withAlpha(0.45f));
        g.drawText(hz >= 1000 ? juce::String(hz / 1000.0f, 0) + "K" : juce::String((int)hz), juce::Rectangle<float>(x - 30, p.getBottom() + 4, 60, 16), juce::Justification::centred);
    }
    for (float hz = 30; hz < 20000; hz *= 1.25f) { float x = hz2x(hz); g.setColour(C_FLT.withAlpha(0.18f)); g.drawLine(x, p.getBottom() - 3, x, p.getBottom(), 0.5f); }
    auto y4 = [&](float db) { return p.getY() + p.getHeight() * (18.0f - db) / 60.0f; };
    for (float db : { 12.0f, 0.0f, -12.0f, -24.0f, -36.0f }) {
        g.setColour(C_FLT.withAlpha(db == 0 ? 0.2f : 0.07f)); g.drawLine(p.getX(), y4(db), p.getRight(), y4(db), 0.6f);
        g.setColour(C_FLT.withAlpha(0.4f));
        g.drawText(juce::String((int)db), juce::Rectangle<float>(p.getX() - 42, y4(db) - 8, 36, 16), juce::Justification::centredRight);
    }
    int lay = shell.layer() == EL_II ? 1 : 0;
    auto curve = [&](int l, bool fill, Colour c, float th, bool glow) {
        float hp = dc_hpf(P.value(LP(l, LP_HPF))), lpz = dc_lpf(P.value(LP(l, LP_LPF)));
        float hq = dc_q(juce::jlimit(0.0f, 1.0f, P.value(LP(l, LP_RESH)) + P.value(P_RESO))) * 0.9f, lq = dc_q(juce::jlimit(0.0f, 1.0f, P.value(LP(l, LP_RESL)) + P.value(P_RESO)));
        juce::Path path;
        for (int i = 0; i <= 360; i++) {
            float x = p.getX() + p.getWidth() * (float)i / 360.0f;
            float db = juce::jlimit(-70.0f, 20.0f, magDb(x2hz(x), hp, hq, lpz, lq));
            if (i == 0) path.startNewSubPath(x, y4(db)); else path.lineTo(x, y4(db));
        }
        if (fill) {
            juce::Path f2 = path; f2.lineTo(p.getRight(), p.getBottom()); f2.lineTo(p.getX(), p.getBottom()); f2.closeSubPath();
            g.setGradientFill(juce::ColourGradient(c.withAlpha(0.22f), 0, p.getY(), c.withAlpha(0.0f), 0, p.getBottom(), false));
            g.fillPath(f2);
        }
        if (glow) glowStroke(g, path, c, th);
        else { g.setColour(c); g.strokePath(path, juce::PathStrokeType(th)); }
    };
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(p.expanded(0, 4).toNearestInt());
        float il = dc_il(P.value(LP(lay, LP_IL))), al = dc_al(P.value(LP(lay, LP_AL)));
        float lpz = dc_lpf(P.value(LP(lay, LP_LPF)));
        float xa = hz2x(lpz * std::exp2(il)), xb = hz2x(lpz * std::exp2(al));
        g.setGradientFill(juce::ColourGradient(C_ENV.withAlpha(0.0f), xa, 0, C_ENV.withAlpha(0.1f), xb, 0, false));
        g.fillRect(juce::Rectangle<float>(xa, p.getY(), std::max(1.0f, xb - xa), p.getHeight()));
        g.setColour(C_ENV.withAlpha(0.45f));
        float dl[2] = { 4.0f, 4.0f };
        for (float x : { xa, xb }) { juce::Path d; d.startNewSubPath(x, p.getY()); d.lineTo(x, p.getBottom()); juce::PathStrokeType(0.8f).createDashedStroke(d, d, dl, 2); g.fillPath(d); }
        g.setFont(mono(12.5f));
        if (il < -0.05f) g.drawText("IL", juce::Rectangle<float>(xa + 5, p.getY() + 24, 30, 16), juce::Justification::left);
        if (al > 0.05f) g.drawText("AL", juce::Rectangle<float>(xb + 5, p.getY() + 24, 30, 16), juce::Justification::left);
        if (shell.layer() != EL_BOTH) curve(1 - lay, false, C_FLT.withAlpha(0.3f), 1.0f, false);
        else curve(1, true, C_FLT.withAlpha(0.55f), 1.4f, true);
        curve(lay, true, C_FLT, 2.2f, true);
    }
    for (int h = 0; h < 2; h++) {
        float hz = h == 0 ? dc_hpf(P.value(LP(lay, LP_HPF))) : dc_lpf(P.value(LP(lay, LP_LPF)));
        float res = P.value(LP(lay, h == 0 ? LP_RESH : LP_RESL));
        float x = juce::jlimit(p.getX(), p.getRight(), hz2x(hz)), y = y4(-3.0f + res * 18.0f);
        bool act = hover == h || drag == h;
        Colour c = h == 0 ? C_OSC : C_FLT;
        float r = act ? 12.0f : 9.0f;
        g.setColour(c.withAlpha(0.12f)); g.fillEllipse(x - r * 2.2f, y - r * 2.2f, r * 4.4f, r * 4.4f);
        g.setColour(c.withAlpha(0.5f)); g.drawEllipse(x - r - 5, y - r - 5, (r + 5) * 2, (r + 5) * 2, 0.8f);
        g.setColour(Colour(0xff05080b)); g.fillEllipse(x - r, y - r, r * 2, r * 2);
        g.setColour(c); g.drawEllipse(x - r, y - r, r * 2, r * 2, 1.6f);
        g.setFont(mono(13.0f));
        g.drawText(h == 0 ? "H" : "L", juce::Rectangle<float>(x - r, y - r, r * 2, r * 2), juce::Justification::centred);
        if (act) {
            g.setColour(c.withAlpha(0.25f)); g.drawLine(x, p.getY(), x, p.getBottom(), 0.6f);
            g.setColour(c); g.setFont(mono(13.5f));
            juce::String t = ddValueText(LP(lay, h == 0 ? LP_HPF : LP_LPF), P.value(LP(lay, h == 0 ? LP_HPF : LP_LPF))) + "  Q " + juce::String(res * 10.0f, 1);
            g.drawText(t, juce::Rectangle<float>(x + 16, y - 30, 200, 16), juce::Justification::left);
        }
    }
    g.setColour(C_FLT.withAlpha(0.5f)); g.setFont(mono(12.5f));
    g.drawText("HPF > LPF  12DB/OCT  @ C4", juce::Rectangle<float>(p.getX() + 6, p.getY() + 4, 300, 16), juce::Justification::left);
    g.drawText("DRAG: SIDEWAYS CUTOFF / UP-DOWN RESONANCE", juce::Rectangle<float>(p.getX(), p.getY() + 4.0f, p.getWidth() - 8.0f, 16), juce::Justification::centredRight);
    screenGlass(g, b);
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
        auto &P = shell.proc;
        int lay = shell.layer() == EL_II ? 1 : 0;
        float hx = hz2x(dc_hpf(P.value(LP(lay, LP_HPF)))), lx = hz2x(dc_lpf(P.value(LP(lay, LP_LPF))));
        drag = std::abs(e.position.x - hx) < std::abs(e.position.x - lx) ? 0 : 1;
    }
    int lay = shell.layer() == EL_II ? 1 : 0;
    int pc = LP(lay, drag == 0 ? LP_HPF : LP_LPF), pr = LP(lay, drag == 0 ? LP_RESH : LP_RESL);
    if (e.mods.isPopupMenu()) { shell.showHostMenu(pc); drag = -1; return; }
    for (int q : { pc, pr }) { swtd::gestureBegin(shell.proc.param(q)); if (shell.layer() == EL_BOTH) swtd::gestureBegin(shell.proc.param(q + LP_COUNT)); }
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
    for (int q : { pc, pr }) { swtd::gestureEnd(shell.proc.param(q)); if (shell.layer() == EL_BOTH) swtd::gestureEnd(shell.proc.param(q + LP_COUNT)); }
    drag = -1;
}
void FilterGraph::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    mouseMove(e);
    if (hover < 0) return;
    int lay = shell.layer() == EL_II ? 1 : 0;
    int pr = LP(lay, hover == 0 ? LP_RESH : LP_RESL);
    shell.proc.setValue(pr, shell.proc.value(pr) + w.deltaY * 0.05f);
    swtd::gestureTouch(this, shell.proc.param(pr));
    shell.touched(pr);
    repaint();
}

/* --------------------------------------------------------------------------- envelope graph --- */
juce::Rectangle<float> EnvGraph::plot() const { return getLocalBounds().toFloat().reduced(30.0f, 30.0f); }
std::vector<EnvGraph::Pt> EnvGraph::handles() const
{
    auto &P = shell.proc;
    int l = shell.layer() == EL_II ? 1 : 0;
    auto p = plot();
    float seg = p.getWidth() * 0.23f;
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
    auto p = plot();
    auto b = getLocalBounds().toFloat();
    Colour c = isFilter ? C_ENV : C_VCA;
    screen(g, b, c);
    for (int k = 0; k <= 12; k++) { float x = p.getX() + p.getWidth() * (float)k / 12.0f; g.setColour(c.withAlpha(0.06f)); g.drawLine(x, p.getY(), x, p.getBottom(), 0.6f); }
    for (int k = 0; k <= 4; k++) { float y = p.getY() + p.getHeight() * (float)k / 4.0f; g.setColour(c.withAlpha(0.06f)); g.drawLine(p.getX(), y, p.getRight(), y, 0.6f); }
    auto h = handles();
    g.setFont(mono(12.5f));
    if (isFilter) {
        float ym = p.getCentreY();
        g.setColour(C_FLT.withAlpha(0.55f));
        juce::Path dash; dash.startNewSubPath(p.getX(), ym); dash.lineTo(p.getRight(), ym);
        float dl[2] = { 6.0f, 5.0f };
        juce::PathStrokeType(1.0f).createDashedStroke(dash, dash, dl, 2);
        g.fillPath(dash);
        g.drawText("CUTOFF = THE SLIDERS", juce::Rectangle<float>(p.getRight() - 240, ym - 20, 236, 16), juce::Justification::centredRight);
        g.setColour(c.withAlpha(0.5f));
        g.drawText("+10", juce::Rectangle<float>(p.getX() - 28, p.getY() - 8, 24, 16), juce::Justification::centredRight);
        g.drawText("-5", juce::Rectangle<float>(p.getX() - 28, p.getBottom() - 8, 24, 16), juce::Justification::centredRight);
    }
    juce::Path s;
    s.startNewSubPath(h[0].p);
    s.lineTo(h[1].p);
    auto curveTo = [&](juce::Point<float> a, juce::Point<float> bb) {
        for (int i = 1; i <= 32; i++) {
            float t = (float)i / 32.0f, e = 1.0f - std::exp(-4.0f * t);
            s.lineTo(a.x + (bb.x - a.x) * t, a.y + (bb.y - a.y) * e / (1.0f - std::exp(-4.0f)));
        }
    };
    curveTo(h[1].p, h[2].p);
    s.lineTo(h[3].p);
    curveTo(h[3].p, h[4].p);
    juce::Path fill = s;
    float base = isFilter ? p.getCentreY() : p.getBottom();
    fill.lineTo(h[4].p.x, base); fill.lineTo(h[0].p.x, base); fill.closeSubPath();
    g.setGradientFill(juce::ColourGradient(c.withAlpha(0.22f), 0, p.getY(), c.withAlpha(0.02f), 0, p.getBottom(), false));
    g.fillPath(fill);
    glowStroke(g, s, c, 2.2f);
    g.setColour(c.withAlpha(0.5f));
    g.drawText("KEY DOWN", juce::Rectangle<float>(h[0].p.x, p.getBottom() + 8, 120, 16), juce::Justification::left);
    g.drawText("KEY UP", juce::Rectangle<float>(h[3].p.x + 6, p.getBottom() + 8, 120, 16), juce::Justification::left);
    g.setColour(c.withAlpha(0.3f));
    float dl[2] = { 3.0f, 3.0f };
    juce::Path ku; ku.startNewSubPath(h[3].p.x, p.getY() - 6); ku.lineTo(h[3].p.x, p.getBottom() + 6);
    juce::PathStrokeType(0.8f).createDashedStroke(ku, ku, dl, 2); g.fillPath(ku);
    const char *names[5] = { isFilter ? "IL" : "", isFilter ? "A / AL" : "A", "D", isFilter ? "" : "S", "R" };
    for (size_t k = 0; k < h.size(); k++) {
        if (h[k].px < 0 && h[k].py < 0) continue;
        bool act = hover == (int)k || drag == (int)k;
        float r = act ? 10.0f : 7.5f;
        g.setColour(c.withAlpha(0.12f)); g.fillEllipse(h[k].p.x - r * 2.2f, h[k].p.y - r * 2.2f, r * 4.4f, r * 4.4f);
        g.setColour(Colour(0xff05080b)); g.fillEllipse(h[k].p.x - r, h[k].p.y - r, r * 2, r * 2);
        g.setColour(c); g.drawEllipse(h[k].p.x - r, h[k].p.y - r, r * 2, r * 2, 1.6f);
        g.fillEllipse(h[k].p.x - 2.2f, h[k].p.y - 2.2f, 4.4f, 4.4f);
        if (act) {
            g.setFont(mono(13.0f));
            juce::String t = names[k];
            if (h[k].px >= 0) t << "  " << ddValueText(h[k].px, shell.proc.value(h[k].px));
            if (h[k].py >= 0) t << "  " << ddValueText(h[k].py, shell.proc.value(h[k].py));
            g.drawText(t, juce::Rectangle<float>(h[k].p.x + 14, h[k].p.y - 28, 260, 16), juce::Justification::left);
        }
    }
    screenGlass(g, b);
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
    for (int q : { h.px, h.py }) if (q >= 0) { swtd::gestureBegin(shell.proc.param(q)); if (shell.layer() == EL_BOTH) swtd::gestureBegin(shell.proc.param(q + LP_COUNT)); }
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
    for (int q : { h.px, h.py }) if (q >= 0) { swtd::gestureEnd(shell.proc.param(q)); if (shell.layer() == EL_BOTH) swtd::gestureEnd(shell.proc.param(q + LP_COUNT)); }
    drag = -1;
}

/* ----------------------------------------------------------------------------------- ribbon --- */
void Ribbon::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto r = getLocalBounds().toFloat().reduced(2.0f);
    g.setColour(Colour(0xe0070a0e)); g.fillRoundedRectangle(r, 8.0f);
    juce::ColourGradient sheen(Colour(0x14ffffff), 0, r.getY(), Colour(0x00ffffff), 0, r.getCentreY(), false);
    g.setGradientFill(sheen); g.fillRoundedRectangle(r, 8.0f);
    g.setColour(EDGE.brighter(0.2f)); g.drawRoundedRectangle(r, 8.0f, 1.0f);
    corners(g, r.reduced(4.0f), C_PERF.withAlpha(0.5f), 10.0f, 1.2f);
    auto strip = r.reduced(160.0f, 22.0f);
    for (float x = strip.getX(); x <= strip.getRight(); x += 6.0f) { g.setColour(Colour(0x12ffffff)); g.drawLine(x, strip.getY(), x, strip.getBottom(), 0.6f); }
    float v = shell.proc.value(P_RIBBON);
    shownV = v;
    float range = DC_RIB[juce::jlimit(0, 4, (int)std::lround(shell.proc.value(P_RIB_RANGE)))];
    for (int st = -(int)range; st <= (int)range; st++) {
        float x = strip.getCentreX() + (float)st / range * strip.getWidth() * 0.5f;
        bool oct = st % 12 == 0;
        g.setColour(C_PERF.withAlpha(oct ? 0.55f : 0.18f));
        g.drawLine(x, strip.getBottom() - (oct ? 14.0f : 7.0f), x, strip.getBottom(), oct ? 1.2f : 0.7f);
    }
    float x = strip.getCentreX() + (v - 0.5f) * strip.getWidth();
    if (std::abs(v - 0.5f) > 0.002f) {
        juce::ColourGradient trail(C_FX.withAlpha(0.0f), strip.getCentreX(), 0, C_FX.withAlpha(0.35f), x, 0, false);
        g.setGradientFill(trail);
        g.fillRect(juce::Rectangle<float>(std::min(x, strip.getCentreX()), strip.getCentreY() - 3, std::abs(x - strip.getCentreX()), 6));
    }
    juce::Path m; m.startNewSubPath(x, strip.getY() - 4); m.lineTo(x, strip.getBottom() + 4);
    glowStroke(g, m, C_PERF, 2.4f, 1.4f);
    g.setFont(F.heading(22.0f));
    glowText(g, "RIBBON", r.withWidth(150).translated(26, -10), juce::Justification::centredLeft, TXT, 0.5f);
    g.setFont(mono(13.0f)); g.setColour(DIM);
    g.drawText("TOUCH + SLIDE", r.withWidth(150).translated(26, 16), juce::Justification::centredLeft);
    float st = dc_bip(v) * range;
    g.setColour(C_FX.withAlpha(0.85f));
    g.drawText((st >= 0 ? "+" : "") + juce::String(st, 2) + " ST", juce::Rectangle<float>(r.getRight() - 150, r.getY(), 128, r.getHeight()).translated(0, -10), juce::Justification::centredRight);
    g.setColour(DIM);
    g.drawText("RANGE +-" + juce::String((int)range), juce::Rectangle<float>(r.getRight() - 150, r.getY(), 128, r.getHeight()).translated(0, 16), juce::Justification::centredRight);
}
void Ribbon::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { shell.showHostMenu(P_RIBBON); return; }
    startX = e.position.x; startV = 0.5f;
    swtd::gestureBegin(shell.proc.param(P_RIBBON));
    shell.proc.setValue(P_RIBBON, 0.5f);
}
void Ribbon::mouseDrag(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    /* (the old ribbons' way: where one first touches is the note; sliding away bends it) */
    shell.proc.setValue(P_RIBBON, juce::jlimit(0.0f, 1.0f, startV + (e.position.x - startX) / ((float)getWidth() - 320.0f)));
    repaint();
}
void Ribbon::mouseUp(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    shell.proc.setValue(P_RIBBON, 0.5f);
    swtd::gestureEnd(shell.proc.param(P_RIBBON));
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
    k->setBounds((int)std::lround(cx - w * 0.5f), (int)std::lround(cy - d * 0.5f - 8.0f), (int)w, (int)(d + 66.0f));
    return k;
}
/* LOW SPLIT's SPLIT POINT: shows the key; a click arms it (the next key played), the wheel moves it one key */
class SplitPoint : public juce::Component
{
public:
    explicit SplitPoint(Shell &s) : shell(s) {}
    void paint(juce::Graphics &g) override
    {
        auto &F = Fonts::get();
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        bool learn = shell.proc.splitLearn.load(), off = (int)std::lround(shell.proc.value(P_SPLIT)) == SP_OFF;
        g.setColour(GLASS2); g.fillRoundedRectangle(r, 5.0f);
        g.setColour(EDGE.brighter(0.2f)); g.drawRoundedRectangle(r, 5.0f, 1.0f);
        if (learn) {
            auto in = r.reduced(3.0f);
            g.setGradientFill(juce::ColourGradient(C_PERF.withAlpha(0.05f), 0, in.getY(), C_PERF.withAlpha(0.24f), 0, in.getBottom(), false));
            g.fillRoundedRectangle(in, 4.0f);
        }
        char t[32] = "";
        dd_value_text(P_SPLIT_NOTE, shell.proc.value(P_SPLIT_NOTE), t, sizeof t);
        bool blink = (juce::Time::getMillisecondCounter() / 300) % 2 == 0;
        juce::String s = learn ? (blink ? juce::String("PLAY A KEY") : juce::String()) : "SPLIT  " + juce::String(t);
        g.setFont(F.label(15.0f));
        g.setColour(learn || !off ? TXT : DIM);
        g.drawText(s, r, juce::Justification::centred);
    }
    void mouseDown(const juce::MouseEvent &) override
    {
        auto &p = shell.proc;
        if (p.splitLearn.load()) p.splitLearn.store(false);
        else { if ((int)std::lround(p.value(P_SPLIT)) == SP_OFF) p.setValue(P_SPLIT, (float)SP_OCT1); p.splitLearn.store(true); }
        repaint();
    }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) override
    {
        if (w.deltaY == 0) return;
        shell.proc.setValue(P_SPLIT_NOTE, juce::jlimit(0.0f, dd_param_max(P_SPLIT_NOTE), shell.proc.value(P_SPLIT_NOTE) + ((float) swtd::wheelSteps(this, w))));
        repaint();
    }
private:
    Shell &shell;
};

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
    auto *b = new GlassButton(text, std::move(f), C_FLT);
    owned.emplace_back(b); addAndMakeVisible(b);
    b->setBounds(r.toNearestInt());
    return b;
}

void StudioView::build()
{
    auto G = [](int p) { return [p] { return p; }; };
    auto L = [this](int p) { return [this, p] { return shell.lp(p); }; };
    const float KD = 62.0f;

    /* ---- the bar ---- */
    presetBox = { 360, 18, 620, 66 };
    button("<", { 360, 18, 62, 66 }, [this] { shell.stepPatch(-1); });
    button(">", { 918, 18, 62, 66 }, [this] { shell.stepPatch(1); });
    choice(G(P_EDIT_LAYER), {}, { "LAYER I", "LAYER II", "I + II" }, { 1010, 18, 420, 66 }, C_PERF);
    choice(G(P_TOUCH), {}, { "CHANNEL", "LAST", "SWELL", "MPE" }, { 1460, 18, 440, 66 }, C_TOUCH);
    labels.push_back({ { 1460, 86, 440, 18 }, "PRESSURE FROM", 13.0f, DIM, 1 });
    labels.push_back({ { 1010, 86, 420, 18 }, "THE LAYER THESE CONTROLS MOVE", 13.0f, DIM, 1 });
    button("MENU", { 1926, 18, 120, 66 }, [this] { shell.settingsMenu(this); });
    button("WRITE", { 2056, 18, 120, 66 }, [this] { shell.startWrite(this); });
    button("PANEL", { 2186, 18, 190, 66 }, [this] { shell.setView(0); });

    /* ---- OSCILLATOR ---- */
    cards.push_back({ { 24, 116, 616, 320 }, "OSCILLATOR", C_OSC, "01 / VCO" });
    choice(L(LP_SAW), {}, { "SAW" }, { 48, 168, 130, 52 }, C_OSC, true);
    choice(L(LP_SQUARE), {}, { "PULSE" }, { 190, 168, 130, 52 }, C_OSC, true);
    choice([this] { return shell.layer() == EL_II ? P_FEET2 : P_FEET1; }, {}, { "16'", "8'", "5 1/3'", "4'", "2 2/3'", "2'" }, { 340, 168, 280, 52 }, C_OSC);
    labels.push_back({ { 340, 222, 280, 18 }, "FEET", 13.0f, DIM, 1 });
    knob(L(LP_PW), "PW", 96, 296, KD, C_OSC, true);
    knob(L(LP_PWM), "PWM", 222, 296, KD, C_OSC, true);
    knob(L(LP_PWM_SPEED), "PWM SPEED", 348, 296, KD, C_OSC, true);
    knob(L(LP_NOISE), "NOISE", 474, 296, KD, C_OSC, true);
    knob(G(P_DETUNE), "DETUNE II", 588, 296, 50, C_OSC, false);

    /* ---- FILTERS ---- */
    cards.push_back({ { 660, 116, 1200, 320 }, "FILTERS", C_FLT, "02 / HPF > LPF" });
    fg = new FilterGraph(shell);
    owned.emplace_back(fg); addAndMakeVisible(fg);
    fg->setBounds(680, 156, 860, 264);
    knob(L(LP_HPF), "HPF", 1620, 214, KD, C_OSC, true);
    knob(L(LP_RESH), "RES H", 1770, 214, KD, C_TOUCH, true);
    knob(L(LP_LPF), "LPF", 1620, 348, KD, C_FLT, true);
    knob(L(LP_RESL), "RES L", 1770, 348, KD, C_TOUCH, true);

    /* ---- FILTER ENVELOPE ---- */
    cards.push_back({ { 24, 456, 916, 320 }, "FILTER ENVELOPE", C_ENV, "03 / IL AL A D R" });
    feg = new EnvGraph(shell, true);
    owned.emplace_back(feg); addAndMakeVisible(feg);
    feg->setBounds(44, 496, 560, 264);
    knob(L(LP_IL), "IL", 670, 544, 54, C_ENV, true);
    knob(L(LP_AL), "AL", 790, 544, 54, C_ENV, true);
    knob(L(LP_FA), "A", 640, 678, 50, C_ENV, true);
    knob(L(LP_FD), "D", 750, 678, 50, C_ENV, true);
    knob(L(LP_FR), "R", 860, 678, 50, C_ENV, true);

    /* ---- VCA ---- */
    cards.push_back({ { 960, 456, 900, 320 }, "VCA", C_VCA, "04 / ADSR + SINE" });
    aeg = new EnvGraph(shell, false);
    owned.emplace_back(aeg); addAndMakeVisible(aeg);
    aeg->setBounds(980, 496, 460, 264);
    knob(L(LP_A), "A", 1500, 544, 50, C_VCA, true);
    knob(L(LP_D), "D", 1610, 544, 50, C_VCA, true);
    knob(L(LP_S), "S", 1720, 544, 50, C_VCA, true);
    knob(L(LP_R), "R", 1820, 544, 50, C_VCA, true);
    knob(L(LP_VCF_LEVEL), "VCF LEVEL", 1530, 678, 50, C_FLT, true);
    knob(L(LP_SINE), "SINE", 1660, 678, 50, C_OSC, true);
    knob(L(LP_LEVEL), "LEVEL", 1790, 678, 50, C_PERF, true);

    /* ---- TOUCH ---- */
    cards.push_back({ { 24, 796, 1076, 304 }, "TOUCH RESPONSE", C_TOUCH, "05 / VELOCITY + PRESSURE" });
    {
        const float x0 = 230, cw = 112, r1 = 892, r2 = 1010;
        const char *cols[5] = { "BRILLIANCE", "LEVEL", "BEND / SPEED", "VIBRATO", "WAH" };
        for (int c = 0; c < 5; c++) labels.push_back({ { x0 + cw * (float)c - cw * 0.5f, 836, cw, 20 }, cols[c], 14.0f, DIM, 1 });
        labels.push_back({ { 50, r1 - 14, 150, 24 }, "VELOCITY", 19.0f, TXT, 0 });
        labels.push_back({ { 50, r2 - 14, 150, 24 }, "PRESSURE", 19.0f, TXT, 0 });
        labels.push_back({ { 50, r1 + 8, 160, 18 }, "INITIAL", 13.0f, C_TOUCH, 0 });
        labels.push_back({ { 50, r2 + 8, 160, 18 }, "AFTER", 13.0f, C_TOUCH, 0 });
        knob(L(LP_IBRIL), "", x0, r1, 48, C_FLT, true);
        knob(L(LP_ILEVEL), "", x0 + cw, r1, 48, C_VCA, true);
        knob(G(P_TR_PBEND), "", x0 + cw * 2, r1, 48, C_OSC, false);
        knob(L(LP_ABRIL), "", x0, r2, 48, C_FLT, true);
        knob(L(LP_ALEVEL), "", x0 + cw, r2, 48, C_VCA, true);
        knob(G(P_TR_SPEED), "", x0 + cw * 2, r2, 48, C_LFO, false);
        knob(G(P_TR_VCO), "", x0 + cw * 3, r2, 48, C_LFO, false);
        knob(G(P_TR_VCF), "", x0 + cw * 4, r2, 48, C_LFO, false);
        labels.push_back({ { 820, 836, 260, 20 }, "SWELL", 17.0f, C_TOUCH, 1 });
        knob(G(P_SWELL_TIME), "TIME", 880, 924, 54, C_TOUCH, false);
        knob(G(P_SWELL_DEPTH), "DEPTH", 1010, 924, 54, C_TOUCH, false);
        labels.push_back({ { 800, 1036, 290, 18 }, "PRESSURE MADE BY HOLDING A KEY", 13.0f, DIM, 1 });
        labels.push_back({ { 800, 1056, 290, 18 }, "(PRESSURE FROM: SWELL)", 13.0f, DIM, 1 });
    }

    /* ---- SUB OSCILLATOR ---- */
    cards.push_back({ { 1120, 796, 450, 304 }, "SUB OSCILLATOR", C_LFO, "06 / LFO" });
    choice(G(P_LFO_WAVE), {}, { "~sine", "~saw", "~ramp", "~square", "RND", "EXT" }, { 1140, 848, 410, 52 }, C_LFO);
    knob(G(P_LFO_SPEED), "SPEED", 1190, 980, 48, C_LFO, false);
    knob(G(P_LFO_VCO), "VCO", 1290, 980, 48, C_LFO, false);
    knob(G(P_LFO_VCF), "VCF", 1390, 980, 48, C_LFO, false);
    knob(G(P_LFO_VCA), "VCA", 1490, 980, 48, C_LFO, false);
    {
        auto *lamp = new LfoLamp(shell.proc);
        owned.emplace_back(lamp); addAndMakeVisible(lamp);
        lamp->setBounds(1520, 806, 36, 36);
        lfoLamp = lamp;
    }

    /* ---- GLIDE, SUSTAIN, VOICES ---- */
    cards.push_back({ { 1590, 796, 270, 304 }, "GLIDE / VOICES", C_GLIDE, "07" });
    knob(G(P_PORTA), "GLIDE", 1660, 880, 48, C_GLIDE, false);
    knob(G(P_SUSTAIN), "SUSTAIN", 1790, 880, 48, C_GLIDE, false);
    choice(G(P_GLISS), {}, { "PORTA", "GLISS" }, { 1610, 966, 230, 40 }, C_GLIDE);
    choice(G(P_VMODE), {}, { "POLY", "MONO", "UNI" }, { 1610, 1012, 230, 40 }, C_GLIDE);
    choice(G(P_PLAYBACK), {}, { "SUST I", "SUST II" }, { 1610, 1058, 230, 36 }, C_GLIDE);

    /* ---- PERFORMANCE, the signal, the expander ---- */
    cards.push_back({ { 1880, 116, 496, 984 }, "PERFORMANCE", C_PERF, "08" });
    {
        float cx = 1990;
        auto big = [&](int p, const char *n, float y, Colour c) { auto *k = knob(G(p), n, cx, y, 100, c, false); k->big = true; return k; };
        big(P_BRIL, "BRILLIANCE", 236, C_FLT);
        big(P_RESO, "RESONANCE", 418, C_TOUCH);
        auto *mix = big(P_MIX, "MIX I / II", 600, C_PERF);
        mix->valueText = [this] { float v = shell.proc.value(P_MIX); return "I " + juce::String((int)std::lround(std::min(1.0f, 2 * (1 - v)) * 100)) + "  II " + juce::String((int)std::lround(std::min(1.0f, 2 * v) * 100)); };
        big(P_DRIFT, "DRIFT", 782, C_OSC);
        big(P_SP_MIX, "SPACE", 964, C_FX);
        auto *sc = new Scope(shell.proc);
        owned.emplace_back(sc); addAndMakeVisible(sc);
        sc->setBounds(2104, 158, 256, 160);
        scope = sc;
        float x2 = 2232;
        choice(G(P_SPACE), {}, { "SPACE" }, { 2116, 336, 232, 44 }, C_FX);
        knob(G(P_SP_SIZE), "SIZE", x2 - 58, 432, 44, C_FX, false);
        knob(G(P_SP_DECAY), "DECAY", x2 + 58, 432, 44, C_FX, false);
        knob(G(P_SP_DAMP), "DAMP", x2 - 58, 540, 44, C_FX, false);
        knob(G(P_SP_PRE), "PRE", x2 + 58, 540, 44, C_FX, false);
        choice(G(P_CHORUS), {}, { "CHORUS" }, { 2116, 626, 112, 40 }, C_FX);
        choice(G(P_TREM), {}, { "TREMOLO" }, { 2236, 626, 112, 40 }, C_FX);
        knob(G(P_CH_SPEED), "CH SPEED", x2 - 58, 720, 44, C_FX, false);
        knob(G(P_CH_DEPTH), "CH DEPTH", x2 + 58, 720, 44, C_FX, false);
        knob(G(P_TREM_SPEED), "TR SPEED", x2 - 58, 828, 44, C_FX, false);
        knob(G(P_TREM_DEPTH), "TR DEPTH", x2 + 58, 828, 44, C_FX, false);
        knob(G(P_RING), "RING MOD", x2 - 58, 926, 44, C_TOUCH, false);
        knob(G(P_RING_SPEED), "RING SPEED", x2 + 58, 926, 44, C_TOUCH, false);
        /* the synth's volume (the panel's VOLUME): no switching to the panel for it */
        knob(G(P_VOLUME), "VOLUME", x2, 1030, 44, C_PERF, false);
    }

    ribbon = new Ribbon(shell);
    owned.emplace_back(ribbon); addAndMakeVisible(ribbon);
    ribbon->setBounds(24, 1120, 1840, 100);

    /* ---- LOW SPLIT: one more voice below the split point ---- */
    cards.push_back({ { 1880, 1120, 496, 100 }, "LOW SPLIT", C_PERF, "09" });
    choice(G(P_SPLIT), {}, { "OFF", "0", "-1", "-2" }, { 1900, 1160, 248, 44 }, C_PERF);
    auto *sp = new SplitPoint(shell);
    owned.emplace_back(sp); addAndMakeVisible(sp);
    sp->setBounds(2160, 1160, 200, 44);
    splitPt = sp;
}

void StudioView::paint(juce::Graphics &g)
{
    auto &F = Fonts::get();
    auto &P = shell.proc;
    float phys = g.getInternalContext().getPhysicalPixelScaleFactor();
    float need = juce::jlimit(1.0f, 3.0f, std::ceil(phys * 2.0f) / 2.0f);
    if (!backdrop.isValid() || backdropScale < need - 0.01f) { backdrop = makeBackdrop(need); backdropScale = need; }
    g.drawImage(backdrop, juce::Rectangle<float>(0, 0, (float)Shell::W, (float)Shell::H), juce::RectanglePlacement::stretchToFit);
    /* the bar: smoked glass along the top, a cold line under it */
    g.setGradientFill(juce::ColourGradient(Colour(0xc0040608), 0, 0, Colour(0x60040608), 0, 108, false));
    g.fillRect(0.0f, 0.0f, (float)Shell::W, 108.0f);
    g.setGradientFill(juce::ColourGradient(C_FLT.withAlpha(0.35f), (float)Shell::W * 0.5f, 0, C_FLT.withAlpha(0.0f), 0, 0, true));
    g.fillRect(0.0f, 106.0f, (float)Shell::W, 1.0f);
    g.setFont(F.logo(52.0f));
    glowText(g, "DR34MLESS", juce::Rectangle<float>(28, 10, 320, 56), juce::Justification::centredLeft, TXT, 1.0f);
    g.setFont(mono(13.0f)); g.setColour(C_FLT.withAlpha(0.7f));
    g.drawText("DUAL-LAYER POLY SYNTH // STUDIO", juce::Rectangle<float>(30, 64, 320, 18), juce::Justification::centredLeft);
    {
        /* the patch: an amber vacuum-fluorescent display */
        auto r = presetBox.withTrimmedLeft(70).withTrimmedRight(70);
        g.setColour(Colour(0xf0080502)); g.fillRoundedRectangle(r, 5.0f);
        g.setColour(Colour(0xff3a2a14)); g.drawRoundedRectangle(r, 5.0f, 1.0f);
        {
            juce::Graphics::ScopedSaveState ss(g);
            g.reduceClipRegion(r.toNearestInt());
            for (float y = r.getY() + 1.5f; y < r.getBottom(); y += 3.0f) { g.setColour(Colour(0x08ffb347)); g.fillRect(r.getX(), y, r.getWidth(), 0.6f); }
        }
        int prog = P.currentPatch();
        juce::String cat = prog < DD_NPRESETS ? juce::String(DD_PRESETS[prog].category) : "USER";
        g.setFont(mono(13.0f));
        g.setColour(C_ENV.withAlpha(0.6f));
        g.drawText(cat, r.reduced(14, 7), juce::Justification::topLeft);
        g.drawText((prog < DD_NPRESETS ? "F" : "U") + juce::String(prog < DD_NPRESETS ? prog : prog - DD_NPRESETS + 1).paddedLeft('0', 3), r.reduced(14, 7), juce::Justification::topRight);
        g.setFont(F.heading(32.0f));
        glowText(g, P.currentName(), r.reduced(14, 4).withTrimmedTop(16), juce::Justification::centredLeft, C_ENV, 1.4f);
        corners(g, r.reduced(3.0f), C_ENV.withAlpha(0.5f), 7.0f, 1.0f);
    }
    if (flash.isNotEmpty() && juce::Time::getMillisecondCounter() - flashAt < 2500) {
        g.setFont(mono(14.0f)); g.setColour(C_ENV.withAlpha(0.9f));
        g.drawText(flash.toUpperCase(), juce::Rectangle<float>(430, 86, 480, 18), juce::Justification::centred);
    }
    /* the panels: smoked glass, a hairline edge lit from the top, HUD corners, a code */
    int l = shell.layer();
    for (auto &c : cards) {
        g.setColour(Colour(0x60000000)); g.fillRoundedRectangle(c.r.translated(0, 6).expanded(2), 10.0f);
        juce::ColourGradient fill(GLASS2, 0, c.r.getY(), GLASS, 0, c.r.getBottom(), false);
        g.setGradientFill(fill); g.fillRoundedRectangle(c.r, 8.0f);
        juce::ColourGradient edge(c.c.withAlpha(0.35f), c.r.getX(), c.r.getY(), EDGE.withAlpha(0.8f), c.r.getX() + 300, c.r.getY() + 200, false);
        g.setGradientFill(edge); g.drawRoundedRectangle(c.r, 8.0f, 1.0f);
        g.setColour(Colour(0x14ffffff)); g.drawLine(c.r.getX() + 10, c.r.getY() + 1.2f, c.r.getRight() - 10, c.r.getY() + 1.2f, 0.7f);
        corners(g, c.r.reduced(6.0f), c.c.withAlpha(0.7f), 14.0f, 1.4f);
        juce::Path bar; bar.startNewSubPath(c.r.getX() + 22, c.r.getY() + 16); bar.lineTo(c.r.getX() + 22, c.r.getY() + 34);
        glowStroke(g, bar, c.c, 2.4f);
        g.setFont(F.heading(20.0f));
        g.setColour(TXT);
        g.drawText(c.title, juce::Rectangle<float>(c.r.getX() + 34, c.r.getY() + 12, c.r.getWidth() - 40, 26), juce::Justification::centredLeft);
        float tw = juce::GlyphArrangement::getStringWidth(F.heading(20.0f), c.title);
        g.setFont(mono(12.5f)); g.setColour(c.c.withAlpha(0.55f));
        g.drawText(c.code, juce::Rectangle<float>(c.r.getX() + 46 + tw, c.r.getY() + 14, 260, 22), juce::Justification::centredLeft);
        if (c.title.startsWith("OSC") || c.title.startsWith("FILT") || c.title.startsWith("VCA") || c.title.startsWith("TOUCH")) {
            juce::String t = l == EL_I ? "LAYER I" : l == EL_II ? "LAYER II" : "I + II";
            g.setFont(mono(13.0f));
            if (l == EL_BOTH) glowText(g, t, juce::Rectangle<float>(c.r.getRight() - 160, c.r.getY() + 12, 136, 24), juce::Justification::centredRight, C_ENV, 0.8f);
            else { g.setColour(DIM); g.drawText(t, juce::Rectangle<float>(c.r.getRight() - 160, c.r.getY() + 12, 136, 24), juce::Justification::centredRight); }
        }
    }
    for (auto &lb : labels) {
        g.setFont(lb.size >= 17.0f ? F.heading(lb.size) : mono(lb.size));
        g.setColour(lb.c);
        g.drawText(lb.s, lb.r, lb.just == 1 ? juce::Justification::centred : juce::Justification::centredLeft);
    }
}

void StudioView::mouseDown(const juce::MouseEvent &e)
{
    if (presetBox.withTrimmedLeft(70).withTrimmedRight(70).contains(e.position)) shell.choosePatch(this, presetBox.toNearestInt());
}

void StudioView::tick()
{
    for (auto *c : controls) if (c->changed()) c->repaint();
    auto &P = shell.proc;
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
    if (std::abs(P.value(P_RIBBON) - ribbon->shownV) > 1e-6f) ribbon->repaint();
    {
        juce::String sig; sig << P.value(P_SPLIT) << "," << P.value(P_SPLIT_NOTE) << ",";
        if (P.splitLearn.load()) sig << (int)((juce::Time::getMillisecondCounter() / 300) % 2);
        if (sig != splitSig) { splitSig = sig; splitPt->repaint(); }
    }
    /* the live parts: the signal while something sounds, the sub oscillator's lamp */
    if (scope && (P.voices.load() > 0 || P.meter.load() > 0.0005f)) scope->repaint();
    if (lfoLamp) {
        auto *lamp = static_cast<LfoLamp *>(lfoLamp);
        if (std::abs(0.5f + 0.5f * P.lfoMeter.load() - lamp->shown) > 0.02f) lamp->repaint();
    }
    int prog = P.currentPatch();
    static juce::uint32 lastFlash = 0;
    juce::uint32 now = juce::Time::getMillisecondCounter();
    bool flashChange = flashAt != lastFlash || (flash.isNotEmpty() && now - flashAt > 2500 && now - flashAt < 2600);
    if (prog != shownProgram || flashChange) {
        shownProgram = prog; lastFlash = flashAt;
        repaint(0, 0, Shell::W, 110);
    }
    static int lastLayer = -1;
    if (shell.layer() != lastLayer) { lastLayer = shell.layer(); repaint(); }
}
