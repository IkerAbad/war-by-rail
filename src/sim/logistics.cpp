// The player's industry: factories, stock with provenance, trains, depots,
// building works and divisions raised from real shipments.
#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace syl {

namespace {
constexpr double kEps = .05;
constexpr GoodAmount kFromOutside[4] = {{kIron, 4}, {kChem, 2}, {kSteel, 1}, {kCoal, 5}};  // the steel lets you repair after losing the only foundry
constexpr double kTruckWork = .45, kTrucksPerHop = 4;     // wagon-sections a week per truck; trucks to serve a division one zone away
constexpr double kEngineWork = 25, kCoalPerWork = 1 / 60.;  // wagon-sections a week per locomotive; coal per wagon-section
bool keeps_origin(Good g) { return !is_bulk(g); }
double replaced(Good g) { return g == kRecruits ? 1 : .6; }  // part of the weapons is saved when men fall
bool converts(const Site& s) { return s.kind == kArmsPlant || kBuildingInfo[s.kind].recipe.in[0].good != kNoGood; }
}  // namespace

// --- stock -----------------------------------------------------------------
void Game::put(int z, Good g, double q, Origin from) { if (q > 0) merge(log.stock[z][g], keeps_origin(g) ? from : 0, q); }

Lots Game::take(int z, Good g, double q) {
    Lots& s = log.stock[z][g]; Lots r;
    if (s.empty()) return r;
    q = std::min(q, total(s));
    // named origins first, the biggest lot first; the anonymous initial reserve goes last
    std::vector<std::pair<Origin, double>> by; by.reserve(s.size());
    for (const Lot& l : s) by.push_back({l.from, l.qty});
    std::stable_sort(by.begin(), by.end(), [](auto& a, auto& b) { return (a.first == 0) != (b.first == 0) ? b.first == 0 : a.second > b.second; });
    for (auto& [from, have] : by) {
        if (q <= 1e-9) break;
        const double x = std::min(have, q);
        r.push_back({from, x}); q -= x;
        for (Lot& l : s) if (l.from == from) l.qty -= x;
    }
    std::erase_if(s, [](const Lot& l) { return l.qty < 1e-6; });
    return r;
}

// --- buildings -------------------------------------------------------------
Site& Game::add_site(Building k, int z, int level) {
    Site s; s.id = ++log.last_id; s.kind = k; s.zone = z; s.level = level;
    if (k == kArmsPlant) s.product = kRifles, s.automatic = true;
    log.sites.push_back(s);
    return log.sites.back();
}
const Site* Game::site(int id) const { for (const Site& s : log.sites) if (s.id == id) return &s; return nullptr; }
std::string Game::site_name(const Site& s) const { return std::string(kBuildingInfo[s.kind].name) + " at "_t + std::string(map().zones[s.zone].name); }
std::string Game::origin_name(Origin o) const {
    if (!o) return "Initial reserves"_t;
    if (o < 0) return std::string(map().zones[-o - 1].name);
    const Site* s = site(o);
    return s ? site_name(*s) : "Unknown"_t;
}
Recipe Game::recipe(const Site& s) const { return s.kind == kArmsPlant ? arms_recipe(s.product) : kBuildingInfo[s.kind].recipe; }
double Game::level_factor(const Site& s) const { return (s.level == 1 ? 1 : s.level == 2 ? 1.8 : 2.6) * (1 - s.harm); }
double Game::tech_factor(const Site& s) const {
    double m = mine(kNightShift) ? 1.2 : 1;
    if (s.kind == kFoundry && mine(kNewFurnaces)) m *= 1.4;
    if (s.kind == kAmmoPlant && mine(kSerialAmmo)) m *= 1.4;
    if (s.kind == kArmsPlant && mine(kAssembly)) m *= 1.5;
    if (const Terrain t = map().zones[s.zone].terrain; s.kind == kCoalYard && (t == kForest || t == kSierra)) m *= 1.5;
    return m * effect(kHours) * labour() * zeal();
}
double Game::capacity(const Site& s) const {
    if (s.kind == kOffice) return map().zones[s.zone].people * level_factor(s) * effect(kDraft) * std::clamp(home.support / 60, .4, 1.3);
    if (s.kind == kRailShop) return .5 * level_factor(s) * labour() * zeal();
    if (s.kind == kHospital) return 6 * level_factor(s);
    const Recipe r = recipe(s);
    return r.out.good == kNoGood ? 0 : r.out.qty * level_factor(s) * tech_factor(s);
}

