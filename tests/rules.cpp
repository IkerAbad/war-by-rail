// Player-visible rules of the core, one small focused case each.
#include "../src/sim/hexmap.hpp"
#include <fstream>
#include <iterator>
#include <random>
#include <span>
#include "../src/sim/game.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
using namespace syl;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

static int Z(const char* k) { return map().zone(k); }
static void disarm_enemy(Game& g) {
    const Side e = other(g.player);
    std::erase_if(g.units, [&](const Unit& u) { return u.side == e; });
    SideState& S = g.sides[e]; S.forming.clear(); S.stock = {}; S.recruits = 0; g.enemy_cap = 0;
}
static void remove_player_units(Game& g) { std::erase_if(g.units, [&](const Unit& u) { return u.side == g.player; }); }
static int push_site(Game& g, Building k, int z, int level = 1) {
    Site s; s.id = ++g.log.last_id; s.kind = k; s.zone = z; s.level = level; g.log.sites.push_back(s); return s.id;
}
static void set_stock(Game& g, int z, Good gd, double q) { g.log.stock[z][gd].clear(); if (q > 0) g.log.stock[z][gd].push_back({0, q}); }
static std::array<double, kGoods> everything(const Game& g) {       // stock plus what raisings already hold
    std::array<double, kGoods> s{};
    for (int z = 0; z < kZones; ++z) for (int k = 0; k < kGoods; ++k) s[k] += g.stock(z, Good(k));
    for (const Raising& r : g.log.raising) for (int k = 0; k < kGoods; ++k) s[k] += total(r.got[k]);
    return s;
}
static bool same_transport(const Transport& a, const Transport& b) {
    if (a.depot_of != b.depot_of || a.used != b.used || a.stuck != b.stuck || a.sent.size() != b.sent.size()) return false;
    for (std::size_t i = 0; i < a.sent.size(); ++i) {
        const Shipment& x = a.sent[i]; const Shipment& y = b.sent[i];
        if (x.good != y.good || x.qty != y.qty || x.path != y.path || x.why != y.why) return false;
    }
    for (int k = 0; k < kGoods; ++k) if (a.missing[k].qty != b.missing[k].qty || a.missing[k].blocked != b.missing[k].blocked) return false;
    return true;
}
static void orders(Game& g) {                                      // a deterministic player
    for (const Site& s : g.log.sites) if (s.broken && g.owns(s.zone, g.player)) g.repair(s.id);
    for (const Site& s : g.log.sites) if (s.kind == kTraining && g.works_here(s)) { if (g.log.raising.size() < 2) g.raise(g.sides[g.player].designs[g.week % 3], s.zone); break; }
    for (int z = 0; z < kZones && g.log.works.size() < 3; ++z) if (g.can_build(kFarm, z)) { g.build(kFarm, z); break; }
    for (const Site& s : g.log.sites) if (s.level < 3 && g.works_here(s) && g.log.works.size() < 4) { g.upgrade(s.id); break; }
    g.ai_military(g.player);
}

static void transport_conserves_goods() {
    Game g(kRepublic, 1, 11); disarm_enemy(g); remove_player_units(g);
    std::erase_if(g.log.sites, [](const Site& s) { return s.kind != kDepot; });   // nothing produces or consumes
    push_site(g, kTraining, Z("val"), 3);
    for (int i = 0; i < 3; ++i) CHECK(g.raise(g.sides[kRepublic].designs[0], Z("val")));
    g.home.seen = ~0u;                                             // no dilemmas: they give and take goods
    std::array<double, kGoods> banked{}; int shipments = 0;
    const auto before = everything(g);
    for (int w = 0; w < 5; ++w) {
        disarm_enemy(g);
        g.end_week();
        shipments += int(g.last.sent.size());
        for (const Unit& u : g.units) if (u.side == g.player && u.from) for (int k = 0; k < kGoods; ++k) banked[k] += total((*u.from)[k]);
        remove_player_units(g);
        const auto now = everything(g);
        // cities eat food and trains burn coal; everything else is only moved
        for (int k = 0; k < kGoods; ++k)
            if (k == kFood || k == kCoal) CHECK(now[k] + banked[k] <= before[k] + 1e-4);
            else CHECK(std::abs(now[k] + banked[k] - before[k]) < 1e-4);
    }
    CHECK(shipments > 0);
}

static void edges_respect_capacity() {
    bool saturated = false;
    for (std::uint32_t seed = 1; seed <= 3; ++seed) {
        Game g(kRepublic, 1, seed);
        push_site(g, kTraining, Z("alc"), 3); push_site(g, kTraining, Z("val"), 3);
        for (int k = kSteel; k < kGoods; ++k) set_stock(g, Z("mad"), Good(k), 500);
        for (int i = 0; i < 4; ++i) { g.raise(g.sides[kRepublic].designs[1], Z("alc")); g.raise(g.sides[kRepublic].designs[0], Z("val")); }
        const Forecast f = g.forecast();
        std::vector<double> flow(map().edges.size(), 0);
        for (const Shipment& s : f.t.sent) for (std::size_t i = 1; i < s.path.size(); ++i) {
            const int e = map().edge(s.path[i - 1], s.path[i]); CHECK(e >= 0); if (e >= 0) flow[e] += s.qty;
        }
        for (std::size_t e = 0; e < flow.size(); ++e) {
            CHECK(f.t.used[e] <= f.capacity[e] + 1e-6); CHECK(std::abs(flow[e] - f.t.used[e]) < 1e-6);
            if (f.t.used[e] > f.capacity[e] - .06) saturated = true;
        }
    }
    CHECK(saturated);                                              // otherwise the case proves nothing
}

static void provenance_of_finished_divisions() {
    int finished = 0;
    for (std::uint32_t seed = 1; seed <= 4; ++seed) {
        Game g(seed % 2 ? kRepublic : kNational, 0, seed);
        for (int w = 0; w < 20 && !g.over; ++w) {
            disarm_enemy(g); orders(g); g.end_week();
            for (const Unit& u : g.units) {
                if (!u.from || u.history.empty() || u.history.back().week != g.week - 1 || u.history.back().text != "Formed and ready") continue;
                ++finished;
                const auto need = needs(u.mix);
                for (const GoodAmount& a : need) CHECK(std::abs(total((*u.from)[a.good]) - a.qty) <= .1 + 1e-9);   // the core tolerates .1
                for (int k = 0; k < kGoods; ++k) for (const Lot& l : (*u.from)[k]) {
                    CHECK(l.qty > 0);
                    CHECK(!g.origin_name(l.from).empty()); CHECK(g.origin_name(l.from) != "Unknown");
                    CHECK(std::any_of(need.begin(), need.end(), [&](const GoodAmount& a) { return a.good == k; }));
                }
            }
        }
    }
    CHECK(finished > 3);
}

static void depots_limit_and_range() {
    for (int level = 1; level <= 3; ++level) for (bool far : {false, true}) {
        Game g(kRepublic, 1, 5); remove_player_units(g);
        g.sides[kRepublic].tech[kFarDepots] = far;
        std::erase_if(g.log.sites, [](const Site& s) { return s.kind == kDepot; });
        const int depot = push_site(g, kDepot, Z("mad"), level);
        std::array<int, kZones> d; d.fill(-1); d[Z("mad")] = 0;
        std::vector<int> q{Z("mad")};
        for (std::size_t i = 0; i < q.size(); ++i) for (const Neighbour& n : map().next[q[i]]) if (d[n.zone] < 0 && g.owns(n.zone, kRepublic)) { d[n.zone] = d[q[i]] + 1; q.push_back(n.zone); }
        const int range = far ? 3 : 2; int within = 0, beyond = 0;
        for (int z = 0; z < kZones; ++z) if (g.owns(z, kRepublic)) for (int i = 0; i < kStack; ++i) {
            Unit u; u.id = ++g.last_unit; u.side = kRepublic; u.mix.add(kInfantry, 4); u.zone = z; g.units.push_back(u);
            (d[z] >= 0 && d[z] <= range ? within : beyond)++;
        }
        const Forecast f = g.forecast(); int served = 0;
        for (const Unit& u : g.units) if (u.side == kRepublic) {
            const int got = f.t.depot_of.at(u.id);
            if (got == depot) { ++served; CHECK(d[u.zone] >= 0 && d[u.zone] <= range); }
            else CHECK(got == (d[u.zone] >= 0 && d[u.zone] <= range ? int(kDepotFull) : int(kDepotFar)));
        }
        CHECK(served == std::min(5 * level, within)); CHECK(beyond > 0);
    }
}

