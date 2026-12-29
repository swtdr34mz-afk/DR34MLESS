/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
#include "PluginProcessor.h"
#include "SwtdPresets.h"
#include "PluginEditor.h"
#include "SwtdWelcome.h"
#include <cmath>
#include "SwtdFolder.h"

/* ------------------------------------------------------------------------------- parameters --- */
juce::String ddValueText(int i, float v)
{
    char t[48];
    dd_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}

juce::AudioProcessorValueTreeState::ParameterLayout DdProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    std::vector<float> def((size_t)DD_NPARAM);
    dd_preset_values(0, def.data());          /* (a new instance opens with the INIT PATCH) */
    for (int i = 0; i < DD_NPARAM; i++) {
        const dd_param_t *d = dd_param_info(i);
        juce::ParameterID id{ paramId(i), 1 };
        if (d->kind == PK_CHOICE) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, ch, (int)def[(size_t)i]));
        } else if (d->kind == PK_SWITCH) {
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, juce::StringArray{ "OFF", "ON" }, def[(size_t)i] > 0.5f ? 1 : 0));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, d->name, juce::NormalisableRange<float>(0.0f, 1.0f), def[(size_t)i],
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return ddValueText(i, v); })));
        }
    }
    return layout;
}

DdProcessor::DdProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "DR34MLESS", createLayout())
{
    for (int i = 0; i < DD_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
        sent[i] = -1.0f;
    }
    for (int v = 0; v < DD_NVOICE; v++) voiceMeter[v].store(0);
    engine = dd_new(44100.0f);
    program = 0; hostProgram = 0; shownName = DD_PRESETS[0].name;
    uiScale.store(lastScale());
    uiView.store(lastView());
    keepLegacyBank();
    loadUserPresets();
    setupRemote();
}

/* the phone remote: both layers' filters, envelopes and levels, the master section (LFO, brilliance, resonance,
 * ring mod, chorus, tremolo, SPACE), portamento, ALL OFF and the presets (< >) */
void DdProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (int l = 0; l < DD_NLAYER; l++) {
        const juce::String g = l == 0 ? "LAYER I" : "LAYER II";
        for (auto [p, label] : {std::pair{(int)LP_LPF, "LPF"}, {(int)LP_RESL, "LPF Reso"}, {(int)LP_HPF, "HPF"}, {(int)LP_RESH, "HPF Reso"},
                                {(int)LP_IL, "Init Level"}, {(int)LP_AL, "Attack Level"}, {(int)LP_FA, "F Attack"}, {(int)LP_FD, "F Decay"},
                                {(int)LP_FR, "F Release"}, {(int)LP_A, "A Attack"}, {(int)LP_D, "A Decay"}, {(int)LP_S, "A Sustain"},
                                {(int)LP_R, "A Release"}, {(int)LP_LEVEL, "Level"}})
            remote.addParam(paramId(LP(l, p)), label, g);
    }
    for (auto [p, label] : {std::pair{(int)P_MIX, "Mix I / II"}, {(int)P_BRIL, "Brilliance"}, {(int)P_RESO, "Resonance"}, {(int)P_DETUNE, "Detune"}, {(int)P_VCM, "VCM"},
                            {(int)P_LFO_SPEED, "LFO Speed"}, {(int)P_LFO_VCO, "LFO > VCO"}, {(int)P_LFO_VCF, "LFO > VCF"}, {(int)P_LFO_VCA, "LFO > VCA"},
                            {(int)P_PORTA, "Portamento"}, {(int)P_VOLUME, "Volume"}})
        remote.addParam(paramId(p), label, "MASTER");
    for (auto [p, label] : {std::pair{(int)P_RING, "Ring Mod"}, {(int)P_CHORUS, "Chorus"}, {(int)P_TREM, "Tremolo"}, {(int)P_SPACE, "Space"},
                            {(int)P_SP_MIX, "Space Mix"}, {(int)P_SP_DECAY, "Space Decay"}})
        remote.addParam(paramId(p), label, "EFFECTS");
    remote.addAction("alloff", "All Off", "MASTER", [this] { panicRequest = 1; }, K::pad);
    remote.setPresetHooks([this](int d) {
                              const int n = numPatches();
                              if (n > 0)
                                  loadPatch((juce::jlimit(0, n - 1, program) + d + n) % n);
                          },
                          [this] { return currentName(); });
    remote.start();
}