void Game::produce() {
    log.out.assign(log.sites.size(), {});
    for (std::size_t i = 0; i < log.sites.size(); ++i) {
        Site& s = log.sites[i]; Output& o = log.out[i];
        if (!works_here(s)) continue;
        if (s.kind == kArrivals) { for (const GoodAmount& a : kFromOutside) put(s.zone, a.good, a.qty); o.active = true; continue; }
        if (s.kind == kOffice) {
            const double m = capacity(s), q = std::min(m, std::max(0., kMaxZonePower - stock(s.zone, kRecruits)));
            put(s.zone, kRecruits, q, origin_zone(s.zone)); s.made += q; home.enlisted += q; o = {kRecruits, q, m, kNoGood, false, true}; continue;
        }
        if (s.kind == kHospital) {
            const double m = capacity(s), q = std::min(log.wounded * .5, m);
            log.wounded = std::max(0., log.wounded - q * 2);
            put(s.zone, kRecruits, q, s.id); s.made += q; o = {kRecruits, q, m, kNoGood, false, true}; continue;
        }
        if (s.kind == kRailShop) { log.engines += capacity(s); s.made += capacity(s); o.active = true; continue; }
        const Recipe r = recipe(s);
        if (r.out.good == kNoGood) continue;
        const double level = level_factor(s), cap = capacity(s);
        double f = 1; Good missing = kNoGood; bool full = false;
        for (const GoodAmount& a : r.in) if (a.good != kNoGood) { const double x = stock(s.zone, a.good) / (a.qty * level); if (x < f) f = x, missing = a.good; }
        const double room = (kMaxZonePower - stock(s.zone, r.out.good)) / cap;
        if (room < f) f = std::max(0., room), full = true;
        for (const GoodAmount& a : r.in) if (a.good != kNoGood) take(s.zone, a.good, a.qty * level * f);
        const double q = cap * f;
        put(s.zone, r.out.good, q, s.id); s.made += q;
        o = {r.out.good, q, cap, f < .98 && !full ? missing : kNoGood, f < .98 && full, true};
    }
}

// --- depots ----------------------------------------------------------------
static double care_share(const Unit& u) { return u.care == kSaving ? .6 : 1; }
double quiet_ammo(const Unit& u, bool front) { return (front ? kFrontAmmo : kRearAmmo) * care_share(u); }
double quiet_food(const Unit& u) { return kWeekFood * care_share(u); }
int quiet_days(const Unit& u, bool front) { return int(std::max(0., u.ammo - kDry) / quiet_ammo(u, front) * 7 + 1e-6); }
int food_days(const Unit& u) { return int(std::max(0., u.food - kStarved) / quiet_food(u) * 7 + 1e-6); }

double Game::food_need(const Unit& u) const { return stats(u.mix).men / 450.; }
double Game::ammo_need(const Unit& u) const { return stats(u.mix).ammo; }

std::map<int, int> Game::assign_depots(std::map<int, int>* hops) const {
    std::map<int, int> A; std::map<int, int> room;
    for (const Site& s : log.sites) if (s.kind == kDepot && works_here(s)) room[s.id] = std::max(1, int(5 * s.level * (1 - s.harm) + .5));
    std::vector<const Unit*> U;
    for (const Unit& u : units) if (u.side == player) U.push_back(&u);
    std::stable_sort(U.begin(), U.end(), [&](auto a, auto b) { if (a->care != b->care) return a->care < b->care; const bool x = front(a->zone), y = front(b->zone); return x != y ? x : a->id < b->id; });
    const int range = depot_range();
    for (const Unit* u : U) {
        std::array<int, kZones> d; d.fill(-1); d[u->zone] = 0;
        std::vector<int> q{u->zone}; int found = 0, far = 0; bool busy = false;
        for (std::size_t i = 0; i < q.size() && !found; ++i) {
            for (const Site& s : log.sites) if (s.kind == kDepot && s.zone == q[i] && works_here(s)) { if (room[s.id] > 0) { found = s.id; far = d[q[i]]; break; } busy = true; }
            if (found || d[q[i]] >= range) continue;
            for (const Neighbour& n : map().next[q[i]]) if (d[n.zone] < 0 && owns(n.zone, player)) { d[n.zone] = d[q[i]] + 1; q.push_back(n.zone); }
        }
        if (found) { room[found]--; if (hops) (*hops)[u->id] = far; }
        A[u->id] = found ? found : busy ? kDepotFull : kDepotFar;
    }
    return A;
}