static void cancel_work_returns_what_it_took() {
    for (double have : {10.0, 6.0, 5.96}) {                        // 5.96: a fractional stock just under the price
        Game g(kRepublic, 1, 7); disarm_enemy(g);
        for (int z = 0; z < kZones; ++z) set_stock(g, z, kSteel, 0);
        std::erase_if(g.log.sites, [](const Site& s) { return s.kind == kFoundry || s.kind == kAmmoPlant || s.kind == kArmsPlant || s.kind == kArrivals; });
        const int z = Z("mad");
        set_stock(g, z, kSteel, have);
        const Work* w = g.build(kFoundry, z); CHECK(w); if (!w) return;
        const int id = w->id; CHECK(w->steel == 6);
        g.end_week();
        CHECK(!g.log.works.empty() && g.log.works[0].started);
        const double after_start = g.stock(z, kSteel), took = have - after_start;
        g.cancel_work(id);
        const double back = g.stock(z, kSteel) - after_start;
        if (std::abs(back - took) >= 1e-9) std::printf("  (stock %.2f: took %.4f, returned %.4f)\n", have, took, back);
        CHECK(std::abs(back - took) < 1e-9);
        CHECK(g.log.works.empty());
        const std::string s = save(g); g.cancel_work(id); CHECK(save(g) == s);          // double cancel
    }
}

static void cancel_raising_returns_what_it_took() {
    Game g(kRepublic, 1, 9); disarm_enemy(g);
    CHECK(g.raise(g.sides[kRepublic].designs[0], Z("mad")));
    const int id = g.log.raising.back().id;
    g.end_week();
    const Raising* r = nullptr; for (const Raising& x : g.log.raising) if (x.id == id) r = &x;
    CHECK(r); if (!r) return;
    const Provenance got = r->got; const auto before = g.log.stock[Z("mad")];
    double held = 0; for (const Lots& l : got) held += total(l);
    CHECK(held > 0);
    g.cancel_raising(id);
    for (int k = 0; k < kGoods; ++k) {
        CHECK(std::abs(g.stock(Z("mad"), Good(k)) - total(before[k]) - total(got[k])) < 1e-6);
        for (const Lot& l : got[k]) {                              // the same origins come back
            double a = 0, b = 0;
            for (const Lot& x : before[k]) if (x.from == l.from) a += x.qty;
            for (const Lot& x : g.log.stock[Z("mad")][k]) if (x.from == (k >= kRecruits ? l.from : 0)) b += x.qty;
            if (k >= kRecruits) CHECK(std::abs(b - a - l.qty) < 1e-6);
        }
    }
    const std::string s = save(g); g.cancel_raising(id); CHECK(save(g) == s);
}

static void raising_needs_own_ground() {
    Game g(kRepublic, 1, 9);
    const std::string s = save(g);
    CHECK(!g.owns(Z("tol"), kRepublic));
    CHECK(!g.raise(g.sides[kRepublic].designs[0], Z("tol")));      // enemy town
    CHECK(save(g) == s);
    CHECK(g.owns(Z("val"), kRepublic));
    CHECK(!g.raise(g.sides[kRepublic].designs[0], Z("val")));      // no training centre there
    CHECK(save(g) == s);
}

static void a_zone_holds_four() {
    Game g(kRepublic, 1, 3); const int mad = Z("mad");
    remove_player_units(g);
    for (int i = 0; i < kStack; ++i) { Unit u; u.id = ++g.last_unit; u.mix.add(kInfantry); u.zone = mad; g.units.push_back(u); }
    Unit u; u.id = ++g.last_unit; u.mix.add(kInfantry); u.zone = map().next[mad][0].zone;
    for (const Neighbour& n : map().next[mad]) if (g.owns(n.zone, kRepublic)) u.zone = n.zone;
    g.units.push_back(u);
    const int i = g.unit_index(u.id);
    CHECK(!g.move(i, mad)); CHECK(g.stacked(mad) == kStack);
    for (int seed = 1; seed <= 3; ++seed) {
        Game h(kRepublic, 2, std::uint32_t(seed));
        while (!h.over) { orders(h); h.end_week(); for (int z = 0; z < kZones; ++z) CHECK(h.stacked(z) <= kStack); }
    }
}

static void madrid_has_three_lines() {
    Game g(kNational, 1, 4); const int mad = Z("mad");
    std::erase_if(g.units, [&](const Unit& u) { return u.zone == mad; });
    int from = -1; for (const Neighbour& n : map().next[mad]) if (g.owns(n.zone, kNational)) from = n.zone;
    if (from < 0) { from = map().next[mad][0].zone; g.zones[from].owner = kNational; std::erase_if(g.units, [&](const Unit& u) { return u.zone == from; }); }
    Unit u; u.id = ++g.last_unit; u.side = kNational; u.mix.add(kInfantry, 6); u.zone = from; u.men = 100; u.ammo = 100; g.units.push_back(u);
    for (int lines = 2; lines >= 0; --lines) {
        CHECK(!g.over); CHECK(g.owns(mad, kRepublic));
        g.units[g.unit_index(u.id)].ready = true;                  // as in a new week
        const Battle b = g.attack({g.unit_index(u.id)}, mad, false);
        CHECK(b.won); CHECK(g.madrid_lines == lines); CHECK(b.line == lines);
    }
    CHECK(g.owns(mad, kNational)); CHECK(g.over && g.over->winner == kNational);
}

static void losing_a_zone() {
    int lost = 0;
    for (Side p : {kRepublic, kNational}) for (std::uint32_t seed = 1; seed <= 3; ++seed) {
        Game g(p, 2, seed); remove_player_units(g);
        for (int z = 0; z < kZones; ++z) if (g.owns(z, p)) { for (int k = 0; k < kGoods; ++k) set_stock(g, z, Good(k), 7); push_site(g, kFarm, z); }
        for (int w = 0; w < 6 && !g.over; ++w) {
            const std::vector<Zone> before = g.zones;
            g.end_week();
            for (int z = 0; z < kZones; ++z) if (before[z].owner == p && !g.owns(z, p)) {
                ++lost;
                for (int k = 0; k < kGoods; ++k) CHECK(g.stock(z, Good(k)) == 0);
                for (const Site& s : g.log.sites) if (s.zone == z) CHECK(s.broken);
            }
            remove_player_units(g);
        }
    }
    CHECK(lost > 0);
}

static void research_takes_the_stated_weeks() {
    auto step = [](Game& g) { disarm_enemy(g); g.end_week(); };
    for (int t = 0; t < kPlayerTechs; ++t) {
        Game g(kRepublic, 1, 2);
        const TechInfo& x = kPlayerTech[t];
        if (x.before != kNoTech) g.sides[kRepublic].tech[x.before] = true;
        CHECK(g.open(Tech(t)));
        g.sides[kRepublic].researching = {Tech(t)};
        const int weeks = int(std::ceil(x.cost / 12.));
        for (int w = 1; w <= weeks; ++w) { CHECK(!g.mine(Tech(t))); step(g); }
        CHECK(g.mine(Tech(t))); CHECK(g.sides[kRepublic].researching.empty());
    }
    Game g(kRepublic, 1, 2);                                       // two at once share the 12 points
    g.sides[kRepublic].researching = {kSleepers, kDrill};
    step(g); step(g); CHECK(!g.mine(kSleepers) && !g.mine(kDrill));
    step(g); CHECK(g.mine(kSleepers) && g.mine(kDrill));
}

