/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The whole panel is one pen drawing, 1100 x 760: a kit, a bald drummer with a goatee, a strip of knobs. White line on black, nothing
 * else. It shows what sounds: the drum that was hit lights up, the sticks go there, the noise stands beside it. SAG lets the metal hang
 * and the drummer droop, AGE wears both, HAUDRAUF heats him up and makes him swing from over his head, PROMILLE makes him sway. The faster
 * the song, the bigger his show: twirls, windmills, an arm over the head, knots, a somersault - and never a missed stroke. The slower, the sooner he falls asleep over it, and plays on. */
#pragma once
#include "../../dsp/tables.h"
#include "ink.h"
#include <array>

namespace pen {
constexpr float W = 1100, H = 760, FLOOR = 574;
enum Hot { NONE = -1, H_LEVEL, H_TUNE, H_DAMP, H_SAG, H_AGE, H_ROOM, H_DRIVE, H_VOLUME, H_PROMILLE, KNOBS, H_PLAY = KNOBS, H_PREV, H_NEXT, H_NAME, H_LANE };
struct Spot { const char *id; float x, y, r; bool own; };
inline constexpr Spot SPOT[KNOBS] = { { "LEVEL", 350, 684, 23, true }, { "TUNE", 430, 684, 23, true }, { "DAMP", 510, 684, 23, true }, { "SAG", 604, 675, 28, true }, { "AGE", 714, 680, 24, false }, { "ROOM", 798, 684, 25, false }, { "HAUDRAUF", 908, 670, 35, false }, { "VOLUME", 1022, 684, 25, false }, { "PROMILLE", 246, 677, 24, false } };

/* what the picture shows */
struct View
{
    float knob[KNOBS] {};                   /* 0..1; AGE: 0, 1, 2 */
    std::string says[KNOBS];                /* the value in words, shown while it is moved */
    float sag[bd::NL] {}; int sel = bd::SNARE, kit = 0; std::string name = "DRY", under = "KIT 1/5"; bool loading = false, groove = false, waits = false; double at = -1; float bpm = 88; int hover = NONE, drag = NONE; float promille = 1; bool calm = false;
};

class Band
{
public:
    Pen p;
    Band() { for (int i = 0; i < 2; i++) arm[i].last = {}; }
    /* a stroke is heard */
    void show(int art, float v, bool own, double t)
    {
        now = t; const int l = bd::LANE_OF[art]; auto &q = part[l]; q.v = v; q.at = now; q.art = art; q.side = hash(now * 91) < .5 ? -1 : 1; lastAny = now; if (art == bd::A_HATO) openAt = now; else if (l == bd::HAT) openAt = -9;
        auto &row = rows[l == bd::SNARE ? 0 : l == bd::KICK || bd::isTom(l) ? 1 : 2]; row = std::max(row, .35f + .65f * v); if (nap > .6f && l >= bd::CRASH && l != bd::RIDE && v > .5f) startle(); excited = std::max(excited, v * (l == bd::CRASH || l == bd::CHINA ? 1.f : l == bd::HAT ? .3f : .72f));
        if (l != bd::KICK) { words.erase(std::remove_if(words.begin(), words.end(), [l](auto &w) { return w.lane == l; }), words.end()); words.push_back({ l, WORD[art], WORDAT[l].x, WORDAT[l].y, now, (l == bd::HAT ? 11 : 15) + 13 * v, l == bd::CRASH || l == bd::CHINA ? .8f : .38f, hash(now * 7) * 99 }); }
        if (!own && l != bd::KICK && art != bd::A_HATF) { const Last e { now, l, v, art == bd::A_HATO }; auto &a = arm[cheaper(e, arm[0].last, arm[1].last, turn(now))]; a.last = e; a.offUntil = -9; past.push_back(e); if (past.size() > 160) past.erase(past.begin(), past.begin() + 40); foresee(); }
    }
    void wake(double t) { lastAny = t; }
    float napping() const { return nap; }
    bool busy(double t, const View &v) const { return v.groove || v.drag != NONE || t - lastAny < 1.6 || !words.empty(); }
    bool sleeps() const { return asleep > .97f; }

