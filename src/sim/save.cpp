// Saved games: a compact binary format. The same function reads and writes, so
// the two sides cannot drift apart. Bump kVersion whenever the layout changes.
#include "game.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <exception>
#include <type_traits>

namespace syl {
namespace {
constexpr std::uint32_t kMagic = 0x314C5953, kVersion = 6;  // "SYL1"; 2: automatic arms plants; 3: coal and the home front; 4: incidents, partial damage and trucks; 5: size, number, country and corps of units; 6: names of units and designs kept in English

struct Archive {
    std::string* out = nullptr; std::string_view in; bool ok = true; std::uint32_t version = kVersion;
    void raw(void* p, std::size_t n) {
        if (out) { out->append(static_cast<const char*>(p), n); return; }
        if (in.size() < n) { ok = false; std::memset(p, 0, n); return; }
        std::memcpy(p, in.data(), n); in.remove_prefix(n);
    }
};
void io(Archive& a, bool& v) { std::uint8_t b = v; a.raw(&b, 1); if (b > 1) a.ok = false; v = b == 1; }
template <class T> requires(std::is_floating_point_v<T>) void io(Archive& a, T& v) { a.raw(&v, sizeof v); if (!std::isfinite(v) || std::abs(v) > 1e7) { a.ok = false; v = 0; } }
template <class T> requires((std::is_integral_v<T> && !std::is_same_v<T, bool>) || std::is_enum_v<T>) void io(Archive& a, T& v) { a.raw(&v, sizeof v); }
template <class A, class B> void io(Archive& a, std::pair<A, B>& v);
template <class T, std::size_t N> void io(Archive& a, std::array<T, N>& v);
template <class T> void io(Archive& a, std::vector<T>& v);
template <class T> void io(Archive& a, std::optional<T>& v);

template <class C> std::uint32_t length(Archive& a, C& v) {
    std::uint32_t n = std::uint32_t(v.size()); io(a, n);
    if (!a.out && (n > a.in.size() || n > 5000)) { a.ok = false; n = 0; }  // no list or text of a real game is that long
    return n;
}
void io(Archive& a, std::string& v) { const auto n = length(a, v); if (!a.out) v.resize(n); a.raw(v.data(), n); }
void io(Archive& a, Lot& v) { io(a, v.from); io(a, v.qty); }
void io(Archive& a, GoodAmount& v) { io(a, v.good); io(a, v.qty); }
void io(Archive& a, Event& v) { io(a, v.week); io(a, v.text); }
void io(Archive& a, Mix& v) { io(a, v.item); io(a, v.n); if (v.n < 0 || v.n > kBattalions) a.ok = false, v.n = 0; }
void io(Archive& a, Template& v) { io(a, v.name); io(a, v.regiments); io(a, v.support); }
// Before version 5 only the name said what a unit was.
void io(Archive& a, Formation& v, const std::string& name) {
    if (a.version < 5) { v = formation_from_name(name); return; }
    auto each = [&](auto&... x) { (io(a, x), ...); };
    v.fields(each);
}
void io(Archive& a, Unit& v) {
    io(a, v.id); io(a, v.side); io(a, v.name); io(a, v.mix); io(a, v.zone); io(a, v.men); io(a, v.ammo); io(a, v.food); io(a, v.morale); io(a, v.xp);
    io(a, v.ready); io(a, v.depot); io(a, v.from); io(a, v.history);
    if (a.version >= 3) { io(a, v.stance); io(a, v.care); }
    io(a, v.formation, v.name);
}
void io(Archive& a, Zone& v) { io(a, v.owner); io(a, v.trench); }
void io(Archive& a, EnemyForming& v) { io(a, v.name); io(a, v.mix); io(a, v.weeks); io(a, v.formation, v.name); }
void io(Archive& a, SideState& v) {
    io(a, v.stock); io(a, v.recruits); io(a, v.workshops); io(a, v.works); io(a, v.tech); io(a, v.progress); io(a, v.researching); io(a, v.designs); io(a, v.forming); io(a, v.raised);
    std::int64_t l = v.losses; io(a, l); v.losses = long(l);
}
void io(Archive& a, Site& v) { io(a, v.id); io(a, v.kind); io(a, v.zone); io(a, v.level); io(a, v.product); io(a, v.broken); io(a, v.made); if (a.version >= 2) io(a, v.automatic); if (a.version >= 3) io(a, v.paused); if (a.version >= 4) io(a, v.harm); }
void io(Archive& a, Output& v) { io(a, v.good); io(a, v.qty); io(a, v.max); io(a, v.missing); io(a, v.full); io(a, v.active); }
void io(Archive& a, Work& v) { io(a, v.id); io(a, v.job); io(a, v.kind); io(a, v.target); io(a, v.zone); io(a, v.steel); io(a, v.weeks); io(a, v.left); io(a, v.started); io(a, v.name); }
void io(Archive& a, Raising& v) { io(a, v.id); io(a, v.name); io(a, v.design); io(a, v.mix); io(a, v.need); io(a, v.got); io(a, v.drill); io(a, v.zone); io(a, v.since); if (a.version >= 3) io(a, v.course); io(a, v.formation, v.name); }
void io(Archive& a, Logistics& v) { io(a, v.last_id); io(a, v.sites); io(a, v.out); io(a, v.rail); io(a, v.stock); io(a, v.works); io(a, v.raising);
    if (a.version >= 3) { io(a, v.order); io(a, v.wounded); io(a, v.engines); io(a, v.cold); if (a.version >= 4) { io(a, v.harm); io(a, v.trucks); io(a, v.truck_share); } return; }
    std::array<Priority, 3> old{}; io(a, old); io(a, v.wounded); std::copy(old.begin(), old.end(), v.order.begin()); v.order[3] = kCities;
}
void io(Archive& a, Purchase& v) { io(a, v.id); io(a, v.item); io(a, v.left); io(a, v.border); }
void io(Archive& a, Home& v) {
    io(a, v.support); io(a, v.mood); io(a, v.funds); io(a, v.fed); io(a, v.enlisted); io(a, v.law); io(a, v.changed); io(a, v.exports); io(a, v.orders); io(a, v.seen); io(a, v.dilemma); io(a, v.spies_until); io(a, v.struck); if (a.version >= 4) io(a, v.raiders);
}
void io(Archive& a, Loss& v) { io(a, v.what); io(a, v.qty); io(a, v.good); }
void io(Archive& a, Toll& v) { io(a, v.name); io(a, v.ours); io(a, v.men); io(a, v.ammo); io(a, v.arms); }
void io(Archive& a, Incident& v) {
    io(a, v.id); io(a, v.week); io(a, v.kind); io(a, v.zone); io(a, v.edge); io(a, v.site); io(a, v.building); io(a, v.at); io(a, v.side); io(a, v.harm); io(a, v.before); io(a, v.after);
    io(a, v.planes); io(a, v.downed); io(a, v.repelled); io(a, v.loss); io(a, v.toll); io(a, v.ours); io(a, v.won); io(a, v.chance); io(a, v.line);
}
void io(Archive& a, Verdict& v) { io(a, v.winner); io(a, v.text); }

template <class A, class B> void io(Archive& a, std::pair<A, B>& v) { io(a, v.first); io(a, v.second); }
// Coal is the last good and did not exist before version 3.
template <class T, std::size_t N> void io(Archive& a, std::array<T, N>& v) { for (std::size_t i = 0; i < N; ++i) if (N != kGoods || a.version >= 3 || i < kCoal) io(a, v[i]); }
template <class T> void io(Archive& a, std::vector<T>& v) { const auto n = length(a, v); if (!a.out) v.assign(n, {}); for (T& x : v) { if (!a.ok) return; io(a, x); } }
template <class T> void io(Archive& a, std::optional<T>& v) { bool has = v.has_value(); io(a, has); if (!a.out) { if (has) v.emplace(); else v.reset(); } if (has) io(a, *v); }

void io(Archive& a, Game& g) {
    io(a, g.week); io(a, g.difficulty); io(a, g.last_unit); io(a, g.enemy_cap); io(a, g.player); io(a, g.rng); io(a, g.madrid_lines); io(a, g.madrid_week);
    io(a, g.units); io(a, g.zones); io(a, g.sides); io(a, g.log); io(a, g.over); io(a, g.tutorial);
    if (a.version >= 3) io(a, g.home);
    if (a.version >= 4) io(a, g.incidents); else g.log.harm.assign(map().edges.size(), 0);
}

// Everything in a file that is later used as an index or a loop bound.
bool valid(const Game& g) {
    const int E = int(map().edges.size());
    auto in = [](auto v, int lo, int hi) { return int(v) >= lo && int(v) < hi; };
    auto each = [](const auto& c, auto ok) { return std::all_of(c.begin(), c.end(), ok); };
    auto zone = [&](int z) { return in(z, 0, kZones); };
    auto good = [&](Good k) { return in(k, 0, kGoods); };
    auto origin = [&](Origin o) { return o >= -kZones && o <= g.log.last_id; };
    auto lots = [&](const auto& a) { return each(a, [&](const Lots& l) { return each(l, [&](const Lot& x) { return origin(x.from) && x.qty >= 0; }); }); };
    auto mix = [&](const Mix& m) { return m.n > 0 && each(m, [&](auto& x) { return in(x.first, 0, kBattalions) && in(x.second, 1, 100); }); };
    auto slot = [&](Battalion b) { return in(b, -1, kBattalions); };
    if (!in(g.week, 1, kWeeks + 1) || !in(g.difficulty, 0, 3) || !in(g.player, 0, 2) || !in(g.madrid_lines, 0, 4) || !in(g.madrid_week, 0, kWeeks + 1)) return false;
    if (!in(g.log.last_id, 0, 1000000) || !in(g.last_unit, 0, 1000000) || !each(g.sides, [&](const SideState& s) { return in(s.raised, 0, 1000000); })) return false;
    if (g.zones.size() != kZones || g.log.stock.size() != kZones || int(g.log.rail.size()) != E || g.log.out.size() != g.log.sites.size() || g.units.size() > 500) return false;
    if (!each(g.zones, [&](const Zone& z) { return in(z.owner, 0, 2) && z.trench >= 0 && z.trench <= 5; }) || !each(g.log.rail, [&](int n) { return in(n, 0, 5); }) || !each(g.log.stock, lots)) return false;
    if (!each(g.units, [&](const Unit& u) { return in(u.side, 0, 2) && in(u.stance, 0, kStances) && in(u.care, 0, kCares) && zone(u.zone) && mix(u.mix) && u.formation.valid() && (!u.from || lots(*u.from)); })) return false;
    for (const SideState& s : g.sides) {
        if (s.designs.empty() || s.designs.size() > 200 || s.researching.size() > 2 || s.works < 0 || s.works > 1000) return false;
        if (!each(s.workshops, [&](int n) { return in(n, 0, 1000); }) || !each(s.researching, [&](Tech t) { return in(t, 0, kTechs); }) || !each(s.forming, [&](const EnemyForming& f) { return mix(f.mix) && f.formation.valid(); })) return false;
        if (!each(s.designs, [&](const Template& t) { return !t.regiments.empty() && t.regiments.size() <= 3 && each(t.regiments, [&](auto& r) { return each(r, slot); }) && each(t.support, slot); })) return false;
    }
    if (!each(g.log.sites, [&](const Site& s) { return zone(s.zone) && in(s.kind, 0, kBuildings) && in(s.level, 1, 4) && s.harm >= 0 && s.harm <= 1 && in(s.product, -1, kGoods) && (s.kind != kArmsPlant || in(s.product, kRifles, kGoods)); })) return false;
    if (!each(g.log.out, [&](const Output& o) { return in(o.good, -1, kGoods) && in(o.missing, -1, kGoods); })) return false;
    if (!each(g.log.works, [&](const Work& w) { return zone(w.zone) && in(w.job, 0, 5) && in(w.weeks, 1, 20) && in(w.left, 0, 21) && w.steel >= 0 && (w.job != Job::kBuild || in(w.kind, 0, kBuildings)) && ((w.job != Job::kRail && w.job != Job::kMend) || in(w.target, 0, E)); })) return false;
    if (!each(g.log.raising, [&](const Raising& r) { return zone(r.zone) && mix(r.mix) && r.formation.valid() && in(r.drill, -1, 10) && in(r.course, 0, 3) && lots(r.got) && each(r.need, [&](const GoodAmount& a) { return good(a.good) && a.qty > 0; }); })) return false;
    auto order = g.log.order; std::sort(order.begin(), order.end());
    const Home& h = g.home;
    if (int(g.log.harm.size()) != E || !each(g.log.harm, [](double x) { return x >= 0 && x <= 1; }) || g.log.trucks < 0 || g.log.trucks > 1e5 || !in(g.log.truck_share, 0, 3) || h.raiders < 0 || h.raiders > 1000 || g.incidents.size() > 60) return false;
    if (!each(g.incidents, [&](const Incident& i) { return in(i.kind, 0, int(Kind::kKinds)) && zone(i.zone) && in(i.edge, -1, E) && (i.kind != Kind::kRaidLine || i.edge >= 0) && in(i.building, -1, kBuildings) && i.at >= 0 && i.at <= 1 && i.side >= 0 && i.side <= 1
            && each(i.loss, [&](const Loss& l) { return in(l.what, 0, Loss::kWhats) && in(l.good, -1, kGoods) && ((l.what != Loss::kCargo && l.what != Loss::kStore) || l.good >= 0); }); })) return false;
    if (h.support < 0 || h.support > 100 || h.funds < 0 || h.fed < 0 || h.fed > 1 || h.enlisted < 0 || g.log.engines < 0 || g.log.engines > 1000 || h.orders.size() > 8 || !in(h.dilemma, -1, int(kDilemmas.size()))) return false;
    if (!each(h.law, [&](int l) { return in(l, 0, 3); }) || !each(h.exports, [&](int e) { return in(e, 0, 3); }) || !each(h.changed, [&](int c) { return in(c, 0, kWeeks + 2); })) return false;
    if (!each(h.orders, [&](const Purchase& p) { return in(p.item, 0, int(kMarket.size())) && in(p.left, 0, 5); })) return false;
    return order == std::array{kFront, kDivisions, kIndustry, kCities} && (!g.over || in(g.over->winner, 0, 2));
}
// Until version 5 names were written in Spanish; the rules compare them and screens translate them from
// English. What was already composed into a sentence (histories, works) stays as it was written.
void rename_kept(Game& g) {
    auto turn = [](std::string& s) { s = kept_name(s); };
    for (Unit& u : g.units) turn(u.name);
    for (SideState& s : g.sides) { for (Template& t : s.designs) turn(t.name); for (EnemyForming& f : s.forming) turn(f.name); }
    for (Raising& r : g.log.raising) turn(r.name), turn(r.design);
    for (Incident& i : g.incidents) for (Toll& t : i.toll) turn(t.name);
}
}  // namespace

std::string save(const Game& g) {
    std::string s; Archive a; a.out = &s;
    std::uint32_t m = kMagic, v = kVersion; io(a, m); io(a, v); io(a, const_cast<Game&>(g));
    return s;
}
bool load(Game& g, std::string_view bytes) try {
    Archive a; a.in = bytes; std::uint32_t m = 0, v = 0; io(a, m); io(a, v);
    if (m != kMagic || v < 1 || v > kVersion) return false;
    a.version = v;
    Game n; io(a, n);
    if (!a.ok || !a.in.empty() || !valid(n)) return false;
    if (v < 3) for (const Site& s : n.log.sites) if (s.kind == kFoundry && n.owns(s.zone, n.player)) { n.log.stock[s.zone][kCoal].push_back({0, 14}); break; }  // there was no coal
    if (v < 6) rename_kept(n);
    n.last.used.assign(map().edges.size(), 0); n.last.stuck.assign(map().edges.size(), 0);
    g = std::move(n);
    return true;
} catch (const std::exception&) { return false; }
}  // namespace syl
