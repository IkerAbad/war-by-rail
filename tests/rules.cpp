// Player-visible rules of the core, one small focused case each.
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
    std::array<double, kGoods> banked{}; int shipments = 0;
    const auto before = everything(g);
    for (int w = 0; w < 5; ++w) {
        disarm_enemy(g);
        g.end_week();
        shipments += int(g.last.sent.size());
        for (const Unit& u : g.units) if (u.side == g.player && u.from) for (int k = 0; k < kGoods; ++k) banked[k] += total((*u.from)[k]);
        remove_player_units(g);
        const auto now = everything(g);
        for (int k = 0; k < kGoods; ++k) CHECK(std::abs(now[k] + banked[k] - before[k]) < 1e-4);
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
                if (!u.from || u.history.empty() || u.history.back().week != g.week - 1 || u.history.back().text != "Formada y lista") continue;
                ++finished;
                const auto need = needs(u.mix);
                for (const GoodAmount& a : need) CHECK(std::abs(total((*u.from)[a.good]) - a.qty) <= .1 + 1e-9);   // the core tolerates .1
                for (int k = 0; k < kGoods; ++k) for (const Lot& l : (*u.from)[k]) {
                    CHECK(l.qty > 0);
                    CHECK(!g.origin_name(l.from).empty()); CHECK(g.origin_name(l.from) != "Desconocido");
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

int main() {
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
    std::printf(failures ? "%d CHECK failure(s)\n" : "all rules hold\n", failures);
    return failures ? 1 : 0;
}
