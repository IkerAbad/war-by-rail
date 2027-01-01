// Saved wars and scenarios.
#include "engine.hpp"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstring>
#include <type_traits>

namespace war {
namespace {
constexpr std::uint32_t kMagic = 0x52425257, kVersion = 2;  // "WRBR". Raise kVersion when a field is added and read the old ones
// 1: one network. 2: several.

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
    std::sort(ids.begin(), ids.end()); if (std::adjacent_find(ids.begin(), ids.end()) != ids.end()) return false;
    for (std::size_t i = 0; i < w.breaks.size(); ++i) {
        const Break& b = w.breaks[i]; if (b.link < 0 || b.link >= n * 6 || b.hours < 1 || b.net >= m.nets() || (i && std::pair{w.breaks[i - 1].link, w.breaks[i - 1].net} >= std::pair{b.link, b.net})) return false;
        if (!(m.line(b.net)[std::size_t(b.link / 6)] >> (b.link % 6) & 1)) return false;
    }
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
// Engines and trains are of the broad gauge unless they name another network: narrow, or one of the map's.
// Goods change network through a depot's stock.
std::optional<World> read_scenario(const HexMap& map, std::string_view text, std::string& error) {
    static constexpr std::string_view kNames[kCargoes] = {"food", "ammo", "arms", "fuel", "coal", "materials"};
    World w; w.holder = map.holder; Engine rules(map); int line = 0;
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
        } else return fail("unknown word " + p[0]);
    }
    if (!valid(map, w)) return fail("the war is not sound");
    return w;
}
}  // namespace war
