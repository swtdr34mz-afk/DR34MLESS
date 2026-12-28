/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The sliders' curves: from a slider's 0..1 (0: the least) to its unit. Shared by the engine and the display. */
#pragma once
#include <math.h>

static inline float dc_bip(float v) { return (v - 0.5f) * 2.0f; }                          /* -1 .. 1 */
static inline float dc_bip2(float v) { float e = dc_bip(v); return e * fabsf(e); }         /* fine near the middle */
/* the envelopes: 1 ms (A) or 5 ms (D, R) .. the menu's longest time */
static inline float dc_attack(float v, float maxs) { return 0.001f * powf(maxs / 0.001f, v); }
static inline float dc_decay(float v, float maxs) { return 0.005f * powf(maxs / 0.005f, v); }
static const float DC_ATK_MAX[] = { 1, 2, 5, 10, 20, 50, 100 };
static const float DC_DR_MAX[] = { 15, 30, 60, 150 };
/* 0 .. 70 Hz: the last 5 % of the travel slow it down to a standstill (above: as before, 0.33 .. 70 Hz) */
static inline float dc_pwm_speed(float v)
{
    const float knee = 0.05f, at_knee = 0.33133f;        /* 0.25 * 280^0.05 */
    return v < knee ? at_knee * (v > 0.0f ? v : 0.0f) / knee : 0.25f * powf(280.0f, v);
}
/* 50 .. 97 %: as before up to 86 % (90 % of the travel), the last bit narrows on to a thin, nasal 97 % */
static inline float dc_pw(float v) { return v <= 0.9f ? 0.5f + 0.4f * v : 0.86f + 1.1f * (v - 0.9f); }
/* 0 .. 25 Hz: the last 5 % of the travel slow it down to a standstill (above: as before, 0.84 .. 25 Hz) */
static inline float dc_lfo(float v)
{
    const float knee = 0.05f, at_knee = 0.83514f;        /* 0.7 * (25 / 0.7)^0.05 */
    return v < knee ? at_knee * (v > 0.0f ? v : 0.0f) / knee : 0.7f * powf(25.0f / 0.7f, v);
}
/* the filters (at middle C; they follow the keys): LPF 30 Hz .. open, HPF open .. 12 kHz */
static inline float dc_lpf_oct(float v) { return v * 10.0f; }                              /* octaves over 30 Hz */
static inline float dc_lpf(float v) { return 30.0f * exp2f(dc_lpf_oct(v)); }
static inline float dc_hpf(float v) { return 12.0f * exp2f(v * 10.0f); }
static inline float dc_q(float v) { return 0.55f + 6.0f * v * v; }                          /* no self-oscillation */
static inline float dc_il(float v) { return -5.0f * v; }                                   /* 0 .. -5 (octaves for the LPF) */
static inline float dc_al(float v) { return 10.0f * v; }                                   /* 0 .. +10 octaves: from LPF 0 all the way open */
static inline float dc_coarse(float v) { return dc_bip(v) * 5.0f; }                        /* +-5 semitones */
static inline float dc_fine(float v) { return dc_bip(v); }                                 /* +-1 semitone */
static inline float dc_detune(float v) { return dc_bip2(v); }                              /* +-1 semitone, fine near 0 */
static const float DC_FEET[] = { -12, 0, 7, 12, 19, 24 };                                   /* 16' 8' 5 1/3' 4' 2 2/3' 2' */
static inline float dc_porta(float v) { return v < 0.01f ? 0.0f : 0.004f * powf(500.0f, v); }   /* s an octave */
static inline float dc_sustain(float v) { return 0.05f * powf(300.0f, v); }                /* 50 ms .. 15 s */
static inline float dc_drift(float v) { return 3.0f * v; }                                 /* Hz */
static inline float dc_ring_speed(float v) { return 0.5f * powf(4000.0f, v); }             /* 0.5 Hz .. 2 kHz */
static inline float dc_ring_time(float v) { return 0.002f * powf(2500.0f, v); }            /* 2 ms .. 5 s */
static inline float dc_ch_speed(float v) { return 0.1f * powf(80.0f, v); }                 /* 0.1 .. 8 Hz */
static inline float dc_trem_speed(float v) { return 0.3f * powf(40.0f, v); }               /* 0.3 .. 12 Hz */
static inline float dc_sp_pre(float v) { return 0.15f * v; }                               /* 0 .. 150 ms */
static inline float dc_sp_decay(float v) { return 0.4f * powf(75.0f, v); }                 /* 0.4 .. 30 s */
static inline float dc_swell(float v) { return 0.05f * powf(80.0f, v); }                   /* 50 ms .. 4 s */
static const float DC_BEND[] = { 1, 2, 3, 5, 7, 12, 24 };
static const float DC_RIB[] = { 2, 5, 7, 12, 24 };
static inline float dc_tune(float v) { return dc_bip(v) * 50.0f; }                         /* cents */
static inline float dc_db6(float v) { return dc_bip(v) * 6.0f; }
static const int DC_KB_WIDTH[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
