/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The whole panel is one pen drawing, 1100 x 760: a kit, a bald drummer with a goatee, a strip of knobs. White line on black, nothing
 * else. It shows what sounds: the drum that was hit lights up, the sticks go there, the noise stands beside it. SAG lets the metal hang
 * and the drummer droop, AGE wears both, HAUDRAUF heats him up, PROMILLE makes him sway. (Ported from ui/panel.js.) */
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
        auto &row = rows[l == bd::SNARE ? 0 : l == bd::KICK || bd::isTom(l) ? 1 : 2]; row = std::max(row, .35f + .65f * v); excited = std::max(excited, v * (l == bd::CRASH || l == bd::CHINA ? 1.f : l == bd::HAT ? .3f : .72f));
        if (l != bd::KICK) { words.erase(std::remove_if(words.begin(), words.end(), [l](auto &w) { return w.lane == l; }), words.end()); words.push_back({ l, WORD[art], WORDAT[l].x, WORDAT[l].y, now, (l == bd::HAT ? 11 : 15) + 13 * v, l == bd::CRASH || l == bd::CHINA ? .8f : .38f, hash(now * 7) * 99 }); }
        if (!own && l != bd::KICK && art != bd::A_HATF) { Last st[2] { arm[0].last, arm[1].last }; const int i = choose(l, now, st); arm[i].last = { now, l, v }; }
    }
    void wake(double t) { lastAny = t; }
    bool busy(double t, const View &v) const { return v.groove || v.drag != NONE || t - lastAny < 1.6 || !words.empty(); }
    bool sleeps() const { return asleep > .97f; }

    void draw(const View &view, double t, float dt)
    {
        V = &view; now = t; const bool calm = view.calm; p.F = calm ? 0 : (int)std::floor(t * 7) % 4; const float haud = view.knob[H_DRIVE]; p.boil = 1 + .7f * haud * (excited + .2f); p.warp = nullptr;
        for (auto &q : part) { const double e = t - q.at; const float full = .6f + .4f * q.v; q.f = e < .09 ? full : (float)(full * std::exp(-(e - .09) / .13)); if (q.f < .02f) q.f = 0; } for (auto &r : rows) r *= std::exp(-dt / .13f); excited *= std::exp(-dt / .35f);
        const float x = std::max(0.f, view.promille); swing = calm ? 0 : x; phase += dt * (1.05 + .12 * x); tx = swing * 4.2f * (float)std::sin(phase); hx = tx * 1.9f + swing * 2 * (float)std::sin(phase * 1.7 + 1); tilt = swing * .042f * (float)std::sin(phase - .35);
        if (x > 1.35f && !calm && t > nextHic) { if (nextHic > 0 && asleep < .3f && t - lastAny < 6) { hicAt = t; words.push_back({ -2, "HIC", 648 + hx, 78, t, 15, .7f, hash(t) * 9 }); } nextHic = t + 4 + 7 * hash(t * 3.3) / std::max(.6f, x - 1); }
        const bool sleepy = t - lastAny > 16 && !view.groove; asleep += ((sleepy ? 1 : 0) - asleep) * std::min(1.f, dt * (sleepy ? 1.2f : 14)); if (asleep > .9f && (words.empty() || t - words.back().t > 1.4)) words.push_back({ -1, "Z", 622, 84, t, 20, 2.6f, hash(t) * 9 });
        int look = -1; double lt = -9; for (int k = 0; k < bd::NL; k++) if (k != bd::KICK && part[k].at > lt) { lt = part[k].at; look = k; } const float gx = look >= 0 && t - lt < 1.6 ? (B[look].x - 550) / 380 : 0, gy = look >= 0 && t - lt < 1.6 ? (B[look].y - 130) / 260 : .35f; gaze[0] += (std::clamp(gx, -1.f, 1.f) - gaze[0]) * std::min(1.f, dt * 16); gaze[1] += (std::clamp(gy, -1.f, 1.f) - gaze[1]) * std::min(1.f, dt * 16);
        if (view.groove) plan(); else { arm[0].list.clear(); arm[1].list.clear(); planned = -1; }
        p.draw({ { 34, FLOOR + 6 }, { 150, FLOOR + 5 } }, st(250, 2, &DIM)); p.draw({ { 432, FLOOR + 5 }, { 668, FLOOR + 4 } }, st(251, 2, &DIM));
        for (int k : { bd::CHINA, bd::CRASH, bd::RIDE }) stand(B[k].x, B[k].y, B[k].footX, B[k].footY, k == bd::CHINA);
        drummer(); p.draw({ { 500, 330 }, { 520, 352 } }, st(253, 3)); p.draw({ { 600, 330 }, { 582, 352 } }, st(254, 3));
        drum(bd::T15); drum(bd::T14); kick(); drum(bd::T18); drum(bd::T16); drum(bd::SNARE); hat(); cymbal(bd::CHINA); cymbal(bd::CRASH); cymbal(bd::RIDE); for (int i = 0; i < 2; i++) limb(i);
        words.erase(std::remove_if(words.begin(), words.end(), [t](auto &w) { return t - w.t >= w.life; }), words.end());
        for (auto &w : words) { const float u = (float)(t - w.t) / w.life; const bool z = w.lane == -1; const float s = z ? .6f + u * .9f : std::min(1.f, .55f + u * 4); p.ink.alpha = u > .7f ? (1 - u) / .3f : 1; const float X = w.x + (z ? u * 34 : 0), Y = w.y - u * (z ? 50 : 10); Pen::Text o; o.mid = true; o.s = w.r; o.grow = w.txt.size() > 3 ? .07f : 0; const float lw = std::max(2.4f, w.h * .17f); if (!z) { o.w = lw + 7; o.col = &BG; p.write(w.txt, X, Y, w.h * s, o); } o.w = lw; o.col = nullptr; p.write(w.txt, X, Y, w.h * s, o); p.ink.alpha = 1; }
        strip(); top();
    }
    /* the "?" and the cup, drawn by the same hand (what they do is JUCE's part) */
    void helpers()
    {
        p.warp = nullptr; p.ring(1052, 42, 17, 17, cu(242, 2.8f)); word("?", 1053, 42, 17, 55); { Style o = st(243, 2.8f); o.closed = true; p.draw({ { 984, 32 }, { 986, 50 }, { 990, 54 }, { 1002, 54 }, { 1006, 50 }, { 1008, 32 } }, o); } p.arc(1008, 41, 8, 7, -1.4, 1.5, cu(244, 2.6f)); for (float q : { 991.f, 1000.f }) p.draw({ { q, 27 }, { q + 3, 23 }, { q - 1, 19 }, { q + 2, 15 } }, cu(q, 2));
    }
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
    struct Last { double t = -9; int lane = -1; float v = 0; }; struct Arm { Last last; std::vector<Last> list; } arm[2];
    const View *V = nullptr; double now = 0, lastAny = 0, openAt = -9, phase = 0, nextHic = 0, hicAt = -9; float rows[3] {}, excited = 0, gaze[2] {}, asleep = 0, tired = .6f, swing = 0, tx = 0, hx = 0, tilt = 0; int planned = -1; float plannedFor = -1; double loop = 1;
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
        const auto &q = B[k]; const auto &s = part[k]; p.warp = hang(q.x, q.rx, ease(k, V->sag[k]) * 26); const double e = now - s.at; const float rot = q.rot + (V->calm ? 0 : (float)(std::exp(-e / .55) * std::sin(e * 19)) * .2f * s.v * (float)s.side), y = q.y; const Tone f = shade(s.f), *c = inner(s.f);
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
        const double e = now - s.at; const float b = V->calm ? 0 : (float)std::exp(-e / .09) * 6 * s.v, x = q.x, y = q.y + b * .5f, rx = q.rx, ry = q.ry, h = q.h; const Tone f = shade(s.f), *c = inner(s.f);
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
        const auto &q = B[bd::HAT]; const auto &s = part[bd::HAT]; const double e = now - s.at; const float w = V->calm ? 0 : (float)(std::exp(-e / .25) * std::sin(e * 24)) * .09f * s.v, gap = 7 + (now - openAt < 2.2 ? 13 * (float)std::exp(-std::max(0., now - openAt) / .9) : 0), foot = s.art == bd::A_HATF ? std::max(0.f, 1 - (float)e / .12f) : 0; const Tone f = shade(s.f), *c = inner(s.f);
        stand(q.x, q.y + 12, q.footX, q.footY, false); { Style o = st(101, 2.8f); o.closed = true; o.fill = &BG; p.draw({ { q.x - 12, FLOOR - 3 }, { q.x - 58, FLOOR - 24 + foot * 14 }, { q.x - 64, FLOOR - 16 + foot * 14 }, { q.x - 20, FLOOR + 3 } }, o); }
        const float hs = ease(bd::HAT, V->sag[bd::HAT]); p.warp = hang(q.x, q.rx, hs * 15); p.ring(q.x, q.y + 7, q.rx, q.ry, cu(102, line(bd::HAT), nullptr, &f)); p.warp = hang(q.x, q.rx, hs * 21); p.ring(q.x, q.y - gap + 7, q.rx, q.ry, ro(103, line(bd::HAT), w, nullptr, &f));
        p.arc(q.x, q.y - gap + 7, q.rx * .72f, q.ry * .68f, .3, 1.5, ro(104, 2, w, c)); p.arc(q.x, q.y - gap + 7, q.rx * .5f, q.ry * .5f, 1.8, 3, ro(105, 2, w, c)); p.arc(q.x, q.y - gap + 5, q.rx * .2f, q.ry * .8f, 3.1, 6.3, cu(106, 2.4f, c)); p.warp = nullptr; p.draw({ { q.x, q.y - gap - 5 }, { q.x, q.y - gap - 34 } }, st(107));
    }
    /* ---- the drummer */
    P shoulder(int i) const { return { (i ? 600.f : 500.f) + tx, 206 + 15 * tired + (i ? 1.f : -1.f) * tilt * 60 }; }
    static P contact(int k, int i, bool open) { return { B[k].hx + (i ? 4.f : -4.f), B[k].hy - (k == bd::HAT && open ? 8.f : 0.f) }; }
    static P grip(int k, int i) { const float d = i ? 1.f : -1.f; const bool up = k >= 0 && B[k].up; const float side = k == bd::HAT || k == bd::SNARE || k == bd::T16 || k == bd::T18 ? 1 : .8f; return { d * (up ? 74 : 72 * side), up ? -16.f : 50.f }; }
    /* which hand? the nearer one, unless it is busy */
    static int choose(int k, double t, Last *state) { int best = 0; double cost = 1e9; for (int i = 0; i < 2; i++) { const double dt = t - state[i].t; const double c = std::abs(B[k].hx - (i ? 600 : 500)) + (dt < .03 ? 2000 : dt < .1 && state[i].lane != k ? 260 : 0) + (state[i].lane == k && dt < .24 ? 170 : 0); if (c < cost) { cost = c; best = i; } } state[best] = { t, k, 0 }; return best; }
    /* his groove is known, so the hands can be there in time: every stroke of the loop, in seconds */
    void plan()
    {
        if (planned == V->kit && std::abs(plannedFor - V->promille * 1000 - V->bpm) < .01f) return; planned = V->kit; plannedFor = V->promille * 1000 + V->bpm; const auto &g = bd::GROOVES[V->kit]; const double sp = 15 / V->bpm; loop = g.bars * 16 * sp; const float a = V->promille <= 1 ? V->promille : 1 + .25f * (V->promille - 1);
        std::vector<Last> all; for (int b = 0; b < g.bars; b++) for (auto &r : g.bar[b].rows) if (r.steps && r.art != bd::A_KICK && r.art != bd::A_HATF) for (int i = 0; i < 16; i++) if (r.steps[i] != '.') all.push_back({ (b * 16 + i + a * (bd::push(V->kit, r.art, b * 16 + i, r.steps[i] == 'g') - bd::earliest(V->kit))) * sp + .008, bd::LANE_OF[r.art], bd::velocityOf(r.steps[i]) });
        std::sort(all.begin(), all.end(), [](auto &x, auto &y) { return x.t < y.t; }); Last s[2]; for (auto &m : arm) m.list.clear(); for (auto &e : all) arm[choose(e.lane, e.t, s)].list.push_back(e);
    }
    void tip(int i, P &out, P &hand)
    {
        const Arm &a = arm[i]; Last L = a.last, N; const float d = i ? 1.f : -1.f; const bool open = now - openAt < 1;
        if (V->groove && V->at >= 0 && !a.list.empty()) { const auto &l = a.list; const double T = V->at * 15 / V->bpm; size_t j = 0; while (j < l.size() && l[j].t <= T) j++; const auto &pr = l[(j + l.size() - 1) % l.size()], &nx = l[j % l.size()]; Last c = pr; c.t = now - (T - pr.t + (j ? 0 : loop)); if (c.t > L.t) L = c; N = nx; N.t = now + (nx.t - T) + (j < l.size() ? 0 : loop); if (now - a.last.t < .16) N.lane = -1; }
        const float s = (float)std::max(0., now - L.t); const bool idle = L.lane < 0 || (s > 1.5f && N.lane < 0); const P rest { (i ? 662.f : 438.f) + tx, 240 }, from = L.lane >= 0 ? contact(L.lane, i, open) : rest, gv = grip(L.lane, i); P c = from, v = gv; float lift = (24 + 30 * std::exp(-s / .13f)) * (1 - std::exp(-s / .035f));
        if (idle) { const float u = std::min(1.f, L.lane >= 0 ? (s - 1.5f) / .5f : 1.f), e = u * u * (3 - 2 * u); const P r { rest.x, rest.y + (V->calm ? 0 : (float)std::sin(now * 2.1 + i) * 3) + asleep * 26 }; c = { from.x + (r.x - from.x) * e, from.y + (r.y - from.y) * e }; v = { gv.x + (d * 58 - gv.x) * e, gv.y + (-44 - gv.y) * e }; lift *= 1 - e; }
        if (N.lane >= 0) { const double dur = std::min(.26, (N.t - L.t) * .9); const float u = (float)(1 - (N.t - now) / dur); if (u > 0) { const float e = u * u * (3 - 2 * u); const P to = contact(N.lane, i, open), w = grip(N.lane, i); c = { c.x + (to.x - c.x) * e, c.y + (to.y - c.y) * e }; v = { v.x + (w.x - v.x) * e, v.y + (w.y - v.y) * e }; lift = lift * (1 - u * u * u) + std::sin(3.14159f * std::min(1.f, u)) * (18 + 40 * N.v); } }
        hand = { c.x - v.x, c.y - v.y - lift * .4f }; out = { c.x, c.y - lift };
    }
    void limb(int i)
    {
        P t, h; tip(i, t, h); const P s = shoulder(i); const float d0 = i ? 1.f : -1.f, dx = h.x - s.x, dy = h.y - s.y, d = std::max(1e-3f, std::hypot(dx, dy)), L = std::max(74.f, d * .56f), k = std::sqrt(std::max(0.f, L * L - d * d / 4)); float nx = -dy / d, ny = dx / d; if (ny + nx * d0 * .6f < 0) { nx = -nx; ny = -ny; } const P e { s.x + dx / 2 + nx * k * .8f, s.y + dy / 2 + ny * k * .8f };
        Style o = cu(120 + i); o.a = 1; p.tube({ s, e, h }, 15, o); const float ux = t.x - h.x, uy = t.y - h.y, u = std::max(1e-3f, std::hypot(ux, uy)); o = st(130 + i); o.a = .7f; p.tube({ { h.x - ux / u * 24, h.y - uy / u * 24 }, t }, 4, o); p.ring(t.x, t.y, 6, 4.6f, ro(132 + i, 2, std::atan2(uy, ux), nullptr, &INK));
        p.ring(h.x, h.y, 12.5f, 11.5f, cu(134 + i, 3, nullptr, &BG)); for (float q : { -4.f, 1.5f, 7.f }) { Style f = st(136 + q, 2); f.a = .6f; p.draw({ { h.x + q - 1, h.y - 7 }, { h.x + q, h.y + 2 } }, f); }
    }
    void drummer()
    {
        float all = 0; for (int o = 0; o < bd::NL; o++) all += V->sag[o] / bd::NL; tired += (all - tired) * .1f; const float T = tired, haud = V->knob[H_DRIVE], hic = V->calm ? 0 : 11 * (float)(std::exp(-(now - hicAt) / .09) * (now - hicAt < 1 ? 1 : 0)), x0 = V->promille; const auto &k = part[bd::KICK];
        const float nod = V->calm ? 0 : (float)std::exp(-(now - k.at) / .11) * 6 * k.v + excited * (float)std::sin(now * 13) * 1.5f - hic, y = 104 + 17 * T + nod + asleep * 12, x = 550 + asleep * 8 + T * 5 + gaze[0] * 3 + hx, lean = asleep * .12f + T * .07f + tilt * 2.2f; const float d = tx;
        /* the body swings from the hips: a singlet with a number */
        const float Y0 = 350; p.warp = [=](float X, float Y) { const float u = std::clamp((Y0 - Y) / 165, 0.f, 1.2f); return P { X + d * u * u, Y + (X - 550) * d * .0035f * u }; };
        p.draw({ { 526 + (hx - tx) * .5f, 158 + nod }, { 528, 188 } }, st(140)); p.draw({ { 574 + (hx - tx) * .5f, 158 + nod }, { 572, 188 } }, st(141));
        p.draw({ { 516, 186 + 9 * T }, { 498, 192 + 14 * T }, { 487, 214 + 14 * T }, { 494, 262 + 6 * T }, { 494, 350 }, { 606, 350 }, { 606, 262 + 6 * T }, { 613, 214 + 14 * T }, { 602, 192 + 14 * T }, { 584, 186 + 9 * T } }, cu(142, 3, nullptr, &BG)); p.draw({ { 516, 186 + 9 * T }, { 526, 206 + 8 * T }, { 550, 214 + 8 * T }, { 574, 206 + 8 * T }, { 584, 186 + 9 * T } }, cu(143, 3, nullptr, &BG));
        { Pen::Text o; o.mid = true; o.s = 7; o.w = 3.6f; p.write("34", 551, 240 + 8 * T, 25, o); }
        const float C = std::cos(lean) * 1.1f, S = std::sin(lean) * 1.1f; p.warp = [=](float u, float v) { return P { x + u * C - v * S, y + u * S + v * C }; }; const float big = 1.1f; auto w = [big](float a) { return a * big; };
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
                p.ring(ex, ey, 9.5f, 10.5f, cu(155 + u, w(2.6f), nullptr, &BG)); const bool blink = !V->calm && std::fmod(now * .37, 1.) < .02;
                if (blink) p.draw({ { ex - 7, ey }, { ex + 7, ey } }, st(1, w(2.6f)));
                else if (x0 > 2.35f) { List q; for (int j = 0; j < 15; j++) { const float a = (float)j * .95f + (float)now * 2.4f * u, r = .6f + (float)j * .5f; q.push_back({ ex + std::cos(a) * r, ey + std::sin(a) * r }); } Style o = cu(159 + u, w(1.7f)); o.a = .3f; p.draw(q, o); }
                else p.ring(ex + gaze[0] * 5 * (1 - .6f * cross) - u * 4.2f * cross + (float)std::sin(phase * 1.3 + u) * cross * 2, ey + gaze[1] * 5 + u * 2.4f * cross, 2.8f, 3.2f, cu(159, w(2), nullptr, &INK));
                const float lid = (T * .72f - excited * .5f - haud * .3f + .16f * std::min(2.f, x0) * (u > 0 ? 1.f : .55f)) * 17; if (lid > 2) { Style o = st(160, w(1), &BG); o.closed = true; o.fill = &BG; o.a = 0; p.draw({ { ex - 11, ey - 14 }, { ex + 11, ey - 14 }, { ex + 11, ey - 11 + lid }, { ex - 11, ey - 11 + lid } }, o); p.draw({ { ex - 10, ey - 11 + lid + 1 }, { ex, ey - 11 + lid - 1 }, { ex + 10, ey - 11 + lid + 1 } }, cu(160 + u, w(3))); }
            }
            const float up = u > 0 ? -2.5f * std::min(2.f, x0) : 0; p.draw({ { ex - u * 10, ey - 21 + 17 * haud - excited * 4 + up * .5f }, { ex + u * 2, ey - 22 + 5 * haud - excited * 6 + up }, { ex + u * 13, ey - 15 - 8 * haud - excited * 3 + up } }, cu(161 + u, w(5)));
        }
        /* mouth, goatee, nose */
        const float my = 31 + excited * 2, dr = std::min(2.f, x0); if (asleep > .5f) p.ring(4, my + 5, 5, 6, cu(170, w(2.6f), nullptr, &BG));
        else if (haud > .72f) { Style o = st(171, w(2.8f)); o.closed = true; o.fill = &BG; p.draw({ { -17, my }, { 17, my }, { 15, my + 13 }, { -15, my + 13 } }, o); for (float q : { -8.f, 0.f, 8.f }) p.draw({ { q, my + 1 }, { q, my + 12 } }, st(172 + q, w(2))); p.draw({ { -16, my + 6.5f }, { 16, my + 6.5f } }, st(173, w(2))); }
        else if (excited > .35f) { const float o = 4 + 7.5f * excited; p.ring(0, my + 5, 13, o, cu(174, w(3), nullptr, &BG)); p.arc(0, my + 5 + o * .4f, 7, o * .4f, 3.3, 6.1, cu(175, w(2))); }
        else p.draw({ { -15, my - 1 - dr }, { -8, my + 6 - 3 * T }, { 2, my + 7 - 3 * T + dr }, { 11, my + 3 + 2 * T - dr }, { 16, my - 2 + 5 * T - 3.2f * dr } }, cu(176, w(3)));
        const float wag = V->calm ? 0 : gaze[0] * -5 + (float)std::sin(now * 12) * 5 * excited - tilt * 60, old = ease(20, (float)age()), len = 27 + 7 * haud + excited * 6 + old * 6, bush = 1 + .35f * haud; for (int q = -3; q <= 3; q++) { const float a = (float)q * 4.4f, b = 57 - (float)(q * q) * .7f, e = len - (float)std::abs(q) * 5.5f, m = (float)q * bush; Style o = cu(190 + q, w(3.1f)); o.a = 1.6f; p.draw({ { a, b }, { a * .9f + wag * .4f + m, b + e * .5f }, { wag + m * 1.5f + 2, b + e } }, o); }
        p.draw({ { -7, 50.5f }, { 7, 50.5f } }, st(199, w(3.2f))); p.draw({ { -6, 4 }, { -11, 15 }, { -5, 21 }, { 5, 21 }, { 11, 15 }, { 6, 4 } }, cu(178, w(3), nullptr, &BG)); if (x0 > 1.6f) for (int q = 0; q < 3; q++) { Style o = st(310 + q, w(1.7f)); o.a = .4f; p.draw({ { -5 + (float)q * 4.5f, 11 }, { -7 + (float)q * 4.5f, 17.5f } }, o); }
        if (haud > .3f) for (int i = 0; i < 3; i++) { const float t = (float)std::fmod(now * .9 + i * .33, 1.), u = i % 2 ? 1.f : -1.f; p.draw({ { u * (58 + t * 16), -26 + (float)i * 12 + t * 22 }, { u * (55 + t * 16), -16 + (float)i * 12 + t * 22 } }, st(180 + i, w(3.2f * std::min(1.f, (haud - .2f) * 1.7f)))); }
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
