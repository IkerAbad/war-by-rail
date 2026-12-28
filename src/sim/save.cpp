// Saved games: a compact binary format. The same function reads and writes, so
// the two sides cannot drift apart. Bump kVersion whenever the layout changes.
#include "game.hpp"
#include <cstring>
#include <type_traits>

namespace syl {
namespace {
constexpr std::uint32_t kMagic = 0x314C5953, kVersion = 1;  // "SYL1"

struct Archive {
    std::string* out = nullptr; std::string_view in; bool ok = true;
    void raw(void* p, std::size_t n) {
        if (out) { out->append(static_cast<const char*>(p), n); return; }
        if (in.size() < n) { ok = false; std::memset(p, 0, n); return; }
        std::memcpy(p, in.data(), n); in.remove_prefix(n);
    }
};
template <class T> requires(std::is_arithmetic_v<T> || std::is_enum_v<T>) void io(Archive& a, T& v) { a.raw(&v, sizeof v); }
template <class A, class B> void io(Archive& a, std::pair<A, B>& v);
template <class T, std::size_t N> void io(Archive& a, std::array<T, N>& v);
template <class T> void io(Archive& a, std::vector<T>& v);
template <class T> void io(Archive& a, std::optional<T>& v);

template <class C> std::uint32_t length(Archive& a, C& v) {
    std::uint32_t n = std::uint32_t(v.size()); io(a, n);
    if (!a.out && n > a.in.size()) { a.ok = false; n = 0; }  // every item takes at least a byte
    return n;
}
void io(Archive& a, std::string& v) { const auto n = length(a, v); if (!a.out) v.resize(n); a.raw(v.data(), n); }
void io(Archive& a, Lot& v) { io(a, v.from); io(a, v.qty); }
void io(Archive& a, GoodAmount& v) { io(a, v.good); io(a, v.qty); }
void io(Archive& a, Event& v) { io(a, v.week); io(a, v.text); }
void io(Archive& a, Mix& v) { io(a, v.item); io(a, v.n); if (v.n < 0 || v.n > kBattalions) a.ok = false, v.n = 0; }
void io(Archive& a, Template& v) { io(a, v.name); io(a, v.regiments); io(a, v.support); }
void io(Archive& a, Unit& v) {
    io(a, v.id); io(a, v.side); io(a, v.name); io(a, v.mix); io(a, v.zone); io(a, v.men); io(a, v.ammo); io(a, v.food); io(a, v.morale); io(a, v.xp);
    io(a, v.ready); io(a, v.depot); io(a, v.from); io(a, v.history);
}
void io(Archive& a, Zone& v) { io(a, v.owner); io(a, v.trench); }
void io(Archive& a, EnemyForming& v) { io(a, v.name); io(a, v.mix); io(a, v.weeks); }
void io(Archive& a, SideState& v) {
    io(a, v.stock); io(a, v.recruits); io(a, v.workshops); io(a, v.works); io(a, v.tech); io(a, v.progress); io(a, v.researching); io(a, v.designs); io(a, v.forming); io(a, v.raised);
    std::int64_t l = v.losses; io(a, l); v.losses = long(l);
}
void io(Archive& a, Site& v) { io(a, v.id); io(a, v.kind); io(a, v.zone); io(a, v.level); io(a, v.product); io(a, v.broken); io(a, v.made); }
void io(Archive& a, Output& v) { io(a, v.good); io(a, v.qty); io(a, v.max); io(a, v.missing); io(a, v.full); io(a, v.active); }
void io(Archive& a, Work& v) { io(a, v.id); io(a, v.job); io(a, v.kind); io(a, v.target); io(a, v.zone); io(a, v.steel); io(a, v.weeks); io(a, v.left); io(a, v.started); io(a, v.name); }
void io(Archive& a, Raising& v) { io(a, v.id); io(a, v.name); io(a, v.design); io(a, v.mix); io(a, v.need); io(a, v.got); io(a, v.drill); io(a, v.zone); io(a, v.since); }
void io(Archive& a, Logistics& v) { io(a, v.last_id); io(a, v.sites); io(a, v.out); io(a, v.rail); io(a, v.stock); io(a, v.works); io(a, v.raising); io(a, v.order); io(a, v.wounded); }
void io(Archive& a, Verdict& v) { io(a, v.winner); io(a, v.text); }

template <class A, class B> void io(Archive& a, std::pair<A, B>& v) { io(a, v.first); io(a, v.second); }
template <class T, std::size_t N> void io(Archive& a, std::array<T, N>& v) { for (T& x : v) io(a, x); }
template <class T> void io(Archive& a, std::vector<T>& v) { const auto n = length(a, v); if (!a.out) v.assign(n, {}); for (T& x : v) { if (!a.ok) return; io(a, x); } }
template <class T> void io(Archive& a, std::optional<T>& v) { bool has = v.has_value(); io(a, has); if (!a.out) { if (has) v.emplace(); else v.reset(); } if (has) io(a, *v); }

void io(Archive& a, Game& g) {
    io(a, g.week); io(a, g.difficulty); io(a, g.last_unit); io(a, g.enemy_cap); io(a, g.player); io(a, g.rng); io(a, g.madrid_lines); io(a, g.madrid_week);
    io(a, g.units); io(a, g.zones); io(a, g.sides); io(a, g.log); io(a, g.over); io(a, g.tutorial);
}
}  // namespace

std::string save(const Game& g) {
    std::string s; Archive a; a.out = &s;
    std::uint32_t m = kMagic, v = kVersion; io(a, m); io(a, v); io(a, const_cast<Game&>(g));
    return s;
}
bool load(Game& g, std::string_view bytes) {
    Archive a; a.in = bytes; std::uint32_t m = 0, v = 0; io(a, m); io(a, v);
    if (m != kMagic || v != kVersion) return false;
    Game n; io(a, n);
    const std::size_t E = map().edges.size();
    if (!a.ok || !a.in.empty() || n.zones.size() != kZones || n.log.stock.size() != kZones || n.log.rail.size() != E || n.difficulty < 0 || n.difficulty > 2) return false;
    for (const Unit& u : n.units) if (u.zone < 0 || u.zone >= kZones) return false;
    for (const Site& s : n.log.sites) if (s.zone < 0 || s.zone >= kZones || s.kind < 0 || s.kind >= kBuildings) return false;
    n.last.used.assign(E, 0); n.last.stuck.assign(E, 0);
    g = std::move(n);
    return true;
}
}  // namespace syl
