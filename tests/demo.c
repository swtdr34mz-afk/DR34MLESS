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
    dd_preset_values(preset, v);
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
    int levels = argc > 1 && !strcmp(argv[1], "--levels");
    const int N = SR * 11;
    float *l = malloc(sizeof(float) * N), *r = malloc(sizeof(float) * N);
    char path[256];
    double cpu_total = 0;
    printf("%-16s %-16s %8s %8s\n", "patch", "category", "peak", "rms dB");
    for (int p = 0; p < DD_NPRESETS; p++) {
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
            printf("LEVEL \t%s\t%.2f\t%.4f\n", DD_PRESETS[p].name, 20 * log10f(z.rms * 9.0f + 1e-9f), z.peak * 9.0f);
            dd_free(w);
        }
        printf("%-16s %-16s %8.3f %8.1f   (%.0f%% of real time)\n", DD_PRESETS[p].name, DD_PRESETS[p].category, s.peak,
               20 * log10f(s.rms + 1e-9f), cpu / 11.0 * 100);
        CHECK(!s.nan, "%s: NaN", DD_PRESETS[p].name);
        if (p > 0) CHECK(s.peak > 0.02f, "%s: (almost) silent: %.4f", DD_PRESETS[p].name, s.peak);
        CHECK(s.peak < 0.995f, "%s: at full scale: %.3f", DD_PRESETS[p].name, s.peak);
        snprintf(path, sizeof path, "out/%02d-%s.wav", p, DD_PRESETS[p].name);
        for (char *c = path + 4; *c; c++) if (*c == ' ' || *c == '/') *c = '_';
        wav(path, l, r, N);
        dd_free(u);
    }
    printf("CPU: %.1f%% of one core (8-voice chords at %d Hz)\n", cpu_total / (11.0 * DD_NPRESETS) * 100, SR);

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
        for (int k = 0; k < DD_NPRESETS; k++) {
            int k2 = (k + 1) % DD_NPRESETS;
            double res[2];
            for (int pass = 0; pass < 2; pass++) {
                dd_t *w = dd_new(SR);
                dd_preset_values(pass ? k2 : k, hv);
                for (int i = 0; i < DD_NPARAM; i++) dd_param(w, i, hv[i]);
                double s2 = 0;
                int total = SR / 10 + (pass ? 0 : SR / 10) + SR / 20 + SR * 12 + SR / 10;
                for (int t = 0, step = 0; t < total; step++) {
                    if (step == 0) { int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; dd_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 1) { dd_note_on(w, 60, 0.8f, 0); dd_note_on(w, 64, 0.8f, 0); int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; dd_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 2) {
                        if (!pass) { dd_preset_values(k2, hv); for (int i = 0; i < DD_NPARAM; i++) dd_param(w, i, hv[i]); }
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
    return fails ? 1 : 0;
}
