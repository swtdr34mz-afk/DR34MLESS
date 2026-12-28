/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The engine: eight voices, each two layers (VCO -> HPF -> LPF, + SINE -> VCA), the IL/AL filter envelope, the
 * touch response, the sub oscillator, the voice modes; then the effects and SPACE (fx.c).
 *
 * The control values (pitches, cutoffs, levels) are worked out every CTL samples and the filters' coefficients
 * moved smoothly between; the oscillators are band-limited (polyBLEP); the filters are state-variable ones (12 dB,
 * zero-delay feedback) whose resonance gives way when they are driven hard (they do not self-oscillate, as the
 * old ones did not). Each oscillator has its own small error and, with DRIFT, wanders. */
#include "dd.h"
#define NV_ALL (DD_NVOICE + 1)      /* the voices and LOW SPLIT's */
#include "curves.h"
#include "fx.h"
#include "../src/swtd_vcm.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define CTL 8
#define TWO_PI 6.28318530718f
#define PI_F 3.14159265359f
#define MAXBLOCK 256


typedef struct {
    float ic1, ic2, g0, g1, k;
    float hu, bu;                   /* the OTAs' inputs a step ago (their saturation now) */
    float xp, yp;                   /* (the low-pass: the last input, the last half-step's output - the 2x oversampling) */
} svf_t;

enum { ES_OFF, ES_ATTACK, ES_DECAY, ES_SUSTAIN, ES_RELEASE };

typedef struct {
    double ph;                      /* the VCO */
    float inc0, inc1;               /* its increment: the last block's and this one's */
    float pwm_ph;
    svf_t hp, lp;
    float fenv; int fst;            /* the filter envelope (octaves), its stage */
    float aenv; int ast;            /* the VCA's */
    float slop;                     /* this VCO's own error (cents) */
    float wander, wander_to, wander_t;   /* DRIFT: a slow random walk */
    float gain0, gain1;             /* the VCA's level (with touch, keyboard, the sub osc): last block's, this one's */
    float sine_l, filt_l;
    float lev;                      /* (a meter) */
} layer_t;

typedef struct {
    int note, ch, gate, active;
    float vel, at, at_to, swell_t;
    float pitch, target;            /* semitones (glide) */
    float ipb;                      /* the initial pitch bend, decaying */
    float uni;                      /* unison: its offset (semitones) */
    float lfo_ph, lfo_rand, lfo_prev_ph;
    float bend;                     /* MPE: its own */
    float slide;                    /* MPE: its own CC 74 (0.5: none) */
    int held;                       /* key up while the pedal is down: still sounding */
    float rel_override;             /* the release with the pedal down (s; 0: its own) */
    float fast_release;             /* SUSTAIN II: cut */
    uint32_t age;
    layer_t L[DD_NLAYER];
} voice_t;

struct dd {
    float sr, isr;
    int host_play; double host_ppq, host_bpm;   /* (LFO SYNC) */
    float p[DD_NPARAM];
    voice_t v[DD_NVOICE + 1];       /* the last: LOW SPLIT's voice */
    int sstack[8]; float sstack_vel[8]; int nsstack;   /* LOW SPLIT: the keys held below the split point */
    uint32_t clock;
    int last_note; float last_pitch; int have_last;
    int stack[16]; int nstack;      /* mono / unison: the held keys, newest last */
    float stack_vel[16]; int stack_ch[16];
    float bend, mw, cc74, chan_at;
    float ch_cc74[16];              /* MPE: each channel's last CC 74 (a note takes its channel's on the way in) */
    int sustain;
    float lfo_ph, lfo_rand;         /* (mono LFO) */
    float lfo_now, lfo_tab[MAXBLOCK / CTL + 1];
    uint32_t rng;
    float pwm_ph_sync;
    dd_fx_t fx;
    int fx_ok;
    float mono[MAXBLOCK];
    float level;
    /* the output stage (as OBERBUERGERMEISTER's): low warmth, a guard against shrill highs, a limiter riding the gain */
    float o_warm[2], o_warm_k, o_hf_lp[2][3], o_hf_e, o_hf_k, o_lim_g, o_lim_a, o_lim_k;
    int any_held_before;
    unsigned char kcount[16 * 128];   /* how often a key is down: a DAW may start a note again before ending it */
    unsigned kagain[16 * 128];   /* when it came again (the old note-off follows at once, in a DAW) */
    unsigned keyclock;
    swtd_vcm_card_t vcm[NV_ALL][DD_NLAYER];   /* VCM: each voice's layers their cards */
    float vcm_amt;
};

static inline float frand(uint32_t *s)
{
    *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5;
    return (float)(*s >> 8) / 16777216.0f;
}
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float soft(float x) { return x / (1.0f + fabsf(x) * 0.3f + x * x * 0.06f); }
static inline float softp(float x)   /* a gentle tanh (Pade, flat at +-3) */
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}
/* clean up to t, then a soft knee that never passes c */
static inline float knee(float x, float t, float c)
{
    float a = fabsf(x);
    if (a <= t) return x;
    float r = c - t, y = t + r * softp((a - t) / r);
    return x < 0 ? -y : y;
}
static inline float flush_dn(float x) { return fabsf(x) < 1e-15f ? 0.0f : x; }
/* the output stage, one stereo sample (as OBERBUERGERMEISTER's): a little weight under 120 Hz, clean for chords; the
 * highs (over about 6 kHz) turned down only when they alone are loud; a limiter that rides the gain (down in 0.8 ms,
 * up over 150 ms) instead of shaping the wave - a big chord comes out quieter, never distorted, never past -3 dBFS */
