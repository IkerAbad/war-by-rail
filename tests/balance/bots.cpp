// Balance harness: scripted economic bots over the rules core.
// Build: g++ -O2 -std=c++20 -pthread -Ibuild-dev/text tests/balance/bots.cpp src/sim/*.cpp -o /tmp/balance/bots
// Run:   bots N VARIANT [VARIANT...]     (N games per side and difficulty; seeds are paired across variants)
//        bots N timing | snow            (how early it is decided / industry loss experiment)
// A VARIANT is a base name plus "+flag" modifiers, see parse(). Military orders are always ai_military.
#include "../../src/sim/game.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <atomic>
#include <vector>
using namespace syl;

struct Cfg {
    bool fight = true, build = true, upgrade = true, repair = true, rail = true, raise = true, research = true, products = true;
    bool only_farm_ammo = false;
    bool alltech = false;          // start with the whole tree, to value late content on its own
    unsigned no_building = 0;      // bitmask of Building
    int gift = -1, gifts = 2;       // building given for free in week 2, to see what it is worth
    unsigned no_branch = 0;        // bitmask of branches 0..3
    int first_branch = -1;         // research this branch first
    int design = -1;               // -1: smart mix, else default design 0..2
    unsigned no_bat = 0;           // bitmask of optional battalions never used
    int max_raising = 2;
    bool govern = true, trade = true, coal = true, engines = true, flak = true, dilemmas = true, sorties = true;  // home front
    std::array<int, kLaws> law{-1, -1, -1, -1, -1, -1};      // fixed law, -1: the bot decides
};
static const char* kB[] = {"mine", "chem", "farm", "foundry", "bakery", "ammo", "arms", "office", "training", "depot", "hospital", "arrivals", "coalyard", "railshop", "flak"};
static const char* kBr[] = {"transport", "industry", "fire", "troops"};

static Cfg parse(const std::string& v) {
    Cfg c; std::size_t a = 0;
    while (a <= v.size()) {
        std::size_t b = v.find('+', a); if (b == std::string::npos) b = v.size();
        const std::string t = v.substr(a, b - a); a = b + 1;
        if (t == "idle") c.fight = c.build = c.upgrade = c.repair = c.rail = c.raise = c.research = c.products = c.govern = c.trade = c.dilemmas = c.sorties = false;
        else if (t == "passive") c.build = c.upgrade = c.repair = c.rail = c.raise = c.research = c.products = c.govern = c.trade = c.dilemmas = c.sorties = false;
        else if (t == "sensible") {}
        else if (t == "alltech") c.alltech = true;
        else if (t == "farmammo") { c.only_farm_ammo = true; c.rail = c.raise = c.research = c.repair = c.products = false; }
        else if (t == "columns") { c.design = 2; c.max_raising = 4; }
        else if (t == "artillery") c.design = 1;
        else if (t == "linediv") c.design = 0;
        else if (t == "no-rail") c.rail = false;
        else if (t == "no-research") c.research = false;
        else if (t == "no-raise") c.raise = false;
        else if (t == "no-build") c.build = false;
        else if (t == "no-upgrade") c.upgrade = false;
        else if (t == "no-repair") c.repair = false;
        else if (t == "no-products") c.products = false;
        else if (t == "no-govern") c.govern = false;
        else if (t == "no-trade") c.trade = false;
        else if (t == "no-dilemmas") c.dilemmas = false;
        else if (t == "no-sorties") c.sorties = false;
        else if (t == "no-sappers") c.no_bat |= 1u << kSappers;
        else if (t == "no-medics") c.no_bat |= 1u << kMedics;
        else if (t == "no-tanks") c.no_bat |= 1u << kTankBn;
        else if (t == "no-at") c.no_bat |= 1u << kAntiTank;
        else if (t == "no-trucks") c.no_bat |= 1u << kTrucks;
        else {
            bool ok = false;
            if (t.size() == 5 && t.rfind("law", 0) == 0 && t[3] >= '0' && t[3] < '0' + kLaws) c.law[t[3] - '0'] = t[4] - '0', ok = true;   // "law02": hours at level 2
            for (int i = 0; i < kBuildings; ++i) if (t == std::string("gift-") + kB[i]) c.gift = i, ok = true; else if (t == std::string("no-") + kB[i]) c.no_building |= 1u << i, ok = true;
            for (int i = 0; i < 4; ++i) { if (t == std::string("no-") + kBr[i]) c.no_branch |= 1u << i, ok = true; if (t == std::string("first-") + kBr[i]) c.first_branch = i, ok = true; }
            if (!ok) { std::fprintf(stderr, "unknown %s\n", t.c_str()); std::exit(1); }
        }
    }
    return c;
}

