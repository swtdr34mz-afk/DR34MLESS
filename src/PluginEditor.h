/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DR34MLESS) */
/* DR34MLESS's two faces, one window (drawn at 2400 x 1240 units, scaled to the window):
 *
 *   PANEL    the instrument: the two layers' rows of sliders, the program with its display, VOLUME, the master row,
 *            the effects (ring modulator, chorus, tremolo, SPACE, the pressure source) - one gunmetal chassis
 *   STUDIO   the same synth made for a mouse: one layer at a time (or both together, kept apart by what lies between
 *            them), the filters as a curve to take hold of, the IL/AL filter envelope and the VCA's as shapes to
 *            drag, the touch response as one small matrix, SWELL for keyboards without pressure, the sub oscillator,
 *            the glide; on the right five large performance knobs; along the bottom the RIBBON
 *
 * Every control: drag (Shift: fine), double-click (its default), the wheel; right-click: the host's own menu for it
 * (MIDI learn, automation). */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include <thread>
#include <atomic>
#include "SectionZoom.h"
#include "SwtdWelcome.h"

juce::String ddValueText(int i, float v);

namespace dd_ui {

struct Fonts {
    juce::Typeface::Ptr semi, bold, medium, mono;
    static Fonts &get();
    static void release();
    juce::Font label(float h) const;
    juce::Font heading(float h) const;
    juce::Font logo(float h) const;
    juce::Font ui(float h) const;
};

void releasePanelImages();

struct UiResources {
    UiResources() = default;
    ~UiResources();
};

class Shell;

/* a control: the parameter it moves is asked for when it is used (STUDIO: the layer chosen); with both layers chosen
   it moves the other layer's too, by as much */
class Control : public juce::Component
{
public:
    Control(Shell &s, std::function<int()> target, juce::String label);
    int index() const { return target(); }
    int partner() const;                     /* the other layer's same parameter when both are edited (-1: none) */
    float value() const;
    float norm() const;                      /* 0..1 */
    void setValue(float v);
    void setNorm(float f);
    void begin();
    void end();
    bool changed();
    void resetToDefault();
    juce::String label;
    std::function<int()> target;
    bool linked = false;                     /* (STUDIO's layer controls) */
protected:
    bool hostMenu(const juce::MouseEvent &e);
    bool valueEntry(const juce::MouseEvent &e);    /* Cmd/Ctrl-click: type the value in */
    bool menuClick = false;
    Shell &shell;
    float drawn = -100.0f, drawnP = -100.0f;
    int drawnIndex = -1;
};

/* ---------------------------------------------------------------------------- the panel --- */
class CsSlider : public Control
{
public:
    CsSlider(Shell &s, std::function<int()> t, juce::String label, int colour, float trackLen);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::Rectangle<float> track() const;
    float posOf(float f) const;              /* a value's y (0..1, the panel's way up) */
    float panelPos() const;                  /* where the cap stands, 0 bottom .. 1 top */
    static constexpr float TOP = 48.0f;
    static constexpr float INSET = 8.0f;     /* the cap's travel short of the slot's ends */
    int colour;
    float len;
    bool bare = false;                       /* (its cap lost) */
private:
    float startPos = 0;
    juce::uint32 variant;
};

class CsSwitch : public Control
{
public:
    CsSwitch(Shell &s, std::function<int()> t, juce::String l) : Control(s, std::move(t), std::move(l)) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    bool downIsFirst = false;                /* (a choice: the first one is down) */
};

class VolumeKnob : public Control
{
public:
    VolumeKnob(Shell &s, std::function<int()> t, float d) : Control(s, std::move(t), "VOLUME"), diameter(d) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override { resetToDefault(); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    float diameter;
private:
    float startV = 0;
};

class RoundButton : public juce::Component
{
public:
    explicit RoundButton(juce::String l) : label(std::move(l)) {}
    std::function<void()> onPress;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override { down = true; repaint(); if (onPress) onPress(); }
    void mouseUp(const juce::MouseEvent &) override { down = false; repaint(); }
    juce::String label;
    bool down = false;
};

/* LOW SPLIT: OCTAVE steps OFF / 0 / -1 / -2 (its four lamps), SPLIT POINT arms it: the next key is the lowest of
   the upper part (the readout blinks till then). The print around it is in the face. */
class SplitBlock : public juce::Component
{
public:
    SplitBlock(Shell &s, float octX, float ptX, float ledY, float btnY, float readY);
    void paint(juce::Graphics &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void tick();
    static constexpr float LED_DX = 22.0f;
private:
    Shell &shell;
    RoundButton oct { "OCTAVE" }, point { "SPLIT POINT" };
    float ox, px, ly, ry;
    int shownSplit = -1, shownNote = -1, shownBlink = -1;
};

/* the OLED: 128 x 64 dots */
class Oled : public juce::Component
{
public:
    explicit Oled(Shell &s) : shell(s) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    static constexpr int DW = 128, DH = 64;
    bool refresh();
private:
    Shell &shell;
    uint8_t fb[DH][DW] = {}, shown[DH][DW] = {};
    void clear();
    void text(int x, int y, const juce::String &s, int scale = 1, bool inverse = false);
    void fill(int x, int y, int w, int h, uint8_t v = 1);
    void frame(int x, int y, int w, int h);
    void compose();
};

class PanelView : public juce::Component
{
public:
    explicit PanelView(Shell &s);
    ~PanelView() override;
    void paint(juce::Graphics &) override;
    void paintOverChildren(juce::Graphics &) override;   /* (POWER off: the panel dark) */
    void renderFaceNow(float scale);
    void tick();
    std::vector<szoom::Section> zoomSections() const;   /* (the section zoom: the panel's sections) */
    static juce::Rectangle<float> phoneArea() { return { 1975.0f, 1120.0f, 110.0f, 30.0f }; }   /* PHONE (the "?" beside it) */
    Oled oled;
    std::vector<Control *> controls;
private:
    std::unique_ptr<juce::Component> phone;          /* PHONE: the phone remote's QR code */
    std::unique_ptr<SplitBlock> split;               /* LOW SPLIT */
    std::vector<szoom::Section> topSections;          /* (VCO, VCF, VCA, TOUCH RESPONSE: both rows)*/
    Shell &shell;
    std::vector<std::unique_ptr<juce::Component>> owned;
    std::vector<CsSlider *> sliders;
    std::vector<CsSwitch *> switches;
    struct Text { juce::Point<float> at; juce::String s; float size; int just; float rot; };
    std::vector<Text> texts;
    struct Line { juce::Line<float> l; float w; };
    std::vector<Line> lines;
    struct Frame { juce::Rectangle<float> r; float corner; };
    std::vector<Frame> frames;
    /* a section's plate: recessed into the panel, its name on a tab (vertical: down its left edge) in its colour */
    struct Plate { juce::Rectangle<float> r; juce::Colour accent; juce::String title; bool vertical; juce::Rectangle<float> tab; };
    std::vector<Plate> plates;
    struct Bracket { float x0, x1, y; juce::String s; bool down; };
    std::vector<Bracket> brackets;
    struct Detents { CsSlider *s; std::vector<juce::String> names; };
    std::vector<Detents> detents;
    juce::Image face, tag;
    float faceScale = 0;
    std::thread upgrader;
    std::atomic<bool> abortUpgrade{ false };
    bool upgrading = false;
    CsSlider *slider(std::function<int()> t, const juce::String &label, float x, float y, int colour, float len,
                     const juce::String &top = {}, const juce::String &bottom = {});
    CsSwitch *sw(std::function<int()> t, float x, float y, const juce::String &label);
    void text(float x, float y, juce::String s, float size = 13.0f, int just = 1, float rot = 0) { texts.push_back({ { x, y }, std::move(s), size, just, rot }); }
    void build();
    void composeFace(float s);
    void startUpgrade(float s);
    void paintFace(juce::Graphics &);
};

/* --------------------------------------------------------------------------------- STUDIO --- */
class SKnob : public Control
{
public:
    SKnob(Shell &s, std::function<int()> t, juce::String label, juce::Colour c, float d);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override { resetToDefault(); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    juce::Colour colour;
    float diameter;
    bool big = false;
    std::function<juce::String()> valueText;
private:
    float startV = 0;
};

/* a row of choices (or a switch) */
class SChoice : public Control
{
public:
    SChoice(Shell &s, std::function<int()> t, juce::String label, juce::StringArray names, juce::Colour c);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    juce::StringArray names;
    juce::Colour colour;
    bool vertical = false;
};

/* the graphs */
class FilterGraph : public juce::Component
{
public:
    explicit FilterGraph(Shell &s) : shell(s) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override { hover = -1; repaint(); }
    juce::String sig;
private:
    Shell &shell;
    int drag = -1, hover = -1;
    float x2hz(float x) const;
    float hz2x(float hz) const;
    juce::Rectangle<float> plot() const;
};

class EnvGraph : public juce::Component
{
public:
    EnvGraph(Shell &s, bool filter) : shell(s), isFilter(filter) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override { hover = -1; repaint(); }
    juce::String sig;
private:
    Shell &shell;
    bool isFilter;
    int drag = -1, hover = -1;
    struct Pt { juce::Point<float> p; int px, py; };     /* a handle: where it is, the parameters it moves (x, y) */
    std::vector<Pt> handles() const;
    juce::Rectangle<float> plot() const;
    float startX = 0, startY = 0, startVx = 0, startVy = 0;
};

class Ribbon : public juce::Component
{
public:
    explicit Ribbon(Shell &s) : shell(s) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    float shownV = -1;
private:
    Shell &shell;
    float startX = 0, startV = 0.5f;
};

class StudioView : public juce::Component
{
public:
    explicit StudioView(Shell &s);
    void paint(juce::Graphics &) override;
    void tick();
    std::vector<Control *> controls;
    juce::String flash;                       /* (the control last moved: its name and value, in the bar) */
    juce::uint32 flashAt = 0;
    juce::Rectangle<float> presetArea() const { return presetBox; }   /* (the "?" sits right under it) */
private:
    Shell &shell;
    std::vector<std::unique_ptr<juce::Component>> owned;
    FilterGraph *fg = nullptr;
    EnvGraph *feg = nullptr, *aeg = nullptr;
    Ribbon *ribbon = nullptr;
    juce::Component *splitPt = nullptr;     /* LOW SPLIT's SPLIT POINT */
    juce::String splitSig;
    struct Card { juce::Rectangle<float> r; juce::String title; juce::Colour c; juce::String code; };
    std::vector<Card> cards;
    struct Label { juce::Rectangle<float> r; juce::String s; float size; juce::Colour c; int just; };
    std::vector<Label> labels;
    juce::Rectangle<float> presetBox, voicesBox;
    juce::Image backdrop;                     /* the city behind the glass, made at the screen's resolution */
    float backdropScale = 0;
    juce::Component *scope = nullptr, *lfoLamp = nullptr;
    SKnob *knob(std::function<int()> t, const juce::String &label, float cx, float cy, float d, juce::Colour c, bool layer);
    SChoice *choice(std::function<int()> t, const juce::String &label, juce::StringArray names, juce::Rectangle<float> r, juce::Colour c, bool layer = false);
    juce::Component *button(const juce::String &text, juce::Rectangle<float> r, std::function<void()> f);
    void build();
    void mouseDown(const juce::MouseEvent &) override;
    int shownProgram = -1, shownVoices = -1;
};

/* the whole window: the two views, the patches, the menu */
class Shell : public juce::Component, private juce::Timer
{
public:
    explicit Shell(DdProcessor &p);
    ~Shell() override;
    DdProcessor &proc;
    static constexpr int W = 2400, H = 1240;
    int layer() const { return juce::jlimit(0, 2, (int)std::lround(proc.value(P_EDIT_LAYER))); }
    int lp(int p) const { return LP(layer() == EL_II ? 1 : 0, p); }
    void setView(int v);
    std::function<void(int)> onView;         /* (the editor's: the section zoom only on the panel) */
    int view() const { return proc.uiView.load(); }
    void touched(int index);
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */
    void showHostMenu(int param);
    void choosePatch(juce::Component *near, juce::Rectangle<int> area = {});   /* area: in near's coordinates (the list opens under it) */
    void stepPatch(int d);
    void settingsMenu(juce::Component *near);
    void startWrite(juce::Component *near);
    void enterValue(Control &c);
    int lastTouched = -1;
    juce::uint32 touchedAt = 0;
    juce::String message;
    juce::uint32 messageAt = 0;
    void say(const juce::String &m) { message = m; messageAt = juce::Time::getMillisecondCounter(); }
    PanelView panel;
    StudioView studio;
    std::unique_ptr<juce::TextEditor> nameEntry;
    std::unique_ptr<juce::TextEditor> valueBox;    /* a value typed in (Cmd/Ctrl-click on a control) */
    juce::Component::SafePointer<Control> valueFor;
private:
    /* a click anywhere outside an open entry box closes it without applying (as Esc) */
    struct ClickAway : juce::MouseListener {
        std::function<void(const juce::MouseEvent &)> down;
        void mouseDown(const juce::MouseEvent &e) override { if (down) down(e); }
    } clickAway;
    juce::uint32 boxOpenedAt = 0;
    void timerCallback() override;
};

} // namespace dd_ui

class DdEditor : public juce::AudioProcessorEditor
{
public:
    explicit DdEditor(DdProcessor &);
    ~DdEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0a0a0b)); }
    dd_ui::Shell &getShell() { return shell; }
private:
    void placeHelp();
    DdProcessor &proc;
    juce::SharedResourcePointer<dd_ui::UiResources> resources;
    dd_ui::Shell shell;
    szoom::Driver zoom{*this, shell, (float)dd_ui::Shell::W, (float)dd_ui::Shell::H, juce::Colour(0xffd23a2a), juce::Colour(0xffeeeeea)};   /* (the section zoom) */
    bool ready = false;
    /* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "dr34mless", kTips };
    swtd::HelpButton help { "dr34mless" };
    std::unique_ptr<welcome::Card> welcomeCard;   /* the first start of a new player (SwtdWelcome.h) */
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DdEditor)
};