// transport() is private, so "matches" is checked against Game::last. end_week() runs
// produce, do_works, transport in the same order as forecast(); only a battle
// (zones, losses) can make them differ, so those weeks are skipped.
static void forecast_is_pure_and_accurate() {
    int compared = 0;
    for (Side p : {kRepublic, kNational}) for (std::uint32_t seed = 1; seed <= 4; ++seed) {
        Game g(p, int(seed % 3), seed);
        for (int w = 0; w < 14 && !g.over; ++w) {
            if (seed % 2) disarm_enemy(g);
            orders(g);
            const std::string s = save(g); const Transport last = g.last;
            const Forecast f = g.forecast();
            CHECK(save(g) == s); CHECK(same_transport(g.last, last));
            g.end_week();
            if (!g.battles.empty() || g.over) continue;
            ++compared; CHECK(same_transport(f.t, g.last));
        }
    }
    CHECK(compared > 20);
}

static void save_load_round_trip() {
    for (Side p : {kRepublic, kNational}) for (std::uint32_t seed = 1; seed <= 3; ++seed) {
        Game a(p, int(seed % 3), seed);
        for (int w = 0; w < 8 && !a.over; ++w) { orders(a); a.end_week(); }
        const std::string s = save(a); Game b;
        CHECK(load(b, s)); CHECK(save(b) == s);
        for (int w = 0; w < 12 && !a.over; ++w) {
            orders(a); orders(b); a.end_week(); b.end_week();
            CHECK(save(a) == save(b)); CHECK(same_transport(a.last, b.last));
        }
    }
}

// attack() has no way to say "no", so an illegal attack must at least change nothing.
static void illegal_attacks_change_nothing() {
    const Game g(kRepublic, 1, 6);
    auto unit_at = [&](const char* z) { for (std::size_t i = 0; i < g.units.size(); ++i) if (g.units[i].zone == Z(z)) return int(i); return 0; };
    { Game h = g; CHECK(map().edge(Z("mad"), Z("tal")) < 0); h.attack({unit_at("mad")}, Z("tal"), false); CHECK(save(h) == save(g)); }  // not a neighbour
    { Game h = g; h.attack({unit_at("car")}, Z("mad"), false); CHECK(save(h) == save(g)); }                                            // own zone
    { Game h = g; const int i = unit_at("car"); h.units[i].ready = false; const std::string s = save(h);                               // already acted
      h.attack({i}, Z("bru"), false); CHECK(save(h) == s); }
    { Game h = g; const std::string s = save(h); h.attack({}, Z("bru"), false); h.attack({-1}, Z("bru"), false); h.attack({999}, Z("bru"), false);
      CHECK(save(h) == s); }
    { Game h = g; const std::string s = save(h); CHECK(!h.move(-1, Z("mad"))); CHECK(!h.move(999, Z("mad")));
      for (std::size_t i = 0; i < h.units.size(); ++i) if (h.units[i].side != h.player) for (int z : h.reach(h.units[i])) CHECK(!h.move(int(i), z));
      CHECK(save(h) == s); }
}

static void load_rejects_impossible_values() {
    auto rejected = [](const std::string& s) { Game h; return !load(h, s); };
    auto with = [](auto change) { Game g(kRepublic, 1, 8); g.raise(g.sides[kRepublic].designs[0], Z("mad")); g.lay_rail(Z("mad"), Z("car")); g.build(kFarm, Z("alc")); change(g); return save(g); };
    CHECK(!rejected(with([](Game&) {})));
    CHECK(rejected(with([](Game& g) { g.player = Side(9); })));
    CHECK(rejected(with([](Game& g) { g.units[0].side = Side(9); })));
    CHECK(rejected(with([](Game& g) { g.units[0].mix.item[0].first = Battalion(99); })));
    CHECK(rejected(with([](Game& g) { g.zones[0].owner = Side(9); })));
    CHECK(rejected(with([](Game& g) { g.sides[kNational].designs[0].regiments[0][0] = Battalion(99); })));
    CHECK(rejected(with([](Game& g) { g.sides[kRepublic].researching = {Tech(99)}; })));
    CHECK(rejected(with([](Game& g) { g.log.raising.at(0).zone = 99; })));
    CHECK(rejected(with([](Game& g) { g.log.raising.at(0).need.at(0).good = Good(99); })));
    CHECK(rejected(with([](Game& g) { g.log.works.at(0).zone = 99; })));
    CHECK(rejected(with([](Game& g) { for (Work& w : g.log.works) if (w.job == Job::kRail) w.target = 9999; })));
    CHECK(rejected(with([](Game& g) { g.log.sites.at(0).product = Good(99); g.log.sites.at(0).level = 1000; })));
    CHECK(rejected(with([](Game& g) { g.sides[kNational].works = 1e300; })));      // end_week() would never return
    std::string a = with([](Game& g) { g.units[0].ready = true; }), b = with([](Game& g) { g.units[0].ready = false; });
    std::size_t at = 0; while (at < a.size() && a[at] == b[at]) ++at;
    CHECK(at < a.size()); a[at] = 2;
    CHECK(rejected(a));                                                            // a bool that is neither 0 nor 1
}

// --- the home front ---------------------------------------------------------
// No enemy, no divisions, no dilemmas and only the arrivals station: stock changes only by what a case does.
static Game bare(std::uint32_t seed = 1) {
    Game g(kRepublic, 1, seed); disarm_enemy(g); remove_player_units(g); g.home.seen = ~0u;
    std::erase_if(g.log.sites, [](const Site& s) { return s.kind != kArrivals; });
    return g;
}
static void clear_good(Game& g, Good gd) { for (int z = 0; z < kZones; ++z) set_stock(g, z, gd, 0); }
static void busy_trains(Game& g) {                                 // far more to carry than a few locomotives can
    push_site(g, kTraining, Z("alc"), 3); push_site(g, kTraining, Z("val"), 3);
    for (int k = kSteel; k <= kTanks; ++k) set_stock(g, Z("mad"), Good(k), 500);
    for (int i = 0; i < 4; ++i) { g.raise(g.sides[kRepublic].designs[1], Z("alc")); g.raise(g.sides[kRepublic].designs[0], Z("val")); }
}
static int add_unit(Game& g, Side side, Battalion b, int count, int z) {
    Unit u; u.id = ++g.last_unit; u.side = side; u.mix.add(b, count); u.zone = z; g.units.push_back(u); return u.id;
}
#define REFUSED(g, call) do { const std::string was = save(g); CHECK(!(call)); CHECK(save(g) == was); } while (0)
#define UNCHANGED(g, call) do { const std::string was = save(g); call; CHECK(save(g) == was); } while (0)

static void laws_wait_three_weeks() {
    Game g(kRepublic, 1, 1);
    REFUSED(g, g.set_law(kHours, 0));                              // already in force
    REFUSED(g, g.set_law(kHours, -1)); REFUSED(g, g.set_law(kHours, 3));
    REFUSED(g, g.set_law(Law(-1), 1)); REFUSED(g, g.set_law(kLaws, 1));
    CHECK(g.set_law(kHours, 1)); CHECK(g.effect(kHours) == kLawInfo[kHours].option[1].effect);
    for (int w = 0; w < 3; ++w, ++g.week) REFUSED(g, g.set_law(kHours, 2));
    CHECK(g.set_law(kHours, 2));
}

