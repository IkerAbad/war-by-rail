// Speed of the rules: plays whole games with a scripted player and prints the time per week.
#include "../src/sim/game.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace syl;
static void play(Game& g) {
    const Forecast P = g.forecast(); (void)g.balance(P);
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
}
int main(int argc, char** argv) {
    const int n = argc > 1 ? std::atoi(argv[1]) : 40;
    int weeks = 0; const auto t0 = std::chrono::steady_clock::now();
    for (Side s : {kRepublic, kNational}) for (int d = 0; d < 3; ++d) for (int i = 0; i < n; ++i)
        for (Game g(s, d, std::uint32_t(i * 811 + 3)); !g.over; ++weeks) { play(g); g.end_week(); }
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / weeks;
    std::printf("%d weeks, %.3f ms per week\n", weeks, ms);
    return ms < 5 ? 0 : 1;
}
