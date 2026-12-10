// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 swtdr34mz (DR34MLESS)
//
// DR34MLESS for the MPC: the same engine as the VST3 (dsp/), hosted by the MPC Plugin SDK's framework (mpc_plugin.h).
// mpc/build.py copies the engine beside this file (its C as C++) and generates params_data.cpp before the SDK builds it.
//
// Parameters (their ids never change; new ones only at the end):
//   0        VOLUME (the engine's P_VOLUME; the host nudges parameter 0 on every prepare: harmless, it glides)
//   1..      every other parameter of the engine, in the engine's order (dsp/dd.h), ids "p<engine index>"
//   then     INIT (a press: both layers and the master section back to the INIT patch; volume and tune stay)
//
// MIDI in: notes and velocity, pitch bend, channel and poly pressure, CC 1 mod wheel, CC 64 sustain, CC 74 brightness,
// CC 120 all sound off, CC 121 reset controllers, CC 123 all notes off. Tempo and position: the MPC's (LFO SYNC).

#include "mpc_plugin.h"

extern "C" {
#include "dd.h"
#include "presets.h"
}

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace {

inline int mpcIndex(int p) { return p == P_VOLUME ? 0 : p < P_VOLUME ? p + 1 : p; }
inline int engineIndex(int i) { return i == 0 ? P_VOLUME : i <= P_VOLUME ? i - 1 : i; }
constexpr int kInit = DD_NPARAM, kNumParams = DD_NPARAM + 1;

/* the MPC's names: 12 characters at most, each its own */
const char *const LAYER_SHORT[LP_COUNT] = {
    "PWM Speed", "PWM", "PW", "Square", "Saw", "Noise", "HPF", "Res H", "LPF", "Res L", "IL", "AL",
    "VCF Atk", "VCF Dec", "VCF Rel", "VCF Level", "Sine", "Attack", "Decay", "Sustain", "Release", "Level",
    "Init Bril", "Init Lvl", "Aft Bril", "Aft Lvl" };
const char *const MASTER_SHORT[DD_NPARAM - P_MASTER] = {
    "Coarse", "Fine", "Detune II", "Feet I", "Feet II",
    "Function", "Sub Speed", "Sub VCO", "Sub VCF", "Sub VCA",
    "Mix I/II", "Brilliance", "Resonance",
    "TR P.Bend", "TR Speed", "TR VCO", "TR VCF",
    "KB Bril Lo", "KB Bril Hi", "KB Lvl Lo", "KB Lvl Hi",
    "Porta", "Porta Mode", "Sustain Pdl", "Playback",
    "Voice Mode", "Voices", "Drift", "HPF Mod", "LFO Depth", "LFO Mode", "PWM Mode", "Attack Max", "Dec/Rel Max",
    "Bend Range", "Mod Wheel", "Mod Pol", "Preset Vol", "KB Width",
    "Ring", "Ring Speed", "Ring Attack", "Ring Decay", "Chorus", "Chorus Spd", "Chorus Dpt", "Tremolo", "Trem Speed",
    "Trem Depth",
    "Space", "Space Pre", "Space Size", "Space Decay", "Space Damp", "Space Mix",
    "Swell Time", "Swell Depth", "Ribbon", "Ribbon Rng",
    "Pressure", "Master Tune", "Volume", "Edit Layer",
    "Low Split", "Split Point", "VCM", "LFO Sync" };

std::string shortName(int p)
{
    if (p < P_MASTER) return std::string(p / LP_COUNT ? "II " : "I ") + LAYER_SHORT[p % LP_COUNT];
    return MASTER_SHORT[p - P_MASTER];
}

/* a value's text in 12 characters ("PWM SPEED I+II" -> "PWM SPD I+II") */
std::string fit(std::string s)
{
    if (s.size() <= 12) return s;
    auto at = s.find("SPEED");
    if (at != std::string::npos) s.replace(at, 5, "SPD");
    if (s.size() > 12) s.resize(12);
    return s;
}

class Dr34mlessMpc : public mpc::Plugin
{
public:
    Dr34mlessMpc() : mpc::Plugin(makeInfo())
    {
        for (int i = 0; i < DD_NPARAM; i++) {
            int p = engineIndex(i);
            const dd_param_t *d = dd_param_info(p);
            std::string id = p == P_VOLUME ? std::string("vol") : "p" + std::to_string(p), name = shortName(p);
            float def = d->def;
            if (d->kind == PK_CHOICE) {
                std::vector<std::string> ch;
                for (int k = 0; k < d->count; k++) ch.push_back(fit(d->choice[k]));
                addParam(mpc::choiceParam(id.c_str(), name.c_str(), ch, (int)def));
            } else if (d->kind == PK_SWITCH) {
                addParam(mpc::boolParam(id.c_str(), name.c_str(), def > 0.5f));
            } else {
                addParam(mpc::floatParam(id.c_str(), name.c_str(), 0.0f, 1.0f, def, "", 2));
            }
        }
        addParam(mpc::boolParam("init", "Init", false));

        /* the factory patches as the MPC's programs (the instrument's own settings as they start) */
        for (int k = 0; k < DD_NPRESETS + DD_NLEGACY; k++) {   /* the factory, then the old bank (the MPC keeps no folder) */
            float v[DD_NPARAM];
            if (k < DD_NPRESETS) dd_preset_values(k, v); else dd_legacy_values(k - DD_NPRESETS, v);
            std::vector<float> pv((size_t)kNumParams, 0.0f);
            for (int p = 0; p < DD_NPARAM; p++) pv[(size_t)mpcIndex(p)] = keptOnProgram(p) ? dd_param_info(p)->def : v[p];
            addProgram(k < DD_NPRESETS ? DD_PRESETS[k].name : DD_LEGACY[k - DD_NPRESETS].name, pv);
        }
        engine = dd_new(44100.0f);       /* (the MPC's rate; made here, on the UI thread, never in process) */
        rate = 44100.0;
        for (int p = 0; p < DD_NPARAM; p++) sent[p] = -1.0f;
        setProgram(0);                   /* a new instance: the INIT PATCH */
    }
    ~Dr34mlessMpc() override { dd_free(engine); }

    void parameterChanged(int index, float plain) override
    {
        if (plain < 0.5f || busy || index != kInit) return;
        busy = true;                     /* INIT: the patch's parameters as the INIT program's */
        float v[DD_NPARAM];
        dd_preset_values(DD_PRESET_INIT, v);
        for (int p = 0; p < DD_NPARAM; p++)
            if (!keptOnProgram(p)) setAndTell(mpcIndex(p), v[p]);
        busy = false;
    }

    void prepare(double sampleRate, int) override
    {
        if (sampleRate != rate) {
            dd_set_rate(engine, (float)sampleRate);
            rate = sampleRate;
        }
        for (int p = 0; p < DD_NPARAM; p++) sent[p] = -1.0f;
    }

    void reset() override
    {
        dd_all_off(engine);
        nq = 0;                          /* (the queued MIDI dropped, the grid's stretch sounds out) */
        for (int p = 0; p < DD_NPARAM; p++) sent[p] = -1.0f;
    }

    void process(mpc::ProcessContext &ctx) override
    {
        const int n = ctx.numFrames;
        float *L = ctx.outputs[0], *R = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        for (int p = 0; p < DD_NPARAM; p++) {
            float v = get(mpcIndex(p));
            if (v != sent[p]) { dd_param(engine, p, v); sent[p] = v; }
        }
        if (getBool(kInit)) { busy = true; set(kInit, 0.0f); busy = false; notifyHostParameterChanged(kInit); }
        const auto &t = ctx.transport;
        dd_host(engine, t.valid && t.playing && t.ppqValid ? 1 : 0, t.valid && t.ppqValid ? t.ppqPos : 0.0,
                t.valid && t.tempoValid ? t.bpm : 120.0);
        /* the engine on a fixed grid of GRID frames, one grid behind (the MIDI of a stretch known before it is
         * rendered): the same sound at any block size the MPC uses, each event at the start of its stretch */
        for (int i = 0; i < ctx.numMidiEvents && nq < QMAX; i++) {
            const mpc::MidiEvent &e = ctx.midi[i];
            q[nq] = e;
            qt[nq++] = clock + (uint64_t)mpc::clamp(e.sampleOffset, 0, n);
        }
        for (int i = 0; i < n; i++) {
            if (pos == GRID) {
                const uint64_t end = clock + (uint64_t)i;          /* (the stretch just ended: [end - GRID, end)) */
                int k = 0;
                for (int j = 0; j < nq; j++) {
                    if (qt[j] < end) midi(q[j]);
                    else { q[k] = q[j]; qt[k++] = qt[j]; }
                }
                nq = k;
                dd_render(engine, bufL, bufR, GRID);
                pos = 0;
            }
            L[i] = bufL[pos];
            if (R != L) R[i] = bufR[pos];
            else L[i] = 0.5f * (bufL[pos] + bufR[pos]);
            pos++;
        }
        clock += (uint64_t)n;
    }

    bool formatValue(int index, float plain, std::string &out) override
    {
        if (index >= DD_NPARAM) return false;
        char t[48];
        dd_value_text(engineIndex(index), plain, t, (int)sizeof t);
        out = fit(t);
        return true;
    }

private:
    /* the instrument's own (not the patch's): a program leaves them as they are */
    static bool keptOnProgram(int p) { return p == P_VOLUME || p == P_TUNE || p == P_TOUCH || p == P_EDIT_LAYER; }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "DR34MLESS";
        i.vendor = "swtdr34mz";
        i.uniqueId = MPC_FOURCC('D', 'r', '3', 'm');
        i.version = 1000;
        i.isInstrument = true;
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 44100 * 12;   /* (SPACE's tail, about) */
        i.latencySamples = 32;        /* (the grid: see process) */
        return i;
    }

    void setAndTell(int i, float plain) { set(i, plain); notifyHostParameterChanged(i); }

    void midi(const mpc::MidiEvent &e)
    {
        const uint8_t st = e.status();
        const int ch = e.channel();
        if (e.isNoteOn()) dd_note_on(engine, e.note(), (float)e.velocity() / 127.0f, ch);
        else if (e.isNoteOff()) dd_note_off(engine, e.note(), ch);
        else if (e.isPitchBend()) dd_bend(engine, ch, (float)e.pitchBend() / 8192.0f);
        else if ((st & 0xF0) == 0xA0) dd_poly_pressure(engine, e.data[1], (float)e.data[2] / 127.0f);
        else if (e.isAftertouch()) dd_channel_pressure(engine, ch, (float)e.data[1] / 127.0f);
        else if (e.isController()) {
            int cc = e.controller(), v = e.controllerValue();
            if (cc == 1) dd_modwheel(engine, (float)v / 127.0f);
            else if (cc == 64) dd_sustain(engine, v >= 64);
            else if (cc == 74) dd_slide(engine, ch, (float)v / 127.0f);
            else if (cc == 120 || cc == 123) dd_all_off(engine);
            else if (cc == 121) { dd_bend(engine, ch, 0); dd_modwheel(engine, 0); dd_sustain(engine, 0); dd_channel_pressure(engine, ch, 0); dd_brightness(engine, 0.5f); }
        }
    }

    dd_t *engine = nullptr;
    double rate = 0.0;
    float sent[DD_NPARAM];
    bool busy = false;
    static constexpr int GRID = 32, QMAX = 1024;
    float bufL[GRID] = {}, bufR[GRID] = {};
    int pos = GRID, nq = 0;
    uint64_t clock = 0, qt[QMAX] = {};
    mpc::MidiEvent q[QMAX];
};

static_assert(sizeof MASTER_SHORT / sizeof MASTER_SHORT[0] == DD_NPARAM - P_MASTER, "a name for every master parameter");

} // namespace

MPC_PLUGIN_ENTRY(Dr34mlessMpc)