static void support_target_is_the_sum_of_its_parts() {
    for (double mood : {0., 7., -20., 500., -500.}) {
        Game g(kRepublic, 1, 1); g.home.mood = mood; g.home.fed = .5; g.log.wounded = 20; CHECK(g.set_law(kHours, 2));
        double sum = 0; for (const Part& p : g.support_parts()) sum += p.value;
        CHECK(g.support_parts().size() >= 4);
        CHECK(std::abs(g.support_target() - std::clamp(sum, 0., 100.)) < 1e-9);
    }
}

static void pausing_frees_workers() {
    Game g = bare();
    std::vector<int> ids;
    while (g.jobs() <= g.workers() + 25) ids.push_back(push_site(g, kFoundry, Z("mad"), 3));
    const double before = g.labour(), jobs = g.jobs(), workers = g.workers();
    CHECK(before < 1);
    CHECK(g.set_paused(ids[0], true));
    CHECK(g.jobs() == jobs - 3 * kBuildingInfo[kFoundry].jobs); CHECK(g.workers() == workers); CHECK(g.labour() > before);
    CHECK(g.set_paused(ids[0], false)); CHECK(g.jobs() == jobs);
    REFUSED(g, g.set_paused(-1, true)); REFUSED(g, g.set_paused(g.log.sites[0].id, true));      // the station employs nobody
    const int enemy = push_site(g, kFoundry, Z("tol")); REFUSED(g, g.set_paused(enemy, true));
}

static void purchases_cost_take_time_and_may_be_lost() {
    const int tar = Z("tar"), loco = kEngineItem;
    CHECK(kMarket[0].good == kRifles && kMarket[loco].good == kNoGood);
    for (bool border : {false, true}) {
        int came = 0, lost = 0;
        for (std::uint32_t seed = 1; seed <= 60; ++seed) {
            Game g = bare(seed); g.home.funds = 100; set_stock(g, tar, kRifles, 0);
            CHECK(g.price(0, border) == (border ? 18 : 12));
            CHECK(g.buy(0, border)); CHECK(g.home.funds == 100 - g.price(0, border));
            for (int w = 1; w < (border ? 2 : 4); ++w) { g.end_week(); CHECK(g.stock(tar, kRifles) == 0); CHECK(g.home.orders.size() == 1); }
            g.end_week(); CHECK(g.home.orders.empty());
            const double got = g.stock(tar, kRifles);
            CHECK(got == 0 || got == kMarket[0].qty); (got > 0 ? came : lost)++;
        }
        CHECK(came > lost); CHECK(lost > 0);
    }
    int engines = 0;
    for (std::uint32_t seed = 1; seed <= 20; ++seed) {
        Game g = bare(seed); const double n = g.log.engines;
        CHECK(g.buy(loco, true)); g.end_week(); CHECK(g.log.engines == n); g.end_week();
        CHECK(g.log.engines == n || g.log.engines == n + 1); engines += g.log.engines > n;
    }
    CHECK(engines > 10);
    Game g = bare(); g.home.funds = 1000; set_stock(g, tar, kRifles, 0);
    REFUSED(g, g.buy(-1, false)); REFUSED(g, g.buy(int(kMarket.size()), false));
    CHECK(g.buy(0, true));
    g.log.sites[0].broken = true;
    for (int w = 0; w < 6; ++w) { g.end_week(); CHECK(g.stock(tar, kRifles) == 0); CHECK(g.home.orders.size() == 1); }
    g.log.sites[0].broken = false; g.end_week(); CHECK(g.home.orders.empty());
    for (int i = 0; i < 8; ++i) CHECK(g.buy(0, false));
    REFUSED(g, g.buy(0, false));                                   // eight on the way at most
    g.home.orders.clear(); g.home.funds = 11; REFUSED(g, g.buy(0, false));
}

static void exports_turn_stock_into_funds() {
    Game a = bare(); const int tar = Z("tar"); set_stock(a, tar, kIron, 30);
    Game b = a;
    REFUSED(b, (b.set_export(kSteel, 1), false)); UNCHANGED(b, b.set_export(kIron, 3)); UNCHANGED(b, b.set_export(kIron, -1));
    b.set_export(kIron, 2); a.end_week(); b.end_week();
    CHECK(std::abs(a.stock(tar, kIron) - b.stock(tar, kIron) - 12) < 1e-9);
    CHECK(std::abs(b.home.funds - a.home.funds - 6) < 1e-9);
}

static void trains_stay_within_their_locomotives() {
    Game g(kRepublic, 1, 2); busy_trains(g); g.log.engines = 2;
    const Forecast f = g.forecast();
    double work = 0; std::vector<double> flow(map().edges.size(), 0);
    for (const Shipment& s : f.t.sent) for (std::size_t i = 1; i < s.path.size(); ++i) {
        const int e = map().edge(s.path[i - 1], s.path[i]); CHECK(e >= 0); if (e < 0) continue;
        flow[e] += s.qty; if (g.log.rail[e]) work += s.qty;
    }
    CHECK(f.t.work_max == 2 * 25); CHECK(std::abs(work - f.t.work) < 1e-6); CHECK(f.t.work <= f.t.work_max + 1e-6);
    CHECK(f.t.no_engine > 0);                                      // otherwise the limit was never reached
    for (std::size_t e = 0; e < flow.size(); ++e) { CHECK(std::abs(flow[e] - f.t.used[e]) < 1e-6); CHECK(f.t.used[e] <= f.capacity[e] + 1e-6); }
}

static void without_coal_half_the_trains_stop() {
    Game g = bare(); busy_trains(g); clear_good(g, kCoal);
    std::erase_if(g.log.sites, [](const Site& s) { return s.kind == kArrivals; });
    CHECK(!g.log.cold); CHECK(g.forecast().t.work_max == g.log.engines * 25);
    g.end_week(); CHECK(g.last.work > 30); CHECK(g.log.cold);
    CHECK(g.forecast().t.work_max == g.log.engines * 12.5);
    set_stock(g, Z("mad"), kCoal, 500); g.end_week(); CHECK(!g.log.cold);
}

static void coal_yards_and_foundries() {
    Game g(kRepublic, 1, 1); int towns = 0, woods = 0;
    for (int z = 0; z < kZones; ++z) if (g.owns(z, kRepublic)) {
        const Terrain t = map().zones[z].terrain;
        if (t == kCity || t == kSuburb) { ++towns; CHECK(!g.can_build(kCoalYard, z)); REFUSED(g, g.build(kCoalYard, z)); }
        else woods += g.can_build(kCoalYard, z);
    }
    CHECK(towns > 0 && woods > 0);
    Game h = bare(); const int mad = Z("mad"); push_site(h, kFoundry, mad);
    set_stock(h, mad, kIron, 20); set_stock(h, mad, kCoal, 0);
    Forecast f = h.forecast(); CHECK(f.out.back().qty == 0); CHECK(f.out.back().missing == kCoal);
    set_stock(h, mad, kCoal, 20); f = h.forecast(); CHECK(f.out.back().qty > 0);
}

static void flak_stops_most_bombs() {
    int hits[2] = {};
    for (bool flak : {false, true}) for (std::uint32_t seed = 1; seed <= 300; ++seed) {
        Game g = bare(seed); g.difficulty = 2; g.week = 5; g.log.engines = 4;   // no spare locomotive to lose
        push_site(g, kFarm, Z("alc"), 3);
        if (flak) push_site(g, kFlak, Z("val"));                   // next to Alcalá, not in it
        CHECK(map().edge(Z("val"), Z("alc")) >= 0);
        g.end_week();
        for (const Site& s : g.log.sites) if (s.kind == kFarm) hits[flak] += s.broken || s.harm > 0;
    }
    CHECK(hits[0] > 100); CHECK(hits[1] > 0); CHECK(hits[1] * 2 < hits[0]);
}

