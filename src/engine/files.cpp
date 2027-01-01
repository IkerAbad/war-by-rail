// Saved wars and scenarios.
#include "engine.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstring>
#include <type_traits>

namespace war {
namespace {
constexpr std::uint32_t kMagic = 0x52425257, kVersion = 3;  // "WRBR". Raise kVersion when a field is added and read the old ones
// 1: one network. 2: several. 3: units.

// Writes or reads the same fields in the same order, so the two sides cannot drift apart.
struct Archive {
    std::string* out = nullptr; std::string_view in; bool ok = true; std::uint32_t version = kVersion;
    template <class... T> void operator()(T&... v) { (one(v), ...); }
    template <class T> void one(T& v) {
        if constexpr (std::is_same_v<T, bool>) { std::uint8_t b = v; one(b); if (b > 1) ok = false; v = b == 1; }
        else if constexpr (std::is_integral_v<T> || std::is_enum_v<T>) {
            if (out) out->append(reinterpret_cast<const char*>(&v), sizeof v);
            else if (in.size() < sizeof v) ok = false, v = T{};
            else std::memcpy(&v, in.data(), sizeof v), in.remove_prefix(sizeof v);
        } else v.fields(*this);
    }
    template <class T, std::size_t N> void one(std::array<T, N>& v) { for (T& x : v) one(x); }
    template <class T> void one(std::vector<T>& v) { resize(v); for (T& x : v) { if (!ok) return; one(x); } }
    void one(std::string& v) { resize(v); for (char& c : v) one(c); }
    template <class C> void resize(C& v) { std::uint32_t n = std::uint32_t(v.size()); one(n); if (!out && (!ok || n > in.size())) ok = false, n = 0; if (!out) v.resize(n); }
};

constexpr int kLongest = 24 * 365 * 20 * 60;                  // twenty years in minutes: nothing counts further
constexpr std::size_t kName = 80;                             // letters of a unit's name, at most
constexpr int kMostMen = 2'000'000;

constexpr std::string_view kArmNames[] = {"pending", "infantry", "militia", "cavalry", "artillery", "armor", "engineers", "machine_gun", "anti_tank", "anti_air", "transport", "medical"};
constexpr std::string_view kSizeNames[] = {"pending", "company", "battalion", "regiment", "brigade", "division", "corps", "army"};
static_assert(std::size(kArmNames) == std::size_t(Arm::kArms) && std::size(kSizeNames) == std::size_t(syl::Echelon::kEchelons));

template <class T> bool read(const std::string& s, T& v) { const auto r = std::from_chars(s.data(), s.data() + s.size(), v); return r.ec == std::errc{} && r.ptr == s.data() + s.size(); }
bool point_of(const std::string& lat, const std::string& lon, double& y, double& x) { return read(lat, y) && read(lon, x) && y > -85 && y < 85 && x >= -180 && x <= 180; }
std::string spaced(std::string s) { std::replace(s.begin(), s.end(), '_', ' '); return s; }
// "11", "XI" (kept as roman), "none" or "pending"
bool number_of(const std::string& s, syl::Formation& f) {
    if (s == "pending") return true;
    if (s == "none") { f.number = syl::kNoNumber; return true; }
    if (read(s, f.number)) return f.number > 0;
    f.number = 0; f.roman = true; int last = 0;
    for (std::size_t i = s.size(); i--;) {
        const int v = s[i] == 'I' ? 1 : s[i] == 'V' ? 5 : s[i] == 'X' ? 10 : s[i] == 'L' ? 50 : s[i] == 'C' ? 100 : 0;
        if (!v || s.size() > 12) return false;
        f.number += v < last ? -v : v; last = std::max(last, v);
    }
    return f.number > 0 && f.number < 4000;
}
// unit <name> <republic|nationalist> <arm> <size> <number|none|pending> men <n|pending> country <key> corps <key>
//      at <latitude> <longitude>|pending under <name|none>
// Says what is wrong, or nothing. above is the name of the unit over it, to be looked up later.
std::string read_unit(const HexMap& map, const std::vector<std::string>& p, Unit& u, std::string& above) {
    static constexpr const char* kUse = "unit <name> <republic|nationalist> <arm> <size> <number> men <n> country <key> corps <key> at <latitude> <longitude> under <name|none>";
    const bool unplaced = p.size() == 16 && p[12] == "at" && p[13] == "pending";
    if (!unplaced && p.size() != 17) return kUse;
    const std::size_t under = unplaced ? 14 : 15;
    if (p[6] != "men" || p[8] != "country" || p[10] != "corps" || p[12] != "at" || p[under] != "under") return kUse;
    u.name = spaced(p[1]); if (u.name.size() > kName) return "the name is too long";
    if (p[2] == "republic") u.side = Holder::kRepublic; else if (p[2] == "nationalist") u.side = Holder::kNational; else return "the side is republic or nationalist";
    const auto arm = std::find(std::begin(kArmNames), std::end(kArmNames), p[3]); if (arm == std::end(kArmNames)) return "unknown arm " + p[3];
    u.arm = Arm(arm - std::begin(kArmNames));
    const auto size = std::find(std::begin(kSizeNames), std::end(kSizeNames), p[4]); if (size == std::end(kSizeNames)) return "unknown size " + p[4];
    u.formation.size = syl::Echelon(size - std::begin(kSizeNames));
    if (!number_of(p[5], u.formation)) return "the number is a figure, roman, none or pending";
    if (p[7] != "pending" && !(read(p[7], u.men) && u.men >= 0 && u.men <= kMostMen)) return "men is a figure or pending";
    u.formation.country = p[9] == "pending" ? "" : p[9]; u.formation.corps = p[11] == "pending" ? "" : p[11];
    if (!u.formation.valid()) return "country and corps are keys of a-z 0-9 _ -";
    if (!unplaced) {
        double lat = 0, lon = 0; if (!point_of(p[13], p[14], lat, lon)) return "at <latitude> <longitude>, in degrees";
        u.hex = map.place(lat, lon);
        if (u.hex < 0 || map.land[std::size_t(u.hex)] == syl::Land::kSea || map.holder[std::size_t(u.hex)] == Holder::kNeutral) return "the unit is at sea or abroad";
    }
    if (p[under + 1] != "none") above = spaced(p[under + 1]);
    return {};
}
// hold <side> <latitude> <longitude> three times or more: the ground inside is that side's
bool read_hold(const HexMap& map, const std::vector<std::string>& p, World& w) {
    if (p.size() < 8 || p.size() % 2 || (p[1] != "republic" && p[1] != "nationalist")) return false;
    const Holder side = p[1] == "republic" ? Holder::kRepublic : Holder::kNational;
    std::vector<std::pair<double, double>> ring;              // latitude, longitude
    for (std::size_t i = 2; i < p.size(); i += 2) { double y = 0, x = 0; if (!point_of(p[i], p[i + 1], y, x)) return false; ring.push_back({y, x}); }
    std::vector<std::pair<double, double>> flat;              // on the map, kilometres
    double left = 1e9, right = -1e9, top = 1e9, bottom = -1e9;
    for (const auto& [y, x] : ring) {
        const int h = map.place(y, x); if (h < 0) return false;
        const double fx = double(map.x(h)), fy = double(map.y(h));
        flat.push_back({fx, fy}); left = std::min(left, fx); right = std::max(right, fx); top = std::min(top, fy); bottom = std::max(bottom, fy);
    }
    for (int h = 0; h < map.hexes(); ++h) {
        const double x = double(map.x(h)), y = double(map.y(h));
        if (x < left || x > right || y < top || y > bottom || map.land[std::size_t(h)] == syl::Land::kSea || w.holder[std::size_t(h)] == Holder::kNeutral) continue;
        bool in = false;
        for (std::size_t i = 0, j = flat.size() - 1; i < flat.size(); j = i++)
            if ((flat[i].second > y) != (flat[j].second > y) && x < (flat[j].first - flat[i].first) * (y - flat[i].second) / (flat[j].second - flat[i].second) + flat[i].first) in = !in;
        if (in) w.holder[std::size_t(h)] = side;
    }
    return true;
}
bool date_exists(int y, int m, int d) { using namespace std::chrono; return y >= 1900 && y <= 2000 && m >= 1 && d >= 1 && d <= 31 && year_month_day{year{y}, month{unsigned(m)}, day{unsigned(d)}}.ok(); }
bool valid(const HexMap& m, const World& w) {
    const int n = m.hexes();
    auto hex = [&](int h) { return h >= 0 && h < n; };
    auto side = [](Holder s) { return s == Holder::kRepublic || s == Holder::kNational; };
    auto load = [](const Load& l) { return std::all_of(l.begin(), l.end(), [](auto k) { return k >= 0 && k < 1'000'000'000'000; }); };
    auto id = [&](int i) { return i > 0 && i <= w.last_id; };
    if (w.hour < 0 || w.hour > kLongest / 60 || w.last_id < 0 || w.last_id > 1'000'000'000 || w.network < 0 || w.network > 1'000'000'000 || int(w.holder.size()) != n || !date_exists(w.year, w.month, w.day)) return false;
    for (Holder h : w.holder) if (h > Holder::kNeutral) return false;
    std::vector<int> ids;
    for (const Depot& d : w.depots) { if (!id(d.id) || !hex(d.hex) || !side(d.side) || w.holder[std::size_t(d.hex)] != d.side || !load(d.stock) || d.engines < 0 || d.engines > 100000 || int(d.other_engines.size()) >= m.nets() || !std::all_of(d.other_engines.begin(), d.other_engines.end(), [](auto k) { return k >= 0 && k <= 100000; })) return false; ids.push_back(d.id); }
    for (const Service& s : w.services) { if (!id(s.id) || !find(w.depots, s.from) || !find(w.depots, s.to) || s.from == s.to || !load(s.load) || total(s.load) > kTrainLoad || s.every < 1 || s.every > 24 * 30 || s.next < 0 || s.next > w.hour + 24 * 400 || s.priority > 2 || s.net >= m.nets() || s.minutes < 0 || s.minutes > kLongest) return false; ids.push_back(s.id); }
    for (const Train& t : w.trains) {
        if (!id(t.id) || !side(t.side) || t.priority > 2 || t.net >= m.nets() || !load(t.load) || !find(w.depots, t.from) || !find(w.depots, t.to) || t.path.empty() || t.at < 0 || t.at >= int(t.path.size()) || t.done < 0 || t.held < 0 || t.held > kLongest || t.due < 0 || t.due > kLongest * 2) return false;
        for (int h : t.path) if (!hex(h)) return false;
        for (std::size_t i = 1; i < t.path.size(); ++i) { bool line = false; for (int d = 0; d < 6; ++d) line |= (m.line(t.net)[std::size_t(t.path[i - 1])] >> d & 1) && m.next(t.path[i - 1], d) == t.path[i]; if (!line) return false; }
        if (!t.halted && t.path.back() != m.yard(find(w.depots, t.to)->hex, t.net)) return false;
        if (t.at + 1 < int(t.path.size()) ? t.done >= minutes_to(m, t.path[std::size_t(t.at + 1)]) : t.done != 0) return false;
        if (w.holder[std::size_t(t.hex())] != t.side) return false;
        ids.push_back(t.id);
    }
    for (std::size_t i = 0; i < w.breaks.size(); ++i) {
        const Break& b = w.breaks[i]; if (b.link < 0 || b.link >= n * 6 || b.hours < 1 || b.net >= m.nets() || (i && std::pair{w.breaks[i - 1].link, w.breaks[i - 1].net} >= std::pair{b.link, b.net})) return false;
        if (!(m.line(b.net)[std::size_t(b.link / 6)] >> (b.link % 6) & 1)) return false;
    }
    int last = 0;
    for (const Unit& u : w.units) {
        if (!id(u.id) || u.id <= last || u.name.empty() || u.name.size() > kName || !side(u.side) || u.arm >= Arm::kArms || !u.formation.valid() || u.men < kUnknownMen || u.men > kMostMen) return false;
        last = u.id; ids.push_back(u.id);
        if (u.hex != -1 && !(hex(u.hex) && m.land[std::size_t(u.hex)] != syl::Land::kSea && w.holder[std::size_t(u.hex)] != Holder::kNeutral)) return false;
        if (u.done < 0 || u.marched < 0 || u.marched > kMarchDay || (u.path.empty() ? u.done != 0 : u.hex < 0)) return false;
        int from = u.hex;
        for (int to : u.path) { if (!hex(to) || m.land[std::size_t(to)] == syl::Land::kSea || m.distance(from, to) != 1) return false; from = to; }
        if (!u.path.empty() && u.done >= march_minutes(m, u.arm, u.hex, u.path.front())) return false;
    }
    for (const Unit& u : w.units) {                          // what is above is a unit of the same side, and no ring
        const Unit* p = &u;
        for (std::size_t steps = 0; p->parent; ++steps) { const Unit* up = find(w.units, p->parent); if (!up || up->side != u.side || steps >= w.units.size()) return false; p = up; }
    }
    std::sort(ids.begin(), ids.end()); if (std::adjacent_find(ids.begin(), ids.end()) != ids.end()) return false;
    for (const Event& e : w.log) if (!hex(e.hex) || e.what >= What::kKinds || e.side > Holder::kNeutral) return false;
    return w.log.size() <= kLogLimit * 2;
}
}  // namespace

std::string save(const World& w) {
    std::string s; Archive a; a.out = &s; std::uint32_t m = kMagic, v = kVersion; a(m, v);
    const_cast<World&>(w).fields(a);                        // only reads when writing a file
    return s;
}
std::optional<World> load(const HexMap& map, std::string_view file) {
    Archive a; a.in = file; std::uint32_t m = 0, v = 0; a(m, v);
    if (!a.ok || m != kMagic || v < 1 || v > kVersion) return {};
    a.version = v; World w; w.fields(a);
    if (!a.ok || !a.in.empty() || !valid(map, w)) return {};
    return w;
}
std::uint64_t fingerprint(const World& w) { std::uint64_t h = 14695981039346656037u; for (unsigned char c : save(w)) h = (h ^ c) * 1099511628211u; return h; }

// A scenario is a text file, one thing per line; # starts a comment. Names of towns with spaces
// use _ . Loads are tonnes: food 30 ammo 120.
//   date 1936 7 20
//   depot  <town> engines <n> [<network> <n>]... [<cargo> <tonnes>]...   the side is whoever holds the town
//   train  <town> <town> [<network>] every <hours> at <hour> priority <0-2> <cargo> <tonnes>...
//   unit   ... (see read_unit)     hold <republic|nationalist> <lat> <lon> ... (before the depots)
// A hexagon with units of one side only is that side's.
// Engines and trains are of the broad gauge unless they name another network: narrow, or one of the map's.
// Goods change network through a depot's stock.
std::optional<World> read_scenario(const HexMap& map, std::string_view text, std::string& error) {
    static constexpr std::string_view kNames[kCargoes] = {"food", "ammo", "arms", "fuel", "coal", "materials"};
    World w; w.holder = map.holder; Engine rules(map); int line = 0;
    struct Above { std::size_t unit; std::string name; int line; }; std::vector<Above> above;
    auto fail = [&](std::string why) { error = "line " + std::to_string(line) + ": " + why; return std::nullopt; };
    while (!text.empty()) {
        ++line; const auto end = text.find('\n'); std::string_view l = text.substr(0, end); text.remove_prefix(end == text.npos ? text.size() : end + 1);
        l = l.substr(0, l.find('#'));
        std::vector<std::string> p; for (std::size_t i = 0; i < l.size();) { const auto a = l.find_first_not_of(" \t\r", i); if (a == l.npos) break; const auto b = std::min(l.find_first_of(" \t\r", a), l.size()); p.emplace_back(l.substr(a, b - a)); i = b; }
        if (p.empty()) continue;
        auto number = [&](std::size_t i, int& v) { if (i >= p.size()) return false; const auto r = std::from_chars(p[i].data(), p[i].data() + p[i].size(), v); return r.ec == std::errc{} && r.ptr == p[i].data() + p[i].size() && v >= 0 && v < 1'000'000; };
        auto town = [&](std::size_t i) { if (i >= p.size()) return -1; std::string n = p[i]; std::replace(n.begin(), n.end(), '_', ' '); for (const syl::Town& t : map.towns) if (t.name == n) return t.hex; return -1; };
        auto cargo = [&](std::size_t i, Load& to) { for (; i < p.size(); i += 2) { const auto k = std::find(std::begin(kNames), std::end(kNames), p[i]); int v; if (k == std::end(kNames) || !number(i + 1, v)) return false; to[std::size_t(k - kNames)] += v * kTonne; } return true; };
        auto network = [&](std::size_t i) { if (i >= p.size()) return -1; if (p[i] == "broad") return 0; if (p[i] == "narrow") return 1; for (std::size_t n = 0; n < map.others.size(); ++n) if (map.others[n].name == p[i]) return int(n) + 2; return -1; };
        auto depot = [&](int hex) { for (Depot& d : w.depots) if (d.hex == hex) return &d; return static_cast<Depot*>(nullptr); };
        if (p[0] == "name" && p.size() == 2) w.scenario = p[1];
        else if (p[0] == "date") { if (!number(1, w.year) || !number(2, w.month) || !number(3, w.day) || !date_exists(w.year, w.month, w.day)) return fail("date <year> <month> <day>"); }
        else if (p[0] == "depot") {
            Depot d; d.hex = town(1); if (d.hex < 0) return fail("no such town");
            d.side = w.holder[std::size_t(d.hex)];
            if (d.side != Holder::kRepublic && d.side != Holder::kNational) return fail("the town belongs to neither side");
            bool served = false; for (int n = 0; n < map.nets(); ++n) served |= map.yard(d.hex, n) >= 0;
            if (!served) return fail("the town has no railway");
            if (depot(d.hex)) return fail("the town already has a depot");
            static constexpr const char* kUse = "depot <town> engines <n> [<network> <n>]... [<cargo> <tonnes>]...";
            if (p.size() < 4 || p[2] != "engines" || !number(3, d.engines) || d.engines > 100000) return fail(kUse);
            std::size_t i = 4;
            for (int n = network(i); n > 0; n = network(i += 2)) if (int v = 0; !number(i + 1, v) || v > 100000) return fail(kUse); else d.engines_for(n) = v;
            if (!cargo(i, d.stock)) return fail(kUse);
            d.id = ++w.last_id; w.depots.push_back(d);
        } else if (p[0] == "train") {
            const int a = town(1), b = town(2); if (a < 0 || b < 0) return fail("no such town");
            const Depot *from = depot(a), *to = depot(b); if (!from || !to) return fail("both towns need a depot, written above");
            AddService s{from->id, to->id, {}, 0, 0, 1};
            if (const int n = network(3); n >= 0) s.net = n, p.erase(p.begin() + 3);
            if (p.size() < 9 || p[3] != "every" || !number(4, s.every) || p[5] != "at" || !number(6, s.first) || p[7] != "priority" || !number(8, s.priority) || !cargo(9, s.load)) return fail("train <town> <town> [<network>] every <hours> at <hour> priority <0-2> <cargo> <tonnes>...");
            if (const Refusal r = rules.give(w, from->side, s); r != Refusal::kNone) return fail("the train is refused, reason " + std::to_string(int(r)));
        } else if (p[0] == "unit") {
            Unit u; std::string over;
            if (const std::string why = read_unit(map, p, u, over); !why.empty()) return fail(why);
            for (const Unit& x : w.units) if (x.name == u.name) return fail("two units are called " + u.name);
            u.id = ++w.last_id; if (!over.empty()) above.push_back({w.units.size(), over, line});
            w.units.push_back(std::move(u));
        } else if (p[0] == "hold") {
            if (!w.depots.empty() || !w.units.empty()) return fail("hold goes before the depots and units");
            if (!read_hold(map, p, w)) return fail("hold <republic|nationalist> <latitude> <longitude> three times or more");
        } else return fail("unknown word " + p[0]);
    }
    for (const Above& a : above) {
        line = a.line; Unit& u = w.units[a.unit];
        for (const Unit& x : w.units) if (x.name == a.name) u.parent = x.id;
        if (!u.parent) return fail("no unit is called " + a.name);
        const Unit* p = &u;
        for (std::size_t steps = 0; p->parent; ++steps) { p = find(w.units, p->parent); if (p->side != u.side) return fail("the unit above is of the other side"); if (steps >= w.units.size()) return fail("the units above go round in a ring"); }
    }
    std::vector<std::uint8_t> there(std::size_t(map.hexes()));
    for (const Unit& u : w.units) if (u.hex >= 0) there[std::size_t(u.hex)] |= u.side == Holder::kRepublic ? 1 : 2;
    for (const Unit& u : w.units) if (u.hex >= 0 && there[std::size_t(u.hex)] != 3) w.holder[std::size_t(u.hex)] = u.side;
    if (!valid(map, w)) return fail("the war is not sound");
    return w;
}
}  // namespace war
