/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
#include "Art.h"
#include <cmath>
#include <map>
#include <thread>
#include "../common/SwtdPicture.h"

using juce::Colour;
using juce::Image;

namespace {
constexpr float PI = 3.14159265f;

inline juce::uint32 hash2(int x, int y, juce::uint32 seed)
{
    juce::uint32 h = (juce::uint32)x * 374761393u + (juce::uint32)y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}
inline float hf(juce::uint32 h) { return (float)(h & 0xffffff) / 16777216.0f; }
float vnoise(float x, float y, juce::uint32 seed)
{
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float fx = x - (float)xi, fy = y - (float)yi;
    fx = fx * fx * (3.0f - 2.0f * fx); fy = fy * fy * (3.0f - 2.0f * fy);
    float a = hf(hash2(xi, yi, seed)), b = hf(hash2(xi + 1, yi, seed)), c = hf(hash2(xi, yi + 1, seed)), d = hf(hash2(xi + 1, yi + 1, seed));
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}
inline float smooth(float a, float b, float x) { float t = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
inline juce::uint8 c8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }

struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed | 1u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }
    float bi() { return next() * 2.0f - 1.0f; }
};

std::map<juce::uint64, Image> &cache() { static std::map<juce::uint64, Image> c; return c; }
} // namespace

namespace dd_art {

void releaseCaches() { cache().clear(); }

/* -------------------------------------------------------------------------------- the coat --- */
/* the lamp: over the panel's top right, a little in front of it; the eye: in front of the middle */
const Light LAMP = { 1950.0f, -60.0f, 760.0f, 1200.0f, 620.0f, 2600.0f };

namespace {
struct V3 { float x, y, z; };
inline V3 norm3(V3 a) { float l = std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); return { a.x / l, a.y / l, a.z / l }; }
inline float dot3(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

/* the coat's height at a point (units): orange peel in three sizes - the finest only shows close up */
inline float peel(float fx, float fy, juce::uint32 seed)
{
    return 0.55f * vnoise(fx * 1.3f, fy * 1.3f, seed) + 0.3f * vnoise(fx * 3.1f, fy * 3.1f, seed + 11)
         + 0.15f * vnoise(fx * 7.3f, fy * 7.3f, seed + 17);
}
}

Image paint(int w, int h, float scale, Colour base, juce::uint32 seed, Light L,
            const std::vector<juce::Rectangle<float>> &wear, const std::vector<Print> &prints, const std::atomic<bool> *abort,
            float grain)
{
    const int W = (int)std::lround((float)w * scale), H = (int)std::lround((float)h * scale);
    Image img = swtd::picture(Image::RGB, W, H, false);
    const float br = base.getFloatRed() * 255, bg = base.getFloatGreen() * 255, bb = base.getFloatBlue() * 255;
    const V3 lampP = { L.lx, L.ly, L.lz }, eyeP = { L.vx, L.vy, L.vz };
    const float lampD0 = std::sqrt(L.lz * L.lz);
    /* the rows in bands, one band per core */
    int threads = juce::jlimit(1, 16, (int)std::thread::hardware_concurrency());
    std::vector<std::vector<juce::PixelRGB>> out((size_t)threads);
    auto band = [&](int t) {
        int y0 = H * t / threads, y1 = H * (t + 1) / threads;
        auto &px = out[(size_t)t];
        px.resize((size_t)W * (size_t)(y1 - y0));
        const float e = 0.5f / scale;                      /* (the step for the slope: half a pixel) */
        for (int y = y0; y < y1; y++) {
            if (abort && abort->load()) return;
            for (int x = 0; x < W; x++) {
                float fx = ((float)x + 0.5f) / scale, fy = ((float)y + 0.5f) / scale;
                /* how much hands polished it here (the grain flattened, a little gloss) */
                float pol = 0;
                for (auto &r : wear) {
                    if (fx < r.getX() - 40 || fx > r.getRight() + 40 || fy < r.getY() - 40 || fy > r.getBottom() + 40) continue;
                    float dx = std::max({ r.getX() - fx, 0.0f, fx - r.getRight() }), dy = std::max({ r.getY() - fy, 0.0f, fy - r.getBottom() });
                    pol = std::max(pol, 1.0f - smooth(0.0f, 40.0f, std::sqrt(dx * dx + dy * dy)));
                }
                if (pol > 0) pol *= 0.5f * vnoise(fx * 0.05f, fy * 0.05f, seed + 5) + 0.25f * vnoise(fx * 0.2f, fy * 0.2f, seed + 6);
                float amp = 0.055f * grain * (1.0f - 0.65f * pol);
                float h0 = peel(fx, fy, seed);
                float hx = (peel(fx + e, fy, seed) - h0) / e, hy = (peel(fx, fy + e, seed) - h0) / e;
                V3 n = norm3({ -hx * amp, -hy * amp, 1.0f });
                /* the coat's gloss: smoother in places (the lamp's reflection shows only there), oil where fingers were */
                /* (the noise turned against the grid, three sizes: no blocks, no edges - a coat is smoother here and there) */
                float gu = fx * 0.8f + fy * 0.6f, gv = -fx * 0.6f + fy * 0.8f;
                float gloss = 0.5f * vnoise(gu * 0.012f, gv * 0.017f, seed + 21) + 0.3f * vnoise(gu * 0.031f + 7.3f, gv * 0.029f, seed + 22)
                            + 0.2f * vnoise(gu * 0.083f, gv * 0.077f + 3.1f, seed + 23);
                gloss = 0.3f + 0.6f * smooth(0.25f, 0.8f, gloss) + 0.5f * pol;
                float oil = 0, dark = 0;
                for (auto &pr : prints) {
                    float dx = fx - pr.at.x, dy = fy - pr.at.y;
                    if (dx * dx + dy * dy > pr.size * pr.size * 2.2f) continue;
                    float ca = std::cos(pr.angle), sa = std::sin(pr.angle);
                    float u = (dx * ca + dy * sa) / pr.size, v = (-dx * sa + dy * ca) / (pr.size * 1.3f);
                    float rr = u * u + v * v;
                    if (rr > 1.2f) continue;
                    float m = (1.0f - smooth(0.55f, 1.15f, rr)) * (0.6f + 0.4f * vnoise(fx * 0.4f, fy * 0.4f, pr.seed));
                    float rad = std::sqrt(u * u + v * v * 0.8f) * pr.size;
                    float ridge = 0.5f + 0.5f * std::sin(rad * 12.0f + 1.2f * vnoise(fx * 0.6f, fy * 0.6f, pr.seed + 1) + std::atan2(v, u) * 0.3f);
                    oil = std::max(oil, m * ridge);
                    dark = std::max(dark, m * 0.03f);
                }
                /* the light */
                V3 p = { fx, fy, 0 };
                V3 toL = { lampP.x - p.x, lampP.y - p.y, lampP.z };
                float dist = std::sqrt(dot3(toL, toL));
                V3 l = { toL.x / dist, toL.y / dist, toL.z / dist };
                V3 v = norm3({ eyeP.x - p.x, eyeP.y - p.y, eyeP.z });
                V3 hv = norm3({ l.x + v.x, l.y + v.y, l.z + v.z });
                float att = (lampD0 * lampD0) / (dist * dist) * 0.65f + 0.35f;    /* (and the room's light) */
                float diff = std::max(0.0f, dot3(n, l));
                float nh = std::max(0.0f, dot3(n, hv));
                float shin = 18.0f + 90.0f * gloss + 300.0f * oil;
                float spec = (0.03f + 0.13f * gloss * gloss + 0.5f * oil) * std::pow(nh, shin) * att + 0.05f * std::pow(nh, 7.0f) * att;
                float slow = (vnoise(fx * 0.006f, fy * 0.006f, seed + 3) - 0.5f) * 0.05f;
                float k = (0.6f + 0.5f * diff * att) * (1.0f + slow - dark) + (h0 - 0.5f) * 0.04f;
                float s255 = spec * 255.0f;
                px[(size_t)(y - y0) * (size_t)W + (size_t)x] = juce::PixelRGB();
                auto &q = px[(size_t)(y - y0) * (size_t)W + (size_t)x];
                q.setARGB(255, c8(br * k + s255), c8(bg * k + s255 * 0.96f), c8(bb * k + s255 * 0.88f));   /* (a warm lamp) */
            }
        }
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; t++) pool.emplace_back(band, t);
    band(0);
    for (auto &th : pool) th.join();
    if (abort && abort->load()) return {};
    {
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        for (int t = 0; t < threads; t++) {
            int y0 = H * t / threads, y1 = H * (t + 1) / threads;
            for (int y = y0; y < y1; y++)
                for (int x = 0; x < W; x++) {
                    auto &q = out[(size_t)t][(size_t)(y - y0) * (size_t)W + (size_t)x];
                    bd.setPixelColour(x, y, Colour(q.getRed(), q.getGreen(), q.getBlue()));
                }
        }
    }
    /* dust: specks, lint, a hair or two; brighter where the lamp catches them; under the controls (drawn later) */
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        Rng r(seed * 31u + 7u);
        int n = w * h / 2400;
        for (int k = 0; k < n; k++) {
            float x = r.next() * (float)w, y = r.next() * (float)h, s = 0.2f + r.next() * r.next() * 1.0f;
            float d2 = (x - L.lx) * (x - L.lx) + (y - L.ly) * (y - L.ly);
            float lit = 0.5f + 0.5f * std::exp(-d2 / (900.0f * 900.0f));
            g.setColour(Colour::greyLevel(0.55f + 0.35f * r.next()).withAlpha((0.14f + 0.32f * r.next()) * lit + 0.05f));
            g.fillEllipse(x, y, s, s * (0.7f + 0.5f * r.next()));
        }
        for (int k = 0; k < n / 40; k++) {
            float x = r.next() * (float)w, y = r.next() * (float)h, a = r.next() * 2 * PI, len = 3.0f + r.next() * 9.0f;
            juce::Path p;
            p.startNewSubPath(x, y);
            p.quadraticTo(x + std::cos(a) * len * 0.5f + r.bi() * 2, y + std::sin(a) * len * 0.5f + r.bi() * 2,
                          x + std::cos(a + r.bi() * 0.6f) * len, y + std::sin(a + r.bi() * 0.6f) * len);
            g.setColour(Colour::greyLevel(0.7f).withAlpha(0.14f + 0.14f * r.next()));
            g.strokePath(p, juce::PathStrokeType(0.18f + 0.15f * r.next()));
        }
    }
    return img;
}

