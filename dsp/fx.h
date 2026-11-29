/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* After the voices: the expander's RING MODULATOR (on the mono sum, its depth swept by its own attack / decay from
 * each first key), CHORUS (two bucket-brigade lines, dark, moving against each other: stereo) and TREMOLO (the
 * level swaying from side to side), then SPACE - a long, dark, slowly moving hall after the Lexicon 224: a
 * pre-delay, a band-limited input, four diffusers, eight delay lines feeding each other (a Hadamard matrix), each
 * damped and its length gently modulated. */
#pragma once
#include <stdint.h>

typedef struct {
    float sr;
    /* ring */
    double ring_ph; float ring_env; int ring_stage;    /* 0 idle, 1 attack, 2 decay, 3 hold */
    /* chorus */
    float *chb; int chn, chw; float ch_ph, ch_lp[2];
    float trem_ph;
    /* space */
    float *pre; int pren, prew;
    float in_lp;
    float *ap[4]; int apn[4], apw[4];
    float *dl[8]; int dln[8], dlw[8]; float dl_lp[8]; float mod_ph[8];
    float hold_size;
    float dc_x, dc_y;
} dd_fx_t;

typedef struct {
    float ring, ring_hz, ring_atk, ring_dec;           /* depth 0..1, Hz, s (dec 0: holds) */
    int chorus; float ch_hz, ch_depth;
    int trem; float trem_hz, trem_depth;
    int space; float pre_s, size, decay_s, damp, mix;
} dd_fx_set_t;

int dd_fx_init(dd_fx_t *f, float sr);                  /* 0: no memory */
void dd_fx_free(dd_fx_t *f);
void dd_fx_clear(dd_fx_t *f);
void dd_fx_ring_trigger(dd_fx_t *f);                    /* a key down while none was */
/* in: the mono sum (n samples); out: l, r */
void dd_fx_run(dd_fx_t *f, const dd_fx_set_t *s, const float *in, float *l, float *r, int n);