static void dilemmas() {
    for (int d = 0; d < int(kDilemmas.size()); ++d) {
        const auto& c = kDilemmas[std::size_t(d)].choice; const int n = int(c.size());
        CHECK(n > 0 && c.back().effect.funds >= 0);
        for (int o = 0; o < n; ++o) {
            Game g(kRepublic, 1, 1); g.home.dilemma = d; g.home.funds = 100;
            UNCHANGED(g, g.choose(-1)); UNCHANGED(g, g.choose(n));
            g.choose(o); CHECK(g.home.dilemma == -1); CHECK(g.home.funds == 100 + c[std::size_t(o)].effect.funds);
            UNCHANGED(g, g.choose(o));
            if (c[std::size_t(o)].effect.funds < 0) { g.home.dilemma = d; g.home.funds = -c[std::size_t(o)].effect.funds - 1; UNCHANGED(g, g.choose(o)); }
        }
    }
    Game a = bare(), b = a; a.home.dilemma = 0;                    // unanswered: the last option at week end
    CHECK(kDilemmas[0].choice.back().effect.support == -6);
    a.end_week(); b.end_week();
    CHECK(a.home.dilemma == -1); CHECK(std::abs(b.home.support - a.home.support - 6) < 1e-9);
}

static void standing_orders() {
    // T is yours and attacked from A; B, yours and out of A's reach, is where the defender falls back.
    int T = -1, A = -1, B = -1;
    for (int t = 0; t < kZones && T < 0; ++t) if (t != kMadrid)
        for (const Neighbour& a : map().next[t]) for (const Neighbour& b : map().next[t])
            if (T < 0 && a.zone != b.zone && map().edge(a.zone, b.zone) < 0 && a.zone != kMadrid) T = t, A = a.zone, B = b.zone;
    CHECK(T >= 0); if (T < 0) return;
    long loss[kStances] = {}; double defence[kStances] = {};
    for (int s = 0; s < kStances; ++s) {
        Game g = bare(); g.week = 12;
        for (Zone& z : g.zones) z = {kNational, 0};
        g.zones[T].owner = g.zones[B].owner = kRepublic;
        const int def = add_unit(g, kRepublic, kInfantry, 2, T); add_unit(g, kNational, kInfantry, 30, A);
        UNCHANGED(g, g.set_orders(def, kStances, kNormalCare)); UNCHANGED(g, g.set_orders(def, Stance(-1), kNormalCare));
        UNCHANGED(g, g.set_orders(def, kHoldFast, kCares)); UNCHANGED(g, g.set_orders(def + 1, kHoldFast, kSaving));   // an enemy division
        UNCHANGED(g, g.set_orders(-1, kHoldFast, kSaving));
        g.set_orders(def, Stance(s), kNormalCare);
        defence[s] = g.odds({1}, T).defence;
        g.ai_military(kNational);
        CHECK(g.battles.size() == 1); if (g.battles.size() == 1) loss[s] = g.battles[0].defender_losses;
    }
    CHECK(std::abs(defence[kHoldFast] / defence[kNormalStance] - 1.15) < 1e-9); CHECK(std::abs(defence[kElastic] / defence[kNormalStance] - .85) < 1e-9);
    CHECK(loss[kHoldFast] > loss[kNormalStance]); CHECK(loss[kElastic] < loss[kNormalStance]);

    Game a = bare(); const int id = add_unit(a, kRepublic, kInfantry, 4, Z("mad")); Game b = a;
    b.set_orders(id, kNormalStance, kSaving); a.end_week(); b.end_week();
    const Unit& x = a.units[a.unit_index(id)]; const Unit& y = b.units[b.unit_index(id)];
    CHECK(y.ammo > x.ammo); CHECK(y.food > x.food);
}

static void attack_plans() {
    Game g = bare(); const int mad = Z("mad"), from = map().next[mad][0].zone;
    g.zones[mad] = {kNational, 3}; g.zones[from] = {kRepublic, 0};
    add_unit(g, kRepublic, kArtillery, 2, from); add_unit(g, kNational, kInfantry, 4, mad);
    const Odds p = g.odds({0}, mad), b = g.odds({0}, mad, nullptr, kBarrage), n = g.odds({0}, mad, nullptr, kNightAttack);
    CHECK(std::abs(b.attack / p.attack - 1.6) < 1e-9); CHECK(b.defence == p.defence);
    CHECK(std::abs(n.attack / p.attack - .88) < 1e-9);
    const double river = map().edges[map().edge(from, mad)].river ? 1.2 : 1;
    CHECK(std::abs(p.defence / n.defence - (1 + .14 * 3) / (1 + .14 * 1) * river) < 1e-9);
    UNCHANGED(g, g.attack({0}, mad, false, kPlans)); UNCHANGED(g, g.attack({0}, mad, false, Plan(-1)));
    Game h = g; g.attack({0}, mad, false); h.attack({0}, mad, false, kBarrage);
    CHECK(h.units[h.unit_index(g.last_unit - 1)].ammo < g.units[g.unit_index(g.last_unit - 1)].ammo);
}

static void paid_operations() {
    int good = 0, bad = 0;
    for (std::uint32_t seed = 1; seed <= 30; ++seed) {
        Game g(kRepublic, 1, seed); g.home.funds = 10;
        const double ammo = g.sides[kNational].stock[eAmmo], mood = g.home.mood;
        CHECK(g.sabotage()); CHECK(g.home.funds == 0);
        if (g.sides[kNational].stock[eAmmo] < ammo) ++good; else { ++bad; CHECK(g.home.mood == mood - 2); }
        g.home.funds = 9; REFUSED(g, g.sabotage());
    }
    CHECK(good > 0 && bad > 0);
    Game g(kRepublic, 1, 1); const int tol = Z("tol");
    g.home.funds = 4; REFUSED(g, g.hire_spies()); REFUSED(g, g.bomb(tol));
    g.home.funds = 100; CHECK(g.hire_spies()); CHECK(g.home.funds == 95);
    for (int w = 0; w < 4; ++w, ++g.week) REFUSED(g, g.hire_spies());
    CHECK(g.hire_spies());
    REFUSED(g, g.bomb(-1)); REFUSED(g, g.bomb(kZones)); REFUSED(g, g.bomb(Z("mad")));
    const double trench = g.zones[tol].trench, funds = g.home.funds; const auto at = g.units_in(tol); CHECK(!at.empty()); if (at.empty()) return;
    const Unit was = g.units[at[0]];
    CHECK(g.bomb(tol)); CHECK(g.home.funds == funds - 12); CHECK(g.zones[tol].trench == std::max(0., trench - 1));
    CHECK(g.units[at[0]].men < was.men); CHECK(g.units[at[0]].morale < was.morale);
    REFUSED(g, g.bomb(tol));                                       // once a week
    ++g.week; CHECK(g.bomb(tol));
    g.units[at[0]].men = 7; ++g.week; g.home.funds = 100; CHECK(g.bomb(tol)); CHECK(g.units[at[0]].men <= 7);
}

