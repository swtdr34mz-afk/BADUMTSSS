/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The parts of the mixer: filters, tape, glue, the room, the worn tape machine. */
#pragma once
#include <array>
#include <cmath>
#include <complex>
#include <memory>
#include <vector>

namespace bd {
inline float gain(float db) { return std::pow(10.f, db * .05f); }
constexpr float PI = 3.14159265f;
/* a quick tanh, exact to four digits */
inline float th(float x) { x = x < -4.9f ? -4.9f : x > 4.9f ? 4.9f : x; const float q = x * x; return x * (135135.f + q * (17325.f + q * (378.f + q))) / (135135.f + q * (62370.f + q * (3150.f + q * 28.f))); }

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] {};
    void clear() { z[0][0] = z[0][1] = z[1][0] = z[1][1] = 0; }
    void put(double B0, double B1, double B2, double A0, double A1, double A2) { b0 = (float)(B0 / A0); b1 = (float)(B1 / A0); b2 = (float)(B2 / A0); a1 = (float)(A1 / A0); a2 = (float)(A2 / A0); }
    static void base(double sr, double f, double q, double &c, double &al) { const double w = 2 * 3.14159265358979 * std::min(f, .49 * sr) / sr; c = std::cos(w); al = std::sin(w) / (2 * q); }
    void lp(double sr, double f, double q) { double c, l; base(sr, f, q, c, l); put((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + l, -2 * c, 1 - l); }
    void hp(double sr, double f, double q) { double c, l; base(sr, f, q, c, l); put((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + l, -2 * c, 1 - l); }
    void ap(double sr, double f, double q) { double c, l; base(sr, f, q, c, l); put(1 - l, -2 * c, 1 + l, 1 + l, -2 * c, 1 - l); }
    void pk(double sr, double f, double q, double g) { double c, l; base(sr, f, q, c, l); const double A = std::pow(10, g / 40); put(1 + l * A, -2 * c, 1 - l * A, 1 + l / A, -2 * c, 1 - l / A); }
    void ls(double sr, double f, double q, double g) { double c, l; base(sr, f, q, c, l); const double A = std::pow(10, g / 40), r = 2 * std::sqrt(A) * l; put(A * ((A + 1) - (A - 1) * c + r), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - r), (A + 1) + (A - 1) * c + r, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - r); }
    void hs(double sr, double f, double q, double g) { double c, l; base(sr, f, q, c, l); const double A = std::pow(10, g / 40), r = 2 * std::sqrt(A) * l; put(A * ((A + 1) + (A - 1) * c + r), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - r), (A + 1) - (A - 1) * c + r, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - r); }
    void run(float *l, float *r, int n)
    {
        float *x[2] { l, r };
        for (int k = 0; k < 2; k++) { float p = z[k][0], q = z[k][1], *v = x[k]; for (int i = 0; i < n; i++) { const float in = v[i], y = b0 * in + p; p = b1 * in - a1 * y + q; q = b2 * in - a2 * y; v[i] = y; } if (std::abs(p) < 1e-18f) p = 0; if (std::abs(q) < 1e-18f) q = 0; z[k][0] = p; z[k][1] = q; }
    }
};