// --- trains ----------------------------------------------------------------
double Game::edge_capacity(int e) const {
    const int n = log.rail[e];
    return (n ? 20 * n * (mine(kSleepers) ? 1.5 : 1) : mine(kMotor) ? 12 : 5) * (1 - log.harm[std::size_t(e)]);
}

// Cheapest path from `from` to the nearest zone where ok(zone); returns it with the source first.
template <class Ok, class Free> std::vector<int> Game::route(int from, Ok ok, Free free) const {
    std::array<int, kZones> dist, prev; dist.fill(std::numeric_limits<int>::max()); prev.fill(-1);
    std::array<bool, kZones> done{};
    std::vector<int> heap{from}; dist[from] = 0;
    while (!heap.empty()) {
        std::stable_sort(heap.begin(), heap.end(), [&](int a, int b) { return dist[a] < dist[b]; });
        const int k = heap.front(); heap.erase(heap.begin());
        if (done[k]) continue;
        done[k] = true;
        if (k != from && ok(k)) { std::vector<int> p; for (int x = k; x != -1; x = prev[x]) p.push_back(x); return p; }
        for (const Neighbour& n : map().next[k]) {
            if (!owns(n.zone, player) || done[n.zone] || !free(n.edge)) continue;
            const int d = dist[k] + (log.rail[n.edge] ? 1 : 3);
            if (d < dist[n.zone]) { dist[n.zone] = d; prev[n.zone] = k; heap.push_back(n.zone); }
        }
    }
    return {};
}

