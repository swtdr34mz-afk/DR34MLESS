/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* Every factory patch as a host plays it: chosen through the processor (its parameters, as the host keeps them),
 * a phrase, a held chord, pressure, played in blocks. Checked: what the host's parameters hold is the patch; no
 * bursts (a 10 ms window far over the patch's own level), no stuck notes, no NaN.          dd_play_test [patch] */
#include "../../src/PluginProcessor.h"
#include "../../dsp/presets.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <vector>

static int fails = 0;

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    int only = argc > 1 ? std::atoi(argv[1]) : -1;
    const int SR = 48000, B = 512;
    for (int p = 0; p < DD_NPRESETS; p++) {
        if (only >= 0 && p != only) continue;
        DdProcessor proc;
        proc.prepareToPlay(SR, B);
        proc.loadPatch(p);
        float pv[DD_NPARAM]; dd_preset_values(p, pv);
        int off = 0;
        for (int i = 0; i < DD_NPARAM; i++) {
            if (i == P_TUNE || i == P_VOLUME || i == P_EDIT_LAYER || i == P_TOUCH || i == P_RIBBON) continue;
            if (std::abs(proc.value(i) - pv[i]) > 1e-3f * std::max(1.0f, dd_param_max(i))) {
                std::printf("  %s: %s is %g, the patch says %g\n", DD_PRESETS[p].name, dd_param_info(i)->name, proc.value(i), pv[i]);
                off++;
            }
        }
        juce::AudioBuffer<float> buf(2, B);
        std::vector<float> out;
        std::vector<int> attacks;                       /* (where keys went down: a plucked attack is no burst) */
        const int seq[] = { 45, 52, 57, 60, 64, 62, 69, 60 };
        auto block = [&](juce::MidiBuffer &m) { buf.clear(); proc.processBlock(buf, m); for (int i = 0; i < B; i++) out.push_back(buf.getSample(0, i)); };
        for (int k = 0; k < 8; k++) {
            juce::MidiBuffer m; m.addEvent(juce::MidiMessage::noteOn(1, seq[k], (juce::uint8)(60 + 8 * k)), 17);
            if (k) m.addEvent(juce::MidiMessage::noteOff(1, seq[k - 1]), 33);     /* (legato: the next before the last let go) */
            attacks.push_back((int)out.size());
            block(m);
            for (int b = 0; b < SR / 2 / B; b++) { juce::MidiBuffer e; if (b % 8 == 0) e.addEvent(juce::MidiMessage::channelPressureChange(1, (b * 5) % 128), 0); block(e); }
        }
        { juce::MidiBuffer m; m.addEvent(juce::MidiMessage::noteOff(1, seq[7]), 0); block(m); }
        juce::MidiBuffer m; for (int n : { 48, 55, 60, 64 }) m.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8)100), 0);
        attacks.push_back((int)out.size());
        block(m);
        for (int b = 0; b < SR * 2 / B; b++) { juce::MidiBuffer e; block(e); }
        juce::MidiBuffer o; for (int n : { 48, 55, 60, 64 }) o.addEvent(juce::MidiMessage::noteOff(1, n), 0);
        block(o);
        for (int b = 0; b < SR * 12 / B; b++) { juce::MidiBuffer e; block(e); }
        /* look: 10 ms windows against the median of the sounding ones */
        const int W = SR / 100; int nw = (int)out.size() / W, bad = 0;
        std::vector<float> pk((size_t)nw), s;
        for (int w = 0; w < nw; w++) { float a = 0; for (int i = w * W; i < (w + 1) * W; i++) { float x = out[(size_t)i]; if (!std::isfinite(x)) bad++; a = std::max(a, std::abs(x)); } pk[(size_t)w] = a; if (a > 1e-3f) s.push_back(a); }
        std::sort(s.begin(), s.end());
        float med = s.empty() ? 0 : s[s.size() / 2], top = s.empty() ? 0 : s.back();
        /* a burst: a window far over its neighbourhood (half a second either side) */
        int bursts = 0;
        for (int w = 0; w < nw; w++) {
            std::vector<float> nb;
            for (int k = std::max(0, w - 50); k < std::min(nw, w + 51); k++) if (k != w) nb.push_back(pk[(size_t)k]);
            std::nth_element(nb.begin(), nb.begin() + (long)nb.size() / 2, nb.end());
            bool attack = false;
            for (int a : attacks) if ((w + 1) * W > a && w * W < a + SR * 3 / 20) attack = true;     /* (the first 150 ms: a pluck's own shape) */
            if (!attack && pk[(size_t)w] > 3.0f * nb[nb.size() / 2] + 0.02f) { bursts++; if (bursts <= 3) std::printf("    burst at %.2f s: %.3f (around it %.3f)\n", (double)w / 100.0, pk[(size_t)w], nb[nb.size() / 2]); }
        }
        float tail = 0; for (int i = (int)out.size() - SR; i < (int)out.size(); i++) tail = std::max(tail, std::abs(out[(size_t)i]));
        bool ok = !off && !bad && bursts == 0 && tail < 0.01f && top < 1.0f;
        if (!ok) fails++;
        std::printf("%s %2d %-16s median %.3f peak %.3f bursts %d tail %.4f nan %d params off %d\n", ok ? " ok " : "FAIL", p, DD_PRESETS[p].name, med, top, bursts, tail, bad, off);
        proc.releaseResources();
    }
    /* browsing the patches while a loop plays on (the DAW's way): every patch chosen with keys held, forwards
       and back; at the end, all let go: nothing may go on sounding */
    if (only < 0) {
        DdProcessor proc;
        proc.prepareToPlay(SR, B);
        juce::AudioBuffer<float> buf(2, B);
        std::vector<float> out;
        auto block = [&](juce::MidiBuffer &m) { buf.clear(); proc.processBlock(buf, m); for (int i = 0; i < B; i++) out.push_back(buf.getSample(0, i)); };
        const int loop[] = { 57, 60, 64, 69 };
        int step = 0;
        for (int pass = 0; pass < 2; pass++)
            for (int k = 0; k < DD_NPRESETS; k++) {
                int p = pass ? DD_NPRESETS - 1 - k : k;
                for (int b = 0; b < 24; b++) {
                    juce::MidiBuffer m;
                    /* two keys at a time, as a chord is played */
                    if (b % 6 == 0) { m.addEvent(juce::MidiMessage::noteOn(1, loop[step % 4], (juce::uint8)90), 3); m.addEvent(juce::MidiMessage::noteOn(1, loop[step % 4] - 12, (juce::uint8)80), 3); }
                    if (b % 6 == 4) { m.addEvent(juce::MidiMessage::noteOff(1, loop[step % 4]), 5); m.addEvent(juce::MidiMessage::noteOff(1, loop[step % 4] - 12), 5); step++; }
                    if (b == 8) proc.loadPatch(p);              /* (a key is down right now) */
                    block(m);
                }
            }
        /* the last: from a poly patch to a mono one (CLARINET) with a chord down, and there it stays */
        proc.loadPatch(DD_PRESET_INIT + 1);
        { juce::MidiBuffer m; for (int n : loop) m.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8)90), 0); block(m); }
        for (int b = 0; b < 20; b++) { juce::MidiBuffer e; block(e); }
        proc.loadPatch(DD_PRESET_INIT + 21);
        for (int b = 0; b < 20; b++) { juce::MidiBuffer e; block(e); }
        { juce::MidiBuffer m; for (int n : loop) { m.addEvent(juce::MidiMessage::noteOff(1, n), 0); m.addEvent(juce::MidiMessage::noteOff(1, n - 12), 0); } block(m); }
        for (int b = 0; b < SR * 14 / B; b++) { juce::MidiBuffer e; block(e); }
        float tail = 0; for (int i = (int)out.size() - SR; i < (int)out.size(); i++) tail = std::max(tail, std::abs(out[(size_t)i]));
        bool ok = tail < 0.01f;
        if (!ok) fails++;
        std::printf("%s browsing the patches while playing: after the last key, %.4f still sounding\n", ok ? " ok " : "FAIL", tail);
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
