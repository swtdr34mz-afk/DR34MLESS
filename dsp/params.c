/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The parameters' functions (the tables: params_data.c): the whole table (a layer's twice, "I " / "II " in front, then
 * the master's) and the texts the display shows. */
#include "dd.h"
#include "curves.h"
#include <stdio.h>
#include <string.h>

static dd_param_t table[DD_NPARAM];
static char names[DD_NLAYER][LP_COUNT][40];
static int built = 0;

static void build(void)
{
    if (built) return;
    for (int l = 0; l < DD_NLAYER; l++)
        for (int i = 0; i < LP_COUNT; i++) {
            snprintf(names[l][i], sizeof names[l][i], "%s %s", l ? "II" : "I", DD_LAYER_PARAMS[i].name);
            table[LP(l, i)] = DD_LAYER_PARAMS[i];
            table[LP(l, i)].name = names[l][i];
        }
    for (int i = P_MASTER; i < DD_NPARAM; i++) table[i] = DD_MASTER_PARAMS[i - P_MASTER];
    built = 1;
}

const dd_param_t *dd_param_info(int p)
{
    if (p < 0 || p >= DD_NPARAM) return 0;
    build();
    return &table[p];
}

float dd_param_max(int p)
{
    const dd_param_t *i = dd_param_info(p);
    if (!i) return 1;
    return i->kind == PK_CHOICE ? (float)(i->count - 1) : 1.0f;
}

int dd_param_layer(int p) { return p >= 0 && p < P_MASTER ? p / LP_COUNT : -1; }
const char *dd_param_label(int p)
{
    if (p < 0 || p >= DD_NPARAM) return "?";
    return p < P_MASTER ? DD_LAYER_PARAMS[p % LP_COUNT].name : DD_MASTER_PARAMS[p - P_MASTER].name;
}

static void hz_text(float hz, char *out, int len)
{
    if (hz < 10.0f) snprintf(out, (size_t)len, "%.2f Hz", hz);
    else if (hz < 1000.0f) snprintf(out, (size_t)len, "%.0f Hz", hz);
    else snprintf(out, (size_t)len, "%.2f kHz", hz / 1000.0f);
}
static void time_text(float s, char *out, int len)
{
    if (s <= 0.0f) snprintf(out, (size_t)len, "0 ms");
    else if (s < 0.0095f) snprintf(out, (size_t)len, "%.1f ms", s * 1000.0f);
    else if (s < 1.0f) snprintf(out, (size_t)len, "%.0f ms", s * 1000.0f);
    else snprintf(out, (size_t)len, "%.2f s", s);
}
/* a slider as the panel's scale reads it: 0 .. 10 */
static void ten_text(float v, char *out, int len) { snprintf(out, (size_t)len, "%.1f", v * 10.0f); }

/* the menu's longest times, for the texts (the display does not know the engine) */
static float atk_max = 1.0f, dr_max = 15.0f;
void dd_text_times(float atk, float dr) { atk_max = atk; dr_max = dr; }

void dd_value_text(int i, float v, char *out, int len)
{
    const dd_param_t *d = dd_param_info(i);
    if (!d) { snprintf(out, (size_t)len, "?"); return; }
    if (d->kind == PK_CHOICE) {
        int k = (int)lroundf(v); k = k < 0 ? 0 : k >= d->count ? d->count - 1 : k;
        snprintf(out, (size_t)len, "%s", d->choice[k]);
        return;
    }
    if (d->kind == PK_SWITCH) { snprintf(out, (size_t)len, "%s", v > 0.5f ? "ON" : "OFF"); return; }
    if (i < P_MASTER) {
        switch (i % LP_COUNT) {
        case LP_PWM_SPEED: hz_text(dc_pwm_speed(v), out, len); return;
        case LP_PW: snprintf(out, (size_t)len, "%.0f%%", dc_pw(v) * 100.0f); return;
        case LP_HPF: hz_text(dc_hpf(v), out, len); return;
        case LP_LPF: hz_text(dc_lpf(v), out, len); return;
        case LP_IL: snprintf(out, (size_t)len, "%.1f", dc_il(v)); return;
        case LP_AL: snprintf(out, (size_t)len, "%+.1f", dc_al(v)); return;
        case LP_FA: case LP_A: time_text(dc_attack(v, atk_max), out, len); return;
        case LP_FD: case LP_FR: case LP_D: case LP_R: time_text(dc_decay(v, dr_max), out, len); return;
        default: ten_text(v, out, len); return;
        }
    }
    switch (i) {
    case P_COARSE: snprintf(out, (size_t)len, "%+.2f st", dc_coarse(v)); return;
    case P_FINE: snprintf(out, (size_t)len, "%+.0f ct", dc_fine(v) * 100.0f); return;
    case P_DETUNE: snprintf(out, (size_t)len, "%+.0f ct", dc_detune(v) * 100.0f); return;
    case P_LFO_SPEED: hz_text(dc_lfo(v), out, len); return;
    case P_MIX:
        if (fabsf(v - 0.5f) < 0.01f) snprintf(out, (size_t)len, "I = II");
        else snprintf(out, (size_t)len, "I %.0f / II %.0f", (1.0f - v) * 100.0f, v * 100.0f);
        return;
    case P_BRIL: case P_KB_BLO: case P_KB_BHI: case P_KB_LLO: case P_KB_LHI: case P_RIBBON:
        snprintf(out, (size_t)len, "%+.1f", dc_bip(v) * 5.0f); return;
    case P_PORTA: { float t = dc_porta(v); if (t <= 0) snprintf(out, (size_t)len, "OFF"); else { time_text(t, out, len); strncat(out, "/OCT", (size_t)len - strlen(out) - 1); } return; }
    case P_SUSTAIN: time_text(dc_sustain(v), out, len); return;
    case P_DRIFT: snprintf(out, (size_t)len, "%.1f Hz", dc_drift(v)); return;
    case P_VCM: if (v < 0.005f) snprintf(out, (size_t)len, "OFF"); else snprintf(out, (size_t)len, "%.0f%%", v * 100.0f); return;
    case P_PRESET_VOL: snprintf(out, (size_t)len, "%+.1f dB", dc_db6(v)); return;
    case P_RING_SPEED: hz_text(dc_ring_speed(v), out, len); return;
    case P_RING_ATK: case P_RING_DEC: time_text(dc_ring_time(v), out, len); return;
    case P_CH_SPEED: hz_text(dc_ch_speed(v), out, len); return;
    case P_TREM_SPEED: hz_text(dc_trem_speed(v), out, len); return;
    case P_SP_PRE: time_text(dc_sp_pre(v), out, len); return;
    case P_SP_DECAY: time_text(dc_sp_decay(v), out, len); return;
    case P_SP_MIX: snprintf(out, (size_t)len, "%.0f%%", v * 100.0f); return;
    case P_SWELL_TIME: time_text(dc_swell(v), out, len); return;
    case P_TUNE: snprintf(out, (size_t)len, "%+.1f ct", dc_tune(v)); return;
    default: ten_text(v, out, len); return;
    }
}
