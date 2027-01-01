// What can be asked about the units on the map: stacks, the front and the view from far away.
#include "engine.hpp"
#include <algorithm>
#include <tuple>

namespace war {
namespace {
constexpr std::size_t z(std::int64_t i) { return std::size_t(i); }
bool fights(Holder s) { return s == Holder::kRepublic || s == Holder::kNational; }
Holder enemy(Holder s) { return s == Holder::kRepublic ? Holder::kNational : Holder::kRepublic; }
constexpr int kMenOfBrigade = 3500;                         // ours, to size a unit of pending size

auto place(const Unit& u) { return std::tuple{u.hex, u.side, -int(u.formation.size), u.formation.number, u.id}; }
std::vector<const Unit*> on_map(const World& w) {
    std::vector<const Unit*> v;
    for (const Unit& u : w.units) if (u.hex >= 0) v.push_back(&u);
    std::sort(v.begin(), v.end(), [](const Unit* a, const Unit* b) { return place(*a) < place(*b); });
    return v;
}
// where a unit is in World::units, which is in order of id; -1 if it is not there
int index(const World& w, std::int32_t id) {
    const auto i = std::lower_bound(w.units.begin(), w.units.end(), id, [](const Unit& u, std::int32_t v) { return u.id < v; });
    return i != w.units.end() && i->id == id ? int(i - w.units.begin()) : -1;
}
std::vector<char> commands(const World& w) {
    std::vector<char> c(w.units.size());
    for (const Unit& u : w.units) if (u.parent) if (const int i = index(w, u.parent); i >= 0) c[z(i)] = 1;
    return c;
}
}  // namespace

std::vector<std::int32_t> stack(const World& w, int hex) {
    std::vector<const Unit*> v;
    for (const Unit& u : w.units) if (u.hex == hex && hex >= 0) v.push_back(&u);
    std::sort(v.begin(), v.end(), [](const Unit* a, const Unit* b) { return place(*a) < place(*b); });
    std::vector<std::int32_t> ids; for (const Unit* u : v) ids.push_back(u->id);
    return ids;
}
std::vector<Stack> stacks(const World& w) {
    std::vector<Stack> s;
    for (const Unit* u : on_map(w)) { if (s.empty() || s.back().hex != u->hex) s.push_back({u->hex, {}}); s.back().units.push_back(u->id); }
    return s;
}
bool command(const World& w, const Unit& u) { return std::any_of(w.units.begin(), w.units.end(), [&](const Unit& x) { return x.parent == u.id; }); }
int cover(const Unit& u, bool is_command) {
    if (is_command || u.arm == Arm::kArtillery || u.arm == Arm::kAntiAir || u.arm == Arm::kTransport || u.arm == Arm::kMedical) return 0;
    switch (u.formation.size) {
        case syl::Echelon::kCompany: return 10;
        case syl::Echelon::kBattalion: return 35;
        case syl::Echelon::kRegiment: return 75;
        case syl::Echelon::kBrigade: return 100;
        case syl::Echelon::kDivision: return 250;
        default: return u.men < 0 ? 0 : int(std::min<std::int64_t>(250, std::int64_t(u.men) * 100 / kMenOfBrigade));
    }
}
// The line runs between hexagons held by one side and the other. A side is also face to face with the
// enemy where his units stand beside it or among its own, and where it has units on his ground. What
// is more than a hexagon needs spreads to the front hexagons beside it.
Front front(const HexMap& map, const World& w) {
    Front f; const int n = map.hexes();
    std::vector<std::uint8_t> there(z(n));                  // bit 0: republican units, bit 1: nationalist
    std::vector<std::int32_t> filled(z(n) * 2);
    const auto command_of = commands(w);
    for (std::size_t i = 0; i < w.units.size(); ++i) {
        const Unit& u = w.units[i]; if (u.hex < 0) continue;
        const int side = u.side == Holder::kRepublic ? 0 : 1;
        there[z(u.hex)] |= std::uint8_t(1 << side); filled[z(u.hex * 2 + side)] += cover(u, command_of[i]);
    }
    std::vector<int> at(z(n) * 2, -1);                      // hexagon and side -> its sector
    for (int h = 0; h < n; ++h) {
        const Holder held = w.holder[z(h)];
        for (const Holder side : {Holder::kRepublic, Holder::kNational}) {
            const int s = side == Holder::kRepublic ? 0 : 1;
            if (held != side && !(there[z(h)] >> s & 1)) continue;
            bool faces = held == enemy(side) || (there[z(h)] >> (1 - s) & 1);
            for (int d = 0; d < 6 && held == side; ++d) {
                const int m = map.next(h, d); if (m < 0) continue;
                if (there[z(m)] >> (1 - s) & 1) faces = true;
                if (w.holder[z(m)] != enemy(side)) continue;
                faces = true; if (side == Holder::kRepublic) f.line.push_back({h, m});
            }
            if (faces && fights(held)) { at[z(h * 2 + s)] = int(f.sectors.size()); f.sectors.push_back({h, side, filled[z(h * 2 + s)]}); }
        }
    }
    for (Sector& from : f.sectors) {
        const int s = from.side == Holder::kRepublic ? 0 : 1;
        int spare = filled[z(from.hex * 2 + s)] - 100;      // only its own units spread: nothing is passed on twice
        for (int d = 0; d < 6 && spare > 0; ++d) {
            const int m = map.next(from.hex, d); if (m < 0) continue;
            const int j = at[z(m * 2 + s)]; if (j < 0) continue;
            const int give = std::min(spare, 100 - f.sectors[z(j)].covered);
            if (give > 0) f.sectors[z(j)].covered += give, from.covered -= give, spare -= give;
        }
    }
    return f;
}
std::vector<Group> groups(const HexMap& map, const World& w, syl::Echelon level) {
    struct Sum { Group g; double x = 0, y = 0, weight = 0; std::vector<std::int32_t> hexes; };
    std::vector<Sum> sums(w.units.size());
    for (const Unit& u : w.units) {
        const Unit* head = &u;
        for (std::size_t steps = 0; head->formation.size < level && head->parent && steps < w.units.size(); ++steps) {
            const int i = index(w, head->parent); if (i < 0) break;
            head = &w.units[z(i)];
        }
        Sum& s = sums[z(head - w.units.data())];
        s.g.head = head->id; s.g.side = head->side; ++s.g.units;
        if (u.men < 0) ++s.g.unknown; else s.g.men += u.men;
        if (u.hex < 0) continue;
        const double k = std::max(1, u.men);
        s.x += k * double(map.x(u.hex)); s.y += k * double(map.y(u.hex)); s.weight += k; s.hexes.push_back(u.hex);
    }
    std::vector<Group> out;
    for (Sum& s : sums) {
        if (s.hexes.empty()) continue;
        const double x = s.x / s.weight, y = s.y / s.weight; double best = -1;
        for (int h : s.hexes) {
            const double dx = double(map.x(h)) - x, dy = double(map.y(h)) - y, d = dx * dx + dy * dy;
            if (best < 0 || d < best || (d == best && h < s.g.hex)) best = d, s.g.hex = h;
        }
        out.push_back(s.g);
    }
    return out;
}
}  // namespace war
