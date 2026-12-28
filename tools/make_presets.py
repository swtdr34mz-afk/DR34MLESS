#!/usr/bin/env python3
# NOTE (10.12.2026): dsp/presets.c now ends with the factory (INIT PATCH + 3 SIGNATURE) and calls this bank DD_LEGACY:
# (20.12.2026) The data here is in the old LEVEL scale (12 % at 0): dd_preset_values must call dd_level_v1(v) after
# dd_legacy_values, the user files of version 1 are converted on loading too. (28.12.2026) The same for AL (old scale:
# 5 octaves): dd_al_v1(v) after dd_level_v1.
# after regenerating, rename DD_PRESETS/DD_NPRESETS/dd_preset_values to the LEGACY names and keep that end.
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 swtdr34mz (DR34MLESS)
"""The factory patches, written in the units one thinks in (seconds, Hz, cents, the panel's 0..10) and turned into
dsp/presets.c:   python3 tools/make_presets.py > dsp/presets.c

Every patch starts from INIT (the defaults in dsp/params_data.c) and sets what it needs. A layer's settings go in
I={...} / II={...}; the master's, the menu's, the expander's and SPACE's in M={...}.

The NIGHT CITY sounds are our own, built around what dual-layer polysynths of the late seventies are loved for (two
layers, the band-pass of an HPF and an LPF, the IL/AL filter envelope, velocity and pressure on brilliance and level,
the vibrato that comes with pressure, the ribbon's slides, a long, dark hall) and by ear."""
import math, sys

# --------------------------------------------------------------------------------------- the units ---
def ten(x):            return x / 10.0                                   # the panel's 0..10
def atk(s, mx=1.0):    return max(0.0, min(1.0, math.log(s / 0.001) / math.log(mx / 0.001)))
def dec(s, mx=15.0):   return max(0.0, min(1.0, math.log(s / 0.005) / math.log(mx / 0.005)))
def lpf(hz):           return max(0.0, min(1.0, math.log2(hz / 30.0) / 10.0))   # at middle C (it follows the keys)
def hpf(hz):           return max(0.0, min(1.0, math.log2(hz / 12.0) / 10.0))
def q(qv):             return max(0.0, min(1.0, math.sqrt(max(0.0, qv - 0.55) / 6.0)))
def il(x):             return x / 5.0                                    # 0 .. -5 (give it as a positive number)
def al(x):             return x / 5.0
def pw(pct):           return (pct / 100.0 - 0.5) / 0.4
def pwm_hz(hz):        return math.log(hz / 0.25) / math.log(280.0)
def lfo_hz(hz):        return math.log(hz / 0.7) / math.log(25.0 / 0.7)
def cents_bip2(c):     # DETUNE: +-1 semitone, fine near the middle
    s = c / 100.0
    e = math.copysign(math.sqrt(abs(s)), s)
    return 0.5 + e / 2.0
def semis(st, rng):    return 0.5 + st / rng / 2.0                         # a plain bipolar slider
def porta(s_oct):      return 0.0 if s_oct <= 0 else math.log(s_oct / 0.004) / math.log(500.0)
def sustain(s):        return math.log(s / 0.05) / math.log(300.0)
def sp_decay(s):       return math.log(s / 0.4) / math.log(75.0)
def ring_hz(hz):       return math.log(hz / 0.5) / math.log(4000.0)
def ring_t(s):         return math.log(s / 0.002) / math.log(2500.0)
def ch_hz(hz):         return math.log(hz / 0.1) / math.log(80.0)
def trem_hz(hz):       return math.log(hz / 0.3) / math.log(40.0)
def swell(s):          return math.log(s / 0.05) / math.log(80.0)

ATK_MAX = {1: 0, 2: 1, 5: 2, 10: 3, 20: 4, 50: 5, 100: 6}
DR_MAX = {15: 0, 30: 1, 60: 2, 150: 3}
FEET = {"16": 0, "8": 1, "5": 2, "4": 3, "2.6": 4, "2": 5}
WAVE = {"sine": 0, "saw": 1, "ramp": 2, "square": 3, "random": 4, "ext": 5}
MDEST = {"vco": 0, "vcf": 1, "vca": 2, "bril": 3, "porta": 4, "pwm1": 5, "pwm2": 6, "pwm12": 7, "detune": 8, "feet1": 9, "feet2": 10}

LAYER_KEYS = {
    "pwm_speed": "LP_PWM_SPEED", "pwm": "LP_PWM", "pw": "LP_PW", "square": "LP_SQUARE", "saw": "LP_SAW", "noise": "LP_NOISE",
    "hpf": "LP_HPF", "resh": "LP_RESH", "lpf": "LP_LPF", "resl": "LP_RESL", "il": "LP_IL", "al": "LP_AL",
    "fa": "LP_FA", "fd": "LP_FD", "fr": "LP_FR", "vcf_level": "LP_VCF_LEVEL", "sine": "LP_SINE",
    "a": "LP_A", "d": "LP_D", "s": "LP_S", "r": "LP_R", "level": "LP_LEVEL",
    "ibril": "LP_IBRIL", "ilevel": "LP_ILEVEL", "abril": "LP_ABRIL", "alevel": "LP_ALEVEL",
}
MASTER_KEYS = {
    "coarse": "P_COARSE", "fine": "P_FINE", "detune": "P_DETUNE", "feet1": "P_FEET1", "feet2": "P_FEET2",
    "lfo_wave": "P_LFO_WAVE", "lfo_speed": "P_LFO_SPEED", "lfo_vco": "P_LFO_VCO", "lfo_vcf": "P_LFO_VCF", "lfo_vca": "P_LFO_VCA",
    "mix": "P_MIX", "bril": "P_BRIL", "reso": "P_RESO",
    "tr_pbend": "P_TR_PBEND", "tr_speed": "P_TR_SPEED", "tr_vco": "P_TR_VCO", "tr_vcf": "P_TR_VCF",
    "kb_blo": "P_KB_BLO", "kb_bhi": "P_KB_BHI", "kb_llo": "P_KB_LLO", "kb_lhi": "P_KB_LHI",
    "porta": "P_PORTA", "gliss": "P_GLISS", "sustain": "P_SUSTAIN", "playback": "P_PLAYBACK",
    "vmode": "P_VMODE", "voices": "P_VOICES", "drift": "P_DRIFT", "hpf_mod": "P_HPF_MOD", "lfo_depth": "P_LFO_DEPTH",
    "lfo_mode": "P_LFO_MODE", "pwm_mode": "P_PWM_MODE", "atk_max": "P_ATK_MAX", "dr_max": "P_DR_MAX",
    "bend": "P_BEND", "mod_dest": "P_MOD_DEST", "mod_pol": "P_MOD_POL", "preset_vol": "P_PRESET_VOL", "kb_width": "P_KB_WIDTH",
    "ring": "P_RING", "ring_speed": "P_RING_SPEED", "ring_atk": "P_RING_ATK", "ring_dec": "P_RING_DEC",
    "chorus": "P_CHORUS", "ch_speed": "P_CH_SPEED", "ch_depth": "P_CH_DEPTH",
    "trem": "P_TREM", "trem_speed": "P_TREM_SPEED", "trem_depth": "P_TREM_DEPTH",
    "space": "P_SPACE", "sp_pre": "P_SP_PRE", "sp_size": "P_SP_SIZE", "sp_decay": "P_SP_DECAY", "sp_damp": "P_SP_DAMP", "sp_mix": "P_SP_MIX",
    "swell_time": "P_SWELL_TIME", "swell_depth": "P_SWELL_DEPTH", "rib_range": "P_RIB_RANGE",
    "vcm": "P_VCM",
}

PATCHES = []
def patch(name, cat, I=None, II=None, M=None, same=False, lev=1.0):
    """same: layer II starts as a copy of layer I; lev: both layers' LEVEL times this"""
    I = dict(I or {})
    II2 = dict(I) if same else {}
    II2.update(II or {})
    for d in (I, II2):
        if "level" in d: d["level"] = min(1.0, d["level"] * lev)
    M = dict(M or {})
    if cat != "SIGNATURE" and sum(1 for x in PATCHES if x[1] != "SIGNATURE") > 10 and M.get("space"):
        # (beyond the first ten: the hall as one would set it in a mix - under the sound, not over it)
        M["sp_mix"] = round(M.get("sp_mix", 0.3) * 0.65, 3)
        M["sp_decay"] = min(M.get("sp_decay", 0.6), sp_decay(9.0))
    PATCHES.append((name, cat, I, II2, M))