static void out_stage(struct dd *u, float *pl, float *pr)
{
    float lr[2] = {*pl, *pr}, lo[2];
    for (int c = 0; c < 2; c++) {
        u->o_warm[c] = flush_dn(u->o_warm[c] + (lr[c] - u->o_warm[c]) * u->o_warm_k);
        lr[c] = knee(lr[c] + 0.22f * u->o_warm[c], 0.9f, 1.3f);
        lo[c] = lr[c];
        for (int k = 0; k < 3; k++) {
            u->o_hf_lp[c][k] = flush_dn(u->o_hf_lp[c][k] + (lo[c] - u->o_hf_lp[c][k]) * u->o_hf_k);
            lo[c] = u->o_hf_lp[c][k];
        }
    }
    float hl = lr[0] - lo[0], hr = lr[1] - lo[1], a = fmaxf(fabsf(hl), fabsf(hr));
    u->o_hf_e = a > u->o_hf_e ? u->o_hf_e + (a - u->o_hf_e) * 0.02f : flush_dn(u->o_hf_e * 0.9995f);
    float cut = clampf((u->o_hf_e - 0.25f) * 2.5f, 0.0f, 0.85f);
    lr[0] -= cut * hl; lr[1] -= cut * hr;
    float pk = fmaxf(fabsf(lr[0]), fabsf(lr[1])), want = pk > 0.62f ? 0.62f / pk : 1.0f;
    u->o_lim_g += (want - u->o_lim_g) * (want < u->o_lim_g ? u->o_lim_a : u->o_lim_k);
    *pl = knee(lr[0] * u->o_lim_g, 0.67f, 0.708f);
    *pr = knee(lr[1] * u->o_lim_g, 0.67f, 0.708f);
    if (!isfinite(*pl) || !isfinite(*pr)) {
        *pl = *pr = 0.0f;
        memset(u->o_warm, 0, sizeof u->o_warm); memset(u->o_hf_lp, 0, sizeof u->o_hf_lp);
        u->o_hf_e = 0.0f; u->o_lim_g = 1.0f;
    }
}
static inline float limit(float x)
{
    float a = fabsf(x);
    if (a <= 0.6f) return x;
    float y = 0.6f + 0.4f * tanhf((a - 0.6f) / 0.4f);
    return x < 0 ? -y : y;
}
static inline float poly_blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

/* VCM: the cards again when the amount changed (each synth its own set: the seed is its name) */
static void vcm_update(dd_t *u)
{
    if (u->p[P_VCM] == u->vcm_amt) return;
    u->vcm_amt = u->p[P_VCM];
    swtd_vcm_make(&u->vcm[0][0], NV_ALL, DD_NLAYER, swtd_vcm_seed("dr34mless"), u->vcm_amt);
}

/* ------------------------------------------------------------------------------------ set up --- */
dd_t *dd_new(float sr)
{
    dd_t *u = (dd_t *)calloc(1, sizeof *u);
    if (!u) return 0;
    u->rng = 0x5eed1234u;
    for (int i = 0; i < DD_NPARAM; i++) u->p[i] = dd_param_info(i)->def;
    for (int k = 0; k < NV_ALL; k++)
        for (int l = 0; l < DD_NLAYER; l++) {
            u->v[k].L[l].slop = (frand(&u->rng) - 0.5f) * 5.0f;
            u->v[k].L[l].pwm_ph = frand(&u->rng);
            u->v[k].L[l].ph = frand(&u->rng);
        }
    u->cc74 = 0.5f;
    for (int c = 0; c < 16; c++) u->ch_cc74[c] = 0.5f;
    u->vcm_amt = -1.0f;
    vcm_update(u);
    dd_set_rate(u, sr);
    return u;
}

void dd_free(dd_t *u)
{
    if (!u) return;
    if (u->fx_ok) dd_fx_free(&u->fx);
    free(u);
}

void dd_set_rate(dd_t *u, float sr)
{
    if (sr < 8000.0f) sr = 44100.0f;
    if (u->fx_ok) dd_fx_free(&u->fx);
    u->fx_ok = dd_fx_init(&u->fx, sr);
    u->sr = sr; u->isr = 1.0f / sr;
    u->o_warm_k = 1.0f - expf(-6.2831853f * 120.0f / sr);
    u->o_hf_k = 1.0f - expf(-6.2831853f * 6000.0f / sr);
    u->o_lim_k = 1.0f - expf(-1.0f / (0.15f * sr));
    u->o_lim_a = 1.0f - expf(-1.0f / (0.0008f * sr));
    memset(u->o_warm, 0, sizeof u->o_warm); memset(u->o_hf_lp, 0, sizeof u->o_hf_lp);
    u->o_hf_e = 0.0f; u->o_lim_g = 1.0f;
    for (int k = 0; k < NV_ALL; k++) {
        voice_t *v = &u->v[k];
        v->active = v->gate = 0;
        for (int l = 0; l < DD_NLAYER; l++) {
            layer_t *L = &v->L[l];
            memset(&L->hp, 0, sizeof L->hp); memset(&L->lp, 0, sizeof L->lp);
            L->aenv = 0; L->ast = ES_OFF; L->fenv = 0; L->fst = ES_OFF;
        }
    }
    u->nstack = 0; u->nsstack = 0;
}

static void release_voice(dd_t *u, voice_t *v);
void dd_param(dd_t *u, int p, float v)
{
    if (p < 0 || p >= DD_NPARAM) return;
    /* a new voice mode, or fewer voices (a new patch, while keys are held): what still sounds is let go - else a
       note held across it would never be released (its key no longer reaches it) */
    if ((p == P_VMODE && lroundf(v) != lroundf(u->p[p])) || (p == P_VOICES && v < u->p[p])) {
        for (int k = 0; k < NV_ALL; k++) if (u->v[k].gate) release_voice(u, &u->v[k]);
        u->nstack = 0; u->nsstack = 0;
    }
    if (p == P_SPLIT && lroundf(v) != lroundf(u->p[p]) && u->v[DD_NVOICE].gate) { release_voice(u, &u->v[DD_NVOICE]); u->nsstack = 0; }
    u->p[p] = v;
    if (p == P_VCM) vcm_update(u);
    if (p == P_ATK_MAX || p == P_DR_MAX)
        dd_text_times(DC_ATK_MAX[(int)clampf(u->p[P_ATK_MAX], 0, 6)], DC_DR_MAX[(int)clampf(u->p[P_DR_MAX], 0, 3)]);
}
float dd_get(const dd_t *u, int p) { return p >= 0 && p < DD_NPARAM ? u->p[p] : 0.0f; }
static inline int ci(const dd_t *u, int p) { return (int)lroundf(u->p[p]); }