/* soft, slightly uneven tape: four times oversampled */
class Tape
{
public:
    static constexpr int TAPS = 64, PH = TAPS / 4;
    Tape()
    {
        double sum = 0; std::array<double, TAPS> h {}; for (int i = 0; i < TAPS; i++) { const double t = i - (TAPS - 1) * .5, x = 3.14159265358979 * t / 4 * .92, w = .42 - .5 * std::cos(2 * 3.14159265358979 * (i + .5) / TAPS) + .08 * std::cos(4 * 3.14159265358979 * (i + .5) / TAPS); h[(size_t)i] = (t == 0 ? 1 : std::sin(x) / x) * w; sum += h[(size_t)i]; }
        for (int i = 0; i < TAPS; i++) { down[i] = (float)(h[(size_t)i] / sum); up[i % 4][i / 4] = (float)(4 * h[(size_t)i] / sum); }
    }
    void clear() { for (auto &k : in) for (auto &v : k) v = 0; for (auto &k : fast) for (auto &v : k) v = 0; at = 0; }
    float drive = 1, back = 1;                        /* gains before and after */
    void set(float db, float makeup = .82f) { drive = gain(db); back = gain(-db * makeup); }
    void run(float *l, float *r, int n)
    {
        float *x[2] { l, r };
        static const float bias = std::tanh(.06f);
        for (int i = 0; i < n; i++) {
            at = (at + PH - 1) % PH; fat = (fat + TAPS - 4) % TAPS;
            for (int k = 0; k < 2; k++) {
                in[k][at] = in[k][at + PH] = x[k][i] * drive; const float *q = in[k] + at;
                for (int p = 0; p < 4; p++) { float s = 0; const float *h = up[p]; for (int j = 0; j < PH; j++) s += h[j] * q[j]; const float y = th(s + .06f) - bias; const int to = fat + 3 - p; fast[k][to] = fast[k][to + TAPS] = y; }
                const float *f = fast[k] + fat; float s = 0; for (int j = 0; j < TAPS; j++) s += down[j] * f[j]; x[k][i] = s * back;
            }
        }
    }
    /* the same without oversampling and so without a delay: for what is dark already */
    void plain(float *l, float *r, int n) const { static const float bias = std::tanh(.06f); for (int i = 0; i < n; i++) { l[i] = (th(l[i] * drive + .06f) - bias) * back; r[i] = (th(r[i] * drive + .06f) - bias) * back; } }
private:
    float up[4][PH], down[TAPS], in[2][2 * PH] {}, fast[2][2 * TAPS] {}; int at = 0, fat = 0;
};

/* one gain for both sides, moved slowly in dB */
struct Glue
{
    float thr = -13, ratio = 1.8f, knee = 6, mk = 0, a = 0, r = 0, s = 0;
    void set(double sr, float t, float q, double att, double rel, float make) { thr = t; ratio = q; mk = make; a = (float)std::exp(-1 / (att * sr)); r = (float)std::exp(-1 / (rel * sr)); }
    void run(float *l, float *rr, int n)
    {
        for (int i = 0; i < n; i++) {
            const float over = 8.6858896f * std::log(std::max(std::abs(l[i]), std::abs(rr[i])) + 1e-7f) - thr; const float w = 1 - 1 / ratio, g = over <= -knee / 2 ? 0 : over >= knee / 2 ? over * w : (over + knee / 2) * (over + knee / 2) / (2 * knee) * w;
            const float k = g > s ? a : r; s = k * s + (1 - k) * g; const float m = std::exp(.11512925f * (mk - s)); l[i] *= m; rr[i] *= m;
        }
        if (s < 1e-9f) s = 0;
    }
};

