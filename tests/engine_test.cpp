// What the engine promises, checked on the real map with the real scenario. engine_test <data folder>
#include "../src/engine/engine.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
using namespace war;

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

static std::string slurp(const std::string& p) { std::ifstream f(p, std::ios::binary); return {std::istreambuf_iterator<char>(f), {}}; }
static int town(const HexMap& m, const char* n) { for (const auto& t : m.towns) if (t.name == n) return t.hex; return -1; }
static Depot& depot(World& w, int hex) { for (Depot& d : w.depots) if (d.hex == hex) return d; std::abort(); }
static int count(const World& w, What k) { int n = 0; for (const Event& e : w.log) n += e.what == k; return n; }
static std::int64_t cargo(const World& w, Cargo k) { std::int64_t s = 0; for (auto& d : w.depots) s += d.stock[k]; for (auto& t : w.trains) s += t.load[k]; return s; }
static int raise(World& w, Holder side, syl::Echelon size, int men, int hex, int above = 0, Arm arm = Arm::kInfantry) {
    Unit u; u.id = ++w.last_id; u.name = "u" + std::to_string(u.id); u.side = side; u.arm = arm; u.formation.size = size; u.men = men; u.hex = hex; u.parent = above;
    w.units.push_back(u); return u.id;
}
static const Unit& unit(const World& w, int id) { for (const Unit& u : w.units) if (u.id == id) return u; std::abort(); }
static int covered(const Front& f, int hex, Holder side) { for (const Sector& s : f.sectors) if (s.hex == hex && s.side == side) return s.covered; return -1; }
static double ms(std::chrono::steady_clock::time_point since) { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - since).count(); }
static int engines(const World& w) { int n = int(w.trains.size()); for (auto& d : w.depots) n += d.engines; return n; }

