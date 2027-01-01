// Divisions, movement, combat and the military side of the AI.
#include "game.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>

namespace syl {

double total(const Lots& l) { double s = 0; for (const Lot& x : l) s += x.qty; return s; }
void merge(Lots& into, Origin from, double qty) {
    for (Lot& x : into) if (x.from == from) { x.qty += qty; return; }
    into.push_back({from, qty});
}

void Mix::add(Battalion b, int c) {
    for (int i = 0; i < n; ++i) if (item[i].first == b) { item[i].second += c; return; }
    item[n++] = {b, c};
}
int Mix::count(Battalion b) const { for (auto [k, c] : *this) if (k == b) return c; return 0; }
Mix Template::mix() const {
    Mix m;
    for (const auto& r : regiments) for (Battalion b : r) if (b != kEmpty) m.add(b);
    for (Battalion b : support) if (b != kEmpty) m.add(b);
    return m;
}
static std::string roman_numeral(int n) {
    static constexpr std::pair<int, const char*> kParts[] = {{1000, "M"}, {900, "CM"}, {500, "D"}, {400, "CD"}, {100, "C"}, {90, "XC"}, {50, "L"}, {40, "XL"}, {10, "X"}, {9, "IX"}, {5, "V"}, {4, "IV"}, {1, "I"}};
    std::string s;
    for (auto [v, t] : kParts) for (; n >= v; n -= v) s += t;
    return s;
}
bool Formation::valid() const {
    auto key = [](const std::string& k) { return k.size() <= 32 && std::all_of(k.begin(), k.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-'; }); };
    return size < Echelon::kEchelons && number >= kNoNumber && number <= 1000000 && (!roman || (number >= 1 && number <= 3999)) && key(country) && key(corps);
}
std::string numeral(const Formation& f) { return f.number < 1 ? "" : f.roman ? roman_numeral(f.number) : std::to_string(f.number); }
// The names the rules gave until version 4 of the save: "1.ª Brigada", "XI Brigada Internacional", "3rd Division".
Formation formation_from_name(const std::string& name) {
    Formation f;
    f.size = name.find("Brigad") != std::string::npos ? Echelon::kBrigade : name.find("Divisi") != std::string::npos ? Echelon::kDivision : Echelon::kPending;
    int n = 0;
    if (std::from_chars(name.data(), name.data() + name.size(), n).ec == std::errc{} && n > 0 && n <= 1000000) f.number = n;
    else if (const auto space = name.find(' '); space != std::string::npos) for (int i = 1; i < 400 && !f.number; ++i)
        if (name.compare(0, space, roman_numeral(i)) == 0) f.number = i, f.roman = true;
    return f;
}
MixStats stats(const Mix& m) {
    MixStats r;
    for (auto [b, c] : m) {
        const BattalionInfo& x = kBattalionInfo[b];
        r.men += x.men * c; r.attack += x.attack * c; r.defence += x.defence * c; r.ammo += x.ammo * c; r.size += c;
        for (auto [g, q] : x.abstract) if (q > 0) r.abstract[g] += q * c;
    }
    r.speed = m.count(kTrucks) || m.count(kCavalry) > r.size / 2. ? 4 : 2;
    r.weeks = 2 + int(std::ceil(r.size / 5.)) + (m.count(kMilitia) > r.size / 2. ? -1 : 0);
    return r;
}
std::vector<GoodAmount> needs(const Mix& m) {
    std::vector<GoodAmount> k;
    for (auto [b, c] : m) for (const GoodAmount& a : kBattalionInfo[b].needs) if (a.good != kNoGood) {
        auto it = std::find_if(k.begin(), k.end(), [&](const GoodAmount& x) { return x.good == a.good; });
        if (it == k.end()) k.push_back({a.good, a.qty * c}); else it->qty += a.qty * c;
    }
    return k;
}

double Game::random() {
    auto imul = [](std::uint32_t a, std::uint32_t b) { return a * b; };
    std::uint32_t t = rng += 0x6D2B79F5u;
    t = imul(t ^ (t >> 15), 1u | t);
    t ^= t + imul(t ^ (t >> 7), 61u | t);
    return (t ^ (t >> 14)) / 4294967296.0;
}

Unit& Game::add_unit(Side s, std::string name, Mix m, int z) {
    Unit u; u.id = ++last_unit; u.side = s; u.name = std::move(name); u.mix = m; u.zone = z;
    units.push_back(std::move(u));
    return units.back();
}

bool Game::front(int z, Side s) const {
    for (const Neighbour& n : map().next[z]) if (!owns(n.zone, s)) return true;
    return false;
}
int Game::stacked(int z) const { int n = 0; for (const Unit& u : units) n += u.zone == z; return n; }
std::vector<int> Game::units_in(int z) const { std::vector<int> v; for (std::size_t i = 0; i < units.size(); ++i) if (units[i].zone == z) v.push_back(int(i)); return v; }
int Game::unit_index(int id) const { for (std::size_t i = 0; i < units.size(); ++i) if (units[i].id == id) return int(i); return -1; }
int Game::points(Side s) const { int p = 0; for (int z = 0; z < kZones; ++z) if (owns(z, s)) p += map().zones[z].value; return p; }

std::vector<int> Game::reach(const Unit& u) const {
    std::vector<int> found;
    if (!u.ready) return found;
    std::array<int, kZones> d; d.fill(-1); d[u.zone] = 0;
    std::vector<int> q{u.zone};
    const int speed = stats(u.mix).speed;
    for (std::size_t i = 0; i < q.size(); ++i) {
        if (d[q[i]] >= speed) continue;
        for (const Neighbour& n : map().next[q[i]]) if (d[n.zone] < 0 && owns(n.zone, u.side)) { d[n.zone] = d[q[i]] + 1; q.push_back(n.zone); }
    }
    for (std::size_t i = 1; i < q.size(); ++i) if (stacked(q[i]) < kStack) found.push_back(q[i]);
    return found;
}
bool Game::move(int i, int z) { return !over && i >= 0 && i < int(units.size()) && units[i].side == player && relocate(i, z); }
bool Game::relocate(int i, int z) {
    Unit& u = units[i];
    auto r = reach(u);
    if (std::find(r.begin(), r.end(), z) == r.end()) return false;
    u.zone = z; u.ready = false;
    return true;
}

double Game::strength(const Unit& u, bool attacking, Terrain ter, double trench, bool enemy_at, Plan plan) const {
    static constexpr double kVsRepublic[3] = {.70, .73, .88}, kVsNational[3] = {.68, .77, .89};
    double s = 0;
    for (auto [b, c] : u.mix) {
        double v = (attacking ? kBattalionInfo[b].attack : kBattalionInfo[b].defence) * c;
        if ((b == kInfantry || b == kMilitia) && has(u.side, kDrill)) v *= 1.1;
        if (b == kMgBn && !attacking && has(u.side, kCrossfire)) v *= 1.25;
        if (b == kArtillery && attacking && has(u.side, kRangedFire)) v *= 1.2;
        if (b == kArtillery && plan == kBarrage) v *= 1.6;
        if (b == kTankBn) {
            if (ter == kSierra || ter == kCity || ter == kSuburb || ter == kForest) v *= .6;
            if (enemy_at) v *= .5;
        }
        if (b == kCavalry && attacking && trench > 1) v *= .6;
        s += v;
    }
    if (has(u.side, kVeteranStaff)) s *= 1.1;
    if (attacking && has(u.side, kCombinedArms) && u.mix.count(kInfantry) && u.mix.count(kArtillery) && u.mix.count(kTankBn)) s *= 1.2;
    if (u.side == player) s *= (attacking || u.stance == kNormalStance ? 1 : u.stance == kHoldFast ? 1.15 : .85) * (u.care == kSaving ? .9 : 1);
    if (attacking && plan == kNightAttack) s *= .88;
    if (u.side != player) s *= (player == kRepublic ? kVsRepublic : kVsNational)[difficulty];
    return s * (u.men / 100) * (.5 + u.morale / 200) * (u.ammo >= kDry ? 1 : .45) * (1 + u.xp * .05);
}

Odds Game::odds(const std::vector<int>& at, int z, std::vector<Factor>* why, Plan plan) const {
    const Side s = units[at[0]].side;
    const std::vector<int> df = units_in(z);
    const Terrain ter = map().zones[z].terrain;
    double trench = zones[z].trench;
    const bool sappers = std::any_of(at.begin(), at.end(), [&](int i) { return units[i].mix.count(kSappers); });
    auto any_at = [&](const std::vector<int>& v) { return std::any_of(v.begin(), v.end(), [&](int i) { return units[i].mix.count(kAntiTank); }); };
    if (has(s, kInfiltration)) trench = std::max(0., trench - 1);
    if (sappers) trench = std::max(0., trench - 1);
    if (plan == kNightAttack) trench = std::max(0., trench - 2);
    Odds o; double base = 0;
    const bool df_at = any_at(df), at_at = any_at(at);
    for (int i : at) o.attack += strength(units[i], true, ter, trench, df_at, plan);
    for (int i : df) base += strength(units[i], false, ter, 0, at_at);
    const bool river = !df.empty() && !sappers && plan != kNightAttack && std::all_of(at.begin(), at.end(), [&](int i) { const int e = map().edge(units[i].zone, z); return e >= 0 && map().edges[e].river; });
    const double mt = kTerrainInfo[ter].defence;
    o.defence = base * (mt * (1 + .14 * trench) * (river ? 1.2 : 1));
    o.ratio = o.defence ? o.attack / o.defence : 99;
    o.chance = o.defence ? 1 / (1 + std::pow(o.ratio, -3.2)) : 1;
    if (why) {
        auto& F = *why; auto n = [](double v) { return std::to_string(long(std::floor(v + .5))); };
        if (o.defence) F.push_back({o.ratio >= 1, "Attack strength "_t + n(o.attack) + " against "_t + n(o.defence) + " of defence, terrain included"_t});
        if (mt > 1) F.push_back({false, std::string(kTerrainInfo[ter].name) + ": the defender fights "_t + n(mt * 100 - 100) + " % better"_t});
        if (trench) { std::string t = trench == std::floor(trench) ? n(trench) : n(std::floor(trench)) + (language() == Language::kEnglish ? ".5" : ",5"); F.push_back({false, "Trenches at level "_t + t + ": +" + n(trench * 14) + " % for the defender"_t}); }
        if (plan == kBarrage) F.push_back({true, "Artillery preparation: your artillery hits 60% harder and uses almost twice the ammunition"_t});
        if (plan == kNightAttack) F.push_back({true, "At night: two trench levels fewer and no river penalty, but you attack 12% worse"_t});
        if (river) F.push_back({false, "Attacking across a river: +20% for the defender. Sappers cancel it"_t});
        const auto dry = [&](const std::vector<int>& v) { return std::count_if(v.begin(), v.end(), [&](int i) { return units[i].ammo < kDry; }); };
        if (auto k = dry(at)) F.push_back({false, (k == 1 ? "One of your divisions attacks"_t : std::to_string(k) + " of your divisions attack"_t) + std::string(" without ammunition: less than half their strength"_t)});
        if (std::any_of(at.begin(), at.end(), [&](int i) { return units[i].morale < 45; })) F.push_back({false, "Some troops have low morale"_t});
        if (dry(df)) F.push_back({true, "The defender is short of ammunition"_t});
        if (!df.empty() && std::none_of(at.begin(), at.end(), [&](int i) { return units[i].mix.count(kArtillery) || units[i].mix.count(kTankBn); })) F.push_back({false, "You bring no artillery or tanks: the blow is weak"_t});
        if (std::any_of(at.begin(), at.end(), [&](int i) { return units[i].zone != units[at[0]].zone; })) F.push_back({true, "You attack from several zones"_t});
        if (df.empty()) F.push_back({true, "Nobody is defending"_t});
    }
    return o;
}

int Game::retreat(const Unit& u) const {
    int best = -1, bf = 0, bn = 0;
    for (const Neighbour& n : map().next[u.zone]) {
        if (!owns(n.zone, u.side) || stacked(n.zone) >= kStack) continue;
        const int f = front(n.zone, u.side), k = stacked(n.zone);
        if (best < 0 || f < bf || (f == bf && k < bn)) best = n.zone, bf = f, bn = k;
    }
    return best;
}

Battle Game::fight(std::vector<int> at, int z, bool keep_front, Plan plan) {
    const Side s = units[at[0]].side, e = other(s);
    Battle R; R.side = s; R.zone = z;
    const Odds P = odds(at, z, s == player ? &R.factors : nullptr, plan);
    const std::vector<int> df = units_in(z);
    R.won = random() < P.chance; R.chance = P.chance;
    for (int i : at) R.attackers.push_back(units[i].id);
    for (int i : df) R.defenders.push_back(units[i].id);
    const double r = std::clamp(P.ratio, .25, 4.);
    auto spread = [&] { return .8 + random() * .4; };
    // what each division leaves on the field; six tenths of the weapons of the fallen are lost
    auto note = [&](const Unit& u, double x) {
        auto it = std::find_if(R.toll.begin(), R.toll.end(), [&](const Toll& t) { return t.name == u.name; });
        if (it == R.toll.end()) it = R.toll.insert(it, Toll{u.name, u.side == player});
        it->men += stats(u.mix).men * x / 100;
        for (const GoodAmount& a : needs(u.mix)) if (a.good >= kRifles && a.good <= kTanks) it->arms[std::size_t(a.good - kRifles)] += a.qty * x / 100 * .6;
    };
    auto lose = [&](Unit& u, double x) {
        if (u.mix.count(kMedics)) x *= .7;
        x = std::min(u.men, x); u.men -= x;
        const long h = long(std::floor(stats(u.mix).men * x / 100 + .5));
        sides[u.side].losses += h; note(u, x);
        return h;
    };
    // a destroyed division: the men left are lost for good, no hospital sees them
    auto wipe_out = [&](Unit& u) {
        const long h = long(std::floor(stats(u.mix).men * u.men / 100 + .5));
        note(u, u.men); sides[u.side].losses += h; (u.side == s ? R.attacker_losses : R.defender_losses) += h;
        R.destroyed.push_back(u.name); u.men = 0;
    };
    if (!df.empty()) {
        for (int i : at) {
            Unit& u = units[i];
            R.attacker_losses += lose(u, std::clamp((R.won ? 8 : 12) / std::pow(r, .6) * spread(), 3., 30.));
            u.ammo = std::max(0., u.ammo - (has(s, kForwardDumps) ? 24 : plan == kBarrage ? 55 : 32)); u.morale = std::clamp(u.morale - (R.won ? 6 : 20), 5., 100.); u.xp = std::min(4., u.xp + .3);
        }
        for (int i : df) {
            Unit& u = units[i];
            const double stand = u.stance == kHoldFast ? 1.3 : u.stance == kElastic ? .6 : 1;
            R.defender_losses += lose(u, std::clamp((R.won ? 13 : 7) * std::pow(r, .6) * spread(), 3., 38.) * stand);
            u.ammo = std::max(0., u.ammo - (has(e, kForwardDumps) ? 17 : 23)); u.morale = std::clamp(u.morale - (R.won ? (u.stance == kElastic ? 10 : 24) : 5), 5., 100.); u.xp = std::min(4., u.xp + .3);
        }
    }
    R.attacker_wounded = R.attacker_losses; R.defender_wounded = R.defender_losses;
    for (int i : at) units[i].ready = false;
    const bool line = R.won && z == kMadrid && madrid_lines > 1;
    if (z == kMadrid && R.won) { madrid_lines--; madrid_week = week; R.line = madrid_lines; }
    if (R.won && !line) {
        for (int i : df) {
            Unit& u = units[i];
            const int h = u.men > 14 ? retreat(u) : -1;
            if (h >= 0) { u.zone = h; u.ready = false; } else { wipe_out(u); u.zone = -1; }
        }
        zones[z] = {s, 0};
        std::stable_sort(at.begin(), at.end(), [&](int a, int b) { return units[a].men * units[a].morale > units[b].men * units[b].morale; });
        int k = 0;
        for (int i : at) {
            Unit& u = units[i];
            if (k >= kStack) break;
            if (k && keep_front && stacked(u.zone) == 1 && front(u.zone, s)) continue;
            u.zone = z; ++k;
        }
        if (z == kMadrid && s == kNational) over = Verdict{kNational, "Madrid has fallen."_t};
    }
    for (Unit& u : units) if (u.men > 0 && u.men <= 6) wipe_out(u);
    std::erase_if(units, [](const Unit& u) { return u.men <= 0; });
    battles.push_back(R);
    return R;
}

double Game::danger(int z, Side s) const {
    std::vector<int> a;
    for (const Neighbour& n : map().next[z]) if (owns(n.zone, other(s))) for (int i : units_in(n.zone)) if (units[i].morale > 35) a.push_back(i);
    return a.empty() ? 0 : odds(a, z).ratio;
}

void Game::ai_military(Side s) {
    const Side e = other(s);
    const auto& M = map();
    const int limit = s == player ? 4 : week < 4 ? 1 : week < 10 ? std::array{1, 2, 2}[difficulty] : std::array{1, 3, 4}[difficulty];
    auto worth = [&](int z) {
        double v = M.zones[z].value + 1 + (z == kMadrid && s == kNational ? 6 : 0); int n = 0;
        for (const Neighbour& k : M.next[z]) n += owns(k.zone, s);
        return v + n * .4;
    };
    for (int g = 0, n = 0; g < 6 && n < limit && !over; ++g) {
        std::vector<int> best; int bz = -1; double bv = 0;
        std::array<double, kZones> dang; dang.fill(-1);
        for (int z = 0; z < kZones; ++z) if (owns(z, e)) {
            std::vector<std::pair<double, int>> c;
            const bool empty = !stacked(z);
            for (std::size_t i = 0; i < units.size(); ++i) {
                const Unit& u = units[i];
                if (u.side != s || !u.ready || u.morale <= 45 || u.ammo <= 35 || u.men <= 45 || M.edge(u.zone, z) < 0) continue;
                if (stacked(u.zone) <= 1 && !empty) { if (dang[u.zone] < 0) dang[u.zone] = danger(u.zone, s); if (dang[u.zone] >= 1.6) continue; }
                c.push_back({strength(u, true, kPlain, 0, false), int(i)});
            }
            if (c.empty()) continue;
            std::stable_sort(c.begin(), c.end(), [](auto& a, auto& b) { return a.first > b.first; });
            if (c.size() > 5) c.resize(5);
            std::vector<int> at; for (auto& x : c) at.push_back(x.second);
            const double p = odds(at, z).chance, v = (p - (s == kNational ? .6 : .66)) * worth(z);
            if (p > (s == kNational ? .62 : .68) && (bz < 0 || v > bv)) best = at, bz = z, bv = v;
        }
        if (bz < 0) break;
        while (best.size() > 1) {
            std::vector<int> fewer(best.begin(), best.end() - 1);
            if (odds(fewer, bz).chance <= .9) break;
            best = fewer;
        }
        fight(best, bz, true); ++n;
    }
    if (over) return;
    auto need = [&](int z) -> double {
        if (!front(z, s)) return 0;
        return (stacked(z) ? danger(z, s) : 3) * (1 + M.zones[z].value * .09) + (s == kNational && M.edge(z, kMadrid) >= 0 ? .7 : 0);
    };
    for (std::size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (u.side != s || !u.ready) continue;
        const bool here = front(u.zone, s);
        if (here && stacked(u.zone) == 1) continue;
        const double now = need(u.zone);
        int to = -1; double score = 0;
        for (int z : reach(u)) { const double v = need(z) - stacked(z) * .35; if (to < 0 || v > score) to = z, score = v; }
        if (to >= 0 && score > (here ? now * .8 + .2 : .05)) { relocate(int(i), to); continue; }
        if (here) continue;
        // far from the front: take the first step towards the nearest front zone with room
        std::array<bool, kZones> seen{}; seen[u.zone] = true;
        std::vector<std::pair<int, int>> q{{u.zone, -1}}; int step = -1;
        for (std::size_t j = 0; j < q.size() && step < 0; ++j) for (const Neighbour& k : M.next[q[j].first]) {
            if (!owns(k.zone, s) || seen[k.zone]) continue;
            seen[k.zone] = true;
            const int first = q[j].second >= 0 ? q[j].second : k.zone;
            if (front(k.zone, s) && stacked(k.zone) < kStack) { step = first; break; }
            q.push_back({k.zone, first});
        }
        if (step >= 0 && stacked(step) < kStack) relocate(int(i), step);
    }
}

}  // namespace syl
