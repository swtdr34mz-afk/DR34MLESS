/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* What both views share: the fonts, the controls' common behaviour (the host's menu, gestures, both layers at once),
 * the window (its size kept), the patches (the list, stepping, WRITE), the settings menu. */
#include "PluginEditor.h"
#include "BinaryData.h"
#include "Art.h"
#include <cmath>

using namespace dd_ui;
using juce::Colour;

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->semi = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
        fonts->bold = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize);
        fonts->medium = juce::Typeface::createSystemTypefaceFor(BinaryData::BarlowCondensedMedium_ttf, BinaryData::BarlowCondensedMedium_ttfSize);
        fonts->mono = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
UiResources::~UiResources() { Fonts::release(); dd_art::releaseCaches(); releasePanelImages(); }
juce::Font Fonts::label(float h) const { return juce::Font(juce::FontOptions(semi).withHeight(h)).withExtraKerningFactor(0.06f); }
juce::Font Fonts::heading(float h) const { return juce::Font(juce::FontOptions(semi).withHeight(h)).withExtraKerningFactor(0.12f); }
juce::Font Fonts::logo(float h) const { return juce::Font(juce::FontOptions(bold).withHeight(h)).withExtraKerningFactor(0.03f); }
juce::Font Fonts::ui(float h) const { return juce::Font(juce::FontOptions(medium).withHeight(h)).withExtraKerningFactor(0.04f); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Shell &s, std::function<int()> t, juce::String l) : label(std::move(l)), target(std::move(t)), shell(s) {}

int Control::partner() const
{
    if (!linked || shell.layer() != EL_BOTH) return -1;
    int i = index();
    return i >= 0 && i < LP_COUNT ? i + LP_COUNT : -1;
}
float Control::value() const { return shell.proc.value(index()); }
float Control::norm() const { float m = dd_param_max(index()); return m > 0 ? value() / m : 0.0f; }
void Control::setValue(float v)
{
    int i = index();
    float old = shell.proc.value(i);
    shell.proc.setValue(i, v);
    int p = partner();
    if (p >= 0) {
        auto kind = dd_param_info(i)->kind;
        if (kind == PK_CHOICE || kind == PK_SWITCH) shell.proc.setValue(p, shell.proc.value(i));
        else shell.proc.setValue(p, shell.proc.value(p) + (shell.proc.value(i) - old));
    }
    shell.touched(i);
}
void Control::setNorm(float f)
{
    f = juce::jlimit(0.0f, 1.0f, f);
    float m = dd_param_max(index());
    setValue(dd_param_info(index())->kind == PK_CHOICE ? std::round(f * m) : f * m);
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    shell.showHostMenu(index());
    return true;
}
void Control::begin()
{
    shell.proc.param(index())->beginChangeGesture();
    if (partner() >= 0) shell.proc.param(partner())->beginChangeGesture();
    shell.touched(index());
}
void Control::end()
{
    shell.proc.param(index())->endChangeGesture();
    if (partner() >= 0) shell.proc.param(partner())->endChangeGesture();
}
bool Control::changed()
{
    float v = value(), pv = partner() >= 0 ? shell.proc.value(partner()) : (linked ? shell.proc.value(index() < LP_COUNT && index() >= 0 ? index() + LP_COUNT : index()) : 0.0f);
    if (v == drawn && pv == drawnP && index() == drawnIndex) return false;
    drawn = v; drawnP = pv; drawnIndex = index();
    return true;
}
void Control::resetToDefault()
{
    auto *p = shell.proc.param(index());
    begin();
    setValue(p->convertFrom0to1(p->getDefaultValue()));
    end();
}

/* ------------------------------------------------------------------------------------ shell --- */
Shell::Shell(DdProcessor &p) : proc(p), panel(*this), studio(*this)
{
    setSize(W, H);
    addChildComponent(panel);
    addChildComponent(studio);
    panel.setBounds(0, 0, W, H);
    studio.setBounds(0, 0, W, H);
    setView(proc.uiView.load());
    startTimerHz(30);
}
Shell::~Shell() { stopTimer(); }

void Shell::setView(int v)
{
    v = juce::jlimit(0, 1, v);
    proc.uiView.store(v);
    panel.setVisible(v == 0);
    studio.setVisible(v == 1);
    if (onView) onView(v);
    repaint();
}

void Shell::touched(int i)
{
    lastTouched = i; touchedAt = juce::Time::getMillisecondCounter();
    studio.flash = juce::String(dd_param_info(i)->name) + "   " + ddValueText(i, proc.value(i));
    studio.flashAt = touchedAt;
}

void Shell::showHostMenu(int i)
{
    if (i < 0) return;
    if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto *host = ed->getHostContext())
            if (auto menu = host->getContextMenuForParameter(proc.param(i)))
                menu->showNativeMenu(ed->getMouseXYRelative());
}

