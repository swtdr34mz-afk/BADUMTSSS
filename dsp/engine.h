/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The drummer and his kit. A stroke comes in (a note, a click, his own groove), the drummer plays it: late, soft, drunk, as SAG and
 * PROMILLE say. Then the drum: a recorded stroke whose skin gives way, its lane, the room, the glue, the tape. */
#pragma once
#include "dsp.h"
#include "tables.h"
#include <atomic>

namespace bd {
constexpr int RATE = 44100, ROUNDS = 4, LAYERS = 16;
struct Stroke { int at = 0, len = 0; float gain = 0; };
/* one kit as it lies in memory: shared by every window of the plugin, filled by the loader, one kind of stroke after the other */
struct Kit
{
    struct Part { std::vector<int16_t> pcm; int layers = 0; Stroke s[LAYERS][ROUNDS]; std::atomic<bool> ready { false }; } part[NA];
    int index = 0; std::vector<int16_t> room; float roomGain = 1; std::atomic<bool> whole { false };
};
struct Room44 { std::shared_ptr<const RoomSpectra> spectra; };

struct Knobs { float level[NL], tune[NL], damp[NL], sag[NL]; int age = 1; float room = .4f, drive = .2f, promille = 1, vol = 0; bool split = false; };
struct Song { bool runs = false; double steps = 0, rate = 0; };      /* steps: sixteenths since the song's start, rate: per sample */

class Dice { public: explicit Dice(uint32_t s = 1) : x(s * 2654435761u + 1) {} float operator()() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (float)(x >> 8) / 16777216.f; } float bell() { float z = 0; for (int i = 0; i < 6; i++) z += (*this)(); return (z - 3) * 1.4142f; } private: uint32_t x; };
struct Hand { float x = 0; float operator()(Dice &d) { x = .86f * x + .51f * d.bell(); return std::clamp(x, -2.f, 2.f); } };      /* a slow, stubborn wander */

class Engine
{
public:
    static constexpr int CH = 32, VOICES = 72, QUEUE = 256;
    Knobs k; Song song;
    std::atomic<uint32_t> heard[NA] {};               /* for the picture: counts the strokes; the lowest 8 bits are the last one's strength, bit 8: from his own groove */
    std::atomic<double> groovePos { -1 };             /* where the groove is, in steps; -1: off */

    void prepare(double rate)
    {
        sr = rate; sinc(); room.prepare(rate); wow.prepare(rate); par.set(sr, -34, 8, .004, .12, 12); bus.set(sr, -13, 1.8f, .018, .16, 1);
        hp60.hp(sr, 60, .707); lp38.lp(sr, 3800, .707); low.ls(sr, 95, .7, .5); hp27.hp(sr, 27, .707); mid.pk(sr, 3300, .7, -1); air.hs(sr, 8000, .7, -2); top.lp(sr, 13500, .707);
        for (int o = 0; o < NL; o++) { hands[o] = {}; sway[o] = {}; } first = true; reset();
    }
    void reset()
    {
        for (auto &v : voice) v.on = false; queued = 0; for (auto &p : pulls) p.q = 0; pullNow = 0; room.clear(); wow.clear(); roomTape.clear(); parTape.clear(); mainTape.clear(); par.s = bus.s = 0;
        for (auto *f : { &hp60, &lp38, &low, &hp27, &mid, &air, &top, &far, &lift, &sink, &guard, &give }) f->clear(); for (auto &f : dull) f.clear(); for (auto &f : body) f.clear(); for (auto &f : smear) f.clear(); quiet = 1 << 30;
    }
    /* the loader hands a kit over (audio thread, between two blocks). The strokes still ringing keep theirs */
    void use(const Kit *n, const RoomSpectra *s) { const bool other = kit != nullptr && kit != n; kit = n; next = s; if (spectra == nullptr) spectra = s; if (other || spectra != s) roomFade = 1; if (other) { gpos = 0; for (auto &l : last) for (auto &x : l) x = -1; } }
    bool uses(const Kit *n) const { if (kit == n) return true; for (auto &v : voice) if (v.on && v.kit == n) return true; return false; }
    bool uses(const RoomSpectra *s) const { return spectra == s || next == s; }
    int kitIndex() const { return kit ? kit->index : 0; }
    void setGroove(bool on) { if (on != grooving) { grooving = on; gpos = 0; hostAt = -1e9; if (!on) groovePos = -1; } }
    bool grooves() const { return grooving; }
    bool idle() const { return quiet > (int)(sr * .6) && !grooving && queued == 0; }