struct Bot {
    Cfg c; std::uint32_t r;
    double rnd() { r = r * 1664525u + 1013904223u; return (r >> 8) / 16777216.0; }
    bool allowed(Building k) const { return !(c.no_building >> k & 1); }

    void research(Game& g) {
        auto& S = g.sides[g.player];
        if (!c.research || !S.researching.empty()) return;
        static const Tech order[] = {kNightShift, kSleepers, kDrill, kNewFurnaces, kRangedFire, kSerialAmmo, kSapperTech, kAssembly, kMotor, kAntiTankGun, kFieldHospitals, kTankTech, kFarDepots, kVeteranStaff, kCombinedArms, kRailCorps};
        auto ok = [&](Tech t) { return g.open(t) && !(c.no_branch >> (t / 4) & 1); };
        if (c.first_branch >= 0) for (int i = 0; i < 4; ++i) if (ok(Tech(c.first_branch * 4 + i))) { S.researching = {Tech(c.first_branch * 4 + i)}; return; }
        for (Tech t : order) if (ok(t)) { S.researching = {t}; return; }
    }

    bool try_build(Game& g, const std::vector<int>& rear, Building k) {
        if (!allowed(k)) return false;
        std::vector<int> can, up;
        for (int z : rear) if (g.can_build(k, z)) can.push_back(z);
        if (c.upgrade) for (const Site& s : g.log.sites) if (s.kind == k && g.works_here(s) && s.level < 3 && !g.in_works(Job::kUpgrade, s.id)) up.push_back(s.id);
        if (!up.empty() && (rnd() < .6 || can.empty() || !c.build)) return g.upgrade(up[0]);
        if (!c.build || can.empty()) return false;
        for (int z : can) for (const Neighbour& n : map().next[z]) if (g.log.rail[n.edge]) return g.build(k, z);
        return g.build(k, can[0]);
    }

