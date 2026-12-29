/* Draws the panel without a window:  picture OUT.ppm [scale=1] [t=2] [promille=1] [drive=.2] [age=1] [kit=0] [groove=0] [hit=art:vel:secondsAgo,...] [sag=.7] [n=1] */
#include "../src/draw/band.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>
int main(int c, char **v)
{
    std::map<std::string, std::string> o { { "scale", "1" }, { "t", "2" }, { "promille", "1" }, { "drive", ".2" }, { "age", "1" }, { "kit", "0" }, { "groove", "0" }, { "hit", "" }, { "sag", ".7" }, { "n", "1" }, { "at", "20" }, { "idle", "0" }, { "name", "" }, { "hover", "-1" }, { "drag", "-1" } }; for (int i = 2; i < c; i++) { std::string s = v[i]; o[s.substr(0, s.find('='))] = s.substr(s.find('=') + 1); } auto num = [&](const char *n) { return (float)atof(o[n].c_str()); };
    const float k = num("scale"); const int w = (int)(1100 * k), h = (int)(760 * k); std::vector<uint32_t> px((size_t)(w * h)); pen::Band b; pen::View u; u.kit = (int)num("kit"); u.name = o["name"].size() ? o["name"] : bd::KITS[u.kit].name; u.under = "KIT " + std::to_string(u.kit + 1) + "/5"; u.bpm = bd::GROOVES[u.kit].bpm; u.promille = num("promille"); u.knob[pen::H_LEVEL] = .75f; u.knob[pen::H_TUNE] = .5f; u.knob[pen::H_SAG] = num("sag"); u.knob[pen::H_AGE] = num("age"); u.knob[pen::H_ROOM] = .4f; u.knob[pen::H_DRIVE] = num("drive"); u.knob[pen::H_VOLUME] = .75f; u.knob[pen::H_PROMILLE] = u.promille / 3; for (auto &s : u.sag) s = num("sag"); u.groove = num("groove") > 0; u.hover = (int)num("hover"); u.drag = (int)num("drag"); if (u.drag >= 0) u.says[u.drag] = "+2.5 DB";
    const double T = num("t"); struct Hit { int a; float v, ago; }; std::vector<Hit> hits; { std::stringstream s(o["hit"]); std::string q; while (std::getline(s, q, ',')) { const auto i = q.find(':'), j = q.rfind(':'); for (int a = 0; a < bd::NA; a++) if (q.substr(0, i) == bd::ART[a]) hits.push_back({ a, (float)atof(q.substr(i + 1, j - i - 1).c_str()), (float)atof(q.substr(j + 1).c_str()) }); } }
    const double step = 1. / 30; double cost = 0; int frames = 0; std::vector<bool> did(hits.size(), false); if (num("idle") <= 0) b.wake(T); for (double t = std::max(0., T - 1.5); t <= T + 1e-9; t += step) { for (size_t i = 0; i < hits.size(); i++) if (!did[i] && T - hits[i].ago <= t) { did[i] = true; b.show(hits[i].a, hits[i].v, false, T - hits[i].ago); } if (u.groove) u.at = num("at") + (t - T) * u.bpm / 15; const auto a = std::chrono::steady_clock::now(); b.p.ink.begin(px.data(), w, h, w, k, pen::BG); b.draw(u, t, (float)step); cost += std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count(); frames++; }
    printf("%.2f ms a frame\n", 1000 * cost / frames); FILE *f = fopen(v[1], "wb"); fprintf(f, "P6 %d %d 255\n", w, h); for (auto p : px) { const unsigned char q[3] { (unsigned char)(p >> 16), (unsigned char)(p >> 8), (unsigned char)p }; fwrite(q, 1, 3, f); } fclose(f); return 0;
}
