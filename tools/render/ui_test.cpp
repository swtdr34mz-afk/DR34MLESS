/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The window kept: an editor resized, closed and opened again opens at that size and in that view; both go with the
 * project. STUDIO's I + II: a layer control moves both layers, each keeping its distance.     dd_ui_test          */
#include "../../src/PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = dd_ui::Shell::W, H = dd_ui::Shell::H;
    juce::MemoryBlock state;
    {
        DdProcessor proc;
        { DdEditor ed(proc); ed.setSize(W, H); }
        { DdEditor ed(proc); check(ed.getWidth() == W, "opened again: the size it was left at (100 %)"); }
        { DdEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); ed.getShell().setView(1); }
        proc.getStateInformation(state);
    }
    {
        DdProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        DdEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "a project loaded: its size (60 %)");
        check(ed.getShell().view() == 1, "a project loaded: its view (STUDIO)");
    }
    {
        DdProcessor proc;
        DdEditor ed(proc);
        auto &sh = ed.getShell();
        proc.setValue(P_EDIT_LAYER, EL_BOTH);
        proc.setValue(LP(0, LP_LPF), 0.4f); proc.setValue(LP(1, LP_LPF), 0.3f);
        dd_ui::SKnob k(sh, [&sh] { return sh.lp(LP_LPF); }, "LPF", juce::Colours::white, 60);
        k.linked = true;
        k.setValue(0.5f);
        check(std::abs(proc.value(LP(0, LP_LPF)) - 0.5f) < 0.01f && std::abs(proc.value(LP(1, LP_LPF)) - 0.4f) < 0.01f, "I + II: both layers moved, their distance kept");
        proc.setValue(P_EDIT_LAYER, EL_II);
        k.setValue(0.2f);
        check(std::abs(proc.value(LP(1, LP_LPF)) - 0.2f) < 0.01f && std::abs(proc.value(LP(0, LP_LPF)) - 0.5f) < 0.01f, "LAYER II: only layer II");
        int before = proc.getCurrentProgram();
        sh.stepPatch(1);
        check(proc.getCurrentProgram() == before + 1, "the next patch");
        proc.setValue(P_TOUCH, TM_SWELL);
        sh.stepPatch(1);
        check((int)proc.value(P_TOUCH) == TM_SWELL, "a new patch keeps PRESSURE FROM");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