    // a plain, careful government: keep support up, spend the rest where it hurts
    void home(Game& g, const Balance& B, const Forecast& P) {
        Home& h = g.home;
        for (int l = 0; l < kLaws; ++l) if (c.law[l] >= 0) g.set_law(Law(l), c.law[l]);
        if (c.dilemmas && h.dilemma >= 0) {
            const auto& ch = kDilemmas[h.dilemma].choice; int best = -1; double bv = -1e9;
            for (int i = 0; i < int(ch.size()); ++i) { const Effects& e = ch[i].effect; if (!g.can_choose(i)) continue;
                const double v = e.funds + e.support * (h.support < 50 ? 1.5 : .8) + e.steel * .9 + e.food * .4 + e.ammo * .7 + e.coal * .4 + e.recruits * .4 + e.rifles + e.engines * 7 + e.morale * .8 - e.wounded * .2; if (v > bv) bv = v, best = i; }
            g.choose(best);
        }
        if (c.govern) {
            auto free = [&](int l) { return c.law[l] < 0; };
            const double t = g.support_target();
            if (free(kPress)) { if (t < 55 && h.funds > 12) g.set_law(kPress, std::min(2, h.law[kPress] + 1)); else if (t > 74) g.set_law(kPress, std::max(0, h.law[kPress] - 1)); }
            if (free(kLabour)) { if (g.labour() < .92 && t > 50) g.set_law(kLabour, std::min(2, h.law[kLabour] + 1)); }
            if (free(kHours)) { if (t > 60 && h.law[kHours] == 0) g.set_law(kHours, 1); else if (t < 42) g.set_law(kHours, 0); }
            if (free(kRations)) { if (h.fed < .8) g.set_law(kRations, 0); else if (h.fed > .97) g.set_law(kRations, 1); }
        }
        if (c.govern) g.set_truck_share(P.t.no_truck > 3 && P.t.trucks_wanted < g.log.trucks * .28 ? 2 : P.t.trucks_wanted > g.log.trucks * .55 ? 0 : 1);
        if (!c.trade) return;
        for (Good x : {kIron, kChem, kGrain}) g.set_export(x, B[x].have > 25 ? 1 : 0);
        for (int guard = 0; guard < 3; ++guard) {
            if (c.repair) for (std::size_t e = 0; e < g.log.harm.size(); ++e) if (g.log.harm[e] > .3) g.mend(int(e));
            int coming[10]{}; for (const Purchase& p : h.orders) coming[p.item]++;
            int want = -1;
            if (P.t.no_engine > 6 && !coming[8]) want = 8;
            else if ((P.t.no_truck > 4 || P.t.trucks_wanted > g.log.trucks * (1 - g.road_share())) && !coming[9]) want = 9;
            else if (B[kCoal].have < 8 && B[kCoal].in < B[kCoal].out && !coming[6]) want = 6;
            else if (B[kFood].have < 25 && B[kFood].in < B[kFood].out && coming[5] < 2) want = 5;
            else if (B[kAmmo].have < 25 && coming[4] < 2) want = 4;
            else if (B[kGuns].have < 3 && coming[2] < 1) want = 2;
            else if (B[kMg].have < 4 && coming[1] < 1) want = 1;
            else if (B[kSteel].have < 6 && coming[7] < 1) want = 7;
            else if (B[kRifles].have < 10 && coming[0] < 1) want = 0;
            else if (h.funds > 45) want = B[kSteel].have < 25 ? 7 : B[kAmmo].have < 60 ? 4 : B[kGuns].have < 8 ? 2 : 0;
            if (want < 0 || !g.buy(want, h.funds > g.price(want, true) + 15)) break;
        }
    }
    void economy(Game& g) {
        research(g);
        if (c.repair) for (std::size_t i = 0; i < g.log.sites.size(); ++i) if ((g.log.sites[i].broken || g.log.sites[i].harm > 0) && g.owns(g.log.sites[i].zone, g.player) && allowed(g.log.sites[i].kind)) g.repair(g.log.sites[i].id);
        if (!c.build && !c.upgrade && !c.raise && !c.rail && !c.products && !c.govern && !c.trade && !c.dilemmas) return;
        const Forecast P = g.forecast(); const Balance B = g.balance(P);
        home(g, B, P);
        std::vector<int> rear; for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && !g.front(z)) rear.push_back(z);
        const bool hosp = g.mine(kFieldHospitals);
        std::vector<double> stuck = P.t.stuck;
        for (int guard = 0; int(g.log.works.size()) < g.crews() + 1 && guard < 4; ++guard) {
            if (c.only_farm_ammo) { try_build(g, rear, rnd() < .5 ? kFarm : kAmmoPlant); continue; }
            if (c.rail && !stuck.empty()) {
                const int e = int(std::max_element(stuck.begin(), stuck.end()) - stuck.begin());
                if (stuck[e] > 4) { stuck[e] = 0; if (g.lay_rail(map().edges[e].a, map().edges[e].b)) continue; }
            }
            int far = 0, full = 0, zfar = -1;
            for (const Unit& u : g.units) if (u.side == g.player) { auto it = P.t.depot_of.find(u.id); if (it == P.t.depot_of.end() || it->second > 0) continue; if (it->second == kDepotFull) full++; else far++; if (zfar < 0) zfar = u.zone; }
            if (far + full > 1 && allowed(kDepot) && guard == 0) {
                if (c.build && g.build(kDepot, zfar)) continue;
                bool did = false;
                if (c.upgrade) for (const Site& s : g.log.sites) if (s.kind == kDepot && g.works_here(s) && g.upgrade(s.id)) { did = true; break; }
                if (did) continue;
            }
            if (hosp && allowed(kHospital) && g.log.wounded > 4 && std::none_of(g.log.sites.begin(), g.log.sites.end(), [](const Site& s) { return s.kind == kHospital; })) if (try_build(g, rear, kHospital)) continue;
            auto ratio = [&](Good x) { return (B[x].in + B[x].have * .12) / std::max(1., B[x].out); };
            if (ratio(kGrain) < 1 && try_build(g, rear, kFarm)) continue;
            if (ratio(kCoal) < 1.1 && try_build(g, rear, kCoalYard)) continue;
            if (P.t.no_engine > 8 && std::none_of(g.log.sites.begin(), g.log.sites.end(), [](const Site& s) { return s.kind == kRailShop; }) && try_build(g, rear, kRailShop)) continue;
            if (ratio(kIron) < 1 && try_build(g, rear, kMine)) continue;
            if (ratio(kChem) < 1 && try_build(g, rear, kChemPlant)) continue;
            double worst = 1e9; Building need = kNoBuilding;
            for (auto [x, k, m] : {std::tuple{kFood, kBakery, 1.1}, std::tuple{kAmmo, kAmmoPlant, 1.3}, std::tuple{kSteel, kFoundry, 1.2}}) if (allowed(k) && ratio(x) / m < 1 && ratio(x) / m < worst) worst = ratio(x) / m, need = k;
            if (need != kNoBuilding && try_build(g, rear, need)) continue;
            if (g.week > 3 && rnd() < .35 && std::count_if(g.log.sites.begin(), g.log.sites.end(), [](const Site& s) { return s.kind == kFlak; }) < 2 && allowed(kFlak)) {
                int z = -1, n = 0; for (int y : rear) { int k = 0; for (const Site& s : g.log.sites) k += s.zone == y; if (k > n && g.can_build(kFlak, y)) n = k, z = y; }
                if (z >= 0 && g.build(kFlak, z)) continue;
            }
            static const Building any[] = {kTraining, kArmsPlant, kFoundry, kAmmoPlant, kOffice};
            try_build(g, rear, any[int(rnd() * 5)]);
        }
        if (c.products && !g.log.raising.empty()) {
            const Raising& p = g.log.raising.front();
            double want[kGoods]{}; for (const GoodAmount& a : p.need) want[a.good] = a.qty - total(p.got[a.good]) - B[a.good].have;
            const Good cand[] = {kGuns, kMg, kRifles, kTanks}; const double rate[kGoods] = {0, 0, 0, 0, 0, 0, 0, 8, 3, 2, 2};
            std::vector<std::pair<double, Good>> f; for (Good x : cand) if (x != kTanks || g.mine(kTankTech)) f.push_back({want[x] / rate[x], x});
            std::stable_sort(f.begin(), f.end(), [](auto& a, auto& b) { return a.first > b.first; });
            int i = 0; for (const Site& s : g.log.sites) if (s.kind == kArmsPlant && g.works_here(s)) { const auto& pick = f[i++ % 3]; g.set_product(s.id, pick.first > 0 ? pick.second : f[0].second); }
        }
        if (c.raise) for (const Site& s : g.log.sites) if (s.kind == kTraining && g.works_here(s)) {
            if (int(g.log.raising.size()) < std::min(c.max_raising, 1 + (g.week > 10) + (c.max_raising > 2 ? 2 : 0))) g.raise(design(g), s.zone);
            break;
        }
    }

    Template design(const Game& g) {
        if (c.design >= 0) return g.sides[g.player].designs[c.design];
        auto has = [&](Battalion b) { const Tech t = kBattalionInfo[b].tech; return !(c.no_bat >> b & 1) && g.mine(t); };
        Template t = g.sides[g.player].designs[0];
        int i = 1;
        if (has(kSappers)) t.support[i++] = kSappers;
        if (has(kMedics)) t.support[i++] = kMedics;
        if (has(kAntiTank) && i < 3) t.support[i++] = kAntiTank;
        if (has(kTrucks) && i < 3) t.support[i++] = kTrucks;
        if (has(kTankBn) && g.sides[g.player].raised % 2) t.regiments[1] = {kInfantry, kTankBn, kTankBn, kEmpty};
        return t;
    }

    void turn(Game& g) { economy(g); if (c.fight) g.ai_military(g.player); }
};