Transport Game::transport() {
    struct Demand { Priority why; int zone; Good good; double qty; };
    const std::size_t E = map().edges.size();
    Transport T; T.work_max = log.engines * kEngineWork * (log.cold ? .5 : 1); T.road_max = log.trucks * road_share() * kTruckWork; T.depot_of = assign_depots(&T.hops); for (auto& [id, h] : T.hops) T.trucks_wanted += h * kTrucksPerHop; T.used.assign(E, 0); T.stuck.assign(E, 0);
    std::vector<Demand> D;
    auto add = [&](Priority p, int z, Good g, double q) { if (q > .01) D.push_back({p, z, g, q}); };

    // what each depot will hand out
    std::vector<std::pair<int, std::array<double, kGoods>>> depots;
    for (const Unit& u : units) {
        if (u.side != player) continue;
        const int dep = T.depot_of[u.id];
        if (dep <= 0) continue;
        const int z = site(dep)->zone;
        auto it = std::find_if(depots.begin(), depots.end(), [&](auto& x) { return x.first == z; });
        if (it == depots.end()) it = depots.insert(depots.end(), {z, {}});
        const double f = std::min(12., 100 - u.men) / 100;
        auto& d = it->second;
        const double save = u.care == kSaving ? .6 : 1;
        d[kFood] += food_need(u) * ((100 - u.food) / 100 + .5);
        d[kAmmo] += ammo_need(u) * ((100 - u.ammo) / 100 + (front(u.zone) ? .45 : .15)) * save;
        for (const GoodAmount& a : needs(u.mix)) if (keeps_origin(a.good)) d[a.good] += a.qty * f * replaced(a.good);
    }
    for (auto& [z, d] : depots) for (Good g : {kFood, kAmmo, kRecruits, kRifles, kMg, kGuns, kTanks}) add(kFront, z, g, d[g] * 1.1);
    // divisions being raised
    std::array<int, kZones> places = training_places();
    for (const Raising& r : log.raising) {
        if (r.drill >= 0 || !owns(r.zone, player) || places[r.zone]-- <= 0) continue;
        for (const GoodAmount& a : r.need) add(kDivisions, r.zone, a.good, a.qty - total(r.got[a.good]));
    }
    for (int z = 0; z < kZones; ++z) if (owns(z, player)) add(kCities, z, kFood, city_food(z) * 1.15);
    for (const Site& s : log.sites) if (s.kind == kArrivals && works_here(s)) { for (Good g : {kIron, kChem, kGrain}) add(kTrade, s.zone, g, home.exports[g] * 6); break; }
    // raw materials for the factories, with some margin
    for (const Site& s : log.sites) if (works_here(s) && converts(s)) for (const GoodAmount& a : recipe(s).in) if (a.good != kNoGood) add(kIndustry, s.zone, a.good, a.qty * level_factor(s) * 1.6);
    for (std::size_t i = 0; i < log.works.size() && int(i) < crews(); ++i) if (!log.works[i].started) add(kWorks, log.works[i].zone, kSteel, log.works[i].steel);

    std::vector<std::array<double, kGoods>> need(kZones); for (auto& n : need) n.fill(0);
    for (const Demand& d : D) if (d.why != kTrade) need[d.zone][d.good] += d.qty;
    auto spare = [&](int z, Good g) { return std::max(0., stock(z, g) - need[z][g]); };
    auto room = [&](int e) { return edge_capacity(e) - T.used[e]; };
    auto rank = [&](const Demand& d) {
        int p = d.why == kTrade ? kPriorities : -1; for (int i = 0; i < kPriorities; ++i) if (log.order[i] == d.why) p = i;
        return p * 10 + (d.good == kFood ? 0 : d.good == kAmmo ? 1 : d.good == kRecruits ? 2 : 3);
    };
    std::stable_sort(D.begin(), D.end(), [&](const Demand& a, const Demand& b) { return rank(a) < rank(b); });
    std::vector<std::array<double, kGoods>> local(kZones); for (auto& l : local) l.fill(-1);
    for (const Demand& d : D) {
        double& here = local[d.zone][d.good];
        if (here < 0) here = stock(d.zone, d.good);
        double left = d.qty - here; here = std::max(0., here - d.qty);
        bool idle = false, parked = false;                 // out of locomotives, out of trucks
        for (int g = 0; left > kEps && g < 14; ++g) {
            const std::vector<int> p = route(d.zone, [&](int z) { return spare(z, d.good) > kEps; }, [&](int e) { return room(e) > kEps && !(log.rail[e] ? idle : parked); });
            if (p.empty()) break;
            double q = std::min(left, spare(p[0], d.good));
            for (std::size_t i = 1; i < p.size(); ++i) q = std::min(q, room(map().edge(p[i - 1], p[i])));
            int rails = 0; for (std::size_t i = 1; i < p.size(); ++i) rails += log.rail[map().edge(p[i - 1], p[i])] > 0;
            if (rails) { const double most = (T.work_max - T.work) / rails; if (most <= kEps) { idle = true; continue; } q = std::min(q, most); }  // no locomotives left: try the roads
            const int roads = int(p.size()) - 1 - rails;
            if (roads) { const double most = (T.road_max - T.road) / roads; if (most <= kEps) { parked = true; continue; } q = std::min(q, most); }
            if (rails) T.work += q * rails;
            T.road += q * roads;
            for (const Lot& l : take(p[0], d.good, q)) put(d.zone, d.good, l.qty, l.from);
            for (std::size_t i = 1; i < p.size(); ++i) T.used[map().edge(p[i - 1], p[i])] += q;
            T.sent.push_back({d.good, q, p, d.why}); left -= q;
        }
        if (left > .3 && parked) { T.no_truck += left; T.missing[d.good].qty += left; }
        else if (left > .3 && idle) { T.no_engine += left; T.missing[d.good].qty += left; }
        else if (left > .3) {
            const std::vector<int> p = route(d.zone, [&](int z) { return spare(z, d.good) > kEps; }, [](int) { return true; });
            for (std::size_t i = 1; i < p.size(); ++i) { const int e = map().edge(p[i - 1], p[i]); if (room(e) <= kEps) T.stuck[e] += left; }
            T.missing[d.good].qty += left;
            if (!p.empty()) T.missing[d.good].blocked += left;
        }
    }
    return T;
}