/* the mod wheel's share of a destination (signed, 0..1) */
static float mw_to(const dd_t *u, int dest)
{
    if (ci(u, P_MOD_DEST) != dest) return 0.0f;
    return ci(u, P_MOD_POL) ? -u->mw : u->mw;
}

/* ------------------------------------------------------------------------------------ voices --- */
static void env_start(dd_t *u, voice_t *v)
{
    for (int l = 0; l < DD_NLAYER; l++) {
        layer_t *L = &v->L[l];
        float il = dc_il(u->p[LP(l, LP_IL)]);
        /* the filter envelope starts at IL (with no attack it jumps to AL at once) */
        if (L->ast == ES_OFF || L->aenv < 0.0005f) L->fenv = il;
        L->fst = ES_ATTACK;
        L->ast = ES_ATTACK;
        L->wander_t = 0;
    }
    v->rel_override = 0; v->fast_release = 0; v->held = 0;
}

static void start_voice(dd_t *u, voice_t *v, int note, float vel, int ch, float uni)
{
    float porta = dc_porta(clampf(u->p[P_PORTA] + mw_to(u, MD_PORTA), 0, 1));
    float target = (float)note;
    v->pitch = porta > 0.0f && u->have_last ? u->last_pitch : target;
    v->target = target;
    v->note = note; v->ch = ch; v->vel = vel; v->gate = 1;
    v->at = v->at_to = 0; v->swell_t = 0; v->bend = 0;
    v->slide = u->ch_cc74[ch & 15];
    v->uni = uni;
    v->ipb = -3.0f * u->p[P_TR_PBEND] * vel;
    v->age = ++u->clock;
    if (!v->active || ci(u, P_LFO_MODE) == 0) { v->lfo_ph = 0.0f; v->lfo_rand = frand(&u->rng) * 2 - 1; }
    v->active = 1;
    env_start(u, v);
}

static void release_voice(dd_t *u, voice_t *v)
{
    (void)u;
    v->gate = 0; v->held = 0;
    for (int l = 0; l < DD_NLAYER; l++) { v->L[l].ast = ES_RELEASE; v->L[l].fst = ES_RELEASE; }
}

/* a key let go: with the pedal down the note keeps sounding until the pedal comes up */
static void key_up(dd_t *u, voice_t *v)
{
    if (u->sustain) { v->held = 1; return; }
    release_voice(u, v);
}

static int voices_allowed(const dd_t *u) { return (int)clampf((float)ci(u, P_VOICES) + 1, 1, DD_NVOICE); }

static voice_t *pick_voice(dd_t *u)
{
    int n = voices_allowed(u);
    voice_t *best = 0;
    /* a silent one (the one longest silent), else the oldest released, else the oldest */
    for (int k = 0; k < n; k++) if (!u->v[k].active && (!best || u->v[k].age < best->age)) best = &u->v[k];
    if (best) return best;
    for (int k = 0; k < n; k++) if (!u->v[k].gate && (!best || u->v[k].age < best->age)) best = &u->v[k];
    if (best) return best;
    for (int k = 0; k < n; k++) if (!best || u->v[k].age < best->age) best = &u->v[k];
    return best;
}

static void push_key(dd_t *u, int note, float vel, int ch)
{
    for (int i = 0; i < u->nstack; i++)
        if (u->stack[i] == note) { memmove(&u->stack[i], &u->stack[i + 1], sizeof(int) * (size_t)(u->nstack - i - 1)); u->nstack--; break; }
    if (u->nstack >= 16) { memmove(u->stack, u->stack + 1, sizeof(int) * 15); memmove(u->stack_vel, u->stack_vel + 1, sizeof(float) * 15); memmove(u->stack_ch, u->stack_ch + 1, sizeof(int) * 15); u->nstack = 15; }
    u->stack[u->nstack] = note; u->stack_vel[u->nstack] = vel; u->stack_ch[u->nstack] = ch; u->nstack++;
}

static int any_gate(const dd_t *u)
{
    for (int k = 0; k < NV_ALL; k++) if (u->v[k].gate) return 1;
    return 0;
}

/* LOW SPLIT: one voice of its own, last note, the keys below the split point */
static int split_on(const dd_t *u) { return ci(u, P_SPLIT) != SP_OFF; }
static int split_key(const dd_t *u, int note) { return split_on(u) && note < DD_SPLIT_LO + ci(u, P_SPLIT_NOTE); }
static void split_play(dd_t *u, int note, float vel, int ch)
{
    voice_t *v = &u->v[DD_NVOICE];
    int down = 12 * (ci(u, P_SPLIT) - SP_OCT0);
    int was = v->active; float from = v->pitch;
    start_voice(u, v, note - down, vel, ch, 0.0f);
    /* it glides from its own last note, never from the upper part's */
    v->pitch = was && dc_porta(clampf(u->p[P_PORTA] + mw_to(u, MD_PORTA), 0, 1)) > 0.0f ? from : v->target;
}
static void split_off(dd_t *u, int note)
{
    for (int i = 0; i < u->nsstack; i++)
        if (u->sstack[i] == note) {
            int was_top = i == u->nsstack - 1;
            memmove(&u->sstack[i], &u->sstack[i + 1], sizeof(int) * (size_t)(u->nsstack - i - 1));
            memmove(&u->sstack_vel[i], &u->sstack_vel[i + 1], sizeof(float) * (size_t)(u->nsstack - i - 1));
            u->nsstack--;
            voice_t *v = &u->v[DD_NVOICE];
            if (u->nsstack == 0) { if (v->gate) key_up(u, v); }
            else if (was_top) split_play(u, u->sstack[u->nsstack - 1], u->sstack_vel[u->nsstack - 1], v->ch);
            return;
        }
}