template <class F> static void parallel(int n, F f) {
    std::atomic<int> next{0}; std::vector<std::thread> t;
    for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency()); ++k) t.emplace_back([&] { for (int i; (i = next++) < n;) f(i); });
    for (auto& x : t) x.join();
}
static std::uint32_t seed_of(int i) { return std::uint32_t(i * 811 + 3); }

struct Res { bool win = false; int weeks = 0, rep = 0, raised = 0; std::vector<int> pts; bool madrid = false, collapse = false; };
// hook(g) runs before each player turn
template <class H> static Res play(Side s, int d, int i, const Cfg& cfg, H hook) {
    Game g(s, d, seed_of(i)); Bot b{cfg, seed_of(i) * 7u + 11u}; Res R; const int n0 = g.sides[s].raised;
    if (cfg.alltech) for (int t = 0; t < kPlayerTechs; ++t) g.sides[s].tech[t] = true;
    while (!g.over) {
        if (cfg.gift >= 0 && g.week == 2) for (int n = 0, z = 0; z < kZones * 2 && n < cfg.gifts; ++z) if (const int y = z % kZones; g.owns(y, s) && (z >= kZones || !g.front(y)) && (g.why_not(Building(cfg.gift), y).empty() || cfg.gift == kHospital)) {
            Site x; x.id = ++g.log.last_id; x.kind = Building(cfg.gift); x.zone = y; if (x.kind == kArmsPlant) x.product = kRifles, x.automatic = true; g.log.sites.push_back(x); g.log.out.resize(g.log.sites.size()); ++n; }
        hook(g); R.pts.push_back(g.points(kRepublic));
        b.turn(g);
        if (!g.over) g.end_week();
    }
    R.win = g.over->winner == s; R.weeks = std::min(g.week, kWeeks); R.rep = g.points(kRepublic);
    R.raised = g.sides[s].raised - n0 - int(g.log.raising.size());
    R.madrid = g.over->winner == kNational && g.owns(kMadrid, kNational); R.collapse = g.points(s) < 12;
    return R;
}
static double half(double p, int n) { return 196 * std::sqrt(p * (1 - p) / n); }
static const char* kS[] = {"R", "N"};

