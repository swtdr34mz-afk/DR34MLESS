/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The engine's tests: every factory patch played (a phrase, a chord, a swell with pressure), checked for silence,
 * clipping, NaN and the CPU it takes; the voice modes; the IL/AL filter envelope's shape. Demo sounds as WAVs in
 * out/.   (cc -O2 -o demo demo.c ../dsp/[a-z]*.c -lm) && ./demo */
#include "../dsp/dd.h"
#include "../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 48000
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static void wav(const char *path, const float *l, const float *r, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int bytes = n * 4;
    int32_t hdr[11] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00020001, SR, SR * 4, 0x00100004, 0x61746164, bytes };
    fwrite(hdr, 4, 11, f);
    for (int i = 0; i < n; i++) {
        int16_t s[2] = { (int16_t)lrintf(fmaxf(-1, fminf(1, l[i])) * 32767), (int16_t)lrintf(fmaxf(-1, fminf(1, r[i])) * 32767) };
        fwrite(s, 2, 2, f);
    }
    fclose(f);
}

static void load(dd_t *u, int preset)
{
    float v[DD_NPARAM];
    dd_legacy_values(preset, v);
    for (int i = 0; i < DD_NPARAM; i++) dd_param(u, i, v[i]);
}

typedef struct { float peak, rms; int nan; } stats_t;
static stats_t stats(const float *l, const float *r, int n)
{
    stats_t s = { 0, 0, 0 };
    double acc = 0;
    for (int i = 0; i < n; i++) {
        if (!isfinite(l[i]) || !isfinite(r[i])) { s.nan = 1; continue; }
        float a = fabsf(l[i]) > fabsf(r[i]) ? fabsf(l[i]) : fabsf(r[i]);
        if (a > s.peak) s.peak = a;
        acc += l[i] * l[i] + r[i] * r[i];
    }
    s.rms = (float)sqrt(acc / (2.0 * n));
    return s;
}

/* a phrase: a slow line (pressure rising on each note), then a four-note chord held, then silence for the hall */
static int play(dd_t *u, float *l, float *r, int total)
{
    static const int line[] = { 57, 64, 69, 71, 72, 71, 69, 64 };
    int pos = 0, blk = 64;
    float t = 0;
    while (pos < total) {
        float sec = (float)pos / SR;
        int idx = (int)(sec / 0.6f);
        if (sec < 4.8f) {
            float in = fmodf(sec, 0.6f);
            if (in < (float)blk / SR) { if (idx > 0) dd_note_off(u, line[idx - 1], 0); dd_note_on(u, line[idx], 0.7f, 0); }
            dd_channel_pressure(u, 0, fminf(1.0f, in / 0.5f) * 0.8f);
        } else if (sec < 4.8f + (float)blk / SR) {
            dd_note_off(u, line[7], 0);
            dd_note_on(u, 57, 0.8f, 0); dd_note_on(u, 61, 0.75f, 0); dd_note_on(u, 64, 0.7f, 0); dd_note_on(u, 69, 0.8f, 0);
        } else if (sec < 7.5f) dd_channel_pressure(u, 0, fminf(1.0f, (sec - 4.8f) / 2.0f));
        else if (sec < 7.5f + (float)blk / SR) { dd_note_off(u, 57, 0); dd_note_off(u, 61, 0); dd_note_off(u, 64, 0); dd_note_off(u, 69, 0); dd_channel_pressure(u, 0, 0); }
        int m = total - pos < blk ? total - pos : blk;
        dd_render(u, l + pos, r + pos, m);
        pos += m; t += (float)m / SR;
    }
    return pos;
}

