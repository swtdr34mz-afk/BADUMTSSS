/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
#include "../common/SwtdPicture.h"
#include "PluginEditor.h"
#include "BinaryData.h"
#include "ManualText.h"
#include "TipsText.h"
#include "UserPresets.h"
#include "WindowSize.h"
using namespace bdp;
using juce::Colour;

namespace bd_ui {
static const Colour INK(0xfff6f5f1), DIM(0xffa3a19b), NIGHT(0xff060606);
static double seconds() { return juce::Time::getMillisecondCounterHiRes() * .001; }

Knob::Knob(Panel &p, int s) : spot(s), panel(p) { setTitle(pen::SPOT[s].id); setMouseCursor(s == pen::H_AGE ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::UpDownResizeCursor); setRepaintsOnMouseActivity(false); }
bool Knob::hitTest(int x, int y) { return juce::Point<float>((float)x + .5f, (float)y + .5f).getDistanceFrom(getLocalBounds().toFloat().getCentre()) < (float)getWidth() * .5f; }
void Knob::mouseEnter(const juce::MouseEvent &) { panel.hover = spot; }
void Knob::mouseExit(const juce::MouseEvent &) { if (panel.hover == spot) panel.hover = pen::NONE; }
void Knob::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(panel.paramAt(spot)); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; } if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    if (spot == pen::H_AGE) { const float d = ((float)e.y - (float)getHeight() * .5f) / panel.scale(); const int now = panel.proc.whole(AGE), to = std::abs(d) < 9 ? (now + 1) % 3 : d < 0 ? 0 : 2; if (to != now) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->convertTo0to1((float)to)); } return; }
    held = panel.paramAt(spot); start = p->getValue(); open = true; grip.take(p); panel.drag = spot;
}
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return; auto *p = panel.proc.param(held); const float v = juce::jlimit(0.f, 1.f, start - (float)e.getDistanceFromDragStartY() / panel.scale() / (e.mods.isShiftDown() ? 900.f : 190.f)); if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); panel.drag = pen::NONE; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu() || spot == pen::H_AGE) return; const int q = panel.paramAt(spot); auto *p = panel.proc.param(q); const float to = q < KIT && q % PER_LANE == SAG ? bd::sagStart(panel.proc.whole(KIT), q / PER_LANE) : p->getDefaultValue(); swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); start = p->getValue();
}
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return; auto *p = panel.proc.param(panel.paramAt(spot)); const float v = juce::jlimit(0.f, 1.f, spot == pen::H_AGE ? p->getValue() - .5f * (float)juce::jlimit(-1, 1, s) : p->getValue() + (float)s * .02f); if (std::abs(v - p->getValue()) < 1e-6f) return; swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

/* ---- the two helpers, by the same hand */
static void round(juce::Graphics &g, juce::Rectangle<float> r, bool over) { const float s = r.getWidth() / 34; if (over) { g.setColour(INK.withAlpha(.16f)); g.fillEllipse(r.reduced(s)); } }
void Help::paint(juce::Graphics &g) { round(g, getLocalBounds().toFloat(), isMouseOver()); }
void Cup::paint(juce::Graphics &g) { round(g, getLocalBounds().toFloat(), isMouseOver()); }

