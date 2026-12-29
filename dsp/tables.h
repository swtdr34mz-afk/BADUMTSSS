/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (BADUMTSSS) */
/* The drums, how each one gives way (SAG), what the years do to it (AGE), the five kits' rooms and glue, the five grooves with
 * their clocks (PROMILLE). The same numbers as tools/kit (sag.py, kits.py, grooves.py): change both. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace bd {
enum Lane { KICK, SNARE, HAT, T14, T15, T16, T18, CRASH, RIDE, CHINA, NL };
enum Art { A_KICK, A_SNARE, A_RIM, A_STICK, A_HAT, A_HATC, A_HATO, A_HATF, A_T14, A_T15, A_T16, A_T18, A_CRASH, A_RIDE, A_BELL, A_CHINA, NA };
inline constexpr const char *ART[NA] = { "kick", "snare", "rim", "stick", "hat", "hatc", "hato", "hatf", "t14", "t15", "t16", "t18", "crash", "ride", "bell", "china" };
inline constexpr int LANE_OF[NA] = { KICK, SNARE, SNARE, SNARE, HAT, HAT, HAT, HAT, T14, T15, T16, T18, CRASH, RIDE, RIDE, CHINA };
inline constexpr const char *LANE_ID[NL] = { "kick", "snare", "hat", "t14", "t15", "t16", "t18", "crash", "ride", "china" };
inline constexpr const char *LANE_NAME[NL] = { "KICK", "SNARE", "HI-HAT", "HIGH TOM", "MID TOM", "LOW TOM", "FLOOR TOM", "CRASH", "RIDE", "CHINA" };
inline bool isTom(int l) { return l >= T14 && l <= T18; }

/* late: ms behind the beat, lazy: ms more for a soft stroke, drift: ms the hand wanders; up: semitones too high at the stroke, gone
 * after upT s; down: semitones it sinks while ringing, over downT s; pull: dB it takes from the others at a hard stroke, give: how much
 * it gives way itself; bloom: dB it swells after the stroke, over bloomT s; glue: s the old sound sticks under the next stroke */
struct Sag { float late, lazy, drift, up, upT, down, downT, pull, give, bloom, bloomT, glue; };
inline constexpr Sag S_KICK { 4, 8, 3, 2.6f, .040f, .55f, .28f, 3.6f, .15f, 1.5f, .09f, 0 }, S_SNARE { 17, 20, 5, 1.1f, .050f, .85f, .22f, 3.0f, .10f, 2.5f, .08f, 0 },
    S_HAT { 11, 16, 9, 0, .05f, .70f, .30f, 0, 1.0f, 2.0f, .05f, .16f }, S_TOM { 13, 14, 6, 1.9f, .075f, 1.0f, .40f, 2.2f, .25f, 2.0f, .10f, 0 },
    S_CRASH { 9, 10, 6, 0, .05f, .60f, 1.1f, 1.6f, .80f, 4.0f, .22f, 0 }, S_RIDE { 10, 14, 8, 0, .05f, .45f, 1.0f, 0, .80f, 2.0f, .10f, 0 }, S_CHINA { 10, 10, 6, 0, .05f, .90f, .60f, 1.8f, .60f, 2.5f, .12f, 0 };