/* ---- the room: a recorded impulse, in pieces of 128 and 1024 samples. The first sound comes back after more than 4 ms, so the pieces cost no time */
using Cx = std::complex<float>;
class Fft
{
public:
    explicit Fft(int n) : N(n), w((size_t)n / 2), rev((size_t)n) { for (int i = 0; i < n / 2; i++) w[(size_t)i] = std::polar(1.f, (float)(-2 * 3.14159265358979 * i / n)); int b = 0; while ((1 << b) < n) b++; for (int i = 0; i < n; i++) { int r = 0; for (int k = 0; k < b; k++) if (i >> k & 1) r |= 1 << (b - 1 - k); rev[(size_t)i] = r; } }
    void run(Cx *x, bool inverse) const
    {
        for (int i = 0; i < N; i++) if (rev[(size_t)i] > i) std::swap(x[i], x[rev[(size_t)i]]);
        for (int len = 2; len <= N; len *= 2) { const int h = len / 2, st = N / len; for (int i = 0; i < N; i += len) for (int k = 0; k < h; k++) { const float wr = w[(size_t)(k * st)].real(), wi = inverse ? -w[(size_t)(k * st)].imag() : w[(size_t)(k * st)].imag(); Cx &p = x[i + k], &q = x[i + k + h]; const float tr = q.real() * wr - q.imag() * wi, ti = q.real() * wi + q.imag() * wr; q = Cx(p.real() - tr, p.imag() - ti); p = Cx(p.real() + tr, p.imag() + ti); } }
    }
    const int N;
private:
    std::vector<Cx> w; std::vector<int> rev;
};
/* the spectra of one room at one sample rate; shared, never changed */
struct RoomSpectra
{
    struct Part { int block = 0, count = 0; std::vector<float> re[2], im[2]; };      /* count x (block + 1) bins */
    Part near_, far_;
    RoomSpectra(const float *l, const float *r, int n) { fill(near_, 128, 7, l, r, n); fill(far_, 1024, std::max(0, (n - 1024 + 1023) / 1024), l, r, n); }
private:
    static void fill(Part &p, int B, int count, const float *l, const float *r, int n)
    {
        p.block = B; p.count = count; Fft f(2 * B); const size_t bins = (size_t)B + 1; std::vector<Cx> x((size_t)(2 * B));
        for (int c = 0; c < 2; c++) { const float *ir = c ? r : l; p.re[c].assign(bins * (size_t)count, 0); p.im[c].assign(bins * (size_t)count, 0); for (int k = 0; k < count; k++) { for (int i = 0; i < 2 * B; i++) { const int at = B * (k + 1) + i; x[(size_t)i] = i < B && at < n ? ir[at] : 0.f; } f.run(x.data(), false); for (size_t b = 0; b < bins; b++) { p.re[c][(size_t)k * bins + b] = x[b].real(); p.im[c][(size_t)k * bins + b] = x[b].imag(); } } }
    }
};
class Room
{
public:
    void prepare(double sr) { a.prepare(128, 7); b.prepare(1024, 2 + (int)(2.5 * sr / 1024)); }      /* the longest room lasts 2.4 s */
    void clear() { a.clear(); b.clear(); }
    void run(const RoomSpectra &s, const float *l, const float *r, float *ol, float *orr, int n) { for (int i = 0; i < n; i++) { ol[i] = orr[i] = 0; } a.run(s.near_, l, r, ol, orr, n); b.run(s.far_, l, r, ol, orr, n); }
private:
    struct Line
    {
        int B = 0, most = 0, at = 0, head = 0; std::unique_ptr<Fft> fft; std::vector<Cx> in, x; std::vector<Cx> out, over; std::vector<float> hr[2], hi[2], sr, si;
        void prepare(int block, int parts) { B = block; most = parts; fft = std::make_unique<Fft>(2 * B); const auto z = (size_t)B; in.assign(2 * z, {}); x.assign(2 * z, {}); out.assign(z, {}); for (int c = 0; c < 2; c++) { hr[c].assign((z + 1) * (size_t)most, 0); hi[c].assign((z + 1) * (size_t)most, 0); } sr.assign(z + 1, 0); si = sr; at = head = 0; }
        void clear() { for (auto &v : in) v = {}; for (auto &v : out) v = {}; for (int c = 0; c < 2; c++) { std::fill(hr[c].begin(), hr[c].end(), 0.f); std::fill(hi[c].begin(), hi[c].end(), 0.f); } }
        void run(const RoomSpectra::Part &p, const float *l, const float *r, float *ol, float *orr, int n)
        {
            for (int i = 0; i < n; i++) { ol[i] += out[(size_t)at].real(); orr[i] += out[(size_t)at].imag(); in[(size_t)(B + at)] = Cx(l[i], r[i]); if (++at == B) { at = 0; block(p); } }
        }
        void block(const RoomSpectra::Part &p)
        {
            const int M = 2 * B; const size_t bins = (size_t)B + 1; x = in; std::copy(in.begin() + B, in.end(), in.begin()); fft->run(x.data(), false); head = (head + most - 1) % most;
            { float *ar = &hr[0][(size_t)head * bins], *ai = &hi[0][(size_t)head * bins], *br = &hr[1][(size_t)head * bins], *bi = &hi[1][(size_t)head * bins]; for (int k = 0; k <= B; k++) { const Cx u = x[(size_t)k], v = std::conj(x[(size_t)((M - k) % M)]); const Cx s = (u + v) * .5f, d = (u - v) * .5f; ar[k] = s.real(); ai[k] = s.imag(); br[k] = d.imag(); bi[k] = -d.real(); } }
            Cx *y = x.data(); std::vector<float> *S[2] { &sr, &si }; (void)S; float *Yr = sr.data(), *Yi = si.data(); const int count = std::min(p.count, most);
            for (int c = 0; c < 2; c++) {
                std::fill(sr.begin(), sr.end(), 0.f); std::fill(si.begin(), si.end(), 0.f);
                for (int k = 0; k < count; k++) { const size_t h = (size_t)((head + k) % most) * bins; const float *xr = &hr[c][h], *xi = &hi[c][h], *Hr = &p.re[c][(size_t)k * bins], *Hi = &p.im[c][(size_t)k * bins]; for (size_t b = 0; b < bins; b++) { Yr[b] += xr[b] * Hr[b] - xi[b] * Hi[b]; Yi[b] += xr[b] * Hi[b] + xi[b] * Hr[b]; } }
                for (int k = 0; k < M; k++) { const Cx v = k <= B ? Cx(Yr[k], Yi[k]) : Cx(Yr[M - k], -Yi[M - k]); if (c == 0) y[k] = v; else y[k] += Cx(-v.imag(), v.real()); }
            }
            fft->run(y, true); const float g = 1.f / (float)M; for (int i = 0; i < B; i++) out[(size_t)i] = y[B + i] * g;
        }
    } a, b;
};