static void table(int N, const std::string& v) {
    const Cfg c = parse(v);
    std::printf("%-22s", v.c_str()); 
    for (int s = 0; s < 2; ++s) for (int d = 0; d < 3; ++d) {
        std::vector<Res> R(N);
        parallel(N, [&](int i) { R[i] = play(Side(s), d, i, c, [](Game&) {}); });
        double w = 0, pts = 0, raised = 0, wk = 0; for (auto& r : R) w += r.win, pts += r.rep, raised += r.raised, wk += r.weeks;
        const double p = w / N;
        std::printf(" | %s%d %5.1f±%3.1f rep%5.1f nd%4.1f w%4.1f", kS[s], d, 100 * p, half(p, N), pts / N, raised / N, wk / N);
    }
    std::printf("\n"); std::fflush(stdout);
}

static void timing(int N) {
    for (int s = 0; s < 2; ++s) for (int d = 0; d < 3; ++d) {
        std::vector<Res> R(N); const Cfg c;
        parallel(N, [&](int i) { R[i] = play(Side(s), d, i, c, [](Game&) {}); });
        int wins = 0, madrid = 0, collapse = 0; for (auto& r : R) wins += r.win, madrid += r.madrid, collapse += r.collapse;
        std::printf("%s%d win %.1f%% madrid-falls %.1f%% collapse %.1f%% | AUC(points at week w) ", kS[s], d, 100. * wins / N, 100. * madrid / N, 100. * collapse / N);
        for (int w : {3, 6, 9, 12, 15, 18, 21, 24}) {
            double num = 0, den = 0;
            for (auto& a : R) if (a.win) for (auto& b : R) if (!b.win) {
                auto at = [&](const Res& r) { const int p = r.pts[std::min<int>(w - 1, int(r.pts.size()) - 1)]; return s ? -p : p; };
                const double x = at(a), y = at(b); num += x > y ? 1 : x == y ? .5 : 0; den++;
            }
            std::printf("w%d=%.2f ", w, den ? num / den : 0);
        }
        // hopeless: P(win | week, points within 3) < 5% from there to the end, estimated on the same sample
        auto pwin = [&](int w, int p) { int n = 0, k = 0; for (auto& r : R) if (int(r.pts.size()) > w && std::abs(r.pts[w] - p) <= 3) n++, k += r.win; return n >= 20 ? double(k) / n : -1.; };
        double tbl[27][101]; for (int w = 0; w < 26; ++w) for (int p = 0; p <= 100; ++p) tbl[w][p] = pwin(w, p);
        int losses = 0, h4 = 0, h8 = 0; double sum = 0, lost8_safe = 0;
        for (auto& r : R) if (!r.win) {
            losses++; int from = int(r.pts.size());
            for (int w = int(r.pts.size()) - 1; w >= 0; --w) { const double q = tbl[w][r.pts[w]]; if (q >= 0 && q < .05) from = w; else break; }
            const int h = int(r.pts.size()) - from; sum += h; h4 += h >= 4; h8 += h >= 8;
        }
        std::printf("| losses %d: hopeless weeks mean %.1f, >=4 %.0f%%, >=8 %.0f%%", losses, losses ? sum / losses : 0, losses ? 100. * h4 / losses : 0, losses ? 100. * h8 / losses : 0);
        // simple threshold: Republic ahead of the 36 line
        std::printf(" | acc(rep>=36) ");
        for (int w : {6, 12, 18}) { int ok = 0; for (auto& r : R) { const int p = r.pts[std::min<int>(w - 1, int(r.pts.size()) - 1)]; const bool pred = s ? p < 36 : p >= 36; ok += pred == r.win; } std::printf("w%d=%.0f%% ", w, 100. * ok / N); }
        std::printf("(base %.0f%%)\n", 100. * std::max(wins, N - wins) / N); std::fflush(stdout);
    }
}