static void reviewed_defects() {
    {   // a repair never takes the crew of a work under way
        Game g(kRepublic, 1, 5); disarm_enemy(g); g.log.works.clear(); g.log.sites[0].broken = true;
        for (int z = 0; z < kZones; ++z) set_stock(g, z, kSteel, 0);
        int n = 0; for (int z = 0; z < kZones && n < 2; ++z) if (g.build(kDepot, z)) ++n;
        const Work* c = nullptr; for (int z = 0; z < kZones && !c; ++z) c = g.build(kCoalYard, z);
        CHECK(n == 2 && c); const int id = c->id;
        g.end_week(); g.repair(g.log.sites[0].id);
        CHECK(!g.log.works.empty() && g.log.works[0].id == id && g.log.works[0].started);
        g.end_week(); CHECK(std::none_of(g.log.works.begin(), g.log.works.end(), [&](const Work& w) { return w.id == id; }));
    }
    {   // selling iron never starves your own foundries
        double steel[2]{};
        for (int lot = 0; lot < 2; ++lot) {
            Game g(kRepublic, 1, 5); for (Site& s : g.log.sites) if (s.kind == kMine) s.broken = true;
            set_stock(g, Z("mad"), kIron, 0); g.set_export(kIron, lot);
            for (int w = 0; w < 5; ++w) { disarm_enemy(g); g.home.seen = ~0u; g.home.dilemma = -1; for (Site& s : g.log.sites) if (s.kind != kMine) s.broken = false; g.end_week(); }
            for (const Site& s : g.log.sites) if (s.kind == kFoundry) steel[lot] += s.made;
        }
        CHECK(steel[0] > 5); CHECK(std::abs(steel[0] - steel[1]) < .01);
    }
    {   // without locomotives the roads still work
        Game g(kRepublic, 1, 5); g.log.engines = 0; const Forecast f = g.forecast(); double q = 0; for (const Shipment& s : f.t.sent) q += s.qty;
        CHECK(f.t.work == 0); CHECK(q > 5);
    }
    {   // goods you do not have cannot be promised
        Game g(kRepublic, 1, 5); g.home.dilemma = 0; for (int z = 0; z < kZones; ++z) set_stock(g, z, kFood, 0);
        CHECK(!g.can_choose(0)); CHECK(g.can_choose(2)); g.choose(0); CHECK(g.home.dilemma == 0);
    }
}

static void incidents_say_what_was_lost() {
    int lines = 0, roads = 0, cargo = 0;
    for (std::uint32_t seed = 1; seed <= 250; ++seed) {
        Game g(seed % 2 ? kRepublic : kNational, 2, seed); g.week = 5; g.home.raiders = 14; g.home.seen = ~0u;
        const double engines = g.log.engines, trucks = g.log.trucks; g.end_week();
        for (const Incident& i : g.incidents) {
            CHECK(i.week == 5 && i.at >= 0 && i.at <= 1);
            if (i.repelled) { CHECK(i.loss.empty()); continue; }
            double lost_engines = 0, lost_trucks = 0;
            for (const Loss& l : i.loss) { CHECK(l.qty > 0); if (l.what == Loss::kEngines) lost_engines += l.qty; if (l.what == Loss::kTrucks) lost_trucks += l.qty; cargo += l.what == Loss::kCargo; }
            CHECK(g.log.engines <= engines - lost_engines + 1e-9); CHECK(g.log.trucks <= trucks * .985 - lost_trucks + 1e-6);
            if (i.kind == Kind::kRaidLine) {
                (g.log.rail[i.edge] ? lines : roads)++; CHECK(i.after < i.before); CHECK(std::abs(g.edge_capacity(i.edge) - i.after) < 1e-9);
                const double was = g.log.harm[i.edge]; const EdgeInfo& e = map().edges[i.edge];
                set_stock(g, e.a, kSteel, 5); set_stock(g, e.b, kSteel, 5); CHECK(g.mend(i.edge)); CHECK(!g.mend(i.edge));
                Game h = g; for (int w = 0; w < 2; ++w) { h.home.raiders = 0; disarm_enemy(h); h.end_week(); }
                CHECK(was > 0 && h.log.harm[i.edge] <= std::max(0., was - .39));
            }
            if (i.kind == Kind::kBattle) for (const Toll& t : i.toll) CHECK(t.men >= 0 && !t.name.empty());
        }
    }
    CHECK(lines > 10); CHECK(roads > 0); CHECK(cargo > 5);
}
static void trucks_feed_the_divisions() {
    Game g(kRepublic, 0, 3); disarm_enemy(g); g.home.raiders = 0; for (Unit& u : g.units) u.food = 30;
    Game few = g; few.log.trucks = 2; g.end_week(); few.end_week();
    double a = 0, b = 0; for (const Unit& u : g.units) a += u.food; for (const Unit& u : few.units) b += u.food;
    CHECK(g.last.trucks_wanted > 0); CHECK(a > b + 50);
    CHECK(g.set_truck_share(2)); CHECK(g.road_share() == .75); CHECK(!g.set_truck_share(3));
}
static void both_languages() {
    set_language(Language::kEnglish); Game g(kRepublic, 1, 4);
    CHECK(kGoodInfo[kSteel].name == "Steel"); CHECK(number(12345) == "12,345"); CHECK(nth_division(22) == "22nd Division" && nth_division(12) == "12th Division");
    CHECK(side_info(kRepublic).name == "Republic"); for (int w = 0; w < 4 && !g.over; ++w) g.end_week();
    Game h; CHECK(load(h, save(g)));
    set_language(Language::kSpanish); CHECK(kGoodInfo[kSteel].name == "Acero"); CHECK(nth_division(22) == "22nd Division" && name_of(nth_division(22)) == "22.ª División");
    set_language(Language::kEnglish); CHECK(kGoodInfo[kSteel].name == "Steel");
}
// Names are kept in English and said in the chosen language; games saved with Spanish names open the same.
static void names_are_kept_in_english() {
    set_language(Language::kSpanish);
    CHECK(name_of("Sierra Column") == "Columna de la Sierra" && name_of("11th Division «Madrid»") == "11.ª División «Madrid»" && name_of("3rd Division") == "3.ª División");
    CHECK(name_of("Mis valientes") == "Mis valientes" && name_of("Division 3") == "Division 3");
    set_language(Language::kEnglish);
    CHECK(name_of("3rd Division «Madrid»") == "3rd Division «Madrid»" && name_of("Sierra Column") == "Sierra Column");
    Game g(kRepublic, 1, 3);
    g.units[0].name = "Columna de la Sierra"; g.units[1].name = "3.ª División «Vallecas»"; g.units[2].name = "Los míos";
    g.sides[kRepublic].designs[0].name = "División de línea"; g.sides[kNational].forming.push_back({"12.ª División", g.sides[kNational].designs[0].mix(), 2});
    Incident i; i.kind = Kind::kBattle; i.zone = Z("mad"); i.week = 1; i.id = ++g.log.last_id; i.toll.push_back({"XI Brigada Internacional", true, 10}); g.incidents.push_back(i);
    std::string bytes = save(g); bytes[4] = 5;               // version 5 had this layout and Spanish names
    Game h; CHECK(load(h, bytes)); if (h.units.size() < 3) return;
    CHECK(h.units[0].name == "Sierra Column" && h.units[1].name == "3rd Division «Vallecas»" && h.units[2].name == "Los míos");
    CHECK(h.sides[kRepublic].designs[0].name == "Line division" && h.sides[kNational].forming.back().name == "12th Division");
    CHECK(h.incidents.back().toll.back().name == "XI International Brigade");
    Game again; CHECK(load(again, save(h)) && save(again) == save(h));
}