static void dd_note_off_k(dd_t *u, int note, int ch);
static void dd_note_on_k(dd_t *u, int note, float vel, int ch)
{
    if (vel <= 0.0f) { dd_note_off_k(u, note, ch); return; }
    if (split_key(u, note)) {
        if (!any_gate(u) && u->fx_ok) dd_fx_ring_trigger(&u->fx);
        for (int i = 0; i < u->nsstack; i++) if (u->sstack[i] == note) { split_off(u, note); break; }
        if (u->nsstack >= 8) { memmove(u->sstack, u->sstack + 1, sizeof(int) * 7); memmove(u->sstack_vel, u->sstack_vel + 1, sizeof(float) * 7); u->nsstack = 7; }
        u->sstack[u->nsstack] = note; u->sstack_vel[u->nsstack] = vel; u->nsstack++;
        split_play(u, note, vel, ch);
        return;
    }
    if (!any_gate(u) && u->fx_ok) dd_fx_ring_trigger(&u->fx);
    int mode = ci(u, P_VMODE);
    if (mode == VM_POLY) {
        /* SUSTAIN II: what is no longer held is cut by the new notes */
        if (ci(u, P_PLAYBACK) == PB_SUSTAIN2)
            for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].active && !u->v[k].gate) u->v[k].fast_release = 1;
        voice_t *v = 0;
        for (int k = 0; k < voices_allowed(u); k++) if (u->v[k].active && u->v[k].note == note && u->v[k].ch == ch) { v = &u->v[k]; break; }
        if (!v) v = pick_voice(u);
        start_voice(u, v, note, vel, ch, 0.0f);
    } else {
        push_key(u, note, vel, ch);
        int n = mode == VM_MONO ? 1 : voices_allowed(u);
        for (int k = 0; k < n; k++) {
            float uni = 0.0f;
            if (mode == VM_UNISON && n > 1) uni = ((float)k / (float)(n - 1) - 0.5f) * (0.14f + 0.25f * u->p[P_DRIFT]);
            start_voice(u, &u->v[k], note, vel, ch, uni);
        }
    }
    u->last_note = note; u->last_pitch = (float)note; u->have_last = 1;
}

static void dd_note_off_k(dd_t *u, int note, int ch)
{
    for (int i = 0; i < u->nsstack; i++) if (u->sstack[i] == note) { split_off(u, note); return; }
    int mode = ci(u, P_VMODE);
    if (mode == VM_POLY) {
        for (int k = 0; k < DD_NVOICE; k++) {
            voice_t *v = &u->v[k];
            if (v->gate && v->note == note && (v->ch == ch || ci(u, P_TOUCH) != TM_MPE) && !v->held) key_up(u, v);
        }
        return;
    }
    int was_top = u->nstack > 0 && u->stack[u->nstack - 1] == note;
    for (int i = 0; i < u->nstack; i++)
        if (u->stack[i] == note) {
            memmove(&u->stack[i], &u->stack[i + 1], sizeof(int) * (size_t)(u->nstack - i - 1));
            memmove(&u->stack_vel[i], &u->stack_vel[i + 1], sizeof(float) * (size_t)(u->nstack - i - 1));
            memmove(&u->stack_ch[i], &u->stack_ch[i + 1], sizeof(int) * (size_t)(u->nstack - i - 1));
            u->nstack--; break;
        }
    int n = mode == VM_MONO ? 1 : voices_allowed(u);
    for (int k = n; k < DD_NVOICE; k++) if (u->v[k].gate && u->v[k].note == note) key_up(u, &u->v[k]);
    if (u->nstack == 0) { for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].gate) key_up(u, &u->v[k]); return; }
    if (was_top) {
        /* back to the key still held: glides there, no new attack */
        int back = u->stack[u->nstack - 1];
        for (int k = 0; k < n; k++) { u->v[k].target = (float)back; u->v[k].note = back; if (dc_porta(u->p[P_PORTA]) <= 0) u->v[k].pitch = (float)back; }
    }
}

void dd_poly_pressure(dd_t *u, int note, float v)
{
    for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].gate && u->v[k].note == note) u->v[k].at_to = clampf(v, 0, 1);
}

void dd_channel_pressure(dd_t *u, int ch, float val)
{
    val = clampf(val, 0, 1);
    int m = ci(u, P_TOUCH);
    if (m == TM_MPE && ch != 0) {
        for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].gate && u->v[k].ch == ch) u->v[k].at_to = val;
        return;
    }
    u->chan_at = val;
    if (m == TM_LAST) {
        voice_t *nw = 0;
        for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].gate && (!nw || u->v[k].age > nw->age)) nw = &u->v[k];
        for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].gate) u->v[k].at_to = &u->v[k] == nw ? val : u->v[k].at_to;
        return;
    }
    for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].gate) u->v[k].at_to = val;
}

void dd_bend(dd_t *u, int ch, float val)
{
    if (ci(u, P_TOUCH) == TM_MPE && ch != 0) {
        for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].active && u->v[k].ch == ch) u->v[k].bend = val;
        return;
    }
    u->bend = clampf(val, -1, 1);
}
void dd_modwheel(dd_t *u, float v) { u->mw = clampf(v, 0, 1); }
void dd_brightness(dd_t *u, float v) { u->cc74 = clampf(v, 0, 1); }
void dd_slide(dd_t *u, int ch, float val)
{
    val = clampf(val, 0, 1);
    if (ci(u, P_TOUCH) == TM_MPE && ch > 0 && ch < 16) {   /* (a note's own channel: that note's brilliance only) */
        u->ch_cc74[ch] = val;
        for (int k = 0; k < DD_NVOICE; k++) if (u->v[k].active && u->v[k].ch == ch) u->v[k].slide = val;
        return;
    }
    u->cc74 = val;
}
void dd_sustain(dd_t *u, int on)
{
    u->sustain = on;
    if (on) return;
    /* pedal up: the held notes go into their release, at least as long as the SUSTAIN slider */
    for (int k = 0; k < NV_ALL; k++) {
        voice_t *v = &u->v[k];
        if (!v->gate || !v->held) continue;
        release_voice(u, v);
        v->rel_override = dc_sustain(u->p[P_SUSTAIN]);
    }
}
void dd_all_off(dd_t *u)
{
    memset(u->o_warm, 0, sizeof u->o_warm); memset(u->o_hf_lp, 0, sizeof u->o_hf_lp);   /* (the output stage: no tail) */
    u->o_hf_e = 0.0f; u->o_lim_g = 1.0f;
    memset(u->kcount, 0, sizeof u->kcount);
    for (int k = 0; k < NV_ALL; k++) {
        voice_t *v = &u->v[k];
        v->gate = 0; v->active = 0;
        for (int l = 0; l < DD_NLAYER; l++) { v->L[l].aenv = 0; v->L[l].ast = ES_OFF; v->L[l].fst = ES_OFF; memset(&v->L[l].hp, 0, sizeof(svf_t)); memset(&v->L[l].lp, 0, sizeof(svf_t)); }
    }
    u->nstack = 0; u->nsstack = 0;
    if (u->fx_ok) dd_fx_clear(&u->fx);
}

