// The state of the war on the map of Spain: plain data, no logic and no pointers, so it can be
// copied, saved and compared. Everything is a whole number (kilograms, minutes, hexagons): the
// same orders give the same war on every machine.
//
// To add a system: put its data here, list its fields, and run it from Engine::tick.
#pragma once
#include "../sim/formation.hpp"
#include "../sim/hexmap.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace war {
using syl::Holder;
using syl::HexMap;
using syl::kBroad;
using syl::kNarrow;

enum Cargo : std::uint8_t { kFood, kAmmo, kArms, kFuel, kCoal, kMaterials, kCargoes };
using Load = std::array<std::int64_t, kCargoes>;            // kilograms of each

struct Depot {
    std::int32_t id = 0, hex = 0;
    Holder side = Holder::kNobody;
    Load stock{};
    std::int32_t engines = 0;                              // locomotives waiting here, broad gauge
    std::vector<std::int32_t> other_engines;               // those of networks 1 and up: none runs on another's line
    std::int32_t& engines_for(int net) { if (!net) return engines; if (other_engines.size() < std::size_t(net)) other_engines.resize(std::size_t(net)); return other_engines[std::size_t(net - 1)]; }
    std::int32_t engines_on(int net) const { return !net ? engines : other_engines.size() < std::size_t(net) ? 0 : other_engines[std::size_t(net - 1)]; }
    std::int32_t all_engines() const { std::int32_t t = engines; for (auto n : other_engines) t += n; return t; }
    template <class A> void fields(A& a) { a(id, hex, side, stock, engines); if (a.version >= 2) a(other_engines); }
};

// A line of the timetable: a train that leaves again and again with the same load.
struct Service {
    std::int32_t id = 0, from = 0, to = 0;                 // depots
    Load load{};                                           // what it should carry
    std::int32_t every = 24, next = 0;                     // hours between trains; hour of the next one
    std::uint8_t priority = 1;                             // 0 goes first, 2 last
    bool running = true, warned = false;                   // warned: already said why it cannot leave
    std::int32_t minutes = 0, tried = -1;                  // the trip on the timetable; World::network when no way was found
    std::uint8_t net = kBroad;                             // see HexMap::nets
    template <class A> void fields(A& a) { a(id, from, to, load, every, next, priority, running, warned, minutes, tried); if (a.version >= 2) a(net); }
};

struct Train {
    std::int32_t id = 0, service = 0, from = 0, to = 0;    // to: the depot it is heading for
    Holder side = Holder::kNobody;
    std::uint8_t priority = 1;
    Load load{};
    std::vector<std::int32_t> path;                        // hexagons, from where it set out to where it goes
    std::int32_t at = 0, done = 0;                         // step of the path, minutes spent on the next stretch
    std::int32_t due = 0, held = 0;                        // minute of arrival on the timetable; minutes lost waiting
    bool home = false, halted = false;                     // home: on its way back; halted: no way on
    std::int32_t tried = -1;                               // World::network when no way was found
    std::uint8_t net = kBroad;
    std::int32_t hex() const { return path[std::size_t(at)]; }
    template <class A> void fields(A& a) { a(id, service, from, to, side, priority, load, path, at, done, due, held, home, halted, tried); if (a.version >= 2) a(net); }
};

// A cut in the line, at one exact side of one hexagon.
struct Break {
    std::int32_t link = 0, hours = 0;                      // see Engine::link; hours of work left
    std::uint8_t net = kBroad;                             // whose line, of those that may run there
    template <class A> void fields(A& a) { a(link, hours); if (a.version >= 2) a(net); }
};

// What a unit mostly is. Saved as a number: only add at the end.
enum class Arm : std::uint8_t { kPending, kInfantry, kMilitia, kCavalry, kArtillery, kArmor, kEngineers, kMachineGun, kAntiTank, kAntiAir, kTransport, kMedical, kArms };

constexpr std::int32_t kUnknownMen = -1;

// A body of troops, or the command above others. Units keep the order they were raised in, by id.
struct Unit {
    std::int32_t id = 0;
    std::string name;
    Holder side = Holder::kNobody;
    Arm arm = Arm::kPending;
    syl::Formation formation{};                            // size, number, country and corps
    std::int32_t men = kUnknownMen;                        // its own: never those of the units under it
    std::int32_t hex = -1;                                 // -1: nobody knows where it was, so it is not on the map
    std::int32_t parent = 0;                               // the unit above; 0: none
    std::vector<std::int32_t> path;                        // hexagons still to be entered, the next one first
    std::int32_t done = 0, marched = 0;                    // minutes spent on the next stretch; minutes marched today
    template <class A> void fields(A& a) { a(id, name, side, arm, formation, men, hex, parent, path, done, marched); }
};

// Everything that happens is written here with its place, its hour and what it cost; the
// screens turn it into words. a and b mean what the comment of each kind says.
enum class What : std::uint8_t {
    kDeparted,       // a: kilograms, b: depot it goes to
    kArrived,        // a: kilograms, b: minutes late
    kNoEngine,       // who: service
    kNoCoal,         // who: service, a: kilograms it needs
    kNothingToLoad,  // who: service
    kNoWay,          // who: service
    kSkipped,        // who: service; the next train is due and this one never left
    kHalted,         // who: train; the line ahead is cut and there is no way round
    kTurnedBack,     // who: train, a: kilograms, b: depot it cannot reach any more, no longer ours
    kBroughtBack,    // who: train, a: kilograms it could not deliver
    kRerouted,       // who: train, a: minutes longer than the timetable
    kResumed,        // who: train
    kTrainLost,      // who: train, a: kilograms
    kLineCut,        // who: link, a: hours of work, b: network
    kLineRepaired,   // who: link, b: network
    kDepotLost,      // who: depot, a: kilograms, b: locomotives
    kSetOut,         // who: unit, a: hexagons to march, b: hexagon it goes to
    kReached,        // who: unit
    kStopped,        // who: unit, b: hexagon it can no longer reach
    kGroundTaken,    // who: unit
    kKinds
};
struct Event {
    std::int32_t hour = 0, hex = 0, who = 0;
    What what = What::kDeparted;
    Holder side = Holder::kNobody;
    std::int64_t a = 0, b = 0;
    template <class A> void fields(A& x) { x(hour, hex, who, what, side, a, b); }
};

struct World {
    std::int32_t hour = 0, last_id = 0;                    // hours since the scenario starts
    std::int32_t network = 0;                              // grows when a line may have opened: only then is it worth searching again
    std::uint64_t dice = 1;                                // the only source of chance
    std::string scenario;
    std::int32_t year = 1936, month = 7, day = 20;         // of hour 0
    std::vector<Holder> holder;                            // who has each hexagon now
    std::vector<Depot> depots;
    std::vector<Service> services;
    std::vector<Train> trains;
    std::vector<Break> breaks;                             // in order of link, then network
    std::vector<Event> log;
    std::vector<Unit> units;                               // in order of id
    template <class A> void fields(A& a) { a(hour, last_id, network, dice, scenario, year, month, day, holder, depots, services, trains, breaks, log); if (a.version >= 3) a(units); }
};

inline std::int64_t total(const Load& l) { std::int64_t t = 0; for (auto k : l) t += k; return t; }
template <class T> auto* find(std::vector<T>& v, std::int32_t id) { for (T& x : v) if (x.id == id) return &x; return static_cast<T*>(nullptr); }
template <class T> const T* find(const std::vector<T>& v, std::int32_t id) { for (const T& x : v) if (x.id == id) return &x; return nullptr; }
}  // namespace war
