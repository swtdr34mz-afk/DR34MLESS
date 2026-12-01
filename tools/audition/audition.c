/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* A patch played as a musician would play it - chords swelling with pressure, a line with vibrato, bells struck -
 * written as a WAV, and measured: loudness, how much of it is hall (the tail after the last key against the
 * playing), stereo width. (tools/audition/spectrum.py measures brightness.)
 *   cc -O2 -o audition audition.c ../../dsp/[a-z]*.c -lm && ./audition <patch> out.wav [chords|line|bells|pad] [noat] */
#include "../../dsp/dd.h"
#include "../../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 48000
static float *L, *R; static int n, cap;
static dd_t *u;
static float at_now = 0, at_to = 0; static int use_at = 1;

static void run(float secs)
{
    int m = (int)(secs * SR);
    while (m > 0) {
        int b = m > 256 ? 256 : m;
        if (n + b > cap) { cap = (n + b) * 2; L = realloc(L, sizeof(float) * (size_t)cap); R = realloc(R, sizeof(float) * (size_t)cap); }
        at_now += (at_to - at_now) * 0.02f;
        if (use_at) dd_channel_pressure(u, 0, at_now);
        dd_render(u, L + n, R + n, b); n += b; m -= b;
    }
}
static void chord(const int *k, int c, float vel, float hold, float press)
{
    for (int i = 0; i < c; i++) dd_note_on(u, k[i], vel, 0);
    at_to = 0; run(hold * 0.35f); at_to = press; run(hold * 0.65f);
    for (int i = 0; i < c; i++) dd_note_off(u, k[i], 0);
    at_to = 0;
}

static void wav(const char *path)
{
    FILE *f = fopen(path, "wb"); if (!f) return;
    int bytes = n * 4;
    int hdr[11] = { 0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 0x00020001, SR, SR * 4, 0x00100004, 0x61746164, bytes };
    fwrite(hdr, 4, 11, f);
    for (int i = 0; i < n; i++) { short s[2] = { (short)lrintf(fmaxf(-1, fminf(1, L[i])) * 32767), (short)lrintf(fmaxf(-1, fminf(1, R[i])) * 32767) }; fwrite(s, 2, 2, f); }
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc < 3) return 1;
    int p = atoi(argv[1]);
    const char *mode = argc > 3 ? argv[3] : "chords";
    use_at = !(argc > 4 && !strcmp(argv[4], "noat"));
    u = dd_new(SR);
    float v[DD_NPARAM]; dd_preset_values(p, v);
    for (int i = 0; i < DD_NPARAM; i++) dd_param(u, i, v[i]);
    int end_play;
    if (!strcmp(mode, "line")) {
        /* a slow blues-ish line, legato, pressure leaning into the long notes */
        const int ln[] = { 60, 63, 65, 67, 70, 67, 65, 63, 60, 58, 60 };
        const float du[] = { 0.5f, 0.5f, 0.5f, 1.4f, 0.5f, 0.5f, 0.5f, 1.0f, 0.6f, 0.6f, 2.6f };
        for (int i = 0; i < 11; i++) {
            dd_note_on(u, ln[i], 0.55f + 0.05f * (float)(i % 4), 0);
            if (i) dd_note_off(u, ln[i - 1], 0);
            at_to = 0; run(du[i] * 0.4f); at_to = du[i] > 0.9f ? 0.85f : 0.3f; run(du[i] * 0.6f);
        }
        dd_note_off(u, 60, 0); at_to = 0;
    } else if (!strcmp(mode, "bells")) {
        const int b[] = { 72, 79, 76, 84, 74, 81, 77, 72 };
        for (int i = 0; i < 8; i++) { dd_note_on(u, b[i], 0.5f + 0.06f * (float)i, 0); run(0.12f); dd_note_off(u, b[i], 0); run(0.55f); }
        const int c[] = { 60, 67, 72, 76 }; chord(c, 4, 0.8f, 0.4f, 0.0f);
    } else if (!strcmp(mode, "pad")) {
        const int c1[] = { 48, 55, 62, 67, 70 }, c2[] = { 44, 51, 60, 63, 67 }, c3[] = { 46, 53, 62, 65, 70 };
        chord(c1, 5, 0.6f, 4.5f, 0.5f); chord(c2, 5, 0.55f, 4.5f, 0.6f); chord(c3, 5, 0.6f, 5.0f, 0.7f);
    } else if (!strcmp(mode, "low")) {
        const int c1[] = { 36, 43, 48 }, c2[] = { 32, 39, 44 }, c3[] = { 34, 41, 46 };
        chord(c1, 3, 0.7f, 3.0f, 0.6f); chord(c2, 3, 0.65f, 3.0f, 0.7f); chord(c3, 3, 0.75f, 3.5f, 0.8f);
    } else {
        /* brass: the Main Titles' way - a swelling chord, another, a lifted top line */
        const int c1[] = { 48, 55, 63, 67 }, c2[] = { 44, 51, 60, 63 }, c3[] = { 46, 53, 62, 65 };
        chord(c1, 4, 0.75f, 2.4f, 0.7f); chord(c2, 4, 0.7f, 2.4f, 0.75f);
        dd_note_on(u, 46, 0.8f, 0); dd_note_on(u, 53, 0.8f, 0); dd_note_on(u, 62, 0.85f, 0);
        at_to = 0; run(0.8f); dd_note_on(u, 70, 0.9f, 0); at_to = 0.6f; run(1.0f); dd_note_off(u, 70, 0);
        dd_note_on(u, 74, 0.95f, 0); at_to = 0.95f; run(2.2f);
        dd_note_off(u, 74, 0); dd_note_off(u, 46, 0); dd_note_off(u, 53, 0); dd_note_off(u, 62, 0); at_to = 0;
        (void)c3;
    }
    end_play = n;
    run(6.0f);
    wav(argv[2]);
    /* measures */
    double e = 0, et = 0, mid = 0, side = 0, pk = 0;
    for (int i = 0; i < end_play; i++) { e += L[i] * L[i] + R[i] * R[i]; mid += (L[i] + R[i]) * (L[i] + R[i]); side += (L[i] - R[i]) * (L[i] - R[i]); pk = fmax(pk, fmax(fabs(L[i]), fabs(R[i]))); }
    int t0 = end_play + SR / 4;      /* (a quarter second after: the release is the patch's, the rest the hall's) */
    for (int i = t0; i < t0 + SR * 2 && i < n; i++) et += L[i] * L[i] + R[i] * R[i];
    double rms = sqrt(e / (2.0 * end_play)), rmst = sqrt(et / (4.0 * SR));
    printf("%-14s %-6s  rms %6.1f dB  peak %5.2f  tail %6.1f dB  width %5.2f\n",
           DD_PRESETS[p].name, mode, 20 * log10(rms + 1e-9), pk, 20 * log10(rmst / rms + 1e-9), sqrt(side / (mid + 1e-12)));
    return 0;
}