int main(int argc, char** argv) {
    const std::string data = argc > 1 ? argv[1] : "data", bytes = slurp(data + "/spain.map"); HexMap m;
    if (!m.load({reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size()})) { std::puts("no map"); return 1; }
    std::string error; const auto start = read_scenario(m, slurp(data + "/scenarios/july_1936.txt"), error);
    if (!start) { std::printf("scenario: %s\n", error.c_str()); return 1; }
    Engine e(m); const int madrid = town(m, "Madrid"), valencia = town(m, "Valencia"), barcelona = town(m, "Barcelona"), sevilla = town(m, "Sevilla");

    {   // the same orders give the same war, also when it is saved and opened halfway through
        World a = *start, b = *start; e.run(a, 500); e.run(b, 211);
        auto c = load(m, save(b)); CHECK(c.has_value()); if (c) { Engine fresh(m); fresh.run(*c, 289); CHECK(fingerprint(a) == fingerprint(*c)); }
        CHECK(count(a, What::kArrived) > 50);
    }
    {   // nothing appears or vanishes, except the coal that is burnt
        World w = *start; const int n = engines(w); std::array<std::int64_t, kCargoes> was; for (int k = 0; k < kCargoes; ++k) was[std::size_t(k)] = cargo(w, Cargo(k));
        for (int i = 0; i < 800; ++i) { e.tick(w); if (i % 90 == 0 && !w.trains.empty()) { const Train& t = w.trains[std::size_t(i) % w.trains.size()]; if (t.at + 1 < int(t.path.size())) e.cut(w, e.link_between(t.hex(), t.path[std::size_t(t.at + 1)]), 30); } }
        for (int k = 0; k < kCargoes; ++k) CHECK(k == kCoal ? cargo(w, kCoal) < was[kCoal] : cargo(w, Cargo(k)) == was[std::size_t(k)]);
        CHECK(engines(w) == n);
    }
    {   // trains keep to the timetable when nothing is in the way
        World w = *start; e.run(w, 72); CHECK(count(w, What::kArrived) > 8);
        for (const Event& x : w.log) if (x.what == What::kArrived) CHECK(x.b < 120);
    }
    {   // looking ahead says what will happen and changes nothing
        World w = *start; e.run(w, 40); const auto f = fingerprint(w); const World seen = e.ahead(w, 100); CHECK(fingerprint(w) == f);
        w.log.clear(); e.run(w, 100); CHECK(fingerprint(w) == fingerprint(seen));
    }
    {   // a cut works at one exact stretch: a train goes round it, or stops, and goes on once it is mended
        World w = *start; const auto p = e.way(w, valencia, madrid, Holder::kRepublic); CHECK(p.size() > 40);
        const std::size_t k = p.size() - 5; const int l = e.link_between(p[k], p[k + 1]); e.cut(w, l, 100);
        CHECK(!e.open(w, p[k], p[k + 1], Holder::kRepublic)); CHECK(!e.open(w, p[k + 1], p[k], Holder::kRepublic)); CHECK(e.open(w, p[k - 1], p[k], Holder::kRepublic));
        const auto q = e.way(w, valencia, madrid, Holder::kRepublic); CHECK(q != p); CHECK(q.empty() || e.minutes(q) >= e.minutes(p));
        e.run(w, 100); CHECK(count(w, What::kLineRepaired) == 1); CHECK(e.way(w, valencia, madrid, Holder::kRepublic) == p);
    }
    {   // with every line into Madrid cut, trains halt, and arrive late afterwards
        World w = *start; e.run(w, 8); for (int d = 0; d < 6; ++d) e.cut(w, e.link(madrid, d), 60);
        e.run(w, 50); CHECK(count(w, What::kHalted) > 0); for (const Event& x : w.log) CHECK(x.what != What::kArrived || x.hex != madrid);
        e.run(w, 60); CHECK(count(w, What::kResumed) > 0); bool late = false; for (const Event& x : w.log) late |= x.what == What::kArrived && x.hex == madrid && x.b > 600; CHECK(late);
    }
    {   // a short cut never takes an engine away from its depot
        World w = *start; std::erase_if(w.services, [&](const Service& s) { return s.from != depot(w, valencia).id; }); const int n = depot(w, valencia).engines;
        for (int i = 0; i < 24 * 40; ++i) { if (i % 24 == 20) for (int d = 0; d < 6; ++d) e.cut(w, e.link(valencia, d), 3); e.tick(w); }
        int out = 0; for (const Train& t : w.trains) out += t.from == depot(w, valencia).id; CHECK(depot(w, valencia).engines + out == n);
    }
    {   // going round is being late, also when it is known before leaving
        World w = *start; w.services.clear(); const int a = depot(w, valencia).id, b = depot(w, madrid).id; const auto p = e.way(w, valencia, madrid, Holder::kRepublic);
        e.cut(w, e.link_between(p[p.size() / 2], p[p.size() / 2 + 1]), 900); const int longer = e.minutes(e.way(w, valencia, madrid, Holder::kRepublic)) - e.minutes(p); CHECK(longer > 0);
        CHECK(e.give(w, Holder::kRepublic, AddService{a, b, {10 * kTonne}, 24 * 20, 0}) == Refusal::kNone); e.run(w, 200);
        CHECK(count(w, What::kRerouted) == 1); for (const Event& x : w.log) if (x.what == What::kArrived) CHECK(x.b >= longer);
    }
    {   // when the destination is lost, the train says it turns back and brings its load home
        World w = *start; w.services.clear(); const int a = depot(w, valencia).id, b = depot(w, madrid).id; const auto food = depot(w, valencia).stock[kFood];
        e.give(w, Holder::kRepublic, AddService{a, b, {200 * kTonne}, 24 * 20, 0}); e.run(w, 4); e.capture(w, madrid, Holder::kNational); e.run(w, 60);
        CHECK(count(w, What::kTurnedBack) == 1 && count(w, What::kBroughtBack) == 1); CHECK(depot(w, valencia).stock[kFood] == food);
    }
    {   // a file cannot teleport trains, and a scenario that could not be saved is refused
        World w = *start; e.run(w, 9); CHECK(!w.trains.empty()); World x = w; x.trains[0].path.resize(x.trains[0].path.size() - 2); CHECK(!load(m, save(x)));
        x = w; x.trains[0].done = 55; CHECK(!load(m, save(x))); x = w; x.last_id = 2147483647; CHECK(!load(m, save(x))); x = w; x.trains[0].held = 2147483647; CHECK(!load(m, save(x)));
        CHECK(!read_scenario(m, "date 1936 13 45", error)); CHECK(!read_scenario(m, "depot Madrid engines 200000 food 1", error));
    }
    {   // no train is ever on ground the other side holds, and what is captured changes hands
        World w = *start; std::mt19937 r(7); const int n = engines(w);
        for (int i = 0; i < 1500; ++i) {
            if (!w.trains.empty() && r() % 9 == 0) { const Train& t = w.trains[r() % w.trains.size()]; const int h = t.path[r() % t.path.size()]; e.capture(w, h, t.side == Holder::kRepublic ? Holder::kNational : Holder::kRepublic); }
            e.tick(w); for (const Train& t : w.trains) CHECK(w.holder[std::size_t(t.hex())] == t.side);
            if (i % 100 == 0) CHECK(load(m, save(w)).has_value());
        }
        CHECK(count(w, What::kTrainLost) > 0); CHECK(engines(w) + count(w, What::kTrainLost) == n);
    }
    {   // orders are checked, whoever gives them
        World w = *start; const int a = depot(w, valencia).id, b = depot(w, madrid).id, c = depot(w, sevilla).id; const Load some{10 * kTonne};
        CHECK(e.give(w, Holder::kRepublic, AddService{a, b, some, 24, 0}) == Refusal::kNone);
        CHECK(e.give(w, Holder::kNational, AddService{a, b, some, 24, 0}) == Refusal::kNotYours);
        CHECK(e.give(w, Holder::kRepublic, AddService{a, c, some, 24, 0}) == Refusal::kNotYours);
        CHECK(e.give(w, Holder::kRepublic, AddService{a, a, some, 24, 0}) == Refusal::kUnknown);
        CHECK(e.give(w, Holder::kRepublic, AddService{a, b, {}, 24, 0}) == Refusal::kNothing);
        CHECK(e.give(w, Holder::kRepublic, AddService{a, b, {kTrainLoad, 1}, 24, 0}) == Refusal::kTooHeavy);
        CHECK(e.give(w, Holder::kRepublic, AddService{a, b, {-5, 100}, 24, 0}) == Refusal::kTooHeavy);
        CHECK(e.give(w, Holder::kRepublic, AddService{a, b, some, 0, 0}) == Refusal::kBadTimes);
        CHECK(e.give(w, Holder::kNational, RemoveService{w.services.back().id}) == Refusal::kNotYours);
        CHECK(e.give(w, Holder::kRepublic, SetService{w.services.back().id, 0, false}) == Refusal::kNone);
        CHECK(e.give(w, Holder::kRepublic, RemoveService{w.services.back().id}) == Refusal::kNone);
        CHECK(e.give(w, Holder::kRepublic, RemoveService{99999}) == Refusal::kUnknown);
    }
    {   // the first in priority takes the only locomotive
        World w = *start; w.services.clear(); Depot& d = depot(w, barcelona); d.engines = 1; const int a = d.id, b = depot(w, valencia).id;
        e.give(w, Holder::kRepublic, AddService{a, b, {5 * kTonne}, 24, 0, 2}); e.give(w, Holder::kRepublic, AddService{a, b, {7 * kTonne}, 24, 0, 0}); e.tick(w);
        CHECK(w.trains.size() == 1 && w.trains[0].load[kFood] == 7 * kTonne); CHECK(count(w, What::kNoEngine) == 1);
    }
    {   // damaged files are refused, never opened halfway
        World w = *start; e.run(w, 60); const std::string s = save(w); std::mt19937 r(3); int opened = 0;
        for (int i = 0; i < 400; ++i) { std::string t = s; const std::size_t tail = t.size() - m.hexes() > 200 ? 200 + std::size_t(m.hexes()) : 0; for (int k = 0; k < 3; ++k) t[(r() % 2 ? r() % 60 : tail + r() % (t.size() - tail))] ^= char(1 << r() % 8); if (auto x = load(m, t)) { ++opened; e.run(*x, 30); } }
        for (std::size_t n : {std::size_t(0), std::size_t(7), s.size() / 2, s.size() - 1}) CHECK(!load(m, std::string_view(s).substr(0, n)));
        CHECK(!load(m, s + "x")); std::printf("damaged files opened after all, and run: %d of 400\n", opened);
        CHECK(!read_scenario(m, "depot Nowhere engines 1", error)); CHECK(!read_scenario(m, "date 1936 7 20\nhello", error) && error.starts_with("line 2"));
    }
    for (const int other : {1, 2}) {   // networks never mix (narrow, or one of the map's own): goods change only through a depot's stock
        const auto p = e.way(*start, valencia, madrid, Holder::kRepublic); CHECK(p.size() > 40);
        const std::size_t mid = p.size() / 2;
        HexMap two = m; two.rail.assign(two.rail.size(), 0); two.twin = two.narrow = two.narrow_twin = two.rail; two.stations.clear();
        two.others = {{"mina", true, two.rail, two.rail}};
        auto lay = [&](std::vector<std::uint8_t>& net, std::size_t from, std::size_t to) {
            for (std::size_t i = from; i < to; ++i) for (int d = 0; d < 6; ++d) if (two.next(p[i], d) == p[i + 1]) net[std::size_t(p[i])] |= 1 << d, net[std::size_t(p[i + 1])] |= 1 << (d + 3) % 6;
        };
        lay(two.rail, 0, mid); lay(other == 1 ? two.narrow : two.others[0].line, mid, p.size() - 1);   // broad from Valencia half way, the other on to Madrid
        const int a = p.front(), b = p[mid], c = p.back(); Engine f(two);
        World w = *start; w.services.clear(); w.depots.clear(); w.last_id = 100;
        w.depots = {Depot{1, a, Holder::kRepublic, {100 * kTonne, 0, 0, 0, 100 * kTonne}, 1}, Depot{2, b, Holder::kRepublic, {0, 0, 0, 0, 100 * kTonne}, 1}, Depot{3, c, Holder::kRepublic}};
        CHECK(f.way(w, a, c, Holder::kRepublic).empty() && f.way(w, a, c, Holder::kRepublic, false, other).empty() && f.way(w, a, b, Holder::kRepublic, false, other).empty());
        CHECK(!f.way(w, a, b, Holder::kRepublic).empty() && !f.way(w, b, c, Holder::kRepublic, false, other).empty());
        CHECK(f.way(w, b, c, Holder::kRepublic, false, 3 - other).empty());    // nor is one of the other two a way through
        const Load food{40 * kTonne};
        CHECK(f.give(w, Holder::kRepublic, AddService{1, 3, food, 24, 0}) == Refusal::kNoWay);
        CHECK(f.give(w, Holder::kRepublic, AddService{1, 3, food, 24, 0, 1, other}) == Refusal::kNoWay);
        CHECK(f.give(w, Holder::kRepublic, AddService{2, 3, food, 24, 0}) == Refusal::kNoWay);
        CHECK(f.give(w, Holder::kRepublic, AddService{2, 3, food, 24, 0, 1, 7}) == Refusal::kNoWay);
        CHECK(f.give(w, Holder::kRepublic, AddService{1, 2, food, 24 * 20, 0}) == Refusal::kNone);
        CHECK(f.give(w, Holder::kRepublic, AddService{2, 3, food, 6, 0, 1, other}) == Refusal::kNone);
        f.run(w, 30); CHECK(depot(w, c).stock[kFood] == 0 && depot(w, b).stock[kFood] == 40 * kTonne);   // no engine for that line: the broad one will not do
        CHECK(count(w, What::kNoEngine) > 0);
        depot(w, b).engines_for(other) = 1;
        bool opened = true; int seen = 0;
        for (int i = 0; i < 60; ++i) {
            f.tick(w);
            for (const Train& x : w.trains) { seen += x.net == other; for (std::size_t k = 1; k < x.path.size(); ++k) { bool on = false; for (int d = 0; d < 6; ++d) on |= (two.line(x.net)[std::size_t(x.path[k - 1])] >> d & 1) && two.next(x.path[k - 1], d) == x.path[k]; CHECK(on); } }
            if (i % 7 == 0) opened &= load(two, save(w)).has_value();
        }
        CHECK(opened && seen > 0 && depot(w, c).stock[kFood] == 40 * kTonne);
        int broad = 0, rest = 0; for (const Depot& d : w.depots) broad += d.engines, rest += d.all_engines() - d.engines;
        for (const Train& x : w.trains) (x.net == kBroad ? broad : rest) += 1;
        CHECK(broad == 2 && rest == 1);
        if (!w.trains.empty()) { World x = w; x.trains[0].net = x.trains[0].net == kBroad ? std::uint8_t(other) : std::uint8_t(kBroad); CHECK(!load(two, save(x))); }
    }
    {   // a town whose line runs through the hexagon next door loads at the station there
        const auto p = e.way(*start, valencia, madrid, Holder::kRepublic); HexMap near = m;
        int town_hex = -1; for (int d = 0; d < 6; ++d) { const int n = near.next(madrid, d); if (n >= 0 && !near.rail[std::size_t(n)] && !near.narrow[std::size_t(n)] && near.town_at[std::size_t(n)] < 0) town_hex = n; }
        CHECK(town_hex >= 0); near.town_at[std::size_t(town_hex)] = int(near.towns.size()); near.towns.push_back({"Apeadero", town_hex});
        near.stations.clear(); CHECK(near.yard(town_hex, kBroad) < 0 && near.yard(madrid, kBroad) == madrid);
        near.stations = {{"Other", madrid, kBroad}}; CHECK(near.yard(town_hex, kBroad) == madrid && near.yard(town_hex, kNarrow) < 0);
        int beside = -1; for (int d = 0; d < 6; ++d) { const int n = near.next(town_hex, d); if (n >= 0 && n != madrid && near.rail[std::size_t(n)] == 0) beside = n; }
        near.rail[std::size_t(beside)] = 1; near.stations.push_back({"Apeadero", beside, kBroad}); CHECK(near.yard(town_hex, kBroad) == beside);   // its own name wins
        auto named = [&](const char* town, const char* station) { near.towns.back().name = town; near.stations.back().name = station; return near.yard(town_hex, kBroad) == beside; };
        CHECK(named("Peñarroya", "Penarroya-Pueblonuevo") && named("Mora", "Mora y Orgaz") && named("Puigcerdá", "Puigcerda") && named("el Poal", "Poal"));   // or one like it
        CHECK(!named("Mora", "Moraleja") && !named("Herreruela de Oropesa", "Oropesa"));                               // not a neighbour's
        near.towns.back().name = near.stations.back().name = "Apeadero";
        near.rail[std::size_t(beside)] = 0; near.stations.pop_back();
        Engine f(near); World w = *start; w.services.clear(); w.holder[std::size_t(town_hex)] = w.holder[std::size_t(madrid)];
        w.depots.push_back(Depot{++w.last_id, town_hex, Holder::kRepublic}); const int to = w.last_id, from = depot(w, valencia).id;
        CHECK(f.way(w, valencia, town_hex, Holder::kRepublic) == p);
        CHECK(f.give(w, Holder::kRepublic, AddService{from, to, {10 * kTonne}, 24 * 20, 0}) == Refusal::kNone);
        f.run(w, 4); CHECK(load(near, save(w)).has_value()); f.run(w, 60); CHECK(depot(w, town_hex).stock[kFood] == 10 * kTonne);
        const auto s = read_scenario(near, "depot Valencia engines 2 food 50\ndepot Apeadero engines 1\ntrain Valencia Apeadero every 12 at 1 priority 1 food 20", error); CHECK(s.has_value());
        near.stations.clear(); CHECK(!read_scenario(near, "depot Apeadero engines 1", error));
    }
    {   // two lines along the same side are two lines: a cut or a repair on one leaves the other
        const auto p = e.way(*start, valencia, madrid, Holder::kRepublic); HexMap both = m; both.narrow = both.rail; Engine f(both); World w = *start;
        const int l = f.link_between(p[5], p[6]); f.cut(w, l, 50, kNarrow);
        CHECK(f.open(w, p[5], p[6], Holder::kRepublic) && !f.open(w, p[5], p[6], Holder::kRepublic, kNarrow));
        f.cut(w, l, 20); CHECK(w.breaks.size() == 2 && !f.open(w, p[5], p[6], Holder::kRepublic)); CHECK(load(both, save(w)).has_value());
        f.run(w, 21); CHECK(w.breaks.size() == 1 && f.open(w, p[5], p[6], Holder::kRepublic) && !f.open(w, p[5], p[6], Holder::kRepublic, kNarrow));
        CHECK(!load(m, save(w)));                           // that break is on a line the real map does not have
    }
    {   // the scenario can say which gauge
        HexMap both = m; both.narrow = both.rail;
        const auto w = read_scenario(both, "date 1936 7 20\ndepot Valencia engines 2 narrow 3 food 50\ndepot Madrid engines 1\ntrain Valencia Madrid narrow every 12 at 1 priority 1 food 20\ntrain Valencia Madrid every 12 at 2 priority 1 food 20", error);
        CHECK(w.has_value()); if (w) CHECK(w->depots[0].engines == 2 && w->depots[0].all_engines() == 5 && w->services[0].net == kNarrow && w->services[1].net == kBroad);
        both.others = {{"mina", true, both.rail, both.twin}};
        const auto u = read_scenario(both, "depot Valencia engines 2 narrow 3 mina 4 food 50\ndepot Madrid engines 1\ntrain Valencia Madrid mina every 12 at 1 priority 1 food 20", error);
        CHECK(u.has_value()); if (u) CHECK(u->depots[0].engines_on(2) == 4 && u->services[0].net == 2);
        CHECK(!read_scenario(both, "depot Valencia engines 2 otra 3", error));
        HexMap none = m; none.narrow.assign(none.narrow.size(), 0);
        CHECK(!read_scenario(none, "depot Valencia engines 2\ndepot Madrid engines 1\ntrain Valencia Madrid narrow every 12 at 1 priority 1 food 20", error));
    }
    using syl::Echelon;
    const Holder R = Holder::kRepublic, N = Holder::kNational;
    {   // a latitude and a longitude find their hexagon
        CHECK(m.place(40.4168, -3.7038) == madrid); CHECK(m.place(39.4699, -.3763) == valencia);
        CHECK(m.distance(m.place(41.3874, 2.1686), barcelona) <= 1); CHECK(m.place(89, 0) < 0 && m.place(40, 100) < 0);
    }
    const std::string battle =
        "date 1936 11 7\n"
        "hold republic 40.9 -4.0 40.9 -3.0 40.36 -3.0 40.36 -4.0\n"
        "hold nationalist 40.36 -4.0 40.36 -3.0 39.8 -3.0 39.8 -4.0   # source: made up for the test\n"
        "unit 1a_Brigada republic infantry brigade 1 men 3000 country spain corps none at 40.4168 -3.7038 under 5a_Division\n"
        "unit 5a_Division republic infantry division 5 men pending country spain corps pending at pending under Cuerpo_de_Madrid\n"
        "unit Cuerpo_de_Madrid republic infantry corps VI men 200 country spain corps none at 40.45 -3.70 under none\n"
        "unit Columna_X republic militia pending none men 900 country spain corps cnt at 40.4168 -3.7038 under 5a_Division\n"
        "unit 1_Tabor nationalist infantry battalion pending men pending country morocco corps africa at 40.25 -3.75 under none\n";
    {   // the scenario says who is where, what is above it and whose the ground is
        auto w = read_scenario(m, battle, error); CHECK(w.has_value()); if (!w) std::puts(error.c_str());
        if (w) {
            CHECK(w->units.size() == 5); const Unit &brigade = w->units[0], &division = w->units[1], &corps = w->units[2], &column = w->units[3], &tabor = w->units[4];
            CHECK(brigade.name == "1a Brigada" && brigade.hex == madrid && brigade.men == 3000 && brigade.parent == division.id && brigade.formation.number == 1 && !brigade.formation.roman);
            CHECK(division.hex == -1 && division.men == kUnknownMen && division.parent == corps.id && division.formation.corps.empty());
            CHECK(corps.formation.roman && corps.formation.number == 6 && corps.formation.size == Echelon::kCorps && command(*w, corps) && !command(*w, brigade));
            CHECK(column.arm == Arm::kMilitia && column.formation.number == syl::kNoNumber && column.formation.size == Echelon::kPending && column.parent == division.id);
            CHECK(tabor.side == N && tabor.formation.number == 0 && tabor.men == kUnknownMen && w->holder[std::size_t(tabor.hex)] == N);
            CHECK(w->holder[std::size_t(madrid)] == R && start->holder[std::size_t(m.place(40.25, -3.75))] == R);   // the map has July
            CHECK(load(m, save(*w)).has_value() && fingerprint(*load(m, save(*w))) == fingerprint(*w));
            CHECK((stack(*w, madrid) == std::vector<std::int32_t>{brigade.id, column.id}));
        }
        const std::string one = "unit A republic infantry brigade 1 men 10 country spain corps none at 40.4168 -3.7038 under ";
        CHECK(read_scenario(m, one + "none", error));
        CHECK(!read_scenario(m, one + "B", error) && error.starts_with("line 1"));
        CHECK(!read_scenario(m, one + "A", error));                                    // itself
        CHECK(!read_scenario(m, one + "none\n" + one + "none", error));                // twice the same name
        CHECK(!read_scenario(m, one + "none\nhold republic 40 -4 41 -4 41 -3", error)); // too late
        CHECK(!read_scenario(m, "hold republic 40 -4 41 -4", error));
        CHECK(!read_scenario(m, "unit A republic tanks brigade 1 men 10 country spain corps none at 40.4 -3.7 under none", error));
        CHECK(!read_scenario(m, "unit A republic armor brigade 1 men 10 country Spain corps none at 40.4 -3.7 under none", error));
        CHECK(!read_scenario(m, "unit A republic armor brigade 1 men -3 country spain corps none at 40.4 -3.7 under none", error));
        CHECK(!read_scenario(m, "unit A republic armor brigade 1 men 10 country spain corps none at 38 1 under none", error));   // at sea
        CHECK(!read_scenario(m, "unit A republic armor brigade 1 men 10 country spain corps none at 40.4 -3.7 under B\nunit B nationalist armor brigade 1 men 10 country spain corps none at 40.2 -3.7 under none", error));
        const auto both = read_scenario(m, one + "none\nunit B nationalist infantry battalion 2 men 5 country spain corps none at 40.4168 -3.7038 under none", error);
        CHECK(both && both->holder[std::size_t(madrid)] == R && stack(*both, madrid).size() == 2);   // shared ground stays as it was
    }
    // a plain all round, to march and hold fronts on: every land hexagon alike and no rivers
    HexMap flat = m; for (auto& l : flat.land) if (l != syl::Land::kSea) l = syl::Land::kPlain; flat.river.assign(flat.river.size(), 0);
    const int mc = madrid % flat.w, mr = madrid / flat.w; auto at = [&](int c, int r) { return flat.hex(mc + c, mr + r); };
    World field = *start; field.services.clear(); field.depots.clear(); field.last_id = 0;
    for (int h = 0; h < flat.hexes(); ++h) if (field.holder[std::size_t(h)] != Holder::kNeutral && flat.land[std::size_t(h)] != syl::Land::kSea) field.holder[std::size_t(h)] = h / flat.w <= mr ? R : N;
    Engine g(flat);
    {   // stacks in a fixed order, the front from who holds what, and how much of it the units fill
        World w = field;
        const int battalion = raise(w, R, Echelon::kBattalion, 600, at(-8, 0)), brigade = raise(w, R, Echelon::kBrigade, 3000, at(-4, 0));
        const int division = raise(w, R, Echelon::kDivision, 9000, at(2, 0)), guns = raise(w, R, Echelon::kBrigade, 500, at(-8, 0), 0, Arm::kArtillery);
        raise(w, R, Echelon::kPending, 1750, at(8, 0)); raise(w, N, Echelon::kBrigade, 3000, at(-4, 1)); const int rear = raise(w, R, Echelon::kBrigade, 3000, at(0, -3));
        CHECK((stack(w, at(-8, 0)) == std::vector<std::int32_t>{guns, battalion}));
        const auto all = stacks(w); CHECK(all.size() == 6); for (std::size_t i = 1; i < all.size(); ++i) CHECK(all[i - 1].hex < all[i].hex);
        const Front f = front(flat, w);
        CHECK(!f.line.empty()); for (const Edge& e : f.line) CHECK(w.holder[std::size_t(e.republic)] == R && w.holder[std::size_t(e.national)] == N && flat.distance(e.republic, e.national) == 1);
        CHECK(covered(f, at(-8, 0), R) == 35 && covered(f, at(-4, 0), R) == 100 && covered(f, at(-4, 1), N) == 100 && covered(f, at(-6, 0), R) == 0);
        CHECK(covered(f, at(2, 0), R) == 100 && covered(f, at(3, 0), R) == 100 && covered(f, at(1, 0), R) == 50);   // a division spreads to two or three
        CHECK(covered(f, at(8, 0), R) == 50 && covered(f, at(0, -3), R) == -1 && unit(w, rear).hex == at(0, -3) && unit(w, brigade).hex == at(-4, 0) && unit(w, division).hex == at(2, 0));
        CHECK(cover(unit(w, division), true) == 0);
        // the enemy in the same hexagon, or a unit left on his ground: face to face all the same
        const int in = raise(w, N, Echelon::kBrigade, 3000, at(0, -8)); const Front g2 = front(flat, w);
        CHECK(covered(g2, at(0, -8), N) == 100 && covered(g2, at(0, -8), R) == 0 && covered(g2, at(1, -8), R) == 0 && in > 0);
    }
    {   // from far away the units are gathered under what is above them
        World w = field;
        const int corps = raise(w, R, Echelon::kCorps, 200, at(0, -4)), one = raise(w, R, Echelon::kDivision, kUnknownMen, at(0, -2), corps);
        const int a = raise(w, R, Echelon::kBrigade, 3000, at(-2, 0), one), b = raise(w, R, Echelon::kBrigade, 1000, at(4, 0), one), company = raise(w, R, Echelon::kCompany, 100, at(-2, 0), a);
        const int alone = raise(w, N, Echelon::kPending, 700, at(0, 2)); raise(w, R, Echelon::kBrigade, 900, -1, one);
        const auto of = [](const std::vector<Group>& gs, int head) { for (const Group& x : gs) if (x.head == head) return x; return Group{}; };
        const auto brigades = groups(flat, w, Echelon::kBrigade); CHECK(brigades.size() == 5 && of(brigades, a).men == 3100 && of(brigades, a).units == 2 && of(brigades, a).hex == at(-2, 0));
        CHECK(of(brigades, company).units == 0 && of(brigades, alone).men == 700 && of(brigades, alone).side == N);
        const auto divisions = groups(flat, w, Echelon::kDivision); CHECK(divisions.size() == 3 && of(divisions, one).units == 5 && of(divisions, one).men == 5000 && of(divisions, one).unknown == 1);
        CHECK(of(divisions, one).hex == at(-2, 0));          // on a hexagon of one of them, the nearest to their middle
        const auto corpses = groups(flat, w, Echelon::kCorps); CHECK(corpses.size() == 2 && of(corpses, corps).men == 5200 && of(corpses, corps).units == 6);
        CHECK(b > 0);
    }
    {   // orders to march are checked, take their time and say what happens
        World w = field;
        const int a = raise(w, R, Echelon::kBrigade, 3000, at(0, -12)), lost = raise(w, R, Echelon::kBrigade, 3000, -1), foe = raise(w, N, Echelon::kBrigade, 3000, at(3, 1));
        CHECK(g.give(w, N, MoveUnit{a, at(1, -12)}) == Refusal::kNotYours); CHECK(g.give(w, R, MoveUnit{999, at(1, -12)}) == Refusal::kUnknown);
        CHECK(g.give(w, R, MoveUnit{lost, at(1, -12)}) == Refusal::kOffMap); CHECK(g.give(w, R, MoveUnit{a, -1}) == Refusal::kNoWay);
        CHECK(g.give(w, R, MoveUnit{a, at(3, 1)}) == Refusal::kEnemy); CHECK(g.give(w, R, MoveUnit{a, at(0, 2)}) == Refusal::kNoWay);   // only one step into enemy ground
        CHECK(g.march_way(w, unit(w, a), at(10, -12)).size() == 10 && g.march_way(w, unit(w, a), at(3, 1)).empty());
        CHECK(g.give(w, R, MoveUnit{a, at(10, -12)}) == Refusal::kNone && unit(w, a).path.size() == 10 && count(w, What::kSetOut) == 1);
        g.run(w, 3); CHECK(unit(w, a).hex == at(3, -12)); g.run(w, 5); CHECK(unit(w, a).hex == at(8, -12));
        g.run(w, 16); CHECK(unit(w, a).hex == at(8, -12));       // eight hours a day and no more
        g.run(w, 2); CHECK(unit(w, a).hex == at(10, -12) && unit(w, a).path.empty() && count(w, What::kReached) == 1);
        g.run(w, 24);
        CHECK(g.give(w, R, MoveUnit{a, at(0, -12)}) == Refusal::kNone); g.run(w, 2); CHECK(g.give(w, R, MoveUnit{a, unit(w, a).hex}) == Refusal::kNone && unit(w, a).path.empty());
        const int b = raise(w, R, Echelon::kBrigade, 3000, at(-5, 0)); g.run(w, 24);
        CHECK(g.give(w, R, MoveUnit{b, at(-5, 1)}) == Refusal::kNone); g.run(w, 1);
        CHECK(unit(w, b).hex == at(-5, 1) && w.holder[std::size_t(at(-5, 1))] == R && count(w, What::kGroundTaken) == 1);
        // the enemy in the way: it goes round; the enemy at the end of the way: it stops where it is
        World x = field; const int c = raise(x, R, Echelon::kBrigade, 3000, at(0, -6));
        CHECK(g.give(x, R, MoveUnit{c, at(6, -6)}) == Refusal::kNone); raise(x, N, Echelon::kBattalion, 500, at(3, -6)); g.run(x, 8);
        CHECK(unit(x, c).hex == at(6, -6) && count(x, What::kStopped) == 0);
        g.run(x, 24); CHECK(g.give(x, R, MoveUnit{c, at(12, -6)}) == Refusal::kNone); raise(x, N, Echelon::kBattalion, 500, at(12, -6)); g.run(x, 12);
        CHECK(count(x, What::kStopped) == 1 && unit(x, c).path.empty() && unit(x, c).hex != at(12, -6));
        CHECK(foe > 0);
    }
    {   // mountains and rivers slow a march; horses and engines are quicker
        CHECK(march_minutes(flat, Arm::kInfantry, at(0, 0), at(1, 0)) == 60 && march_minutes(flat, Arm::kCavalry, at(0, 0), at(1, 0)) == 40 && march_minutes(flat, Arm::kArmor, at(0, 0), at(1, 0)) == 30);
        HexMap rough = flat; rough.land[std::size_t(at(1, 0))] = syl::Land::kMountain; rough.river[std::size_t(at(0, 0))] = 1; rough.road[std::size_t(at(0, 0))] = 0;
        CHECK(march_minutes(rough, Arm::kInfantry, at(0, 0), at(1, 0)) == 180); rough.road[std::size_t(at(0, 0))] = 1; CHECK(march_minutes(rough, Arm::kInfantry, at(0, 0), at(1, 0)) == 120);
    }
    {   // the same orders give the same war with units marching, saved halfway through a stretch
        const auto base = read_scenario(m, battle, error); CHECK(base.has_value());
        if (base) {
            World a = *base; const int far = m.place(40.75, -3.6);
            CHECK(e.give(a, R, MoveUnit{a.units[0].id, far}) == Refusal::kNone && e.give(a, R, MoveUnit{a.units[3].id, far}) == Refusal::kNone);
            World b = a; e.run(a, 80); e.run(b, 3); CHECK(!b.units[0].path.empty());
            auto c = load(m, save(b)); CHECK(c.has_value()); if (c) { Engine fresh(m); fresh.run(*c, 77); CHECK(fingerprint(a) == fingerprint(*c)); }
            CHECK(a.units[0].hex == far && a.units[3].hex == far);
        }
    }
    {   // a save with no units, written before there were any, still opens
        World w = *start; e.run(w, 30); std::string s = save(w); s[4] = 2; s.resize(s.size() - 4);
        const auto old = load(m, s); CHECK(old && old->units.empty() && fingerprint(*old) == fingerprint(w));
    }
    {   // a file cannot put units where they cannot be
        World w = field; const int a = raise(w, R, Echelon::kDivision, 9000, at(0, -3)), b = raise(w, R, Echelon::kBrigade, 3000, at(0, -3), a);
        CHECK(g.give(w, R, MoveUnit{b, at(5, -3)}) == Refusal::kNone); CHECK(load(flat, save(w)).has_value());
        auto bad = [&](auto&& spoil) { World x = w; spoil(x.units[0], x.units[1]); return !load(flat, save(x)).has_value(); };
        CHECK(bad([&](Unit& x, Unit& y) { x.parent = y.id; }));                        // a ring
        CHECK(bad([&](Unit&, Unit& y) { y.parent = 77; }));
        CHECK(bad([&](Unit& x, Unit&) { x.side = N; }));
        CHECK(bad([&](Unit&, Unit& y) { y.path[1] = at(9, 9); }));
        CHECK(bad([&](Unit&, Unit& y) { y.done = 60; }));
        CHECK(bad([&](Unit&, Unit& y) { y.marched = kMarchDay + 1; }));
        CHECK(bad([&](Unit&, Unit& y) { y.hex = -2; }));
        CHECK(bad([&](Unit&, Unit& y) { y.men = -7; }));
        CHECK(bad([&](Unit& x, Unit& y) { y.id = x.id; }));
        CHECK(bad([&](Unit&, Unit& y) { y.name.clear(); }));
        const std::string s = save(w); std::mt19937 r(11);
        for (int i = 0; i < 2000; ++i) { std::string t = s; for (int k = 0; k < 3; ++k) t[t.size() - 1 - r() % 220] ^= char(1 << r() % 8); if (auto x = load(flat, t)) { g.run(*x, 30); front(flat, *x); groups(flat, *x, Echelon::kDivision); stacks(*x); } }
    }
    {   // cost with 2,000 units on the map, half of them marching
        World w = *start; std::mt19937 r(5); std::vector<int> ground[2];
        for (int h = 0; h < m.hexes(); ++h) if (m.land[std::size_t(h)] != syl::Land::kSea && (w.holder[std::size_t(h)] == R || w.holder[std::size_t(h)] == N)) ground[w.holder[std::size_t(h)] == N].push_back(h);
        int army = 0, above = 0;
        for (int i = 0; i < 2000; ++i) {
            const int s = i / 1000, n = i % 1000; const Holder side = s ? N : R;
            if (n % 100 == 0) above = army = raise(w, side, Echelon::kCorps, 300, ground[s][r() % ground[s].size()]);
            else if (n % 10 == 0) above = raise(w, side, Echelon::kDivision, 500, ground[s][r() % ground[s].size()], army);
            else raise(w, side, Echelon::kBrigade, 3000, ground[s][r() % ground[s].size()], above);
        }
        CHECK(w.units.size() == 2000);
        auto t0 = std::chrono::steady_clock::now(); const auto all = stacks(w); const double st = ms(t0);
        t0 = std::chrono::steady_clock::now(); std::size_t seen = 0; for (const auto& s : all) seen += stack(w, s.hex).size(); const double each = ms(t0) / double(all.size()); CHECK(seen == 2000);
        t0 = std::chrono::steady_clock::now(); const Front f = front(m, w); const double fr = ms(t0);
        t0 = std::chrono::steady_clock::now(); const auto gs = groups(m, w, Echelon::kDivision); const double gr = ms(t0); CHECK(!gs.empty() && !f.line.empty());
        int ordered = 0, asked = 0; t0 = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < w.units.size(); i += 2) { const Unit& u = w.units[i]; const int to = m.hex(u.hex % m.w + int(r() % 21) - 10, u.hex / m.w + int(r() % 21) - 10); ++asked; ordered += e.give(w, u.side, MoveUnit{u.id, to}) == Refusal::kNone; }
        const double order = ms(t0) / asked;
        double hour = 0, worst = 0;
        for (int i = 0; i < 240; ++i) { t0 = std::chrono::steady_clock::now(); e.tick(w); const double one = ms(t0); hour += one / 240; worst = std::max(worst, one); }
        CHECK(ordered > 300 && load(m, save(w)).has_value());
        const int from = raise(w, R, Echelon::kBrigade, 3000, valencia);   // a march right across a side's ground, and one with no way
        t0 = std::chrono::steady_clock::now(); CHECK(e.give(w, R, MoveUnit{from, m.place(40.65, -3.6)}) == Refusal::kNone); const double across = ms(t0);
        t0 = std::chrono::steady_clock::now(); CHECK(e.give(w, R, MoveUnit{from, town(m, "Bilbao")}) == Refusal::kNoWay); const double none = ms(t0);
        std::printf("a march order from Valencia to the Sierra %.2f ms, one with no way %.2f ms, the worst hour %.3f ms\n", across, none, worst);
        std::printf("2,000 units: stacks %.2f ms, one stack %.3f ms, front %.2f ms, groups %.2f ms, a march order %.3f ms, an hour with %d marching %.3f ms\n", st, each, fr, gr, order, ordered, hour);
    }
    {   // speed: the whole war, 20 July 1936 to 1 April 1939, with many more trains
        World w = *start; for (Depot& d : w.depots) { d.engines = 60; for (auto& k : d.stock) k = 2'000'000 * kTonne; }
        for (const Depot& a : std::vector<Depot>(w.depots)) for (const Depot& b : std::vector<Depot>(w.depots)) if (a.id != b.id && a.side == b.side) e.give(w, a.side, AddService{a.id, b.id, {100 * kTonne}, 12, int(a.id) % 12, 1});
        const int hours = 985 * 24; std::size_t most = 0; const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < hours; ++i) { e.tick(w); most = std::max(most, w.trains.size()); }
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        for (const Depot& d : w.depots) for (int k = 0; k < 6; ++k) e.cut(w, e.link(d.hex, k), 24 * 400);  // and with everything cut
        const auto t1 = std::chrono::steady_clock::now(); e.run(w, 24 * 100); const double cut = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count(); CHECK(cut < 20);
        std::printf("a hundred days with every depot cut off: %.2f s\n", cut);
        std::printf("whole war: %d hours, %zu services, up to %zu trains at once, %.2f s (%.3f ms a day)\n", hours, w.services.size(), most, s, s * 1000 / 985);
    }
    std::puts(failures ? "engine: FAILED" : "engine: all promises hold");
    return failures ? 1 : 0;
}