    /* what everybody does now; nothing is painted yet */
    void step(const View &view, double t, float dt)
    {
        V = &view; now = t; const bool calm = view.calm; p.F = calm ? 0 : (int)std::floor(t * 7) % 4; const float haud = view.knob[H_DRIVE]; p.boil = 1 + .7f * haud * (excited + .2f); p.warp = nullptr;
        for (auto &q : part) { const double e = t - q.at; const float full = .6f + .4f * q.v; q.f = e < .09 ? full : (float)(full * std::exp(-(e - .09) / .13)); if (q.f < .02f) q.f = 0; } for (auto &r : rows) r *= std::exp(-dt / .13f); excited *= std::exp(-dt / .35f);
        const float x = std::max(0.f, view.promille); swing = calm ? 0 : x; phase += dt * (1.05 + .12 * x); tx = swing * 4.2f * (float)std::sin(phase); hx = tx * 1.9f + swing * 2 * (float)std::sin(phase * 1.7 + 1) + reach * 1.25f; tx += reach; tilt = swing * .042f * (float)std::sin(phase - .35);
        if (x > 1.35f && !calm && t > nextHic) { if (nextHic > 0 && asleep < .3f && t - lastAny < 6) { hicAt = t; words.push_back({ -2, "HIC", 648 + hx, 78, t, 15, .7f, hash(t) * 9 }); } nextHic = t + 4 + 7 * hash(t * 3.3) / std::max(.6f, x - 1); }
        /* a slow song makes him tired: from 84 BPM down his lids get heavy, he yawns, nods off, and plays on in his sleep. HAUDRAUF keeps him awake */
        const bool plays = view.groove || t - lastAny < 1.6; const float slow = calm || !plays ? 0 : std::clamp((84 - view.bpm) / 34, 0.f, 1.f) * (1 - smooth((haud - .35f) / .35f)); if (nap > .6f && !plays) startle();
        drowsy = std::clamp(drowsy + (slow > 0 ? dt / (26 - 22 * slow) * (1 + .4f * std::max(0.f, x - 1)) : -dt * .8f), 0.f, 1.f); const bool dozes = slow > 0 && drowsy >= 1, sleepy = dozes || (t - lastAny > 16 && !view.groove); asleep += ((sleepy ? 1 : 0) - asleep) * std::min(1.f, dt * (sleepy ? 1.2f : 14)); nap = dozes ? std::max(nap, asleep) : nap * std::exp(-dt * 14); if (nap < .004f) nap = 0;
        if (asleep > .9f && t > nextZ) { nextZ = t + 1.4; words.push_back({ -1, "Z", 622 + nap * 40, 84 + nap * 34, t, 20, 2.6f, hash(t) * 9 }); }
        int look = -1; double lt = -9; for (int k = 0; k < bd::NL; k++) if (k != bd::KICK && part[k].at > lt) { lt = part[k].at; look = k; } float gx = look >= 0 && t - lt < 1.6 ? (B[look].x - 550) / 380 : 0, gy = look >= 0 && t - lt < 1.6 ? (B[look].y - 130) / 260 : .35f; if (stunt > .3f && act != TIME) { gx = gx > 0 ? -.95f : .95f; gy = -.1f; }      /* he does not even look */
        gaze[0] += (std::clamp(gx, -1.f, 1.f) - gaze[0]) * std::min(1.f, dt * 16); gaze[1] += (std::clamp(gy, -1.f, 1.f) - gaze[1]) * std::min(1.f, dt * 16);
        bool cut = view.groove != grooved; grooved = view.groove; if (view.groove) cut |= plan(); else { arm[0].list.clear(); arm[1].list.clear(); planned = -1; }
        if (view.groove) { const double steps = loop * view.bpm / 15; beat += dt * view.bpm / 15; const double off = std::remainder(view.at - beat, steps); if (cut || std::abs(off) * 15 / view.bpm > .12) { beat = view.at; cut = true; } else beat += off * std::min(1.f, dt * 8); if (beat >= steps) lap++; beat = std::fmod(beat + steps, steps); }      /* the place in the song comes in jumps, one per audio block */
        perform(dt); move(cut, dt);
    }
    void draw(const View &view, double t, float dt)
    {
        step(view, t, dt);
        p.draw({ { 34, FLOOR + 6 }, { 150, FLOOR + 5 } }, st(250, 2, &DIM)); p.draw({ { 432, FLOOR + 5 }, { 668, FLOOR + 4 } }, st(251, 2, &DIM));
        for (int k : { bd::CHINA, bd::CRASH, bd::RIDE }) stand(B[k].x, B[k].y, B[k].footX, B[k].footY, k == bd::CHINA);
        drummer(); limbs(); p.draw({ { 500, 330 }, { 520, 352 } }, st(253, 3)); p.draw({ { 600, 330 }, { 582, 352 } }, st(254, 3));
        drum(bd::T15); drum(bd::T14); kick(); drum(bd::T18); drum(bd::T16); drum(bd::SNARE); hat(); cymbal(bd::CHINA); cymbal(bd::CRASH); cymbal(bd::RIDE); stick(1); stick(0);
        words.erase(std::remove_if(words.begin(), words.end(), [t](auto &w) { return t - w.t >= w.life; }), words.end());
        for (auto &w : words) { const float u = (float)(t - w.t) / w.life; const bool z = w.lane == -1; const float s = z ? .6f + u * .9f : std::min(1.f, .55f + u * 4); p.ink.alpha = u > .7f ? (1 - u) / .3f : 1; const float X = w.x + (z ? u * 34 : 0), Y = w.y - u * (z ? 50 : 10); Pen::Text o; o.mid = true; o.s = w.r; o.grow = w.txt.size() > 3 ? .07f : 0; const float lw = std::max(2.4f, w.h * .17f); if (!z) { o.w = lw + 7; o.col = &BG; p.write(w.txt, X, Y, w.h * s, o); } o.w = lw; o.col = nullptr; p.write(w.txt, X, Y, w.h * s, o); p.ink.alpha = 1; }
        strip(); top();
    }
    /* the "?" and the cup, drawn by the same hand (what they do is JUCE's part) */
    std::string stems = "STEMS";            /* the word beside the cup: every drum as its own WAV */
    void helpers()
    {
        p.warp = nullptr; word(stems, 936, 42, 15, 56); p.ring(1052, 42, 17, 17, cu(242, 2.8f)); word("?", 1053, 42, 17, 55); { Style o = st(243, 2.8f); o.closed = true; p.draw({ { 984, 32 }, { 986, 50 }, { 990, 54 }, { 1002, 54 }, { 1006, 50 }, { 1008, 32 } }, o); } p.arc(1008, 41, 8, 7, -1.4, 1.5, cu(244, 2.6f)); for (float q : { 991.f, 1000.f }) p.draw({ { q, 27 }, { q + 3, 23 }, { q - 1, 19 }, { q + 2, 15 } }, cu(q, 2));
    }
    /* where an arm is, and where it would hit that drum (for the tests) */
    P tipOf(int i) const { const auto &q = arm[i].now; return { q.hand.x + q.stick.x, q.hand.y + q.stick.y }; }
    P handOf(int i) const { return arm[i].now.hand; }
    P skinOf(int lane, int i) const { return contact(lane, i); }
    float turning() const { return spin; }
    /* what lies under the mouse: a knob or a word (hot), or a drum and the stroke it gives there (art) */
    struct Under { int hot = NONE, art = -1; };
    Under under(float x, float y, const View &v) const
    {
        for (int i = 0; i < KNOBS; i++) if (std::hypot(x - SPOT[i].x, y - SPOT[i].y) < SPOT[i].r + 9) return { i, -1 };
        if (std::hypot(x - 64, y - 676) < 33 || (y > 648 && y < 704 && x > 96 && x < 196)) return { H_PLAY, -1 };
        const float nw = nameWidth(v); if (y < 62 && x < 58) return { H_PREV, -1 }; if (y < 80 && x < 72 + nw) return { H_NAME, -1 }; if (y < 62 && x < 110 + nw) return { H_NEXT, -1 };
        if (y > 600) return {}; auto in = [&](int k, float s = 1, float oy = 0) { const auto &q = B[k]; const float a = (x - q.x) / (q.rx * s), b = (y - q.y - oy) / (q.ry * s); return a * a + b * b; };
        const auto &h = B[bd::HAT]; if (in(bd::HAT, 1.05f, 2) < 1.6f && std::abs(x - h.x) < h.rx + 4) return { H_LANE + bd::HAT, std::abs(x - h.x) > h.rx * .55f ? bd::A_HATO : bd::A_HAT }; if (std::hypot(x - h.x + 38, y - FLOOR + 10) < 34) return { H_LANE + bd::HAT, bd::A_HATF };
        auto shell = [&](int k) { const auto &q = B[k]; return std::abs(x - q.x) < q.rx && y > q.y && y < q.y + q.h + q.ry * .8f; };
        { const float q = in(bd::SNARE); if (q < 1.12f) return { H_LANE + bd::SNARE, q > .62f ? bd::A_RIM : bd::A_SNARE }; if (shell(bd::SNARE)) return { H_LANE + bd::SNARE, bd::A_STICK }; }
        for (int k : { bd::T16, bd::T18 }) if (in(k) < 1.12f || shell(k)) return { H_LANE + k, k == bd::T16 ? bd::A_T16 : bd::A_T18 };
        if (std::hypot(x - B[bd::KICK].x, y - B[bd::KICK].y) < B[bd::KICK].rx + 4) return { H_LANE + bd::KICK, bd::A_KICK };
        for (int k : { bd::T14, bd::T15 }) if (in(k) < 1.12f || shell(k)) return { H_LANE + k, k == bd::T14 ? bd::A_T14 : bd::A_T15 };
        for (int k : { bd::CRASH, bd::CHINA, bd::RIDE }) { const auto &q = B[k]; const float a = (x - q.x) / (q.rx + 6), b = (y - q.y - (x - q.x) * q.rot) / (q.ry + 9); if (a * a + b * b < 1) return { H_LANE + k, k == bd::CRASH ? bd::A_CRASH : k == bd::CHINA ? bd::A_CHINA : std::abs(x - q.x) < 24 ? bd::A_BELL : bd::A_RIDE }; }
        return {};
    }
    static float nameHeight(const View &v) { const float a = Pen::width(v.name, 22); return a > 190 ? 22 * 190 / a : 22; }
    static float nameWidth(const View &v) { return Pen::width(v.name, nameHeight(v)); }
private:
    struct Piece { float x, y, rx, ry, rot, h; int lugs; float hx, hy; bool up; float footX, footY; };
    /* the kit, seen from the front; hx, hy: where the stick lands */
    static constexpr Piece B[bd::NL] = {
        { 550, 452, 118, 118, 0, 0, 0, 550, 452, false, 0, 0 }, { 752, 392, 76, 21, 0, 44, 5, 748, 392, false, 0, 0 }, { 900, 322, 80, 15, 0, 0, 0, 862, 312, false, 900, FLOOR },
        { 634, 276, 62, 18, 0, 60, 4, 630, 276, false, 0, 0 }, { 466, 276, 66, 19, 0, 68, 4, 470, 276, false, 0, 0 }, { 336, 396, 76, 21, 0, 112, 5, 340, 396, false, 0, 0 }, { 142, 420, 86, 23, 0, 108, 5, 150, 420, false, 0, 0 },
        { 766, 164, 94, 18, .13f, 0, 0, 718, 152, true, 828, FLOOR }, { 182, 262, 112, 22, -.09f, 0, 0, 226, 252, true, 250, FLOOR }, { 338, 158, 84, 17, -.14f, 0, 0, 372, 150, true, 398, 470 } };
    static constexpr P WORDAT[bd::NL] = { { 0, 0 }, { 868, 382 }, { 992, 266 }, { 700, 238 }, { 402, 238 }, { 262, 352 }, { 62, 372 }, { 800, 112 }, { 122, 208 }, { 300, 112 } };
    static constexpr const char *WORD[bd::NA] = { "BUMM", "BA", "KLACK", "TOCK", "TS", "TSS", "TSSS", "TS", "DUM", "DUM", "DOMM", "DOMM", "TSSSS", "DING", "PLING", "KSSH" };
    struct State { float v = 0, f = 0; double at = -9; int art = 0, side = 1; } part[bd::NL];
    struct Word { int lane; std::string txt; float x, y; double t; float h, life; double r; }; std::vector<Word> words;
    struct Last { double t = -9; int lane = -1; float v = 0; bool open = false; };
    /* stick: from the hand to its tip; cock: how far the arm is thrown back over the head */
    struct Pose { P hand { 0, 0 }, stick { 0, 0 }; float cock = 0; };
    struct Blow { P from { 0, 0 }, at { 0, 0 }; double t = -9; float k = 0; };
    struct Arm { Last last; std::vector<Last> list; Pose now, off; double offFrom = -9, offUntil = -9, hit = -9; P trail[6] {}; double trailAt[6] { -9, -9, -9, -9, -9, -9 }; Blow blow; bool drawn = false; int trick = 0; double trickAt = -9, was = -9; Pose raw; std::vector<Last> soon; List path; struct Smear { List path; P tip { 0, 0 }; double t = -9; } smear[3]; } arm[2];
    const View *V = nullptr; double now = 0, lastAny = 0, openAt = -9, phase = 0, nextHic = 0, hicAt = -9, nextZ = 0, startledAt = -9; float rows[3] {}, excited = 0, gaze[2] {}, asleep = 0, drowsy = 0, nap = 0, tired = .6f, swing = 0, tx = 0, hx = 0, tilt = 0, reach = 0, slam = 0, wind = 0, opens = 0; int planned = -1, dealt = -1; float plannedFor = -1; double loop = 1, beat = 0; bool grooved = false; std::vector<Last> past;
    enum Act { TIME, SWAP, PIN, KNOT, OVER }; int act = TIME, lap = 0; float stunt = 0, spin = 0, tuck = 0, hop = 0, knot = 0, above = 0, rock = 0; double place = 0;
    struct Ease { float v = 0; bool on = false; } eases[24];
    float ease(int i, float to) { auto &e = eases[i]; if (!e.on) { e.v = to; e.on = true; } e.v += (to - e.v) * .12f; return e.v; }
    static Style st(double s, float w = 3, const Tone *col = nullptr) { Style o; o.s = s; o.w = w; o.col = col; return o; }
    static Style cu(double s, float w = 3, const Tone *col = nullptr, const Tone *fill = nullptr) { Style o = st(s, w, col); o.curve = true; o.fill = fill; return o; }
    static Style ro(double s, float w, float rot, const Tone *col = nullptr, const Tone *fill = nullptr) { Style o = cu(s, w, col, fill); o.rot = rot; return o; }
    Tone shade(float f) const { return mix(BG, INK, std::min(1.f, f * 1.25f)); }
    static const Tone *inner(float f) { return f > .42f ? &BG : &INK; }
    float line(int k) const { return V->hover == H_LANE + k ? 4.2f : 3; }
    int age() const { return (int)(V->knob[H_AGE] + .5f); }
    static std::function<P(float, float)> hang(float cx, float rx, float a) { return [=](float x, float y) { const float u = (x - cx) / rx; return P { x, y + a * u * u }; }; }