static int industry(const Game& g, int z) { int n = 0; for (const Site& s : g.log.sites) if (s.zone == z && s.kind != kArrivals) n += s.level; return n; }
static void take_away(Game& g, int z) {
    const Side e = other(g.player);
    for (Unit& u : g.units) if (u.zone == z) for (const Neighbour& n : map().next[z]) if (g.owns(n.zone, g.player) && g.stacked(n.zone) < kStack) { u.zone = n.zone; break; }
    std::erase_if(g.units, [&](const Unit& u) { return u.zone == z; });
    g.zones[z] = {e, 0};
    for (Site& s : g.log.sites) if (s.zone == z) s.broken = true;
    for (Lots& l : g.log.stock[z]) l.clear();
}
// what actually limits the sensible bot
static void diag(int N) {
    static const char* g_[] = {"iron","chem","grain","steel","ammo","food","recr","rifl","mg","guns","tank","coal"};
    for (int s = 0; s < 2; ++s) {
        double uw = 0, dry = 0, hungry = 0, nodep = 0, fullp = 0, outw = 0, fr = 0, ind0 = 0, ind1 = 0, gw = 0, rail = 0, ammo = 0, food = 0, men = 0, waitr = 0;
        double trk = 0, trw = 0, notr = 0, road = 0, work = 0, wmax = 0, noeng = 0, sup = 0, fund = 0, lab = 0, fed = 0, eng = 0; double miss[kGoods]{}, lack[kGoods]{}, have[kGoods]{}, idle_full = 0, idle_missing[kGoods]{}, plant = 0;
        for (int i = 0; i < N; ++i) {
            Game g(Side(s), 1, seed_of(i)); Bot b{Cfg{}, seed_of(i) * 7u + 11u};
            auto levels = [&] { int n = 0; for (auto& x : g.log.sites) if (x.kind != kArrivals && g.works_here(x)) n += x.level; return n; };
            ind0 += levels();
            while (!g.over) {
                b.turn(g); if (g.over) break; g.end_week(); if (g.over) break;
                gw++; work += g.last.work; wmax += g.last.work_max; noeng += g.last.no_engine; sup += g.home.support; fund += g.home.funds; lab += g.labour(); fed += g.home.fed; trk += g.log.trucks; trw += g.last.trucks_wanted; notr += g.last.no_truck; road += g.last.road; eng += g.log.engines;
                for (const Unit& u : g.units) if (u.side == s) { uw++; dry += u.ammo < 15; hungry += u.food < 15; nodep += u.depot <= 0; fullp += u.depot == kDepotFull; fr += g.front(u.zone); ammo += u.ammo; food += u.food; men += u.men; }
                for (int k = 0; k < kGoods; ++k) { miss[k] += g.last.missing[k].qty; }
                for (std::size_t j = 0; j < g.log.out.size(); ++j) { const Output& o = g.log.out[j]; const Site& x = g.log.sites[j]; if (!o.active || x.kind == kArrivals || o.max <= 0) continue; plant += 1; if (o.full) idle_full += 1; else if (o.missing != kNoGood) idle_missing[o.missing] += 1; }
                for (int z = 0; z < kZones; ++z) if (g.owns(z, Side(s))) for (int k = 0; k < kGoods; ++k) have[k] += g.stock(z, Good(k));
                waitr += std::count_if(g.log.raising.begin(), g.log.raising.end(), [](const Raising& r) { return r.drill < 0; });
            }
            ind1 += levels();
        }
        std::printf("%s d1: unit-weeks ammo<15 %.1f%% food<15 %.1f%% no depot %.1f%% (full %.1f%%) front %.0f%% avg ammo %.0f food %.0f men %.0f | levels %.1f -> %.1f | plants full-stock %.0f%%, short of:", kS[s], 100 * dry / uw, 100 * hungry / uw, 100 * nodep / uw, 100 * fullp / uw, 100 * fr / uw, ammo / uw, food / uw, men / uw, ind0 / N, ind1 / N, 100 * idle_full / plant);
        for (int k = 0; k < kGoods; ++k) if (idle_missing[k] / plant > .005) std::printf(" %s %.0f%%", g_[k], 100 * idle_missing[k] / plant);
        std::printf("\n   home: work %.0f of %.0f, no engine %.1f, engines %.1f, support %.0f, funds %.0f, labour %.2f, fed %.2f", work / gw, wmax / gw, noeng / gw, eng / gw, sup / gw, fund / gw, lab / gw, fed / gw);
        std::printf("\n   trucks %.0f, wanted for divisions %.0f, road work %.1f, no truck %.1f", trk / gw, trw / gw, road / gw, notr / gw);
        std::printf("\n   avg stock:"); for (int k = 0; k < kGoods; ++k) std::printf(" %s %.0f", g_[k], have[k] / gw);
        std::printf("\n   unmet demand/week:"); for (int k = 0; k < kGoods; ++k) if (miss[k] / gw > .05) std::printf(" %s %.1f", g_[k], miss[k] / gw);
        std::printf(" | raisings waiting for goods %.1f\n", waitr / gw);
    }
}

