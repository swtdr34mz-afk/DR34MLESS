/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* DR34MLESS: an 8-voice dual-layer synthesizer in the manner of the great polysynths of the late seventies.
 *
 *   a voice     two complete synths, LAYER I and LAYER II, played together and mixed by MIX I/II
 *   a layer     one VCO (SQUARE with its own PWM LFO, SAW, a SINE that skips the filters, NOISE), a 12 dB high-pass
 *               and a 12 dB low-pass in series (a band-pass: the brass), the IL/AL filter envelope (IL: how
 *               far below the cutoff sliders it starts and ends, AL: how far above it peaks, A D R - no sustain: the
 *               sliders themselves are its sustain), VCF LEVEL and SINE into the VCA, an ADSR, LEVEL; velocity
 *               (INITIAL) and pressure (AFTER) to brilliance and level, each layer its own
 *   master      PITCH (COARSE, FINE), DETUNE CH II, FEET I / II (16' .. 2', the fifths too), the SUB OSCILLATOR (an LFO:
 *               sine, saw, ramp, square, random, EXT = the mod wheel) to VCO, VCF and VCA, MIX I/II, BRIL., RESO.,
 *               TOUCH RESPONSE (velocity: the bend up into the note; pressure: the LFO's speed, its depth to VCO and
 *               VCF), KEYBOARD CONTROL (brilliance and level at the low and the high end), PORTAMENTO / GLISSANDO,
 *               SUSTAIN (the release with the pedal down) and SUSTAIN I / II (the playback modes)
 *   the menu    POLY / MONO / UNISON, the drift, the HPF's envelope polarity, the LFO's depth and mode, the PWM LFOs
 *               together or apart, the envelopes' longest times, the bend range, the mod wheel's destination
 *   effects     the RING MODULATOR (depth, speed, its attack and decay), CHORUS and TREMOLO
 *   SPACE       a long, dark, slowly moving hall
 *   VCM         each voice (and each of its layers) a card of its own: a few cents, its filters a little brighter or
 *               darker, its envelopes a shade quicker or slower, its level - fixed, the same every time (swtd_vcm.h)
 *   touch       poly aftertouch, channel pressure (all held notes, or the newest only), MPE, or SWELL: the pressure
 *               made by holding the key (for keyboards without aftertouch); the RIBBON (a slide)
 *
 * One dd_t is one instance; parameters are floats in their own units (a slider 0..1 with 0 = least, a choice its
 * index). All calls from one thread (the audio thread). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --------------------------------------------------------------------- a layer's parameters --- */
enum {
    LP_PWM_SPEED, LP_PWM, LP_PW, LP_SQUARE, LP_SAW, LP_NOISE,
    LP_HPF, LP_RESH, LP_LPF, LP_RESL, LP_IL, LP_AL, LP_FA, LP_FD, LP_FR,
    LP_VCF_LEVEL, LP_SINE, LP_A, LP_D, LP_S, LP_R, LP_LEVEL,
    LP_IBRIL, LP_ILEVEL, LP_ABRIL, LP_ALEVEL,
    LP_COUNT
};
#define DD_NLAYER 2
#define LP(l, p) ((l) * LP_COUNT + (p))          /* layer l's parameter p (I: 0, II: 1) */

enum {
    P_LAYERS = 0,
    /* master */
    P_COARSE = DD_NLAYER * LP_COUNT, P_FINE, P_DETUNE, P_FEET1, P_FEET2,
    P_LFO_WAVE, P_LFO_SPEED, P_LFO_VCO, P_LFO_VCF, P_LFO_VCA,
    P_MIX, P_BRIL, P_RESO,
    P_TR_PBEND, P_TR_SPEED, P_TR_VCO, P_TR_VCF,
    P_KB_BLO, P_KB_BHI, P_KB_LLO, P_KB_LHI,
    P_PORTA, P_GLISS, P_SUSTAIN, P_PLAYBACK,
    /* the menu (saved with the patch) */
    P_VMODE, P_VOICES, P_DRIFT, P_HPF_MOD, P_LFO_DEPTH, P_LFO_MODE, P_PWM_MODE, P_ATK_MAX, P_DR_MAX,
    P_BEND, P_MOD_DEST, P_MOD_POL, P_PRESET_VOL, P_KB_WIDTH,
    /* the expander */
    P_RING, P_RING_SPEED, P_RING_ATK, P_RING_DEC, P_CHORUS, P_CH_SPEED, P_CH_DEPTH, P_TREM, P_TREM_SPEED, P_TREM_DEPTH,
    /* SPACE */
    P_SPACE, P_SP_PRE, P_SP_SIZE, P_SP_DECAY, P_SP_DAMP, P_SP_MIX,
    /* touch, ribbon */
    P_SWELL_TIME, P_SWELL_DEPTH, P_RIBBON, P_RIB_RANGE,
    /* the instrument (not the patch's) */
    P_TOUCH, P_TUNE, P_VOLUME, P_EDIT_LAYER,
    /* LOW SPLIT: below the split point one more voice, the same sound, 0 / 1 / 2 octaves down */
    P_SPLIT, P_SPLIT_NOTE,
    /* VCM (voice component modeling): every voice its own small, fixed deviations - 0: off (saved with the patch) */
    P_VCM,
    /* LFO SYNC: the sub oscillator on the host's tempo (0: OFF, its SPEED slider) - added later, at the end */
    P_LFO_SYNC,
    DD_NPARAM
};
#define P_MASTER P_COARSE