inline const Sag &sagOf(int l) { static const Sag *t[NL] = { &S_KICK, &S_SNARE, &S_HAT, &S_TOM, &S_TOM, &S_TOM, &S_TOM, &S_CRASH, &S_RIDE, &S_CHINA }; return *t[l]; }
inline constexpr float SAG_AT[NL] = { .55f, .7f, .8f, .7f, .7f, .7f, .7f, .6f, .6f, .6f };      /* where the knobs stand in a kit whose SAG is 1 */
inline constexpr float SEND[NA] = { -13, -1, -1, -3, -13, -14, -16, -10, -4, -4, -5, -5, -18, -18, -18, -18 };
inline constexpr float TRIM[NA] = { 0, 0, 0, 0, -1, -3, -1.5f, -1.5f, 0, 0, 0, 0, -2, -2, 0, -2 };
/* AGE: the top goes, a little body comes; the edge of every stroke runs through all-passes; the tape gives up loud treble first */
inline constexpr float DULL[NL][2] = { { 7000, 3400 }, { 9000, 4800 }, { 8500, 4600 }, { 6500, 3600 }, { 6500, 3600 }, { 6500, 3600 }, { 6500, 3600 }, { 8000, 4400 }, { 8000, 4400 }, { 8000, 4400 } };
struct Body { float hz, q, db; };
inline constexpr Body BODY[NL] = { { 130, .9f, .7f }, { 200, .9f, .7f }, { 1500, .8f, 1.5f }, { 140, .9f, .7f }, { 140, .9f, .7f }, { 140, .9f, .7f }, { 140, .9f, .7f }, { 1500, .8f, 1.5f }, { 1500, .8f, 1.5f }, { 1500, .8f, 1.5f } };
inline constexpr float SMEAR[6] = { 900, 1500, 2300, 3300, 4600, 6200 }, ROOM_LP[3] = { 5200, 3400, 2400 }, EMPH[3] = { 0, 7, 10 }, WOW[3] = { 0, .5f, 1 };

/* ---- the grooves. A bar is 16 steps:  X hard  x normal  o softer  - quiet  g ghost  . nothing.  push: parts of a step, per drum, over
 * two bars: everybody has a clock of his own (the snare early, the kick late, the hats almost straight) */
struct Row { int art; const char *steps; };
struct Bar { Row rows[6]; };
struct Push { int step; float by; };
struct Groove { float bpm; int bars; const Bar *bar; const Push *kick, *snare, *hat, *tom; float ghost; bool oddToms; };
#define R_(a, s) { a, s }
inline constexpr Bar G_DRY[8] = {
    { { R_(A_CRASH, "x..............."), R_(A_KICK, "X......x..x....."), R_(A_SNARE, "....X..g....X..."), R_(A_HAT, "..o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X.o....x..X....o"), R_(A_SNARE, "....X....g..X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X......x..x....."), R_(A_SNARE, "....X..g....X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X.o....x..X....."), R_(A_SNARE, "....X....g..X..g"), R_(A_HAT, "x.o.x.o.x.o.x..."), R_(A_HATO, "..............o.") } },
    { { R_(A_KICK, "X......x..x....."), R_(A_SNARE, "....X..g....X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X.o....x..X....o"), R_(A_SNARE, "....X....g..X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X......x..x....."), R_(A_SNARE, "....X..g....X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X.o....x..x....."), R_(A_SNARE, "....X....g..X.xx"), R_(A_HAT, "x.o.x.o.x.o.x...") } } };
inline constexpr Bar G_HALL[8] = {
    { { R_(A_CRASH, "X..............."), R_(A_KICK, "X.....x..x......"), R_(A_SNARE, "....X.......X..."), R_(A_HAT, "....x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X..x....x.x....."), R_(A_SNARE, "....X.......X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X.....x..x......"), R_(A_SNARE, "....X.......X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X..x....x.x....."), R_(A_SNARE, "....X.......X..."), R_(A_HAT, "x.o.x.o.x.o.x..."), R_(A_HATO, "..............o.") } },
    { { R_(A_KICK, "X.....x..x......"), R_(A_SNARE, "....X.......X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X..x....x.x....."), R_(A_SNARE, "....X.......X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X.....x..x......"), R_(A_SNARE, "....X.......X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X..x....x.x....."), R_(A_SNARE, "....X..........."), R_(A_HAT, "x.o.x.o.x......."), R_(A_T14, "..........x.x..."), R_(A_T18, "..............X.") } } };