/* --------------------------------------------------------------------------------- the wood --- */
/* walnut, its grain running down the cheek: the rings (wavering, closer here, wider there), the late wood darker,
   long pores (sunk a little: they catch no light), a few lighter rays across; oiled satin the lamp shows in */
Image wood(int w, int h, float scale, juce::uint32 seed, float x0, float y0, const std::atomic<bool> *abort)
{
    const int W = (int)std::lround((float)w * scale), H = (int)std::lround((float)h * scale);
    Image img = swtd::picture(Image::RGB, W, H, false);
    int threads = juce::jlimit(1, 16, (int)std::thread::hardware_concurrency());
    std::vector<std::vector<juce::PixelRGB>> out((size_t)threads);
    const V3 lampP = { LAMP.lx, LAMP.ly, LAMP.lz }, eyeP = { LAMP.vx, LAMP.vy, LAMP.vz };
    auto field = [seed](float fx, float fy, float &late, float &pore, float &ray) {
        /* the grain nearly straight down the plank, wavering a little; fine dark lines, broader darker streaks */
        float u = fx + 1.6f * vnoise(fx * 0.03f, fy * 0.0035f, seed) + 0.5f * vnoise(fx * 0.2f, fy * 0.025f, seed + 1);
        float period = 3.6f + 2.4f * vnoise(fx * 0.05f, fy * 0.002f, seed + 3);
        float t = 0.5f + 0.5f * std::sin(u / period * 2.0f * PI);
        float fine = smooth(0.78f, 0.99f, t) * (0.55f + 0.45f * vnoise(fx * 0.3f, fy * 0.01f, seed + 4));
        float streak = smooth(0.5f, 0.85f, vnoise(u * 0.06f, fy * 0.0012f, seed + 7));
        late = juce::jlimit(0.0f, 1.0f, 0.55f * fine + 0.55f * streak);
        float pn = vnoise(fx * 2.2f, fy * 0.11f, seed + 5);
        pore = smooth(0.8f, 0.94f, pn);
        ray = smooth(0.86f, 0.97f, vnoise(fx * 0.06f, fy * 0.5f, seed + 6)) * 0.4f;
    };
    auto band = [&](int t) {
        int ya = H * t / threads, yb = H * (t + 1) / threads;
        auto &px = out[(size_t)t];
        px.resize((size_t)W * (size_t)(yb - ya));
        const float e = 0.6f / scale;
        for (int y = ya; y < yb; y++) {
            if (abort && abort->load()) return;
            for (int x = 0; x < W; x++) {
                float fx = ((float)x + 0.5f) / scale, fy = ((float)y + 0.5f) / scale;
                float late, pore, ray, l2, p2, r2, l3, p3, r3;
                field(fx, fy, late, pore, ray);
                field(fx + e, fy, l2, p2, r2);
                field(fx, fy + e, l3, p3, r3);
                /* the surface: pores sunk, the late wood a hair lower (oil soaks it) */
                float h0 = -0.6f * pore - 0.15f * late, hx = (-0.6f * p2 - 0.15f * l2 - h0) / e, hy = (-0.6f * p3 - 0.15f * l3 - h0) / e;
                V3 n = norm3({ -hx * 0.25f, -hy * 0.25f, 1.0f });
                /* the colour: early wood a warm grey-brown, late wood dark, the pores darker still, rays lighter */
                float r = 0.47f - 0.21f * late - 0.12f * pore + 0.05f * ray;
                float g = 0.36f - 0.16f * late - 0.09f * pore + 0.04f * ray;
                float b = 0.27f - 0.12f * late - 0.06f * pore + 0.03f * ray;
                float tone = 1.1f + 0.22f * vnoise(fx * 0.004f, fy * 0.0012f, seed + 9);
                r *= tone; g *= tone; b *= tone;
                /* the edges: worn rounder, darker */
                float ex = std::min(fx, (float)w - fx), ey = std::min(fy, (float)h - fy);
                float edge = smooth(0.0f, 6.0f, std::min(ex, ey));
                /* the lamp */
                V3 p = { x0 + fx, y0 + fy, 6.0f };
                V3 toL = { lampP.x - p.x, lampP.y - p.y, lampP.z - p.z };
                float dist = std::sqrt(dot3(toL, toL));
                V3 l = { toL.x / dist, toL.y / dist, toL.z / dist };
                V3 v = norm3({ eyeP.x - p.x, eyeP.y - p.y, eyeP.z - p.z });
                V3 hv = norm3({ l.x + v.x, l.y + v.y, l.z + v.z });
                float att = (LAMP.lz * LAMP.lz) / (dist * dist) * 0.6f + 0.4f;
                float diff = 0.55f + 0.6f * std::max(0.0f, dot3(n, l)) * att;
                float gloss = 0.4f + 0.6f * vnoise(fx * 0.02f, fy * 0.005f, seed + 11);
                float spec = (0.05f + 0.1f * gloss) * std::pow(std::max(0.0f, dot3(n, hv)), 30.0f + 40.0f * gloss) * att * (1.0f - pore);
                float k = diff * (0.55f + 0.45f * edge);
                auto &q = px[(size_t)(y - ya) * (size_t)W + (size_t)x];
                q.setARGB(255, c8((r * k + spec) * 255), c8((g * k + spec * 0.92f) * 255), c8((b * k + spec * 0.8f) * 255));
            }
        }
    };
    std::vector<std::thread> pool;
    for (int t = 1; t < threads; t++) pool.emplace_back(band, t);
    band(0);
    for (auto &th : pool) th.join();
    if (abort && abort->load()) return {};
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    for (int t = 0; t < threads; t++) {
        int ya = H * t / threads, yb = H * (t + 1) / threads;
        for (int y = ya; y < yb; y++)
            for (int x = 0; x < W; x++) {
                auto &q = out[(size_t)t][(size_t)(y - ya) * (size_t)W + (size_t)x];
                bd.setPixelColour(x, y, Colour(q.getRed(), q.getGreen(), q.getBlue()));
            }
    }
    return img;
}

