#include "engine.hpp"
#include <algorithm>
#include <queue>
#include <utility>

namespace war {
namespace {
constexpr std::size_t z(std::int64_t i) { return std::size_t(i); }
constexpr int kOpposite[6] = {3, 4, 5, 0, 1, 2};
bool fights(Holder s) { return s == Holder::kRepublic || s == Holder::kNational; }
bool before(const Break& x, const std::pair<int, int>& v) { return std::pair{int(x.link), int(x.net)} < v; }
template <class T> std::vector<T*> by_priority(std::vector<T>& v) {
    std::vector<T*> o; for (T& x : v) o.push_back(&x);
    std::sort(o.begin(), o.end(), [](const T* a, const T* b) { return a->priority != b->priority ? a->priority < b->priority : a->id < b->id; });
    return o;
}
}  // namespace

Engine::Engine(const HexMap& map) : map_(map), cost_(z(map.hexes())), from_(z(map.hexes())), stamp_(z(map.hexes())), used_(z(map.hexes()) * 6 * z(map.nets())), stands_(z(map.hexes()) * 2) {}

// --- the network ----------------------------------------------------------------------
int Engine::link(int hex, int side) const {
    if (hex < 0 || hex >= map_.hexes() || side < 0 || side > 5) return -1;
    const int other = map_.next(hex, side); if (other < 0) return -1;
    return side == 0 || side == 4 || side == 5 ? hex * 6 + side : other * 6 + kOpposite[side];
}
int Engine::link_between(int a, int b) const { for (int d = 0; d < 6; ++d) if (map_.next(a, d) == b) return link(a, d); return -1; }
int minutes_to(const HexMap& map, int hex) {
    switch (map.land[z(hex)]) { case syl::Land::kHills: return 15; case syl::Land::kMountain: return 20; case syl::Land::kPeaks: return 24; default: return 12; }
}
int Engine::minutes(const std::vector<std::int32_t>& path, std::size_t from) const { int t = 0; for (std::size_t i = from; i + 1 < path.size(); ++i) t += minutes(path[i], path[i + 1]); return t; }
bool Engine::open(const World& w, int a, int b, Holder side, int net) const {
    if (w.holder[z(a)] != side || w.holder[z(b)] != side) return false;
    const int l = link_between(a, b);
    const auto i = std::lower_bound(w.breaks.begin(), w.breaks.end(), std::pair{l, net}, before);
    return l >= 0 && (i == w.breaks.end() || i->link != l || i->net != net);
}
std::vector<std::int32_t> Engine::way(const World& w, int a, int b, Holder side, bool mended, int net) {
    a = map_.yard(a, net); b = map_.yard(b, net);
    if (a < 0 || b < 0 || w.holder[z(a)] != side || w.holder[z(b)] != side) return {};
    const auto& line = map_.line(net);
    ++search_; using Node = std::pair<int, int>;            // minutes so far plus the least still needed, hexagon
    std::priority_queue<Node, std::vector<Node>, std::greater<>> q;
    auto least = [&](int h) { return map_.distance(h, b) * 12; };
    cost_[z(a)] = 0; from_[z(a)] = a; stamp_[z(a)] = search_; q.push({least(a), a});
    while (!q.empty()) {
        const auto [f, h] = q.top(); q.pop();
        if (h == b) break;
        if (f > cost_[z(h)] + least(h)) continue;
        for (int d = 0; d < 6; ++d) {
            if (!(line[z(h)] >> d & 1)) continue;
            const int n = map_.next(h, d); if (n < 0 || !(mended ? w.holder[z(n)] == side : open(w, h, n, side, net))) continue;
            const int c = cost_[z(h)] + minutes(h, n);
            if (stamp_[z(n)] == search_ && cost_[z(n)] <= c) continue;
            stamp_[z(n)] = search_; cost_[z(n)] = c; from_[z(n)] = h; q.push({c + least(n), n});
        }
    }
    if (stamp_[z(b)] != search_) return {};
    std::vector<std::int32_t> p{b}; while (p.back() != a) p.push_back(from_[z(p.back())]);
    std::reverse(p.begin(), p.end());
    return p;
}

// --- marching -------------------------------------------------------------------------
namespace {
constexpr int kStep[] = {0, 60, 80, 120, 180, 60, 90};      // by syl::Land, for foot on the next 4 km
int pace(Arm a, int minutes) { return a == Arm::kArmor || a == Arm::kTransport ? minutes / 2 : a == Arm::kCavalry ? minutes * 2 / 3 : minutes; }
int camp(Holder s) { return s == Holder::kRepublic ? 0 : 1; }
}  // namespace
int march_minutes(const HexMap& map, Arm arm, int from, int to) {
    int m = kStep[z(int(map.land[z(to)]))];
    for (int d = 0; d < 6; ++d) if (map.next(from, d) == to) { if ((map.river[z(from)] >> d & 1) && !(map.road[z(from)] >> d & 1)) m += 60; break; }
    return pace(arm, m);
}
void Engine::muster(const World& w) {
    for (int i : mustered_) stands_[z(i)] = 0;
    mustered_.clear();
    for (const Unit& u : w.units) if (u.hex >= 0) { const int i = u.hex * 2 + camp(u.side); if (!stands_[z(i)]++) mustered_.push_back(i); }
}
bool Engine::may_enter(const World& w, Holder side, int hex, bool last) const {
    return map_.land[z(hex)] != syl::Land::kSea && w.holder[z(hex)] != Holder::kNeutral && !stands_[z(hex * 2 + 1 - camp(side))] && (last || w.holder[z(hex)] == side);
}
std::vector<std::int32_t> Engine::march_way(const World& w, const Unit& u, int to) { muster(w); return route(w, u, to); }
std::vector<std::int32_t> Engine::route(const World& w, const Unit& u, int to) {
    const int a = u.hex;
    if (a < 0 || to < 0 || to >= map_.hexes() || a == to || !may_enter(w, u.side, to, true)) return {};
    ++search_; using Node = std::pair<int, int>;            // minutes so far plus the least still needed, hexagon
    std::priority_queue<Node, std::vector<Node>, std::greater<>> q;
    const int fastest = pace(u.arm, kStep[int(syl::Land::kPlain)]);
    auto least = [&](int h) { return map_.distance(h, to) * fastest; };
    cost_[z(a)] = 0; from_[z(a)] = a; stamp_[z(a)] = search_; q.push({least(a), a});
    while (!q.empty()) {
        const auto [f, h] = q.top(); q.pop();
        if (h == to) break;
        if (f > cost_[z(h)] + least(h)) continue;
        for (int d = 0; d < 6; ++d) {
            const int n = map_.next(h, d); if (n < 0 || !may_enter(w, u.side, n, n == to)) continue;
            const int c = cost_[z(h)] + march_minutes(map_, u.arm, h, n);
            if (stamp_[z(n)] == search_ && cost_[z(n)] <= c) continue;
            stamp_[z(n)] = search_; cost_[z(n)] = c; from_[z(n)] = h; q.push({c + least(n), n});
        }
    }
    if (stamp_[z(to)] != search_) return {};
    std::vector<std::int32_t> p; for (int h = to; h != a; h = from_[z(h)]) p.push_back(h);
    std::reverse(p.begin(), p.end());
    return p;
}

// --- orders -----------------------------------------------------------------------------
Refusal Engine::give(World& w, Holder side, const Order& order) {
    if (!fights(side)) return Refusal::kNotYours;
    auto mine = [&](int id, Service*& s) { s = find(w.services, id); if (!s) return Refusal::kUnknown; const Depot* d = find(w.depots, s->from); return d && d->side == side ? Refusal::kNone : Refusal::kNotYours; };
    if (const auto* o = std::get_if<AddService>(&order)) {
        const Depot *a = find(w.depots, o->from), *b = find(w.depots, o->to);
        if (!a || !b || a == b) return Refusal::kUnknown;
        if (a->side != side || b->side != side) return Refusal::kNotYours;
        for (auto k : o->load) if (k < 0 || k > kTrainLoad) return Refusal::kTooHeavy;
        if (total(o->load) > kTrainLoad) return Refusal::kTooHeavy;
        if (total(o->load) == 0) return Refusal::kNothing;
        if (o->every < 1 || o->every > 24 * 30 || o->first < w.hour || o->first > w.hour + 24 * 365 || o->priority < 0 || o->priority > 2) return Refusal::kBadTimes;
        if (o->net < 0 || o->net >= map_.nets()) return Refusal::kNoWay;
        const auto usual = way(w, a->hex, b->hex, side, true, o->net); if (usual.empty()) return Refusal::kNoWay;
        Service s; s.id = ++w.last_id; s.from = o->from; s.to = o->to; s.load = o->load; s.every = o->every; s.next = o->first; s.priority = std::uint8_t(o->priority); s.minutes = minutes(usual); s.net = std::uint8_t(o->net);
        w.services.push_back(s); return Refusal::kNone;
    }
    Service* s = nullptr;
    if (const auto* o = std::get_if<SetService>(&order)) {
        if (const Refusal r = mine(o->id, s); r != Refusal::kNone) return r;
        if (o->priority < 0 || o->priority > 2) return Refusal::kBadTimes;
        if (o->running && !s->running) { while (s->next < w.hour) s->next += s->every; s->warned = false; }
        s->priority = std::uint8_t(o->priority); s->running = o->running; return Refusal::kNone;
    }
    if (const auto* o = std::get_if<MoveUnit>(&order)) {
        Unit* u = find(w.units, o->unit);
        if (!u) return Refusal::kUnknown;
        if (u->side != side) return Refusal::kNotYours;
        if (u->hex < 0) return Refusal::kOffMap;
        if (o->to < 0 || o->to >= map_.hexes()) return Refusal::kNoWay;
        if (o->to == u->hex) { u->path.clear(); u->done = 0; return Refusal::kNone; }
        muster(w);
        if (stands_[z(o->to * 2 + 1 - camp(side))]) return Refusal::kEnemy;
        auto p = route(w, *u, o->to); if (p.empty()) return Refusal::kNoWay;
        if (u->path.empty() || u->path.front() != p.front()) u->done = 0;   // the stretch it is on is not lost
        u->path = std::move(p);
        say(w, What::kSetOut, u->hex, side, u->id, std::int64_t(u->path.size()), o->to); return Refusal::kNone;
    }
    const int id = std::get<RemoveService>(order).id;
    if (const Refusal r = mine(id, s); r != Refusal::kNone) return r;
    std::erase_if(w.services, [&](const Service& x) { return x.id == id; });
    return Refusal::kNone;
}

// --- one hour ------------------------------------------------------------------------------
void Engine::tick(World& w) {
    repair(w);
    depart(w);
    move(w);
    march(w);
    ++w.hour;
    if (w.log.size() > kLogLimit) w.log.erase(w.log.begin(), w.log.begin() + std::ptrdiff_t(kLogLimit / 4));
}
World Engine::ahead(const World& w, int hours) { World c = w; c.log.clear(); run(c, hours); return c; }

void Engine::repair(World& w) {
    for (Break& b : w.breaks) {
        const int hex = b.link / 6, other = map_.next(hex, b.link % 6); const Holder side = w.holder[z(hex)];
        if (fights(side) && w.holder[z(other)] == side && --b.hours <= 0) say(w, What::kLineRepaired, hex, side, b.link, 0, b.net);
    }
    if (std::erase_if(w.breaks, [](const Break& b) { return b.hours <= 0; })) ++w.network;
}
void Engine::depart(World& w) {
    for (Service* s : by_priority(w.services)) {
        if (!s->running || w.hour < s->next) continue;
        Depot *a = find(w.depots, s->from), *b = find(w.depots, s->to);
        if (w.hour >= s->next + s->every) { say(w, What::kSkipped, a->hex, a->side, s->id); s->next += s->every; s->warned = false; if (w.hour < s->next) continue; }
        auto wait = [&](What why, std::int64_t v = 0) { if (!s->warned) say(w, why, a->hex, a->side, s->id, v); s->warned = true; };
        if (a->side != b->side || s->tried == w.network) { wait(What::kNoWay); continue; }
        if (a->engines_for(s->net) < 1) { wait(What::kNoEngine); continue; }
        Train t; for (int k = 0; k < kCargoes; ++k) t.load[z(k)] = std::min(s->load[z(k)], a->stock[z(k)]);
        if (total(t.load) == 0) { wait(What::kNothingToLoad); continue; }
        t.net = s->net; t.path = way(w, a->hex, b->hex, a->side, false, t.net); if (t.path.empty()) { s->tried = w.network; wait(What::kNoWay); continue; }
        const std::int64_t coal = std::int64_t(t.path.size() - 1) * 2 * kCoalPerHex;      // there and back
        if (a->stock[kCoal] < coal) { wait(What::kNoCoal, coal); continue; }
        t.load[kCoal] = std::min(t.load[kCoal], a->stock[kCoal] - coal);
        if (total(t.load) == 0) { wait(What::kNothingToLoad); continue; }
        a->stock[kCoal] -= coal; for (int k = 0; k < kCargoes; ++k) a->stock[z(k)] -= t.load[z(k)];
        --a->engines_for(t.net); t.id = ++w.last_id; t.service = s->id; t.from = a->id; t.to = b->id; t.side = a->side; t.priority = s->priority;
        t.due = s->next * 60 + s->minutes;                  // leaving late is arriving late, and so is going round
        say(w, What::kDeparted, a->hex, a->side, t.id, total(t.load), b->id);
        if (const int longer = minutes(t.path) - s->minutes; longer > 0) say(w, What::kRerouted, a->hex, a->side, t.id, longer);
        w.trains.push_back(std::move(t)); s->next += s->every; s->warned = false;
    }
}
void Engine::move(World& w) {
    for (int l : touched_) used_[z(l)] = 0;
    touched_.clear();
    for (Train* p : by_priority(w.trains)) {
        Train& t = *p; int left = 60;
        const Depot* d = find(w.depots, t.to); const bool gone = !d || d->side != t.side;
        if (gone || (t.halted && t.tried != w.network)) {
            const bool was = t.halted;
            if (gone && !t.home) { say(w, What::kTurnedBack, t.hex(), t.side, t.id, total(t.load), t.to); t.home = true; }  // nobody to deliver to
            if (plan(w, t) && was) say(w, What::kResumed, t.hex(), t.side, t.id);
        }
        while (left > 0 && !t.halted && t.at + 1 < int(t.path.size())) {
            const int a = t.hex(), b = t.path[z(t.at + 1)];
            if (!open(w, a, b, t.side, t.net)) {                   // cut, or the enemy is there
                if (plan(w, t) && !t.home) say(w, What::kRerouted, a, t.side, t.id, std::max(0, w.hour * 60 + 60 - left + minutes(t.path) - t.due));
                continue;
            }
            if (t.done == 0) {
                const int l = link_between(a, b), most = map_.double_line(t.net)[z(l / 6)] >> (l % 6) & 1 ? kDoubleTrack : kSingleTrack, u = l * map_.nets() + t.net;
                if (used_[z(u)] >= most) break;             // the stretch is full this hour
                if (!used_[z(u)]++) touched_.push_back(u);
            }
            const int step = std::min(left, minutes(a, b) - t.done); left -= step; t.done += step;
            if (t.done < minutes(a, b)) break;
            ++t.at; t.done = 0;
        }
        if (!t.halted && t.at + 1 == int(t.path.size())) arrive(w, t, w.hour * 60 + 60 - left); else t.held += left;
    }
    std::erase_if(w.trains, [](const Train& t) { return t.path.empty(); });
}
// Finds the way on from where the train is. A train on its way back waits for its own line to be
// mended; it only goes to the nearest other depot if its own is lost or the enemy is in between.
// False, and halted, if there is no way.
bool Engine::plan(World& w, Train& t) {
    const int here = t.hex(); std::vector<std::int32_t> best;
    auto owned = [&](int id) { const Depot* d = find(w.depots, id); return d && d->side == t.side ? d : nullptr; };
    auto on = [&](int hex, bool mended = false) { return way(w, here, hex, t.side, mended, t.net); };
    if (!t.home) { if (const Depot* d = owned(t.to)) best = on(d->hex); }
    else {
        const Depot* d = owned(t.from); bool mendable = false;
        if (d) { best = on(d->hex); if (!best.empty()) t.to = d->id; else mendable = !on(d->hex, true).empty(); }
        if (best.empty() && !mendable) for (const Depot& o : w.depots) if (o.side == t.side) {
            auto q = on(o.hex);
            if (!q.empty() && (best.empty() || minutes(q) < minutes(best))) best = std::move(q), t.to = o.id;
        }
    }
    if (best.empty() && !t.halted) say(w, What::kHalted, here, t.side, t.id);
    t.halted = best.empty(); t.at = t.done = 0; t.tried = t.halted ? w.network : -1;
    t.path = t.halted ? std::vector<std::int32_t>{here} : std::move(best);
    return !t.halted;
}
void Engine::arrive(World& w, Train& t, int minute) {
    Depot* d = find(w.depots, t.to);
    for (int k = 0; k < kCargoes; ++k) d->stock[z(k)] += t.load[z(k)];
    if (t.home) { if (total(t.load)) say(w, What::kBroughtBack, d->hex, t.side, t.id, total(t.load)); ++d->engines_for(t.net); t.path.clear(); return; }
    say(w, What::kArrived, d->hex, t.side, t.id, total(t.load), std::max(0, minute - t.due));
    t.load = {}; t.home = true; plan(w, t);                 // it sets out for home at the next hour
}

// A unit marches its hours of the day and rests. If the way is no longer open it looks for another,
// and stops where it is if there is none.
void Engine::march(World& w) {
    if (w.hour % 24 == 0) for (Unit& u : w.units) u.marched = 0;
    if (std::all_of(w.units.begin(), w.units.end(), [](const Unit& u) { return u.path.empty(); })) return;
    muster(w);
    for (Unit& u : w.units) {
        int left = std::min(60, kMarchDay - u.marched);
        while (left > 0 && !u.path.empty()) {
            const int next = u.path.front();
            if (!may_enter(w, u.side, next, u.path.size() == 1)) {
                const int goal = u.path.back(); auto p = route(w, u, goal);
                if (p.empty()) { say(w, What::kStopped, u.hex, u.side, u.id, 0, goal); u.path.clear(); u.done = 0; break; }
                if (p.front() != next) u.done = 0;
                u.path = std::move(p); continue;
            }
            const int need = march_minutes(map_, u.arm, u.hex, next), step = std::min(left, need - u.done);
            left -= step; u.done += step; u.marched += step;
            if (u.done < need) break;
            const int was = u.hex * 2 + camp(u.side), now = next * 2 + camp(u.side);
            --stands_[z(was)]; if (!stands_[z(now)]++) mustered_.push_back(now);
            u.hex = next; u.done = 0; u.path.erase(u.path.begin());
            if (w.holder[z(next)] != u.side) { say(w, What::kGroundTaken, next, u.side, u.id); capture(w, next, u.side); }
            if (u.path.empty()) say(w, What::kReached, next, u.side, u.id);
        }
    }
}

// --- from outside -----------------------------------------------------------------------------
void Engine::cut(World& w, int l, int hours, int net) {
    if (l < 0 || l >= map_.hexes() * 6 || hours < 1 || net < 0 || net >= map_.nets() || !(map_.line(net)[z(l / 6)] >> (l % 6) & 1)) return;
    const auto i = std::lower_bound(w.breaks.begin(), w.breaks.end(), std::pair{l, net}, before);
    if (i != w.breaks.end() && i->link == l && i->net == net) i->hours = std::max(i->hours, hours); else w.breaks.insert(i, {l, hours, std::uint8_t(net)});
    say(w, What::kLineCut, l / 6, w.holder[z(l / 6)], l, hours, net);
}
void Engine::capture(World& w, int hex, Holder side) {
    if (!fights(side) || hex < 0 || hex >= map_.hexes() || w.holder[z(hex)] == side || map_.land[z(hex)] == syl::Land::kSea) return;
    const Holder old = std::exchange(w.holder[z(hex)], side); ++w.network;
    for (const Train& t : w.trains) if (t.hex() == hex && t.side != side) say(w, What::kTrainLost, hex, t.side, t.id, total(t.load));
    std::erase_if(w.trains, [&](const Train& t) { return t.hex() == hex && t.side != side; });
    for (Depot& d : w.depots) if (d.hex == hex && d.side != side) { say(w, What::kDepotLost, hex, old, d.id, total(d.stock), d.all_engines()); d.side = side; std::erase_if(w.services, [&](const Service& s) { return s.from == d.id; }); }
}
void Engine::say(World& w, What what, int hex, Holder side, int who, std::int64_t a, std::int64_t b) { w.log.push_back({w.hour, hex, who, what, side, a, b}); }
}  // namespace war