# the halls they sit in (HALL and BIG: below, with the first ten)
ROOM = dict(space=1, sp_pre=0.01 / 0.15, sp_size=0.4, sp_decay=sp_decay(1.6), sp_damp=0.4, sp_mix=0.18)
DRY = dict(space=0)
def M_(*parts, **kw):
    d = {}
    for p in parts: d.update(p)
    d.update(kw)
    return d

# ====================================================================================== SIGNATURE ===
# The first ten anyone hears: the reason to open the instrument. Each a different reason to start a track - the
# brass, a pluck for a sequence, a bass, a pad that moves, a lead, keys, a choir - all played with VCM, every voice its
# own card, so a chord is a little alive before anything moves. Our own sounds and names: rain, neon, late trains.
HALL_S = dict(space=1, sp_pre=0.03 / 0.15, sp_size=0.85, sp_decay=sp_decay(5.5), sp_damp=0.55, sp_mix=0.22)
BIG_S = dict(space=1, sp_pre=0.045 / 0.15, sp_size=0.96, sp_decay=sp_decay(8.5), sp_damp=0.6, sp_mix=0.27)

# The oath: the band-pass brass opening wide over a third of a second, II a hollow pulse under it, the scoop and
# the vibrato under the fingers, a long dark hall - play one chord and hold it.
patch("MIDNIGHT OATH", "SIGNATURE",
      I=dict(saw=1, hpf=hpf(80), resh=q(1.0), lpf=lpf(700), resl=q(1.9), il=il(0.7), al=al(2.6),
             fa=atk(0.38), fd=dec(2.6), fr=dec(1.4), vcf_level=ten(9.0), sine=ten(1.0),
             a=atk(0.06), d=dec(2.5), s=ten(8.8), r=dec(1.5), level=ten(4.6),
             ibril=ten(3.0), ilevel=ten(3.0), abril=ten(5.5), alevel=ten(2.5)),
      II=dict(saw=1, square=1, pw=pw(50), hpf=hpf(100), resh=q(0.8), lpf=lpf(560), resl=q(1.4), il=il(0.9),
              al=al(2.0), fa=atk(0.5), fd=dec(3.0), fr=dec(1.6), vcf_level=ten(8.0), a=atk(0.09), d=dec(2.5),
              s=ten(8.8), r=dec(1.6), level=ten(3.6), ibril=ten(2.0), abril=ten(5.5), alevel=ten(3.0)),
      M=M_(BIG_S, detune=cents_bip2(8), lfo_wave=WAVE["sine"], lfo_speed=lfo_hz(5.6), tr_vco=ten(5.0), tr_vcf=ten(1.0),
           tr_pbend=ten(1.0), drift=ten(0.9), rib_range=3, swell_time=swell(0.6), swell_depth=ten(7.0),
           chorus=1, ch_speed=ch_hz(0.28), ch_depth=ten(2.5), sp_mix=0.24, vcm=0.55))

# A pluck for sequences and arpeggios: a resonant square snapped shut, a saw an octave up ringing out, the hall
# catching every note. Velocity opens it.
patch("CHROME RAIN", "SIGNATURE",
      I=dict(square=1, pw=pw(64), hpf=hpf(180), resh=q(1.2), lpf=lpf(520), resl=q(3.2), il=il(0.0), al=al(4.2),
             fa=atk(0.002), fd=dec(0.28), fr=dec(0.35), vcf_level=ten(9.0), a=atk(0.001), d=dec(0.9), s=ten(1.5),
             r=dec(0.9), level=ten(5.0), ibril=ten(4.0), ilevel=ten(4.0)),
      II=dict(saw=1, hpf=hpf(300), lpf=lpf(900), resl=q(2.0), al=al(3.0), fa=atk(0.001), fd=dec(0.45),
              fr=dec(0.5), vcf_level=ten(7.0), sine=ten(2.0), a=atk(0.001), d=dec(1.4), s=ten(0.0), r=dec(1.2),
              level=ten(3.2), ibril=ten(3.0), ilevel=ten(3.0)),
      M=M_(HALL_S, feet2=FEET["4"], detune=cents_bip2(6), drift=ten(0.5), chorus=1, ch_speed=ch_hz(0.5),
           ch_depth=ten(3.0), sp_decay=sp_decay(5.0), sp_mix=0.26, vcm=0.45), lev=1.6)

# The engine room: two 16' oscillators, a quick filter thump and a round sine under it; MONO with a short glide.
patch("VELVET ENGINE", "SIGNATURE",
      I=dict(saw=1, hpf=hpf(30), lpf=lpf(220), resl=q(2.4), il=il(0.0), al=al(3.0), fa=atk(0.003), fd=dec(0.35),
             fr=dec(0.2), vcf_level=ten(9.5), sine=ten(2.5), a=atk(0.002), d=dec(0.8), s=ten(8.0), r=dec(0.18),
             level=ten(5.5), ibril=ten(4.0), ilevel=ten(3.0)),
      II=dict(square=1, pw=pw(55), hpf=hpf(25), lpf=lpf(160), resl=q(1.5), al=al(2.0), fa=atk(0.005),
              fd=dec(0.5), fr=dec(0.25), vcf_level=ten(8.0), sine=ten(3.0), a=atk(0.002), d=dec(1.0), s=ten(8.5),
              r=dec(0.2), level=ten(4.0), ibril=ten(2.0)),
      M=M_(ROOM, feet1=FEET["16"], feet2=FEET["16"], detune=cents_bip2(4), vmode=1, porta=porta(0.04),
           drift=ten(0.4), sp_mix=0.1, vcm=0.3))

# A sodium-lit haze: a slowly sweeping pulse and a saw, the filters breathing with the sub oscillator,
# deep chorus, a big hall - every voice a little different, so it never stands still.
patch("SODIUM HAZE", "SIGNATURE",
      I=dict(square=1, pw=pw(55), pwm=ten(5.5), pwm_speed=pwm_hz(0.3), noise=ten(0.8), hpf=hpf(140), resh=q(1.0),
             lpf=lpf(900), resl=q(1.8), il=il(1.2), al=al(1.6), fa=atk(2.5, 5), fd=dec(5.0), fr=dec(4.0),
             vcf_level=ten(8.0), sine=ten(1.5), a=atk(1.6, 5), d=dec(4.0), s=ten(9.0), r=dec(4.5), level=ten(4.0),
             abril=ten(4.0), alevel=ten(2.0)),
      II=dict(saw=1, hpf=hpf(90), lpf=lpf(650), resl=q(1.4), il=il(1.0), al=al(1.4), fa=atk(3.5, 5), fd=dec(6.0),
              fr=dec(4.5), vcf_level=ten(7.5), a=atk(2.2, 5), d=dec(4.0), s=ten(9.0), r=dec(5.0), level=ten(3.5),
              abril=ten(3.5)),
      M=M_(BIG_S, atk_max=ATK_MAX[5], detune=cents_bip2(-11), lfo_wave=WAVE["sine"], lfo_speed=lfo_hz(0.8),
           lfo_vcf=ten(2.5), drift=ten(1.4), chorus=1, ch_speed=ch_hz(0.3), ch_depth=ten(5.5),
           sp_decay=sp_decay(9.0), sp_mix=0.3, vcm=0.65))

# The lead for the last train out: a singing saw and pulse, MONO with a glide, the vibrato coming with pressure,
# the ribbon for the bends.
patch("LAST TRAIN NORTH", "SIGNATURE",
      I=dict(saw=1, hpf=hpf(120), resh=q(1.2), lpf=lpf(1200), resl=q(2.2), il=il(0.4), al=al(2.2), fa=atk(0.06),
             fd=dec(1.2), fr=dec(0.6), vcf_level=ten(9.0), a=atk(0.02), d=dec(1.5), s=ten(9.0), r=dec(0.5),
             level=ten(5.0), ibril=ten(3.0), ilevel=ten(3.0), abril=ten(5.0), alevel=ten(3.0)),
      II=dict(square=1, pw=pw(60), pwm=ten(2.0), pwm_speed=pwm_hz(4.0), hpf=hpf(150), lpf=lpf(900), resl=q(1.5),
              al=al(1.5), fa=atk(0.08), fd=dec(1.4), fr=dec(0.6), vcf_level=ten(8.0), a=atk(0.03), d=dec(1.5),
              s=ten(9.0), r=dec(0.55), level=ten(3.0), abril=ten(4.0)),
      M=M_(HALL_S, vmode=1, porta=porta(0.08), detune=cents_bip2(6), lfo_wave=WAVE["sine"], lfo_speed=lfo_hz(5.4),
           lfo_vco=ten(0.6), tr_vco=ten(6.0), tr_pbend=ten(2.0), rib_range=3, drift=ten(0.8), chorus=1,
           ch_speed=ch_hz(0.4), ch_depth=ten(1.5), sp_mix=0.22, vcm=0.3))