/* ----------------------------------------------------------------------- hardware details --- */
void screw(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed, bool black)
{
    Rng rn(seed);
    g.setColour(Colour(0x90000000)); g.fillEllipse(c.x - r - 0.6f, c.y - r + 0.9f, r * 2 + 1.2f, r * 2 + 1.2f);
    juce::ColourGradient body(Colour(black ? 0xff4a4b4e : 0xffc9cbcd), c.x + r * 0.5f, c.y - r * 0.6f,
                              Colour(black ? 0xff0c0c0d : 0xff4a4c50), c.x - r * 0.6f, c.y + r * 0.8f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(Colour(0x60000000)); g.drawEllipse(c.x - r, c.y - r, r * 2, r * 2, 0.6f);
    float a = rn.next() * PI;
    for (int k = 0; k < 2; k++) {
        float aa = a + (float)k * PI * 0.5f, sx = std::cos(aa) * r * 0.62f, sy = std::sin(aa) * r * 0.62f;
        g.setColour(Colour(0xe0050506)); g.drawLine(c.x - sx, c.y - sy, c.x + sx, c.y + sy, r * 0.28f);
        g.setColour(Colour(black ? 0x30ffffff : 0x40ffffff)); g.drawLine(c.x - sx + 0.3f, c.y - sy + 0.4f, c.x + sx + 0.3f, c.y + sy + 0.4f, r * 0.08f);
    }
    /* the lamp on its dome, a little; a scratch now and then */
    g.setColour(Colour(0x38fff6e8)); g.fillEllipse(c.x + r * 0.1f, c.y - r * 0.75f, r * 0.6f, r * 0.35f);
    if (rn.next() > 0.5f) {
        g.setColour(Colour(0x30ffffff));
        float a2 = rn.next() * 2 * PI;
        g.drawLine(c.x + std::cos(a2) * r * 0.3f, c.y + std::sin(a2) * r * 0.3f, c.x + std::cos(a2) * r * 0.9f, c.y + std::sin(a2) * r * 0.9f, 0.3f);
    }
}

void recess(juce::Graphics &g, juce::Rectangle<float> r, float corner, float depth)
{
    for (int i = 0; i < 6; i++) {
        float t = (float)i / 5.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.16f * (1.0f - t)));
        g.drawRoundedRectangle(r.expanded(depth * t * 0.6f).translated(0, -depth * 0.25f * (1 - t)), corner + depth * t * 0.5f, 1.0f);
    }
    g.setColour(Colour(0x22ffffff));
    g.drawLine(r.getX() + corner, r.getBottom() + 0.8f, r.getRight() - corner, r.getBottom() + 0.8f, 0.8f);
}

void jack(juce::Graphics &g, juce::Point<float> c, float r)
{
    juce::ColourGradient nut(Colour(0xffe2e3e5), c.x + r * 0.4f, c.y - r * 0.6f, Colour(0xff55575b), c.x - r * 0.5f, c.y + r * 0.7f, true);
    g.setColour(Colour(0x80000000)); g.fillEllipse(c.x - r - 1.5f, c.y - r + 2.0f, r * 2 + 3, r * 2 + 3);
    juce::Path hex;
    for (int i = 0; i < 6; i++) {
        float a = PI / 6 + (float)i * PI / 3;
        juce::Point<float> p(c.x + std::cos(a) * r, c.y + std::sin(a) * r);
        if (i == 0) hex.startNewSubPath(p); else hex.lineTo(p);
    }
    hex.closeSubPath();
    g.setGradientFill(nut); g.fillPath(hex);
    g.setColour(Colour(0x60000000)); g.strokePath(hex, juce::PathStrokeType(0.6f));
    /* the chrome sleeve, the hole */
    float s = r * 0.72f;
    juce::ColourGradient sl(Colour(0xfff2f2f3), c.x + s * 0.5f, c.y - s * 0.5f, Colour(0xff6a6c70), c.x - s * 0.6f, c.y + s * 0.6f, true);
    g.setGradientFill(sl); g.fillEllipse(c.x - s, c.y - s, s * 2, s * 2);
    float h = r * 0.46f;
    g.setColour(Colour(0xff0b0b0c)); g.fillEllipse(c.x - h, c.y - h, h * 2, h * 2);
    g.setColour(Colour(0x30ffffff)); g.drawEllipse(c.x - h, c.y - h, h * 2, h * 2, 0.6f);
}

