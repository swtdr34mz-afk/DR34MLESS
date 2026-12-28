/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The parameters: a layer's (twice), then the master's, the menu's, the effects', SPACE, touch and the instrument's.
 * Each: its name, kind, choices, whether the panel's slider has its least at the top (the old way: the sub
 * oscillator, the touch response, the pitch, FEET), its default, the panel's printed ends. */
#include "dd.h"

static const char *const OFFON[] = { "OFF", "ON" };
static const char *const FEET[] = { "16'", "8'", "5 1/3'", "4'", "2 2/3'", "2'" };
static const char *const LWAVE[] = { "SINE", "SAW", "RAMP", "SQUARE", "RANDOM", "EXT" };
static const char *const GLISS[] = { "PORTAMENTO", "GLISSANDO" };
static const char *const PLAYB[] = { "SUSTAIN I", "SUSTAIN II" };
static const char *const VMODE[] = { "POLY", "MONO", "UNISON" };
static const char *const VOICES[] = { "1", "2", "3", "4", "5", "6", "7", "8" };
static const char *const HPFMOD[] = { "NORMAL", "INVERTED" };
static const char *const LDEPTH[] = { "CLASSIC", "EXTENDED" };
static const char *const LMODE[] = { "POLY", "MONO" };
static const char *const PWMMODE[] = { "SEPARATE", "SYNC" };
static const char *const ATKMAX[] = { "1 s", "2 s", "5 s", "10 s", "20 s", "50 s", "100 s" };
static const char *const DRMAX[] = { "15 s", "30 s", "60 s", "150 s" };
static const char *const BEND[] = { "1", "2", "3", "5", "7", "12", "24" };
static const char *const MDEST[] = { "LFO > VCO", "LFO > VCF", "LFO > VCA", "BRILLIANCE", "PORTAMENTO", "PWM SPEED I",
                                     "PWM SPEED II", "PWM SPEED I+II", "DETUNE", "FEET I", "FEET II" };
static const char *const POL[] = { "POSITIVE", "NEGATIVE" };
static const char *const RIB[] = { "2", "5", "7", "12", "24" };
static const char *const TOUCH[] = { "CHANNEL", "LAST NOTE", "SWELL", "MPE" };
static const char *const ELAYER[] = { "I", "II", "I + II" };
static const char *const LSYNC[] = { "OFF", "1/1", "1/2", "1/4", "1/8", "1/16", "1/2 T", "1/4 T", "1/8 T", "1/16 T",
                                     "1/2 D", "1/4 D", "1/8 D" };
static const char *const SPLIT[] = { "OFF", "0 OCT", "-1 OCT", "-2 OCT" };
static const char *const SNOTE[] = {
    "C1", "C#1", "D1", "D#1", "E1", "F1", "F#1", "G1", "G#1", "A1", "A#1", "B1", "C2", "C#2", "D2", "D#2", "E2", "F2", "F#2", "G2", "G#2", "A2", "A#2", "B2", "C3", "C#3", "D3", "D#3", "E3", "F3", "F#3", "G3", "G#3", "A3", "A#3", "B3", "C4", "C#4", "D4", "D#4", "E4", "F4", "F#4", "G4", "G#4", "A4", "A#4", "B4", "C5", "C#5", "D5", "D#5", "E5", "F5", "F#5", "G5", "G#5", "A5", "A#5", "B5", "C6" };
static const char *const KBW[] = { "1 OCT", "2 OCT", "3 OCT", "4 OCT", "5 OCT", "6 OCT", "7 OCT", "8 OCT", "9 OCT", "10 OCT" };

#define S(n, d, b, t) { n, PK_SLIDER, 0, 0, d, 0, b, t }
#define SI(n, d, b, t) { n, PK_SLIDER, 0, 1, d, 0, b, t }
#define B(n, d, b, t) { n, PK_BIPOLAR, 0, 0, d, 0, b, t }
#define BI(n, d, b, t) { n, PK_BIPOLAR, 0, 1, d, 0, b, t }
#define C(n, c, d) { n, PK_CHOICE, (uint8_t)(sizeof c / sizeof c[0]), 0, d, c, 0, 0 }
#define CI(n, c, d) { n, PK_CHOICE, (uint8_t)(sizeof c / sizeof c[0]), 1, d, c, 0, 0 }
#define W(n, d) { n, PK_SWITCH, 2, 0, d, OFFON, 0, 0 }