void Game::supply(const Transport& T) {
    std::vector<Unit*> U;
    for (Unit& u : units) if (u.side == player) U.push_back(&u);
    std::stable_sort(U.begin(), U.end(), [&](auto a, auto b) { const bool x = front(a->zone), y = front(b->zone); if (a->care != b->care) return a->care < b->care; return x != y ? x : a->ammo < b->ammo; });
    for (Unit* u : U) { u->ammo = std::max(0., u->ammo - quiet_ammo(*u, front(u->zone))); u->food = std::max(0., u->food - quiet_food(*u)); }
    const double trucks = log.trucks * (1 - road_share()), served = T.trucks_wanted > trucks ? trucks / T.trucks_wanted : 1;
    for (Unit* u : U) {
        const auto hop = T.hops.find(u->id); const double reach = hop != T.hops.end() && hop->second > 0 ? served : 1;
        auto it = T.depot_of.find(u->id); u->depot = it == T.depot_of.end() ? int(kDepotFar) : it->second;
        const Site* s = u->depot > 0 ? site(u->depot) : nullptr;
        if (!s || !works_here(*s)) continue;
        const int z = s->zone;
        auto fill = [&](Good g, double cap, double& v) { if (cap) v = std::min(100., v + total(take(z, g, (100 - v) / 100 * cap * reach)) / cap * 100); };
        fill(kFood, food_need(*u), u->food); fill(kAmmo, ammo_need(*u), u->ammo);
        if (u->men < 100 && u->food >= 20) {
            const std::vector<GoodAmount> need = needs(u->mix);
            double x = std::min(12., 100 - u->men) * reach;
            for (const GoodAmount& a : need) if (keeps_origin(a.good)) x = std::min(x, stock(z, a.good) / (a.qty * replaced(a.good)) * 100);
            if (x > 0) {
                for (const GoodAmount& a : need) if (keeps_origin(a.good)) {
                    const Lots got = take(z, a.good, a.qty * replaced(a.good) * x / 100);
                    if (u->from) for (const Lot& l : got) merge((*u->from)[a.good], l.from, l.qty);
                }
                u->men += x;
            }
        }
    }
    for (Unit* u : U) {
        if (u->food < kStarved) u->morale = std::max(5., u->morale - 12);
        else u->morale = std::min(100., u->morale + (front(u->zone) ? 7 : 14) * (u->depot > 0 ? 1 : .4) * (mine(kVeteranStaff) ? 1.5 : 1) * zeal());
        u->ready = true;
    }
}

// Trains burn coal from any store; without it the locomotives run on firewood and half of them stay idle next week.
void Game::burn_coal(double work) { const double want = work * kCoalPerWork; log.cold = want > .5 && take_any(kCoal, want) < want * .6; }