static juce::File settingsFile()
{
    return swtd::folder::of("DR34MLESS").getChildFile("settings.xml");
}
float DdProcessor::lastScale()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile()))
        if (xml->hasAttribute("uiScale"))
            return (float)juce::jlimit(0.35, 1.3, xml->getDoubleAttribute("uiScale"));
    return -1.0f;   /* never set: the editor opens fitted to the screen */
}
int DdProcessor::lastView()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile())) return juce::jlimit(0, 1, xml->getIntAttribute("uiView", 0));
    return 0;
}
void DdProcessor::rememberUi(float s, int view)
{
    juce::XmlElement xml("DR34MLESSSETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("uiScale", (double)juce::jlimit(0.35f, 1.3f, s));
    xml.setAttribute("uiView", view);
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

DdProcessor::~DdProcessor() { dd_free(engine); }

bool DdProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void DdProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl(stateLock);
    glide.prepare(sampleRate, params);
    scratch.assign((size_t)juce::jmax(samplesPerBlock, 4096), 0.0f);
    dd_set_rate(engine, (float)sampleRate);
    for (int i = 0; i < DD_NPARAM; i++) sent[i] = -1.0f;
    sendParams(true);
    keyboardState.reset();
}

void DdProcessor::sendParams(bool all)
{
    for (int i = 0; i < DD_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) { if (!glide.to(i, v, all)) dd_param(engine, i, v); sent[i] = v; }
    }
    glide.settle([&](int i, float v) { dd_param(engine, i, v); });
}

void DdProcessor::setValue(int i, float v)
{
    auto *p = params[(size_t)i];
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.0f, dd_param_max(i), v)));
}

void DdProcessor::uiNote(int note, float vel)
{
    const juce::SpinLock::ScopedLockType sl(uiLock);
    if (uiNotes.size() < 64) uiNotes.push_back({ note, vel });
}

/* ------------------------------------------------------------------------------------ MIDI --- */
void DdProcessor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, false))
        return;
    int ch = m.getChannel() - 1;
    if (m.isNoteOn() && splitLearn.exchange(false)) {
        /* SPLIT POINT armed: this key is the lowest of the upper part */
        float sp = (float)juce::jlimit(0, 60, m.getNoteNumber() - DD_SPLIT_LO);
        dd_param(engine, P_SPLIT_NOTE, sp);
        setValue(P_SPLIT_NOTE, sp);
    }
    if (m.isNoteOn()) { dd_note_on(engine, m.getNoteNumber(), m.getFloatVelocity(), ch); midiActivity.store(1); }
    else if (m.isNoteOff()) dd_note_off(engine, m.getNoteNumber(), ch);
    else if (m.isPitchWheel()) dd_bend(engine, ch, (float)(m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure()) dd_channel_pressure(engine, ch, (float)m.getChannelPressureValue() / 127.0f);
    else if (m.isAftertouch()) dd_poly_pressure(engine, m.getNoteNumber(), (float)m.getAfterTouchValue() / 127.0f);
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 1) dd_modwheel(engine, (float)v / 127.0f);
        else if (cc == 64 || cc == 121) dd_sustain(engine, cc == 64 && v >= 64);   /* (121: all controllers back - the pedal is up) */
        else if (cc == 74) dd_slide(engine, ch, (int)std::lround(value(P_TOUCH)) == TM_MPE && ch > 0 ? mpeSlide.map((float)v / 127.0f) : (float)v / 127.0f);   /* (around the brilliance sliders: never holds them) */
        else if (cc == 120 || cc == 123) dd_all_off(engine);
    } else if (m.isAllNotesOff()) dd_all_off(engine);
}

void DdProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl(stateLock);
    int n = buffer.getNumSamples();
    if (!sl.isLocked()) { buffer.clear(); return; }
    /* POWER off: once the fade is done, silence - no notes, nothing computed */
    const bool on = powerOn.load();
    if (!on && powerGain <= 0.0f) {
        if (!powerDark) { dd_all_off(engine); powerDark = true; }
        { const juce::SpinLock::ScopedTryLockType ul(uiLock); if (ul.isLocked()) uiNotes.clear(); }
        buffer.clear();
        return;
    }
    powerDark = false;
    sendParams(false);
    if (panicRequest.exchange(0)) dd_all_off(engine);
    /* LFO SYNC: the host's tempo and transport */
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition())
            dd_host(engine, pos->getIsPlaying() ? 1 : 0, pos->getPpqPosition().orFallback(0.0), pos->getBpm().orFallback(120.0));
    {
        const juce::SpinLock::ScopedTryLockType ul(uiLock);
        if (ul.isLocked()) {
            for (auto &e : uiNotes) {
                if (e.second > 0) dd_note_on(engine, e.first, e.second, 0); else dd_note_off(engine, e.first, 0);
            }
            uiNotes.clear();
        }
    }
    float *l = buffer.getWritePointer(0);
    float *r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    if (!r) { if (scratch.size() < (size_t)n) scratch.resize((size_t)n); r = scratch.data(); }
    int pos = 0;
    auto render = [&](int from, int len) {
        glide.render(len, [&](int i, float v) { dd_param(engine, i, v); },
                     [&](int at, int k) { dd_render(engine, l + from + at, r + from + at, k); });
    };
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { render(pos, at - pos); pos = at; }
        handleMidi(meta.getMessage());
    }
    if (pos < n) render(pos, n - pos);
    if (buffer.getNumChannels() == 1) for (int i = 0; i < n; i++) l[i] = 0.5f * (l[i] + r[i]);
    for (int c = 2; c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);
    /* (POWER switched: a 20 ms fade, no click) */
    if (!on || powerGain < 1.0f) {
        const float step = 1.0f / (0.02f * (float)juce::jmax(8000.0, getSampleRate()));
        float *rr = buffer.getNumChannels() > 1 ? r : nullptr;
        for (int i = 0; i < n; i++) {
            powerGain = on ? juce::jmin(1.0f, powerGain + step) : juce::jmax(0.0f, powerGain - step);
            l[i] *= powerGain;
            if (rr) rr[i] *= powerGain;
        }
    }
    {
        int at = scopeAt.load();
        for (int i = 0; i + 1 < n; i += 2) { scope[at] = 0.5f * (l[i] + r[i]); at = (at + 1) % SCOPE; }
        scopeAt.store(at);
    }
    for (int v = 0; v < DD_NVOICE; v++) voiceMeter[v].store(dd_voice_level(engine, v));
    meter.store(dd_level(engine));
    lfoMeter.store(dd_lfo(engine));
    voices.store(dd_active(engine));
}