Panel::Panel(BadumtsssProcessor &p) : proc(p)
{
    setOpaque(true); for (int i = 0; i < pen::KNOBS; i++) addAndMakeVisible(knobs.add(new Knob(*this, i))); help.withManual(kManual, "BADUMTSSS"); addAndMakeVisible(help); addAndMakeVisible(kofi);
    /* STEMS: every drum as its own WAV (common/SwtdStems.h); the pen writes the word, this is only the light under the mouse */
    stems.paintFn = [](juce::Graphics &g, juce::Rectangle<float> r, const juce::String &, bool, bool, bool over) { if (over) { g.setColour(INK.withAlpha(.16f)); g.fillRoundedRectangle(r, r.getHeight() * .4f); } }; addAndMakeVisible(stems);
    tag = juce::ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, (size_t)BinaryData::swtdr34mztag_pngSize);
    entry.setJustification(juce::Justification::centredLeft); entry.setInputRestrictions(20, juce::String::fromUTF8("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 \xc3\x84\xc3\x96\xc3\x9c\xc3\xa4\xc3\xb6\xc3\xbc.-_+&!'(),#%"));      /* what the pen can write */ entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", INK.withAlpha(.4f)); entry.setColour(juce::TextEditor::backgroundColourId, NIGHT); entry.setColour(juce::TextEditor::outlineColourId, DIM); entry.setColour(juce::TextEditor::focusedOutlineColourId, INK); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, INK.withAlpha(.3f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white); entry.setColour(juce::CaretComponent::caretColourId, INK);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; entry.onFocusLost = [this] { done(false); }; addChildComponent(entry);
    for (int a = 0; a < bd::NA; a++) heard[a] = proc.engine.heard[a].load() >> 9; began = seconds(); startTimerHz(60);
}
void Panel::resized()
{
    const float s = scale(); auto put = [s](juce::Component &c, float x, float y, float r) { const int d = juce::jmax(8, juce::roundToInt(2 * r * s)); c.setBounds(juce::roundToInt(x * s) - d / 2, juce::roundToInt(y * s) - d / 2, d, d); };
    for (auto *k : knobs) put(*k, pen::SPOT[k->spot].x, pen::SPOT[k->spot].y, pen::SPOT[k->spot].r + 8); put(kofi, 998, 42, 19); stems.setBounds(juce::Rectangle<float>(896 * s, 24 * s, 80 * s, 36 * s).toNearestInt()); put(help, 1052, 42, 19); entry.setBounds(juce::Rectangle<float>(60 * s, 22 * s, 230 * s, 36 * s).toNearestInt()); entry.setFont(juce::Font(juce::FontOptions(21 * s))); last = 0;
}
int Panel::paramAt(int i) const { const int l = proc.sel.load(); switch (i) { case pen::H_LEVEL: return of(l, LEVEL); case pen::H_TUNE: return of(l, TUNE); case pen::H_DAMP: return of(l, DAMP); case pen::H_SAG: return of(l, SAG); case pen::H_AGE: return AGE; case pen::H_ROOM: return ROOM; case pen::H_DRIVE: return DRIVE; case pen::H_VOLUME: return VOLUME; default: return PROMILLE; } }
pen::View Panel::view()
{
    pen::View v; const int k = proc.whole(KIT); for (int i = 0; i < pen::KNOBS; i++) { const int p = paramAt(i); v.knob[i] = i == pen::H_AGE ? proc.value(AGE) : proc.param(p)->getValue(); if (i == drag) v.says[i] = shownAs(p, proc.value(p)).toUpperCase().toStdString(); }
    for (int l = 0; l < bd::NL; l++) v.sag[l] = proc.value(of(l, SAG)); v.sel = proc.sel; v.kit = k; const auto u = proc.userName(); v.name = (u.isNotEmpty() ? u : juce::String(bd::KITS[k].name)).toStdString(); v.under = (says.isNotEmpty() ? says : u.isNotEmpty() ? "ON " + juce::String(bd::KITS[k].name) : "KIT " + juce::String(k + 1) + "/5").toStdString(); if (entry.isVisible()) v.name = " ";
    v.loading = proc.loading(); v.waits = proc.waits(); v.groove = proc.grooves() && !v.waits; v.at = proc.engine.groovePos.load(); if (v.at < 0) v.groove = false; v.bpm = proc.shownBpm(); v.hover = hover; v.drag = drag; v.promille = proc.value(PROMILLE); return v;
}
double Panel::pixels() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale; return juce::jlimit(.3, 3., scale() * screen * (double)juce::jmax(.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void Panel::listen(double t)
{
    for (int a = 0; a < bd::NA; a++) { const uint32_t h = proc.engine.heard[a].load(); if (h >> 9 == heard[a]) continue; heard[a] = h >> 9; band.show(a, (float)(h & 255) / 255.f, (h & 256) != 0, t); }
}
void Panel::frame(double t, float dt)
{
    const double k = pixels(); const int w = juce::jmax(16, juce::roundToInt(W * k)), h = juce::jmax(16, juce::roundToInt(H * k)); if (canvas.getWidth() != w || canvas.getHeight() != h) canvas = swtd::picture(juce::Image::ARGB, w, h, false);
    const double t0 = juce::Time::getMillisecondCounterHiRes(); { const auto v = view(); juce::Image::BitmapData b(canvas, juce::Image::BitmapData::writeOnly); band.p.ink.begin(reinterpret_cast<uint32_t *>(b.data), w, h, b.lineStride / 4, (float)w / (float)W, pen::BG); band.draw(v, t, dt); band.stems = stems.word().toStdString(); band.helpers(); } cost += (juce::Time::getMillisecondCounterHiRes() - t0 - cost) * .1; repaint();
}
void Panel::timerCallback()
{
    if (!isShowing()) return; const double t = seconds() - began; listen(t); if (says.isNotEmpty() && t > note) says = {}; const auto v = view(); const double gap = t - last, want = band.busy(t, v) ? (cost > 9.5 ? .030 : .014) : band.sleeps() ? .2 : .125; if (gap < want && last > 0) return; const float dt = (float)juce::jlimit(.001, .2, last > 0 ? gap : .016); last = t; frame(t, dt);
}
void Panel::paint(juce::Graphics &g)
{
    if (!canvas.isValid()) { frame(seconds() - began, .016f); if (!canvas.isValid()) { g.fillAll(NIGHT); return; } } g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.drawImage(canvas, getLocalBounds().toFloat());
    /* the maker's tag, printed, not drawn */
    const float s = scale(); const int tw = juce::jmax(8, juce::roundToInt(108 * pixels())); if (tag.isValid() && tagSmall.getWidth() != tw) { auto t = tag; while (t.getWidth() > 2 * tw) t = t.rescaled(t.getWidth() / 2, juce::jmax(2, t.getHeight() / 2), juce::Graphics::highResamplingQuality); tagSmall = t.rescaled(tw, juce::jmax(2, tw * tag.getHeight() / tag.getWidth()), juce::Graphics::highResamplingQuality); }
    if (tagSmall.isValid()) { g.setOpacity(.72f); g.drawImage(tagSmall, juce::Rectangle<float>(966 * s, 577 * s, 108 * s, 12.84f * s)); }
}
void Panel::mouseMove(const juce::MouseEvent &e) { const float s = scale(); const auto u = band.under((float)e.x / s, (float)e.y / s, view()); hover = u.hot; setMouseCursor(u.hot == pen::NONE ? juce::MouseCursor::NormalCursor : juce::MouseCursor::PointingHandCursor); }
juce::String Panel::labelAt(juce::Point<int> q) const { const float s = scale(); const auto u = band.under((float)q.x / s, (float)q.y / s, const_cast<Panel *>(this)->view()); return u.hot == pen::H_PLAY ? "GROOVE" : u.hot >= pen::H_PREV && u.hot <= pen::H_NAME ? "THE KIT" : u.hot >= pen::H_LANE ? "THE DRUMS" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const float s = scale(), x = (float)e.x / s, y = (float)e.y / s; const auto u = band.under(x, y, view()); wordHeld = false; if (entry.isVisible()) done(true); if (e.mods.isPopupMenu() && u.hot != pen::H_NAME) return; last = 0;
    if (u.hot == pen::H_PLAY) { if (x > 95) wordHeld = true; else proc.toggleGroove(); }
    else if (u.hot == pen::H_PREV) step(-1); else if (u.hot == pen::H_NEXT) step(1); else if (u.hot == pen::H_NAME) menu();
    else if (u.art >= 0) { proc.sel = bd::LANE_OF[u.art]; proc.hit(u.art, e.mods.isShiftDown() ? .40f : .86f + .06f * juce::Random::getSystemRandom().nextFloat()); band.wake(seconds() - began); }
}
/* the word GROOVE is the groove: into the song with it */
void Panel::mouseDrag(const juce::MouseEvent &e)
{
    if (!wordHeld || e.getDistanceFromDragStart() < 10) return; wordHeld = false; const auto f = proc.writeGroove(juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("BADUMTSSS")); if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
}
void Panel::mouseUp(const juce::MouseEvent &) { if (wordHeld) proc.toggleGroove(); wordHeld = false; }
/* the row: the five kits, then the player's own */
void Panel::step(int d) { const auto own = userpresets::names(); const int n = 5 + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? 5 + own.indexOf(u) : proc.whole(KIT), to = (at + d + n) % n; swtd::gestureTouch(this, proc.param(KIT)); if (to < 5) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - 5]); }
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.toFront(false); entry.grabKeyboardFocus(); }
void Panel::done(bool keep) { if (!entry.isVisible()) return; const auto t = entry.getText(); entry.setVisible(false); if (keep && t.trim().isNotEmpty()) { says = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; note = seconds() - began + 1.5; } }
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, MIDI, MIX, SPLIT, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m, o; for (int i = 0; i < 5; i++) m.addItem(FACTORY + i, bd::KITS[i].name, true, u.isEmpty() && i == proc.whole(KIT)); if (!own.isEmpty()) { m.addSectionHeader("YOUR KITS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    m.addSeparator(); o.addItem(MIX, "MIX: all drums in one", true, proc.whole(OUTS) == 0); o.addItem(SPLIT, "SPLIT: every drum its own output", true, proc.whole(OUTS) == 1); m.addSubMenu("OUTPUTS", o); m.addItem(MIDI, "Groove as a MIDI file");
    const float s = scale(); juce::Component::SafePointer<Panel> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<float>(36 * s, 22 * s, 160 * s, 58 * s).toNearestInt())), [me, own, u](int r) {
        if (me == nullptr || r == 0) return; auto &p = me->proc; auto say = [&](const juce::String &t) { me->says = t; me->note = seconds() - me->began + 1.5; };
        if (r >= FACTORY) swtd::gestureTouch(me, p.param(KIT)); if (r >= OWN) userpresets::load(p, own[r - OWN]); else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY); else if (r == ASK) me->askName(); else if (r == OVER) say(userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED");
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setUserName({}); say("DELETED"); } else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); } else if (r == MIX || r == SPLIT) { swtd::gestureTouch(me, p.param(OUTS)); p.put(OUTS, r == SPLIT ? 1.f : 0.f); }
        else if (r == MIDI) { const auto f = p.writeGroove(swtd::folder::of("BADUMTSSS").getChildFile("Grooves")); if (f.existsAsFile()) f.revealToUser(); else say("NOT SAVED"); } });
}
}