void led(juce::Graphics &g, juce::Point<float> c, float r, Colour col, float on)
{
    on = juce::jlimit(0.0f, 1.0f, on);
    if (on > 0.02f) {
        juce::ColourGradient glow(col.withAlpha(0.55f * on), c.x, c.y, col.withAlpha(0.0f), c.x + r * 4.5f, c.y, true);
        g.setGradientFill(glow); g.fillEllipse(c.x - r * 4.5f, c.y - r * 4.5f, r * 9, r * 9);
    }
    g.setColour(Colour(0xc0000000)); g.fillEllipse(c.x - r - 0.8f, c.y - r - 0.6f, r * 2 + 1.6f, r * 2 + 1.6f);
    Colour off = col.withMultipliedBrightness(0.28f).withMultipliedSaturation(0.7f);
    Colour lit = off.interpolatedWith(col.brighter(0.25f), on);
    juce::ColourGradient body(lit.brighter(0.3f), c.x + r * 0.3f, c.y - r * 0.4f, lit.darker(0.5f), c.x - r * 0.5f, c.y + r * 0.7f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
    g.setColour(Colour(0x90ffffff).withAlpha(0.35f + 0.4f * on));
    g.fillEllipse(c.x + r * 0.05f, c.y - r * 0.62f, r * 0.55f, r * 0.4f);
}


/* ----------------------------------------------------------------------------------- the rails --- */
/* the side rails: extruded aluminium, black anodised and brushed lengthwise, both long edges chamfered (the cut bright),
   a shallow groove down the middle; lit by the lamp as the panel is (x0, y0: where the rail stands) */
Image rail(int w, int h, float scale, juce::uint32 seed, float x0, float y0, const std::atomic<bool> *abort)
{
    const int W = (int)std::lround((float)w * scale), H = (int)std::lround((float)h * scale);
    Image img = swtd::picture(Image::RGB, W, H, false);
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < H; y++) {
        if (abort && abort->load()) return {};
        for (int x = 0; x < W; x++) {
            float fx = ((float)x + 0.5f) / scale, fy = ((float)y + 0.5f) / scale;
            float u = fx / (float)w;                       /* across, 0..1 */
            /* the profile: chamfers at the edges, a groove in the middle */
            V3 n = { 0, 0, 1 };
            float ch = 5.0f / (float)w;
            if (u < ch) n = norm3({ -0.8f, 0, 0.6f });
            else if (u > 1 - ch) n = norm3({ 0.8f, 0, 0.6f });
            else if (std::abs(u - 0.5f) < 0.06f) n = norm3({ (u - 0.5f) * 6.0f, 0, 1.0f });
            float br = vnoise(fx * 3.0f, fy * 0.02f, seed) - 0.5f;
            n = norm3({ n.x + br * 0.12f, n.y, n.z });
            V3 p = { x0 + fx, y0 + fy, 0 };
            V3 toL = { LAMP.lx - p.x, LAMP.ly - p.y, LAMP.lz };
            float dist = std::sqrt(dot3(toL, toL));
            V3 l = { toL.x / dist, toL.y / dist, toL.z / dist };
            V3 v = norm3({ LAMP.vx - p.x, LAMP.vy - p.y, LAMP.vz });
            V3 hv = norm3({ l.x + v.x, l.y + v.y, l.z + v.z });
            float ndl = std::max(0.0f, dot3(n, l)), nh = std::max(0.0f, dot3(n, hv));
            bool cut = u < ch || u > 1 - ch;
            float base = cut ? 0.36f : 0.07f;
            float spec = (cut ? 0.7f : 0.18f) * std::pow(nh, cut ? 40.0f : 22.0f) + 0.03f * std::pow(nh, 3.0f);
            float k = base * (0.35f + 0.9f * ndl);
            bd.setPixelColour(x, y, Colour::fromFloatRGBA(juce::jlimit(0.0f, 1.0f, k + spec), juce::jlimit(0.0f, 1.0f, k * 1.01f + spec * 0.97f),
                                                          juce::jlimit(0.0f, 1.0f, k * 1.07f + spec * 0.93f), 1.0f));
        }
    }
    return img;
}

/* ----------------------------------------------------------------------------------- the caps --- */
/* machined caps: a block of dark anodised aluminium, its edges chamfered bright where the anodising was cut, its top
   brushed across; a lamp-coloured inlay across its middle (amber for layer I, cyan for layer II, ivory for the master,
   rose for the effects, steel and dark for the plain ones) that glows a little in the dark of the panel. Seen from
   above, lit pixel by pixel as the panel is: the lamp's highlight runs along the brushing, the chamfers flash, the
   flanks fall away. Each its own: the anodising a shade warmer or colder, the brushing at its own angle, rubbed
   bright where thumbs push, a scuff or two, now and then a ding in an edge, a speck of dust. */
