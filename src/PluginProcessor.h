/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* DR34MLESS as a plugin (VST3, AU on the Mac, LV2 and VST3 on Linux) and a standalone app: the engine (dsp/dd.h), its
 * parameters for the host (automation, MIDI learn through the host, saved with the project), the factory patches
 * as the host's programs, MIDI in (poly and channel pressure, MPE), the user's own patches. */
#pragma once
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include "../common/SwtdSlide.h"
#include <atomic>
#include "../common/SwtdGlide.h"
#include "dd.h"
#include "SwtdMidiLearn.h"
#include "presets.h"
#include "SwtdRemote.h"

class DdProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MpeSlide mpeSlide;                     /* MPE slide: UP ONLY / AROUND KNOB / OFF, its depth (saved with the project) */
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    DdProcessor();
    ~DdProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "DR34MLESS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 20.0; }

    /* the host sees the factory patches only: its program list keeps its length when the user writes a patch
       (a longer list than the host knows made it pull the patch back to the last factory one) */
    int getNumPrograms() override { return DD_NPRESETS; }
    int getCurrentProgram() override { return program < DD_NPRESETS ? program : hostProgram; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own patches: files in Documents/DR34MLESS/Patches, after the factory ones */
    struct UserPreset { juce::String name; std::vector<float> v; };
    std::vector<UserPreset> userPresets;
    std::vector<juce::String> userCategories;   /* the subfolder each one is in ("" = none) */
    static juce::File presetFolder();
    void loadUserPresets();
    void keepLegacyBank();
    int savePreset(const juce::String &name);
    /* the panel's patches: factory, then the user's */
    int numPatches() const { return DD_NPRESETS + (int)userPresets.size(); }
    int currentPatch() const { return program; }
    juce::String patchName(int index) const;
    juce::String currentName() const { return shownName; }   /* also the name a restored state (a DAW preset) carries */
    void loadPatch(int index);
    void copyLayer(int from, int to);

    juce::AudioProcessorValueTreeState apvts;
    static juce::String paramId(int i) { return "p" + juce::String(i); }
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }
    void setValue(int i, float v);

    std::atomic<int> panicRequest{0};
    std::atomic<float> uiScale{0.6f};          /* the window's size, saved with the project */
    std::atomic<int> uiView{0};                 /* 0: the panel, 1: STUDIO */
    static float lastScale();
    static int lastView();
    static void rememberUi(float s, int view);
    juce::MidiKeyboardState keyboardState;

    /* the editor's own notes (its keyboard, the ribbon): queued, played in the next block */
    void uiNote(int note, float vel);           /* vel 0: off */

    /* for the panel (written each block) */
    std::atomic<float> voiceMeter[DD_NVOICE];
    std::atomic<float> meter{0.0f}, lfoMeter{0.0f};
    /* the output for STUDIO's scope: the last samples (every second one), a ring */
    static constexpr int SCOPE = 2048;
    float scope[SCOPE] = {};
    std::atomic<int> scopeAt{0};
    std::atomic<int> voices{0};
    std::atomic<int> midiActivity{0};
    std::atomic<bool> powerOn{true};           /* the panel's POWER switch: off, the synth is silent and computes nothing (saved with the project) */
    float powerGain = 1.0f;                    /* (the fade when POWER is switched, no click) */
    bool powerDark = false;
    std::atomic<bool> splitLearn{false};        /* SPLIT POINT pressed: the next key sets it */

private:
    dd_t *engine = nullptr;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    float sent[DD_NPARAM];
    swtd::Glide glide;                       /* knobs on their way: no steps, no clicks */
    std::vector<float> scratch;
    int program = 0, hostProgram = 0;
    juce::String shownName { "INIT" };
    juce::CriticalSection stateLock;
    juce::SpinLock uiLock;
    std::vector<std::pair<int, float>> uiNotes;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi(const juce::MidiMessage &m);
    void sendParams(bool all);

public:
    /* the phone remote (swtd-remote/): the main controls from a phone on the Wi-Fi */
    swtd::remote::Remote remote{"DR34MLESS", juce::Colour(0xffd4a64a), this};

private:
    void setupRemote();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DdProcessor)
};