static void a_map_with_several_networks_and_stations_is_read() {
    std::string f = "HEX2"; auto put = [&](auto v) { f.append(reinterpret_cast<const char*>(&v), sizeof v); }; auto bytes = [](const std::string& x) { return std::span(reinterpret_cast<const std::uint8_t*>(x.data()), x.size()); };
    put(std::int16_t(2)); put(std::int16_t(1)); put(4.f); for (float v : {0.f, 8.f, 0.f, 4.f}) put(v); put(std::uint16_t(1)); put(std::uint8_t(0));   // 2 x 1, one nameless province
    for (int g = 0; g < 9; ++g) { const int east = g == 7 ? 1 : 0, west = g == 7 ? 8 : 0; put(std::uint8_t(g == 0 ? 1 : east)); put(std::uint8_t(g == 0 ? 1 : west)); }   // a narrow line between them
    put(std::int16_t(0)); put(std::int16_t(0)); put(std::uint16_t(0)); put(std::uint16_t(0));          // heights, no rivers, no towns
    put(std::uint8_t(1)); put(std::uint8_t(4)); f += "mina"; put(std::uint8_t(1)); put(std::uint32_t(2)); for (int i : {0, 1}) put(std::uint32_t(i)), put(std::uint8_t(i ? 8 : 1)), put(std::uint8_t(0));   // a network apart
    put(std::uint16_t(1)); put(std::int16_t(1)); put(std::int16_t(0)); put(std::uint8_t(2)); put(std::uint8_t(4)); f += "Irun";
    HexMap m; CHECK(m.load(bytes(f))); if (!m.w) return;
    CHECK(m.narrow[0] == 1 && m.narrow[1] == 8 && m.rail[0] == 0); CHECK(m.route(0, 1, m.line(kNarrow)).size() == 2 && m.route(0, 1, m.line(kBroad)).empty());
    CHECK(m.stations.size() == 1 && m.stations[0].name == "Irun" && m.stations[0].hex == 1 && m.stations[0].net == 2);
    CHECK(m.nets() == 3 && m.others[0].name == "mina" && m.others[0].narrow && m.route(0, 1, m.line(2)).size() == 2); CHECK(m.yard(0, 2) == 0 && m.yard(0, kBroad) == -1);
    HexMap bad; CHECK(!bad.load(bytes(f.substr(0, f.size() - 1)))); std::string g = f; g[g.size() - 6] = 3; CHECK(!bad.load(bytes(g)));   // a network the map does not have
}

static void the_big_map_is_sound() {
    std::string dir = __FILE__; dir.resize(dir.find_last_of("/\\") + 1); std::ifstream in(dir + "../data/spain.map", std::ios::binary);
    const std::string b((std::istreambuf_iterator<char>(in)), {}); auto bytes = [](const std::string& x) { return std::span(reinterpret_cast<const std::uint8_t*>(x.data()), x.size()); };
    HexMap m; CHECK(m.load(bytes(b))); if (!m.w) return;
    int spain = 0; for (int i = 0; i < m.hexes(); ++i) spain += m.province[i] > 0;
    CHECK(std::abs(spain * m.size * m.size * .8660254 / 500600. - 1) < .02);  // square kilometres of Spain
    for (const Network& net : m.others) for (int i = 0; i < m.hexes(); ++i) for (int d = 0; d < 6; ++d) if (net.line[i] >> d & 1) { const int j = m.next(i, d); CHECK(j >= 0 && m.land[j] != Land::kSea && (net.line[j] >> (d + 3) % 6 & 1)); }
    for (int i = 0; i < m.hexes(); ++i) {
        CHECK(m.at(m.x(i), m.y(i)) == i); CHECK((m.land[i] == Land::kSea) == (m.holder[i] == Holder::kNobody)); CHECK((m.twin[i] & ~m.rail[i]) == 0); CHECK((m.narrow_twin[i] & ~m.narrow[i]) == 0);
        for (int d = 0; d < 6; ++d) {
            const int j = m.next(i, d), back = (d + 3) % 6; if (j >= 0) { CHECK(m.next(j, back) == i); CHECK(m.distance(i, j) == 1); }
            for (auto* net : {&m.rail, &m.road, &m.twin, &m.river, &m.narrow, &m.narrow_twin}) if ((*net)[i] >> d & 1) { CHECK(j >= 0 && m.land[j] != Land::kSea); CHECK(j >= 0 && ((*net)[j] >> back & 1)); }
        }
    }
    for (const Station& s : m.stations) CHECK(m.line(s.net)[s.hex] != 0);
    auto town = [&](const char* n) { for (const Town& t : m.towns) if (t.name == n) return t.hex; CHECK(!"town"); return 0; };
    const int mad = town("Madrid");
    for (const char* n : {"Barcelona", "Valencia", "Sevilla", "Cádiz", "Bilbao", "La Coruña", "Gijón", "Badajoz", "Almería", "Cartagena", "Huelva", "Vigo", "Irún", "Teruel", "Toledo"}) { CHECK(!m.route(mad, m.yard(town(n), kBroad), m.rail).empty()); CHECK(!m.route(mad, town(n), m.road).empty()); }
    CHECK(m.route(mad, town("Palma"), m.rail).empty());     // no train crosses the sea
    CHECK(m.others.empty() || m.route(mad, town("Toulouse"), m.rail).empty());   // France is another network, once the map says so
    const std::size_t km = m.route(mad, town("Barcelona"), m.rail).size() * 4; CHECK(km > 600 && km < 760);
    for (auto [n, who] : {std::pair{"Madrid", Holder::kRepublic}, {"Mahón", Holder::kRepublic}, {"Bilbao", Holder::kRepublic}, {"Sevilla", Holder::kNational}, {"Palma", Holder::kNational}, {"Tetuán", Holder::kNational}, {"Oviedo", Holder::kNational}, {"Tánger", Holder::kNeutral}, {"Lisboa", Holder::kNeutral}}) CHECK(m.holder[town(n)] == who);
    HexMap bad; CHECK(!bad.load(bytes(b.substr(0, b.size() - 3)))); CHECK(bad.w == 0); CHECK(!bad.load(bytes("nonsense"))); CHECK(!bad.load({}));
    std::mt19937 dice(5); for (int k = 0; k < 40; ++k) { std::string x = b; for (int j = 0; j < 4; ++j) x[dice() % (k < 20 ? 60 : x.size())] = char(dice()); bad.load(bytes(x)); }  // must not crash
}

static void no_support_loses_the_war() {
    Game g(kRepublic, 1, 1); g.home.support = 1;
    g.end_week(); CHECK(g.over && g.over->winner == kNational);
    REFUSED(g, g.set_law(kHours, 1)); REFUSED(g, g.buy(0, false)); REFUSED(g, g.sabotage()); REFUSED(g, g.hire_spies()); REFUSED(g, g.bomb(Z("tol")));
}

static void save_keeps_the_home_front() {
    Game g(kRepublic, 1, 4); g.home.funds = 60;
    CHECK(g.set_law(kRations, 2)); CHECK(g.buy(3, true)); g.set_export(kGrain, 2); CHECK(g.hire_spies()); CHECK(g.bomb(Z("tol")));
    CHECK(g.set_paused(g.log.sites[0].id, true)); const int id = g.units[0].id; g.set_orders(id, kElastic, kFirst);
    g.home.dilemma = 3; g.home.seen = 8; g.home.mood = -2.5; g.home.fed = .75; g.home.enlisted = 9;
    g.log.engines = 6.5; g.log.cold = true; g.log.wounded = 4; std::swap(g.log.order[0], g.log.order[3]); set_stock(g, Z("mad"), kCoal, 3.5);
    Game h; CHECK(load(h, save(g))); CHECK(save(h) == save(g));
    CHECK(h.home.law == g.home.law && h.home.changed == g.home.changed && h.home.exports == g.home.exports);
    CHECK(h.home.funds == g.home.funds && h.home.dilemma == 3 && h.home.seen == 8 && h.home.spies_until == 5 && h.home.struck == 1);
    CHECK(h.home.mood == -2.5 && h.home.fed == .75 && h.home.enlisted == 9);
    CHECK(h.home.orders.size() == 1 && h.home.orders[0].item == 3 && h.home.orders[0].left == 2 && h.home.orders[0].border);
    CHECK(h.log.engines == 6.5 && h.log.cold && h.log.order == g.log.order && h.stock(Z("mad"), kCoal) == 3.5);
    CHECK(h.log.sites[0].paused); CHECK(h.units[0].stance == kElastic && h.units[0].care == kFirst);
    auto rejected = [&](auto change) { Game x = g; change(x); Game y; return !load(y, save(x)); };
    CHECK(rejected([](Game& x) { x.home.law[0] = 3; }));
    CHECK(rejected([](Game& x) { x.home.exports[0] = 3; }));
    CHECK(rejected([](Game& x) { x.home.dilemma = int(kDilemmas.size()); }));
    CHECK(rejected([](Game& x) { x.home.orders[0].item = 99; }));
    CHECK(rejected([](Game& x) { x.home.funds = -1; }));
    CHECK(rejected([](Game& x) { x.log.engines = -1; }));
    CHECK(rejected([](Game& x) { x.units[0].stance = kStances; }));
}