inline constexpr Bar G_DARK[4] = {
    { { R_(A_KICK, "X......o..x....."), R_(A_SNARE, "....X..g.g..X..."), R_(A_HAT, "x.o.x.o.x.o.x.o.") } },
    { { R_(A_KICK, "X..x......x..o.."), R_(A_SNARE, "....X..g....X.g."), R_(A_HAT, "x.o.x.o.x.o.x..."), R_(A_HATO, "..............o.") } },
    { { R_(A_KICK, "X......o..x....."), R_(A_SNARE, "....X..g.g..X..."), R_(A_RIDE, "x.o.x.o.x.o.x.o."), R_(A_HATF, "....x.......x...") } },
    { { R_(A_KICK, "X..x......x....."), R_(A_SNARE, "....X..g..g.X..."), R_(A_RIDE, "x.o.x.o.x.o....."), R_(A_HATF, "....x.......x..."), R_(A_T18, ".............oxX") } } };
inline constexpr Bar G_HARD[8] = {
    { { R_(A_CRASH, "X..............."), R_(A_KICK, "X.X.......X.x..."), R_(A_RIM, "....X.......X..."), R_(A_HATC, "....x...x...x...") } },
    { { R_(A_KICK, "X.X...x...X....."), R_(A_RIM, "....X.......X..."), R_(A_HATC, "x...x...x...x...") } },
    { { R_(A_KICK, "X.X.......X.x..."), R_(A_RIM, "....X.......X..."), R_(A_HATC, "x...x...x...x...") } },
    { { R_(A_KICK, "X.X...x........."), R_(A_RIM, "....X..........."), R_(A_SNARE, "........x.xxX..."), R_(A_HATC, "x...x..........."), R_(A_T14, ".............x.."), R_(A_T18, "..............X.") } },
    { { R_(A_CHINA, "X..............."), R_(A_KICK, "X.X.......X.x..."), R_(A_RIM, "....X.......X..."), R_(A_HATC, "....x...x...x...") } },
    { { R_(A_KICK, "X.X...x...X....."), R_(A_RIM, "....X.......X..."), R_(A_HATC, "x...x...x...x...") } },
    { { R_(A_KICK, "X.X.......X.x..x"), R_(A_RIM, "....X.......X..."), R_(A_HATC, "x...x...x...x...") } },
    { { R_(A_KICK, "X...x...X...x..."), R_(A_SNARE, "..xX..xX........"), R_(A_T14, "........xx......"), R_(A_T15, "..........xx...."), R_(A_T18, "............XxXX") } } };
inline constexpr Bar G_SNAP[4] = {
    { { R_(A_KICK, "X..x......x....."), R_(A_SNARE, "....X.g..g..X..g"), R_(A_HAT, "x-o-x-o-x-o-x-o-") } },
    { { R_(A_KICK, "x.x....x..x....."), R_(A_SNARE, "....X....g.gX..."), R_(A_HAT, "x-o-x-o-x-o-x-.."), R_(A_HATO, "..............o.") } },
    { { R_(A_KICK, "X..x......x..x.."), R_(A_SNARE, "....X.g..g..X..."), R_(A_HAT, "x-o-x-o-x-o-x-o-") } },
    { { R_(A_KICK, "x.x....x..x....."), R_(A_SNARE, "....X....x..X.xx"), R_(A_HAT, "x-o-x-o-x-o-x...") } } };