# Paper lanterns over the water: struck sines with a little filtered edge, an octave above on II, a breath of
# ring modulation for the shimmer; chords ring into the hall.
patch("PAPER LANTERNS", "SIGNATURE",
      I=dict(sine=ten(8.0), vcf_level=ten(3.5), square=1, pw=pw(50), hpf=hpf(400), lpf=lpf(2600), resl=q(1.6),
             al=al(2.5), fa=atk(0.001), fd=dec(0.4), fr=dec(0.6), a=atk(0.001), d=dec(3.5), s=ten(0.8), r=dec(2.5),
             level=ten(4.5), ibril=ten(3.0), ilevel=ten(4.0)),
      II=dict(sine=ten(6.0), vcf_level=ten(1.5), saw=1, hpf=hpf(600), lpf=lpf(3000), al=al(1.5), fa=atk(0.001),
              fd=dec(0.3), a=atk(0.001), d=dec(1.6), s=ten(0.0), r=dec(1.6), level=ten(3.0), ilevel=ten(4.0)),
      M=M_(HALL_S, feet2=FEET["4"], ring=ten(1.2), ring_speed=ring_hz(520), drift=ten(0.4), chorus=1,
           ch_speed=ch_hz(0.8), ch_depth=ten(3.5), sp_decay=sp_decay(6.0), sp_mix=0.26, vcm=0.5))

# A hollow sun: the fifth (5 1/3') over a saw, slow and wide; one finger plays a whole chord.
patch("HOLLOW SUN", "SIGNATURE",
      I=dict(saw=1, hpf=hpf(160), resh=q(1.6), lpf=lpf(1100), resl=q(2.0), il=il(0.8), al=al(1.4),
             fa=atk(0.9, 5), fd=dec(3.0), fr=dec(3.0), vcf_level=ten(8.0), a=atk(0.7, 5), d=dec(3.0), s=ten(9.0),
             r=dec(3.5), level=ten(4.0), abril=ten(4.0), alevel=ten(2.0)),
      II=dict(square=1, pw=pw(52), pwm=ten(3.0), pwm_speed=pwm_hz(0.5), hpf=hpf(120), lpf=lpf(800), resl=q(1.4),
              il=il(0.8), al=al(1.2), fa=atk(1.2, 5), fd=dec(3.0), fr=dec(3.5), vcf_level=ten(7.5), sine=ten(2.0),
              a=atk(0.9, 5), d=dec(3.0), s=ten(9.0), r=dec(4.0), level=ten(3.2), abril=ten(3.5)),
      M=M_(BIG_S, atk_max=ATK_MAX[5], feet2=FEET["5"], detune=cents_bip2(5), lfo_wave=WAVE["sine"],
           lfo_speed=lfo_hz(5.0), tr_vco=ten(3.5), drift=ten(1.0), chorus=1, ch_speed=ch_hz(0.4), ch_depth=ten(4.0),
           sp_decay=sp_decay(8.0), sp_mix=0.3, vcm=0.6))

# A choir in the static: two narrow band-passes (resonant HPF and LPF) for the vowel, a breath of noise, the
# slow vibrato of many singers; each voice its own card - an ensemble, not one voice copied.
patch("STATIC PRAYER", "SIGNATURE",
      I=dict(square=1, pw=pw(50), noise=ten(1.8), hpf=hpf(450), resh=q(3.0), lpf=lpf(1300), resl=q(3.0),
             il=il(0.4), al=al(0.8), fa=atk(0.8, 5), fd=dec(3.0), fr=dec(3.0), vcf_level=ten(8.5), sine=ten(1.5),
             a=atk(0.7, 5), d=dec(3.0), s=ten(9.0), r=dec(3.0), level=ten(4.5), abril=ten(3.0)),
      II=dict(saw=1, hpf=hpf(300), resh=q(2.5), lpf=lpf(900), resl=q(2.6), al=al(0.8), fa=atk(1.0, 5),
              fd=dec(3.0), fr=dec(3.2), vcf_level=ten(8.0), a=atk(0.9, 5), d=dec(3.0), s=ten(9.0), r=dec(3.4),
              level=ten(3.6), abril=ten(3.0)),
      M=M_(BIG_S, atk_max=ATK_MAX[5], detune=cents_bip2(9), lfo_wave=WAVE["sine"], lfo_speed=lfo_hz(5.0),
           lfo_vco=ten(0.6), tr_vco=ten(3.0), drift=ten(1.2), chorus=1, ch_speed=ch_hz(0.35), ch_depth=ten(6.5),
           sp_decay=sp_decay(9.0), sp_mix=0.32, vcm=0.5))

# Iron tide: all eight voices in UNISON, each its own card - a wall that hits hard and slides with the glide.
patch("IRON TIDE", "SIGNATURE",
      I=dict(saw=1, hpf=hpf(70), resh=q(1.4), lpf=lpf(480), resl=q(2.8), il=il(0.0), al=al(3.6), fa=atk(0.004),
             fd=dec(0.5), fr=dec(0.4), vcf_level=ten(9.5), a=atk(0.002), d=dec(1.0), s=ten(7.5), r=dec(0.35),
             level=ten(4.5), ibril=ten(5.0), ilevel=ten(4.0), abril=ten(3.0)),
      II=dict(saw=1, square=1, pw=pw(66), hpf=hpf(60), lpf=lpf(380), resl=q(2.0), al=al(3.2), fa=atk(0.006),
              fd=dec(0.6), fr=dec(0.45), vcf_level=ten(9.0), a=atk(0.003), d=dec(1.0), s=ten(7.5), r=dec(0.4),
              level=ten(3.6), ibril=ten(4.0), ilevel=ten(4.0)),
      M=M_(HALL_S, vmode=2, detune=cents_bip2(7), drift=ten(1.5), porta=porta(0.02), tr_pbend=ten(1.5),
           sp_mix=0.18, vcm=0.7), lev=0.6)

# Keys you half remember: a struck pulse and saw with a sine body, decaying to a soft hold, chorus and a slow
# tremolo - chords for a whole song.
patch("DREAM RECALL", "SIGNATURE",
      I=dict(square=1, pw=pw(60), pwm=ten(2.5), pwm_speed=pwm_hz(1.2), hpf=hpf(110), resh=q(0.9), lpf=lpf(1400),
             resl=q(1.3), il=il(1.0), al=al(1.6), fa=atk(0.002), fd=dec(0.9), fr=dec(0.8), vcf_level=ten(8.0),
             sine=ten(3.5), a=atk(0.003), d=dec(3.0), s=ten(4.0), r=dec(1.0), level=ten(4.5), ibril=ten(4.0),
             ilevel=ten(4.0)),
      II=dict(saw=1, hpf=hpf(90), lpf=lpf(900), resl=q(1.1), il=il(0.8), al=al(1.0), fa=atk(0.004), fd=dec(1.2),
              fr=dec(1.0), vcf_level=ten(7.0), sine=ten(2.0), a=atk(0.004), d=dec(3.5), s=ten(3.5), r=dec(1.1),
              level=ten(3.2), ibril=ten(3.0), ilevel=ten(3.0)),
      M=M_(HALL_S, detune=cents_bip2(-8), drift=ten(1.0), chorus=1, ch_speed=ch_hz(0.5), ch_depth=ten(4.5),
           trem=1, trem_speed=trem_hz(4.2), trem_depth=ten(2.0), vcm=0.55))

# =========================================================================================== INIT ===
patch("INIT", "INIT", I=dict(saw=1, lpf=0.75), II=dict(saw=1, lpf=0.75), M=dict(space=0))

