/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* Every factory patch at the sample rates hosts use, built with the address and undefined-behaviour sanitizers:
 * any read or write outside a buffer (the reverb's lines, the chorus, the pre-delay) stops it with the place.
 * Also: no NaN, nothing over full scale.
 *   (cc -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -o memcheck memcheck.c ../dsp/[a-z]*.c -lm) */
#include "../dsp/dd.h"
#include "../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const float rates[] = { 44100, 48000, 88200, 96000 };
    const int B = 256;
    float *l = malloc(sizeof(float) * B), *r = malloc(sizeof(float) * B);
    int fails = 0;
    for (int ri = 0; ri < 4; ri++) {
        float sr = rates[ri];
        dd_t *u = dd_new(sr);
        for (int p = 0; p < DD_NPRESETS; p++) {
            float v[DD_NPARAM];
            dd_preset_values(p, v);
            for (int i = 0; i < DD_NPARAM; i++) dd_param(u, i, v[i]);
            const int notes[] = { 36, 43, 48, 55, 60, 64, 67, 72 };
            float peak = 0; int bad = 0;
            for (int k = 0; k < 8; k++) {
                dd_note_on(u, notes[k], k % 3 ? 0.6f : 1.0f, 0);
                for (int b = 0; b < (int)(sr * 0.3f) / B; b++) {
                    dd_channel_pressure(u, 0, (float)(b % 20) / 20.0f);
                    dd_render(u, l, r, B);
                    for (int i = 0; i < B; i++) { if (!isfinite(l[i]) || !isfinite(r[i])) bad++; peak = fmaxf(peak, fmaxf(fabsf(l[i]), fabsf(r[i]))); }
                }
                if (k % 2) dd_note_off(u, notes[k - 1], 0);
            }
            for (int k = 0; k < 8; k++) dd_note_off(u, notes[k], 0);
            for (int b = 0; b < (int)(sr * 3.0f) / B; b++) {
                dd_render(u, l, r, B);
                for (int i = 0; i < B; i++) { if (!isfinite(l[i]) || !isfinite(r[i])) bad++; peak = fmaxf(peak, fmaxf(fabsf(l[i]), fabsf(r[i]))); }
            }
            if (bad || peak >= 1.0f) { printf("FAIL %.0f Hz %-16s peak %.3f nan %d\n", sr, DD_PRESETS[p].name, peak, bad); fails++; }
        }
        dd_free(u);
        printf("%.0f Hz: every patch played\n", sr);
    }
    free(l); free(r);
    printf(fails ? "%d FAILED\n" : "memcheck: all good\n", fails);
    return fails ? 1 : 0;
}