const dd_param_t DD_LAYER_PARAMS[LP_COUNT] = {
    [LP_PWM_SPEED] = S("PWM SPEED", 0.47f, "SLOW", "FAST"),
    [LP_PWM] = S("PWM", 0.0f, "0", "10"),
    [LP_PW] = S("PW", 0.0f, "50%", "97%"),
    [LP_SQUARE] = W("SQUARE", 0),
    [LP_SAW] = W("SAW", 1),
    [LP_NOISE] = S("NOISE", 0.0f, "0", "10"),
    [LP_HPF] = S("HPF", 0.0f, "LOW", "HIGH"),
    [LP_RESH] = S("RES H", 0.0f, "LOW", "HIGH"),
    [LP_LPF] = S("LPF", 0.75f, "LOW", "HIGH"),
    [LP_RESL] = S("RES L", 0.0f, "LOW", "HIGH"),
    [LP_IL] = S("IL", 0.0f, "0", "-5"),
    [LP_AL] = S("AL", 0.0f, "0", "+10"),
    [LP_FA] = S("VCF ATTACK", 0.2f, "SHORT", "LONG"),
    [LP_FD] = S("VCF DECAY", 0.35f, "SHORT", "LONG"),
    [LP_FR] = S("VCF RELEASE", 0.35f, "SHORT", "LONG"),
    [LP_VCF_LEVEL] = S("VCF LEVEL", 0.8f, "0", "10"),
    [LP_SINE] = S("SINE", 0.0f, "0", "10"),
    [LP_A] = S("ATTACK", 0.05f, "SHORT", "LONG"),
    [LP_D] = S("DECAY", 0.4f, "SHORT", "LONG"),
    [LP_S] = S("SUSTAIN", 1.0f, "0", "10"),
    [LP_R] = S("RELEASE", 0.3f, "SHORT", "LONG"),
    [LP_LEVEL] = S("LEVEL", 0.736f, "0", "10"),
    [LP_IBRIL] = S("INITIAL BRILLIANCE", 0.0f, "0", "10"),
    [LP_ILEVEL] = S("INITIAL LEVEL", 0.0f, "0", "10"),
    [LP_ABRIL] = S("AFTER BRILLIANCE", 0.0f, "0", "10"),
    [LP_ALEVEL] = S("AFTER LEVEL", 0.0f, "0", "10"),
};

