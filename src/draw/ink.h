/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* White ink on black. A small painter of its own: polygons and round-ended lines straight into the picture. The whole panel is some
 * six hundred wobbly lines, drawn anew for every frame: this takes a few milliseconds, the same on every system. */
#pragma once
#include "alphabet.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace pen {
struct P { float x, y; };
struct Tone { float r, g, b; };
inline constexpr Tone BG { 6, 6, 6 }, INK { 246, 245, 241 }, DIM { 163, 161, 155 };
inline Tone mix(Tone a, Tone b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }

class Ink
{
public:
    /* px: 32 bit, blue lowest, opaque */
    void begin(uint32_t *to, int width, int height, int rowOfPixels, float pixelsPerPoint, Tone paper)
    {
        px = to; w = width; h = height; stride = rowOfPixels; k = pixelsPerPoint; const uint32_t c = pack(paper); for (int y = 0; y < h; y++) std::fill(px + (size_t)y * (size_t)stride, px + (size_t)y * (size_t)stride + w, c);
        if (mask.size() != (size_t)w * (size_t)h) mask.assign((size_t)w * (size_t)h, 0.f);
        if (lo.size() != (size_t)h) { lo.assign((size_t)h, w); hi.assign((size_t)h, -1); }
    }
    float alpha = 1;
    void fill(const std::vector<P> &p, Tone c)
    {
        if (p.size() < 3) return; float a0 = 1e9f, a1 = -1e9f; for (auto &q : p) { a0 = std::min(a0, q.y); a1 = std::max(a1, q.y); } const int y0 = std::max(0, (int)std::floor(a0 * k)), y1 = std::min(h - 1, (int)std::ceil(a1 * k)); if ((int)row.size() < w + 2) row.assign((size_t)w + 2, 0.f);
        const uint32_t solid = pack(c); edges.clear(); for (size_t i = 0; i < p.size(); i++) { const P &u = p[i], &v = p[(i + 1) % p.size()]; if (u.y != v.y) edges.push_back(u.y < v.y ? Edge { u.y, v.y, u.x, (v.x - u.x) / (v.y - u.y), 1 } : Edge { v.y, u.y, v.x, (u.x - v.x) / (u.y - v.y), -1 }); }
        for (int y = y0; y <= y1; y++) {
            int a = w, b = -1, n = 0; const float t0 = ((float)y + .125f) / k, t1 = ((float)y + .875f) / k; near_.clear(); for (auto &e : edges) if (e.a <= t1 && e.b > t0) near_.push_back(e); if (near_.empty()) continue;
            for (int s = 0; s < 4; s++) { const float Y = ((float)y + .125f + .25f * (float)s) / k; auto &x = cross[s]; x.clear(); for (auto &e : near_) if (e.a <= Y && e.b > Y) x.push_back({ (e.x + (Y - e.a) * e.d) * k, e.dir }); if (x.size() > 1) std::sort(x.begin(), x.end(), [](auto &m, auto &n) { return m.x < n.x; }); n += x.size() == 2; }
            uint32_t *o = px + (size_t)y * (size_t)stride; int in0 = w, in1 = w;
            if (n == 4 && alpha > .999f) { float l = 0, r = (float)w; for (auto &x : cross) { l = std::max(l, x[0].x); r = std::min(r, x[1].x); } in0 = std::clamp((int)std::ceil(l), 0, w); in1 = std::clamp((int)std::floor(r), 0, w); if (in1 > in0) std::fill(o + in0, o + in1, solid); else in0 = in1 = w; }
            for (auto &q : cross) { int turns = 0; for (size_t i = 0; i + 1 < q.size(); i++) { turns += q[i].dir; if (turns == 0) continue; if (in0 < in1) { span(q[i].x, std::min(q[i + 1].x, (float)in0), a, b); span(std::max(q[i].x, (float)in1), q[i + 1].x, a, b); } else span(q[i].x, q[i + 1].x, a, b); } }
            for (int x = a; x <= b; x++) { const float v = row[(size_t)x]; row[(size_t)x] = 0; if (v > .002f && (x < in0 || x >= in1)) blend(o[x], c, std::min(1.f, v) * alpha); }
        }
    }
    void line(const std::vector<P> &p, float width, Tone c)
    {
        if (p.empty()) return; const float r = std::max(.45f, width * k * .5f), R = r + 1; int Y0 = h, Y1 = -1; const size_t n = p.size() == 1 ? 1 : p.size() - 1;
        for (size_t i = 0; i < n; i++) {
            const float ax = p[i].x * k - .5f, ay = p[i].y * k - .5f, bx = p[std::min(i + 1, p.size() - 1)].x * k - .5f, by = p[std::min(i + 1, p.size() - 1)].y * k - .5f, dx = bx - ax, dy = by - ay, L = dx * dx + dy * dy, il = L > 1e-6f ? 1 / L : 0;
            const int x0 = std::max(0, (int)std::floor(std::min(ax, bx) - R)), x1 = std::min(w - 1, (int)std::ceil(std::max(ax, bx) + R)), y0 = std::max(0, (int)std::floor(std::min(ay, by) - R)), y1 = std::min(h - 1, (int)std::ceil(std::max(ay, by) + R)); if (x0 > x1 || y0 > y1) continue;
            Y0 = std::min(Y0, y0); Y1 = std::max(Y1, y1); const float edge = r + .5f;
            /* only the part of each row the line can touch */
            const float len = std::sqrt(L), ux = len > 1e-3f ? dx / len : 0, uy = len > 1e-3f ? dy / len : 0;
            for (int y = y0; y <= y1; y++) {
                float *m = &mask[(size_t)y * (size_t)w]; const float qy = (float)y - ay; int u0 = x0, u1 = x1;
                if (std::abs(uy) > .12f) { const float mid = ax + qy * ux / uy, half = edge / std::abs(uy); u0 = std::max(u0, (int)std::floor(std::max(mid - half, std::min(ax, bx) - R))); u1 = std::min(u1, (int)std::ceil(std::min(mid + half, std::max(ax, bx) + R))); }
                if (u0 > u1) continue; lo[(size_t)y] = std::min(lo[(size_t)y], u0); hi[(size_t)y] = std::max(hi[(size_t)y], u1);
                const float c0 = qy * dy; for (int x = u0; x <= u1; x++) { const float qx = (float)x - ax, t = std::min(1.f, std::max(0.f, (qx * dx + c0) * il)), ex = qx - t * dx, ey = qy - t * dy, v = std::min(1.f, std::max(0.f, edge - std::sqrt(ex * ex + ey * ey))); m[x] = std::max(m[x], v); }
            }
        }
        for (int y = Y0; y <= Y1; y++) { float *m = &mask[(size_t)y * (size_t)w]; uint32_t *o = px + (size_t)y * (size_t)stride; for (int x = lo[(size_t)y]; x <= hi[(size_t)y]; x++) if (m[x] > 0) { blend(o[x], c, m[x] * alpha); m[x] = 0; } lo[(size_t)y] = w; hi[(size_t)y] = -1; }
    }
private:
    struct Cross { float x; int dir; }; struct Edge { float a, b, x, d; int dir; };
    static uint32_t pack(Tone c) { return 0xff000000u | (uint32_t)(c.r + .5f) << 16 | (uint32_t)(c.g + .5f) << 8 | (uint32_t)(c.b + .5f); }
    static void blend(uint32_t &o, Tone c, float a) { const float b = 1 - a; o = 0xff000000u | (uint32_t)((float)(o >> 16 & 255) * b + c.r * a + .5f) << 16 | (uint32_t)((float)(o >> 8 & 255) * b + c.g * a + .5f) << 8 | (uint32_t)((float)(o & 255) * b + c.b * a + .5f); }
    void span(float x0, float x1, int &a, int &b) { x0 = std::clamp(x0, 0.f, (float)w); x1 = std::clamp(x1, 0.f, (float)w); if (x1 <= x0) return; const int i = std::min((int)x0, w - 1), j = std::min((int)x1, w - 1); a = std::min(a, i); b = std::max(b, j); if (i == j) { row[(size_t)i] += .25f * (x1 - x0); return; } row[(size_t)i] += .25f * ((float)(i + 1) - x0); for (int x = i + 1; x < j; x++) row[(size_t)x] += .25f; row[(size_t)j] += .25f * (x1 - (float)j); }
    uint32_t *px = nullptr; int w = 0, h = 0, stride = 0; float k = 1; std::vector<float> mask, row; std::vector<int> lo, hi; std::vector<Cross> cross[4]; std::vector<Edge> edges, near_;
};