/* ------------------------------------------------------------------------------- the sub osc --- */
/* LFO SYNC: the beats (quarter notes) one cycle takes; 0 when not synced */
static float lfo_beats(const dd_t *u)
{
    static const float B[13] = { 0.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 4.0f / 3.0f, 2.0f / 3.0f, 1.0f / 3.0f, 1.0f / 6.0f, 3.0f, 1.5f, 0.75f };
    int s = ci(u, P_LFO_SYNC);
    return s > 0 && s < 13 && u->host_bpm > 1.0 ? B[s] : 0.0f;
}
/* the sub oscillator's speed: SPEED (and pressure on it), or the host's tempo */
static float lfo_hz(const dd_t *u, float at)
{
    float b = lfo_beats(u);
    if (b > 0.0f)
        return (float)(u->host_bpm / 60.0) / b;
    return dc_lfo(u->p[P_LFO_SPEED]) * (1.0f + 2.5f * u->p[P_TR_SPEED] * at);
}
void dd_host(dd_t *u, int playing, double ppq, double bpm)
{
    u->host_bpm = bpm;
    float b = lfo_beats(u);
    if (playing && !u->host_play && b > 0.0f) {   /* the transport starts: every LFO to where the bar puts it */
        double c = ppq / (double)b;
        float ph = (float)(c - floor(c));
        u->lfo_ph = ph;
        for (int k = 0; k < DD_NVOICE + 1; k++) u->v[k].lfo_ph = ph;
    }
    u->host_play = playing;
    u->host_ppq = ppq;
}

static float lfo_value(dd_t *u, float *ph, float *rnd, float hz, float dt)
{
    *ph += hz * dt;
    if (*ph >= 1.0f) { *ph -= floorf(*ph); *rnd = frand(&u->rng) * 2.0f - 1.0f; }
    float x = *ph;
    switch (ci(u, P_LFO_WAVE)) {
    case LW_SINE: return sinf(TWO_PI * x);
    case LW_SAW: return 2.0f * x - 1.0f;                 /* rising */
    case LW_RAMP: return 1.0f - 2.0f * x;                /* falling */
    case LW_SQUARE: return x < 0.5f ? 1.0f : -1.0f;
    case LW_RANDOM: return *rnd;
    default: return u->mw * 2.0f - 1.0f;                  /* EXT: the mod wheel */
    }
}

/* ------------------------------------------------------------------------------------ render --- */
/* The filters, as on the instruments they come from: a 12 dB high-pass into a 12 dB low-pass, each a state-variable
 * filter whose two integrators are transconductance amplifiers (OTAs). An OTA's current is the tanh of its input: a
 * little rounder the harder it is driven, and a resonance that swells instead of whistling - it gives way softly,
 * its peak never sharp. Each integrator's gain is that of its OTA at the level it had a moment ago (the tanh's
 * slope, linearised round where it is: stable at any setting), the pair solved exactly (zero-delay feedback, TPT).
 * They run at twice the rate (the drive's overtones do not fold back down), so g is set for 2 x sr. */
#define SVF_DRIVE 0.55f             /* the voice's level into the OTAs: where their curve starts to bend */
static inline void svf_set(svf_t *f, float hz, float q, float sr)
{
    hz = clampf(hz, 8.0f, sr * 0.47f);
    f->g1 = tanf(PI_F * hz / (2.0f * sr));
    f->k = 1.0f / q;
}

/* tanh(u) / u: the OTA's gain at u (1 when quiet, less the harder it is driven) */
static inline float ota_gain(float u)
{
    float a = u * u;
    if (a >= 9.0f) return 1.0f / fabsf(u);
    return (27.0f + a) / (27.0f + 9.0f * a);
}

/* one half-step (2 x sr) through a state-variable filter; type 0 low, 1 high */
static inline float svf_step(svf_t *f, float x, float g, int high)
{
    float g1 = g * ota_gain(f->hu), g2 = g * ota_gain(f->bu);
    float k = f->k + 0.2f * fabsf(f->bu);                  /* (driven hard: the damping OTA lets the peak down too) */
    float hp = (x - (k + g2) * f->ic1 - f->ic2) / (1.0f + k * g1 + g1 * g2);
    float bp = g1 * hp + f->ic1;
    float lp = g2 * bp + f->ic2;
    f->ic1 = bp + g1 * hp;
    f->ic2 = lp + g2 * bp;
    f->hu = hp; f->bu = bp;
    return high ? hp : lp;
}

/* one sample through the pair (HPF into LPF), at twice the rate: the input's halfway point, then the input; back
 * down by a short half-band (1/4 1/2 1/4) */
static inline float filters_run(svf_t *hp, svf_t *lp, float x, float gh, float gl)
{
    x *= SVF_DRIVE;
    float xm = 0.5f * (lp->xp + x);
    lp->xp = x;
    float a = svf_step(lp, svf_step(hp, xm, gh, 1), gl, 0);
    float b = svf_step(lp, svf_step(hp, x, gh, 1), gl, 0);
    float y = 0.25f * lp->yp + 0.5f * a + 0.25f * b;
    lp->yp = b;
    return y * (1.0f / SVF_DRIVE);
}