    /* a stroke arrives `off` samples from now; grid: its place in the song is known (DAW or groove) */
    struct Place { bool grid = false; int step = 0; double len = 0; bool ghost = false, own = false; };
    void strike(int art, float v, int off, const Place &at)
    {
        if (kit == nullptr || art < 0 || art >= NA || v <= 0) return; const int o = LANE_OF[art]; const Sag &p = sagOf(o); const float s = k.sag[o], x = at.grid ? k.promille : 0.f, d = hands[o](dice);      /* PROMILLE: his groove and the song's notes. What a hand plays stays as it was played */
        if (art == A_HAT && s > .01f && v + .16f * s * foot(dice) > .66f + .5f * std::max(0.f, 1 - s / .3f)) art = A_HATC;      /* the foot is lazy too */
        double late = .001 * std::max(0.f, s * (p.late + p.lazy * (1 - v) + p.drift * d)); v = std::clamp(v * (1 + .10f * s * d), .004f, 1.f);
        const float over = std::max(0.f, x - 1), z = std::max(0.f, x - 1.5f) / 1.5f, w = sway[o](dice);
        if (at.grid) { const float a = x <= 1 ? x : 1 + .25f * over; late += at.len * std::max(0.f, a * (push(kit->index, art, at.step, at.ghost) - earliest(kit->index)) + (o == HAT || o == RIDE ? .035f : .07f) * over * w); }      /* the earliest one stands on the beat, all others behind it */
        v = std::clamp(v * (1 + .07f * over * w), .004f, 1.f);
        if (z > 0) {
            if (at.own && v < .7f && dice() < .16f * z) return;                                              /* he forgets one */
            if (o == SNARE && art == A_SNARE && dice() < .07f * z) art = A_STICK;                            /* only the rim */
            else if ((o == SNARE || isTom(o)) && dice() < .18f * z) { queue(art, v * .4f, off + (int)(late * sr), at.own); late += .020 + .022 * dice(); }      /* the sticks do not agree */
        }
        queue(art, v, off + (int)(late * sr), at.own);
    }
    void choke(int lane) { for (auto &v : voice) if (v.on && v.lane == lane) v.cut = std::min(v.cut, (float)std::exp(-CH / (.05 * sr))); }
    void hush() { for (auto &v : voice) if (v.on) v.cut = std::min(v.cut, (float)std::exp(-CH / (.02 * sr))); queued = 0; }

    /* outs: null, or one stereo pair per lane and the room at the end; a lane with its own pair leaves the mix */
    void run(float *L, float *R, int n, float *const *outs = nullptr)
    {
        while (n > 0) { const int c = std::min(n, CH); chunk(L, R, c, outs, 0); L += c; R += c; n -= c; done += c; if (outs) for (int i = 0; i < 2 * (NL + 1); i++) if (outs[i]) const_cast<float *&>(outs[i]) += c; }
        done = 0;
    }
private:
    struct Voice { bool on = false; const Kit *kit = nullptr; const int16_t *d = nullptr; int len = 0, wait = 0, art = 0, lane = 0; double pos = 0; float v = 0, s = 0, gain = 0, send = 0, rate = 1, bloom = 1, cut = 1, fade = 1, damp = 1; double t = 0; bool stuck = false; };
    struct Due { int at, art; float v; bool own; };
    struct Pull { float q = 0; double t = 0; };
    static constexpr int TAPS = 16, PHASES = 1024;
    std::vector<float> tab; double sr = 44100; const Kit *kit = nullptr; const RoomSpectra *spectra = nullptr, *next = nullptr; int roomFade = 0; float roomIn = 1;
    Voice voice[VOICES]; Due due[QUEUE]; int queued = 0, quiet = 0, done = 0; Pull pulls[12]; float pullNow = 0; int last[NA][LAYERS] {};
    Dice dice { 5 }; Hand hands[NL], sway[NL], foot, tempo;
    bool grooving = false, first = true; double gpos = 0, hostAt = -1e9; float laneLevel[NL] {}, laneTune[NL] {}, laneGive[NL] {}, roomGive = 1, ageNow = 1, madeFor = -1, driveNow = -1, dirtNow = 0, sendNow = 0, volNow = 1, gainNow = 1, wide[NL] {};
    Room room; Tape roomTape, parTape, mainTape; Glue par, bus; Biquad hp60, lp38, low, hp27, mid, air, top, far, lift, sink, guard, give, dull[NL], body[NL], smear[6]; Wow wow;