const dd_param_t DD_MASTER_PARAMS[DD_NPARAM - P_MASTER] = {
#define M(p) [(p) - P_MASTER]
    M(P_COARSE) = BI("COARSE", 0.5f, "+", "-"),
    M(P_FINE) = BI("FINE", 0.5f, "+", "-"),
    M(P_DETUNE) = BI("DETUNE CH II", 0.5f, "+", "-"),
    M(P_FEET1) = CI("FEET I", FEET, 1),
    M(P_FEET2) = CI("FEET II", FEET, 1),
    M(P_LFO_WAVE) = CI("FUNCTION", LWAVE, 0),
    M(P_LFO_SPEED) = SI("SUB OSC SPEED", 0.45f, "FAST", "SLOW"),
    M(P_LFO_VCO) = SI("SUB OSC VCO", 0.0f, "MAX", "0"),
    M(P_LFO_VCF) = SI("SUB OSC VCF", 0.0f, "MAX", "0"),
    M(P_LFO_VCA) = SI("SUB OSC VCA", 0.0f, "MAX", "0"),
    M(P_MIX) = BI("MIX I/II", 0.5f, "II", "I"),
    M(P_BRIL) = BI("BRILLIANCE", 0.5f, "BRIGHT", "DARK"),
    M(P_RESO) = SI("RESONANCE", 0.0f, "MAX", "0"),
    M(P_TR_PBEND) = SI("INITIAL P.BEND", 0.0f, "MAX", "0"),
    M(P_TR_SPEED) = SI("AFTER SPEED", 0.0f, "MAX", "0"),
    M(P_TR_VCO) = SI("AFTER VCO", 0.0f, "MAX", "0"),
    M(P_TR_VCF) = SI("AFTER VCF", 0.0f, "MAX", "0"),
    M(P_KB_BLO) = B("KBD BRILLIANCE LOW", 0.5f, "-", "+"),
    M(P_KB_BHI) = B("KBD BRILLIANCE HIGH", 0.5f, "-", "+"),
    M(P_KB_LLO) = B("KBD LEVEL LOW", 0.5f, "-", "+"),
    M(P_KB_LHI) = B("KBD LEVEL HIGH", 0.5f, "-", "+"),
    M(P_PORTA) = S("PORTA/GLISS", 0.0f, "SHORT", "LONG"),
    M(P_GLISS) = C("PORTA MODE", GLISS, 0),
    M(P_SUSTAIN) = S("SUSTAIN", 0.4f, "SHORT", "LONG"),
    M(P_PLAYBACK) = C("PLAYBACK", PLAYB, 0),
    M(P_VMODE) = C("VOICE MODE", VMODE, 0),
    M(P_VOICES) = C("VOICES", VOICES, 7),
    M(P_DRIFT) = S("DRIFT", 0.1f, "0", "3 Hz"),
    M(P_HPF_MOD) = C("HPF MOD", HPFMOD, 0),
    M(P_LFO_DEPTH) = C("LFO DEPTH", LDEPTH, 0),
    M(P_LFO_MODE) = C("LFO MODE", LMODE, 0),
    M(P_PWM_MODE) = C("PWM MODE", PWMMODE, 0),
    M(P_ATK_MAX) = C("ATTACK TIME", ATKMAX, 0),
    M(P_DR_MAX) = C("DEC/REL TIME", DRMAX, 0),
    M(P_BEND) = C("BEND RANGE", BEND, 1),
    M(P_MOD_DEST) = C("MOD WHEEL", MDEST, 0),
    M(P_MOD_POL) = C("MOD POLARITY", POL, 0),
    M(P_PRESET_VOL) = B("PRESET VOLUME", 0.5f, "-6", "+6"),
    M(P_KB_WIDTH) = C("TRACKING WIDTH", KBW, 3),
    M(P_RING) = S("RING DEPTH", 0.0f, "0", "10"),
    M(P_RING_SPEED) = S("RING SPEED", 0.5f, "SLOW", "FAST"),
    M(P_RING_ATK) = S("RING ATTACK", 0.0f, "SHORT", "LONG"),
    M(P_RING_DEC) = S("RING DECAY", 0.0f, "SHORT", "LONG"),
    M(P_CHORUS) = W("CHORUS", 0),
    M(P_CH_SPEED) = S("CHORUS SPEED", 0.3f, "SLOW", "FAST"),
    M(P_CH_DEPTH) = S("CHORUS DEPTH", 0.5f, "0", "10"),
    M(P_TREM) = W("TREMOLO", 0),
    M(P_TREM_SPEED) = S("TREMOLO SPEED", 0.5f, "SLOW", "FAST"),
    M(P_TREM_DEPTH) = S("TREMOLO DEPTH", 0.4f, "0", "10"),
    M(P_SPACE) = W("SPACE", 1),
    M(P_SP_PRE) = S("SPACE PRE-DELAY", 0.2f, "0", "150 ms"),
    M(P_SP_SIZE) = S("SPACE SIZE", 0.75f, "SMALL", "HUGE"),
    M(P_SP_DECAY) = S("SPACE DECAY", 0.7f, "SHORT", "LONG"),
    M(P_SP_DAMP) = S("SPACE DAMPING", 0.45f, "BRIGHT", "DARK"),
    M(P_SP_MIX) = S("SPACE MIX", 0.3f, "DRY", "WET"),
    M(P_SWELL_TIME) = S("SWELL TIME", 0.5f, "FAST", "SLOW"),
    M(P_SWELL_DEPTH) = S("SWELL DEPTH", 0.7f, "0", "10"),
    M(P_RIBBON) = B("RIBBON", 0.5f, "DOWN", "UP"),
    M(P_RIB_RANGE) = C("RIBBON RANGE", RIB, 3),
    M(P_TOUCH) = C("PRESSURE FROM", TOUCH, 0),
    M(P_TUNE) = B("MASTER TUNE", 0.5f, "-50", "+50"),
    M(P_VOLUME) = S("VOLUME", 0.75f, "0", "10"),
    M(P_EDIT_LAYER) = C("EDIT LAYER", ELAYER, 2),
    M(P_SPLIT) = C("LOW SPLIT", SPLIT, 0),
    M(P_SPLIT_NOTE) = C("SPLIT POINT", SNOTE, 24),
    M(P_VCM) = S("VCM", 0.0f, "0", "100%"),
    M(P_LFO_SYNC) = C("LFO SYNC", LSYNC, 0),
#undef M
};