// Saves written by earlier versions, given on the command line (none is kept in the repository).
static void old_save_loads(const char* path) {
    std::string bytes; if (std::FILE* f = std::fopen(path, "rb")) { char b[4096]; for (std::size_t n; (n = std::fread(b, 1, sizeof b, f)) > 0;) bytes.append(b, n); std::fclose(f); }
    Game g; CHECK(bytes.size() > 8 && load(g, bytes)); if (bytes.size() <= 8 || !load(g, bytes)) return;
    std::printf("old save %s: version %d, week %d\n", path, bytes[4], g.week);
    if (bytes[4] < 3) { CHECK(g.log.engines == 8 && g.home.support == 62 && g.log.order.back() == kCities); double coal = 0; for (int z = 0; z < kZones; ++z) coal += g.stock(z, kCoal); CHECK(coal == 14); }
    Game h; CHECK(load(h, save(g)) && save(h) == save(g));
    for (int w = 0; w < 30 && !g.over; ++w) { orders(g); g.end_week(); }
    CHECK(load(h, save(g)));
}

static void units_keep_size_number_and_origin() {
    Game g(kRepublic, 1, 3);
    auto unit = [&](const char* name) -> const Unit& { for (const Unit& u : g.units) if (u.name == name) return u; CHECK(!"unit"); return g.units[0]; };
    CHECK(unit("1st Brigade").formation.size == Echelon::kBrigade && numeral(unit("1st Brigade").formation) == "1");
    for (const char* n : {"Sierra Column", "Madrid Militias", "Tarancón Reserve", "Toledo Garrison"}) CHECK(unit(n).formation.size == Echelon::kPending && numeral(unit(n).formation).empty());
    for (const Unit& u : g.units) CHECK(u.formation.country.empty() && u.formation.corps.empty());   // pending until History gives a source
    // what arrives, and what each side raises
    disarm_enemy(g); g.end_week();
    CHECK(unit("XI International Brigade").formation.size == Echelon::kBrigade && numeral(unit("XI International Brigade").formation) == "XI");
    CHECK(g.raise(g.sides[kRepublic].designs[2], Z("mad")));
    const Raising& r = g.log.raising.back();
    CHECK(r.formation.size == Echelon::kDivision && r.formation.number == g.sides[kRepublic].raised && formation_from_name(r.name).number == r.formation.number);
    Game e(kRepublic, 2, 3); for (int w = 0; w < 4 && e.sides[kNational].forming.empty(); ++w) e.end_week();
    for (const EnemyForming& f : e.sides[kNational].forming) CHECK(f.formation.size == Echelon::kDivision && formation_from_name(f.name).number == f.formation.number);
    CHECK(!e.sides[kNational].forming.empty());
    // saved and opened, country and corps included; the name has no say
    g.units[0].formation = {Echelon::kCorps, 4, true, "it", "none"}; g.units[0].name = "1.ª Brigada";
    Game h; CHECK(load(h, save(g)) && save(h) == save(g));
    const Formation& f = h.units[0].formation;
    CHECK(f.size == Echelon::kCorps && f.number == 4 && f.roman && f.country == "it" && f.corps == "none" && numeral(f) == "IV");
    auto rejected = [&](auto change) { Game x = g; change(x.units[0].formation); Game y; return !load(y, save(x)); };
    CHECK(rejected([](Formation& x) { x.size = Echelon::kEchelons; }) && rejected([](Formation& x) { x.number = -2; }) && rejected([](Formation& x) { x.number = 4000; })
          && rejected([](Formation& x) { x.country = "Italia"; }) && rejected([](Formation& x) { x.corps = std::string(33, 'a'); }));
    // having no number is not the same as not knowing it, also after saving
    g.units[0].formation = {Echelon::kDivision, kNoNumber}; g.units[1].formation = {Echelon::kDivision};
    Game k; CHECK(load(k, save(g)) && k.units[0].formation.number == kNoNumber && k.units[1].formation.number == 0);
    CHECK(numeral(k.units[0].formation).empty() && numeral(k.units[1].formation).empty());
    CHECK(rejected([](Formation& x) { x.number = kNoNumber; x.roman = true; }));
    // the names of games saved before
    const Formation a = formation_from_name("3rd Division «Madrid»"), b = formation_from_name("XIV Brigada Internacional"), c = formation_from_name("Columna del Sur"), d = formation_from_name("División italiana");
    CHECK(a.size == Echelon::kDivision && a.number == 3 && !a.roman && b.size == Echelon::kBrigade && b.number == 14 && b.roman);
    CHECK(c.size == Echelon::kPending && !c.number && d.size == Echelon::kDivision && !d.number);
}

static void days_of_supply_follow_the_rules() {
    Game g(kRepublic, 1, 3); Unit u = g.units[0];
    u.ammo = kDry + 9; u.food = kStarved + 24; CHECK(quiet_days(u, true) == 7 && food_days(u) == 7);
    CHECK(quiet_days(u, false) == 31);                         // 2 a week away from the front
    u.care = kSaving; CHECK(quiet_days(u, true) == 11 && food_days(u) == 11);
    u.ammo = u.food = 0; CHECK(quiet_days(u, true) == 0 && food_days(u) == 0);
}

int main(int argc, char** argv) {
    transport_conserves_goods();
    edges_respect_capacity();
    provenance_of_finished_divisions();
    depots_limit_and_range();
    cancel_work_returns_what_it_took();
    cancel_raising_returns_what_it_took();
    raising_needs_own_ground();
    a_zone_holds_four();
    madrid_has_three_lines();
    losing_a_zone();
    research_takes_the_stated_weeks();
    forecast_is_pure_and_accurate();
    save_load_round_trip();
    illegal_attacks_change_nothing();
    load_rejects_impossible_values();
    laws_wait_three_weeks();
    support_target_is_the_sum_of_its_parts();
    pausing_frees_workers();
    purchases_cost_take_time_and_may_be_lost();
    exports_turn_stock_into_funds();
    trains_stay_within_their_locomotives();
    without_coal_half_the_trains_stop();
    coal_yards_and_foundries();
    flak_stops_most_bombs();
    dilemmas();
    standing_orders();
    attack_plans();
    paid_operations();
    a_map_with_several_networks_and_stations_is_read(); the_big_map_is_sound(); reviewed_defects(); incidents_say_what_was_lost(); trucks_feed_the_divisions(); both_languages(); names_are_kept_in_english();
    no_support_loses_the_war();
    save_keeps_the_home_front();
    units_keep_size_number_and_origin();
    days_of_supply_follow_the_rules();
    for (int i = 1; i < argc; ++i) old_save_loads(argv[i]);
    std::printf(failures ? "%d CHECK failure(s)\n" : "all rules hold\n", failures);
    return failures ? 1 : 0;
}