static void env_step_block(dd_t *u, voice_t *v, int l, float dt)
{
    layer_t *L = &v->L[l];
    const float *p = &u->p[LP(l, 0)];
    float amax = DC_ATK_MAX[(int)clampf(u->p[P_ATK_MAX], 0, 6)], dmax = DC_DR_MAX[(int)clampf(u->p[P_DR_MAX], 0, 3)];
    float il = dc_il(p[LP_IL]), al = dc_al(p[LP_AL]);
    /* the filter envelope: IL -> AL (attack, a straight line), -> 0 (decay), -> IL (release) */
    float fa = dc_attack(p[LP_FA], amax), fd = dc_decay(p[LP_FD], dmax), fr = dc_decay(p[LP_FR], dmax);
    if (v->rel_override > fr) fr = v->rel_override;
    if (v->fast_release) fr = 0.006f;
    switch (L->fst) {
    case ES_ATTACK:
        if (fa <= 0.0011f) { L->fenv = al; L->fst = ES_DECAY; break; }
        {
            float span = fabsf(al - il); if (span < 0.5f) span = 0.5f;
            float step = span * dt / fa;
            if (L->fenv < al) { L->fenv += step; if (L->fenv >= al) { L->fenv = al; L->fst = ES_DECAY; } }
            else { L->fenv -= step; if (L->fenv <= al) { L->fenv = al; L->fst = ES_DECAY; } }
        }
        break;
    case ES_DECAY: L->fenv += (0.0f - L->fenv) * (1.0f - expf(-dt * 3.0f / fd)); break;
    case ES_RELEASE: L->fenv += (il - L->fenv) * (1.0f - expf(-dt * 3.0f / fr)); break;
    default: break;
    }
    /* the VCA: ADSR (an RC attack aimed above 1, as analogue ones do) */
    float a = dc_attack(p[LP_A], amax), d = dc_decay(p[LP_D], dmax), r = dc_decay(p[LP_R], dmax), s = p[LP_S];
    if (v->rel_override > r) r = v->rel_override;
    if (v->fast_release) r = 0.006f;
    switch (L->ast) {
    case ES_ATTACK:
        L->aenv += (1.3f - L->aenv) * (1.0f - expf(-dt * 1.2f / a));
        if (L->aenv >= 1.0f) { L->aenv = 1.0f; L->ast = ES_DECAY; }
        break;
    case ES_DECAY:
        L->aenv += (s - L->aenv) * (1.0f - expf(-dt * 3.0f / d));
        break;
    case ES_RELEASE:
        L->aenv *= expf(-dt * 4.6f / r);
        if (L->aenv < 0.00005f) { L->aenv = 0.0f; L->ast = ES_OFF; }
        break;
    default: break;
    }
}

