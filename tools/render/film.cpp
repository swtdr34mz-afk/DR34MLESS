/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* A shot for a video: the editor filmed while parameters move (eased in and out), one JPEG a frame.
 *   dd_film <outdir> <patch> <view: panel|studio> <layer 0..2> <scale> <frames> [param:from:to ...]
 * (the same parameters, the same curve as the demo's music moves them: what one sees is what one hears) */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    if (argc < 7) { std::cerr << "dd_film outdir patch view layer scale frames [p:from:to ...]\n"; return 1; }
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    dir.createDirectory();
    int preset = juce::String(argv[2]).getIntValue();
    juce::String view = argv[3];
    float scale = juce::String(argv[5]).getFloatValue();
    int frames = juce::String(argv[6]).getIntValue();
    struct Move { int p; float a, b; };
    std::vector<Move> moves;
    for (int i = 7; i < argc; i++) {
        auto t = juce::StringArray::fromTokens(argv[i], ":", "");
        if (t.size() == 3) moves.push_back({ t[0].getIntValue(), t[1].getFloatValue(), t[2].getFloatValue() });
    }
    DdProcessor proc;
    proc.setCurrentProgram(preset);
    proc.setValue(P_EDIT_LAYER, juce::String(argv[4]).getFloatValue());
    proc.uiView.store(view == "studio" ? 1 : 0);
    DdEditor ed(proc);
    auto &shell = ed.getShell();
    shell.setTransform({});
    shell.setView(view == "studio" ? 1 : 0);
    if (view != "studio") shell.panel.renderFaceNow(juce::jlimit(1.0f, 3.0f, std::ceil(scale * 2.0f) / 2.0f));
    /* (a first picture, thrown away: every control settles on the patch's values before the shot starts) */
    for (auto &m : moves) proc.setValue(m.p, m.a);
    for (int k = 0; k < 2; k++) { shell.panel.tick(); shell.studio.tick(); (void)shell.createComponentSnapshot(shell.getLocalBounds(), true, 0.25f); }
    juce::JPEGImageFormat jpg; jpg.setQuality(0.92f);
    for (int f = 0; f < frames; f++) {
        float x = frames > 1 ? (float)f / (float)(frames - 1) : 0.0f, e = x * x * (3 - 2 * x);
        for (auto &m : moves) proc.setValue(m.p, m.a + (m.b - m.a) * e);
        shell.panel.tick(); shell.studio.tick();
        auto img = shell.createComponentSnapshot(shell.getLocalBounds(), true, scale);
        auto file = dir.getChildFile(juce::String::formatted("%04d.jpg", f));
        file.deleteFile();
        juce::FileOutputStream os(file);
        jpg.writeImageToStream(img, os);
    }
    std::cout << "wrote " << frames << " frames to " << argv[1] << "\n";
    return 0;
}