# ===================================================================================== NIGHT CITY ===
# The first ten are the instrument's calling card. What players and reviewers say dual-layer polysynths are loved for, and what
# they are built around:
#  - the two layers, each its own complete synth, a few cents apart: the width and the slow beating of the brass;
#  - the HPF and the LPF in series, a band-pass that the IL/AL envelope sweeps: the brass "bwaah" that opens and
#    settles (decay only - no sustain on the filter contour), resonant but never whistling, nasal on its own and huge
#    in a mix;
#  - touch: velocity for the bite, polyphonic pressure for brightness, level and the vibrato that only comes when a
#    note is leaned into - every note its own (they also sound alive without pressure: the envelope does the swell);
#  - the ribbon's slides; the initial pitch bend's small scoop into a note;
#  - the hall: long and dark, but under the sound, not over it.
# The hall here is set as one would in a mix: present, never washing the playing away.
HALL = dict(space=1, sp_pre=0.03 / 0.15, sp_size=0.82, sp_decay=sp_decay(5.5), sp_damp=0.55, sp_mix=0.2)
BIG = dict(space=1, sp_pre=0.04 / 0.15, sp_size=0.95, sp_decay=sp_decay(8.0), sp_damp=0.6, sp_mix=0.24)

# The night's brass. Two saws seven cents apart; the band-pass low (HPF under the fundamental, LPF a little
# above it, a touch of resonance for a nasal edge); the filter swelling open over a third of a second and
# settling over two (IL a little under the slider, AL well over it); velocity sets the bite, pressure opens it
# further and brings the vibrato; a small scoop into each note. Layer II a pulse at 50 % for the hollow body under
# the saw's edge, a shade later and darker.
patch("NEON DUSK", "NIGHT CITY",
      I=dict(saw=1, hpf=hpf(85), resh=q(1.0), lpf=lpf(760), resl=q(1.7), il=il(0.6), al=al(2.4),
             fa=atk(0.32), fd=dec(2.2), fr=dec(1.1), vcf_level=ten(9.0), sine=ten(0.8),
             a=atk(0.05), d=dec(2.5), s=ten(8.5), r=dec(1.1), level=ten(4.5),
             ibril=ten(3.0), ilevel=ten(3.5), abril=ten(5.0), alevel=ten(2.5)),
      II=dict(square=1, pw=pw(50), saw=1, hpf=hpf(110), resh=q(0.8), lpf=lpf(620), resl=q(1.3), il=il(0.8),
              al=al(2.0), fa=atk(0.42), fd=dec(2.6), fr=dec(1.2), vcf_level=ten(8.0), a=atk(0.07), d=dec(2.5),
              s=ten(8.5), r=dec(1.2), level=ten(3.8), ibril=ten(2.5), ilevel=ten(3.0), abril=ten(5.5), alevel=ten(3.0)),
      M=M_(HALL, detune=cents_bip2(7), lfo_wave=WAVE["sine"], lfo_speed=lfo_hz(5.7), tr_vco=ten(5.5), tr_vcf=ten(1.0),
           tr_pbend=ten(1.2), drift=ten(0.8), rib_range=3, swell_time=swell(0.6), swell_depth=ten(7.0),
           chorus=1, ch_speed=ch_hz(0.3), ch_depth=ten(2.0), sp_size=0.9, sp_decay=sp_decay(6.0), sp_mix=0.2))

# The same brass, played hard - quicker, brighter, more resonant, velocity counting for much more;
# for the stabs and the long ribbon falls over the drums.
patch("HIGHRISE BRASS", "NIGHT CITY",
      I=dict(saw=1, hpf=hpf(95), resh=q(1.1), lpf=lpf(900), resl=q(2.0), il=il(0.4), al=al(3.0),
             fa=atk(0.09), fd=dec(1.2), fr=dec(0.7), vcf_level=ten(9.0), a=atk(0.012), d=dec(1.6), s=ten(8.0),
             r=dec(0.7), level=ten(4.0), ibril=ten(5.0), ilevel=ten(5.0), abril=ten(4.5), alevel=ten(2.0)),
      II=dict(saw=1, hpf=hpf(80), resh=q(0.9), lpf=lpf(780), resl=q(1.6), il=il(0.6), al=al(2.6),
              fa=atk(0.12), fd=dec(1.4), fr=dec(0.8), vcf_level=ten(8.5), a=atk(0.015), d=dec(1.8), s=ten(8.0),
              r=dec(0.8), level=ten(3.8), ibril=ten(4.5), ilevel=ten(4.5), abril=ten(5.0), alevel=ten(2.5)),
      M=M_(HALL, detune=cents_bip2(-8), lfo_speed=lfo_hz(5.9), tr_vco=ten(5.0), tr_pbend=ten(1.0), drift=ten(0.8),
           rib_range=3, chorus=1, ch_speed=ch_hz(0.35), ch_depth=ten(1.6), sp_decay=sp_decay(4.5), sp_mix=0.17))

# A harmonica-like reed. A narrow pulse through a tight, resonant band-pass, a softer saw
# under it; pressure brightens and swells each line differently; vibrato and its speed on pressure; a short glide;
# SUSTAIN II, so a held chord rings under a moving line.
patch("RAIN BLUES", "NIGHT CITY",
      I=dict(square=1, pw=pw(76), pwm=ten(0.8), pwm_speed=pwm_hz(0.6), hpf=hpf(380), resh=q(2.2), lpf=lpf(1100),
             resl=q(2.6), il=il(1.6), al=al(1.3), fa=atk(0.14), fd=dec(0.8), fr=dec(0.5), vcf_level=ten(9.0),
             a=atk(0.04), d=dec(1.2), s=ten(9.0), r=dec(0.45), level=ten(3.0),
             ibril=ten(3.0), ilevel=ten(4.0), abril=ten(7.0), alevel=ten(5.0)),
      II=dict(saw=1, hpf=hpf(150), resh=q(1.0), lpf=lpf(520), resl=q(1.4), il=il(1.0), al=al(1.2), fa=atk(0.25),
              fd=dec(1.2), fr=dec(0.6), vcf_level=ten(7.0), sine=ten(1.0), a=atk(0.15), d=dec(1.6), s=ten(8.5),
              r=dec(0.6), level=ten(1.5), ibril=ten(1.0), ilevel=ten(2.0), abril=ten(3.0), alevel=ten(6.0)),
      M=M_(HALL, detune=cents_bip2(5), lfo_speed=lfo_hz(5.2), tr_vco=ten(7.0), tr_speed=ten(3.0), tr_vcf=ten(2.0),
           tr_pbend=ten(3.0), porta=porta(0.05), playback=1, drift=ten(1.0), rib_range=1,
           swell_time=swell(0.7), swell_depth=ten(8.0), sp_decay=sp_decay(4.5), sp_mix=0.16))

# Brass swells - soft, slow, the filter blooming over a second and never
# all the way; II a slowly moving pulse a few cents off for the shimmer; a little chorus; long releases.
patch("AFTERGLOW", "NIGHT CITY",
      I=dict(saw=1, hpf=hpf(75), resh=q(0.9), lpf=lpf(640), resl=q(1.4), il=il(0.8), al=al(1.9),
             fa=atk(1.1, 5), fd=dec(3.5), fr=dec(2.5), vcf_level=ten(8.5), sine=ten(1.0), a=atk(0.55, 5),
             d=dec(3.0), s=ten(9.0), r=dec(2.4), level=ten(4.5), ibril=ten(1.5), abril=ten(4.5), alevel=ten(2.5)),
      II=dict(square=1, pw=pw(56), pwm=ten(3.0), pwm_speed=pwm_hz(0.4), hpf=hpf(90), lpf=lpf(560), resl=q(1.2),
              il=il(1.0), al=al(1.6), fa=atk(1.5, 5), fd=dec(4.0), fr=dec(2.8), vcf_level=ten(8.0), a=atk(0.8, 5),
              d=dec(3.0), s=ten(9.0), r=dec(2.8), level=ten(3.6), abril=ten(4.0), alevel=ten(3.0)),
      M=M_(BIG, atk_max=ATK_MAX[5], detune=cents_bip2(9), lfo_speed=lfo_hz(4.8), tr_vco=ten(4.0), drift=ten(1.2),
           chorus=1, ch_speed=ch_hz(0.45), ch_depth=ten(3.0), sp_decay=sp_decay(7.0), sp_mix=0.26))