static void render_voice(dd_t *u, voice_t *v, float *out, int n)
{
    const float sr = u->sr, dt = (float)CTL * u->isr;
    const int lfo_depth_ext = ci(u, P_LFO_DEPTH);
    const float vco_max = lfo_depth_ext ? 7.0f : 1.2f, vcf_max = lfo_depth_ext ? 5.0f : 2.0f, vca_max = lfo_depth_ext ? 1.0f : 0.6f;
    const int tw = DC_KB_WIDTH[(int)clampf(u->p[P_KB_WIDTH], 0, 9)];
    const float kbpos = clampf(((float)v->note - 60.0f) / ((float)tw * 6.0f), -1.0f, 1.0f);
    const float mw_bril = mw_to(u, MD_BRIL);
    const float bendst = u->bend * DC_BEND[(int)clampf(u->p[P_BEND], 0, 6)] + (ci(u, P_TOUCH) == TM_MPE ? v->bend * 48.0f : 0.0f);
    const float ribst = dc_bip(u->p[P_RIBBON]) * DC_RIB[(int)clampf(u->p[P_RIB_RANGE], 0, 4)];
    const float porta = dc_porta(clampf(u->p[P_PORTA] + mw_to(u, MD_PORTA), 0, 1));
    const int gliss = ci(u, P_GLISS);
    float swell_tau = dc_swell(u->p[P_SWELL_TIME]);

    for (int pos = 0; pos < n; pos += CTL) {
        int m = n - pos < CTL ? n - pos : CTL;
        /* ---- the control values, once a block ---- */
        /* pressure: smoothed; SWELL makes it from the time the key is held */
        if (ci(u, P_TOUCH) == TM_SWELL && v->gate) {
            v->swell_t += dt;
            float sw = u->p[P_SWELL_DEPTH] * (1.0f - expf(-v->swell_t / swell_tau));
            if (sw > v->at_to) v->at_to = sw;
        }
        v->at += (v->at_to - v->at) * (1.0f - expf(-dt / 0.02f));
        float at = v->at;
        /* the glide (constant rate, an octave in 'porta' s), glissando: in semitones */
        if (porta > 0.0f) {
            float step = 12.0f * dt / porta, d = v->target - v->pitch;
            v->pitch = fabsf(d) <= step ? v->target : v->pitch + (d > 0 ? step : -step);
        } else v->pitch = v->target;
        float pitch = gliss && porta > 0.0f ? roundf(v->pitch) : v->pitch;
        v->ipb *= expf(-dt / 0.09f);
        /* the sub oscillator */
        float lhz = lfo_hz(u, at);
        float lfo;
        if (ci(u, P_LFO_MODE) == 1) lfo = u->lfo_tab[pos / CTL];
        else lfo = lfo_value(u, &v->lfo_ph, &v->lfo_rand, lhz, dt);
        float lvco = clampf(u->p[P_LFO_VCO] + mw_to(u, MD_LFO_VCO), 0, 1), lvcf = clampf(u->p[P_LFO_VCF] + mw_to(u, MD_LFO_VCF), 0, 1);
        float lvca = clampf(u->p[P_LFO_VCA] + mw_to(u, MD_LFO_VCA), 0, 1);
        float vib = lfo * vco_max * (lvco * lvco + u->p[P_TR_VCO] * u->p[P_TR_VCO] * at);
        float wah = lfo * vcf_max * (lvcf * lvcf + u->p[P_TR_VCF] * u->p[P_TR_VCF] * at);
        float trem = 1.0f - lvca * vca_max * 0.5f * (1.0f - lfo);
        /* the brilliance shared by both layers: BRIL., the keyboard, the wheel, CC 74 */
        const float c74 = ci(u, P_TOUCH) == TM_MPE && v->ch != 0 ? v->slide : u->cc74;
        float bril = dc_bip(u->p[P_BRIL]) * 3.0f + mw_bril * 3.0f + (c74 - 0.5f) * 6.0f;
        bril += kbpos < 0 ? -kbpos * dc_bip(u->p[P_KB_BLO]) * 3.0f : kbpos * dc_bip(u->p[P_KB_BHI]) * 3.0f;
        float kbdb = kbpos < 0 ? -kbpos * dc_bip(u->p[P_KB_LLO]) * 12.0f : kbpos * dc_bip(u->p[P_KB_LHI]) * 12.0f;
        float kbgain = powf(10.0f, kbdb / 20.0f);
        float keyoct = ((float)v->note - 60.0f) / 12.0f;
        float common_st = pitch + dc_coarse(u->p[P_COARSE]) + dc_fine(u->p[P_FINE]) + dc_tune(u->p[P_TUNE]) * 0.01f + vib + bendst + ribst + v->ipb + v->uni;
        float drift_hz = dc_drift(u->p[P_DRIFT]);
        float mwpwm = u->mw * (ci(u, P_MOD_POL) ? -1.0f : 1.0f);
        int done = 1;
        for (int l = 0; l < DD_NLAYER; l++) {
            layer_t *L = &v->L[l];
            const float *p = &u->p[LP(l, 0)];
            const swtd_vcm_card_t *vc = &u->vcm[v - u->v][l];
            env_step_block(u, v, l, dt / vc->env);
            if (L->ast != ES_OFF) done = 0;
            /* the wandering */
            L->wander_t -= dt;
            if (L->wander_t <= 0) { L->wander_to = frand(&u->rng) * 2 - 1; L->wander_t = 1.5f + 2.5f * frand(&u->rng); }   /* (as OBERBUERGERMEISTER: slow, never a jitter) */
            L->wander += (L->wander_to - L->wander) * (1.0f - expf(-dt / 1.2f));
            /* the pitch */
            int feet = (int)clampf(u->p[l ? P_FEET2 : P_FEET1] + roundf(mw_to(u, l ? MD_FEET2 : MD_FEET1) * 5.0f), 0, 5);
            float st = common_st + DC_FEET[feet] + L->slop * 0.01f * (0.4f + u->p[P_DRIFT]) + swtd_vcm_cents(vc, common_st) * 0.01f;
            if (l) st += dc_detune(clampf(u->p[P_DETUNE] + mw_to(u, MD_DETUNE) * 0.5f, 0, 1));
            float hz = 440.0f * exp2f((st - 69.0f) / 12.0f) + drift_hz * L->wander;
            L->inc0 = L->inc1; L->inc1 = clampf(hz, 1.0f, sr * 0.45f) * u->isr;
            /* the filters: the sliders, the key, the envelope, touch, the sub osc, BRIL. */
            float mod = L->fenv + bril + wah + p[LP_IBRIL] * v->vel * 4.0f + p[LP_ABRIL] * at * 4.0f;
            float lp_oct = log2f(30.0f) + dc_lpf_oct(p[LP_LPF]) + keyoct + mod + vc->cutoff;
            float hmod = ci(u, P_HPF_MOD) ? -L->fenv + (mod - L->fenv) : mod;
            float hp_oct = log2f(12.0f) + p[LP_HPF] * 10.0f + keyoct + 0.5f * hmod + vc->cutoff2;
            L->hp.g0 = L->hp.g1; L->lp.g0 = L->lp.g1;
            svf_set(&L->hp, exp2f(hp_oct), dc_q(clampf(p[LP_RESH] + u->p[P_RESO] + vc->reso, 0, 1)) * 0.9f, sr);
            svf_set(&L->lp, exp2f(lp_oct), dc_q(clampf(p[LP_RESL] + u->p[P_RESO] + vc->reso, 0, 1)), sr);
            /* the VCA's level */
            float lv = p[LP_LEVEL] + p[LP_ILEVEL] * v->vel * 0.9f + p[LP_ALEVEL] * at * 0.9f;
            if (lv > 1.6f) lv = 1.6f;
            float mixg = l == 0 ? clampf(2.0f * (1.0f - u->p[P_MIX]), 0, 1) : clampf(2.0f * u->p[P_MIX], 0, 1);
            L->gain0 = L->gain1;
            L->gain1 = L->aenv * lv * kbgain * trem * mixg * vc->level;
            L->lev = L->aenv;
            /* the pulse's width */
            float pws = dc_pwm_speed(clampf(p[LP_PWM_SPEED] + ((l == 0 && (ci(u, P_MOD_DEST) == MD_PWM1 || ci(u, P_MOD_DEST) == MD_PWM12)) ||
                                                              (l == 1 && (ci(u, P_MOD_DEST) == MD_PWM2 || ci(u, P_MOD_DEST) == MD_PWM12)) ? mwpwm : 0.0f), 0, 1));
            if (ci(u, P_PWM_MODE) == 1) { if (l == 0) u->pwm_ph_sync = L->pwm_ph; }
            L->pwm_ph += pws * dt; if (L->pwm_ph >= 1.0f) L->pwm_ph -= 1.0f;
            float pph = ci(u, P_PWM_MODE) == 1 && l == 1 ? u->pwm_ph_sync : L->pwm_ph;
            L->filt_l = clampf(dc_pw(p[LP_PW]) + p[LP_PWM] * 0.4f * sinf(TWO_PI * pph), 0.03f, 0.97f);
        }
        if (done && !v->gate) { v->active = 0; return; }
        /* ---- the samples ---- */
        for (int l = 0; l < DD_NLAYER; l++) {
            layer_t *L = &v->L[l];
            const float *p = &u->p[LP(l, 0)];
            if (L->ast == ES_OFF && L->gain1 <= 0) continue;
            const int sq = p[LP_SQUARE] > 0.5f, sw = p[LP_SAW] > 0.5f;
            const float noise = p[LP_NOISE] * p[LP_NOISE] * 1.2f, vcfl = p[LP_VCF_LEVEL], sinl = p[LP_SINE];
            const float pw = L->filt_l;
            for (int i = 0; i < m; i++) {
                float t = (float)i / (float)CTL;
                float inc = L->inc0 + (L->inc1 - L->inc0) * t;
                float ph = (float)L->ph;
                float x = 0.0f;
                if (sw) x += (2.0f * ph - 1.0f) - poly_blep(ph, inc);
                if (sq) {
                    float s = ph < pw ? 1.0f : -1.0f;
                    s += poly_blep(ph, inc);
                    float ph2 = ph - pw; if (ph2 < 0) ph2 += 1.0f;
                    s -= poly_blep(ph2, inc);
                    x += 0.85f * s;
                }
                if (noise > 0) x += noise * (frand(&u->rng) * 2.0f - 1.0f);
                float sn = sinf(TWO_PI * ph);
                sn += 0.02f * sn * sn * sn;                    /* (not quite pure) */
                L->ph += inc; if (L->ph >= 1.0) L->ph -= 1.0;
                x = soft(x * 0.8f) * 1.25f;
                float gh = L->hp.g0 + (L->hp.g1 - L->hp.g0) * t, gl = L->lp.g0 + (L->lp.g1 - L->lp.g0) * t;
                float y = filters_run(&L->hp, &L->lp, x, gh, gl);
                float g = L->gain0 + (L->gain1 - L->gain0) * t;
                out[pos + i] += (y * vcfl + sn * sinl) * g * 0.22f;
            }
        }
    }
}