static juce::String patchNumber(int prog)
{
    if (prog < DD_NPRESETS) return "F" + juce::String(prog).paddedLeft('0', 3);
    return "U" + juce::String(prog - DD_NPRESETS + 1).paddedLeft('0', 3);
}

void Shell::choosePatch(juce::Component *near)
{
    juce::PopupMenu m;
    juce::StringArray cats;
    for (int i = 0; i < DD_NPRESETS; i++) cats.addIfNotAlreadyThere(DD_PRESETS[i].category);
    int cur = proc.getCurrentProgram();
    for (auto &c : cats) {
        juce::PopupMenu sub;
        for (int i = 0; i < DD_NPRESETS; i++)
            if (c == DD_PRESETS[i].category) sub.addItem(i + 1, patchNumber(i) + "  " + DD_PRESETS[i].name, true, i == cur);
        m.addSubMenu(c, sub);
    }
    if (!proc.userPresets.empty()) {
        juce::PopupMenu sub;
        for (int i = 0; i < (int)proc.userPresets.size(); i++)
            sub.addItem(DD_NPRESETS + i + 1, patchNumber(DD_NPRESETS + i) + "  " + proc.userPresets[(size_t)i].name, true, DD_NPRESETS + i == cur);
        m.addSubMenu("USER", sub);
    }
    juce::Component::SafePointer<Shell> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(near), [self](int r) {
        if (self == nullptr || r <= 0) return;
        self->proc.setCurrentProgram(r - 1);
    });
}

void Shell::stepPatch(int d)
{
    int n = proc.getNumPrograms();
    proc.setCurrentProgram(((proc.getCurrentProgram() + d) % n + n) % n);
}

/* the settings (the menu): each a list of its values */
void Shell::settingsMenu(juce::Component *near)
{
    juce::PopupMenu m;
    struct Entry { int p; };
    std::vector<int> ids;
    auto add = [&](juce::PopupMenu &menu, int p) {
        const dd_param_t *d = dd_param_info(p);
        juce::PopupMenu sub;
        float cur = proc.value(p);
        if (d->kind == PK_CHOICE || d->kind == PK_SWITCH) {
            int n = d->kind == PK_CHOICE ? d->count : 2;
            for (int k = 0; k < n; k++)
                sub.addItem(10000 + p * 64 + k, d->kind == PK_CHOICE ? juce::String(d->choice[k]) : juce::String(k ? "ON" : "OFF"), true, (int)std::lround(cur) == k);
        } else {
            for (int k = 0; k <= 20; k++) {
                float v = (float)k / 20.0f;
                sub.addItem(10000 + p * 64 + 32 + k, ddValueText(p, v), true, std::abs(cur - v) < 0.026f);
            }
        }
        menu.addSubMenu(juce::String(d->name) + ":  " + ddValueText(p, cur), sub);
    };
    juce::PopupMenu voice, timeM, midi, touch;
    for (int p : { P_VMODE, P_VOICES, P_PLAYBACK, P_DRIFT, P_HPF_MOD, P_PRESET_VOL }) add(voice, p);
    for (int p : { P_LFO_DEPTH, P_LFO_MODE, P_PWM_MODE, P_ATK_MAX, P_DR_MAX }) add(timeM, p);
    for (int p : { P_BEND, P_MOD_DEST, P_MOD_POL, P_KB_WIDTH, P_RIB_RANGE, P_TUNE }) add(midi, p);
    for (int p : { P_TOUCH, P_SWELL_TIME, P_SWELL_DEPTH }) add(touch, p);
    m.addSectionHeader("SETTINGS");
    m.addSubMenu("VOICE", voice);
    m.addSubMenu("TIME", timeM);
    m.addSubMenu("MIDI / KEYBOARD", midi);
    m.addSubMenu("PRESSURE", touch);
    m.addSeparator();
    m.addItem(1, "COPY LAYER I > II");
    m.addItem(2, "COPY LAYER II > I");
    m.addItem(3, "WRITE PATCH ...");
    m.addItem(4, "ALL NOTES OFF");
    m.addItem(5, juce::String("PHONE REMOTE (QR CODE) ...") + (proc.remote.isEnabled() ? "  ON" : ""));
    juce::Component::SafePointer<Shell> self(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(near), [self, near](int r) {
        if (self == nullptr || r <= 0) return;
        auto &P = self->proc;
        if (r == 1) { P.copyLayer(0, 1); self->say("COPIED I > II"); return; }
        if (r == 2) { P.copyLayer(1, 0); self->say("COPIED II > I"); return; }
        if (r == 3) { self->startWrite(near); return; }
        if (r == 4) { P.panicRequest.store(1); return; }
        if (r == 5) { P.remote.showPanel(near != nullptr ? *near : *self.getComponent()); return; }
        int p = (r - 10000) / 64, k = (r - 10000) % 64;
        if (p < 0 || p >= DD_NPARAM) return;
        auto *par = P.param(p);
        par->beginChangeGesture();
        P.setValue(p, k >= 32 ? (float)(k - 32) / 20.0f : (float)k);
        par->endChangeGesture();
        self->touched(p);
    });
}

