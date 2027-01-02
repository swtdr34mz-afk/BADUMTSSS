/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace bdp;

Def bdp::def(int p)
{
    if (p < KIT) {
        const int l = p / PER_LANE, w = p % PER_LANE; static const char *id[] { "level", "tune", "damp", "sag" }, *nm[] { "level", "tune", "damp", "sag" }; const juce::String i = juce::String(bd::LANE_ID[l]) + "_" + id[w], n = juce::String(bd::LANE_NAME[l]).toLowerCase() + " " + nm[w];
        return w == LEVEL ? Def { i, n, 0, 1, .75f } : w == TUNE ? Def { i, n, -7, 7, 0 } : w == DAMP ? Def { i, n, 0, 1, 0 } : Def { i, n, 0, 1, bd::sagStart(0, l) };
    }
    switch (p) { case KIT: return { "kit", "kit", 0, 4, 0 }; case AGE: return { "age", "age", 0, 2, 1 }; case ROOM: return { "room", "room", 0, 1, .4f }; case DRIVE: return { "haudrauf", "haudrauf", 0, 1, .2f }; case VOLUME: return { "volume", "volume", -36, 12, 0 }; case PROMILLE: return { "promille", "promille", 0, 3, 1 }; default: return { "outs", "outputs", 0, 1, 0 }; }
}
static float levelGain(float v) { return (v / .75f) * (v / .75f); }
juce::String bdp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v); auto db = [](float x) { return (x > .05f ? "+" : "") + juce::String(std::abs(x) < .05f ? 0.f : x, 1) + " dB"; };
    if (p < KIT) { const int w = p % PER_LANE; if (w == LEVEL) return v < .01f ? "OFF" : db(juce::Decibels::gainToDecibels(levelGain(v))); if (w == TUNE) return (v > .05f ? "+" : "") + juce::String(std::abs(v) < .05f ? 0.f : v, 1); return juce::String(juce::roundToInt(v * 100)); }
    switch (p) { case KIT: return bd::KITS[juce::jlimit(0, 4, i)].name; case AGE: return i <= 0 ? "NEW" : i == 1 ? "OLD" : "DEAD"; case VOLUME: return v < -35.9f ? "OFF" : db(v); case PROMILLE: return juce::String(v, 1) + juce::String::fromUTF8(" \xe2\x80\xb0"); case OUTS: return i ? "SPLIT" : "MIX"; default: return juce::String(juce::roundToInt(v * 100)); }
}
int bdp::artOf(int n)
{
    using namespace bd;
    switch (n) {
        case 35: case 36: return A_KICK; case 38: return A_SNARE; case 37: return A_STICK; case 39: case 40: return A_RIM; case 41: return A_T18; case 43: return A_T16; case 45: case 47: return A_T15; case 48: case 50: return A_T14; case 42: return A_HAT; case 44: return A_HATF; case 46: return A_HATO;
        case 49: case 55: case 57: return A_CRASH; case 51: case 59: return A_RIDE; case 53: return A_BELL; case 52: return A_CHINA; case 54: case 60: return A_HATC; default: return -1; }
}
int bdp::noteOf(int a) { static const int n[bd::NA] { 36, 38, 40, 37, 42, 60, 46, 44, 50, 47, 43, 41, 49, 51, 53, 52 }; return n[a]; }