# A soft, breathing bed - a slowly moving pulse and a sine, a breath of noise;
# II a mellow saw a little off; chorus; nothing sharp anywhere.
patch("OLD PHOTOGRAPH", "NIGHT CITY",
      I=dict(square=1, pw=pw(52), pwm=ten(4.0), pwm_speed=pwm_hz(0.35), noise=ten(1.4), hpf=hpf(110), resh=q(0.8),
             lpf=lpf(820), resl=q(1.3), il=il(1.0), al=al(1.0), fa=atk(1.2, 5), fd=dec(3.5), fr=dec(3.0),
             vcf_level=ten(7.5), sine=ten(3.5), a=atk(0.9, 5), d=dec(3.0), s=ten(9.0), r=dec(2.8), level=ten(4.0),
             ibril=ten(1.0), abril=ten(3.5), alevel=ten(2.0)),
      II=dict(saw=1, hpf=hpf(70), lpf=lpf(600), resl=q(1.0), il=il(1.0), al=al(0.8), fa=atk(1.6, 5), fd=dec(3.5),
              fr=dec(3.2), vcf_level=ten(7.0), sine=ten(1.5), a=atk(1.2, 5), d=dec(3.0), s=ten(9.0), r=dec(3.2),
              level=ten(3.2), abril=ten(3.0), alevel=ten(2.5)),
      M=M_(BIG, atk_max=ATK_MAX[5], detune=cents_bip2(-10), lfo_speed=lfo_hz(4.2), lfo_vco=ten(0.9), drift=ten(1.4),
           chorus=1, ch_speed=ch_hz(0.35), ch_depth=ten(4.5), sp_decay=sp_decay(6.0), sp_mix=0.2))

# A warm bed: a broad PWM and a saw, the chorus, a soft attack; velocity warms it a little.
patch("LATE LOUNGE", "NIGHT CITY",
      I=dict(square=1, pw=pw(58), pwm=ten(5.0), pwm_speed=pwm_hz(0.8), hpf=hpf(95), lpf=lpf(1000), resl=q(1.2),
             il=il(0.8), al=al(1.0), fa=atk(0.45), fd=dec(2.5), fr=dec(2.0), vcf_level=ten(8.0), a=atk(0.3),
             d=dec(2.0), s=ten(9.0), r=dec(1.8), level=ten(4.0), ibril=ten(2.0), ilevel=ten(2.5), abril=ten(3.0)),
      II=dict(saw=1, hpf=hpf(70), lpf=lpf(760), resl=q(1.0), il=il(0.6), al=al(0.8), fa=atk(0.6), fd=dec(2.5),
              fr=dec(2.2), vcf_level=ten(7.5), sine=ten(1.5), a=atk(0.4), d=dec(2.0), s=ten(9.0), r=dec(2.0),
              level=ten(3.6), ilevel=ten(2.0), abril=ten(2.5)),
      M=M_(HALL, detune=cents_bip2(8), lfo_speed=lfo_hz(5.0), tr_vco=ten(3.5), drift=ten(1.0), chorus=1,
           ch_speed=ch_hz(0.6), ch_depth=ten(5.0), sp_mix=0.2))

# Strings over the city, the ensemble kind: a beating pulse and a saw, the HPF taking the weight away so they sit
# above everything, a deep slow chorus for the ensemble; attack and release like a section.
patch("SKYLINE STRINGS", "NIGHT CITY",
      I=dict(square=1, pw=pw(55), pwm=ten(6.0), pwm_speed=pwm_hz(1.0), hpf=hpf(220), resh=q(0.8), lpf=lpf(2400),
             resl=q(1.0), il=il(0.6), al=al(0.6), fa=atk(0.45), fd=dec(2.0), fr=dec(1.5), vcf_level=ten(8.0),
             a=atk(0.32), d=dec(2.0), s=ten(9.0), r=dec(1.4), level=ten(4.0), ibril=ten(1.5), abril=ten(3.0),
             alevel=ten(2.0)),
      II=dict(saw=1, hpf=hpf(180), lpf=lpf(2000), resl=q(1.0), il=il(0.6), al=al(0.4), fa=atk(0.55), fd=dec(2.0),
              fr=dec(1.6), vcf_level=ten(7.5), a=atk(0.4), d=dec(2.0), s=ten(9.0), r=dec(1.6), level=ten(3.6),
              abril=ten(2.5)),
      M=M_(HALL, detune=cents_bip2(11), lfo_speed=lfo_hz(5.5), lfo_vco=ten(0.8), tr_vco=ten(3.5), drift=ten(1.2),
           chorus=1, ch_speed=ch_hz(0.7), ch_depth=ten(6.5), sp_mix=0.22))

# Bells: sines struck and left to ring, a fifth-and-octave partial on II, the ring modulator for
# the metal; the hall is part of a bell, so here it is allowed more room.
patch("GLASS BELLS", "NIGHT CITY",
      I=dict(sine=ten(9.0), vcf_level=ten(2.5), square=1, pw=pw(50), hpf=hpf(500), lpf=lpf(3200), resl=q(1.5),
             il=il(0.0), al=al(2.0), fa=atk(0.001), fd=dec(0.35), a=atk(0.001), d=dec(5.0), s=ten(0.0), r=dec(5.0),
             level=ten(5.0), ilevel=ten(4.0)),
      II=dict(sine=ten(6.0), vcf_level=ten(0.0), a=atk(0.001), d=dec(2.5), s=ten(0.0), r=dec(2.5), level=ten(3.5),
              ilevel=ten(3.0)),
      M=M_(BIG, feet2=FEET["2.6"], ring=ten(2.0), ring_speed=ring_hz(310), drift=ten(0.3),
           sp_decay=sp_decay(7.0), sp_mix=0.3))

# The flute: a sine with a filtered square for the edge, a real breath of noise in the band, a gentle vibrato
# that is there from the start and deepens with pressure.
patch("NIGHT FLUTE", "NIGHT CITY",
      I=dict(square=1, pw=pw(50), noise=ten(2.6), hpf=hpf(350), resh=q(1.0), lpf=lpf(1500), resl=q(1.6),
             il=il(0.8), al=al(1.4), fa=atk(0.07), fd=dec(0.6), fr=dec(0.4), vcf_level=ten(4.5), sine=ten(7.5),
             a=atk(0.05), d=dec(1.0), s=ten(9.0), r=dec(0.3), level=ten(4.0), ibril=ten(2.0), ilevel=ten(4.0),
             abril=ten(4.0), alevel=ten(3.0)),
      II=dict(sine=ten(5.0), vcf_level=ten(0.0), a=atk(0.1), d=dec(1.0), s=ten(9.0), r=dec(0.35), level=ten(2.0),
              alevel=ten(3.0)),
      M=M_(HALL, feet2=FEET["4"], mix=0.3, lfo_speed=lfo_hz(5.0), lfo_vco=ten(0.7), tr_vco=ten(5.5), tr_speed=ten(1.5),
           drift=ten(0.6), sp_decay=sp_decay(4.0), sp_mix=0.17))

# The ominous low brass under the city - 16' under 8', slow, with enough of the band left open that it
# growls instead of booming.
patch("UNDERCITY", "NIGHT CITY",
      I=dict(saw=1, hpf=hpf(45), resh=q(0.9), lpf=lpf(620), resl=q(2.0), il=il(1.0), al=al(2.0), fa=atk(0.5),
             fd=dec(2.5), fr=dec(2.0), vcf_level=ten(9.0), a=atk(0.25), d=dec(2.0), s=ten(9.0), r=dec(1.8),
             level=ten(4.5), ibril=ten(2.0), abril=ten(5.5), alevel=ten(2.5)),
      II=dict(saw=1, square=1, pw=pw(60), hpf=hpf(40), lpf=lpf(420), resl=q(1.6), il=il(1.2), al=al(1.6),
              fa=atk(0.7), fd=dec(3.0), fr=dec(2.0), vcf_level=ten(8.0), a=atk(0.35), d=dec(2.0), s=ten(9.0),
              r=dec(2.0), level=ten(2.6), abril=ten(4.5), alevel=ten(2.5)),
      M=M_(BIG, feet1=FEET["8"], feet2=FEET["16"], detune=cents_bip2(-9), lfo_speed=lfo_hz(4.5), tr_vco=ten(3.0),
           drift=ten(1.2), chorus=1, ch_speed=ch_hz(0.25), ch_depth=ten(2.0), sp_decay=sp_decay(6.0), sp_mix=0.2))

