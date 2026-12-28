// Same script as tests/reference.js, played by the C++ rules.
#include "../src/sim/game.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace syl;
static const char* kKey[] = {"mina", "quim", "gran", "fund", "pana", "muni", "arma", "cuar", "inst", "depo", "hosp", "lleg"};
static std::string f(double x) { char b[40]; std::snprintf(b, sizeof b, "%.4f", std::floor(x * 1e4 + .5) / 1e4); return b; }

static std::string play(Game& g) {
    const Forecast P = g.forecast(); const Balance B = g.balance(P);
    std::vector<int> Z; for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && !g.front(z)) Z.push_back(z);
    auto& S = g.sides[g.player];
    while (int(S.researching.size()) < 1 + g.week % 2) {
        Tech t = kNoTech; for (int i = 0; i < kPlayerTechs && t == kNoTech; ++i) if (g.open(Tech(i)) && std::find(S.researching.begin(), S.researching.end(), i) == S.researching.end()) t = Tech(i);
        if (t == kNoTech) break;
        S.researching.push_back(t);
    }
    for (std::size_t i = 0; i < g.log.sites.size(); ++i) if (g.log.sites[i].broken && g.owns(g.log.sites[i].zone, g.player)) g.repair(g.log.sites[i].id);
    int worst = -1; auto key = [&](int e) { auto& x = map().edges[e]; return std::string(map().zones[x.a].key) + "|" + std::string(map().zones[x.b].key); };
    for (std::size_t e = 0; e < P.t.stuck.size(); ++e) if (P.t.stuck[e] > 0 && (worst < 0 || P.t.stuck[e] > P.t.stuck[worst] || (P.t.stuck[e] == P.t.stuck[worst] && key(int(e)) < key(worst)))) worst = int(e);
    if (worst >= 0 && P.t.stuck[worst] > 4 && g.log.works.size() < 5) g.lay_rail(map().edges[worst].a, map().edges[worst].b);
    static const Building o[] = {kBakery, kFarm, kAmmoPlant, kFoundry, kMine, kChemPlant, kDepot, kArmsPlant, kOffice};
    const Building k = o[(g.week * 3 + g.log.works.size()) % 9];
    std::vector<int> c; for (int z : Z) if (g.can_build(k, z)) c.push_back(z);
    if (!c.empty() && g.log.works.size() < 4) g.build(k, c[g.week % c.size()]);
    std::vector<int> me; for (const Site& s : g.log.sites) if (s.level < 3 && g.works_here(s) && s.kind != kArrivals) me.push_back(s.id);
    if (!me.empty() && g.log.works.size() < 6) g.upgrade(me[g.week % me.size()]);
    for (const Site& s : g.log.sites) if (s.kind == kArmsPlant && g.works_here(s)) { static const Good r[] = {kRifles, kMg, kRifles, kGuns}; g.set_product(s.id, r[g.week % 4]); break; }
    if (g.week == 5) g.log.order = {kDivisions, kFront, kIndustry};
    if (g.week == 12) g.log.order = {kIndustry, kFront, kDivisions};
    for (const Site& s : g.log.sites) if (s.kind == kTraining && g.works_here(s)) { if (g.log.raising.size() < 2) g.raise(S.designs[g.week % 3], s.zone); break; }
    if (g.week % 2) g.ai_military(g.player);
    else {
        std::vector<int> mv; for (std::size_t i = 0; i < g.units.size(); ++i) { const Unit& u = g.units[i]; if (u.side == g.player && u.ready && !g.front(u.zone) && u.morale > 50) mv.push_back(int(i)); }
        for (int i : mv) { int b = -1; for (int z : g.reach(g.units[i])) if (g.front(z) && (b < 0 || g.stacked(z) < g.stacked(b))) b = z; if (b >= 0) g.move(i, b); }
        for (int z = 0; z < kZones && !g.over; ++z) {
            if (g.owns(z, g.player)) continue;
            std::vector<int> C; for (std::size_t i = 0; i < g.units.size() && C.size() < 5; ++i) { const Unit& u = g.units[i]; if (u.side == g.player && u.ready && map().edge(u.zone, z) >= 0 && u.ammo > 40 && u.morale > 50) C.push_back(int(i)); }
            if (!C.empty() && g.odds(C, z).chance > .75) g.attack(C, z, true);
        }
    }
    std::string s; for (int i = 0; i < kGoods; ++i) s += (i ? " " : "") + f(B[i].have) + "/" + f(B[i].in) + "/" + f(B[i].out);
    return s;
}
int main(int argc, char** argv) {
    const int n = argc > 1 ? std::atoi(argv[1]) : 3; const bool quiet = argc > 2 && !std::strcmp(argv[2], "bench");
    int weeks = 0; const auto t0 = std::chrono::steady_clock::now();
    for (Side s : {kRepublic, kNational}) for (int d = 0; d < 3; ++d) for (int i = 0; i < n; ++i) {
        Game g(s, d, std::uint32_t(i * 811 + 3));
        while (!g.over) {
            const std::string x = play(g);
            if (!g.over) g.end_week();
            ++weeks;
            { Game h; const std::string bytes = save(g); if (!load(h, bytes) || save(h) != bytes) { std::puts("SAVE BROKEN"); return 1; } g = std::move(h); }
            if (quiet) continue;
            std::string o = std::string(s ? "N" : "R") + std::to_string(d) + std::to_string(i) + " w" + std::to_string(g.week) + " rng" + std::to_string(g.rng) + " ";
            for (const Zone& z : g.zones) { char b[16]; std::snprintf(b, sizeof b, "%s%g", z.owner ? "N" : "R", z.trench); o += b; }
            o += " L" + std::to_string(g.madrid_lines); std::puts(o.c_str()); o.clear();
            for (const Unit& u : g.units) o += (o.empty() ? "" : " ") + std::to_string(u.id) + "," + std::to_string(u.zone) + "," + f(u.men) + "," + f(u.ammo) + "," + f(u.food) + "," + f(u.morale) + "," + f(u.xp);
            std::puts(o.c_str()); o.clear();
            for (int z = 0; z < kZones; ++z) { if (z) o += " "; for (int k = 0; k < kGoods; ++k) o += (k ? "," : "") + f(g.stock(z, Good(k))); }
            std::puts(o.c_str()); o.clear();
            for (std::size_t j = 0; j < g.log.sites.size(); ++j) { const Site& e = g.log.sites[j]; o += (j ? " " : "") + std::to_string(e.zone) + kKey[e.kind] + std::to_string(e.level) + (e.broken ? "x" : ""); }
            o += " | "; for (std::size_t j = 0; j < g.log.works.size(); ++j) o += (j ? " " : "") + g.log.works[j].name + std::to_string(g.log.works[j].left);
            o += " | "; for (std::size_t j = 0; j < g.log.raising.size(); ++j) { const Raising& r = g.log.raising[j]; o += (j ? " " : "") + r.name + (r.drill < 0 ? "null" : std::to_string(r.drill)); }
            std::puts(o.c_str()); std::puts(x.c_str());
        }
        if (!quiet) std::printf("END %s %d %d\n", g.over->winner ? "N" : "R", g.points(kRepublic), g.points(kNational));
    }
    if (quiet) { const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); std::printf("%d weeks, %.3f ms per week\n", weeks, ms / weeks); }
}