/* a worn tape: slow wow, a little flutter */
class Wow
{
public:
    void prepare(double rate) { sr = rate; L.assign(2048, 0.f); R = L; clear(); }
    void clear() { std::fill(L.begin(), L.end(), 0.f); std::fill(R.begin(), R.end(), 0.f); }
    void run(float *l, float *r, int n, float want)
    {
        for (int i = 0; i < n; i++) {
            depth += (want - depth) * .0004f; t += 1 / sr; if (t > 1e4) t -= 1e4; if (i % 16 == 0 || n < 16) { const double d = .0004 + depth * (.00174 + .0011 * std::sin(2 * 3.14159265358979 * .47 * t + .8) + .0006 * std::sin(2 * 3.14159265358979 * .83 * t + 2) + .000035 * std::sin(2 * 3.14159265358979 * 6.3 * t)); aim = d * sr; if (now < 0) now = aim; slope = (aim - now) / 16; }
            now += slope; L[(size_t)at] = l[i]; R[(size_t)at] = r[i]; const double p = at - now + 4096; const int k = (int)p; const float f = (float)(p - k);
            auto read = [&](const std::vector<float> &b) { const float a0 = b[(size_t)((k - 1) & 2047)], a1 = b[(size_t)(k & 2047)], a2 = b[(size_t)((k + 1) & 2047)], a3 = b[(size_t)((k + 2) & 2047)]; const float c1 = .5f * (a2 - a0), c2 = a0 - 2.5f * a1 + 2 * a2 - .5f * a3, c3 = .5f * (a3 - a0) + 1.5f * (a1 - a2); return ((c3 * f + c2) * f + c1) * f + a1; };
            l[i] = read(L); r[i] = read(R); at = (at + 1) & 2047;
        }
    }
private:
    double sr = 44100, t = 0, aim = 0, now = -1, slope = 0; float depth = 0; int at = 0; std::vector<float> L, R;
};
}