BadumtsssEditor::BadumtsssEditor(BadumtsssProcessor &p) : AudioProcessorEditor(p), panel(p), proc(p)
{
    constexpr int W = bd_ui::Panel::W, H = bd_ui::Panel::H; addAndMakeVisible(panel); setResizable(true, true); setResizeLimits(W * 45 / 100, H * 45 / 100, W * 5 / 2, H * 5 / 2); getConstrainer()->setFixedAspectRatio((double)W / H);
    const bool kept = proc.uiScale > .1; double s = kept ? proc.uiScale : winsize::last(0); if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > .1 ? .92 : .70, most = juce::jmin(a.getWidth() * part / W, a.getHeight() * part / H); s = s > .1 ? juce::jmin(s, most) : juce::jmin(1., most); } if (s <= .1) s = .8;
    s = juce::jlimit(.45, 2.5, s); setSize(juce::roundToInt(W * s), juce::roundToInt(H * s)); ready = true;
    tips = std::make_unique<swtd::Tips>(this, "badumtsss", kTips); tips->setFinder([this](juce::Component &c, juce::Point<int> at) { swtd::Found f; if (auto *k = dynamic_cast<bd_ui::Knob *>(&c)) { f.param = proc.param(panel.paramAt(k->spot)); f.label = pen::SPOT[k->spot].id; } else if (&c == &panel) f.label = panel.labelAt(at); return f; }); values = std::make_unique<swtd::ValueEntry>(this, *tips);
}
BadumtsssEditor::~BadumtsssEditor() { if (proc.uiScale > .1) winsize::remember(proc.uiScale); }
void BadumtsssEditor::resized() { panel.setBounds(getLocalBounds()); if (ready) proc.uiScale = (double)getWidth() / bd_ui::Panel::W; }