static void snow(int N) {
    // week W: hand the richest industrial zone (not Madrid) to the enemy; control: a zone of similar value without industry
    for (int W : {6, 12}) for (int s = 0; s < 2; ++s) for (int d = 0; d < 3; ++d) {
        const Cfg c; std::vector<Res> A(N), B(N), C(N); std::vector<int> vi(N), vc(N), had(N), ind(N);
        parallel(N, [&](int i) {
            A[i] = play(Side(s), d, i, c, [](Game&) {});
            int target = -1;
            B[i] = play(Side(s), d, i, c, [&](Game& g) {
                if (g.week != W) return;
                int best = 0; for (int z = 0; z < kZones; ++z) if (z != kMadrid && g.owns(z, g.player) && industry(g, z) > best) best = industry(g, z), target = z;
                if (target >= 0) { had[i] = 1; vi[i] = map().zones[target].value; ind[i] = best; take_away(g, target); }
            });
            C[i] = play(Side(s), d, i, c, [&](Game& g) {
                if (g.week != W || target < 0) return;
                int pick = -1, bd = 999; for (int z = 0; z < kZones; ++z) if (z != kMadrid && z != target && g.owns(z, g.player) && !industry(g, z)) { const int dv = std::abs(map().zones[z].value - vi[i]) * 10 - g.front(z); if (dv < bd) bd = dv, pick = z; }
                if (pick >= 0) { vc[i] = map().zones[pick].value; take_away(g, pick); }
            });
        });
        double a = 0, b = 0, cc = 0, n = 0, v1 = 0, v2 = 0, l = 0, na = 0, nb = 0, nc = 0;
        for (int i = 0; i < N; ++i) if (had[i]) n++, a += A[i].win, b += B[i].win, cc += C[i].win, v1 += vi[i], v2 += vc[i], l += ind[i], na += A[i].raised, nb += B[i].raised, nc += C[i].raised;
        std::printf("W%d %s%d n=%.0f win base %.1f | lose industry zone %.1f | lose empty zone %.1f (±%.1f) | levels lost %.1f value %.1f/%.1f | new divs %.1f/%.1f/%.1f\n", W, kS[s], d, n, 100 * a / n, 100 * b / n, 100 * cc / n, half(.5, int(n)), l / n, v1 / n, v2 / n, na / n, nb / n, nc / n);
        std::fflush(stdout);
    }
}