    void sinc() { if (!tab.empty()) return; tab.resize((size_t)(TAPS * (PHASES + 1))); for (int p = 0; p <= PHASES; p++) { double s = 0; for (int i = 0; i < TAPS; i++) { const double t = i - (TAPS / 2 - 1) - (double)p / PHASES, x = 3.14159265358979 * t, w = .5 + .5 * std::cos(3.14159265358979 * t / (TAPS / 2)); const double y = std::abs(t) >= TAPS / 2 ? 0 : (std::abs(t) < 1e-9 ? 1 : std::sin(x * .96) / x * 1.0) * w; tab[(size_t)(p * TAPS + i)] = (float)y; s += y; } for (int i = 0; i < TAPS; i++) tab[(size_t)(p * TAPS + i)] /= (float)s; } }
    void queue(int art, float v, int at, bool own) { if (queued < QUEUE) due[queued++] = { std::max(0, at), art, v, own }; }
    void start(const Due &e, int wait)
    {
        const auto &p = kit->part[e.art]; if (!p.ready.load(std::memory_order_acquire) || p.layers <= 0) return; const int o = LANE_OF[e.art]; const float q = e.v * (float)(p.layers - 1); const int i = std::clamp((int)std::lround(q + (dice() - .5f) * .6f), 0, p.layers - 1);
        int r = (int)(dice() * (ROUNDS - 1)); if (last[e.art][i] >= 0 && r >= last[e.art][i]) r++; else if (last[e.art][i] < 0) r = (int)(dice() * ROUNDS); r = std::min(r, ROUNDS - 1); last[e.art][i] = r; const Stroke &st = p.s[i][r]; if (st.len < 8) return;
        if (o == HAT) { const float T = .02f + k.sag[HAT] * S_HAT.glue; for (auto &v : voice) if (v.on && v.lane == HAT && !v.stuck) { v.stuck = true; v.cut = std::min(v.cut, (float)std::exp(-CH / (T / 2.2 * sr))); } }      /* the next stroke does not cut the last one off, it smears into it */
        Voice *to = nullptr; int same = 0; double old = -1; Voice *oldest = nullptr; for (auto &v : voice) { if (!v.on) { if (!to) to = &v; continue; } if (v.lane == o && v.cut > .9f) { same++; if (v.t > old) { old = v.t; oldest = &v; } } }
        if (same >= 9 && oldest) oldest->cut = std::min(oldest->cut, (float)std::exp(-CH / (.03 * sr))); if (!to) { for (auto &v : voice) if (v.t > old) { old = v.t; to = &v; } if (!to) to = &voice[0]; }
        Voice v; v.on = true; v.kit = kit; v.d = p.pcm.data() + 2 * (size_t)st.at; v.len = st.len; v.wait = wait; v.art = e.art; v.lane = o; v.v = e.v; v.s = k.sag[o]; v.gain = st.gain * gain((q - (float)i) * 1.5f + TRIM[e.art] + (e.art == A_SNARE && e.v < .2f ? -9.f : 0.f)) / 32768.f; v.send = gain(SEND[e.art]);
        v.rate = speed(v, 0); v.bloom = swell(v, 0); if (k.damp[o] > .02f) v.damp = (float)std::exp(-CH / ((1.02 - k.damp[o]) * .28 * std::clamp((double)st.len / RATE, .8, 2.4) * sr)); *to = v;
        const float pull = sagOf(o).pull * v.s * e.v * e.v; if (pull > .05f) { Pull *at = &pulls[0]; for (auto &x : pulls) if (x.q <= 0 || x.t > at->t) { at = &x; if (x.q <= 0) break; } *at = { pull, -wait / sr }; }
        heard[e.art].store((((heard[e.art].load() >> 9) + 1) << 9) | (e.own ? 256u : 0u) | (uint32_t)std::clamp((int)(e.v * 255), 1, 255)); quiet = 0;
    }
    float speed(const Voice &v, double t) const { const Sag &p = sagOf(v.lane); return (float)std::exp2((laneTune[v.lane] + v.s * (p.up * (.35 + .65 * v.v) * std::exp(-t / p.upT) - p.down * (1 - std::exp(-t / p.downT)))) / 12) * (float)(RATE / sr); }
    float swell(const Voice &v, double t) const { const Sag &p = sagOf(v.lane); return (1 + (gain(v.s * p.bloom) - 1) * (float)(1 - std::exp(-t / p.bloomT))) / gain(v.s * p.bloom * .35f); }
    /* his own groove: every sixteenth that begins in this stretch */
    void walk(int n)
    {
        const auto &g = GROOVES[kit->index]; const int T = g.bars * 16; double rate = song.runs ? song.rate : g.bpm / 60 * 4 / sr;
        if (!song.runs && k.promille > 1.5f) rate *= 1 + .012 * (k.promille - 1.5f) * tempo.x;
        double p0 = gpos; if (song.runs) { const double at = song.steps + done * song.rate; if (std::abs(at - hostAt) > .02) p0 = at; else p0 = hostAt; hostAt = p0 + n * rate; } else hostAt = -1e9;
        const double p1 = p0 + n * rate; for (double s = std::ceil(p0 - 1e-9); s < p1 - 1e-9; s += 1) { const long long all = (long long)s; const int i = (int)(((all % T) + T) % T); if (i % 8 == 0) tempo(dice); const auto &bar = g.bar[i / 16]; for (auto &r : bar.rows) if (r.steps) { const char c = r.steps[i % 16]; if (c != '.') strike(r.art, velocityOf(c), (int)((s - p0) / rate), { true, i % 32, 1 / (rate * sr), c == 'g', true }); } }
        gpos = song.runs ? p1 : std::fmod(p1, T); groovePos = std::fmod(std::fmod(gpos, T) + T, T);
    }
    static void ramp(float *x, int n, float a, float b) { const float d = (b - a) / (float)n; for (int i = 0; i < n; i++) x[i] *= a + d * (float)(i + 1); }
    void chunk(float *L, float *R, int n, float *const *outs, int)
    {
        if (kit == nullptr) { std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); return; }
        if (grooving) walk(n);
        for (int i = 0; i < queued;) { if (due[i].at < n) { start(due[i], due[i].at); due[i] = due[--queued]; } else { due[i].at -= n; i++; } }
        const float slow = first ? 1 : 1 - std::exp(-(float)n / (.015f * (float)sr)); auto glide = [&](float &a, float to) { a += (to - a) * slow; if (std::abs(to - a) < 1e-5f) a = to; };
        if (idle()) { std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); first = true; ageNow = (float)k.age; return; }
        /* the strokes */
        alignas(32) float dry[NL][2][CH], snd[2][CH] {}; bool used[NL] {}; int alive = 0;
        for (int o = 0; o < NL; o++) glide(laneTune[o], k.tune[o]);
        for (auto &v : voice) {
            if (!v.on) continue; alive++; const int o = v.lane; if (!used[o]) { used[o] = true; std::fill(&dry[o][0][0], &dry[o][0][0] + 2 * CH, 0.f); } const int from = v.wait, m = n - from; v.wait = 0; if (m <= 0) { v.wait = from - n; continue; }
            const double t1 = v.t + m / sr; const float r1 = speed(v, t1), b1 = swell(v, t1); float f1 = v.fade * v.cut; if (v.t > .012) f1 *= v.damp; const float dr = (r1 - v.rate) / (float)m, g0 = v.gain * v.bloom * v.fade, dg = (v.gain * b1 * f1 - g0) / (float)m; float *a = dry[o][0] + from, *b = dry[o][1] + from, *sa = snd[0] + from, *sb = snd[1] + from; float rate = v.rate, g = g0; double pos = v.pos; const int end = v.len; const float send = v.send * laneLevelNow(o);
            for (int i = 0; i < m; i++) {
                const int at = (int)pos; if (at >= end - 1) { v.on = false; break; } const float *h = &tab[(size_t)(TAPS * (int)((pos - at) * PHASES + .5))]; float x = 0, y = 0; const int lo = at - (TAPS / 2 - 1);
                if (lo >= 0 && lo + TAPS <= end) { const int16_t *d = v.d + 2 * (size_t)lo; for (int j = 0; j < TAPS; j++) { x += h[j] * (float)d[2 * j]; y += h[j] * (float)d[2 * j + 1]; } }
                else for (int j = 0; j < TAPS; j++) { const int q = lo + j; if (q < 0 || q >= end) continue; x += h[j] * (float)v.d[2 * (size_t)q]; y += h[j] * (float)v.d[2 * (size_t)q + 1]; }
                x *= g; y *= g; a[i] += x; b[i] += y; sa[i] += x * send; sb[i] += y * send; g += dg; pos += rate; rate += dr;
            }
            v.pos = pos; v.rate = r1; v.bloom = b1; v.fade = f1; v.t = t1; if (f1 < 1e-4f) v.on = false;
        }
        /* what the hard strokes take from the others */
        float pull = 0; for (auto &p : pulls) if (p.q > 0) { p.t += n / sr; if (p.t > 1.2) p.q = 0; else if (p.t > 0) pull = std::max(pull, p.q * (float)((1 - std::exp(-p.t / .012)) * std::exp(-std::max(0., p.t - .045) / .17))); }
        ageing(slow);
        alignas(32) float mix[2][CH] {}, back[2][CH]; const float G0 = 1.674494f; { const float to = G0 * gain(KITS[kit->index].gain); glide(gainNow, to); glide(volNow, k.vol <= -59.5f ? 0.f : gain(k.vol)); } if (first) for (auto &x : laneGive) x = 1;
        for (int o = 0; o < NL; o++) {
            const float g1 = gain(-pull * sagOf(o).give * 1.5f), g0 = laneGive[o], l0 = laneLevel[o]; laneGive[o] = g1; glide(laneLevel[o], k.level[o]); if (first) laneLevel[o] = k.level[o]; const bool own = outs && outs[2 * o] != nullptr; if (own) { std::fill(outs[2 * o], outs[2 * o] + n, 0.f); std::fill(outs[2 * o + 1], outs[2 * o + 1] + n, 0.f); }
            if (!used[o]) { if (tail[o] <= 0) continue; tail[o]--; std::fill(&dry[o][0][0], &dry[o][0][0] + 2 * CH, 0.f); } else tail[o] = 40;
            if (ageNow > .001f) { dull[o].run(dry[o][0], dry[o][1], n); body[o].run(dry[o][0], dry[o][1], n); }
            for (int c = 0; c < 2; c++) { ramp(dry[o][c], n, g0 * (first ? laneLevel[o] : l0), g1 * laneLevel[o]); float *to = own ? outs[2 * o + c] : mix[c]; const float f = own ? gainNow * volNow : 1; for (int i = 0; i < n; i++) to[i] += f * dry[o][c][i]; if (own) for (int i = 0; i < n; i++) to[i] = safe(to[i]); }
        }
        /* the room */
        if (roomFade == 1) { roomIn -= (float)n / (.012f * (float)sr); if (roomIn <= 0) { roomIn = 0; spectra = next; room.clear(); roomFade = 2; } } else if (roomFade == 2) { roomIn += (float)n / (.012f * (float)sr); if (roomIn >= 1) { roomIn = 1; roomFade = 0; } }
        if (spectra) room.run(*spectra, snd[0], snd[1], back[0], back[1], n); else std::fill(&back[0][0], &back[0][0] + 2 * CH, 0.f); { const float g1 = gain(-pull * .8f) * roomIn; for (auto &c : back) ramp(c, n, roomGive, g1); roomGive = g1; } roomTape.set(6); roomTape.plain(back[0], back[1], n); far.run(back[0], back[1], n);
        { const float to = gain(KITS[kit->index].room + (k.room - .4f) * 30) * std::min(1.f, k.room * 12), s0 = sendNow; glide(sendNow, to); if (first) sendNow = to; float *o0 = outs ? outs[2 * NL] : nullptr, *o1 = outs ? outs[2 * NL + 1] : nullptr; const float a0 = first ? sendNow : s0; for (int c = 0; c < 2; c++) { ramp(back[c], n, a0, sendNow); float *o = c ? o1 : o0; if (o) for (int i = 0; i < n; i++) o[i] = safe(back[c][i] * gainNow * volNow); else for (int i = 0; i < n; i++) mix[c][i] += back[c][i]; } }
        /* the glue: dirt that sits in the body, a slow hand on the whole, the tape */
        glide(driveNow, k.drive); glide(dirtNow, KITS[kit->index].dirt); if (first) { driveNow = k.drive; dirtNow = KITS[kit->index].dirt; } const float h = driveNow, up = h < .2f ? (h / .2f - 1) * 6 : 22 * std::pow((h - .2f) / .8f, 1.2f), D = 6 + 2 * dirtNow;
        alignas(32) float q[2][CH]; for (int c = 0; c < 2; c++) std::copy(mix[c], mix[c] + n, q[c]); hp60.run(q[0], q[1], n); lp38.run(q[0], q[1], n); par.run(q[0], q[1], n); parTape.set(11); parTape.plain(q[0], q[1], n); const float dirt = gain(-14) * dirtNow * .8f * (h < .2f ? h / .2f : 1 + 2.2f * (h - .2f)); for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) mix[c][i] += dirt * q[c][i];
        bus.run(mix[0], mix[1], n); if (ageNow > .001f) for (int i = 0; i < 6; i++) if (ageNow > (i < 3 ? .001f : 1.001f)) smear[i].run(mix[0], mix[1], n);
        low.run(mix[0], mix[1], n); lift.run(mix[0], mix[1], n); const float lows = up > 0 ? .4f * up : 0; if (std::abs(lows - guardAt) > .01f) { guardAt = lows; guard.ls(sr, 85, .7, -lows); give.ls(sr, 85, .7, lows); } if (lows > .01f) guard.run(mix[0], mix[1], n);
        mainTape.drive = gain(D + up); mainTape.back = gain(-.82f * D + makeup(up)); mainTape.run(mix[0], mix[1], n); if (lows > .01f) give.run(mix[0], mix[1], n); sink.run(mix[0], mix[1], n); hp27.run(mix[0], mix[1], n); mid.run(mix[0], mix[1], n); air.run(mix[0], mix[1], n); top.run(mix[0], mix[1], n);
        { float s = 0; for (int o = 0; o < NL; o++) s += isTom(o) ? k.sag[o] * .25f : k.sag[o]; const float a = ageNow; wow.run(mix[0], mix[1], n, s / 7 / .7f * (a < 1 ? .5f * a : .5f + .5f * (a - 1))); }
        float most = 0; for (int i = 0; i < n; i++) { L[i] = safe(clip(mix[0][i] * gainNow) * volNow); R[i] = safe(clip(mix[1][i] * gainNow) * volNow); most = std::max(most, std::abs(mix[0][i]) + std::abs(mix[1][i])); }
        if (!std::isfinite(most)) { std::fill(L, L + n, 0.f); std::fill(R, R + n, 0.f); reset(); }
        if (alive || queued || most > 3e-5f) quiet = 0; else quiet += n; if (quiet > (int)(sr * .6)) { reset(); quiet = 1 << 30; } first = false;
    }
    int tail[NL] {}; float guardAt = -1;
    float laneLevelNow(int o) const { return first ? k.level[o] : laneLevel[o]; }
    static float clip(float x) { constexpr float T = .668344f, C = .891251f; const float a = std::abs(x); return a <= T ? x : std::copysign(T + (C - T) * th((a - T) / (C - T)), x); }
    static float safe(float x) { constexpr float T = .84f, C = .966f; const float a = std::abs(x); return a <= T ? (std::isfinite(x) ? x : 0.f) : std::isfinite(x) ? std::copysign(T + (C - T) * th((a - T) / (C - T)), x) : 0.f; }
    static float makeup(float up) { return up < 0 ? -.92f * up : -.79f * up + .017f * up * up; }      /* measured: the big knob gets denser, about 1 dB louder from end to end */
    /* AGE glides from one state to the next */
    void ageing(float slow)
    {
        const float to = (float)k.age; if (first) ageNow = to; ageNow += (to - ageNow) * std::min(1.f, slow * .35f); if (std::abs(to - ageNow) < .002f) ageNow = to; if (ageNow == madeFor) return; madeFor = ageNow; const float a = ageNow;
        auto between = [a](float x, float y, float z) { return a < 1 ? x * std::pow(y / x, a) : y * std::pow(z / y, a - 1); };
        for (int o = 0; o < NL; o++) { dull[o].lp(sr, between(20000, DULL[o][0], DULL[o][1]), .62); body[o].pk(sr, BODY[o].hz, BODY[o].q, BODY[o].db * a); }
        for (int i = 0; i < 6; i++) { const float x = std::clamp(i < 3 ? a : a - 1, 0.f, 1.f); smear[i].ap(sr, 20500 * std::pow(SMEAR[i] / 20500, x), 1.1); }
        far.lp(sr, between(ROOM_LP[0], ROOM_LP[1], ROOM_LP[2]), .707); const float e = a < 1 ? EMPH[1] * a : EMPH[1] + (EMPH[2] - EMPH[1]) * (a - 1); lift.hs(sr, 2600, .6, e); sink.hs(sr, 2600, .6, -e);
    }
};
}