# A craft rising over the towers: a long glide, the sub oscillator's random steps on the filters.
patch("HOVER GLIDE", "NIGHT CITY",
      I=dict(saw=1, hpf=hpf(200), resh=q(2.0), lpf=lpf(1000), resl=q(3.5), il=il(0.5), al=al(1.5), fa=atk(0.5),
             fd=dec(2.0), fr=dec(3.0), vcf_level=ten(8.0), a=atk(0.3), d=dec(2.0), s=ten(9.0), r=dec(3.5), level=ten(4.0)),
      II=dict(square=1, pw=pw(70), pwm=ten(5.0), pwm_speed=pwm_hz(3.0), hpf=hpf(150), lpf=lpf(800), resl=q(3.0),
              il=il(0.5), al=al(1.0), fa=atk(0.6), fd=dec(2.0), fr=dec(3.0), vcf_level=ten(7.0), a=atk(0.4), d=dec(2.0),
              s=ten(9.0), r=dec(3.5), level=ten(3.5)),
      M=M_(BIG, feet2=FEET["5"], lfo_wave=WAVE["random"], lfo_speed=lfo_hz(9.0), lfo_vcf=ten(4.5), porta=porta(0.9),
           drift=ten(2.5), sp_mix=0.45, vmode=1))

# Ion beams: a glittering high pad, tremolo and chorus moving it from side to side.
patch("ION BEAMS", "NIGHT CITY",
      I=dict(square=1, pw=pw(70), pwm=ten(4.0), pwm_speed=pwm_hz(2.0), hpf=hpf(700), resh=q(1.5), lpf=lpf(3500),
             resl=q(1.5), al=al(1.0), fa=atk(0.4), fd=dec(2.0), fr=dec(2.0), vcf_level=ten(7.0), sine=ten(3.0),
             a=atk(0.6), d=dec(2.0), s=ten(9.0), r=dec(3.0), level=ten(3.5)),
      II=dict(sine=ten(6.0), vcf_level=ten(0.0), a=atk(0.8), d=dec(2.0), s=ten(9.0), r=dec(3.0), level=ten(3.0)),
      M=M_(BIG, feet1=FEET["4"], feet2=FEET["2"], detune=cents_bip2(6), drift=ten(1.0), chorus=1, ch_speed=ch_hz(0.9),
           ch_depth=ten(6.0), trem=1, trem_speed=trem_hz(3.5), trem_depth=ten(3.0), sp_mix=0.48), lev=1.6)

# The tower: a slow brass climbing with the ribbon, the fifth on top (5 1/3').
patch("THE TOWER", "NIGHT CITY",
      I=dict(saw=1, hpf=hpf(60), resh=q(1.0), lpf=lpf(460), resl=q(1.5), il=il(1.6), al=al(2.2), fa=atk(0.45),
             fd=dec(1.4), fr=dec(1.4), vcf_level=ten(8.5), a=atk(0.3), d=dec(1.5), s=ten(8.5), r=dec(1.6), level=ten(4.0),
             ibril=ten(3.0), abril=ten(5.5), alevel=ten(3.0)),
      II=dict(saw=1, hpf=hpf(80), lpf=lpf(380), resl=q(1.2), il=il(1.6), al=al(1.6), fa=atk(0.6), fd=dec(1.6),
              fr=dec(1.6), vcf_level=ten(7.0), a=atk(0.4), d=dec(1.5), s=ten(8.0), r=dec(1.8), level=ten(2.6),
              abril=ten(5.0), alevel=ten(3.0)),
      M=M_(BIG, feet2=FEET["5"], detune=cents_bip2(4), lfo_speed=lfo_hz(5.4), tr_vco=ten(5.0), tr_pbend=ten(2.0),
           drift=ten(1.4), rib_range=3, sp_mix=0.42))

# ================================================================================ THE CLASSICS ===
patch("DUAL BRASS", "BRASS",
      I=dict(saw=1, hpf=hpf(60), resh=q(1.0), lpf=lpf(600), resl=q(1.5), il=il(1.2), al=al(2.8), fa=atk(0.12),
             fd=dec(0.8), fr=dec(0.6), vcf_level=ten(8.5), a=atk(0.05), d=dec(1.0), s=ten(8.5), r=dec(0.6), level=ten(4.0),
             ibril=ten(4.0), ilevel=ten(4.0), abril=ten(5.0), alevel=ten(2.0)),
      same=True, II=dict(lpf=lpf(520), fa=atk(0.16)),
      M=M_(HALL, detune=cents_bip2(6), lfo_speed=lfo_hz(5.5), tr_vco=ten(5.0), drift=ten(1.0), sp_mix=0.25))

# Victory brass: the brass that answers the piano - quick, round, its vibrato on pressure.
patch("VICTORY BRASS", "BRASS",
      I=dict(saw=1, hpf=hpf(90), resh=q(1.2), lpf=lpf(700), resl=q(1.8), il=il(0.8), al=al(2.6), fa=atk(0.06),
             fd=dec(0.6), fr=dec(0.5), vcf_level=ten(8.5), a=atk(0.02), d=dec(0.9), s=ten(8.0), r=dec(0.6), level=ten(3.5),
             ibril=ten(5.0), ilevel=ten(5.5), abril=ten(5.0), alevel=ten(2.5)),
      II=dict(square=1, pw=pw(60), saw=1, hpf=hpf(70), lpf=lpf(560), resl=q(1.4), il=il(1.0), al=al(2.0), fa=atk(0.09),
              fd=dec(0.8), fr=dec(0.6), vcf_level=ten(7.5), a=atk(0.03), d=dec(1.0), s=ten(8.0), r=dec(0.7), level=ten(3.0),
              ibril=ten(4.0), ilevel=ten(5.0), abril=ten(5.0), alevel=ten(2.5)),
      M=M_(BIG, detune=cents_bip2(-7), lfo_speed=lfo_hz(5.8), tr_vco=ten(5.5), drift=ten(1.0), sp_mix=0.36))

patch("SOFT HORNS", "BRASS",
      I=dict(saw=1, hpf=hpf(40), lpf=lpf(380), resl=q(0.9), il=il(1.0), al=al(1.4), fa=atk(0.25), fd=dec(1.0),
             fr=dec(0.9), vcf_level=ten(8.0), sine=ten(2.0), a=atk(0.18), d=dec(1.2), s=ten(9.0), r=dec(0.9),
             level=ten(4.0), ibril=ten(2.0), ilevel=ten(3.0), abril=ten(4.0), alevel=ten(2.0)),
      same=True, II=dict(lpf=lpf(330), feet2=0),
      M=M_(HALL, detune=cents_bip2(5), lfo_speed=lfo_hz(5.0), tr_vco=ten(4.0), drift=ten(1.0), sp_mix=0.3))

patch("TRUMPET", "BRASS",
      I=dict(saw=1, hpf=hpf(250), resh=q(1.5), lpf=lpf(900), resl=q(2.0), il=il(1.5), al=al(2.5), fa=atk(0.05),
             fd=dec(0.4), fr=dec(0.25), vcf_level=ten(9.0), a=atk(0.03), d=dec(0.6), s=ten(8.5), r=dec(0.2),
             level=ten(3.0), ibril=ten(5.0), ilevel=ten(5.0), abril=ten(6.0), alevel=ten(3.0)),
      II=dict(level=ten(0.0), vcf_level=ten(0.0)),
      M=M_(ROOM, mix=0.0, lfo_speed=lfo_hz(5.6), tr_vco=ten(6.0), tr_pbend=ten(2.0), vmode=1, porta=porta(0.03)), lev=2.0)

patch("DUAL STRINGS", "STRINGS & PADS",
      I=dict(saw=1, hpf=hpf(300), resh=q(0.8), lpf=lpf(2000), resl=q(0.9), al=al(0.4), fa=atk(0.4), fd=dec(1.5),
             fr=dec(1.4), vcf_level=ten(8.0), a=atk(0.35), d=dec(1.5), s=ten(9.0), r=dec(1.4), level=ten(4.0),
             abril=ten(2.0), alevel=ten(2.0)),
      same=True, II=dict(lpf=lpf(1700)),
      M=M_(HALL, detune=cents_bip2(14), lfo_speed=lfo_hz(5.8), lfo_vco=ten(1.5), tr_vco=ten(3.0), drift=ten(2.0),
           chorus=1, ch_speed=ch_hz(0.7), ch_depth=ten(6.5), sp_mix=0.32), lev=1.3)