    void cymbal(int k)
    {
        const auto &q = B[k]; const auto &s = part[k]; p.warp = hang(q.x, q.rx, ease(k, V->sag[k]) * 26); const double e = now - s.at; const float rot = q.rot + (V->calm ? 0 : (float)(std::exp(-e / .55) * std::sin(e * 19)) * (.2f + .17f * heat()) * s.v * (float)s.side), y = q.y; const Tone f = shade(s.f), *c = inner(s.f);
        p.ring(q.x, y, q.rx, q.ry, ro(q.x, line(k), rot, nullptr, &f));
        if (k == bd::CHINA) { p.ring(q.x, y, q.rx * .78f, q.ry * .72f, ro(5, 2.2f, rot, c)); for (float u : { -1.f, 1.f }) { const float ex = q.x + u * q.rx * std::cos(rot), ey = y + u * q.rx * std::sin(rot); p.draw({ { ex, ey }, { ex + u * 7, ey - 9 } }, st(3 + u, 3)); } }
        else { p.arc(q.x, y, q.rx * .76f, q.ry * .72f, .25, 1.5, ro(11, 2, rot, c)); p.arc(q.x, y, q.rx * .52f, q.ry * .5f, 1.7, 2.9, ro(12, 2, rot, c)); p.arc(q.x, y, q.rx * .7f, q.ry * .68f, 3.5, 4.2, ro(13, 1.8f, rot, c)); }
        p.arc(q.x, y - 2, q.rx * .2f, q.ry * .75f, 3.1, 6.3, ro(14, 2.4f, rot, c));
        if (age() > 1) { const float u = k == bd::CRASH ? -1.f : 1.f, C = std::cos(rot), Z = std::sin(rot); auto at = [&](float r, float h) { return P { q.x + u * q.rx * r * C - h * Z, y + u * q.rx * r * Z + h * C }; }; p.draw({ at(.93f, 5), at(.8f, 1), at(.72f, 5), at(.58f, 1) }, st(17, 2.4f, c)); }      /* a crack from the rim */
        p.draw({ { q.x, y - q.ry * .7f }, { q.x + 1, y - q.ry * .7f - 13 } }, st(15, 3)); p.ring(q.x + 1, y - q.ry * .7f - 13, 5, 3.4f, cu(16, 2.2f, nullptr, &BG)); p.warp = nullptr;
    }
    void stand(float x, float y, float fx, float fy, bool plain)
    {
        p.draw({ { x, y }, { x + (fx - x) * .15f, y + (fy - y) * .3f }, { fx, fy - 46 } }, cu(x, 3)); if (!plain) { p.draw({ { fx, fy - 48 }, { fx - 34, fy } }, st(x + 1)); p.draw({ { fx, fy - 48 }, { fx + 32, fy + 1 } }, st(x + 2)); p.draw({ { fx, fy - 50 }, { fx + 3, fy - 8 } }, st(x + 3, 2.4f)); }
        p.ring(x + (fx - x) * .4f, y + (fy - y) * .42f, 6, 5, cu(x + 4, 2.2f, nullptr, &BG));
    }
    void drum(int k)
    {
        const auto &q = B[k]; const auto &s = part[k]; const float a = ease(k, V->sag[k]), X = q.x, Y0 = q.y, RX = q.rx, RY = q.ry, HH = q.h;      /* SAG: it slumps into itself */
        std::function<P(float, float)> slump = [=](float x, float y) { const float u = std::clamp((x - X) / RX, -1.f, 1.f), t = std::clamp((y - Y0 + RY) / (HH + RY), 0.f, 1.f); return P { x + (x - X) * .10f * a * std::sin(t * 3.14f) + a * 5 * (1 - t), y + a * (9 * (1 - u * u) * (1 - t) + 5 * u * (1 - t) + 4) }; };
        const double e = now - s.at; const float b = V->calm ? 0 : (float)std::exp(-e / .09) * (6 + 9 * heat()) * s.v, x = q.x, y = q.y + b * .5f, rx = q.rx, ry = q.ry, h = q.h; const Tone f = shade(s.f), *c = inner(s.f);
        if (k == bd::T16 || k == bd::T18) for (float u : { -.86f, .1f, .88f }) { const float lx = x + u * rx, ly = y + h * .55f + (1 - u * u) * ry; p.draw({ { lx, ly }, { lx + u * 7, FLOOR + (std::abs(u) < .5f ? 4.f : 0.f) } }, st(u * 9 + 4)); }
        if (k == bd::SNARE) { p.draw({ { x, y + h + ry - 4 }, { x, FLOOR - 40 } }, st(41)); p.draw({ { x, FLOOR - 42 }, { x - 40, FLOOR } }, st(42)); p.draw({ { x, FLOOR - 42 }, { x + 38, FLOOR } }, st(43)); p.draw({ { x, y + h + 34 }, { x - 50, y + h + 6 } }, st(44)); p.draw({ { x, y + h + 34 }, { x + 50, y + h + 6 } }, st(45)); }
        p.warp = slump; { List body { { x + rx, y } }; for (auto &v : Pen::oval(x, y + h, rx * .985f, ry, 0, 0, 3.14159265, 9)) body.push_back(v); body.push_back({ x - rx, y }); Style o = st(x, 0); o.fill = &f; p.draw(body, o); }
        p.draw({ { x - rx, y }, { x - rx * .985f, y + h } }, st(x + 1, line(k))); p.draw({ { x + rx, y }, { x + rx * .985f, y + h } }, st(x + 2, line(k))); p.arc(x, y + h, rx * .985f, ry, 0, 3.14159265, cu(x + 3, line(k)));
        p.arc(x, y + 11, rx, ry, .06, 3.08, cu(x + 4, 2.2f, c)); if (h > 50) p.arc(x, y + h - 11, rx, ry, .06, 3.08, cu(x + 5, 2.2f, c));
        for (int i = 0; i < q.lugs; i++) { const float t = .5f + 2.14159f * (float)i / (float)(q.lugs - 1), lx = x + std::cos(t) * rx, dy = std::sin(t) * ry, a0 = y + 17 + dy, z = y + (h > 50 ? h - 16 : h - 5) + dy; if (h > 90) { p.draw({ { lx, a0 }, { lx, a0 + 24 } }, st(i + 60, 4.2f, c)); p.draw({ { lx, z - 22 }, { lx, z } }, st(i + 70, 4.2f, c)); } else p.draw({ { lx, a0 + 3 }, { lx + 1, z - 3 } }, st(i + 60, 4, c)); }
        p.ring(x, y, rx, ry, cu(x + 6, line(k), nullptr, &f)); p.ring(x, y + 1, rx * .87f, ry * .8f, cu(x + 7, 1.8f, c));
        if (age() && (k == bd::SNARE || k == bd::T16 || age() > 1)) { const float px = x + (k == bd::T14 || k == bd::SNARE ? -.34f : .3f) * rx, py = y + 2, w = rx * .2f; p.draw({ { px - w, py - 4 }, { px + w, py + 4 } }, st(x + 9, 5, c)); p.draw({ { px - w, py + 4 }, { px + w, py - 4 } }, st(x + 10, 5, c)); }      /* gaffer tape */
        if (e < .3 && !V->calm) p.ring(x, y + 1, rx * (.2f + (float)e * 2), ry * (.2f + (float)e * 2), cu(x + 8, 2.4f, c)); p.warp = nullptr;
    }
    void kick()
    {
        const auto &q = B[bd::KICK]; const auto &s = part[bd::KICK]; const double e = now - s.at; const float b = V->calm ? 0 : (float)std::exp(-e / .1) * s.v, r = q.rx + b * 4, X = q.x, Y = q.y, R0 = q.rx; const Tone f = shade(s.f), *c = inner(s.f);
        p.draw({ { X - r * .8f, Y + r * .55f }, { X - r * 1.02f, FLOOR + 2 } }, st(81, 3.4f)); p.draw({ { X + r * .8f, Y + r * .55f }, { X + r * 1.02f, FLOOR + 2 } }, st(82, 3.4f));
        const float ks = ease(bd::KICK, V->sag[bd::KICK]); p.warp = [=](float x, float y) { const float v = (y - Y) / R0, u = (x - X) / R0; return P { x + (x - X) * .07f * ks * std::max(0.f, v + .2f), y + ks * 7 * (1 - u * u) * (v < 0 ? 1 : .15f) }; };
        p.ring(X, Y, r, r, cu(83, line(bd::KICK), nullptr, &BG)); p.ring(X, Y, r - 13, r - 13, cu(84, 2.6f, nullptr, &f));
        for (int i = 0; i < 10; i++) { const float t = (float)i * .6283f + .31f, x = std::cos(t), y = std::sin(t); p.draw({ { X + x * (r + 5), Y + y * (r + 5) }, { X + x * (r - 16), Y + y * (r - 16) } }, st(90 + i, 5)); }
        if (e < .22 && !V->calm) for (float u : { -1.f, 1.f }) for (float w : { -.3f, 0.f, .3f }) { const float t = w + (u < 0 ? 3.14159f : 0), a = r + 14 + (float)e * 60, z = a + 12 * (1 - (float)e / .22f); p.draw({ { X + std::cos(t) * a, Y + 78 + std::sin(t) * a * .4f }, { X + std::cos(t) * z, Y + 78 + std::sin(t) * z * .4f } }, st(85 + w)); }
        const char *txt[3] { "BA", "DUM", "TSSS" }; for (int i = 0; i < 3; i++) { const float w = rows[i], hgt = 33 * (1 + .3f * w); Pen::Text o; o.mid = true; o.col = c; o.s = 20 + i; o.w = 4.2f + 2.4f * w; p.write(txt[i], X + 2, Y - 47 + (float)i * 48 - (V->calm ? 0 : w * 5), hgt, o); } p.warp = nullptr;
    }
    void hat()
    {
        const auto &q = B[bd::HAT]; const auto &s = part[bd::HAT]; const double e = now - s.at; const float w = V->calm ? 0 : (float)(std::exp(-e / .25) * std::sin(e * 24)) * (.09f + .05f * heat()) * s.v, gap = hatGap(), foot = 1 - (gap - 7) / 13; const Tone f = shade(s.f), *c = inner(s.f);
        stand(q.x, q.y + 12, q.footX, q.footY, false); { Style o = st(101, 2.8f); o.closed = true; o.fill = &BG; p.draw({ { q.x - 12, FLOOR - 3 }, { q.x - 58, FLOOR - 24 + foot * 14 }, { q.x - 64, FLOOR - 16 + foot * 14 }, { q.x - 20, FLOOR + 3 } }, o); }
        const float hs = ease(bd::HAT, V->sag[bd::HAT]); p.warp = hang(q.x, q.rx, hs * 15); p.ring(q.x, q.y + 7, q.rx, q.ry, cu(102, line(bd::HAT), nullptr, &f)); p.warp = hang(q.x, q.rx, hs * 21); p.ring(q.x, q.y - gap + 7, q.rx, q.ry, ro(103, line(bd::HAT), w, nullptr, &f));
        p.arc(q.x, q.y - gap + 7, q.rx * .72f, q.ry * .68f, .3, 1.5, ro(104, 2, w, c)); p.arc(q.x, q.y - gap + 7, q.rx * .5f, q.ry * .5f, 1.8, 3, ro(105, 2, w, c)); p.arc(q.x, q.y - gap + 5, q.rx * .2f, q.ry * .8f, 3.1, 6.3, cu(106, 2.4f, c)); p.warp = nullptr; p.draw({ { q.x, q.y - gap - 5 }, { q.x, q.y - gap - 34 } }, st(107));
    }
    /* ---- the arms. 0 is his right one, on the left of the picture: it keeps the time on hat, ride and crash, over the other one. 1 is his left:
     * the snare. Rolls and fills go from hand to hand */
    float heat() const { return V->calm ? 0 : std::clamp((V->knob[H_DRIVE] - .2f) / .8f, 0.f, 1.f); }      /* what HAUDRAUF puts on top of its usual place */
    static float smooth(float x) { x = std::clamp(x, 0.f, 1.f); return x * x * (3 - 2 * x); }
    static P mixed(P a, P b, float t) { return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t }; }
    /* the foot opens the hat for an open stroke, a moment ahead of the stick if he knows it, and between two chicks while he rides elsewhere */
    float hatGap() const { const double e = now - openAt; const auto &s = part[bd::HAT]; return 7 + std::max(opens * 13, e >= 0 && e < 2.2 ? 13 * (float)std::exp(-e / .9) : s.art == bd::A_HATF ? 9 * smooth((float)(now - s.at - .14) / .2f) * (1 - smooth((float)(now - s.at - 2) / .5f)) : 0.f); }
    P shoulder(int i) const { return turned({ (i ? 600.f : 500.f) + tx, 206 + 15 * tired + (i ? 1.f : -1.f) * tilt * 60 + slam * 8 - arm[i].now.cock * 13 }); }
    /* where the stick lands: on the skin or the metal as it hangs now (SAG) */
    P contact(int k, int i) const
    {
        const auto &q = B[k]; const float x = q.hx + (i ? 9.f : -9.f), u = (x - q.x) / q.rx, a = eases[k].v, t = 1 - q.ry / (q.h + q.ry);
        return { x, q.hy + (k == bd::HAT ? a * 21 * u * u + 7 - hatGap() : k >= bd::CRASH ? a * 26 * u * u : a * (9 * (1 - u * u) * t + 5 * u * t + 4)) };
    }
    /* from the hand to the tip at the moment of the stroke: hands apart, tips together, and always coming from his side */
    static P grip(int k, int i)
    {
        const float to = B[k].hx - (i ? 612.f : 488.f), x = std::clamp(to * .30f + (i ? -20.f : 20.f), -74.f, 74.f); if (!B[k].up) return { x, 50 };
        return { to < 0 ? std::min(x, -52.f) : std::max(x, 52.f), -24 };
    }
    /* what it costs to let hand i play this one. own, other: what the two hands did last */
    static double price(int i, const Last &e, const Last &own, const Last &other, int act = TIME)
    {
        static constexpr float LIKES[2][bd::NL] = { { 0, 90, 0, 40, 0, 0, 0, 0, 0, 0 }, { 0, 0, 320, 0, 40, 130, 200, 160, 500, 500 } }; const int k = e.lane; double c = LIKES[act == SWAP && (k == bd::HAT || k == bd::SNARE) ? 1 - i : i][k]; const double dt = e.t - own.t; if (act == PIN) c = c * .15 + (own.t > other.t && dt < .6 ? 400 : 0);      /* PIN: strictly in turns */
        if (own.lane >= 0) { const double need = own.lane == k ? .105 : .085 + std::hypot(B[k].hx - B[own.lane].hx, B[k].hy - B[own.lane].hy) / 2600.; if (dt < .045) c += 1e5; else if (dt < need) c += 200 + 900 * (need - dt) / need; }      /* no time to get there */
        const auto skin = [](int l) { return l == bd::SNARE || bd::isTom(l); }; if (skin(k) && skin(own.lane) && dt < .2 && own.t > other.t) c += 140;                                /* hand to hand */
        if (other.lane >= 0 && e.t - other.t < .25) { const int l0 = i ? other.lane : k, l1 = i ? k : other.lane; const float x = B[l0].hx - B[l1].hx; if (x > 20 && !(l1 == bd::SNARE && (l0 == bd::HAT || l0 == bd::CRASH))) c += x * .5f; }      /* no knots */
        return c;
    }
    static int cheaper(const Last &e, const Last &right, const Last &left, int act) { return price(0, e, right, left, act) <= price(1, e, left, right, act) ? 0 : 1; }
    /* his groove is known, so the hands can be there in time: every stroke of the loop, in seconds. The cheapest way through the whole loop
     * (two rounds, the second one counts). True if it is a new one */
    bool plan()
    {
        const int deal = stunt > .1f ? (lap % 64) * 16 + 1 + (int)(stunt * 12) : 0; float key = V->promille * 1000 + V->bpm; for (int l = 0; l < bd::NL; l++) key += V->sag[l] * (float)(3 * l + 2); if (planned == V->kit && dealt == deal && std::abs(plannedFor - key) < .01f) return false; const bool other = planned != V->kit || dealt != deal; dealt = deal; planned = V->kit; plannedFor = key;
        const auto &g = bd::GROOVES[V->kit]; const double sp = 15 / V->bpm; loop = g.bars * 16 * sp; const float a = V->promille <= 1 ? V->promille : 1 + .25f * (V->promille - 1); std::vector<Last> all;
        for (int b = 0; b < g.bars; b++) for (auto &r : g.bar[b].rows) if (r.steps && r.art != bd::A_KICK && r.art != bd::A_HATF) for (int i = 0; i < 16; i++) if (r.steps[i] != '.') {
            const int l = bd::LANE_OF[r.art]; const float v = bd::velocityOf(r.steps[i]); const auto &lazy = bd::sagOf(l); all.push_back({ (b * 16 + i + a * (bd::push(V->kit, r.art, b * 16 + i, r.steps[i] == 'g') - bd::earliest(V->kit))) * sp + .001 * V->sag[l] * (lazy.late + lazy.lazy * (1 - v)) + .004, l, v, r.art == bd::A_HATO });
        }
        std::sort(all.begin(), all.end(), [](auto &x, auto &y) { return x.t < y.t; }); const int n = (int)all.size(), M = 2 * n; auto at = [&](int e) { if (e < 0) return Last {}; Last q = all[(size_t)(e % n)]; q.t += e < n ? 0 : loop; return q; };
        auto kind = [&](int e) { return turn((int)(all[(size_t)(e % n)].t / sp / 16) + lap * g.bars); };
        /* a state: this hand played stroke e, the other one was last at e - 1 - back */
        constexpr int BACK = 24; struct Step { double cost = 1e18; int hand = 0, back = 0; }; std::vector<Step> way((size_t)(M * 2 * BACK)); auto cell = [&](int e, int h, int b) -> Step & { return way[(size_t)((e * 2 + h) * BACK + b)]; };
        for (int h = 0; h < 2; h++) cell(0, h, 0).cost = price(h, at(0), {}, {}, kind(0));
        for (int e = 1; e < M; e++) for (int h = 0; h < 2; h++) for (int b = 0; b < BACK; b++) { const Step from = cell(e - 1, h, b); if (from.cost > 1e17) continue; const int o = e - 2 - b;
            const double same = from.cost + price(h, at(e), at(e - 1), at(o), kind(e)), swap = from.cost + price(1 - h, at(e), at(o), at(e - 1), kind(e)); const int nb = std::min(BACK - 1, b + 1); if (auto &c = cell(e, h, nb); same < c.cost) c = { same, h, b }; if (auto &c = cell(e, 1 - h, 0); swap < c.cost) c = { swap, h, b }; }
        int h = 0, b = 0; for (int i = 0; i < 2 * BACK && M > 0; i++) if (cell(M - 1, i / BACK, i % BACK).cost < cell(M - 1, h, b).cost) { h = i / BACK; b = i % BACK; }
        for (auto &m : arm) m.list.clear(); for (int e = M - 1; e >= n; e--) { arm[h].list.push_back(all[(size_t)(e - n)]); const Step q = cell(e, h, b); h = q.hand; b = q.back; } for (auto &m : arm) std::reverse(m.list.begin(), m.list.end()); return other;
    }
    /* ---- the show. The tempo turns it on: from 100 BPM he starts to play around, at 170 there is no holding him. One hand keeps the time, the
     * other one does something silly and is back for its stroke. Every bar has its act:
     *   SWAP  the hands change drums      PIN   both arms go round like windmills, stroke by stroke in turns
     *   KNOT  the arms get tangled up     OVER  he plays the hat with the arm over his head
     * and at the end of every fourth bar he turns a somersault behind the kit */
    void startle() { startledAt = now; drowsy = .6f; nap = 0; asleep = 0; words.erase(std::remove_if(words.begin(), words.end(), [](auto &w) { return w.lane == -1; }), words.end()); words.push_back({ -2, "HUH?", 446, 66, now, 20, 1.1f, 5 }); }
    float shock() const { const double e = now - startledAt; return e < 0 || e > 1.1 ? 0 : 1 - smooth((float)(e - .55) / .55f); }
    enum Trick { NOTHING, TWIRL, HIGH, MILL };
    int turn(int bar) const { static constexpr int PLAY[8] = { TIME, PIN, OVER, SWAP, KNOT, PIN, SWAP, KNOT }; static constexpr float FROM[5] = { 0, .15f, .33f, .45f, .28f }; const int a = PLAY[(((bar + 3 * (bar >> 3)) % 8) + 8) % 8]; return stunt >= FROM[a] ? a : TIME; }
    int turn(double t) const { return turn((int)std::floor((V->groove ? beat + lap * loop * V->bpm / 15 + (t - now) * V->bpm / 15 : t * V->bpm / 15) / 16)); }
    /* after rotation and somersault */
    P turned(P q) const { const float k = 1 - .44f * tuck, x = (q.x - 550) * k, y = (q.y - 345) * k, C = std::cos(spin), Z = std::sin(spin); return { 550 + x * C - y * Z, 345 + hop + x * Z + y * C }; }
    void perform(float dt)
    {
        const bool plays = V->groove || now - std::max(arm[0].last.t, arm[1].last.t) < 1.2; stunt += ((plays && !V->calm ? std::clamp((V->bpm - 100) / 70, 0.f, 1.f) : 0.f) - stunt) * std::min(1.f, dt * 5); if (stunt < .004f) stunt = 0;
        place = V->groove ? beat + lap * loop * V->bpm / 15 : now * V->bpm / 15; act = plays ? turn(now) : (int)TIME; const float in = (float)std::fmod(place, 16.), quick = std::min(1.f, dt * 9);
        knot += ((act == KNOT && in < 14.5f ? 1.f : 0.f) - knot) * quick; above += ((act == OVER ? 1.f : 0.f) - above) * quick;
        const int bar = (int)std::floor(place / 16); const bool roll = plays && stunt > .5f && bar % 4 == 3 && in > 6; const float u = roll ? smooth((in - 6) / 9) : 0, dir = bar % 8 == 3 ? 1.f : -1.f;
        const float want = stunt * (.21f * (float)std::sin(place * .3927) + .05f * (float)std::sin(place * 1.5708)); rock += (want - rock) * std::min(1.f, dt * 14); spin = rock * (1 - (roll ? std::sin(u * 3.14159f) : 0)) + dir * u * 6.28319f; tuck = roll ? .5f - .5f * std::cos(u * 6.28319f) : 0; hop = -stunt * 9 * std::abs((float)std::sin(place * .7854)) - (now - startledAt < 1 && now >= startledAt ? 26 * (float)std::exp(-(now - startledAt) / .13) : 0); spin += nap * .06f;
    }
    int pick(int i, float gap, const Last &L, const Last &N) const
    {
        if (stunt < .05f || gap < .27f || tuck > 0) return NOTHING; const int k = turn((L.t + N.t) / 2); if (k == KNOT || (k == OVER && i == 0)) return TWIRL; const double h = hash(std::floor(N.t * V->bpm / 60) * 3.7 + i * 11);
        return gap < .33f || stunt < .17f ? TWIRL : k == PIN ? MILL : h < .62 ? MILL : h < .84 ? HIGH : TWIRL;
    }
    /* full circles with the whole arm: up from the drum, in front of him to the inside, over the head, out to the side and down on the drum from above */
    Pose mill(int i, const Last &L, const Last &N, float s, float gap)
    {
        const float T = std::min(gap, 1.5f), u = std::clamp(1 - (gap - s) / T, 0.f, 1.f), turns = std::clamp(std::round(T / (.50f - .10f * stunt)), 1.f, 3.f); const P S = shoulder(i), g0 = grip(L.lane, i), g1 = grip(N.lane, i), c0 = contact(L.lane, i), c1 = contact(N.lane, i), a { c0.x - g0.x, c0.y - g0.y }, b { c1.x - g1.x, c1.y - g1.y };
        const float side = b.x < S.x - 20 ? -1.f : 1.f, rx = 118 + 40 * stunt, ry = std::max(70.f, (b.y - 26) / 2), f = 1.75f + (5.15f + 6.28319f * (turns - 1)) * (.62f * u + .38f * u * u), in = smooth(u / .16f), out = smooth((1 - u) / .20f), lag = f - .7f; const P C { S.x + (b.x - S.x) * .4f, b.y - ry };
        P hand { C.x + side * rx * std::cos(f), C.y + ry * std::sin(f) }, k { side * 84 * std::cos(lag), 84 * std::sin(lag) }; hand = mixed({ a.x, a.y - 420 * u }, hand, in); hand = mixed({ b.x, b.y - 620 * (1 - u) * (1 - u) }, hand, out);
        k = mixed({ g0.x, g0.y - 300 * u }, k, in); k = mixed({ g1.x, g1.y - 900 * (1 - u) }, k, out); const float len = std::hypot(k.x, k.y); if (len > 86) k = { k.x * 86 / len, k.y * 86 / len }; return { hand, k, 0 };
    }
    /* notes from outside: does it go on as it did before? The longest stretch that fits the last strokes tells what comes next */
    void foresee()
    {
        for (auto &m : arm) m.soon.clear(); const int n = (int)past.size(); constexpr int LOOK = 7; if (n < 2 * LOOK - 2) return; const double end = past.back().t; auto there = [&](const Last &e, double t) { for (int j = n - 1; j >= 0 && past[(size_t)j].t > t - .04; j--) if (past[(size_t)j].lane == e.lane && past[(size_t)j].t < t + .04) return true; return false; };
        double span = 0; for (int j = 0; j < n - 3 && span == 0; j++) { const double P0 = end - past[(size_t)j].t; if (past[(size_t)j].lane != past.back().lane || P0 < .4 || P0 > 12 || past[(size_t)(n - LOOK)].t - P0 < past[0].t - .02) continue; bool fits = true; for (int q = n - LOOK; q < n && fits; q++) fits = there(past[(size_t)q], past[(size_t)q].t - P0); if (fits) span = P0; }
        if (span <= 0) return; Last s[2] { arm[0].last, arm[1].last }; int count = 0; for (auto &e : past) if (e.t > end - span + .03 && count < 14) { Last q = e; q.t += span; const int h = cheaper(q, s[0], s[1], turn(q.t)); s[h] = q; arm[h].soon.push_back(q); count++; }
    }
    /* one arm now: between the stroke behind it and the one ahead, if that is known */
    Pose pose(int i, double &next)
    {
        Arm &a = arm[i]; Last L = a.last, N; next = 1e9; const float d = i ? 1.f : -1.f, big = heat(), mild = (.72f + .28f * std::min(1.f, V->knob[H_DRIVE] / .2f)) * (1 - .4f * nap);
        if (V->groove && V->at >= 0 && !a.list.empty()) { const auto &l = a.list; const double T = beat * 15 / V->bpm; size_t j = 0; while (j < l.size() && l[j].t <= T) j++; const auto &pr = l[(j + l.size() - 1) % l.size()], &nx = l[j % l.size()]; Last c = pr; c.t = now - (T - pr.t + (j ? 0 : loop)); if (c.t > L.t) L = c; N = nx; N.t = now + (nx.t - T) + (j < l.size() ? 0 : loop); next = N.t - now; if (N.open) opens = std::max(opens, smooth((float)(1 - next / .09))); }
        else for (auto &e : a.soon) if (e.t > L.t + .04 && e.t > now - .05) { N = e; next = N.t - now; if (N.open) opens = std::max(opens, smooth((float)(1 - next / .09))); break; }
        const P rest { (i ? 616.f : 484.f) + tx * .6f, 262 + (V->calm ? 0 : (float)std::sin(now * 2.1 + i) * 3) + asleep * 20 }, up { d * 52, -50 + asleep * 26 }; if (L.lane < 0 && N.lane < 0) return { rest, up, 0 };
        if (L.lane < 0) { L = N; L.t = now - 9; } const float s = (float)std::max(0., now - L.t); P c = contact(L.lane, i), g = grip(L.lane, i); int to = N.lane < 0 ? L.lane : N.lane;
        const float gone = (float)(N.lane < 0 ? 0 : N.t - L.t); if (std::abs(L.t - a.trickAt) > .02) { a.trickAt = L.t; a.trick = N.lane < 0 ? NOTHING : pick(i, gone, L, N); } const int trick = N.lane < 0 ? NOTHING : a.trick; if (trick == MILL) return mill(i, L, N, s, gone);
        /* after a stroke the stick jumps up a little and waits. With HAUDRAUF it waits high */
        auto swing = [&](int k, float v) { return std::pow(big, .75f) * std::clamp((v - .3f) / .45f, 0.f, 1.f) * (k == bd::HAT ? .5f : k == bd::RIDE ? .55f : 1.f); }; const float jump = 1 - std::exp(-s / .035f);
        float hh = (17 + 12 * L.v + 26 * L.v * (1 + big) * std::exp(-s / .11f)) * mild * jump, ht = hh, ch = 0, ct = 0;
        if (N.lane < 0) { const float w = (1 - std::exp(-std::max(0.f, s - .05f) / .13f)) * (1 - smooth((s - .8f) / .5f)); ch = ct = swing(L.lane, L.v) * w * .8f; hh += big * 22 * w; ht = hh; }
        else {
            const double gap = std::max(.03, N.t - L.t), T = std::min(.46, gap * .95); const float x = std::clamp((float)(1 - (N.t - now) / T), 0.f, 1.f), amp = std::clamp((float)gap / .34f, .3f, 1.f), top = (15 + 60 * N.v) * amp * mild * (1 + .9f * big), sw0 = swing(N.lane, N.v) * std::clamp(((float)gap - .13f) / .27f, 0.f, 1.f), sw = trick == HIGH ? .95f : sw0, e = smooth(x / .74f), PEAK = trick == HIGH ? .72f : .62f;
            c = mixed(c, contact(N.lane, i), e); g = mixed(g, grip(N.lane, i), e);
            if (x < PEAK) { const float w = trick == HIGH ? smooth(x / PEAK * 2.2f) : smooth(x / PEAK); hh += (top - hh) * w; ht = hh; ch = ct = sw * w; }                                                                       /* up, and back */
            else { const float z = (x - PEAK) / (1 - PEAK), a0 = 1 - std::pow(z, 1.7f), a1 = 1 - std::pow(z, 2.7f); hh = top * a0; ht = top * a1; ch = sw * a0; ct = sw * a1; }      /* the hand leads, the tip whips after it */
        }
        P hand { c.x - g.x, c.y - g.y - hh * .45f }, st { g.x, g.y + hh * .45f - ht };
        /* thrown back: over his own shoulder, or beside the ear for what lies on the other side. The hat has a cymbal above it */
        const float far = B[to].hx - (i ? 600.f : 500.f), over = smooth((-d * far - 40) / 150); const P high = to == bd::HAT ? P { hand.x - 34, hand.y - 62 } : P { (i ? 664 - 192 * over : 436 + 192 * over) + tx, 74 + 44 * over }, back { -std::clamp(far / 90, -1.f, 1.f) * 40, -78 };
        const float len = std::hypot(st.x, st.y); hand = mixed(hand, trick == HIGH ? P { (i ? 668.f : 432.f) + tx + 16 * (float)std::sin(now * 27 + i), 62 + 9 * (float)std::cos(now * 23) } : high, ch); st = mixed(st, back, ct); const float is = std::max(1.f, std::hypot(st.x, st.y)), want = std::min(90.f, len + (88 - len) * ct); st = { st.x * want / is, st.y * want / is };
        if (tuck <= 0) { const P m = turned({ 550 + hx, 112 + 17 * tired }); const float vx = (hand.x - m.x) / 80, vy = (hand.y - m.y) / 86, r = std::max(.05f, std::hypot(vx, vy)), k = std::pow(1 + std::pow(r, -8.f), .125f); if (r < 2) { const P q { m.x + vx * k * 80, m.y + vy * k * 86 }; const float w = smooth((r - .85f) / .25f); st.x -= (q.x - hand.x) * w; st.y -= (q.y - hand.y) * w; hand = q; } }      /* not through the face; the tip stays where it is */
        if (trick == TWIRL) { const float n = std::max(1.f, std::floor(gone / .3f)), a0 = d * 6.28319f * n * smooth((s / gone - .10f) / .62f), C = std::cos(a0), Z = std::sin(a0); st = { st.x * C - st.y * Z, st.x * Z + st.y * C }; }
        Pose o { hand, st, ch }; if (N.lane < 0 && s > 1.5f) { const float u = smooth((s - 1.5f) / .5f); o = { mixed(hand, rest, u), mixed(st, up, u), ch * (1 - u) }; } return o;
    }
    void move(bool cut, float dt)
    {
        float x = 0; slam = wind = opens = 0; const float big = heat();
        for (int i = 0; i < 2; i++) {
            auto &a = arm[i]; double next; Pose q = pose(i, next); const double at = a.trickAt; const bool fresh = std::abs(at - a.was) > .02; a.was = at; const float leap = std::hypot(q.hand.x - a.raw.hand.x, q.hand.y - a.raw.hand.y); a.raw = q; if (a.drawn && (cut || (!fresh && leap > 60 + 5200 * dt))) { a.off = { { a.now.hand.x - q.hand.x, a.now.hand.y - q.hand.y }, { a.now.stick.x - q.stick.x, a.now.stick.y - q.stick.y }, a.now.cock - q.cock }; a.offFrom = now; a.offUntil = now + std::clamp(next * .9, .03, .26); }
            if (now < a.offUntil) { const float f = 1 - smooth((float)((now - a.offFrom) / (a.offUntil - a.offFrom))); q.hand.x += a.off.hand.x * f; q.hand.y += a.off.hand.y * f; q.stick.x += a.off.stick.x * f; q.stick.y += a.off.stick.y * f; q.cock += a.off.cock * f; }
            a.now = q; const P t { q.hand.x + q.stick.x, q.hand.y + q.stick.y }; x += a.drawn ? t.x - 550 : 0; wind = std::max(wind, q.cock);
            /* the moment it lands: the way it came and how hard */
            const bool g = V->groove && !a.list.empty(); double L = a.last.t; float v = a.last.v; int k = a.last.lane; if (g) { const double T = beat * 15 / V->bpm; for (auto &e : a.list) { const double u = now - T + e.t; if (u <= now && u > L) { L = u; v = e.v; k = e.lane; } } }
            if (k >= 0 && now - L < .05 && L - a.hit > .03) { a.hit = L; P from = t; for (int j = 0; j < 6; j++) if (now - a.trailAt[j] < .11 && a.trail[j].y < from.y) from = a.trail[j]; a.blow = { from, contact(k, i), now, v * (k == bd::HAT || k == bd::RIDE ? .7f : 1.f) * big }; }
            for (int j = 5; j > 0; j--) { a.trail[j] = a.trail[j - 1]; a.trailAt[j] = a.trailAt[j - 1]; } a.trail[0] = t; a.trailAt[0] = now; a.drawn = true;
        }
        const bool plays = V->groove || now - std::max(arm[0].last.t, arm[1].last.t) < 1.6; reach += ((plays && !V->calm ? std::clamp(x * .5f * .075f, -26.f, 26.f) : 0) - reach) * std::min(1.f, dt * 7);
        if (big > 0) for (int l : { bd::SNARE, bd::T14, bd::T15, bd::T16, bd::T18, bd::CRASH, bd::CHINA }) if (const double e = now - part[l].at; e < .6) slam = std::max(slam, big * part[l].v * (float)std::exp(-e / .09));
    }
    /* an arm from the shoulder to the hand: in front of him, over his head, or tangled up with the other one */
    static constexpr int JOINTS = 17;
    P along(const P *v, int n, float t) const { const float x = std::clamp(t, 0.f, 1.f) * (float)(n - 1); const int i = std::min((int)x, n - 2); const float f = x - (float)i; auto at = [&](int j) { return v[std::clamp(j, 0, n - 1)]; }; const P a = at(i - 1), b = at(i), c = at(i + 1), e = at(i + 2); auto one = [f](float p0, float p1, float p2, float p3) { return .5f * (2 * p1 + (p2 - p0) * f + (2 * p0 - 5 * p1 + 4 * p2 - p3) * f * f + (3 * p1 - p0 - 3 * p2 + p3) * f * f * f); }; return { one(a.x, b.x, c.x, e.x), one(a.y, b.y, c.y, e.y) }; }
    float twist(float v) const { return (float)(place * .3927) + 9.42478f * v; }
    List route(int i) const
    {
        const Pose &q = arm[i].now; const P s = shoulder(i), h = q.hand; const float d = i ? 1.f : -1.f, slack = std::clamp(1 - std::hypot(h.x - s.x, h.y - s.y) / 235, 0.f, 1.f), over = smooth((-d * (h.x - s.x) - 30) / 150), high = std::clamp((s.y - h.y) / 110, 0.f, 1.f);
        const P e { (s.x + h.x) / 2 + d * (16 + 66 * slack) * (1 - over), (s.y + h.y) / 2 + (24 * high - 6 * (1 - high) + 34 * slack) * (1 - over) + 34 * over }; const P plain[3] { s, e, h }; List o; for (int j = 0; j < JOINTS; j++) o.push_back(along(plain, 3, (float)j / (JOINTS - 1)));
        if (above > .02f && i == 0) { const float X = 550 + hx, Y = 112 + 17 * tired; const P v[6] { s, turned({ X - 92, Y - 4 }), turned({ X - 48, Y - 84 }), turned({ X + 40, Y - 88 }), turned({ X + 96, Y - 22 }), h }; for (int j = 0; j < JOINTS; j++) o[(size_t)j] = mixed(o[(size_t)j], along(v, 6, (float)j / (JOINTS - 1)), smooth(above)); }
        if (knot > .02f) {
            const P s0 = shoulder(0), s1 = shoulder(1), h0 = arm[0].now.hand, h1 = arm[1].now.hand, a { (s0.x + s1.x) / 2, (s0.y + s1.y) / 2 + 20 }, m { (h0.x + h1.x) / 2, (h0.y + h1.y) / 2 }, b = mixed(a, m, .80f); const float L = std::max(1.f, std::hypot(b.x - a.x, b.y - a.y)), nx = -(b.y - a.y) / L, ny = (b.x - a.x) / L, wide = std::min(23.f, L * .2f);
            for (int j = 2; j < JOINTS - 2; j++) { const float v = (float)(j - 2) / (JOINTS - 5), off = d * wide * std::cos(twist(v)); P c = mixed(a, b, v); c.y -= 16 * std::sin(v * 3.14159f); o[(size_t)j] = mixed(o[(size_t)j], { c.x + nx * off, c.y + ny * off }, smooth(knot)); } for (int j : { 1, JOINTS - 2 }) o[(size_t)j] = mixed(o[(size_t)j], mixed(o[(size_t)(j - 1)], o[(size_t)(j + 1)], .5f), smooth(knot));
        }
        return o;
    }
    /* the arms lie behind the drums, hands and sticks are in front of them */
    void limbs()
    {
        for (int i : { 1, 0 }) {
            auto &a = arm[i]; a.path = route(i);
            if (stunt > .25f && !V->calm) for (auto &m : a.smear) if (const double old = now - m.t; old < .075 && old > .008 && m.path.size() > 1) { p.ink.alpha = .19f * stunt * (float)(1 - old / .08); p.draw(m.path, cu(126 + i, 14)); p.ink.alpha = 1; }      /* too fast for the eye */
            if (now - a.smear[0].t > .026 || now < a.smear[0].t) { for (int j = 2; j > 0; j--) a.smear[j] = a.smear[j - 1]; List thin; for (int j = 0; j < JOINTS; j += 4) thin.push_back(a.path[(size_t)j]); a.smear[0] = { thin, { a.now.hand.x + a.now.stick.x, a.now.hand.y + a.now.stick.y }, now }; }
            Style o = cu(120 + i); o.a = 1 - .6f * knot; p.tube(a.path, 15, o);
        }
        if (knot > .35f) for (int j = 2; j < JOINTS - 2; j++) {      /* where the left arm winds over the right one */
            auto on = [&](int q) { return q >= 2 && q < JOINTS - 3 && std::sin(twist((float)(q - 2) / (JOINTS - 5))) > .2f; }; if (!on(j)) continue; int z = j; while (on(z + 1)) z++; const auto &l = arm[1].path; List inner; for (int q = j; q <= z; q++) inner.push_back(l[(size_t)q]); List outer = inner; outer.insert(outer.begin(), mixed(l[(size_t)j], l[(size_t)(j - 1)], .45f)); outer.push_back(mixed(l[(size_t)z], l[(size_t)(z + 1)], .45f));
            Style o = cu(121, 20.4f); o.a = .4f; if (inner.size() > 1) p.draw(inner, o); o.w = 15; o.col = &BG; p.draw(outer, o); j = z;
        }
    }
    void stick(int i)
    {
        const Pose &q = arm[i].now; const P h = q.hand, t { h.x + q.stick.x, h.y + q.stick.y }; const float u = std::max(1e-3f, std::hypot(q.stick.x, q.stick.y)), ux = q.stick.x / u, uy = q.stick.y / u; const Blow &b = arm[i].blow; const float e = (float)(now - b.t);
        if (b.k > .12f && e < .14f && !V->calm) {      /* the way it came down */
            const float dx = b.at.x - b.from.x, dy = b.at.y - b.from.y, L = std::hypot(dx, dy); if (L > 46) { p.ink.alpha = 1 - e / .14f; const float side = (i ? 1.f : -1.f) * (dy > 0 ? 1.f : -1.f), nx = dy / L * side, ny = -dx / L * side; for (int j = 0; j < 3; j++) { List w; const float z0 = .12f + .13f * (float)j, z1 = .92f - .12f * (float)j; for (int m = 0; m < 7; m++) { const float z = z0 + (z1 - z0) * (float)m / 6, a = std::sin(z * 3.14f) * L * .20f + (float)(j - 1) * 11; w.push_back({ b.at.x - dx * (1 - z) + nx * a, b.at.y - dy * (1 - z) + ny * a }); } Style o = cu(340 + j + i * 5, 2.6f - .4f * (float)j); o.a = .7f; p.draw(w, o); } p.ink.alpha = 1; }
        }
        if (stunt > .25f && !V->calm) for (auto &m : arm[i].smear) if (const double old = now - m.t; old < .075 && old > .008 && m.path.size() > 1) { p.ink.alpha = .30f * stunt * (float)(1 - old / .08); p.draw({ m.path.back(), m.tip }, st(136 + i, 5)); p.ink.alpha = 1; }
        Style o = st(130 + i); o.a = .7f; p.tube({ { h.x - ux * 24, h.y - uy * 24 }, t }, 4, o); p.ring(t.x, t.y, 6, 4.6f, ro(132 + i, 2, std::atan2(uy, ux), nullptr, &INK));
        p.ring(h.x, h.y, 12.5f, 11.5f, cu(134 + i, 3, nullptr, &BG)); for (float w : { -4.f, 1.5f, 7.f }) { Style f = st(136 + w, 2); f.a = .6f; p.draw({ { h.x + w - 1, h.y - 7 }, { h.x + w, h.y + 2 } }, f); }
        if (b.k > .3f && e < .11f && !V->calm) for (int j = 0; j < 6; j++) { const float a = -2.95f + .55f * (float)j + .2f * (float)(hash(b.t * 31 + j) - .5), r = 13 + e * 150, z = r + (9 + 20 * b.k) * (1 - e / .11f); p.draw({ { b.at.x + std::cos(a) * r, b.at.y + std::sin(a) * r * .8f }, { b.at.x + std::cos(a) * z, b.at.y + std::sin(a) * z * .8f } }, st(350 + j, 2 + 2 * b.k)); }
        if (b.k > .55f && e < .6f && !V->calm) for (int j = 0; j < 2 + (int)(b.k * 3); j++) {      /* splinters */
            const float r0 = (float)hash(b.t * 13 + j * 3), r1 = (float)hash(b.t * 17 + j * 5), X = b.at.x + ((r0 - .5f) * 520) * e, Y = b.at.y - (230 + 260 * r1) * e + 1150 * e * e, a = r0 * 6 + e * (14 + 12 * r1), z = 5 + 5 * r1; p.ink.alpha = std::min(1.f, (.6f - e) / .15f); p.draw({ { X - std::cos(a) * z, Y - std::sin(a) * z }, { X + std::cos(a) * z, Y + std::sin(a) * z } }, st(360 + j, 3)); p.ink.alpha = 1;
        }
    }
    void drummer()
    {
        float all = 0; for (int o = 0; o < bd::NL; o++) all += V->sag[o] / bd::NL; tired += (all - tired) * .1f; const float T = tired, haud = V->knob[H_DRIVE], rage = heat(), hic = V->calm ? 0 : 11 * (float)(std::exp(-(now - hicAt) / .09) * (now - hicAt < 1 ? 1 : 0)), x0 = V->promille; const auto &k = part[bd::KICK];
        const float nod = V->calm ? 0 : (float)std::exp(-(now - k.at) / .11) * (6 + 9 * rage + 8 * nap) * k.v + (1 - nap) * excited * (float)std::sin(now * 13) * 1.5f - hic + slam * 17 - wind * 9, off = std::clamp((drowsy - .7f) / .3f, 0.f, 1.f) * 3, dip = drowsy < 1 ? 26 * std::pow(off - std::floor(off), 2.5f) : 0, breath = (float)std::sin(now * 1.7), y = 104 + 17 * T + nod + asleep * 12 + nap * (30 + 3 * breath) + dip * (1 - nap), x = 550 + asleep * 8 + nap * 24 + T * 5 + gaze[0] * 3 + hx, lean = asleep * .12f + nap * (.26f + .03f * breath) + dip * .007f + T * .07f + tilt * 2.2f + (slam - wind * .6f) * .10f; const float d = tx;
        /* the body swings from the hips: a singlet with a number */
        const float Y0 = 350; p.warp = [=](float X, float Y) { const float u = std::clamp((Y0 - Y) / 165, 0.f, 1.2f); return turned({ X + d * u * u, Y + (X - 550) * (d - reach) * .0035f * u + slam * 8 * u }); }; const float r0 = arm[0].now.cock * 13, r1 = arm[1].now.cock * 13;      /* a raised arm takes its shoulder along */
        p.draw({ { 526 + (hx - tx) * .5f, 158 + nod }, { 528, 188 } }, st(140)); p.draw({ { 574 + (hx - tx) * .5f, 158 + nod }, { 572, 188 } }, st(141));
        p.draw({ { 516, 186 + 9 * T }, { 498, 192 + 14 * T - r0 }, { 487, 214 + 14 * T - r0 }, { 494, 262 + 6 * T }, { 494, 350 }, { 606, 350 }, { 606, 262 + 6 * T }, { 613, 214 + 14 * T - r1 }, { 602, 192 + 14 * T - r1 }, { 584, 186 + 9 * T } }, cu(142, 3, nullptr, &BG)); p.draw({ { 516, 186 + 9 * T }, { 526, 206 + 8 * T }, { 550, 214 + 8 * T }, { 574, 206 + 8 * T }, { 584, 186 + 9 * T } }, cu(143, 3, nullptr, &BG));
        { Pen::Text o; o.mid = true; o.s = 7; o.w = 3.6f; p.write("34", 551, 240 + 8 * T, 25, o); }
        const float C = std::cos(lean) * 1.1f, S = std::sin(lean) * 1.1f; p.warp = [=](float u, float v) { return turned({ x + u * C - v * S, y + u * S + v * C }); }; const float big = 1.1f; auto w = [big](float a) { return a * big; };
        for (float u : { -1.f, 1.f }) p.arc(u * 47, 2, 10, 13.5f, u > 0 ? -1.5 : 1.7, u > 0 ? 1.7 : 4.7, cu(150 + u, w(3), nullptr, &BG));
        { Style o = cu(152, w(3), nullptr, &BG); o.closed = true; p.draw({ { -46, -22 }, { -47, 8 }, { -40, 36 }, { -20, 54 }, { 0, 58 }, { 20, 54 }, { 40, 36 }, { 47, 8 }, { 46, -22 }, { 26, -46 }, { 0, -50 }, { -26, -46 } }, o); }
        /* bald: a shine on top. With HAUDRAUF up he boils: a vein, then steam from the ears */
        p.arc(-9, -21, 27, 21, 3.5, 4.5, cu(153, w(2.6f))); p.arc(-9, -21, 27, 21, 4.72, 4.86, cu(154, w(2.6f))); if (haud > .45f) p.draw({ { 25, -41 }, { 31, -36 }, { 27, -31 }, { 34, -27 }, { 31, -21 } }, st(183, w(2.2f + 1.6f * (haud - .45f))));
        if (haud > .6f && !V->calm) for (float u : { -1.f, 1.f }) for (int q = 0; q < 2; q++) { const float t = (float)std::fmod(now * 1.1 + q * .5, 1.); p.ink.alpha = 1 - t; p.ring(u * (66 + t * 26), 2 - t * 20, 5 + t * 8, 4 + t * 7, cu(184 + q, w(2.4f))); p.ink.alpha = 1; }
        if (age()) { p.draw({ { -15, -34 }, { -5, -37 }, { 5, -35 }, { 15, -37 } }, cu(186, w(2))); for (float u : { -1.f, 1.f }) p.arc(u * 17, 2, 11, 7, .5, 2.6, cu(187 + u, w(1.9f))); } if (age() > 1) { p.draw({ { -12, -41 }, { 0, -43 }, { 12, -41 } }, cu(189, w(2))); for (float u : { -1.f, 1.f }) for (float q : { -1.f, 1.f }) p.draw({ { u * 30, -5 + q * 2 }, { u * 38, -6 + q * 6 } }, st(190 + q + u, w(2))); }
        /* drunk: glowing cheeks */
        if (x0 > .55f) for (float u : { -1.f, 1.f }) for (int q = 0; q < (x0 > 1.6f ? 4 : 3); q++) { const float a = u * 31 + ((float)q - 1.2f) * 5, len = 3.5f + 2 * std::min(2.f, x0); Style o = st(300 + q + u * 9, w(1.6f)); o.a = .5f; p.draw({ { a + 1.5f, 19 - len * .5f }, { a - 1.5f, 19 + len * .5f } }, o); }
        /* eyes follow the stick, until there are two of it */
        const bool open = asleep < .5f, hot = excited > .45f; const float cross = std::clamp((x0 - 1.1f) / 1.9f, 0.f, 1.f);
        for (float u : { -1.f, 1.f }) {
            const float ex = u * 17, ey = -6; if (!open) p.arc(ex, ey, 8, 4, .1, 3, cu(155 + u, w(2.8f))); else if (hot && part[bd::CRASH].at > now - .35) p.draw({ { ex - u * 7, ey - 6 }, { ex + u * 4, ey }, { ex - u * 7, ey + 6 } }, st(157 + u, w(3)));
            else {
                const float wide = 1 + .38f * shock(); p.ring(ex, ey, 9.5f * wide, 10.5f * wide, cu(155 + u, w(2.6f), nullptr, &BG)); const bool blink = !V->calm && std::fmod(now * .37, 1.) < .02;
                if (blink) p.draw({ { ex - 7, ey }, { ex + 7, ey } }, st(1, w(2.6f)));
                else if (x0 > 2.35f) { List q; for (int j = 0; j < 15; j++) { const float a = (float)j * .95f + (float)now * 2.4f * u, r = .6f + (float)j * .5f; q.push_back({ ex + std::cos(a) * r, ey + std::sin(a) * r }); } Style o = cu(159 + u, w(1.7f)); o.a = .3f; p.draw(q, o); }
                else p.ring(ex + gaze[0] * 5 * (1 - .6f * cross) - u * 4.2f * cross + (float)std::sin(phase * 1.3 + u) * cross * 2, ey + gaze[1] * 5 + u * 2.4f * cross, 2.8f, 3.2f, cu(159, w(2), nullptr, &INK));
                const float lid = (T * .72f - excited * .5f * (1 - nap) - haud * .3f + drowsy * .62f - shock() * 2 + .16f * std::min(2.f, x0) * (u > 0 ? 1.f : .55f)) * 17; if (lid > 2) { Style o = st(160, w(1), &BG); o.closed = true; o.fill = &BG; o.a = 0; p.draw({ { ex - 11, ey - 14 }, { ex + 11, ey - 14 }, { ex + 11, ey - 11 + lid }, { ex - 11, ey - 11 + lid } }, o); p.draw({ { ex - 10, ey - 11 + lid + 1 }, { ex, ey - 11 + lid - 1 }, { ex + 10, ey - 11 + lid + 1 } }, cu(160 + u, w(3))); }
            }
            const float up = (u > 0 ? -2.5f * std::min(2.f, x0) : 0) - 11 * shock() + 3 * drowsy; p.draw({ { ex - u * 10, ey - 21 + 17 * haud - excited * 4 + up * .5f }, { ex + u * 2, ey - 22 + 5 * haud - excited * 6 + up }, { ex + u * 13, ey - 15 - 8 * haud - excited * 3 + up } }, cu(161 + u, w(5)));
        }
        /* mouth, goatee, nose */
        const float my = 31 + excited * 2, dr = std::min(2.f, x0); if (asleep > .5f) { p.ring(4, my + 5, 5 + nap * 2, 6 + nap * (2 + 2 * breath), cu(170, w(2.6f), nullptr, &BG)); if (nap > .5f) p.draw({ { 11, my + 9 }, { 13, my + 15 }, { 12, my + 22 + 3 * breath } }, cu(177, w(2))); }
        else if (shock() > .05f) p.ring(0, my + 5, 8, 9 + 3 * shock(), cu(174, w(3), nullptr, &BG));
        else if (const float yawn = smooth((drowsy - .40f) / .05f) * (1 - smooth((drowsy - .56f) / .05f)); yawn > .05f) p.ring(0, my + 5 + 2 * yawn, 6 + 7 * yawn, 4 + 14 * yawn, cu(174, w(3), nullptr, &BG));
        else if (haud > .72f) { Style o = st(171, w(2.8f)); o.closed = true; o.fill = &BG; p.draw({ { -17, my }, { 17, my }, { 15, my + 13 }, { -15, my + 13 } }, o); for (float q : { -8.f, 0.f, 8.f }) p.draw({ { q, my + 1 }, { q, my + 12 } }, st(172 + q, w(2))); p.draw({ { -16, my + 6.5f }, { 16, my + 6.5f } }, st(173, w(2))); }
        else if (stunt > .3f) { Style o = cu(171, w(2.8f), nullptr, &BG); o.closed = true; p.draw({ { -25, my - 7 }, { -12, my - 1 }, { 0, my + .5f }, { 12, my - 1 }, { 25, my - 7 }, { 19, my + 9 }, { 0, my + 16 }, { -19, my + 9 } }, o); p.draw({ { -21, my + 2.5f }, { -10, my + 6.5f }, { 0, my + 7.5f }, { 10, my + 6.5f }, { 21, my + 2.5f } }, cu(172, w(2))); for (float q : { -11.f, 0.f, 11.f }) p.draw({ { q, my }, { q, my + 13 - std::abs(q) * .25f } }, st(173 + q, w(1.8f))); }      /* he grins */
        else if (excited > .35f) { const float o = 4 + 7.5f * excited; p.ring(0, my + 5, 13, o, cu(174, w(3), nullptr, &BG)); p.arc(0, my + 5 + o * .4f, 7, o * .4f, 3.3, 6.1, cu(175, w(2))); }
        else p.draw({ { -15, my - 1 - dr }, { -8, my + 6 - 3 * T }, { 2, my + 7 - 3 * T + dr }, { 11, my + 3 + 2 * T - dr }, { 16, my - 2 + 5 * T - 3.2f * dr } }, cu(176, w(3)));
        const float wag = V->calm ? 0 : gaze[0] * -5 + (float)std::sin(now * 12) * 5 * excited - tilt * 60, old = ease(20, (float)age()), len = 27 + 7 * haud + excited * 6 + old * 6, bush = 1 + .35f * haud; for (int q = -3; q <= 3; q++) { const float a = (float)q * 4.4f, b = 57 - (float)(q * q) * .7f, e = len - (float)std::abs(q) * 5.5f, m = (float)q * bush; Style o = cu(190 + q, w(3.1f)); o.a = 1.6f; p.draw({ { a, b }, { a * .9f + wag * .4f + m, b + e * .5f }, { wag + m * 1.5f + 2, b + e } }, o); }
        p.draw({ { -7, 50.5f }, { 7, 50.5f } }, st(199, w(3.2f))); p.draw({ { -6, 4 }, { -11, 15 }, { -5, 21 }, { 5, 21 }, { 11, 15 }, { 6, 4 } }, cu(178, w(3), nullptr, &BG)); if (x0 > 1.6f) for (int q = 0; q < 3; q++) { Style o = st(310 + q, w(1.7f)); o.a = .4f; p.draw({ { -5 + (float)q * 4.5f, 11 }, { -7 + (float)q * 4.5f, 17.5f } }, o); }
        if (const float wet = std::max(haud, stunt * .95f); wet > .3f) for (int i = 0; i < 3; i++) { const float t = (float)std::fmod(now * .9 + i * .33, 1.), u = i % 2 ? 1.f : -1.f; p.draw({ { u * (58 + t * 16), -26 + (float)i * 12 + t * 22 }, { u * (55 + t * 16), -16 + (float)i * 12 + t * 22 } }, st(180 + i, w(3.2f * std::min(1.f, (wet - .2f) * 1.7f)))); }
        if (asleep > .8f && !V->calm) { const float r = 4 + 6.5f * (1 - breath); p.ring(12 + r * .7f, 20 + r * .5f, r, r * .96f, cu(186, w(2.2f), nullptr, &BG)); if (r > 7) p.arc(12 + r * .7f, 20 + r * .5f, r * .62f, r * .62f, 3.6, 4.6, cu(188, w(1.7f))); }      /* the bubble at his nose */
        p.warp = nullptr;
    }
    /* ---- the strip below */
    void lever()
    {
        const auto &k = SPOT[H_AGE]; const float x = k.x, y = k.y, v = ease(21, V->knob[H_AGE] - 1); static const char *A[3] { "NEW", "OLD", "DEAD" }; Style o = cu(214, V->hover == H_AGE ? 4.f : 3.f, nullptr, &BG); o.closed = true; p.draw({ { x - 11, y - 18 }, { x, y - 24 }, { x + 11, y - 18 }, { x + 11, y + 18 }, { x, y + 24 }, { x - 11, y + 18 } }, o);
        for (float q : { -1.f, 0.f, 1.f }) p.draw({ { x + 19, y + q * 18 }, { x + 26, y + q * 18 } }, st(206 + q, 2.2f)); o = st(208); o.a = .6f; p.tube({ { x, y }, { x + 1, y + v * 24 } }, 8, o); p.ring(x + 1, y + v * 24, 10.5f, 9.8f, cu(209, 2.4f, nullptr, &INK)); word(A[std::clamp(age(), 0, 2)], x, 630, 12.5f, 61, &DIM); word("AGE", x, 731, 12.5f, 34);
    }
    void word(const std::string &t, float x, float y, float h, double s, const Tone *col = nullptr, bool mid = true) { Pen::Text o; o.mid = mid; o.s = s; o.col = col; p.write(t, x, y, h, o); }
    /* the beer glass: as full as he is */
    void glass()
    {
        const auto &k = SPOT[H_PROMILLE]; const float x = k.x - 5, y = k.y, v = ease(22, V->knob[H_PROMILLE]); const bool hot = V->hover == H_PROMILLE || V->drag == H_PROMILLE; const float top = y - 25, bot = y + 23, lev = bot - 3 - v * 42, sl = V->calm ? 0 : (float)std::sin(phase * 2.1) * (1.2f + 2 * v);
        p.draw({ { x + 17, y - 14 }, { x + 30, y - 13 }, { x + 32, y + 6 }, { x + 17, y + 12 } }, cu(320, hot ? 4.f : 3.f)); if (v > .015f) { Style o = st(321, 0); o.fill = &INK; o.closed = true; o.a = .6f; p.draw({ { x - 15, lev - sl }, { x - 5, lev - 1 }, { x + 5, lev + 1 }, { x + 16, lev + sl }, { x + 14.5f, bot - 3 }, { x - 13.5f, bot - 3 } }, o); }
        for (int i = 0; i < 3; i++) { const float t = V->calm ? (float)i * .3f : (float)std::fmod(now * (.28 + .1 * i) + i * .37, 1.), Y = bot - 6 - t * (bot - 6 - lev); if (v > .16f && Y - lev > 5) p.ring(x - 8 + (float)i * 7.5f, Y, 1.7f, 1.8f, cu(322 + i, 1.3f, &BG)); }
        if (v > .04f) for (int i = 0; i < 4; i++) p.ring(x - 11.5f + (float)i * 7.8f, lev - 3.5f + (float)(i % 2) * 1.6f + sl * ((float)i - 1.5f) * .4f, 4.6f, 3.9f, cu(326 + i, 2, nullptr, &BG)); if (v > .86f) p.draw({ { x - 17, top + 3 }, { x - 20, top + 9 }, { x - 19, top + 17 } }, cu(331, 3.2f));
        p.draw({ { x - 18, top }, { x - 15, bot }, { x + 16, bot }, { x + 19, top } }, st(332, hot ? 4.f : 3.f)); p.draw({ { x - 14, bot - 3 }, { x + 15, bot - 3 } }, st(333, 2)); const int n = (int)(V->promille * 10 + .5f); word(std::to_string(n / 10) + "." + std::to_string(n % 10) + " \xe2\x80\xb0", k.x, 630, 12.5f, 63, &DIM); word("PROMILLE", k.x, 731, 12.5f, 38);
    }
    void knob(int i)
    {
        if (i == H_AGE) return lever(); if (i == H_PROMILLE) return glass(); const auto &k = SPOT[i]; const float v = V->knob[i], a = 2.36f + v * 4.71f, c = std::cos(a), s = std::sin(a), x = k.x, y = k.y, r = k.r; const bool hot = V->drag == i || V->hover == i, bigOne = i == H_DRIVE, drip = i == H_SAG; const int n = i < H_AGE ? i : i;
        if (bigOne) { List q; for (int j = 0; j < 28; j++) { const float t = (float)j / 28 * 6.2832f, z = j % 2 ? r + 5 : r + 8 + v * (7 + 9 * (float)hash(j)); q.push_back({ x + std::cos(t) * z, y + std::sin(t) * z * .96f }); } Style o = st(200, 2.4f); o.closed = true; o.a = 1 + v * 1.6f; p.draw(q, o); }
        else if (!drip) for (float t : { 2.36f, 4.715f, 7.07f }) { if (t > 4 && t < 5 && i != H_TUNE) continue; p.draw({ { x + std::cos(t) * (r + 5), y + std::sin(t) * (r + 5) }, { x + std::cos(t) * (r + 11), y + std::sin(t) * (r + 11) } }, st(201 + t, 2.2f)); }
        if (drip) { const float d = v * 14; Style o = cu(210 + n, hot ? 4.f : 3.f, nullptr, &BG); o.closed = true; p.draw({ { x - r, y }, { x - r * .72f, y - r * .72f }, { x, y - r }, { x + r * .72f, y - r * .72f }, { x + r, y }, { x + r * .8f, y + r * .66f }, { x + r * .42f, y + r * .8f + d * .25f }, { x + r * .26f, y + r * .9f + d }, { x + r * .06f, y + r * .86f + d * .4f }, { x - r * .2f, y + r * .95f + d * .15f }, { x - r * .4f, y + r * .9f + d * .55f }, { x - r * .6f, y + r * .72f + d * .1f } }, o); }
        else p.ring(x, y, r, r, cu(210 + n, hot ? 4.f : 3.f, nullptr, &BG)); Style o = st(220 + n, bigOne ? 6.f : 4.6f); o.a = .6f; p.draw({ { x + c * r * .25f, y + s * r * .25f }, { x + c * r * .86f, y + s * r * .86f } }, o); word(V->drag == i ? V->says[i] : k.id, x, 731, bigOne || drip ? 14 : 12.5f, 30 + n);
    }
    void strip()
    {
        p.draw({ { 26, 602 }, { 300, 605 }, { 640, 601 }, { 1074, 604 } }, cu(230, 2.6f)); p.draw({ { 302, 624 }, { 304, 738 } }, st(231, 2, &DIM)); p.draw({ { 664, 624 }, { 662, 738 } }, st(232, 2, &DIM));
        p.ring(64, 676, 29, 29, cu(233, V->hover == H_PLAY ? 4.f : 3.f, nullptr, &BG)); Style o = st(234); o.closed = true; o.fill = &INK; if (V->groove || V->waits) p.draw({ { 54, 666 }, { 74, 666 }, { 74, 686 }, { 54, 686 } }, o); else p.draw({ { 56, 661 }, { 79, 676 }, { 56, 691 } }, o);
        word("GROOVE", 104, 664, 16, 50, nullptr, false); word(V->waits ? "WAITS" : std::to_string((int)(V->bpm + .5f)) + " BPM", 105, 692, 12.5f, 51, &DIM, false); word(bd::LANE_NAME[V->sel], 477, 627, 17, 52); for (int i = 0; i < KNOBS; i++) knob(i);
    }
    void top()
    {
        const float h = nameHeight(*V), w = nameWidth(*V); p.draw({ { 48, 30 }, { 36, 41 }, { 48, 52 } }, st(240, V->hover == H_PREV ? 5 : 3.6f)); word(V->name, 66, 41, h, 53, nullptr, false); p.draw({ { 84 + w, 30 }, { 96 + w, 41 }, { 84 + w, 52 } }, st(241, V->hover == H_NEXT ? 5 : 3.6f)); if (V->hover == H_NAME) p.draw({ { 66, 58 }, { 66 + w, 57 } }, st(242, 2.4f));
        word(V->loading ? "LOADING" : V->under, 66, 72, 11.5f, 54, &DIM, false);
    }
};
}