// --- works -----------------------------------------------------------------
int Game::slots_used(int z) const {
    int n = 0;
    for (const Site& s : log.sites) n += s.zone == z;
    for (const Work& w : log.works) n += w.job == Job::kBuild && w.zone == z;
    return n;
}
std::string Game::why_not(Building k, int z) const {
    const BuildingInfo& b = kBuildingInfo[k];
    if (b.fixed || !owns(z, player)) return "Only in your territory."_t;
    if (b.tech != kNoTech && !mine(b.tech)) return "Not researched yet: "_t + std::string(kPlayerTech[b.tech].name);
    if (b.site != kNoGood && map().zones[z].site != b.site) return "There is no deposit"_t;
    if (const Terrain t = map().zones[z].terrain; k == kCoalYard && (t == kCity || t == kSuburb)) return "There is no firewood in the city"_t;
    if (slots_used(z) >= map().zones[z].slots) return "No room left"_t;
    if (k == kDepot || k == kOffice || k == kHospital || k == kFlak) {
        const bool there = std::any_of(log.sites.begin(), log.sites.end(), [&](const Site& s) { return s.zone == z && s.kind == k; }) ||
                           std::any_of(log.works.begin(), log.works.end(), [&](const Work& w) { return w.zone == z && w.kind == k; });
        if (there) return "There is one already: upgrade it"_t;
    }
    return {};
}
bool Game::in_works(Job j, int target) const { return std::any_of(log.works.begin(), log.works.end(), [&](const Work& w) { return w.job == j && w.target == target; }); }
const Work* Game::add_work(Work w) {
    w.id = ++log.last_id; w.weeks = w.left = build_weeks(w.weeks);
    auto at = log.works.end();                             // repairs jump the queue, behind the works under way, which do_works keeps first
    if (w.job == Job::kRepair || w.job == Job::kMend) at = std::find_if(log.works.begin(), log.works.end(), [](const Work& x) { return !x.started && x.job != Job::kRepair && x.job != Job::kMend; });
    return &*log.works.insert(at, std::move(w));
}
const Work* Game::build(Building k, int z) {
    if (!can_build(k, z)) return nullptr;
    const BuildingInfo& b = kBuildingInfo[k];
    Work w; w.job = Job::kBuild; w.kind = k; w.zone = z; w.steel = b.steel; w.weeks = b.weeks; w.name = std::string(b.name) + " in "_t + std::string(map().zones[z].name);
    return add_work(std::move(w));
}
const Work* Game::upgrade(int id) {
    const Site* s = site(id);
    if (!s || s->level >= 3 || s->broken || s->harm > 0 || !owns(s->zone, player) || in_works(Job::kUpgrade, id) || kBuildingInfo[s->kind].fixed) return nullptr;
    Work w; w.job = Job::kUpgrade; w.target = id; w.zone = s->zone; w.steel = kBuildingInfo[s->kind].steel + s->level; w.weeks = 1 + s->level; w.name = "Expand "_t + site_name(*s);
    return add_work(std::move(w));
}
const Work* Game::repair(int id) {
    const Site* s = site(id);
    if (!s || (!s->broken && s->harm <= 0) || !owns(s->zone, player) || in_works(Job::kRepair, id)) return nullptr;
    Work w; w.job = Job::kRepair; w.target = id; w.zone = s->zone; w.steel = repair_steel(*s); w.weeks = 1; w.name = "Repair "_t + site_name(*s);
    return add_work(std::move(w));
}
const Work* Game::lay_rail(int a, int b) {
    const int e = map().edge(a, b);
    if (e < 0 || log.rail[e] >= 3 || !owns(a, player) || !owns(b, player) || in_works(Job::kRail, e)) return nullptr;
    const bool steel = !route(a, [&](int z) { return stock(z, kSteel) > 0; }, [](int) { return true; }).empty();
    Work w; w.job = Job::kRail; w.target = e; w.zone = steel ? a : b; w.steel = 4 + log.rail[e]; w.weeks = 2 + map().edges[e].river;
    w.name = std::string(log.rail[e] ? "Expand"_t : "Lay"_t) + " railway "_t + std::string(map().zones[a].name) + "–" + std::string(map().zones[b].name);
    return add_work(std::move(w));
}
const Work* Game::mend(int e) {
    if (e < 0 || e >= int(map().edges.size()) || log.harm[std::size_t(e)] <= 0 || in_works(Job::kMend, e)) return nullptr;
    const EdgeInfo& i = map().edges[std::size_t(e)];
    if (!owns(i.a, player) || !owns(i.b, player)) return nullptr;
    Work w; w.job = Job::kMend; w.target = e; w.zone = stock(i.a, kSteel) >= stock(i.b, kSteel) ? i.a : i.b; w.steel = log.rail[e] ? 1 : 0; w.weeks = 1;
    w.name = "Repair "_t + (log.rail[e] ? "the railway "_t : "the road "_t) + std::string(map().zones[i.a].name) + "–" + std::string(map().zones[i.b].name);
    return add_work(std::move(w));
}
int Game::repair_all() {
    int n = 0; std::vector<int> ids; for (const Site& s : log.sites) ids.push_back(s.id);
    for (int id : ids) n += repair(id) != nullptr;
    for (std::size_t e = 0; e < log.harm.size(); ++e) n += mend(int(e)) != nullptr;
    return n;
}
bool Game::set_truck_share(int s) { if (over || s < 0 || s > 2) return false; log.truck_share = std::int8_t(s); return true; }
void Game::cancel_work(int id) {
    for (const Work& w : log.works) if (w.id == id && w.started) put(w.zone, kSteel, w.steel);
    std::erase_if(log.works, [&](const Work& w) { return w.id == id; });
}
void Game::set_product(int id, Good g) {
    Site* s = site(id);
    if (!over && s && s->kind == kArmsPlant && g >= kRifles && g <= kTanks && (g != kTanks || mine(kTankTech))) s->product = g, s->automatic = false;
}
void Game::set_automatic(int id) { if (Site* s = site(id); s && s->kind == kArmsPlant) { s->automatic = true; choose_products(); } }
// Automatic arms plants make what will hold back the divisions being raised for longest;
// with nothing ordered, whatever there is least of compared with a standard division.
void Game::choose_products() {
    constexpr Good arms[] = {kRifles, kMg, kGuns, kTanks};
    std::array<double, kGoods> lack{}; bool ordered = false;
    for (const Raising& r : log.raising) if (r.drill < 0) { ordered = true; for (const GoodAmount& a : r.need) lack[a.good] += a.qty - total(r.got[a.good]); }
    if (!ordered) for (const GoodAmount& a : needs(sides[player].designs[0].mix())) lack[a.good] += a.qty;
    for (Good g : arms) for (int z = 0; z < kZones; ++z) if (owns(z, player)) lack[g] -= stock(z, g);
    for (Site& s : log.sites) {
        if (!s.automatic || !works_here(s)) continue;
        Good best = kRifles; double weeks = 0;
        for (Good g : arms) { if (g == kTanks && !mine(kTankTech)) continue; const double w = lack[g] / arms_recipe(g).out.qty; if (w > weeks + 1e-9) weeks = w, best = g; }
        s.product = best; lack[best] -= capacity(s);         // a second plant looks at what is left
    }
}
void Game::do_works() {
    std::erase_if(log.works, [&](const Work& w) {
        if (!owns(w.zone, player)) return true;
        if (w.job != Job::kRail && w.job != Job::kMend) return false;
        const EdgeInfo& e = map().edges[w.target];
        return !owns(e.a, player) || !owns(e.b, player);
    });
    std::vector<int> done;
    for (std::size_t i = 0; i < log.works.size() && int(i) < crews(); ++i) {
        Work& w = log.works[i];
        if (!w.started) { if (stock(w.zone, kSteel) < w.steel - kEps) continue; w.steel = total(take(w.zone, kSteel, w.steel)); w.started = true; }
        if (--w.left > 0) continue;
        done.push_back(w.id);
        if (w.job == Job::kBuild) add_site(w.kind, w.zone);
        else if (w.job == Job::kRail) log.rail[w.target]++;
        else if (w.job == Job::kMend) log.harm[std::size_t(w.target)] = 0;
        else if (Site* s = site(w.target)) { if (w.job == Job::kRepair) s->broken = false, s->harm = 0; else s->level++; }
        news.push_back("Work finished: "_t + w.name + ".");
    }
    std::erase_if(log.works, [&](const Work& w) { return std::find(done.begin(), done.end(), w.id) != done.end(); });
    std::stable_partition(log.works.begin(), log.works.end(), [](const Work& w) { return w.started; });  // a crew never leaves a work half done
    log.out.resize(log.sites.size());
}