Image cap(CapColour c, juce::uint32 seed, float scale, float px0, float py0)
{
    juce::uint64 key = (11ull << 60) ^ ((juce::uint64)c << 56) ^ ((juce::uint64)(int)(scale * 4) << 48) ^ seed;
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    static const float INL[6][3] = { { 1.00f, 0.66f, 0.24f }, { 0.30f, 0.84f, 0.92f }, { 0.93f, 0.90f, 0.82f },
                                     { 0.95f, 0.36f, 0.46f }, { 0.62f, 0.64f, 0.67f }, { 0.34f, 0.35f, 0.37f } };
    Rng rn(seed);
    const int IW = (int)std::ceil(CAP_W * scale), IH = (int)std::ceil(CAP_H * scale);
    Image img = swtd::picture(Image::ARGB, IW, IH, true);
    const float A = 10.5f, B = 14.0f, CH = 1.6f, RC = 2.4f;   /* half its width, half its length, the chamfer, the plan's corners */
    const float CX = CAP_FX, CY = CAP_FY, HGT = 10.0f;
    const float warm = rn.bi() * 0.012f, rub = 0.4f + 0.6f * rn.next(), brushA = rn.bi() * 0.06f;
    V3 l = norm3({ LAMP.lx - px0, LAMP.ly - py0, LAMP.lz });
    V3 eye = norm3({ LAMP.vx - px0, LAMP.vy - py0, LAMP.vz });
    V3 hv = norm3({ l.x + eye.x, l.y + eye.y, l.z + eye.z });
    {   /* its shadow: soft, away from the lamp; tight under it */
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        float sx = -l.x / std::max(0.2f, l.z) * HGT * 0.5f, sy = -l.y / std::max(0.2f, l.z) * HGT * 0.5f;
        for (int i = 0; i < 12; i++) {
            float t = (float)i / 11.0f;
            g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.065f * (1.0f - t)));
            g.fillRoundedRectangle(juce::Rectangle<float>(CX - A, CY - B, A * 2, B * 2).translated(sx, sy).expanded(1.0f + t * 6.0f), RC + t * 5.0f);
        }
        g.setColour(Colour(0xa0000000));
        g.fillRoundedRectangle(juce::Rectangle<float>(CX - A, CY - B, A * 2, B * 2).translated(sx * 0.25f, sy * 0.25f + 0.6f).expanded(0.8f), RC);
    }
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::readWrite);
    const int SS = 4;
    /* (signed distance to the plan's outline, <0 inside) */
    auto sdf = [&](float x, float y) {
        float qx = std::abs(x) - (A - RC), qy = std::abs(y) - (B - RC);
        return std::sqrt(std::max(qx, 0.0f) * std::max(qx, 0.0f) + std::max(qy, 0.0f) * std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - RC;
    };
    const float ca = std::cos(brushA), sa = std::sin(brushA);
    for (int yy = 0; yy < IH; yy++)
        for (int xx = 0; xx < IW; xx++) {
            float cr = 0, cg = 0, cb = 0, cov = 0;
            for (int sy2 = 0; sy2 < SS; sy2++)
                for (int sx2 = 0; sx2 < SS; sx2++) {
                    float x = ((float)xx + ((float)sx2 + 0.5f) / SS) / scale - CX, y = ((float)yy + ((float)sy2 + 0.5f) / SS) / scale - CY;
                    float d = sdf(x, y);
                    if (d >= 0) continue;
                    float in = -d;
                    /* the normal: flat top, a 45 degree chamfer round it (the bright cut), the sides beyond */
                    V3 n = { 0, 0, 1 };
                    bool chamfer = in < CH;
                    if (chamfer) {
                        float e = 0.05f, gx = (sdf(x + e, y) - sdf(x - e, y)) / (2 * e), gy = (sdf(x, y + e) - sdf(x, y - e)) / (2 * e);
                        n = norm3({ gx * 0.85f, gy * 0.85f, 0.6f });
                    }
                    /* the brushing: fine lines across, slightly turned; it stretches the highlight */
                    float u = x * ca + y * sa, v = -x * sa + y * ca;
                    float br = vnoise(u * 0.25f, v * 9.0f, seed) - 0.5f;
                    if (!chamfer) n = norm3({ 0.0f, br * 0.16f, 1.0f });
                    float ndl = std::max(0.0f, dot3(n, l));
                    float nh = std::max(0.0f, dot3(n, hv));
                    /* anodised dark aluminium; the chamfer is bare metal */
                    float base = chamfer ? 0.42f : 0.085f + warm;
                    float bR = base * (chamfer ? 1.0f : 0.95f), bG = base * (chamfer ? 1.0f : 0.98f), bB = base * (chamfer ? 1.02f : 1.08f);
                    float rubbed = chamfer ? 0.0f : rub * (1.0f - smooth(1.5f, 8.0f, std::sqrt(x * x * 1.6f + y * y)));
                    float shin = chamfer ? 60.0f : 26.0f + 30.0f * rubbed;
                    float spec = (chamfer ? 0.9f : 0.22f + 0.25f * rubbed) * std::pow(nh, shin) + (chamfer ? 0.12f : 0.035f) * std::pow(nh, 4.0f);
                    float light = 0.32f + 0.9f * ndl;
                    float r = bR * light + spec, g2 = bG * light + spec * 0.97f, b2 = bB * light + spec * 0.92f;
                    /* the inlay across the middle: lamp-coloured, a little light of its own */
                    if (!chamfer && std::abs(y) < 1.25f && std::abs(x) < A - CH - 0.6f) {
                        const float *k = INL[c];
                        float glow = (c == CAP_DARK ? 0.25f : 0.85f) * (1.0f - 0.25f * smooth(0.6f, 1.25f, std::abs(y)));
                        r = k[0] * glow + spec * 0.6f; g2 = k[1] * glow + spec * 0.6f; b2 = k[2] * glow + spec * 0.6f;
                    }
                    cr += r; cg += g2; cb += b2; cov += 1.0f;
                }
            if (cov <= 0) continue;
            float a = cov / (float)(SS * SS);
            Colour col = Colour::fromFloatRGBA(juce::jlimit(0.0f, 1.0f, cr / cov), juce::jlimit(0.0f, 1.0f, cg / cov), juce::jlimit(0.0f, 1.0f, cb / cov), 1.0f);
            Colour under = bd.getPixelColour(xx, yy);
            bd.setPixelColour(xx, yy, under.interpolatedWith(col, a).withAlpha(juce::jmax(under.getFloatAlpha(), a)));
        }
    {
        juce::Graphics g(img);
        g.addTransform(juce::AffineTransform::scale(scale));
        /* the inlay's glow on the cap's own top */
        if (c != CAP_DARK && c != CAP_STEEL) {
            const float *k = INL[c];
            juce::ColourGradient gl(Colour::fromFloatRGBA(k[0], k[1], k[2], 0.18f), CX, CY, Colour::fromFloatRGBA(k[0], k[1], k[2], 0.0f), CX, CY + 5.0f, true);
            g.setGradientFill(gl); g.fillRect(CX - A + CH, CY - 5.0f, (A - CH) * 2, 10.0f);
        }
        juce::Path body; body.addRoundedRectangle(CX - A, CY - B, A * 2, B * 2, RC);
        g.reduceClipRegion(body);
        /* scuffs in the anodising: bright hairlines */
        int ns = 1 + (int)(rub * 3.0f);
        for (int k = 0; k < ns; k++) {
            float x0 = CX + rn.bi() * 7.0f, y0 = CY + rn.bi() * (B - 4.0f), a = rn.bi() * 1.4f, len = 1.5f + rn.next() * 4.5f;
            g.setColour(Colour(0xffc8ccd2).withAlpha(0.10f + 0.14f * rn.next()));
            g.drawLine(x0, y0, x0 + std::cos(a) * len, y0 + std::sin(a) * len, 0.14f + 0.08f * rn.next());
        }
        /* a ding in an edge on a few: bare metal */
        if (rn.next() > 0.82f) {
            float side = rn.next() > 0.5f ? 1.0f : -1.0f, cy2 = CY + rn.bi() * (B - 5.0f);
            g.setColour(Colour(0xffa9adb3).withAlpha(0.8f));
            g.fillEllipse(CX + side * (A - 0.9f) - 0.9f, cy2 - 1.2f, 1.8f, 2.4f);
        }
        if (rn.next() > 0.5f) {
            float x = CX + rn.bi() * 6.0f, y = CY + rn.bi() * 10.0f;
            g.setColour(Colour(0x80c8c8c4)); g.fillEllipse(x, y, 0.3f + rn.next() * 0.4f, 0.28f + rn.next() * 0.3f);
        }
    }
    cache()[key] = img;
    return img;
}

