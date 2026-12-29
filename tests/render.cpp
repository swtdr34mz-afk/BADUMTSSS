/* Renders a kit without a DAW:  render FOLDER KIT OUT.f32 SECONDS [sr=44100] [age=1] [promille=1] [drive=.2] [room=.4] [what=groove|hits|art:kick:.9] [sag=1]
 * FOLDER holds KIT.txt, KIT_room.bin and the strokes as KIT_art.s16 (the plugin reads the same from its .ogg) */
#include "../dsp/engine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
static std::vector<int16_t> file(const std::string &p) { std::vector<int16_t> d; if (FILE *f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); d.resize((size_t)ftell(f) / 2); rewind(f); if (fread(d.data(), 2, d.size(), f) != d.size()) d.clear(); fclose(f); } return d; }
int main(int c, char **v)
{
    std::string dir = v[1], kit = v[2]; std::map<std::string, std::string> o { { "sr", "44100" }, { "age", "1" }, { "promille", "1" }, { "drive", ".2" }, { "room", ".4" }, { "what", "groove" }, { "sag", "1" }, { "block", "480" }, { "seed", "0" }, { "bus", "" } }; for (int i = 5; i < c; i++) { std::string s = v[i]; o[s.substr(0, s.find('='))] = s.substr(s.find('=') + 1); } auto num = [&](const char *n) { return atof(o[n].c_str()); };
    auto K = std::make_unique<bd::Kit>(); for (int i = 0; i < 5; i++) if (kit == bd::KITS[i].name) K->index = i; float roomGain = 1; int roomLen = 0;
    for (int a = 0; a < bd::NA; a++) K->part[a].pcm = file(dir + "/" + kit + "_" + bd::ART[a] + ".s16");
    if (FILE *f = fopen((dir + "/" + kit + ".txt").c_str(), "r")) { char n[16]; int i, r, at, len; float g; while (fscanf(f, "%15s %d %d %d %d %f", n, &i, &r, &at, &len, &g) == 6) { if (!strcmp(n, "room")) { roomGain = g; roomLen = len; continue; } for (int a = 0; a < bd::NA; a++) if (!strcmp(n, bd::ART[a])) { K->part[a].s[i][r] = { at, len, g }; K->part[a].layers = std::max(K->part[a].layers, i + 1); K->part[a].ready = true; } } fclose(f); }
    const double sr = num("sr"); auto ir = file(dir + "/" + kit + "_room.bin"); const int m = (int)(roomLen * sr / 44100); std::vector<float> l((size_t)m), r((size_t)m); const float scale = roomGain / 32767.f * (float)(44100 / sr);
    for (int i = 0; i < m; i++) { const double p = i * 44100.0 / sr; const int k = (int)p; const float f = (float)(p - k); auto g = [&](int ch) { const float a = ir[(size_t)(2 * k + ch)], b = k + 1 < roomLen ? ir[(size_t)(2 * k + 2 + ch)] : 0; return (a + (b - a) * f) * scale; }; l[(size_t)i] = g(0); r[(size_t)i] = g(1); }
    bd::RoomSpectra rs(l.data(), r.data(), m); auto E = std::make_unique<bd::Engine>(); auto &e = *E; for (int i = 0; i < bd::NL; i++) { e.k.level[i] = 1; e.k.tune[i] = 0; e.k.damp[i] = 0; e.k.sag[i] = (float)(bd::sagStart(K->index, i) * num("sag")); }
    e.k.age = (int)num("age"); e.k.promille = (float)num("promille"); e.k.drive = (float)num("drive"); e.k.room = (float)num("room"); e.prepare(sr); e.use(K.get(), &rs); for (int i = 0; i < (int)num("seed"); i++) e.strike(0, 0.001f, 0, {}); if (num("seed") > 0) e.reset();
    const int n = (int)(atof(v[4]) * sr), B = (int)num("block"); std::vector<float> L((size_t)B), R((size_t)B), bL((size_t)B), bR((size_t)B), out; const std::string w = o["what"]; if (w == "groove") e.setGroove(true); else { const auto p = w.find(':'), q = w.rfind(':'); const std::string a = w.substr(p + 1, q - p - 1); for (int i = 0; i < bd::NA; i++) if (a == bd::ART[i]) e.strike(i, (float)atof(w.substr(q + 1).c_str()), 0, {}); }
    const auto t0 = std::chrono::steady_clock::now(); double worst = 0; for (int i = 0; i < n; i += B) { const auto a = std::chrono::steady_clock::now(); float *outs[2 * (bd::NL + 1)] {}; if (o["bus"].size()) { const int b = o["bus"] == "room" ? bd::NL : atoi(o["bus"].c_str()); std::fill(bL.begin(), bL.end(), 0.f); std::fill(bR.begin(), bR.end(), 0.f); outs[2 * b] = bL.data(); outs[2 * b + 1] = bR.data(); } e.run(L.data(), R.data(), B, o["bus"].size() ? outs : nullptr); if (o["bus"].size()) { L = bL; R = bR; } worst = std::max(worst, std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count()); for (int j = 0; j < B; j++) { out.push_back(L[(size_t)j]); out.push_back(R[(size_t)j]); } }
    const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); printf("%s: %.1f %% of one core, worst block %.0f %%\n", kit.c_str(), 100 * t / (n / sr), 100 * worst / (B / sr)); if (FILE *f = fopen(v[3], "wb")) { fwrite(out.data(), 4, out.size(), f); fclose(f); } return 0;
}