// --- raising divisions -----------------------------------------------------
bool Game::blocked(Side s, const Mix& m) const { return std::any_of(m.begin(), m.end(), [&](auto& x) { const Tech t = kBattalionInfo[x.first].tech; return t != kNoTech && !has(s, t); }); }
bool Game::raise(const Template& t, int z) {
    const Mix m = t.mix();
    if (over || !m.n || blocked(player, m) || z < 0 || z >= kZones || !training_places()[z]) return false;
    const int n = ++sides[player].raised;
    Raising r; r.id = ++log.last_id; r.name = nth_division(n); r.formation = {Echelon::kDivision, n}; r.design = t.name; r.mix = m; r.need = needs(m); r.zone = z; r.since = week;
    log.raising.push_back(std::move(r));
    choose_products();
    return true;
}
void Game::cancel_raising(int id) {
    for (const Raising& r : log.raising) if (r.id == id) for (int g = 0; g < kGoods; ++g) for (const Lot& l : r.got[g]) put(r.zone, Good(g), l.qty, l.from);
    std::erase_if(log.raising, [&](const Raising& r) { return r.id == id; });
    choose_products();
}
std::array<int, kZones> Game::training_places() const {
    std::array<int, kZones> p{};
    for (const Site& s : log.sites) if (s.kind == kTraining && works_here(s)) p[s.zone] += s.level;
    return p;
}
// Gives the goods waiting at the training centres to the divisions being raised there.
void Game::collect(std::array<int, kZones> places) {
    for (Raising& r : log.raising) if (owns(r.zone, player) && places[r.zone]-- > 0 && r.drill < 0) for (const GoodAmount& a : r.need)
        if (const double f = a.qty - total(r.got[a.good]); f > kEps) for (const Lot& l : take(r.zone, a.good, f)) merge(r.got[a.good], l.from, l.qty);
}
void Game::drill() {
    std::array<int, kZones> places = training_places();
    collect(places);
    std::vector<int> gone;
    for (Raising& r : log.raising) {
        if (!owns(r.zone, player)) { gone.push_back(r.id); news.push_back("We lose the "_t + name_of(r.name) + ": its training centre has fallen."_t); continue; }
        if (places[r.zone]-- <= 0) continue;
        if (r.drill < 0) {
            if (std::all_of(r.need.begin(), r.need.end(), [&](const GoodAmount& a) { return a.qty - total(r.got[a.good]) <= .1; })) { r.drill = int(effect(kTrainingLaw)); r.course = home.law[kTrainingLaw]; news.push_back(name_of(r.name) + " has everything it needs and starts training: "_t + std::to_string(r.drill) + (r.drill == 1 ? " week."_t : " weeks."_t)); }
            continue;
        }
        if (r.drill > 0) r.drill--;
        if (r.drill > 0) continue;
        int z = stacked(r.zone) < kStack ? r.zone : -1;
        if (z < 0) for (const Neighbour& n : map().next[r.zone]) if (owns(n.zone, player) && stacked(n.zone) < kStack) { z = n.zone; break; }
        if (z < 0) continue;
        gone.push_back(r.id);
        // named after the town that gave most recruits
        const Lot* most = nullptr;
        for (const Lot& l : r.got[kRecruits]) if (l.from < 0 && (!most || l.qty > most->qty)) most = &l;
        const std::string name = r.name + (most ? " «" + origin_name(most->from) + "»" : "");
        Unit& u = add_unit(player, name, r.mix, z);
        u.formation = r.formation;
        u.ammo = 40; u.food = 60; u.morale = r.course == 0 ? 55 : r.course == 2 ? 90 : 75; u.xp = r.course == 2 ? 1.5 : 0; u.from = r.got;
        u.history = {{r.since, "Ordered in "_t + std::string(map().zones[r.zone].name)}, {week, "Formed and ready"_t}};
        news.push_back(name_of(name) + " is ready in "_t + std::string(map().zones[z].name) + ".");
    }
    std::erase_if(log.raising, [&](const Raising& r) { return std::find(gone.begin(), gone.end(), r.id) != gone.end(); });
}

