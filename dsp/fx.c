/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
#include "fx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TWO_PI 6.28318530718f

/* the lines' lengths at 44.1 kHz (samples): mutually prime, the hall's at SIZE 1 */
static const int AP_LEN[4] = { 142, 107, 379, 277 };
static const float AP_G[4] = { 0.72f, 0.72f, 0.64f, 0.64f };
static const float DL_MS[FX_NL] = { 29.3f, 31.7f, 34.1f, 37.9f, 41.3f, 43.7f, 47.1f, 50.9f,
                                    53.9f, 57.1f, 61.3f, 64.3f, 67.7f, 71.9f, 75.1f, 79.1f };
static const float MOD_HZ[FX_NL] = { 0.31f, 0.47f, 0.23f, 0.61f, 0.37f, 0.53f, 0.29f, 0.43f,
                                     0.27f, 0.41f, 0.57f, 0.33f, 0.49f, 0.21f, 0.39f, 0.51f };
/* the allpass inside each line's loop (samples at 44.1 kHz, prime): the echoes multiply with every pass, so the tail
   is dense from early on and the lines' own pitches (the metallic ring of a plain delay network) are smeared away */
static const int LAP_LEN[FX_NL] = { 113, 127, 149, 163, 181, 199, 223, 241, 263, 283, 307, 331, 353, 379, 401, 431 };
#define LAP_G 0.55f
#define CH_MAX_S 0.04f
#define PRE_MAX_S 0.16f
#define SIZE_TOP 1.7f

int dd_fx_init(dd_fx_t *f, float sr)
{
    memset(f, 0, sizeof *f);
    f->sr = sr;
    float k = sr / 44100.0f;
    f->chn = (int)(CH_MAX_S * sr) + 4;
    f->chb = (float *)calloc((size_t)f->chn * 2, sizeof(float));
    f->pren = (int)(PRE_MAX_S * sr) + 4;
    f->pre = (float *)calloc((size_t)f->pren, sizeof(float));
    int ok = f->chb && f->pre;
    for (int i = 0; i < 4; i++) {
        f->apn[i] = (int)(AP_LEN[i] * k) + 1;
        f->ap[i] = (float *)calloc((size_t)f->apn[i], sizeof(float));
        ok = ok && f->ap[i];
    }
    for (int i = 0; i < FX_NL; i++) {
        f->dln[i] = (int)(DL_MS[i] * 0.001f * sr * SIZE_TOP) + 64;
        f->dl[i] = (float *)calloc((size_t)f->dln[i], sizeof(float));
        ok = ok && f->dl[i];
        f->mod_ph[i] = (float)i * 0.71f;
        f->lapn[i] = (int)(LAP_LEN[i] * k) + 1;
        f->lap[i] = (float *)calloc((size_t)f->lapn[i], sizeof(float));
        ok = ok && f->lap[i];
    }
    if (!ok) { dd_fx_free(f); return 0; }
    return 1;
}

void dd_fx_free(dd_fx_t *f)
{
    free(f->chb); free(f->pre);
    for (int i = 0; i < 4; i++) free(f->ap[i]);
    for (int i = 0; i < FX_NL; i++) { free(f->dl[i]); free(f->lap[i]); }
    memset(f, 0, sizeof *f);
}

void dd_fx_clear(dd_fx_t *f)
{
    if (f->chb) memset(f->chb, 0, sizeof(float) * (size_t)f->chn * 2);
    if (f->pre) memset(f->pre, 0, sizeof(float) * (size_t)f->pren);
    for (int i = 0; i < 4; i++) if (f->ap[i]) memset(f->ap[i], 0, sizeof(float) * (size_t)f->apn[i]);
    for (int i = 0; i < FX_NL; i++) { if (f->dl[i]) memset(f->dl[i], 0, sizeof(float) * (size_t)f->dln[i]); f->dl_lp[i] = 0; if (f->lap[i]) memset(f->lap[i], 0, sizeof(float) * (size_t)f->lapn[i]); }
    f->ch_lp[0] = f->ch_lp[1] = 0; f->in_lp = 0; f->dc_x = f->dc_y = 0;
    f->ring_env = 0; f->ring_stage = 0;
}

void dd_fx_ring_trigger(dd_fx_t *f) { f->ring_stage = 1; }

