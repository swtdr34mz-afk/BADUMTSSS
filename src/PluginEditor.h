/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The window: one picture (src/draw/band.h), painted anew eight times a second while nothing happens, up to sixty times while he plays. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "SwtdGrip.h"
#include "SwtdHelp.h"
#include "draw/band.h"

namespace bd_ui {
class Panel;
/* a knob of the drawing: here is only where it can be grabbed */
class Knob : public juce::Component
{
public:
    Knob(Panel &p, int spot);
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int spot;
private:
    Panel &panel; float start = 0; bool open = false; int held = -1; swtd::Grip grip;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = (int)pen::W, H = (int)pen::H;
    explicit Panel(BadumtsssProcessor &);
    void paint(juce::Graphics &) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override { hover = pen::NONE; }
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    int paramAt(int spot) const;                      /* the four in the middle belong to the drum hit last */
    juce::String labelAt(juce::Point<int>) const;
    float scale() const { return (float)getWidth() / (float)W; }
    void frame(double t, float dt);                   /* paints the picture (tests: whenever they like) */
    void step(int dir);
    pen::View view(); pen::Band band; int hover = pen::NONE, drag = pen::NONE; double cost = 0;
    BadumtsssProcessor &proc;
private:
    void timerCallback() override; void listen(double t); void menu(); void askName(); void done(bool keep); double pixels() const;
    juce::OwnedArray<Knob> knobs; Help help { "badumtsss" }; Cup kofi; swtd::stems::Key stems { proc, proc }; juce::TextEditor entry; juce::Image canvas, tag, tagSmall; uint32_t heard[bd::NA] {}; double last = 0, began = 0, note = 0, promille = 1; bool wordHeld = false; juce::String says; juce::Colour ink;
};
}
class BadumtsssEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit BadumtsssEditor(BadumtsssProcessor &);
    ~BadumtsssEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff060606)); }
    void resized() override;
    bd_ui::Panel panel;
private:
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; BadumtsssProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BadumtsssEditor)
};
