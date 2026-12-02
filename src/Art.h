/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The panel's materials, drawn once and kept as images at the resolution the screen needs (the window's size times
 * the display's own scale, up to 3 pixels a unit): the panel's gunmetal powder coat (its fine grain lit pixel by
 * pixel by a desk lamp standing over the top right - its reflection shows only where the coat is smoother,
 * fingerprints show in it as oil does, dust lies on it), the black aluminium rails, the machined slider caps (dark
 * anodised, a coloured inlay, none quite like another), their slots, the small black slide switches, screws, the
 * volume knob, the display. */
#pragma once
#include <juce_graphics/juce_graphics.h>
#include <vector>
#include <atomic>

namespace dd_art {

struct Print { juce::Point<float> at; float size, angle; juce::uint32 seed; };     /* a fingerprint */
struct Light { float lx, ly, lz, vx, vy, vz; };          /* the lamp and the eye, in panel units (z: above it) */
extern const Light LAMP;

/* the powder coat (with its dust, under every control) */
juce::Image paint(int w, int h, float scale, juce::Colour base, juce::uint32 seed, Light light,
                  const std::vector<juce::Rectangle<float>> &wear, const std::vector<Print> &prints,
                  const std::atomic<bool> *abort = nullptr, float grain = 1.0f);
/* a walnut cheek, its grain running from top to bottom; lit by the lamp (x0, y0: where it stands on the panel) */
juce::Image wood(int w, int h, float scale, juce::uint32 seed, float x0, float y0, const std::atomic<bool> *abort = nullptr);
/* a side rail: black anodised aluminium, brushed, chamfered (x0, y0: where it stands) */
juce::Image rail(int w, int h, float scale, juce::uint32 seed, float x0, float y0, const std::atomic<bool> *abort = nullptr);
void releaseCaches();

void screw(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed, bool black = true);
void recess(juce::Graphics &g, juce::Rectangle<float> r, float corner, float depth);

/* a machined slider cap (dark anodised aluminium, its inlay's colour) with its shadow: CAP_W x CAP_H units, centred
   on its place in the slot at (CAP_FX, CAP_FY); lit from where it stands */
enum CapColour { CAP_AMBER, CAP_CYAN, CAP_IVORY, CAP_ROSE, CAP_STEEL, CAP_DARK };
juce::Image cap(CapColour c, juce::uint32 seed, float scale, float px, float py);
constexpr float CAP_W = 48, CAP_H = 60, CAP_FX = 24, CAP_FY = 28;
void slot(juce::Graphics &g, juce::Rectangle<float> r);                 /* the slot a slider runs in */
/* a slider whose cap was lost on some stage: the bare steel blade, a little bent, a burr where the cap broke off */
juce::Image bareStem(juce::uint32 seed, float scale, float px, float py);
/* a scratch: through the coat to the metal (bright, its edges dark); from a, its way and length; deep 0..1 */
void scratch(juce::Graphics &g, juce::Point<float> a, float angle, float length, float bend, float deep, juce::uint32 seed);
/* a chipped corner: the paint gone, the aluminium under it (r: where; corner: which, 0 TL 1 TR 2 BL 3 BR) */
void chip(juce::Graphics &g, juce::Rectangle<float> r, int corner, juce::uint32 seed);
/* a scratch in glass: only where it catches the light */
void glassScratch(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float bend, juce::uint32 seed);
/* a knock in the wood: its edge crushed, lighter fibres */
void dent(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed);
/* a small black slide switch (up or down) in its frame */
void slide(juce::Graphics &g, juce::Rectangle<float> r, bool down, juce::uint32 seed);
juce::Image knob(float diameter, juce::uint32 seed, float scale);       /* the black VOLUME knob, its line drawn as it turns */
void jack(juce::Graphics &g, juce::Point<float> c, float r);            /* PHONES: a chrome nut */
void powerButton(juce::Graphics &g, juce::Rectangle<float> r);
void roundButton(juce::Graphics &g, juce::Point<float> c, float r, bool down, juce::uint32 seed);   /* the tone selector's */
void led(juce::Graphics &g, juce::Point<float> c, float r, juce::Colour col, float on);
/* the OLED: its glass and the dark behind it */
void oledGlass(juce::Graphics &g, juce::Rectangle<float> r);

} // namespace dd_art