static inline float rd(const float *b, int n, int w, float delay)
{
    /* a fractional read 'delay' samples behind the write position w */
    /* (never past the buffer: a delay longer than the line is held at its length, and a position that rounds up to
       the line's end - a tiny negative plus n, in float - wraps to its start. Reading past the end picked up
       whatever lay there in memory: on some systems now and then a huge value - a burst through the reverb) */
    if (delay > (float)(n - 2)) delay = (float)(n - 2);
    if (delay < 0.0f) delay = 0.0f;
    float p = (float)w - delay;
    if (p < 0) p += (float)n;
    int i0 = (int)p; float fr = p - (float)i0;
    if (i0 >= n) i0 -= n;
    if (i0 < 0) i0 = 0;
    int i1 = i0 + 1 >= n ? 0 : i0 + 1;
    return b[i0] + (b[i1] - b[i0]) * fr;
}

void dd_fx_run(dd_fx_t *f, const dd_fx_set_t *s, const float *in, float *l, float *r, int n)
{
    const float sr = f->sr, isr = 1.0f / sr;
    /* ring */
    const float ra = s->ring_atk > 0.0015f ? isr / s->ring_atk : 1.0f;
    const float rdc = s->ring_dec > 0.0f ? expf(-isr / (s->ring_dec * 0.3f)) : 1.0f;
    /* chorus */
    const float chc = expf(-TWO_PI * 7000.0f * isr);
    /* space */
    float size = 0.35f + 1.35f * s->size;
    if (size > SIZE_TOP) size = SIZE_TOP;
    float lens[FX_NL], gains[FX_NL];
    for (int i = 0; i < FX_NL; i++) {
        lens[i] = DL_MS[i] * 0.001f * sr * size;
        /* (the loop's whole length: the line and its allpass) */
        gains[i] = powf(10.0f, -3.0f * (lens[i] + (float)f->lapn[i]) / (s->decay_s * sr));
        if (gains[i] > 0.9995f) gains[i] = 0.9995f;
    }
    const float damp = expf(-TWO_PI * (12000.0f * powf(0.06f, s->damp)) * isr);   /* 12 kHz .. 700 Hz in the loop */
    const float inc = expf(-TWO_PI * 9000.0f * isr);                                /* (a band-limited input, as the old digital halls had) */
    const float pre = s->pre_s * sr;
    const float dry = s->space ? 1.0f - 0.55f * s->mix : 1.0f, wet = s->space ? 1.35f * s->mix : 0.0f;

    for (int k = 0; k < n; k++) {
        /* (a DC blocker first: the pulses at 90% carry some) */
        float x = in[k];
        float y = x - f->dc_x + 0.9995f * f->dc_y; f->dc_x = x; f->dc_y = y; x = y;
        /* the ring modulator */
        if (s->ring > 0.0f) {
            if (f->ring_stage == 1) { f->ring_env += ra; if (f->ring_env >= 1.0f) { f->ring_env = 1.0f; f->ring_stage = s->ring_dec > 0.0f ? 2 : 3; } }
            else if (f->ring_stage == 2) f->ring_env *= rdc;
            else if (f->ring_stage == 0) f->ring_env = (s->ring_atk <= 0.0015f && s->ring_dec <= 0.0f) ? 1.0f : f->ring_env;
            float depth = s->ring * ((s->ring_atk <= 0.0015f && s->ring_dec <= 0.0f) ? 1.0f : f->ring_env);
            f->ring_ph += (double)(s->ring_hz * isr);
            if (f->ring_ph >= 1.0) f->ring_ph -= 1.0;
            float c = sinf(TWO_PI * (float)f->ring_ph);
            x = x * (1.0f - depth) + x * c * depth * 1.4f;
        }
        float L = x, R = x;
        /* chorus: two dark lines moving against each other */
        if (s->chorus) {
            f->ch_ph += s->ch_hz * isr; if (f->ch_ph >= 1.0f) f->ch_ph -= 1.0f;
            float m0 = sinf(TWO_PI * f->ch_ph), m1 = sinf(TWO_PI * f->ch_ph + 1.9f);
            float *b0 = f->chb, *b1 = f->chb + f->chn;
            b0[f->chw] = x; b1[f->chw] = x;
            float base = 0.0075f * sr, dep = 0.0055f * sr * s->ch_depth;
            float w0 = rd(b0, f->chn, f->chw, base + dep * m0), w1 = rd(b1, f->chn, f->chw, base * 1.13f + dep * m1);
            f->ch_lp[0] = w0 + (f->ch_lp[0] - w0) * chc; f->ch_lp[1] = w1 + (f->ch_lp[1] - w1) * chc;
            if (++f->chw >= f->chn) f->chw = 0;
            L = 0.62f * x + 0.62f * f->ch_lp[0];
            R = 0.62f * x + 0.62f * f->ch_lp[1];
        }
        /* tremolo: from side to side */
        if (s->trem) {
            f->trem_ph += s->trem_hz * isr; if (f->trem_ph >= 1.0f) f->trem_ph -= 1.0f;
            float m = sinf(TWO_PI * f->trem_ph) * s->trem_depth;
            L *= 1.0f - 0.5f * (1.0f + m) * s->trem_depth + 0.5f * s->trem_depth * s->trem_depth;
            R *= 1.0f - 0.5f * (1.0f - m) * s->trem_depth + 0.5f * s->trem_depth * s->trem_depth;
        }
        /* SPACE */
        if (s->space) {
            float mono = 0.5f * (L + R);
            f->pre[f->prew] = mono;
            float p = pre > 1.0f ? rd(f->pre, f->pren, f->prew, pre) : mono;
            if (++f->prew >= f->pren) f->prew = 0;
            f->in_lp = p + (f->in_lp - p) * inc;
            float d = f->in_lp;
            for (int i = 0; i < 4; i++) {
                float *b = f->ap[i];
                float z = b[f->apw[i]];
                float v = d + AP_G[i] * z;
                b[f->apw[i]] = v;
                d = z - AP_G[i] * v;
                if (++f->apw[i] >= f->apn[i]) f->apw[i] = 0;
            }
            float o[FX_NL];
            for (int i = 0; i < FX_NL; i++) {
                f->mod_ph[i] += MOD_HZ[i] * isr; if (f->mod_ph[i] >= 1.0f) f->mod_ph[i] -= 1.0f;
                float len = lens[i] + (14.0f + 0.7f * (float)i) * (sr / 44100.0f) * sinf(TWO_PI * f->mod_ph[i]);
                float v = rd(f->dl[i], f->dln[i], f->dlw[i], len);
                {   /* the loop's allpass */
                    float *b = f->lap[i];
                    float z = b[f->lapw[i]];
                    float w = v + LAP_G * z;
                    b[f->lapw[i]] = w;
                    v = z - LAP_G * w;
                    if (++f->lapw[i] >= f->lapn[i]) f->lapw[i] = 0;
                }
                f->dl_lp[i] = v + (f->dl_lp[i] - v) * damp;
                o[i] = f->dl_lp[i] * gains[i];
            }
            /* the Hadamard matrix (fast, normalised) */
            for (int h = 1; h < FX_NL; h <<= 1)
                for (int i = 0; i < FX_NL; i += h << 1)
                    for (int j = i; j < i + h; j++) { float a = o[j], b = o[j + h]; o[j] = a + b; o[j + h] = a - b; }
            const float nrm = 0.25f;               /* 1 / sqrt(16) */
            for (int i = 0; i < FX_NL; i++) {
                float v = o[i] * nrm + d * ((i & 1) ? -0.3536f : 0.3536f);
                f->dl[i][f->dlw[i]] = v;
                if (++f->dlw[i] >= f->dln[i]) f->dlw[i] = 0;
            }
            /* (each side from eight lines of its own, signs mixed: wide, and never the same) */
            float wl = f->dl_lp[0] + f->dl_lp[2] - f->dl_lp[4] + f->dl_lp[6] - f->dl_lp[8] + f->dl_lp[10] + f->dl_lp[12] - f->dl_lp[14];
            float wr = f->dl_lp[1] - f->dl_lp[3] + f->dl_lp[5] + f->dl_lp[7] + f->dl_lp[9] - f->dl_lp[11] + f->dl_lp[13] - f->dl_lp[15];
            L = L * dry + wl * wet * 0.5f;
            R = R * dry + wr * wet * 0.5f;
        }
        l[k] = L; r[k] = R;
    }
}