juce::AudioProcessor::BusesProperties BadumtsssProcessor::buses()
{
    auto b = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true);
    for (int l = 0; l < bd::NL; l++) { auto n = juce::String(bd::LANE_NAME[l]).toLowerCase(); b = b.withOutput(n.substring(0, 1).toUpperCase() + n.substring(1), juce::AudioChannelSet::stereo(), false); }
    return b.withOutput("Room", juce::AudioChannelSet::stereo(), false);
}
juce::AudioProcessorValueTreeState::ParameterLayout BadumtsssProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        const auto d = def(p); const juce::ParameterID id { d.id, 1 };
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, d.name, a, (int)d.def)); continue; }
        const bool plain = p == VOLUME || p == PROMILLE || (p < KIT && p % PER_LANE == TUNE), level = p < KIT && p % PER_LANE == LEVEL;
        l.add(std::make_unique<juce::AudioParameterFloat>(id, d.name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([plain, level](const juce::String &t) { const float v = t.getFloatValue(); return plain ? v : level ? .75f * std::sqrt(juce::Decibels::decibelsToGain(v)) : v * .01f; })));
    }
    return l;
}
BadumtsssProcessor::BadumtsssProcessor() : AudioProcessor(buses()), Thread("BADUMTSSS kits"), apvts(*this, nullptr, "BADUMTSSS", layout())
{
    for (int p = 0; p < NPARAM; p++) { const auto id = def(p).id; params[(size_t)p] = apvts.getParameter(id); raw[(size_t)p] = apvts.getRawParameterValue(id); } for (auto &x : pad) x = 0;
}
BadumtsssProcessor::~BadumtsssProcessor() { stopThread(8000); }
bool BadumtsssProcessor::isBusesLayoutSupported(const BusesLayout &l) const
{
    const auto m = l.getMainOutputChannelSet(); if (m != juce::AudioChannelSet::mono() && m != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (!l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false; return l.inputBuses.isEmpty() || l.getMainInputChannelSet().isDisabled();
}
void BadumtsssProcessor::prepareToPlay(double sr, int block)
{
    engine.prepare(sr); rate = sr; spare.assign((size_t)juce::jmax(2048, block), 0.f); if (!isThreadRunning()) startThread(); notify();
}
/* ---- the loader */
void BadumtsssProcessor::run()
{
    while (!threadShouldExit()) {
        for (auto &s : slots) if (s.state.load() == 4) { s.kit.reset(); s.room.reset(); s.state = 0; }
        const int want = juce::jlimit(0, 4, whole(KIT)); const double sr = rate.load(); if (sr <= 0 || (handed.load() == want && handedRate == sr)) { wait(60); continue; }
        auto kit = bank->kit(want); auto room = bank->room(want, sr); const bool first = handed.load() < 0; auto stop = [&] { return threadShouldExit() || (!first && whole(KIT) != want); };
        auto give = [&] { for (;;) { for (auto &s : slots) { int ready = 1; if (s.state.compare_exchange_strong(ready, 5)) { s.kit = kit; s.room = room; s.state = 1; return; } } for (auto &s : slots) if (s.state.load() == 0) { s.kit = kit; s.room = room; s.state = 1; return; } if (threadShouldExit()) return; for (auto &s : slots) if (s.state.load() == 4) { s.kit.reset(); s.room.reset(); s.state = 0; } wait(20); } };
        if (first) { give(); handed = want; handedRate = sr; }      /* nothing sounds yet: play what is there while the rest is unpacked */
        bank->fill(*kit, stop); if (threadShouldExit()) return; if (!kit->whole.load()) { if (first) handed = -2; continue; }
        if (!first) { give(); handed = want; handedRate = sr; } playingRate = sr; playing = want;
    }
}
/* the audio side: a new kit, and which of the old ones nobody hears any more */
void BadumtsssProcessor::takeOver()
{
    for (auto &s : slots) { int ready = 1; if (s.state.compare_exchange_strong(ready, 5)) { for (auto &o : slots) if (o.state.load() == 2) o.state = 3; engine.use(s.kit.get(), s.room.get()); s.state = 2; } }
    for (auto &s : slots) if (s.state.load() == 3 && !engine.uses(s.room.get())) { bool other = false; for (auto &o : slots) other = other || (&o != &s && o.state.load() == 2 && o.kit == s.kit); if (other || !engine.uses(s.kit.get())) s.state = 4; }
}
bool BadumtsssProcessor::waitUntilLoaded(int ms) { for (int i = 0; i < ms / 5; i++) { if (!loading()) return true; juce::Thread::sleep(5); } return !loading(); }

void BadumtsssProcessor::handle(const juce::MidiMessage &m, int at)
{
    if (m.isNoteOn()) {
        bd::Engine::Place where; const auto &s = engine.song; if (s.runs) { const double x = s.steps + at * s.rate; where = { true, (int)(((long long)std::floor(x + .5) % 32 + 32) % 32), 1 / (s.rate * getSampleRate()), m.getVelocity() < 26, false }; }
        engine.strike(artOf(m.getNoteNumber()), m.getFloatVelocity(), at, where);
    }
    else if (m.isAftertouch()) { const int a = artOf(m.getNoteNumber()); if (m.getAfterTouchValue() > 40 && a >= 0 && bd::LANE_OF[a] >= bd::CRASH) engine.choke(bd::LANE_OF[a]); }      /* a hand on the cymbal */
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.hush();
}
void BadumtsssProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0 || rate.load() <= 0) return;
    if (isNonRealtime() && loading()) { if (!isThreadRunning()) startThread(); waitUntilLoaded(20000); } takeOver();
    auto &k = engine.k; for (int l = 0; l < bd::NL; l++) { k.level[l] = levelGain(value(of(l, LEVEL))); k.tune[l] = value(of(l, TUNE)); k.damp[l] = value(of(l, DAMP)); k.sag[l] = value(of(l, SAG)); }
    k.age = whole(AGE); k.room = value(ROOM); k.drive = value(DRIVE); k.promille = value(PROMILLE); k.vol = value(VOLUME) < -35.9f ? -100.f : value(VOLUME);
    auto &s = engine.song; s.runs = false; if (auto *h = getPlayHead()) if (auto at = h->getPosition()) { const double bpm = juce::jlimit(20., 400., at->getBpm().orFallback(120.)); s.runs = at->getIsPlaying() && at->getPpqPosition().hasValue(); s.steps = at->getPpqPosition().orFallback(0.) * 4; s.rate = bpm / 15 / getSampleRate(); songBpm = (float)bpm; }
    songRuns = s.runs; if (s.runs) alone = false; engine.setGroove(groove.load() && (s.runs || alone.load()));
    for (int a = 0; a < bd::NA; a++) if (const float v = pad[a].exchange(0.f); v > 0) engine.strike(a, v, 0, {});
    for (const auto meta : midi) { if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, false)) handle(m, juce::jlimit(0, n - 1, meta.samplePosition)); }
    float *outs[2 * (bd::NL + 1)] {}; bool any = false; if (whole(OUTS) == 1) for (int i = 0; i <= bd::NL; i++) if (auto *b = getBus(false, i + 1); b != nullptr && b->isEnabled()) { const int c = getChannelIndexInProcessBlockBuffer(false, i + 1, 0); if (c >= 0 && c + 1 < buf.getNumChannels()) { outs[2 * i] = buf.getWritePointer(c); outs[2 * i + 1] = buf.getWritePointer(c + 1); any = true; } }
    if (getMainBusNumOutputChannels() >= 2) engine.run(buf.getWritePointer(0), buf.getWritePointer(1), n, any ? outs : nullptr);
    else for (int at = 0; at < n;) { const int c = juce::jmin(n - at, (int)spare.size()); auto *L = buf.getWritePointer(0, at); engine.run(L, spare.data(), c, any ? outs : nullptr); for (int i = 0; i < c; i++) L[i] = .5f * (L[i] + spare[(size_t)i]); s.steps += c * s.rate; at += c; }
}
void BadumtsssProcessor::toggleGroove() { if (groove.load()) { groove = false; alone = false; } else { alone = !songRuns.load(); groove = true; } }
juce::File BadumtsssProcessor::writeGroove(const juce::File &folder) const
{
    const int k = whole(KIT); const auto &g = bd::GROOVES[k]; juce::MidiMessageSequence t; const int T = 960, st = T / 4; t.addEvent(juce::MidiMessage::tempoMetaEvent((int)(60000000 / g.bpm))); t.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4));
    for (int b = 0; b < g.bars; b++) for (auto &r : g.bar[b].rows) if (r.steps) for (int i = 0; i < 16; i++) if (const float v = bd::velocityOf(r.steps[i]); v > 0) { const int n = noteOf(r.art), at = (b * 16 + i) * st; auto on = juce::MidiMessage::noteOn(10, n, v); on.setTimeStamp(at); auto off = juce::MidiMessage::noteOff(10, n); off.setTimeStamp(at + st / 2); t.addEvent(on); t.addEvent(off); }
    auto end = juce::MidiMessage::endOfTrack(); end.setTimeStamp(g.bars * 16 * st); t.addEvent(end); t.sort(); t.updateMatchedPairs(); juce::MidiFile f; f.setTicksPerQuarterNote(T); f.addTrack(t);
    if (!folder.createDirectory()) return {}; auto file = folder.getChildFile("BADUMTSSS " + juce::String(bd::KITS[k].name) + " " + juce::String(juce::roundToInt(g.bpm)) + ".mid"); file.deleteFile(); juce::FileOutputStream o(file); return o.openedOk() && f.writeTo(o) ? file : juce::File();
}
/* a kit brings its own SAG and has its other drum knobs at rest; AGE, ROOM and the rest stay where they are */
void BadumtsssProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= 5) return; put(KIT, (float)i); for (int l = 0; l < bd::NL; l++) { put(of(l, LEVEL), .75f); put(of(l, TUNE), 0); put(of(l, DAMP), 0); put(of(l, SAG), bd::sagStart(i, l)); } setUserName({}); notify();
}
void BadumtsssProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("sel", sel.load(), nullptr); st.setProperty("user", userName(), nullptr); st.setProperty("groove", groove.load(), nullptr); midiLearn.save(st, *this); if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void BadumtsssProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); sel = juce::jlimit(0, bd::NL - 1, (int)t.getProperty("sel", (int)bd::SNARE)); setUserName(t.getProperty("user", "").toString()); groove = (bool)t.getProperty("groove", false); alone = false; midiLearn.load(t, *this); apvts.replaceState(t); notify(); }
}
juce::AudioProcessorEditor *BadumtsssProcessor::createEditor() { return new BadumtsssEditor(*this); }
/* ---------------------------------------------------------------------------------------- the stems --- */
swtd::stems::Job BadumtsssProcessor::stemJob()
{
    swtd::stems::Job j;
    const int k = whole(KIT);
    const auto &g = bd::GROOVES[k];
    j.product = "BADUMTSSS";
    j.name = bd::KITS[k].name;
    j.bpm = songRuns.load() ? (double)songBpm.load() : (double)g.bpm;
    j.beats = g.bars * 4.0;
    return j;
}

void BadumtsssProcessor::stemSetup(juce::AudioProcessor &copy, bool split)
{
    auto &c = static_cast<BadumtsssProcessor &>(copy);
    c.groove = true;
    c.put(OUTS, split ? 1.0f : 0.0f);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new BadumtsssProcessor(); }