void Shell::startWrite(juce::Component *near)
{
    if (!nameEntry) {
        nameEntry = std::make_unique<juce::TextEditor>();
        nameEntry->setFont(juce::Font(juce::FontOptions(Fonts::get().semi).withHeight(40.0f)));
        nameEntry->setColour(juce::TextEditor::backgroundColourId, Colour(0xf0101113));
        nameEntry->setColour(juce::TextEditor::outlineColourId, Colour(0xff3a3c42));
        nameEntry->setColour(juce::TextEditor::focusedOutlineColourId, Colour(0xff8fd3ff));
        nameEntry->setColour(juce::TextEditor::textColourId, Colour(0xffe9eef5));
        nameEntry->setInputRestrictions(16);
        nameEntry->setTextToShowWhenEmpty("PATCH NAME  (ENTER: WRITE)", Colour(0xff6c7079));
        nameEntry->setJustification(juce::Justification::centredLeft);
        addChildComponent(*nameEntry);
        nameEntry->onReturnKey = [this] {
            auto name = nameEntry->getText();
            nameEntry->setVisible(false);
            int r = proc.savePreset(name);
            say(r >= 0 ? "WRITTEN: " + name.trim().toUpperCase() : "NOT WRITTEN");
        };
        nameEntry->onEscapeKey = [this] { nameEntry->setVisible(false); };
        nameEntry->onFocusLost = [this] { nameEntry->setVisible(false); };
    }
    auto b = near ? getLocalArea(near, near->getLocalBounds()) : juce::Rectangle<int>(W / 2 - 250, H / 2 - 40, 500, 80);
    nameEntry->setBounds(juce::Rectangle<int>(b.getCentreX() - 260, b.getBottom() + 12, 520, 70).constrainedWithin(getLocalBounds()));
    juce::String nm = proc.getProgramName(proc.getCurrentProgram());
    nameEntry->setText(nm == "INIT" ? "" : nm, false);
    nameEntry->setVisible(true);
    nameEntry->toFront(true);
    nameEntry->grabKeyboardFocus();
    nameEntry->selectAll();
}

void Shell::timerCallback()
{
    if (int p = watch.poll(proc); p >= 0) touched(p);
    if (view() == 0) panel.tick(); else studio.tick();
}

/* ----------------------------------------------------------------------------------- editor --- */
DdEditor::DdEditor(DdProcessor &p) : AudioProcessorEditor(&p), proc(p), shell(p)
{
    /* the size: the project's (or the last one used), read before the limits (which resize on their own) */
    float s = proc.uiScale.load();
    if (s <= 0.0f) {   /* never set: as large as fits the screen (the print reads better than at a fixed small size) */
        s = 0.6f;
        if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            s = juce::jmin((float)d->userArea.getWidth() * 0.9f / Shell::W, (float)d->userArea.getHeight() * 0.85f / Shell::H);
    }
    s = juce::jlimit(0.35f, 1.3f, s);
    addAndMakeVisible(shell);
    /* the section zoom: on the panel, not on the studio's screen */
    shell.onView = [this](int v) {
        zoom.setPanelSize((float)Shell::W, (float)Shell::H);
        zoom.setSections(v == 0 ? shell.panel.zoomSections() : std::vector<szoom::Section>());
        if (getWidth() > 0) zoom.resized();
    };
    shell.onView(proc.uiView.load());
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)Shell::W / Shell::H);
    setResizeLimits((int)(Shell::W * 0.35f), (int)(Shell::H * 0.35f), (int)(Shell::W * 1.3f), (int)(Shell::H * 1.3f));
    ready = true;
    setSize((int)std::lround(Shell::W * s), (int)std::lround(Shell::H * s));
    addAndMakeVisible(help);
    help.place(0.86f, 0.855f, 0.012f);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (auto *k = dynamic_cast<dd_ui::Control *>(&c)) { int i = k->index(); if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i); f.label = k->label; }
        return f;
    });
}

DdEditor::~DdEditor() { shell.onView = nullptr; DdProcessor::rememberUi(proc.uiScale.load(), proc.uiView.load()); }

void DdEditor::resized()
{
    help.place(0.86f, 0.855f, 0.012f);
    float s = (float)getWidth() / (float)Shell::W;
    zoom.resized();   /* (the shell's scale, or the zoomed section's) */
    if (ready) proc.uiScale.store(s);
}