patch("SWELL PAD", "STRINGS & PADS",
      I=dict(square=1, pw=pw(55), pwm=ten(5.0), pwm_speed=pwm_hz(0.5), hpf=hpf(80), lpf=lpf(330), resl=q(1.6),
             il=il(2.0), al=al(1.0), fa=atk(2.5, 5), fd=dec(4.0), fr=dec(4.0), vcf_level=ten(8.0), a=atk(1.8, 5),
             d=dec(3.0), s=ten(9.0), r=dec(4.0), level=ten(4.0), abril=ten(4.0)),
      II=dict(saw=1, hpf=hpf(60), lpf=lpf(280), resl=q(1.2), il=il(2.0), al=al(0.8), fa=atk(3.5, 5), fd=dec(4.0),
              fr=dec(4.5), vcf_level=ten(8.0), a=atk(2.5, 5), d=dec(3.0), s=ten(9.0), r=dec(4.5), level=ten(3.5)),
      M=M_(BIG, atk_max=ATK_MAX[5], detune=cents_bip2(10), lfo_speed=lfo_hz(4.5), lfo_vco=ten(0.8), drift=ten(2.0),
           chorus=1, ch_speed=ch_hz(0.4), ch_depth=ten(4.0), sp_mix=0.45), lev=1.5)

patch("CHOIR WASH", "STRINGS & PADS",
      I=dict(square=1, pw=pw(82), pwm=ten(3.0), pwm_speed=pwm_hz(4.5), noise=ten(1.5), hpf=hpf(450), resh=q(2.8),
             lpf=lpf(1100), resl=q(2.6), il=il(0.8), al=al(0.8), fa=atk(0.8), fd=dec(2.0), fr=dec(2.5), vcf_level=ten(8.0),
             a=atk(0.7), d=dec(2.0), s=ten(9.0), r=dec(2.5), level=ten(4.0)),
      II=dict(saw=1, hpf=hpf(700), resh=q(3.0), lpf=lpf(1500), resl=q(3.0), al=al(0.5), fa=atk(1.0), fd=dec(2.0),
              fr=dec(2.5), vcf_level=ten(7.0), a=atk(0.9), d=dec(2.0), s=ten(9.0), r=dec(2.8), level=ten(3.0)),
      M=M_(BIG, detune=cents_bip2(9), lfo_speed=lfo_hz(5.2), lfo_vco=ten(1.5), drift=ten(1.8), chorus=1,
           ch_speed=ch_hz(0.5), ch_depth=ten(7.0), sp_mix=0.5))

patch("CLARINET", "LEADS",
      I=dict(square=1, pw=pw(50), hpf=hpf(150), lpf=lpf(700), resl=q(1.4), il=il(1.2), al=al(1.2), fa=atk(0.07),
             fd=dec(0.4), fr=dec(0.3), vcf_level=ten(8.5), a=atk(0.05), d=dec(0.8), s=ten(9.0), r=dec(0.25),
             level=ten(3.5), ibril=ten(3.0), ilevel=ten(4.0), abril=ten(4.0), alevel=ten(3.0)),
      II=dict(level=ten(0.0), vcf_level=ten(0.0)),
      M=M_(ROOM, mix=0.0, lfo_speed=lfo_hz(5.0), tr_vco=ten(5.0), vmode=1, porta=porta(0.025)), lev=2.0)

patch("OBOE", "LEADS",
      I=dict(square=1, pw=pw(80), hpf=hpf(600), resh=q(2.2), lpf=lpf(1600), resl=q(2.2), il=il(1.0), al=al(1.2),
             fa=atk(0.06), fd=dec(0.4), fr=dec(0.3), vcf_level=ten(9.0), a=atk(0.05), d=dec(0.8), s=ten(9.0),
             r=dec(0.2), level=ten(3.5), ibril=ten(2.5), ilevel=ten(4.0), abril=ten(4.0), alevel=ten(3.0)),
      II=dict(level=ten(0.0), vcf_level=ten(0.0)),
      M=M_(ROOM, mix=0.0, lfo_speed=lfo_hz(5.4), tr_vco=ten(5.5), vmode=1, porta=porta(0.02)), lev=2.0)

patch("HARMONICA", "LEADS",
      I=dict(square=1, pw=pw(85), hpf=hpf(500), resh=q(3.0), lpf=lpf(1200), resl=q(3.0), il=il(1.5), al=al(1.0),
             fa=atk(0.1), fd=dec(0.4), fr=dec(0.3), vcf_level=ten(9.0), a=atk(0.04), d=dec(0.8), s=ten(9.0), r=dec(0.3),
             level=ten(2.0), ilevel=ten(4.0), abril=ten(7.0), alevel=ten(6.0)),
      II=dict(saw=1, hpf=hpf(300), lpf=lpf(700), resl=q(1.5), al=al(0.8), fa=atk(0.15), vcf_level=ten(6.0),
              a=atk(0.1), s=ten(9.0), r=dec(0.35), level=ten(1.5), abril=ten(4.0), alevel=ten(6.0)),
      M=M_(HALL, detune=cents_bip2(6), lfo_speed=lfo_hz(5.5), tr_vco=ten(7.0), tr_speed=ten(2.5), tr_pbend=ten(3.0),
           porta=porta(0.05), playback=1, sp_mix=0.26))

patch("UNISON LEAD", "LEADS",
      I=dict(saw=1, hpf=hpf(40), lpf=lpf(900), resl=q(2.4), il=il(0.6), al=al(2.0), fa=atk(0.02), fd=dec(0.6),
             fr=dec(0.4), vcf_level=ten(8.5), a=atk(0.005), d=dec(1.0), s=ten(9.0), r=dec(0.4), level=ten(3.0),
             ibril=ten(3.0), abril=ten(4.0)),
      same=True, II=dict(square=1, saw=0, pw=pw(60)),
      M=M_(HALL, vmode=2, voices=7, drift=ten(2.0), detune=cents_bip2(10), lfo_speed=lfo_hz(5.6), tr_vco=ten(5.0),
           porta=porta(0.04), sp_mix=0.24, preset_vol=0.35))

patch("E.PIANO", "KEYS",
      I=dict(sine=ten(8.0), vcf_level=ten(3.0), square=1, pw=pw(50), hpf=hpf(200), lpf=lpf(1600), resl=q(1.2),
             al=al(1.6), fa=atk(0.001), fd=dec(0.3), fr=dec(0.3), a=atk(0.002), d=dec(3.0), s=ten(0.0), r=dec(0.5),
             level=ten(3.0), ibril=ten(4.0), ilevel=ten(6.0)),
      II=dict(sine=ten(5.0), vcf_level=ten(0.0), a=atk(0.002), d=dec(1.2), s=ten(0.0), r=dec(0.4), level=ten(2.5), ilevel=ten(5.0)),
      M=M_(ROOM, feet2=FEET["4"], mix=0.3, chorus=1, ch_speed=ch_hz(0.8), ch_depth=ten(4.0), trem=1, trem_speed=trem_hz(4.5),
           trem_depth=ten(2.5)), lev=1.3)

patch("CLAV", "KEYS",
      I=dict(square=1, pw=pw(85), hpf=hpf(400), resh=q(2.0), lpf=lpf(1200), resl=q(2.5), al=al(3.0), fa=atk(0.001),
             fd=dec(0.25), fr=dec(0.1), vcf_level=ten(9.0), a=atk(0.001), d=dec(0.9), s=ten(0.0), r=dec(0.08),
             level=ten(3.5), ibril=ten(5.0), ilevel=ten(5.0)),
      II=dict(saw=1, hpf=hpf(300), lpf=lpf(900), al=al(2.5), fa=atk(0.001), fd=dec(0.2), vcf_level=ten(7.0), a=atk(0.001),
              d=dec(0.7), s=ten(0.0), r=dec(0.08), level=ten(2.5), ibril=ten(4.0), ilevel=ten(4.0)),
      M=M_(ROOM, feet2=FEET["4"], sp_mix=0.12), lev=1.8)

patch("HARPSICHORD", "KEYS",
      I=dict(saw=1, hpf=hpf(500), resh=q(1.5), lpf=lpf(3000), resl=q(1.5), al=al(2.0), fa=atk(0.001), fd=dec(0.3),
             fr=dec(0.2), vcf_level=ten(8.5), a=atk(0.001), d=dec(1.8), s=ten(0.0), r=dec(0.3), level=ten(3.0), ilevel=ten(3.0)),
      II=dict(square=1, pw=pw(75), hpf=hpf(800), lpf=lpf(4000), al=al(1.5), fa=atk(0.001), fd=dec(0.25),
              vcf_level=ten(7.0), a=atk(0.001), d=dec(1.4), s=ten(0.0), r=dec(0.25), level=ten(2.5), ilevel=ten(3.0)),
      M=M_(ROOM, feet2=FEET["4"], detune=cents_bip2(4)), lev=1.8)

