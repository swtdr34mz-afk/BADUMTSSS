/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The five kits. A kit lies packed in the plugin and is unpacked once for every window that plays it, on all cores but one:
 * kick, snare and hats first, so one can play before the last cymbal is there. */
#pragma once
#include "BinaryData.h"
#include "engine.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <map>
#include <thread>

namespace kits {
struct Bytes { const char *data = nullptr; int size = 0; };
inline Bytes bytes(const juce::String &name) { Bytes b; b.data = BinaryData::getNamedResource(name.toRawUTF8(), b.size); return b; }
class Bank
{
public:
    std::shared_ptr<bd::Kit> kit(int i)
    {
        const juce::ScopedLock l(lock); if (auto k = held[i].lock()) return k; auto k = std::make_shared<bd::Kit>(); k->index = i;
        const auto t = bytes(juce::String(bd::KITS[i].name) + "_txt"); jassert(t.data != nullptr);
        for (auto &line : juce::StringArray::fromLines(juce::String::fromUTF8(t.data, t.size))) { const auto w = juce::StringArray::fromTokens(line, " ", ""); if (w.size() < 6) continue; if (w[0] == "room") { k->roomGain = w[5].getFloatValue(); continue; } for (int a = 0; a < bd::NA; a++) if (w[0] == bd::ART[a]) { const int y = w[1].getIntValue(), r = w[2].getIntValue(); if (y < bd::LAYERS && r < bd::ROUNDS) { k->part[a].s[y][r] = { w[3].getIntValue(), w[4].getIntValue(), w[5].getFloatValue() }; k->part[a].layers = juce::jmax(k->part[a].layers, y + 1); } } }
        held[i] = k; return k;
    }
    /* unpacks what is not there yet; two windows that want the same kit wait for each other */
    void fill(bd::Kit &k, const std::function<bool()> &stop)
    {
        const juce::ScopedLock l(filling[k.index]); if (k.whole.load()) return; static constexpr int order[bd::NA] { bd::A_KICK, bd::A_SNARE, bd::A_HATC, bd::A_HAT, bd::A_HATO, bd::A_CRASH, bd::A_RIM, bd::A_HATF, bd::A_T18, bd::A_T14, bd::A_T15, bd::A_T16, bd::A_RIDE, bd::A_CHINA, bd::A_STICK, bd::A_BELL };
        std::atomic<int> next { 0 }; auto work = [&] { for (;;) { const int i = next++; if (i >= bd::NA || stop()) return; if (!k.part[order[i]].ready.load()) unpack(k, order[i]); } };
        std::vector<std::thread> more; for (int i = juce::jlimit(0, 5, juce::SystemStats::getNumCpus() - 2); i > 0; i--) more.emplace_back(work); work(); for (auto &t : more) t.join();
        bool all = true; for (auto &p : k.part) all = all && p.ready.load(); k.whole = all;
    }
    std::shared_ptr<const bd::RoomSpectra> room(int i, double sr)
    {
        const juce::ScopedLock l(lock); auto &q = rooms[{ i, juce::roundToInt(sr) }]; if (auto r = q.lock()) return r; const auto b = bytes(juce::String(bd::KITS[i].name) + "_room_bin"); const auto *d = reinterpret_cast<const uint8_t *>(b.data); const int n = b.size / 4; float g = 1; if (auto k = held[i].lock()) g = k->roomGain;
        const double by = bd::RATE / sr; const int m = (int)(n / by); std::vector<float> x[2] { std::vector<float>((size_t)m), std::vector<float>((size_t)m) }; auto at = [&](int f, int c) { return f < n ? (float)(int16_t)juce::ByteOrder::littleEndianShort(d + 4 * f + 2 * c) : 0.f; };
        for (int f = 0; f < m; f++) { const double p = f * by; const int k = (int)p; const float u = (float)(p - k); for (int c = 0; c < 2; c++) { const float a = at(k, c); x[c][(size_t)f] = (a + (at(k + 1, c) - a) * u) * g / 32767.f * (float)by; } }
        auto r = std::make_shared<const bd::RoomSpectra>(x[0].data(), x[1].data(), m); q = r; return r;
    }
private:
    static void unpack(bd::Kit &k, int a)
    {
        const auto b = bytes(juce::String(bd::KITS[k.index].name) + "_" + bd::ART[a] + "_ogg"); if (b.data == nullptr) { jassertfalse; return; }
        juce::OggVorbisAudioFormat ogg; std::unique_ptr<juce::AudioFormatReader> r(ogg.createReaderFor(new juce::MemoryInputStream(b.data, (size_t)b.size, false), true)); if (r == nullptr || r->numChannels < 2) { jassertfalse; return; }
        auto &p = k.part[a]; const int n = (int)r->lengthInSamples; p.pcm.assign((size_t)n * 2, 0); juce::AudioBuffer<float> t(2, 16384);
        for (int at = 0; at < n; at += 16384) { const int c = juce::jmin(16384, n - at); r->read(&t, 0, c, at, true, true); const float *x = t.getReadPointer(0), *y = t.getReadPointer(1); for (int i = 0; i < c; i++) { p.pcm[(size_t)(at + i) * 2] = (int16_t)juce::jlimit(-32768, 32767, juce::roundToInt(x[i] * 32767.f)); p.pcm[(size_t)(at + i) * 2 + 1] = (int16_t)juce::jlimit(-32768, 32767, juce::roundToInt(y[i] * 32767.f)); } }
        for (auto &y : p.s) for (auto &s : y) if (s.at + s.len > n) s.len = juce::jmax(0, n - s.at); p.ready.store(true, std::memory_order_release);
    }
    juce::CriticalSection lock, filling[5]; std::weak_ptr<bd::Kit> held[5]; std::map<std::pair<int, int>, std::weak_ptr<const bd::RoomSpectra>> rooms;
};
}