void dd_render(dd_t *u, float *l, float *r, int n)
{
    u->keyclock += (unsigned)n;
    while (n > 0) {
        int m = n > MAXBLOCK ? MAXBLOCK : n;
        memset(u->mono, 0, sizeof(float) * (size_t)m);
        /* the mono sub oscillator */
        float at_max = 0;
        for (int k = 0; k < NV_ALL; k++) if (u->v[k].active && u->v[k].at > at_max) at_max = u->v[k].at;
        float lhz = lfo_hz(u, at_max);
        for (int t = 0; t * CTL < m; t++) u->lfo_tab[t] = lfo_value(u, &u->lfo_ph, &u->lfo_rand, lhz, (float)CTL * u->isr);
        u->lfo_now = u->lfo_tab[0];
        for (int k = 0; k < NV_ALL; k++) if (u->v[k].active) render_voice(u, &u->v[k], u->mono, m);
        /* the level (the menu's PRESET VOLUME), the expander, SPACE, VOLUME */
        float g = powf(10.0f, dc_db6(u->p[P_PRESET_VOL]) / 20.0f);
        for (int i = 0; i < m; i++) u->mono[i] *= g;
        dd_fx_set_t s;
        s.ring = u->p[P_RING]; s.ring_hz = dc_ring_speed(u->p[P_RING_SPEED]);
        s.ring_atk = u->p[P_RING_ATK] < 0.01f ? 0.0f : dc_ring_time(u->p[P_RING_ATK]);
        s.ring_dec = u->p[P_RING_DEC] < 0.01f ? 0.0f : dc_ring_time(u->p[P_RING_DEC]);
        s.chorus = u->p[P_CHORUS] > 0.5f; s.ch_hz = dc_ch_speed(u->p[P_CH_SPEED]); s.ch_depth = u->p[P_CH_DEPTH];
        s.trem = u->p[P_TREM] > 0.5f; s.trem_hz = dc_trem_speed(u->p[P_TREM_SPEED]); s.trem_depth = u->p[P_TREM_DEPTH];
        s.space = u->p[P_SPACE] > 0.5f; s.pre_s = dc_sp_pre(u->p[P_SP_PRE]); s.size = u->p[P_SP_SIZE];
        s.decay_s = dc_sp_decay(u->p[P_SP_DECAY]); s.damp = u->p[P_SP_DAMP]; s.mix = u->p[P_SP_MIX];
        if (u->fx_ok) dd_fx_run(&u->fx, &s, u->mono, l, r, m);
        else for (int i = 0; i < m; i++) l[i] = r[i] = u->mono[i];
        float vol = u->p[P_VOLUME]; vol = vol * vol * 1.6f;
        float pk = 0;
        for (int i = 0; i < m; i++) {
            float a = l[i] * vol, b = r[i] * vol;
            out_stage(u, &a, &b);
            l[i] = a; r[i] = b;
            float q = fabsf(l[i]) > fabsf(r[i]) ? fabsf(l[i]) : fabsf(r[i]);
            if (q > pk) pk = q;
        }
        u->level = pk > u->level ? pk : u->level * 0.95f;
        l += m; r += m; n -= m;
    }
}

int dd_active(const dd_t *u)
{
    int c = 0;
    for (int k = 0; k < NV_ALL; k++) c += u->v[k].active;
    return c;
}
float dd_voice_level(const dd_t *u, int k)
{
    if (k < 0 || k >= DD_NVOICE || !u->v[k].active) return 0.0f;
    float a = u->v[k].L[0].lev, b = u->v[k].L[1].lev;
    return a > b ? a : b;
}
float dd_level(const dd_t *u) { return u->level; }
float dd_lfo(const dd_t *u) { return u->lfo_now; }

/* the same note again before its end (a DAW's next chord sharing a note, its note-on before the old note-off): the key
   counts twice, and the old note-off does not cut the new note (in the arpeggio or a voice) */
void dd_note_on(dd_t *u, int note, float vel, int ch)
{
    if (vel <= 0.0f) { dd_note_off(u, note, ch); return; }
    int k_ = ((ch) & 15) * 128 + ((note) & 127);
    if (u->kcount[k_] > 0) u->kagain[k_] = u->keyclock;
    if (u->kcount[k_] < 255) u->kcount[k_]++;
    dd_note_on_k(u, note, vel, ch);
}
void dd_note_off(dd_t *u, int note, int ch)
{
    int k_ = ((ch) & 15) * 128 + ((note) & 127);
    if (u->kcount[k_] > 1 && u->keyclock - u->kagain[k_] < 1024u) { u->kcount[k_]--; return; }
    u->kcount[k_] = 0;
    dd_note_off_k(u, note, ch);
}

void dd_level_v1(float *v)
{
    for (int l = 0; l < DD_NLAYER; l++) v[LP(l, LP_LEVEL)] = 0.12f + 0.88f * v[LP(l, LP_LEVEL)];
}

void dd_al_v1(float *v)
{
    for (int l = 0; l < DD_NLAYER; l++) v[LP(l, LP_AL)] *= 0.5f;
}
