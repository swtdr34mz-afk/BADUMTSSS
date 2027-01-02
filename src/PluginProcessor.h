/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
#pragma once
#include "Kits.h"
#include "SwtdMidiLearn.h"
#include "../common/SwtdStems.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace bdp {
/* four knobs for every drum, then what all share */
enum { LEVEL, TUNE, DAMP, SAG, PER_LANE };
enum Param { KIT = PER_LANE * bd::NL, AGE, ROOM, DRIVE, VOLUME, PROMILLE, OUTS, NPARAM };
inline int of(int lane, int what) { return lane * PER_LANE + what; }
struct Def { juce::String id, name; float lo, hi, def; };
Def def(int p);
juce::String shownAs(int p, float value);
inline bool isChoice(int p) { return p == KIT || p == AGE || p == OUTS; }
inline bool ofTheSound(int p) { return p != VOLUME && p != PROMILLE && p != OUTS; }      /* how loud, how drunk and where to belong to the piece */
int artOf(int note);          /* General MIDI drums; from 60 on what GM has no key for. -1: nothing */
int noteOf(int art);
}

class BadumtsssProcessor : public juce::AudioProcessor, public swtd::stems::Host, public swtd::MidiLearnHost, private juce::Thread
{
public:
    /* STEMS: every track as its own WAV, and the mix (common/SwtdStems.h) */
    swtd::stems::Job stemJob() override;
    void stemSetup(juce::AudioProcessor &copy, bool split) override;
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    BadumtsssProcessor();
    ~BadumtsssProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "BADUMTSSS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 5; }
    int getCurrentProgram() override { return whole(bdp::KIT); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < 5 ? bd::KITS[i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;

    juce::RangedAudioParameter *param(int p) const { return params[(size_t)p]; }
    float value(int p) const { return raw[(size_t)p]->load(); }
    int whole(int p) const { return juce::roundToInt(value(p)); }
    void put(int p, float v) { params[(size_t)p]->setValueNotifyingHost(params[(size_t)p]->convertTo0to1(v)); }

    void hit(int art, float vel) { pad[art].store(vel); }
    /* his groove: with the song while it runs, on its own while it stands still. A song that stops takes him along, he waits for it */
    void toggleGroove();
    bool grooves() const { return groove.load(); }
    bool waits() const { return groove.load() && !songRuns.load() && !alone.load(); }
    juce::File writeGroove(const juce::File &folder) const;      /* as a MIDI file, on the grid */
    float shownBpm() const { return songRuns.load() ? songBpm.load() : bd::GROOVES[whole(bdp::KIT)].bpm; }
    bool loading() const { return playing.load() != whole(bdp::KIT) || std::abs(playingRate.load() - rate.load()) > .5; }
    bool waitUntilLoaded(int ms);
    bd::Engine engine;

    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0; std::atomic<int> sel { bd::SNARE };
    juce::AudioProcessorValueTreeState apvts;
private:
    static BusesProperties buses();
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void run() override;                       /* the loader: unpacks the kit that is wanted, hands it over, puts the old one away */
    void takeOver();
    void handle(const juce::MidiMessage &, int at);
    juce::SharedResourcePointer<kits::Bank> bank;
    /* a kit on its way: 0 free, 1 ready for the engine, 2 the one that plays, 3 still ringing, 4 done with */
    struct Slot { std::shared_ptr<bd::Kit> kit; std::shared_ptr<const bd::RoomSpectra> room; std::atomic<int> state { 0 }; } slots[6];
    std::atomic<int> playing { -1 }, handed { -1 }; std::atomic<double> rate { 0 }, playingRate { 0 }; double handedRate = 0;
    std::array<juce::RangedAudioParameter *, bdp::NPARAM> params {}; std::array<std::atomic<float> *, bdp::NPARAM> raw {};
    std::atomic<float> pad[bd::NA]; std::atomic<bool> groove { false }, alone { false }, songRuns { false }; std::atomic<float> songBpm { 120 }; std::vector<float> spare;
    juce::CriticalSection nameLock; juce::String user;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BadumtsssProcessor)
};