#undef R_
/* (a list ends with step -1; a step of the first bar also counts in the second when that has no number of its own) */
inline constexpr Push K0[] = { { 0, .05f }, { 2, .14f }, { 7, .30f }, { 10, .17f }, { 15, .34f }, { 18, .12f }, { 23, .26f }, { 26, .21f }, { 31, .36f }, { -1, 0 } }, N0[] = { { 4, -.17f }, { 12, -.12f }, { 20, -.19f }, { 28, -.13f }, { -1, 0 } }, H0[] = { { 2, .03f }, { 6, .05f }, { 10, .02f }, { 14, .06f }, { -1, 0 } };
inline constexpr Push K1[] = { { 0, .04f }, { 6, .20f }, { 9, .30f }, { 19, .28f }, { 24, .08f }, { 26, .24f }, { -1, 0 } }, N1[] = { { 4, -.15f }, { 12, -.10f }, { 20, -.16f }, { 28, -.11f }, { -1, 0 } }, H1[] = { { 2, .12f }, { 6, .15f }, { 10, .12f }, { 14, .17f }, { -1, 0 } }, T1[] = { { 10, .10f }, { 12, .05f }, { 14, .16f }, { -1, 0 } };
inline constexpr Push K2[] = { { 0, .06f }, { 7, .30f }, { 10, .20f }, { 19, .27f }, { 26, .22f }, { 29, .31f }, { -1, 0 } }, N2[] = { { 4, -.20f }, { 12, -.13f }, { 20, -.21f }, { 28, -.15f }, { -1, 0 } }, H2[] = { { 2, .06f }, { 6, .10f }, { 10, .05f }, { 14, .11f }, { -1, 0 } }, T2[] = { { 29, .24f }, { 30, .12f }, { 31, .20f }, { -1, 0 } };
inline constexpr Push K3[] = { { 0, .03f }, { 2, .18f }, { 10, .20f }, { 12, .06f }, { 15, .28f }, { 18, .16f }, { 22, .22f }, { 26, .18f }, { -1, 0 } }, N3[] = { { 4, -.14f }, { 12, -.10f }, { 20, -.15f }, { 28, -.11f }, { -1, 0 } };
inline constexpr Push K4[] = { { 0, .05f }, { 3, .32f }, { 10, .16f }, { 13, .30f }, { 18, .13f }, { 23, .28f }, { 26, .20f }, { -1, 0 } }, N4[] = { { 4, -.18f }, { 12, -.12f }, { 20, -.18f }, { 28, -.14f }, { -1, 0 } }, H4[] = { { 1, .05f }, { 3, .05f }, { 5, .05f }, { 7, .05f }, { 9, .05f }, { 11, .05f }, { 13, .05f }, { 15, .05f }, { -1, 0 } }, NONE[] = { { -1, 0 } };
inline constexpr Groove GROOVES[5] = { { 88, 8, G_DRY, K0, N0, H0, NONE, .14f, false }, { 76, 8, G_HALL, K1, N1, H1, T1, .12f, false }, { 78, 4, G_DARK, K2, N2, H2, T2, .18f, false }, { 94, 8, G_HARD, K3, N3, NONE, NONE, .10f, true }, { 98, 4, G_SNAP, K4, N4, H4, NONE, .14f, false } };
inline float velocityOf(char c) { return c == 'X' ? .94f : c == 'x' ? .78f : c == 'o' ? .60f : c == '-' ? .38f : c == 'g' ? .09f : 0.f; }
/* how far this stroke lies off the grid, in steps, at PROMILLE 1.0 */
inline float push(int kit, int art, int step32, bool ghost)
{
    const auto &g = GROOVES[kit]; if (ghost) return g.ghost; const int l = LANE_OF[art]; const bool hat = l == HAT || l == RIDE; const int s = ((step32 % 32) + 32) % 32;
    if (isTom(l) && g.oddToms) return s % 2 ? .16f : .04f;
    const Push *p = l == KICK || l == CRASH || l == CHINA ? g.kick : l == SNARE ? g.snare : hat ? g.hat : g.tom;
    float early = (s % 2 && !hat) ? .2f : 0.f; for (auto *q = p; q->step >= 0; q++) { if (q->step == s) return q->by; if (q->step == s % 16) early = q->by; }
    return early;
}
inline float earliest(int kit) { float m = 0; for (auto *q = GROOVES[kit].snare; q->step >= 0; q++) m = std::min(m, q->by); return m; }

/* ---- the kits */
struct KitMix { const char *name; float room, dirt, sag, gain; };      /* gain: against the common level, dB */
inline constexpr KitMix KITS[5] = { { "DRY", -15.5f, 1.5f, 1.0f, 0 }, { "HALL", -12.0f, 1.2f, 1.0f, 0 }, { "DARK", -14.0f, 1.6f, 1.15f, -.2f }, { "HARD", -14.5f, 2.3f, .8f, 1.3f }, { "SNAP", -18.0f, 1.3f, .65f, 1.9f } };
inline float sagStart(int kit, int lane) { return std::min(1.f, SAG_AT[lane] * KITS[kit].sag); }
}
