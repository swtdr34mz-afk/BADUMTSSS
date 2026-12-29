/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The plugin without a DAW.  bd_test            the tests
 *                            bd_test shots      also writes the panel as pictures (shots/)
 *                            bd_test OUT.wav KIT SECONDS [id=value ...]   renders his groove */
#include "../src/PluginEditor.h"
#include "../src/UserPresets.h"
#include "../src/WindowSize.h"
#include <cstdio>
static int bad = 0;
static void say(bool ok, const juce::String &t) { std::printf("%s  %s\n", ok ? "ok  " : "FAIL", t.toRawUTF8()); std::fflush(stdout); if (!ok) bad++; }
struct Host : juce::AudioPlayHead { bool runs = false; double ppq = 0, bpm = 120; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(bpm); i.setPpqPosition(ppq); i.setIsPlaying(runs); return i; } };
struct Rig
{
    BadumtsssProcessor p; Host host; juce::AudioBuffer<float> b; juce::MidiBuffer m; double sr; int block; std::vector<float> L, R; float peak = 0; bool finite = true;
    explicit Rig(double rate = 48000, int n = 256, bool buses = false) : sr(rate), block(n) { if (buses) p.enableAllBuses(); p.setPlayHead(&host); p.setRateAndBufferSizeDetails(sr, n); p.prepareToPlay(sr, n); b.setSize(juce::jmax(2, p.getTotalNumOutputChannels()), n); p.waitUntilLoaded(60000); }
    void one() { p.processBlock(b, m); m.clear(); if (host.runs) host.ppq += block / sr * host.bpm / 60; for (int i = 0; i < block; i++) { const float x = b.getSample(0, i), y = b.getSample(1, i); finite = finite && std::isfinite(x) && std::isfinite(y); peak = juce::jmax(peak, std::abs(x), std::abs(y)); L.push_back(x); R.push_back(y); } }
    void run(double s) { for (int i = 0; i < (int)(s * sr / block); i++) one(); }
    void note(int n, float v, int at = 0) { m.addEvent(juce::MidiMessage::noteOn(10, n, v), at); }
    void kit(int k) { p.setCurrentProgram(k); one(); p.waitUntilLoaded(60000); one(); }
    float rms(double from, double to) const { double s = 0; const auto a = (size_t)(from * sr), e = juce::jmin(L.size(), (size_t)(to * sr)); for (auto i = a; i < e; i++) s += L[i] * L[i] + R[i] * R[i]; return e > a ? (float)(10 * std::log10(s / (2. * (double)(e - a)) + 1e-14)) : -140; }
    void clear() { L.clear(); R.clear(); peak = 0; }
    uint32_t heard(int a) const { return p.engine.heard[a].load() >> 9; }
};
static void png(const juce::Image &i, const juce::String &name) { auto f = juce::File::getCurrentWorkingDirectory().getChildFile("shots").getChildFile(name + ".png"); f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(i, o); }
/* the editor after `s` seconds of playing, painted at `scale` */
static juce::Image look(Rig &r, double s, float scale = 1, std::function<void(BadumtsssEditor &)> with = {})
{
    std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); auto *b = dynamic_cast<BadumtsssEditor *>(e.get()); e->setSize(juce::roundToInt(1100 * scale), juce::roundToInt(760 * scale)); if (with) with(*b); for (auto *q : e->getChildren()) if (dynamic_cast<juce::ResizableCornerComponent *>(q)) q->setVisible(false); double t = 5; for (double q = 0; q < s; q += .03) { r.run(.03); for (int a = 0; a < bd::NA; a++) { static uint32_t seen[bd::NA] {}; const uint32_t h = r.p.engine.heard[a].load(); if (h >> 9 != seen[a]) { seen[a] = h >> 9; b->panel.band.show(a, (float)(h & 255) / 255.f, (h & 256) != 0, t); } } b->panel.band.wake(t); b->panel.frame(t, .03f); t += .03; } return e->createComponentSnapshot(e->getLocalBounds(), true, 1);
}
int main(int c, char **v)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (c > 3) {
        Rig r(48000, 256); int k = 0; for (int i = 0; i < 5; i++) if (juce::String(v[2]) == bd::KITS[i].name) k = i; r.kit(k); for (int i = 4; i < c; i++) { const juce::String s(v[i]); for (int p = 0; p < bdp::NPARAM; p++) if (bdp::def(p).id == s.upToFirstOccurrenceOf("=", false, false)) r.p.put(p, s.fromFirstOccurrenceOf("=", false, false).getFloatValue()); }
        r.p.toggleGroove(); r.clear(); r.run(juce::String(v[3]).getDoubleValue()); juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(v[1]); f.deleteFile(); std::unique_ptr<juce::AudioFormatWriter> w(juce::WavAudioFormat().createWriterFor(new juce::FileOutputStream(f), r.sr, 2, 24, {}, 0)); const float *ch[2] { r.L.data(), r.R.data() }; w->writeFromFloatArrays(ch, 2, (int)r.L.size()); return 0;
    }
    {   /* the load of a kit, the start values */
        const double t0 = juce::Time::getMillisecondCounterHiRes(); Rig r; const double ms = juce::Time::getMillisecondCounterHiRes() - t0; say(!r.p.loading(), "a kit is there after " + juce::String(juce::roundToInt(ms)) + " ms");
        bool good = true; for (int l = 0; l < bd::NL; l++) good = good && std::abs(r.p.value(bdp::of(l, bdp::SAG)) - bd::sagStart(0, l)) < 1e-4f; say(good && r.p.whole(bdp::AGE) == 1 && std::abs(r.p.value(bdp::PROMILLE) - 1) < 1e-4f, "just opened: DRY with its SAG, AGE OLD, PROMILLE 1.0");
        r.run(1); say(r.peak < 1e-5f, "nothing played: silence");
        juce::StringArray dead; for (int n = 30; n < 70; n++) if (const int a = bdp::artOf(n); a >= 0) { const uint32_t h = r.heard(a); r.clear(); r.note(n, .7f); r.run(.12); if (r.peak < .01f || (r.heard(a) == h && a != bd::A_HAT)) dead.add(juce::String(n)); r.run(.4); } say(dead.isEmpty(), "every drum note sounds" + (dead.isEmpty() ? juce::String() : ": not " + dead.joinIntoString(" ")));
        bool round = true; for (int a = 0; a < bd::NA; a++) round = round && bdp::artOf(bdp::noteOf(a)) == a; say(round, "the groove's MIDI notes come back as the same strokes");
    }
    {   /* a stroke is there at once: SAG and PROMILLE 0 */
        Rig r; for (int l = 0; l < bd::NL; l++) r.p.put(bdp::of(l, bdp::SAG), 0); r.p.put(bdp::PROMILLE, 0); r.run(.2); r.clear(); r.note(36, 1, 100); r.run(.1); size_t i = 0; while (i < r.L.size() && std::abs(r.L[i]) < .02f) i++; say((double)(i - 100) / r.sr < .006, "a sober kick without SAG comes after " + juce::String((double)(i - 100) / r.sr * 1000, 1) + " ms");
        Rig q; q.run(.2); q.clear(); q.note(36, 1, 100); q.run(.1); size_t j = 0; while (j < q.L.size() && std::abs(q.L[j]) < .02f) j++; say((double)(j - 100) / q.sr < .015, "as it opens it comes after " + juce::String((double)(j - 100) / q.sr * 1000, 1) + " ms");
    }
    {   /* everything at its loudest, in every kit and state: finite, and never above the ceiling */
        float most = 0; bool fin = true; juce::Random d(3); for (int k = 0; k < 5; k++) { Rig r(k % 2 ? 44100 : 48000, k == 3 ? 37 : 256); r.kit(k); r.p.put(bdp::VOLUME, 12); r.p.put(bdp::ROOM, 1); r.p.put(bdp::DRIVE, 1); r.p.put(bdp::PROMILLE, 3); for (int l = 0; l < bd::NL; l++) { r.p.put(bdp::of(l, bdp::LEVEL), 1); r.p.put(bdp::of(l, bdp::SAG), 1); } for (int i = 0; i < 90; i++) { if (i % 30 == 0) r.p.put(bdp::AGE, (float)(i / 30)); for (int n = 35; n < 61; n++) if (d.nextFloat() < .3f) r.note(n, d.nextFloat()); r.run(.03); } most = juce::jmax(most, r.peak); fin = fin && r.finite; }
        say(fin && most <= .9665f, "all knobs up, notes like hail: finite, peak " + juce::String(juce::Decibels::gainToDecibels(most), 2) + " dBFS");
        for (double sr : { 22050., 44100., 88200., 96000., 192000. }) { Rig r(sr, 128); r.p.toggleGroove(); r.run(1.5); say(r.finite && r.rms(.2, 1.5) > -30, juce::String(juce::roundToInt(sr)) + " Hz: " + juce::String(r.rms(.2, 1.5), 1) + " dB"); }
    }
    {   /* the groove and the song */
        Rig r; r.p.toggleGroove(); r.run(1); say(r.rms(0, 1) > -30, "GROOVE: he plays while the song stands still"); r.p.toggleGroove(); r.run(4); r.clear(); r.run(1); say(r.peak < 1e-4f, "... and stops");
        r.host.runs = true; r.host.ppq = 0; r.host.bpm = 100; r.p.toggleGroove(); r.clear(); const uint32_t k0 = r.heard(bd::A_KICK), s0 = r.heard(bd::A_SNARE); r.run(4 * 60. / 100 * 8 - .02); const int kicks = (int)(r.heard(bd::A_KICK) - k0), sn = (int)(r.heard(bd::A_SNARE) - s0); int wk = 0, ws = 0; for (int b = 0; b < 8; b++) for (auto &row : bd::G_DRY[b].rows) if (row.steps) for (int i = 0; i < 16; i++) if (row.steps[i] != '.') { wk += row.art == bd::A_KICK; ws += row.art == bd::A_SNARE; }
        say(std::abs(kicks - wk) <= 1 && std::abs(sn - ws) <= 1, "he follows the song: " + juce::String(kicks) + " of " + juce::String(wk) + " kicks, " + juce::String(sn) + " of " + juce::String(ws) + " snares in eight bars"); r.host.runs = false; r.run(3); r.clear(); r.run(1); say(r.peak < 1e-4f && r.p.waits(), "the song stops: he stops too and waits"); r.host.runs = true; r.run(1); say(r.peak > .05f, "the song goes on: so does he");
        r.host.ppq = 8; const uint32_t c0 = r.heard(bd::A_CRASH); r.host.ppq = 0; r.run(.2); say(r.heard(bd::A_CRASH) == c0 + 1, "a jump back to the start: one crash");
    }
    {   /* PROMILLE on straight notes of the song: when they really sound */
        for (float x : { 0.f, 1.f, 3.f }) { Rig r(48000, 64); for (int l = 0; l < bd::NL; l++) r.p.put(bdp::of(l, bdp::SAG), 0); r.p.put(bdp::PROMILLE, x); r.host.bpm = 88; r.host.runs = true; r.run(.1); r.host.ppq = 0; std::vector<double> late[3]; const double step = 60 / 88. / 4; uint32_t h[3] { r.heard(bd::A_KICK), r.heard(bd::A_SNARE), r.heard(bd::A_HAT) }; const int art[3] { bd::A_KICK, bd::A_SNARE, bd::A_HAT }, note[3] { 36, 38, 42 }; double t = 0, sent[3] { -1, -1, -1 }; int next = 0;
            for (int i = 0; i < (int)(16 * step * 4 * 48000 / 64); i++) { while (next * step < t + 64 / 48000. && next < 64) { const int at = juce::jmax(0, (int)((next * step - t) * 48000)), s = next % 16; auto go = [&](int w, float vel) { r.note(note[w], vel, at); sent[w] = next * step; }; if (s % 2 == 0) go(2, .5f); if (s == 4 || s == 12) go(1, .9f); if (s == 0 || s == 7 || s == 10) go(0, .9f); next++; } r.one(); t += 64 / 48000.; for (int w = 0; w < 3; w++) if (const uint32_t n = r.heard(art[w]); n != h[w]) { h[w] = n; late[w].push_back((t - sent[w]) * 1000); } }
            auto mean = [](const std::vector<double> &q) { double s = 0; for (double a : q) s += a; return q.empty() ? -1 : s / (double)q.size(); }; const double k = mean(late[0]), s = mean(late[1]), hh = mean(late[2]); const juce::String t2 = "PROMILLE " + juce::String(x, 1) + ": kick " + juce::String(juce::roundToInt(k)) + ", snare " + juce::String(juce::roundToInt(s)) + ", hats " + juce::String(juce::roundToInt(hh)) + " ms behind the grid"; say(x == 0 ? k < 3 && s < 3 && hh < 3 : s < hh && hh < k, t2); }
    }
    {   /* a hand on a pad, the song standing still: PROMILLE leaves it alone */
        auto when = [](float x) { Rig r(48000, 64); r.p.put(bdp::PROMILLE, x); for (int l = 0; l < bd::NL; l++) r.p.put(bdp::of(l, bdp::SAG), 0); r.run(.1); double most = 0; int strokes = 0; for (int i = 0; i < 40; i++) { const uint32_t h = r.heard(bd::A_SNARE); r.clear(); r.note(38, .9f); double t = 0; while (r.heard(bd::A_SNARE) == h && t < .2) { r.one(); t += 64 / 48000.; } most = juce::jmax(most, t); r.run(.08); strokes += (int)(r.heard(bd::A_SNARE) - h); } return std::make_pair(most, strokes); };
        const auto q = when(3); say(q.first < .003 && q.second == 40, "PROMILLE 3.0, played by hand: 40 strokes, " + juce::String(q.second) + " heard, at once");
    }
    {   /* the big room rings as long at every rate, and an export at another rate waits for its room */
        float len[3]; int i = 0; for (double sr : { 48000., 96000., 192000. }) { Rig r(sr, 512); r.kit(1); r.p.put(bdp::ROOM, 1); r.run(.2); r.clear(); r.note(38, 1); r.run(2.2); len[i++] = r.rms(1.0, 1.4); } say(std::abs(len[1] - len[0]) < 1.5f && std::abs(len[2] - len[0]) < 1.5f, "HALL after a second: " + juce::String(len[0], 1) + ", " + juce::String(len[1], 1) + ", " + juce::String(len[2], 1) + " dB at 48, 96, 192 kHz");
        Rig r; r.p.setRateAndBufferSizeDetails(96000, 256); r.p.prepareToPlay(96000, 256); const bool waits = r.p.loading(); r.p.waitUntilLoaded(60000); say(waits && !r.p.loading(), "another sample rate: loading until its room is there");
    }
    {   /* one channel, a block larger than announced: his groove goes on evenly */
        Rig r(48000, 256); auto l = r.p.getBusesLayout(); l.outputBuses.getReference(0) = juce::AudioChannelSet::mono(); const bool can = r.p.setBusesLayout(l); r.p.prepareToPlay(48000, 256); r.p.waitUntilLoaded(60000); r.host.runs = true; r.host.bpm = 88; r.p.toggleGroove(); juce::AudioBuffer<float> b(1, 9600); const uint32_t k0 = r.heard(bd::A_KICK); for (int i = 0; i < 54; i++) { r.p.processBlock(b, r.m); r.host.ppq += 9600 / 48000. * 88 / 60; } const int n = (int)(r.heard(bd::A_KICK) - k0); say(can && n >= 14 && n <= 16, "mono, blocks of 9600: " + juce::String(n) + " kicks in four bars");
    }
    {   /* kits: change them while he plays, quickly */
        Rig r; r.p.toggleGroove(); r.run(.5); for (int i = 0; i < 12; i++) { r.p.setCurrentProgram((i * 3) % 5); r.run(.05); juce::Thread::sleep(i % 3 * 40); } r.p.setCurrentProgram(4); r.p.waitUntilLoaded(60000); r.run(.3); r.clear(); r.run(1); say(r.finite && r.rms(0, 1) > -30 && r.p.engine.kitIndex() == 4, "kits changed twelve times while he plays: still playing, the last one is there");
        float lo = 0, hi = -99; for (int k = 0; k < 5; k++) { Rig q; q.kit(k); q.p.toggleGroove(); q.clear(); q.run(10); const float d = q.rms(0, 10); lo = juce::jmin(lo, d); hi = juce::jmax(hi, d); } say(hi - lo < 2, "the five kits are equally loud: " + juce::String(lo, 1) + " to " + juce::String(hi, 1) + " dB");
    }
    {   /* a project, a kit of one's own */
        Rig a, b; juce::MemoryBlock m; a.p.setCurrentProgram(2); a.p.put(bdp::of(bd::CRASH, bdp::TUNE), -3); a.p.put(bdp::AGE, 2); a.p.sel = bd::RIDE; a.p.getStateInformation(m); b.p.setStateInformation(m.getData(), (int)m.getSize()); b.run(.1); b.p.waitUntilLoaded(60000); say(b.p.whole(bdp::KIT) == 2 && b.p.whole(bdp::AGE) == 2 && std::abs(b.p.value(bdp::of(bd::CRASH, bdp::TUNE)) + 3) < .01f && b.p.sel == bd::RIDE, "the project brings everything back");
        const auto n = userpresets::save(a.p, "test kit", {}); b.p.setCurrentProgram(0); say(n.isNotEmpty() && userpresets::load(b.p, n) && b.p.whole(bdp::KIT) == 2 && std::abs(b.p.value(bdp::of(bd::CRASH, bdp::TUNE)) + 3) < .01f, "a kit of one's own: saved and loaded"); userpresets::file(n).deleteFile();
        const auto f = a.p.writeGroove(juce::File::getSpecialLocation(juce::File::tempDirectory)); juce::FileInputStream in(f); juce::MidiFile mf; say(f.existsAsFile() && mf.readFrom(in) && mf.getTrack(0)->getNumEvents() > 60, "the groove as a MIDI file"); f.deleteFile();
    }
    {   /* outputs of their own */
        Rig r(48000, 256, true); r.p.put(bdp::OUTS, 1); r.run(.1); r.note(38, .9f); float snare = 0, kick = 0, room = 0; r.clear(); for (int i = 0; i < 60; i++) { r.one(); snare = juce::jmax(snare, r.b.getMagnitude(2 + 2 * bd::SNARE, 0, r.block)); kick = juce::jmax(kick, r.b.getMagnitude(2 + 2 * bd::KICK, 0, r.block)); room = juce::jmax(room, r.b.getMagnitude(2 + 2 * bd::NL, 0, r.block)); } say(snare > .1f && kick < 1e-5f && room > .005f && r.peak < 1e-4f, "SPLIT: the snare on its own output, the room on its own, nothing in the mix");
        r.run(3); r.p.put(bdp::OUTS, 0); r.run(.1); r.clear(); r.note(38, .9f); r.run(.2); say(r.peak > .1f, "MIX: back in the mix");
    }
    {   /* a cymbal choked by hand */
        Rig r; r.note(49, .9f); r.run(.3); r.clear(); r.m.addEvent(juce::MidiMessage::aftertouchChange(10, 49, 100), 0); r.run(1); Rig q; q.note(49, .9f); q.run(.3); q.clear(); q.run(1); say(r.rms(.4, .9) < q.rms(.4, .9) - 12, "pressure on the key chokes the crash");
    }
    {   /* the load while he plays */
        Rig r; r.p.toggleGroove(); r.run(.5); const double t0 = juce::Time::getMillisecondCounterHiRes(); r.run(8); const double pc = (juce::Time::getMillisecondCounterHiRes() - t0) / 80; say(pc < 12, "his groove: " + juce::String(pc, 1) + " % of a core"); Rig q; q.run(2); const double t1 = juce::Time::getMillisecondCounterHiRes(); q.run(8); say((juce::Time::getMillisecondCounterHiRes() - t1) / 80 < .5, "nothing played: " + juce::String((juce::Time::getMillisecondCounterHiRes() - t1) / 80, 2) + " %");
    }
    {   /* the drummer: which hand plays what, does it get there when it sounds, does no hand jump */
        const auto film = [](int kit, float haud, float promille, double fps, auto &&each, float bpm = 0) { auto b = std::make_unique<pen::Band>(); pen::View v; v.kit = kit; v.groove = true; v.bpm = bpm > 0 ? bpm : bd::GROOVES[kit].bpm; v.promille = promille; v.knob[pen::H_DRIVE] = haud; for (int l = 0; l < bd::NL; l++) v.sag[l] = bd::sagStart(kit, l); const double steps = bd::GROOVES[kit].bars * 16, secs = 2 * steps * 15 / v.bpm; for (double t = 0; t < secs; t += 1 / fps) { v.at = std::fmod(t * v.bpm / 15, steps); b->step(v, t, (float)(1 / fps)); each(*b, t); } };
        int strokes = 0, hats = 0, hatsRight = 0, snares = 0, snaresLeft = 0, missed = 0; float jump = 0, top[2] { 999, 999 };
        for (int kit = 0; kit < 5; kit++) for (float haud : { .2f, 1.f }) {
            struct Due { double t; int lane; float near[2] { 999, 999 }; }; std::vector<Due> due; const auto &g = bd::GROOVES[kit]; const double sp = 15 / g.bpm, len = g.bars * 16 * sp;
            for (int b = 0; b < g.bars; b++) for (auto &r : g.bar[b].rows) if (r.steps && r.art != bd::A_KICK && r.art != bd::A_HATF) for (int i = 0; i < 16; i++) if (const char q = r.steps[i]; q != '.') { const int l = bd::LANE_OF[r.art]; const auto &lazy = bd::sagOf(l); due.push_back({ len + (b * 16 + i + bd::push(kit, r.art, b * 16 + i, q == 'g') - bd::earliest(kit)) * sp + .001 * bd::sagStart(kit, l) * (lazy.late + lazy.lazy * (1 - bd::velocityOf(q))), l }); }
            pen::P was[2] {}; film(kit, haud, 1, 240, [&](pen::Band &b, double t) { for (int i = 0; i < 2; i++) { const auto p = b.tipOf(i), h = b.handOf(i); if (t > .01) jump = juce::jmax(jump, std::hypot(h.x - was[i].x, h.y - was[i].y) * 240); was[i] = h; if (kit != 2) top[haud > .5f] = juce::jmin(top[haud > .5f], h.y); for (auto &d : due) if (std::abs(d.t - t) < .016) { const auto s = b.skinOf(d.lane, i); d.near[i] = juce::jmin(d.near[i], std::hypot(p.x - s.x, p.y - s.y)); } } });
            for (auto &d : due) { strokes++; if (juce::jmin(d.near[0], d.near[1]) > 7) missed++; if (d.lane == bd::HAT) { hats++; hatsRight += d.near[0] <= 7; } if (d.lane == bd::SNARE) { snares++; snaresLeft += d.near[1] <= 7; } }
        }
        say(hatsRight > hats * .97 && snaresLeft > snares * .92, "right hand on the hat (" + juce::String(hatsRight) + " of " + juce::String(hats) + "), left hand on the snare (" + juce::String(snaresLeft) + " of " + juce::String(snares) + ")");
        say(missed == 0, "a stick is there for every stroke: " + juce::String(missed) + " of " + juce::String(strokes) + " missed"); say(jump < 7500, "no hand jumps: " + juce::String((int)jump) + " points a second at most"); say(top[1] < 110 && top[0] > 130, "HAUDRAUF swings from over his head: hand at " + juce::String((int)top[1]) + ", without it " + juce::String((int)top[0]));
        {   /* a fast song: the show, and still every stroke, from above */
            int all = 0, gone = 0, under = 0; double way[2] {}, time[2] {}; float highest = 999, turned = 0; for (int kit = 0; kit < 5; kit++) for (float bpm : { 90.f, 132.f, 172.f }) {
                struct Due { double t; int lane; float near = 999, before = 0; int hand = 0; }; std::vector<Due> due; const auto &g = bd::GROOVES[kit]; const double sp = 15 / bpm, len = g.bars * 16 * sp; for (int b = 0; b < g.bars; b++) for (auto &r : g.bar[b].rows) if (r.steps && r.art != bd::A_KICK && r.art != bd::A_HATF) for (int i = 0; i < 16; i++) if (const char q = r.steps[i]; q != '.') { const int l = bd::LANE_OF[r.art]; const auto &lazy = bd::sagOf(l); due.push_back({ len + (b * 16 + i + bd::push(kit, r.art, b * 16 + i, q == 'g') - bd::earliest(kit)) * sp + .001 * bd::sagStart(kit, l) * (lazy.late + lazy.lazy * (1 - bd::velocityOf(q))), l }); }
                pen::P was[2] {}, tips[2][12] {}; int n = 0; film(kit, .3f, 1, 500, [&](pen::Band &b, double t) { for (int i = 0; i < 2; i++) { const auto h = b.handOf(i), p = b.tipOf(i); if (t > 1 && bpm != 132) { way[bpm > 100] += std::hypot(h.x - was[i].x, h.y - was[i].y); time[bpm > 100] += .001; } was[i] = h; if (bpm > 150 && t > 1) highest = juce::jmin(highest, h.y); for (auto &d : due) if (std::abs(d.t - t) < .018) { const auto s = b.skinOf(d.lane, i); const float q = std::hypot(p.x - s.x, p.y - s.y); if (q < d.near) { d.near = q; d.before = s.y - tips[i][n % 12].y; d.hand = i; } } tips[i][n % 12] = p; } n++; if (bpm > 150) turned = juce::jmax(turned, std::abs(b.turning())); }, bpm);
                for (auto &d : due) { all++; gone += d.near > 9; under += d.near <= 9 && d.before < -9; }
            }
            say(gone == 0 && under * 100 < all, "the show at 90, 132 and 172 BPM: " + juce::String(gone) + " of " + juce::String(all) + " strokes missed, " + juce::String(under) + " from below"); say(way[1] / time[1] > 2 * way[0] / time[0] && highest < 45 && turned > 6, "the faster, the wilder: his hands travel " + juce::String((int)(way[0] / time[0])) + " points a second at 90 BPM, " + juce::String((int)(way[1] / time[1])) + " at 172, and he turns over");
        }
        {   /* a slow song: the slower, the sooner he sleeps, he plays on, a crash wakes him */
            double first[3] { 99, 99, 99 }; const float bpms[3] { 90, 74, 56 }; int gone = 0, all = 0; bool woke = false; for (int i = 0; i < 3; i++) { bool slept = false, rung = false; film(1, .2f, 1, 200, [&](pen::Band &b, double t) { if (i == 2 && t > 20 && !rung) { rung = true; b.show(bd::A_CRASH, .9f, true, t); } if (b.napping() > .8f) { first[i] = juce::jmin(first[i], t); slept = true; } else if (slept && b.napping() < .1f) woke = true; }, bpms[i]); }
            const auto &g = bd::GROOVES[1]; const double sp = 15 / 56., len = g.bars * 16 * sp; struct Due { double t; int lane; float near = 999; }; std::vector<Due> due; for (int b = 0; b < g.bars; b++) for (auto &r : g.bar[b].rows) if (r.steps && r.art != bd::A_KICK) for (int i = 0; i < 16; i++) if (r.steps[i] != '.') { const int l = bd::LANE_OF[r.art]; const auto &lazy = bd::sagOf(l); due.push_back({ (b * 16 + i + bd::push(1, r.art, b * 16 + i, false) - bd::earliest(1)) * sp + .001 * bd::sagStart(1, l) * (lazy.late + lazy.lazy * (1 - bd::velocityOf(r.steps[i]))), l }); }
            film(1, .2f, 1, 300, [&](pen::Band &b, double t) { if (t < len) for (auto &d : due) if (std::abs(d.t - t) < .018) for (int i = 0; i < 2; i++) { const auto p = b.tipOf(i), z = b.skinOf(d.lane, i); d.near = juce::jmin(d.near, std::hypot(p.x - z.x, p.y - z.y)); } }, 56); for (auto &d : due) if (d.t > .5) { all++; gone += d.near > 7; }
            for (float haud : { .9f }) film(1, haud, 1, 60, [&](pen::Band &b, double) { gone += b.napping() > 0; }, 56);
            say(first[0] > 90 && first[2] < first[1] - 5 && first[1] < 40 && woke && gone == 0, "slow songs send him to sleep: after " + juce::String((int)first[2]) + " s at 56 BPM, after " + juce::String((int)first[1]) + " s at 74, never at 90; he plays on (" + juce::String(gone) + " of " + juce::String(all) + " missed), the crash wakes him, HAUDRAUF keeps him awake");
        }
        {   /* notes from outside: when it comes round again he is there in time */
            pen::Band b; pen::View v; v.bpm = 120; int late = 0, seen = 0; double t = 0; const double step = .125; int next = 0; for (; t < 16; t += .005) { b.step(v, t, .005f); if (t >= 1 + next * step) { const int i = next % 16; if (i == 4 || i == 12) { if (next > 48) { seen++; const auto p = b.tipOf(0), q = b.tipOf(1), s = b.skinOf(bd::SNARE, 0), z = b.skinOf(bd::SNARE, 1); late += std::min(std::hypot(p.x - s.x, p.y - s.y), std::hypot(q.x - z.x, q.y - z.y)) > 45; } b.show(bd::A_SNARE, .9f, false, t); } if (i % 2 == 0) b.show(bd::A_HAT, .7f, false, t); next++; } }
            say(seen > 6 && late == 0, "notes from outside that come round again: he sees them coming (" + juce::String(seen - late) + " of " + juce::String(seen) + ")");
        }
        pen::Band b; pen::View v; std::vector<uint32_t> px(110 * 76); auto frame = [&](double t) { b.p.ink.begin(px.data(), 110, 76, 110, .1f, pen::BG); b.draw(v, t, .016f); }; auto on = [&](int l, int i) { const auto p = b.tipOf(i), s = b.skinOf(l, i); return std::hypot(p.x - s.x, p.y - s.y) < 3; };
        frame(.9); b.show(bd::A_SNARE, .9f, false, 1); b.show(bd::A_HAT, .7f, false, 1); frame(1); bool ok = on(bd::HAT, 0) && on(bd::SNARE, 1); for (int i = 1; i < 30; i++) frame(1 + i * .016); b.show(bd::A_HAT, .7f, false, 1.5); frame(1.5); ok = ok && on(bd::HAT, 0); b.show(bd::A_T18, .9f, false, 1.9); b.show(bd::A_CRASH, .9f, false, 2.9); frame(2.9); ok = ok && on(bd::CRASH, 0); say(ok, "notes from outside: hat and crash with the right hand, the snare with the left, at once");
    }
    {   /* the window */
        winsize::file().deleteFile(); Rig r; { std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); const auto a = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea; say(e->getWidth() <= 1100 && e->getWidth() <= a.getWidth() * .93 && e->getHeight() <= a.getHeight() * .93, "the first window: " + juce::String(e->getWidth()) + " x " + juce::String(e->getHeight())); e->setSize(770, 532); } { std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); say(std::abs(e->getWidth() - 770) <= 2, "its size is kept"); } r.p.uiScale = 9; { std::unique_ptr<juce::AudioProcessorEditor> e(r.p.createEditor()); const auto a = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea; say(e->getWidth() <= a.getWidth() && e->getHeight() <= a.getHeight(), "a giant size from elsewhere still fits the screen"); }
        if (c > 1) { r.p.uiScale = 1; r.p.toggleGroove(); png(look(r, 2.42, 1.5f), "play"); r.kit(1); r.p.put(bdp::PROMILLE, 2.8f); r.p.put(bdp::DRIVE, .7f); r.p.put(bdp::AGE, 2); png(look(r, 1.9), "drunk"); r.p.toggleGroove(); r.kit(0); r.p.put(bdp::PROMILLE, 1); r.p.put(bdp::DRIVE, .2f); r.p.put(bdp::AGE, 1); r.run(3); png(look(r, .3), "panel"); png(look(r, .3, .6f), "small"); png(look(r, .3, 1.8f), "large"); }
    }
    std::printf(bad ? "%d FAILED\n" : "all good\n", bad); return bad ? 1 : 0;
}