/* ---- the pen: no line is straight, none meets its own start, and all of them are drawn four times over (F), so the paper lives */
inline double hash(double n) { const double s = std::sin(n * 127.1) * 43758.5453; return s - std::floor(s); }
struct Table { double v[4096]; Table() { for (int i = 0; i < 4096; i++) v[i] = hash(i * 1.37 + 3); } };
inline double dice(double n) { static const Table t; return t.v[(size_t)((long long)std::floor(n * 17.0) & 4095)]; }
inline double noise(double x, double s) { const double i = std::floor(x), f = x - i, u = f * f * (3 - 2 * f); return (dice(i + s * 57.3) * (1 - u) + dice(i + 1 + s * 57.3) * u) * 2 - 1; }
struct Style { bool curve = false, closed = false; float w = 3; const Tone *col = nullptr, *fill = nullptr; double s = 1; float a = 1.25f, under = 0, rot = 0; };
using List = std::vector<P>;

class Pen
{
public:
    Ink ink; int F = 0; float boil = 1; std::function<P(float, float)> warp;
    void draw(const List &p, const Style &o)
    {
        sample(p, o.curve, o.closed); const double s = (o.s == 0 ? 1 : o.s) + F * 31, a = o.a * boil; double d = 0; r.clear();
        for (size_t i = 0; i < q.size(); i++) { if (i) d += std::hypot(q[i].x - q[i - 1].x, q[i].y - q[i - 1].y); const float x = q[i].x + (float)(noise(d / 24, s) * a), y = q[i].y + (float)(noise(d / 24, s + 9) * a); r.push_back(warp ? warp(x, y) : P { x, y }); }
        if (o.fill) { smooth(r, t); ink.fill(t, *o.fill); }
        if (o.closed) { const size_t k = std::min<size_t>(4, r.size() - 1); for (size_t i = 1; i <= k; i++) r.push_back({ r[i].x + (float)i * .5f + 1, r[i].y - (float)i * .7f }); }      /* a hand never meets its own start */
        if (o.under <= 0 && o.w <= 0) return; smooth(r, t); if (o.under > 0) ink.line(t, o.under, BG); if (o.w > 0) ink.line(t, o.w * (1 + .1f * (float)(hash((o.s == 0 ? 1 : o.s) + F) - .5)), o.col ? *o.col : INK);
    }
    static List oval(float x, float y, float rx, float ry, float rot = 0, double from = 0, double to = 6.2832, int n = 14)
    {
        List p; const double c = std::cos(rot), s = std::sin(rot); const bool full = to - from > 6.28; for (int i = 0; i < (full ? n : n + 1); i++) { const double t = from + (to - from) * i / n, u = std::cos(t) * rx, v = std::sin(t) * ry; p.push_back({ (float)(x + u * c - v * s), (float)(y + u * s + v * c) }); } return p;
    }
    void ring(float x, float y, float rx, float ry, Style o) { o.curve = o.closed = true; const double f = std::fmod(o.s * 1.7, 6.28); draw(oval(x, y, rx, ry, o.rot, f, f + 6.28319), o); }
    void arc(float x, float y, float rx, float ry, double a, double b, Style o) { o.curve = true; draw(oval(x, y, rx, ry, o.rot, a, b, 9), o); }
    void tube(const List &p, float w, Style o) { o.w = w + 5.4f; draw(p, o); o.w = w; o.col = &BG; draw(p, o); }      /* an outlined limb */
    /* ---- writing */
    static const Letter *letter(int c) { for (auto &l : LETTERS) if (l.code == c) return &l; return nullptr; }
    static std::vector<int> codes(const std::string &s) { std::vector<int> v; for (size_t i = 0; i < s.size();) { const unsigned char c = (unsigned char)s[i]; if (c < 0x80) { v.push_back(c); i++; } else if (c < 0xe0) { v.push_back((c & 31) << 6 | (s[std::min(i + 1, s.size() - 1)] & 63)); i += 2; } else { v.push_back((c & 15) << 12 | (s[std::min(i + 1, s.size() - 1)] & 63) << 6 | (s[std::min(i + 2, s.size() - 1)] & 63)); i += 3; } } return v; }
    static float width(const std::string &s, float h) { float a = 0; for (int c : codes(s)) { auto *l = letter(c); a += l ? l->wide : 5.3f; } return a * h / 6 - 1.2f * h / 6; }
    struct Text { bool mid = false; double s = 2; float w = 0, grow = 0, under = 0; const Tone *col = nullptr; };
    void write(const std::string &txt, float x, float y, float h, const Text &o)
    {
        if (o.mid) x -= width(txt, h) / 2; const float k = h / 6; int i = 0;
        for (int c : codes(txt)) {
            const float rr = (float)(hash(i * 3.1 + o.s) - .5) * .12f, dy = (float)(hash(i * 7.7 + o.s) - .5) * h * .1f, gx = o.grow > 0 ? 1 + (float)i * o.grow : 1; const Letter *l = letter(c);
            if (l) { const float *z = LINES + l->at; for (int st = 0; st < l->strokes; st++) { const bool curve = z[0] > .5f; const int n = (int)z[1]; z += 2; List p; for (int j = 0; j < n; j++, z += 2) { const float u = z[0] * k * gx, v = (z[1] - 3) * k * gx; p.push_back({ x + u - v * rr, y + v + u * rr + dy }); } Style q; q.curve = curve; q.w = o.w > 0 ? o.w : std::max(1.7f, h * .13f); q.col = o.col; q.a = std::min(1.f, h * .035f); q.s = i * 5 + o.s; q.under = o.under; draw(p, q); } }
            x += (l ? l->wide : 5.3f) * k * gx; i++;
        }
    }
private:
    List q, r, t;
    void sample(const List &p, bool curve, bool closed)
    {
        q.clear(); const int n = (int)p.size(); auto at = [&](int i) { return p[(size_t)(closed ? (i + n) % n : std::clamp(i, 0, n - 1))]; };
        for (int i = 0; i < (closed ? n : n - 1); i++) { const P a = at(i - 1), b = at(i), c = at(i + 1), d = at(i + 2); const int m = std::max(1, (int)std::ceil(std::hypot(c.x - b.x, c.y - b.y) / 9)); for (int j = 0; j < m; j++) { const float u = (float)j / (float)m; if (!curve) q.push_back({ b.x + (c.x - b.x) * u, b.y + (c.y - b.y) * u }); else { auto f = [u](float A, float B, float C, float D) { return .5f * (2 * B + (C - A) * u + (2 * A - 5 * B + 4 * C - D) * u * u + (3 * B - A - 3 * C + D) * u * u * u); }; q.push_back({ f(a.x, b.x, c.x, d.x), f(a.y, b.y, c.y, d.y) }); } } }
        q.push_back(at(closed ? 0 : n - 1));
    }
    /* round every corner a little: curves through the middles */
    static void smooth(const List &v, List &o)
    {
        o.clear(); if (v.size() < 3) { o = v; return; } o.push_back(v[0]); P from = v[0];
        for (size_t i = 1; i + 1 < v.size(); i++) { const P to { (v[i].x + v[i + 1].x) / 2, (v[i].y + v[i + 1].y) / 2 }; o.push_back({ from.x * .25f + v[i].x * .5f + to.x * .25f, from.y * .25f + v[i].y * .5f + to.y * .25f }); o.push_back(to); from = to; } o.push_back(v.back());
    }
};
}