Image bareStem(juce::uint32 seed, float scale, float px, float py)
{
    juce::uint64 key = (7ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 48) ^ seed;
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Rng rn(seed);
    Image img = swtd::picture(Image::ARGB, (int)std::ceil(CAP_W * scale), (int)std::ceil(CAP_H * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    /* the blade: a flat steel tab standing out of the slot, a hair bent; a hole near its top (where the cap clipped on);
       its edges bright where the lamp is, scratched, a burr of plastic still on it */
    float bend = 0.0f;
    g.addTransform(juce::AffineTransform::rotation(bend, CAP_FX, CAP_FY));
    juce::Rectangle<float> blade(CAP_FX - 4.5f, CAP_FY - 12.0f, 9.0f, 20.0f);
    for (int i = 0; i < 6; i++) {
        float t = (float)i / 5.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.1f * (1 - t)));
        g.fillRoundedRectangle(blade.translated(-2.5f, 3.0f).expanded(t * 2.5f), 1.5f + t * 2);
    }
    juce::ColourGradient st(Colour(0xff8d9094), blade.getX(), 0, Colour(0xff3c3e42), blade.getRight(), 0, false);
    st.addColour(0.3, Colour(0xffd9dbde)); st.addColour(0.55, Colour(0xff75787d));
    g.setGradientFill(st); g.fillRoundedRectangle(blade, 1.2f);
    /* brushed: lengthwise lines */
    for (int k = 0; k < 14; k++) {
        float x = blade.getX() + 0.5f + rn.next() * (blade.getWidth() - 1.0f);
        g.setColour(rn.next() > 0.5f ? Colour(0x28ffffff) : Colour(0x22000000));
        g.drawLine(x, blade.getY() + 1, x + rn.bi() * 0.3f, blade.getBottom() - 1, 0.25f);
    }
    g.setColour(Colour(0xff0d0d0e)); g.fillEllipse(CAP_FX - 1.8f, CAP_FY - 8.0f, 3.6f, 3.6f);
    g.setColour(Colour(0x50ffffff)); g.drawEllipse(CAP_FX - 1.8f, CAP_FY - 7.6f, 3.6f, 3.6f, 0.3f);
    /* the lamp along its edge, the top corner rounded and worn */
    V3 l = norm3({ LAMP.lx - px, LAMP.ly - py, LAMP.lz });
    g.setColour(Colour(0xfffff8ee).withAlpha(0.25f + 0.4f * std::max(0.0f, l.x)));
    g.drawLine(blade.getRight() - 0.4f, blade.getY() + 2, blade.getRight() - 0.4f, blade.getBottom() - 3, 0.5f);
    g.setColour(Colour(0x70000000)); g.drawRoundedRectangle(blade, 1.2f, 0.4f);
    /* a bit of the broken cap still clinging to it */
    if (rn.next() > 0.3f) {
        juce::Path burr;
        float bx = blade.getX() + (rn.next() > 0.5f ? 0.0f : blade.getWidth() - 3.0f), by = blade.getY() + 1.0f + rn.next() * 4.0f;
        burr.startNewSubPath(bx, by); burr.lineTo(bx + 3.0f, by + 0.6f); burr.lineTo(bx + 2.2f, by + 3.2f); burr.lineTo(bx + 0.4f, by + 2.4f); burr.closeSubPath();
        g.setColour(Colour(0xff1b1b1c)); g.fillPath(burr);
    }
    /* dirt in the slot round it */
    g.setColour(Colour(0x40a09a90)); g.fillEllipse(CAP_FX - 3.0f, CAP_FY - 1.0f, 1.0f, 0.6f);
    cache()[key] = img;
    return img;
}

void scratch(juce::Graphics &g, juce::Point<float> a, float angle, float length, float bend, float deep, juce::uint32 seed)
{
    Rng rn(seed);
    /* the line: never quite straight - it skips where the tool lifted, it wavers */
    const int N = std::max(8, (int)(length / 1.5f));
    std::vector<juce::Point<float>> pts;
    float ca = std::cos(angle), sa = std::sin(angle);
    for (int i = 0; i <= N; i++) {
        float t = (float)i / (float)N;
        float off = bend * 4.0f * t * (1 - t) * length * 0.15f + 0.35f * vnoise(t * 9.0f, 0.5f, seed) - 0.17f;
        pts.push_back({ a.x + ca * t * length - sa * off, a.y + sa * t * length + ca * off });
    }
    for (int pass = 0; pass < 3; pass++)
        for (int i = 0; i < N; i++) {
            float t = (float)i / (float)N;
            /* deepest in its middle, fading at both ends; gaps where it skipped */
            float w = std::sin(t * PI);
            w = std::pow(w, 0.6f) * (0.35f + 0.65f * vnoise(t * 6.0f, 1.5f, seed + 7));
            if (vnoise(t * 14.0f, 3.0f, seed + 9) < 0.22f) continue;
            float d = deep * w;
            if (d < 0.03f) continue;
            if (pass == 0) { g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.35f * d)); g.drawLine(pts[(size_t)i].x - 0.4f, pts[(size_t)i].y + 0.6f, pts[(size_t)i + 1].x - 0.4f, pts[(size_t)i + 1].y + 0.6f, 0.4f + 1.1f * d); }
            else if (pass == 1) { g.setColour(Colour(0xff9da1a7).withAlpha(0.25f + 0.6f * d)); g.drawLine(juce::Line<float>(pts[(size_t)i], pts[(size_t)i + 1]), 0.25f + 0.7f * d); }
            else if (d > 0.4f && rn.next() > 0.35f) { g.setColour(Colour(0xfff4f2ee).withAlpha(0.25f * d)); g.drawLine(juce::Line<float>(pts[(size_t)i], pts[(size_t)i + 1]), 0.2f); }
        }
    /* a few hairlines beside it (the same knock) */
    for (int k = 0; k < 2; k++) {
        float t0 = 0.2f + 0.5f * rn.next(), off = (rn.next() > 0.5f ? 1.0f : -1.0f) * (1.5f + rn.next() * 2.0f);
        juce::Point<float> p0(a.x + ca * t0 * length - sa * off, a.y + sa * t0 * length + ca * off);
        float l2 = length * (0.1f + 0.2f * rn.next());
        g.setColour(Colour(0xff9da1a7).withAlpha(0.15f + 0.15f * deep));
        g.drawLine(p0.x, p0.y, p0.x + ca * l2, p0.y + sa * l2, 0.2f);
    }
}