// one game week by week
static void trace(int seed) {
    for (int s = 0; s < 2; ++s) {
        Game g(Side(s), 1, seed_of(seed)); Bot b{Cfg{}, seed_of(seed) * 7u + 11u};
        while (!g.over) {
            const Forecast f = g.forecast(); const Balance B = g.balance(f);
            int lv = 0, br = 0, un = 0; for (auto& x : g.log.sites) if (x.kind != kArrivals) (x.broken ? br : lv) += g.owns(x.zone, g.player) ? x.level : 0; for (auto& u : g.units) un += u.side == s;
            std::printf("%s w%2d pts %2d units %2d lv %2d broken %d sup %2.0f->%2.0f funds %2.0f lab %.2f fed %.2f eng %.1f | steel %2.0f (%+.0f) coal %2.0f (%+.0f) food %2.0f (%+.0f) ammo %2.0f (%+.0f) |", s ? "N" : "R", g.week, g.points(Side(s)), un, lv, br, g.home.support, g.support_target(), g.home.funds, g.labour(), g.home.fed, g.log.engines, B[kSteel].have, B[kSteel].in - B[kSteel].out, B[kCoal].have, B[kCoal].in - B[kCoal].out, B[kFood].have, B[kFood].in - B[kFood].out, B[kAmmo].have, B[kAmmo].in - B[kAmmo].out);
            b.turn(g); for (auto& w : g.log.works) std::printf(" %s%s", w.name.c_str(), w.started ? "" : "?"); std::printf("\n");
            if (!g.over) {
                const int last = g.incidents.empty() ? 0 : g.incidents.back().id; g.end_week();
                for (auto& x : g.incidents) if (x.id > last && (x.kind == Kind::kRaidSite || x.kind == Kind::kRaidLine || x.kind == Kind::kRiot)) std::printf("      %s in %s\n", x.kind == Kind::kRiot ? "riot" : "bombing", std::string(map().zones[x.zone].name).c_str());
            }
        }
        std::printf("%s\n", g.over->text.c_str());
    }
}

int main(int argc, char** argv) {
    if (argc < 3) return 1;
    const int N = std::atoi(argv[1]);
    for (int a = 2; a < argc; ++a) {
        if (!std::strcmp(argv[a], "timing")) timing(N);
        else if (!std::strcmp(argv[a], "snow")) snow(N);
        else if (!std::strcmp(argv[a], "diag")) diag(N);
        else if (!std::strcmp(argv[a], "trace")) trace(N);
        else table(N, argv[a]);
    }
}