// --- forecast --------------------------------------------------------------
// What would happen if the week ended now, without touching anything.
Forecast Game::forecast() const {
    Game g; g.week = week; g.player = player; g.units = units; g.zones = zones; g.sides = sides; g.log = log; g.home = home;
    Forecast f;
    g.produce(); f.out = g.log.out; f.stock = g.log.stock;
    g.do_works(); f.t = g.transport();
    f.capacity.resize(map().edges.size());
    for (std::size_t e = 0; e < f.capacity.size(); ++e) f.capacity[e] = g.edge_capacity(int(e));
    f.sites = std::move(g.log.sites);
    return f;
}
Balance Game::balance(const Forecast& f) const {
    Balance B{};
    for (int z = 0; z < kZones; ++z) if (owns(z, player)) for (int g = 0; g < kGoods; ++g) B[g].have += stock(z, Good(g));
    for (std::size_t i = 0; i < log.sites.size(); ++i) {
        const Site& s = log.sites[i]; const Output& o = f.out[i];
        if (!works_here(s)) continue;
        if (s.kind == kArrivals) { for (const GoodAmount& a : kFromOutside) B[a.good].in += a.qty; continue; }
        if (o.good == kNoGood) continue;
        B[o.good].in += o.qty;
        if (converts(s)) for (const GoodAmount& a : recipe(s).in) if (a.good != kNoGood) B[a.good].out += a.qty * level_factor(s);
    }
    for (const Unit& u : units) if (u.side == player) { const double k = u.care == kSaving ? .6 : 1; B[kFood].out += food_need(u) * .24 * k; B[kAmmo].out += ammo_need(u) * (front(u.zone) ? .2 : .03) * k; }
    for (int z = 0; z < kZones; ++z) if (owns(z, player)) B[kFood].out += city_food(z);
    if (gate_open()) for (Good g : {kIron, kChem, kGrain}) B[g].out += home.exports[g] * 6;
    B[kCoal].out += f.t.work * kCoalPerWork;
    return B;
}

}  // namespace syl