patch("ORGAN", "KEYS",
      I=dict(sine=ten(7.0), vcf_level=ten(3.0), square=1, pw=pw(50), hpf=hpf(100), lpf=lpf(2000), a=atk(0.005),
             d=dec(1.0), s=ten(10.0), r=dec(0.08), level=ten(3.5)),
      II=dict(sine=ten(6.0), vcf_level=ten(2.0), saw=1, hpf=hpf(300), lpf=lpf(2500), a=atk(0.005), d=dec(1.0),
              s=ten(10.0), r=dec(0.08), level=ten(3.0)),
      M=M_(HALL, feet2=FEET["4"], chorus=1, ch_speed=ch_hz(5.5), ch_depth=ten(3.0), sp_mix=0.2))

patch("DUAL BASS", "BASS",
      I=dict(saw=1, hpf=hpf(20), lpf=lpf(180), resl=q(2.4), il=il(0.4), al=al(2.6), fa=atk(0.002), fd=dec(0.35),
             fr=dec(0.15), vcf_level=ten(9.0), sine=ten(4.0), a=atk(0.002), d=dec(1.0), s=ten(8.0), r=dec(0.15),
             level=ten(4.5), ibril=ten(4.0), ilevel=ten(3.0)),
      II=dict(square=1, pw=pw(60), hpf=hpf(20), lpf=lpf(140), resl=q(1.5), al=al(2.0), fa=atk(0.002), fd=dec(0.3),
              fr=dec(0.15), vcf_level=ten(8.0), a=atk(0.002), d=dec(1.0), s=ten(8.0), r=dec(0.15), level=ten(3.5), ibril=ten(3.0)),
      M=M_(DRY, feet1=FEET["16"], feet2=FEET["16"], detune=cents_bip2(5), vmode=1, porta=porta(0.03), preset_vol=0.4))

patch("BLUSH BASS", "BASS",
      I=dict(square=1, pw=pw(70), pwm=ten(2.0), pwm_speed=pwm_hz(0.7), hpf=hpf(25), lpf=lpf(220), resl=q(3.5),
             il=il(0.8), al=al(2.2), fa=atk(0.004), fd=dec(0.5), fr=dec(0.3), vcf_level=ten(9.0), a=atk(0.003),
             d=dec(1.0), s=ten(7.0), r=dec(0.3), level=ten(4.0), ibril=ten(4.5), ilevel=ten(3.0)),
      II=dict(sine=ten(6.0), vcf_level=ten(0.0), a=atk(0.003), d=dec(1.0), s=ten(8.0), r=dec(0.3), level=ten(3.0)),
      M=M_(ROOM, feet1=FEET["16"], feet2=FEET["16"], sp_mix=0.15, preset_vol=0.4))

patch("TIMPANI", "FX",
      I=dict(sine=ten(8.0), vcf_level=ten(4.0), noise=ten(3.0), hpf=hpf(40), lpf=lpf(300), resl=q(2.0), al=al(2.0),
             fa=atk(0.001), fd=dec(0.25), a=atk(0.001), d=dec(1.8), s=ten(0.0), r=dec(1.5), level=ten(5.0), ilevel=ten(5.0)),
      II=dict(sine=ten(5.0), vcf_level=ten(0.0), a=atk(0.001), d=dec(1.2), s=ten(0.0), r=dec(1.0), level=ten(4.0), ilevel=ten(4.0)),
      M=M_(BIG, feet1=FEET["16"], feet2=FEET["8"], tr_pbend=ten(5.0), sp_mix=0.4))

patch("RAIN ON NEON", "FX",
      I=dict(noise=ten(6.0), hpf=hpf(1200), resh=q(3.0), lpf=lpf(3000), resl=q(3.5), al=al(1.5), fa=atk(0.001),
             fd=dec(0.12), vcf_level=ten(8.0), a=atk(0.001), d=dec(0.15), s=ten(0.0), r=dec(0.15), level=ten(3.0)),
      II=dict(sine=ten(5.0), vcf_level=ten(0.0), a=atk(0.001), d=dec(0.8), s=ten(0.0), r=dec(0.8), level=ten(2.5)),
      M=M_(BIG, feet2=FEET["2"], ring=ten(5.0), ring_speed=ring_hz(900), ring_atk=0.0, ring_dec=ring_t(2.0),
           lfo_wave=WAVE["random"], lfo_speed=lfo_hz(14.0), lfo_vcf=ten(3.8), sp_mix=0.55), lev=2.2)

patch("EYE TEST", "FX",
      I=dict(sine=ten(6.0), vcf_level=ten(5.0), square=1, pw=pw(60), hpf=hpf(800), resh=q(2.0), lpf=lpf(2000),
             resl=q(2.5), a=atk(0.01), d=dec(0.5), s=ten(6.0), r=dec(1.0), level=ten(3.5)),
      II=dict(level=ten(0.0), vcf_level=ten(0.0)),
      M=M_(HALL, mix=0.0, feet1=FEET["2"], lfo_wave=WAVE["square"], lfo_speed=lfo_hz(6.0), lfo_vco=ten(7.0),
           lfo_depth=1, sp_mix=0.35))


# ================================================================================================ out ===
def c_float(x):
    t = ("%.4f" % x).rstrip("0")
    return (t + "0f") if t.endswith(".") else t + "f"

import json, os
LEVELS = {}
_lv = os.path.join(os.path.dirname(os.path.abspath(__file__)), "levels.json")
if os.path.exists(_lv) and not os.environ.get("DD_NOLEVELS"):
    LEVELS = json.load(open(_lv))

def emit():
    out = []
    w = out.append
    w("/* SPDX-License-Identifier: MPL-2.0\n * Copyright (C) 2026 swtdr34mz (DR34MLESS) */")
    w("/* The factory patches. Made by tools/make_presets.py - edit that, then:  python3 tools/make_presets.py > dsp/presets.c */")
    w('#include "presets.h"')
    w("")
    w("typedef struct { int p; float v; } set_t;")
    w("")
    for i, (name, cat, I, II, M) in enumerate(PATCHES):
        w("static const set_t P%d[] = {" % i)
        for l, d in ((0, I), (1, II)):
            for k, v in d.items():
                if k not in LAYER_KEYS:
                    if k in MASTER_KEYS: M.setdefault(k, v); continue
                    sys.exit("unknown layer setting %s in %s" % (k, name))
                w("    { LP(%d, %s), %s }," % (l, LAYER_KEYS[k], c_float(float(v))))
        if name in LEVELS:    # (tools/calibrate.sh: every patch about as loud as the others)
            M["preset_vol"] = max(0.0, min(1.0, 0.5 + LEVELS[name] / 12.0))
        for k, v in M.items():
            if k not in MASTER_KEYS: sys.exit("unknown setting %s in %s" % (k, name))
            w("    { %s, %s }," % (MASTER_KEYS[k], c_float(float(v))))
        w("    { -1, 0 }")
        w("};")
    w("")
    w("const dd_preset_t DD_PRESETS[] = {")
    for i, (name, cat, *_r) in enumerate(PATCHES):
        w('    { "%s", "%s" },' % (name, cat))
    w("};")
    w("static const set_t *const SETS[] = { %s };" % ", ".join("P%d" % i for i in range(len(PATCHES))))
    w("const int DD_NPRESETS = %d;" % len(PATCHES))
    w("const int DD_PRESET_INIT = %d;" % [x[0] for x in PATCHES].index("INIT"))
    w("")
    w("void dd_preset_values(int i, float *v)")
    w("{")
    w("    for (int p = 0; p < DD_NPARAM; p++) v[p] = dd_param_info(p)->def;")
    w("    if (i < 0 || i >= DD_NPRESETS) return;")
    w("    for (const set_t *s = SETS[i]; s->p >= 0; s++) v[s->p] = s->v;")
    w("}")
    return "\n".join(out) + "\n", len(PATCHES)

if __name__ == "__main__":
    text, n = emit()
    sys.stdout.write(text)
