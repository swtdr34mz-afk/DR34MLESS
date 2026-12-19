/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* The two views as pictures (for the README, the website, checking the look without a DAW):
 *   dd_render out.png [patch] [scale] [view: panel, studio] [layer 0..2]                                              */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "panel.png";
    int preset = argc > 2 ? juce::String(argv[2]).getIntValue() : 1;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    juce::String view = argc > 4 ? juce::String(argv[4]) : "panel";
    {
        DdProcessor proc;
        welcome::seen("DR34MLESS");   /* no first-start card on the pictures */
        proc.loadPatch(preset);
        if (argc > 5) proc.setValue(P_EDIT_LAYER, juce::String(argv[5]).getFloatValue());
        proc.uiView.store(view == "studio" ? 1 : 0);
        DdEditor ed(proc);
        auto &shell = ed.getShell();
        shell.setTransform({});
        shell.setView(view == "studio" ? 1 : 0);
        if (view != "studio") shell.panel.renderFaceNow(juce::jlimit(1.0f, 3.0f, std::ceil(scale * 2.0f) / 2.0f));
        shell.panel.tick(); shell.studio.tick();
        ed.setSize(dd_ui::Shell::W, dd_ui::Shell::H);
        auto img = ed.createComponentSnapshot(ed.getLocalBounds(), true, scale);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
        f.deleteFile();
        juce::FileOutputStream os(f);
        juce::PNGImageFormat png;
        if (!png.writeImageToStream(img, os)) { std::cerr << "could not write " << out << "\n"; return 1; }
        std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
    }
    return 0;
}