void chip(juce::Graphics &g, juce::Rectangle<float> r, int corner, juce::uint32 seed)
{
    /* the outline: from the corner, a ragged edge (paint flakes off in bites) */
    float cx = corner & 1 ? r.getRight() : r.getX(), cy = corner & 2 ? r.getBottom() : r.getY();
    float sx = corner & 1 ? -1.0f : 1.0f, sy = corner & 2 ? -1.0f : 1.0f;
    juce::Path p;
    p.startNewSubPath(cx, cy);
    const int N = 48;
    for (int i = 0; i <= N; i++) {
        float a = (float)i / (float)N * PI * 0.5f;
        /* (big, soft bites, a little jagged only at their rims) */
        float rr = (0.6f + 0.4f * vnoise((float)i * 0.12f, 0.3f, seed)) * (0.93f + 0.07f * vnoise((float)i * 0.9f, 2.1f, seed + 3));
        p.lineTo(cx + sx * std::cos(a) * r.getWidth() * rr, cy + sy * std::sin(a) * r.getHeight() * rr);
    }
    p.closeSubPath();
    juce::Graphics::ScopedSaveState clipToPanel(g);
    g.reduceClipRegion(r.toNearestInt());
    /* the paint's broken edge: raised, light on the lamp side; under it the bare metal, brushed and dull */
    g.setColour(Colour(0x70000000)); g.strokePath(p, juce::PathStrokeType(1.6f));
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(p);
    juce::ColourGradient al(Colour(0xffa9acb0), r.getRight(), r.getY(), Colour(0xff5d6064), r.getX(), r.getBottom(), false);
    g.setGradientFill(al); g.fillRect(r.expanded(2));
    Rng rn(seed);
    for (int k = 0; k < 60; k++) {
        float y = r.getY() + rn.next() * r.getHeight();
        g.setColour(rn.next() > 0.5f ? Colour(0x22ffffff) : Colour(0x20000000));
        g.drawLine(r.getX(), y, r.getRight(), y + rn.bi() * 0.8f, 0.3f);
    }
    /* grime worked into it, a little oxidised */
    for (int k = 0; k < 30; k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight(), s = 0.5f + rn.next() * 2.5f;
        g.setColour(Colour(0xff2b2a27).withAlpha(0.15f + 0.25f * rn.next())); g.fillEllipse(x, y, s, s * 0.7f);
    }
    g.setColour(Colour(0x60e8e6e0)); g.strokePath(p, juce::PathStrokeType(0.6f), juce::AffineTransform::translation(0.5f, -0.6f));
}

void glassScratch(juce::Graphics &g, juce::Point<float> a, juce::Point<float> b, float bend, juce::uint32 seed)
{
    const int N = 60;
    juce::Point<float> n(-(b.y - a.y), b.x - a.x);
    float len = n.getDistanceFromOrigin();
    n = n / len;
    for (int i = 0; i < N; i++) {
        float t0 = (float)i / N, t1 = (float)(i + 1) / N;
        auto at = [&](float t) { float o = bend * 4.0f * t * (1 - t) * len * 0.1f + 0.3f * (vnoise(t * 11.0f, 0.2f, seed) - 0.5f); return a + (b - a) * t + n * o; };
        /* glass shows a scratch only where it throws the light back: brighter in a stretch, all but gone elsewhere */
        float catchL = std::pow(std::max(0.0f, std::sin((t0 * 1.6f + 0.15f) * PI)), 3.0f) * (0.5f + 0.5f * vnoise(t0 * 8.0f, 1.0f, seed + 2));
        if (vnoise(t0 * 18.0f, 4.0f, seed + 5) < 0.18f) continue;
        g.setColour(Colour(0xffeef4ff).withAlpha(0.05f + 0.5f * catchL));
        g.drawLine(juce::Line<float>(at(t0), at(t1)), 0.35f + 0.25f * catchL);
        if (catchL > 0.5f) { g.setColour(Colour(0xffeef4ff).withAlpha(0.08f * catchL)); g.drawLine(juce::Line<float>(at(t0), at(t1)), 2.2f); }
    }
}

void dent(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 seed)
{
    Rng rn(seed);
    juce::Path p;
    for (int i = 0; i < 16; i++) {
        float a = (float)i / 16.0f * 2 * PI, rr = r * (0.6f + 0.4f * rn.next());
        juce::Point<float> q(c.x + std::cos(a) * rr, c.y + std::sin(a) * rr * 0.6f);
        if (!i) p.startNewSubPath(q); else p.lineTo(q);
    }
    p.closeSubPath();
    /* crushed fibres: lighter (the oil worn off), a shadow on the lamp's far side */
    juce::ColourGradient f(Colour(0xff8a6c55), c.x + r * 0.4f, c.y - r * 0.3f, Colour(0xff4a3727), c.x - r * 0.5f, c.y + r * 0.4f, true);
    g.setGradientFill(f); g.fillPath(p);
    for (int k = 0; k < 12; k++) {
        float x = c.x + rn.bi() * r * 0.8f;
        g.setColour(Colour(0x40000000)); g.drawLine(x, c.y - r * 0.5f, x + rn.bi(), c.y + r * 0.5f, 0.3f);
    }
    g.setColour(Colour(0x70000000)); g.strokePath(p, juce::PathStrokeType(0.8f), juce::AffineTransform::translation(-0.6f, 0.8f));
}

void slot(juce::Graphics &g, juce::Rectangle<float> r)
{
    g.setColour(Colour(0x30ffffff)); g.drawRoundedRectangle(r.expanded(0.9f).translated(0.5f, 0.9f), r.getWidth() * 0.5f, 0.8f);
    g.setColour(Colour(0xff040405)); g.fillRoundedRectangle(r, r.getWidth() * 0.5f);
    /* the rail inside, barely */
    g.setColour(Colour(0x14ffffff)); g.drawLine(r.getCentreX(), r.getY() + 4, r.getCentreX(), r.getBottom() - 4, 0.7f);
    g.setColour(Colour(0x80000000)); g.drawRoundedRectangle(r, r.getWidth() * 0.5f, 1.0f);
}