enum { PK_SLIDER, PK_BIPOLAR, PK_CHOICE, PK_SWITCH };
typedef struct {
    const char *name;                    /* "I LPF" */
    uint8_t kind;
    uint8_t count;                       /* PK_CHOICE: the choices */
    uint8_t top_min;                     /* the panel's slider has its least at the top (the old way) */
    float def;                           /* the default (INIT) */
    const char *const *choice;           /* PK_CHOICE: their names */
    const char *bottom, *top;            /* the panel's printed ends ("SHORT", "LONG") */
} dd_param_t;
extern const dd_param_t DD_LAYER_PARAMS[LP_COUNT];
extern const dd_param_t DD_MASTER_PARAMS[DD_NPARAM - P_MASTER];
const dd_param_t *dd_param_info(int p);
float dd_param_max(int p);               /* 1 for a slider or a switch, count - 1 for a choice */
void dd_value_text(int p, float v, char *out, int len);   /* "2.45 kHz" */
const char *dd_param_label(int p);       /* the name without the layer ("LPF") */
int dd_param_layer(int p);               /* 0, 1 for a layer's, -1 master */

/* the choices */
enum { FT_16, FT_8, FT_5, FT_4, FT_2_23, FT_2, NFEET };
enum { LW_SINE, LW_SAW, LW_RAMP, LW_SQUARE, LW_RANDOM, LW_EXT, NLW };
enum { VM_POLY, VM_MONO, VM_UNISON };
enum { PB_SUSTAIN1, PB_SUSTAIN2 };
enum { MD_LFO_VCO, MD_LFO_VCF, MD_LFO_VCA, MD_BRIL, MD_PORTA, MD_PWM1, MD_PWM2, MD_PWM12, MD_DETUNE, MD_FEET1, MD_FEET2, NMD };
enum { TM_CHANNEL, TM_LAST, TM_SWELL, TM_MPE };
enum { EL_I, EL_II, EL_BOTH };
enum { SP_OFF, SP_OCT0, SP_OCT1, SP_OCT2 };
#define DD_SPLIT_LO 24                   /* P_SPLIT_NOTE's choice 0: C1 (MIDI 24) .. C6 */

/* -------------------------------------------------------------------------------- the engine --- */
typedef struct dd dd_t;
dd_t *dd_new(float sample_rate);
void dd_free(dd_t *u);
void dd_set_rate(dd_t *u, float sample_rate);   /* (silences) */
/* patches saved before LEVEL went down to silence (LEVEL then started at 12 %): their LEVEL in today's values */
void dd_level_v1(float *v);
/* patches saved while AL reached only 5 octaves: their AL in today's values (same sweep) */
void dd_al_v1(float *v);
void dd_param(dd_t *u, int p, float v);
float dd_get(const dd_t *u, int p);

void dd_note_on(dd_t *u, int note, float vel, int channel);   /* vel 0..1; channel 0..15 (MPE: the note's own) */
void dd_note_off(dd_t *u, int note, int channel);
void dd_poly_pressure(dd_t *u, int note, float v);
void dd_channel_pressure(dd_t *u, int channel, float v);
void dd_bend(dd_t *u, int channel, float v);    /* -1..1 (MPE: a note's own channel bends that note) */
void dd_modwheel(dd_t *u, float v);
void dd_slide(dd_t *u, int channel, float v);    /* CC 74 with its channel: MPE: that note's slide; else as dd_brightness */
void dd_brightness(dd_t *u, float v);           /* CC 74, 0..1: moves the brilliance around the sliders (0.5: none) */
void dd_sustain(dd_t *u, int on);
void dd_all_off(dd_t *u);
void dd_render(dd_t *u, float *l, float *r, int n);
/* the host's transport at a block's start (LFO SYNC): its tempo, its position in quarter notes, whether it plays */
void dd_host(dd_t *u, int playing, double ppq, double bpm);

/* for the panel */
#define DD_NVOICE 8
int dd_active(const dd_t *u);                    /* the voices sounding */
float dd_voice_level(const dd_t *u, int v);      /* a voice's level now (its VCAs), 0..1 */
float dd_level(const dd_t *u);                   /* the output's level */
float dd_lfo(const dd_t *u);                     /* the sub oscillator now, -1..1 */
void dd_text_times(float atk_max, float dr_max);   /* (the texts: the menu's longest envelope times) */

#ifdef __cplusplus
}
#endif