/* -------------------------------------------------------------------------------- programs --- */
/* (settings of the instrument, not of the sound: a new patch keeps them) */
static bool keptOnProgramChange(int i) { return i == P_TUNE || i == P_VOLUME || i == P_EDIT_LAYER || i == P_TOUCH || i == P_RIBBON || i == P_SPLIT || i == P_SPLIT_NOTE; }

void DdProcessor::setCurrentProgram(int index)
{
    /* from the host: the program it already shows is no change (it echoes its own value back, after a state too) */
    if (index < 0 || index >= DD_NPRESETS || index == getCurrentProgram()) return;
    loadPatch(index);
}

juce::String DdProcessor::patchName(int index) const
{
    if (index >= 0 && index < DD_NPRESETS) return DD_PRESETS[index].name;
    if (index >= DD_NPRESETS && index < numPatches()) return userPresets[(size_t)(index - DD_NPRESETS)].name;
    return {};
}

void DdProcessor::loadPatch(int index)
{
    if (index < 0 || index >= numPatches()) return;
    program = index;
    shownName = patchName(index);
    std::vector<float> v((size_t)DD_NPARAM);
    if (index < DD_NPRESETS) dd_preset_values(index, v.data());
    else v = userPresets[(size_t)(index - DD_NPRESETS)].v;
    for (int i = 0; i < DD_NPARAM; i++) {
        if (keptOnProgramChange(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    if (index < DD_NPRESETS) { hostProgram = index; updateHostDisplay(ChangeDetails().withProgramChanged(true)); }
}

const juce::String DdProcessor::getProgramName(int index)
{
    return index >= 0 && index < DD_NPRESETS ? juce::String(DD_PRESETS[index].name) : juce::String();
}

juce::File DdProcessor::presetFolder()
{
    return swtd::folder::of("DR34MLESS").getChildFile("Patches");
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had the plugin before keeps the old bank,
 * written once as their own into the Legacy folder (new players start without it). Their own are never touched. */
void DdProcessor::keepLegacyBank()
{
    bool usedBefore = settingsFile().existsAsFile() || presetFolder().getParentDirectory().isDirectory();
    if (!welcome::firstRun("DR34MLESS", usedBefore))
        return;
    auto folder = presetFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    std::vector<float> v((size_t)DD_NPARAM);
    for (int k = 0; k < DD_NLEGACY; k++) {
        dd_legacy_values(k, v.data());
        juce::XmlElement xml("DR34MLESSPATCH");
        xml.setAttribute("name", juce::String(DD_LEGACY[k].name));
        xml.setAttribute("version", 1);
        for (int i = 0; i < DD_NPARAM; i++) xml.setAttribute("p" + juce::String(i), (double)v[(size_t)i]);
        auto f = folder.getChildFile(juce::String(k + 1).paddedLeft('0', 3) + " " + juce::File::createLegalFileName(DD_LEGACY[k].name) + ".dd34");
        if (!f.existsAsFile())
            xml.writeTo(f);
    }
}

void DdProcessor::loadUserPresets()
{
    userPresets.clear();
    userCategories.clear();
    /* every subfolder is a category (Bass, Pads ...); loose files first, the old bank (Legacy) last */
    auto files = swtd::presets::files(presetFolder(), "*.dd34");
    std::vector<float> def((size_t)DD_NPARAM);
    dd_preset_values(DD_PRESET_INIT, def.data());
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("DR34MLESSPATCH")) continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)DD_NPARAM);
            for (int i = 0; i < DD_NPARAM; i++)
                u.v[(size_t)i] = juce::jlimit(0.0f, dd_param_max(i), (float)xml->getDoubleAttribute("p" + juce::String(i), def[(size_t)i]));
            if (xml->getIntAttribute("version", 1) < 2) dd_level_v1(u.v.data());   /* (LEVEL's old scale) */
            if (xml->getIntAttribute("version", 1) < 3) dd_al_v1(u.v.data());      /* (AL's old scale) */
            userPresets.push_back(std::move(u));
            userCategories.push_back(swtd::presets::categoryOf(f, presetFolder()));
        }
}

int DdProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 16);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("DR34MLESSPATCH");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 3);          /* 2: LEVEL goes down to silence, 3: AL reaches 10 octaves */
    for (int i = 0; i < DD_NPARAM; i++) xml.setAttribute("p" + juce::String(i), (double)value(i));
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".dd34"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = DD_NPRESETS + (int)i;
            shownName = clean;
            return program;
        }
    return -1;
}

void DdProcessor::copyLayer(int from, int to)
{
    if (from == to) return;
    for (int i = 0; i < LP_COUNT; i++) setValue(LP(to, i), value(LP(from, i)));
}

/* ----------------------------------------------------------------------------------- state --- */
void DdProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    mpeSlide.save(state);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", program);
    xml->setAttribute("bank", 3);   /* (2.0: the SIGNATURE patches in front; 3: the factory is INIT + 3, the old bank Legacy) */
    xml->setAttribute("hostProgram", hostProgram);
    xml->setAttribute("levelScale", 2);
    xml->setAttribute("alScale", 2);
    xml->setAttribute("patchName", shownName);
    if (uiScale.load() > 0.0f) xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("uiView", uiView.load());
    xml->setAttribute("power", powerOn.load());
    copyXmlToBinary(*xml, dest);
}

void DdProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    powerOn.store(xml->getBoolAttribute("power", true));
    /* saved before 2.0 (no "bank"): the SIGNATURE patches came in front of the others since - their numbers move up */
    const int bank = xml->getIntAttribute("bank", 1);
    const int shift = bank < 2 ? DD_PRESETS_OLD_SHIFT : 0;
    int saved = xml->getIntAttribute("program", 1 - shift) + shift;
    /* saved before the factory became INIT + 3 (bank < 3): a factory patch is now in Legacy - its sound comes back with
       the parameters below and its name with "patchName"; a user patch moves down to its new number */
    if (bank < 3)
        saved = saved < DD_NLEGACY ? 0 : saved - DD_NLEGACY + DD_NPRESETS;
    program = juce::jlimit(0, numPatches() - 1, saved);
    hostProgram = program < DD_NPRESETS ? program : 0;
    if (program < DD_NPRESETS) hostProgram = program;
    shownName = xml->getStringAttribute("patchName", patchName(program));
    /* a user patch: find it by its name (the folder may have changed since) */
    if (xml->hasAttribute("patchName") && program >= DD_NPRESETS && patchName(program) != shownName)
        for (int i = DD_NPRESETS; i < numPatches(); i++)
            if (patchName(i) == shownName) { program = i; break; }
    uiScale.store(xml->hasAttribute("uiScale") ? (float)juce::jlimit(0.35, 1.3, xml->getDoubleAttribute("uiScale")) : lastScale());
    uiView.store(juce::jlimit(0, 1, xml->getIntAttribute("uiView", lastView())));
    auto mlState = juce::ValueTree::fromXml(*xml);
    mpeSlide.load(mlState);
    midiLearn.load(mlState, *this);
    /* saved before LEVEL went down to silence: the same loudness in today's scale */
    if (!xml->hasAttribute("levelScale"))
        for (int l = 0; l < DD_NLAYER; l++) {
            auto ch = mlState.getChildWithProperty("id", paramId(LP(l, LP_LEVEL)));
            if (ch.isValid()) ch.setProperty("value", 0.12 + 0.88 * (double)ch.getProperty("value"), nullptr);
        }
    /* saved while AL reached only 5 octaves: the same sweep in today's scale */
    if (!xml->hasAttribute("alScale"))
        for (int l = 0; l < DD_NLAYER; l++) {
            auto ch = mlState.getChildWithProperty("id", paramId(LP(l, LP_AL)));
            if (ch.isValid()) ch.setProperty("value", 0.5 * (double)ch.getProperty("value"), nullptr);
        }
    apvts.replaceState(mlState);
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<dd_ui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *DdProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new DdEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new DdProcessor(); }