void slide(juce::Graphics &g, juce::Rectangle<float> r, bool down, juce::uint32 seed)
{
    Rng rn(seed);
    /* the frame (a slot in the panel), the black ribbed lever in it */
    recess(g, r, 2.0f, 2.5f);
    g.setColour(Colour(0xff060607)); g.fillRoundedRectangle(r, 2.0f);
    float lh = r.getHeight() * 0.5f;
    juce::Rectangle<float> lever(r.getX() + 2.0f, down ? r.getBottom() - lh - 1.0f : r.getY() + 1.0f, r.getWidth() - 4.0f, lh);
    g.setColour(Colour(0x80000000)); g.fillRoundedRectangle(lever.translated(-1.2f, 2.0f), 1.5f);
    juce::ColourGradient body(Colour(0xff2c2d30), lever.getRight(), lever.getY(), Colour(0xff0d0d0e), lever.getX(), lever.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(lever, 1.5f);
    for (int k = 0; k < 5; k++) {
        float y = lever.getY() + 3.0f + (float)k * (lever.getHeight() - 6.0f) / 4.0f;
        g.setColour(Colour(0x30ffffff)); g.drawLine(lever.getX() + 2, y, lever.getRight() - 2, y, 0.7f);
        g.setColour(Colour(0x90000000)); g.drawLine(lever.getX() + 2, y + 1.0f, lever.getRight() - 2, y + 1.0f, 0.7f);
    }
    g.setColour(Colour(0x22fff4e0).withAlpha(0.08f + 0.08f * rn.next())); g.fillRect(lever.withTrimmedLeft(lever.getWidth() * 0.6f).withHeight(lever.getHeight() * 0.3f));
}

/* ------------------------------------------------------------------------------------- knobs --- */
Image knob(float d, juce::uint32 seed, float scale)
{
    juce::uint64 key = (6ull << 60) ^ ((juce::uint64)(int)(scale * 4) << 52) ^ ((juce::uint64)(int)(d * 10) << 32) ^ seed;
    auto it = cache().find(key);
    if (it != cache().end()) return it->second;
    Rng rn(seed);
    float size = d + 30.0f;
    Image img = swtd::picture(Image::ARGB, (int)(size * scale), (int)(size * scale), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scale));
    float c = size * 0.5f, R = d * 0.5f;
    for (int i = 0; i < 8; i++) {
        float t = (float)i / 7.0f;
        g.setColour(Colour::fromFloatRGBA(0, 0, 0, 0.12f * (1 - t)));
        float rr = R + 2.0f + t * 10.0f;
        g.fillEllipse(c - rr - 3.0f, c - rr + 4.0f, rr * 2, rr * 2);
    }
    /* the skirt, knurled; the top: smooth black, a soft dome, the lamp in it in pieces */
    juce::ColourGradient side(Colour(0xff36373a), c + R * 0.6f, c - R * 0.7f, Colour(0xff070708), c - R * 0.6f, c + R * 0.8f, true);
    g.setGradientFill(side); g.fillEllipse(c - R, c - R, R * 2, R * 2);
    for (int k = 0; k < 60; k++) {
        float a = (float)k / 60.0f * 2 * PI;
        float lit = 0.5f + 0.5f * std::cos(a - 0.78f);
        g.setColour(Colour::greyLevel(0.1f + 0.35f * lit * lit).withAlpha(0.7f));
        g.drawLine(c + std::sin(a) * R * 0.86f, c - std::cos(a) * R * 0.86f, c + std::sin(a) * R * 0.99f, c - std::cos(a) * R * 0.99f, 0.8f);
    }
    float T = R * 0.82f;
    g.setColour(Colour(0xff030304)); g.fillEllipse(c - T - 1.0f, c - T, T * 2 + 2.0f, T * 2 + 2.0f);
    juce::ColourGradient top(Colour(0xff3c3e42), c + T * 0.5f, c - T * 0.65f, Colour(0xff0a0a0b), c - T * 0.55f, c + T * 0.75f, true);
    g.setGradientFill(top); g.fillEllipse(c - T, c - T, T * 2, T * 2);
    for (int k = 0; k < 7; k++) {
        float a0 = -0.2f + (float)k * 0.2f, a1 = a0 + 0.12f;
        if (rn.next() < 0.3f) continue;
        juce::Path arc;
        arc.addCentredArc(c, c, T * 0.97f, T * 0.97f, 0, a0, a1, true);
        g.setColour(Colour(0xfffff6e6).withAlpha(0.15f + 0.3f * rn.next()));
        g.strokePath(arc, juce::PathStrokeType(1.2f));
    }
    juce::ColourGradient sheen(Colour(0x30fff8ec), c + T * 0.35f, c - T * 0.45f, Colour(0x00fff8ec), c + T * 0.35f + T * 0.5f, c - T * 0.45f, true);
    g.setGradientFill(sheen); g.fillEllipse(c - T, c - T, T * 2, T * 2);
    cache()[key] = img;
    return img;
}

void powerButton(juce::Graphics &g, juce::Rectangle<float> r)
{
    recess(g, r.expanded(3.0f), 4.0f, 3.5f);
    g.setColour(Colour(0xff050506)); g.fillRoundedRectangle(r.expanded(3.0f), 4.0f);
    juce::ColourGradient body(Colour(0xff2a2b2e), r.getRight(), r.getY(), Colour(0xff0b0b0c), r.getX(), r.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(r, 3.0f);
    auto in = r.reduced(r.getWidth() * 0.12f);
    juce::ColourGradient dish(Colour(0xff0e0e0f), in.getX(), in.getY(), Colour(0xff222326), in.getX(), in.getBottom(), false);
    g.setGradientFill(dish); g.fillRoundedRectangle(in, 2.0f);
    g.setColour(Colour(0x30ffffff)); g.drawLine(r.getX() + 3, r.getY() + 1, r.getRight() - 3, r.getY() + 1, 0.8f);
}

void roundButton(juce::Graphics &g, juce::Point<float> c, float r, bool down, juce::uint32 seed)
{
    Rng rn(seed);
    g.setColour(Colour(0x90000000)); g.fillEllipse(c.x - r - 2.0f, c.y - r + 2.5f, r * 2 + 3, r * 2 + 3);
    g.setColour(Colour(0xff040405)); g.fillEllipse(c.x - r - 1.5f, c.y - r - 1.5f, r * 2 + 3, r * 2 + 3);
    float dr = down ? r * 0.94f : r;
    juce::ColourGradient body(Colour(down ? 0xff1c1d1f : 0xff35363a), c.x + dr * 0.5f, c.y - dr * 0.6f, Colour(0xff09090a), c.x - dr * 0.5f, c.y + dr * 0.8f, true);
    g.setGradientFill(body); g.fillEllipse(c.x - dr, c.y - dr, dr * 2, dr * 2);
    g.setColour(Colour(0x38fff6e8).withAlpha(0.15f + 0.15f * rn.next())); g.fillEllipse(c.x + dr * 0.05f, c.y - dr * 0.72f, dr * 0.6f, dr * 0.35f);
}

void oledGlass(juce::Graphics &g, juce::Rectangle<float> r)
{
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(r.toNearestInt());
    juce::Path band;
    float x0 = r.getX() + r.getWidth() * 0.62f;
    band.startNewSubPath(x0, r.getY());
    band.lineTo(x0 + r.getWidth() * 0.18f, r.getY());
    band.lineTo(x0 - r.getWidth() * 0.05f, r.getBottom());
    band.lineTo(x0 - r.getWidth() * 0.2f, r.getBottom());
    band.closeSubPath();
    juce::ColourGradient fade(Colour(0x16ffffff), x0, r.getY(), Colour(0x00ffffff), x0 - r.getWidth() * 0.1f, r.getBottom(), false);
    g.setGradientFill(fade); g.fillPath(band);
    Rng rn(0x0E1Du);
    for (int k = 0; k < 24; k++) {
        float x = r.getX() + rn.next() * r.getWidth(), y = r.getY() + rn.next() * r.getHeight();
        g.setColour(Colour(0xffffffff).withAlpha(0.04f + 0.06f * rn.next()));
        g.fillEllipse(x, y, 0.5f + rn.next(), 0.5f + rn.next() * 0.6f);
    }
}

} // namespace dd_art