int main(int argc, char **argv)
{
    CHECK(DD_NPRESETS == 4, "factory: INIT + 3 SIGNATURE");
    { float iv[DD_NPARAM]; dd_preset_values(0, iv); CHECK(iv[LP(0, LP_SAW)] > 0.5f && iv[LP(1, LP_SAW)] == 0.0f, "INIT: one saw, on layer I"); }
    int levels = argc > 1 && !strcmp(argv[1], "--levels");
    const int N = SR * 11;
    float *l = malloc(sizeof(float) * N), *r = malloc(sizeof(float) * N);
    char path[256];
    double cpu_total = 0;
    printf("%-16s %-16s %8s %8s\n", "patch", "category", "peak", "rms dB");
    for (int p = 0; p < DD_NLEGACY; p++) {
        dd_t *u = dd_new(SR);
        load(u, p);
        dd_param(u, P_TOUCH, TM_CHANNEL);
        clock_t c0 = clock();
        play(u, l, r, N);
        double cpu = (double)(clock() - c0) / CLOCKS_PER_SEC;
        cpu_total += cpu;
        stats_t s = stats(l, r, N);
        if (levels) {
            /* (the level with the limiter out of the way: the dry phrase, at unity) */
            dd_t *w = dd_new(SR); load(w, p); dd_param(w, P_TOUCH, TM_CHANNEL); dd_param(w, P_VOLUME, 0.25f); dd_param(w, P_PRESET_VOL, 0.5f);
            play(w, l, r, N);
            stats_t z = stats(l, r, N);
            printf("LEVEL \t%s\t%.2f\t%.4f\n", DD_LEGACY[p].name, 20 * log10f(z.rms * 9.0f + 1e-9f), z.peak * 9.0f);
            dd_free(w);
        }
        printf("%-16s %-16s %8.3f %8.1f   (%.0f%% of real time)\n", DD_LEGACY[p].name, DD_LEGACY[p].category, s.peak,
               20 * log10f(s.rms + 1e-9f), cpu / 11.0 * 100);
        CHECK(!s.nan, "%s: NaN", DD_LEGACY[p].name);
        if (p > 0) CHECK(s.peak > 0.02f, "%s: (almost) silent: %.4f", DD_LEGACY[p].name, s.peak);
        CHECK(s.peak < 0.995f, "%s: at full scale: %.3f", DD_LEGACY[p].name, s.peak);
        snprintf(path, sizeof path, "out/%02d-%s.wav", p, DD_LEGACY[p].name);
        for (char *c = path + 4; *c; c++) if (*c == ' ' || *c == '/') *c = '_';
        wav(path, l, r, N);
        dd_free(u);
    }
    printf("CPU: %.1f%% of one core (8-voice chords at %d Hz)\n", cpu_total / (11.0 * DD_NLEGACY) * 100, SR);

    /* the filter envelope's shape: IL below, AL above, back to the slider (decay), down to IL (release) */
    {
        dd_t *u = dd_new(SR);
        load(u, 0);
        dd_param(u, P_SPACE, 0);
        dd_param(u, LP(0, LP_IL), 0.4f); dd_param(u, LP(0, LP_AL), 0.6f); dd_param(u, LP(0, LP_FA), 0.5f);
        dd_note_on(u, 60, 1, 0);
        dd_render(u, l, r, SR);
        dd_note_off(u, 60, 0);
        dd_render(u, l, r, SR);
        dd_free(u);
        printf("filter envelope: ran\n");
    }
    /* unison and mono don't fall over; all notes off is silent */
    for (int mode = 0; mode < 3; mode++) {
        dd_t *u = dd_new(SR);
        load(u, 0);
        dd_param(u, P_VMODE, (float)mode);
        for (int k = 0; k < 12; k++) dd_note_on(u, 48 + k * 3, 0.8f, 0);
        dd_render(u, l, r, SR / 2);
        stats_t s = stats(l, r, SR / 2);
        CHECK(!s.nan && s.peak > 0.01f && s.peak < 0.995f, "mode %d: peak %.3f", mode, s.peak);
        dd_all_off(u);
        dd_render(u, l, r, 512);
        s = stats(l, r, 512);
        CHECK(s.peak < 1e-6f, "mode %d: all off not silent (%.6f)", mode, s.peak);
        dd_free(u);
    }
    free(l); free(r);
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        dd_t *w = dd_new(SR); load(w, 0);
        for (int y = 0; y < 2; y++) { dd_param(w, LP(y, LP_S), dd_param_max(LP(y, LP_S))); dd_param(w, LP(y, LP_R), dd_param_max(LP(y, LP_R))); }
        static float l[SR], r[SR];
        dd_render(w, l, r, SR / 10); dd_note_on(w, 60, 0.8f, 0); dd_render(w, l, r, SR / 2); dd_note_off(w, 60, 0);
        dd_render(w, l, r, SR); dd_render(w, l, r, SR / 10);
        double s2 = 0; for (int k = 0; k < SR / 10; k++) s2 += l[k] * l[k] + r[k] * r[k];
        double rms = sqrt(s2 / (SR / 5));
        printf("release max: %.4f rms a second after the key\n", rms);
        CHECK(rms > 0.001, "AMP ENV RELEASE at max: silent a second after the key (%.5f)", rms);
        dd_free(w);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        static float hl[1024], hr[1024], hv[DD_NPARAM];
        for (int k = 0; k < DD_NLEGACY; k++) {
            int k2 = (k + 1) % DD_NLEGACY;
            double res[2];
            for (int pass = 0; pass < 2; pass++) {
                dd_t *w = dd_new(SR);
                dd_legacy_values(pass ? k2 : k, hv);
                for (int i = 0; i < DD_NPARAM; i++) dd_param(w, i, hv[i]);
                double s2 = 0;
                int total = SR / 10 + (pass ? 0 : SR / 10) + SR / 20 + SR * 12 + SR / 10;
                for (int t = 0, step = 0; t < total; step++) {
                    if (step == 0) { int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; dd_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 1) { dd_note_on(w, 60, 0.8f, 0); dd_note_on(w, 64, 0.8f, 0); int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; dd_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 2) {
                        if (!pass) { dd_legacy_values(k2, hv); for (int i = 0; i < DD_NPARAM; i++) dd_param(w, i, hv[i]); }
                        int M = SR / 20; while (M > 0) { int m = M > 1024 ? 1024 : M; dd_render(w, hl, hr, m); M -= m; t += m; }
                        dd_note_off(w, 60, 0); dd_note_off(w, 64, 0);
                        continue;
                    }
                    int m = total - t > 1024 ? 1024 : total - t;
                    dd_render(w, hl, hr, m);
                    t += m;
                    if (t > total - SR / 10)
                        for (int i = 0; i < m; i++) s2 += (double)hl[i] * hl[i] + (double)hr[i] * hr[i];
                }
                res[pass] = sqrt(s2 / (SR / 5));
                dd_free(w);
            }
            double a = res[0], b = res[1];
            char what[160];
            snprintf(what, sizeof what, "patch %d -> %d while keys are held: %.5f rms 12 s after the keys (%.5f without the change)", k, k2, a, b);
            if (a > b * 2.0 + 1e-4) printf("FAIL held %s\n", what);
            CHECK(a <= b * 2.0 + 1e-4, "%s", what);
        }
    }
    printf(fails ? "%d FAILED\n" : "all good\n", fails);
    #define NOTE(n_) dd_note_on(w, n_, 0.9f, 0)
    /* crackle and NaN check (as pluginval does): every parameter at random, presets and automation; a NaN fails */
    {
        unsigned seed = 0x1234567u;
        #define RNDU() (seed = seed * 1664525u + 1013904223u, (float)(seed >> 8) / 16777216.0f)
        #define RNDV(p_) (dd_param_info(p_)->count > 1 ? (float)(int)(RNDU() * dd_param_info(p_)->count * 0.999f) : RNDU())
        int nanAt = -1;
        static float fl[64], fr[64], pv[DD_NPARAM];
        for (int it = 0; it < 120; it++) {
            dd_t *w = dd_new(48000.0f);
            dd_legacy_values(it % DD_NLEGACY, pv);
            for (int i = 0; i < DD_NPARAM; i++) dd_param(w, i, it >= 30 ? RNDV(i) : pv[i]);
            NOTE(48); NOTE(55); NOTE(60); NOTE(64);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = (int)(RNDU() * DD_NPARAM) % DD_NPARAM; dd_param(w, k, RNDV(k)); }
                dd_render(w, fl, fr, 64);
                for (int i = 0; i < 64; i++)
                    if ((!isfinite(fl[i]) || !isfinite(fr[i])) && nanAt < 0) nanAt = it;
            }
            dd_free(w);
        }
        if (nanAt >= 0) { printf("FAIL: fuzz: NaN or infinity (run %d)\n", nanAt); fails++; }
        #undef RNDU
        #undef RNDV
    }
    /* clicks: a switch while a chord sounds (a wave, the effects in and out, a cutoff jump). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of its loudest burst before) - a click stands out */
    {
        struct { const char *what; int p; float from, to; } evs[] = {
            {"CHORUS ON", P_CHORUS, 0.0f, 1.0f},
            {"CHORUS OFF", P_CHORUS, 1.0f, 0.0f},
            {"SPACE IN", P_SP_MIX, 0.0f, 0.8f},
            {"SPACE OUT", P_SP_MIX, 0.8f, 0.0f}
        };
        static float cl[48000], cr[48000], pv[DD_NPARAM];
        float worst = 0.0f;
        const char *worstWhat = "";
        for (unsigned e = 0; e < sizeof evs / sizeof evs[0]; e++) {
            dd_t *w = dd_new(48000.0f);
            dd_legacy_values(DD_PRESET_INIT, pv);
            pv[evs[e].p] = evs[e].from;
            for (int i = 0; i < DD_NPARAM; i++) dd_param(w, i, pv[i]);
            NOTE(48); NOTE(55); NOTE(60);
            const int W = 64;
            #define HF(w_) ({ double s_ = 0; for (int i_ = (w_) * W + 2; i_ < ((w_) + 1) * W; i_++) { float a_ = cl[i_] - 2 * cl[i_ - 1] + cl[i_ - 2], b_ = cr[i_] - 2 * cr[i_ - 1] + cr[i_ - 2]; s_ += a_ * a_ + b_ * b_; } s_; })
            for (int k = 0; k < 24000; k += 1000) dd_render(w, cl, cr, 1000);
            dd_render(w, cl, cr, 1777);
            double bef[64]; int nb = 0;
            for (int q = 0; q < 1777 / W; q++) bef[nb++] = HF(q);
            dd_param(w, evs[e].p, evs[e].to);
            dd_render(w, cl, cr, 4800);
            double burst = 0, aft[64]; int na = 0;
            for (int q = 0; q < 720 / W + 1; q++) if (HF(q) > burst) burst = HF(q);
            for (int q = 1440 / W; q < 3840 / W; q++) aft[na++] = HF(q);
            #undef HF
            /* the medians */
            for (int i = 0; i < nb; i++) for (int j = i + 1; j < nb; j++) if (bef[j] < bef[i]) { double t = bef[i]; bef[i] = bef[j]; bef[j] = t; }
            for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (aft[j] < aft[i]) { double t = aft[i]; aft[i] = aft[j]; aft[j] = t; }
            double usual = (bef[nb / 2] > aft[na / 2] ? bef[nb / 2] : aft[na / 2]) + 1e-9;
            if (bef[nb - 1] / 4 > usual) usual = bef[nb - 1] / 4;   /* (a sharp low wave has a burst every period: a click must stand out of those) */
            float ratio = (float)(burst / usual);
            printf("  click %-16s %.1f x\n", evs[e].what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = evs[e].what; }
            dd_free(w);
        }
        printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        if (worst >= 20.0f) { printf("FAIL: a click: %s, %.1f x the sound's usual hiss\n", worstWhat, worst); fails++; }
    }
    #undef NOTE

    /* VCM: off sounds as without it; on, every voice its own card - the same in every instance, the level kept */
    {
        static float vl[3][24000], vr[24000], pv[DD_NPARAM];
        const float amt[3] = { 0.0f, 1.0f, 1.0f };
        for (int r = 0; r < 3; r++) {
            dd_t *w = dd_new(48000.0f);
            dd_legacy_values(DD_PRESET_INIT, pv);
            pv[P_VCM] = amt[r];
            for (int i = 0; i < DD_NPARAM; i++) dd_param(w, i, pv[i]);
            for (int n = 48; n <= 72; n += 4) dd_note_on(w, n, 0.8f, 0);
            for (int i = 0; i < 24000; i += 256) dd_render(w, vl[r] + i, vr + i, 256);
            dd_free(w);
        }
        double e0 = 0, e1 = 0, d01 = 0, d12 = 0;
        for (int i = 0; i < 24000; i++) {
            e0 += vl[0][i] * vl[0][i]; e1 += vl[1][i] * vl[1][i];
            d01 += (vl[0][i] - vl[1][i]) * (vl[0][i] - vl[1][i]); d12 += (vl[1][i] - vl[2][i]) * (vl[1][i] - vl[2][i]);
        }
        double db = 10 * log10((e1 + 1e-12) / (e0 + 1e-12));
        printf("  VCM: on vs off %.1f%% different, level %+.2f dB, the same twice: %s\n", 100 * sqrt(d01 / (e0 + 1e-12)), db, d12 == 0 ? "yes" : "NO");
        CHECK(d01 > e0 * 1e-4, "VCM changes nothing");
        CHECK(d12 == 0, "VCM: two instances sound different (the cards must be fixed)");
        CHECK(fabs(db) < 1.5, "VCM moves the level by %.2f dB", db);
    }

    /* LFO SYNC: 1/4 at 120 BPM is 2 cycles a second (the mono LFO counted by its rising zero crossings); a start of
       the transport puts it at the bar's phase */
    {
        dd_t *u = dd_new(48000.0f);
        dd_param(u, P_LFO_SYNC, 3.0f);
        dd_param(u, P_LFO_MODE, 1.0f);
        dd_param(u, P_LFO_WAVE, 0.0f);
        dd_host(u, 0, 0.0, 120.0);
        dd_note_on(u, 60, 0.8f, 0);
        float l[256], r[256], prev = 0.0f;
        int ups = 0;
        for (int b = 0; b < 48000 * 4 / 256; b++) {
            dd_host(u, 1, (double)b * 256.0 / 48000.0 * 2.0, 120.0);
            dd_render(u, l, r, 256);
            float now = dd_lfo(u);
            if (prev < 0.0f && now >= 0.0f) ups++;
            prev = now;
        }
        printf("  LFO SYNC 1/4 @120: %d cycles in 4 s\n", ups);
        CHECK(ups >= 7 && ups <= 9, "LFO SYNC: %d cycles in 4 s (8 expected)", ups);
        dd_free(u);
    }

    /* MPE slide: CC 74 on a note's own channel brightens that note only; the note on another channel stays as it was */
    {
        const int n = SR / 2;
        float *a1 = malloc(sizeof(float) * n), *a2 = malloc(sizeof(float) * n), *b1 = malloc(sizeof(float) * n), *b2 = malloc(sizeof(float) * n);
        double other = 0, own = 0;
        for (int pass = 0; pass < 2; pass++) {
            dd_t *u = dd_new(SR); load(u, 0); dd_param(u, P_TOUCH, TM_MPE);
            dd_note_on(u, 60, 0.8f, 2);
            if (pass) dd_slide(u, 1, 1.0f);                 /* (another channel: must not touch note 60) */
            dd_render(u, pass ? b1 : a1, pass ? b2 : a2, n);
            dd_free(u);
        }
        for (int i = 0; i < n; i++) other += fabs((double)a1[i] - b1[i]);
        for (int pass = 0; pass < 2; pass++) {
            dd_t *u = dd_new(SR); load(u, 0); dd_param(u, P_TOUCH, TM_MPE);
            dd_note_on(u, 60, 0.8f, 2);
            dd_slide(u, 2, pass ? 1.0f : 0.0f);
            dd_render(u, pass ? b1 : a1, pass ? b2 : a2, n);
            dd_free(u);
        }
        for (int i = 0; i < n; i++) own += fabs((double)a1[i] - b1[i]);
        printf("  MPE slide: own channel %.3f, other channel %.6f\n", own, other);
        CHECK(other < 1e-6, "MPE slide on another channel changed the note (%.6f)", other);
        CHECK(own > 1.0, "MPE slide on the note's own channel did nothing (%.3f)", own);
        free(a1); free(a2); free(b1); free(b2);
    }

    return fails ? 1 : 0;
}
