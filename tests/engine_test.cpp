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
