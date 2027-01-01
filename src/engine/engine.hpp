// The rules that move the world. An Engine holds the map and working memory, never game state:
// one Engine can run any number of worlds.
//
//   give()  the only way to change the world from outside: player, computer and network alike
//   tick()  one hour; the systems always run in the same order
//   ahead() the same rules on a copy, to show the player what will happen
#pragma once
#include "world.hpp"
#include <optional>
#include <variant>

namespace war {

constexpr std::int64_t kTonne = 1000, kTrainLoad = 300 * kTonne;
constexpr std::int64_t kCoalPerHex = 80;                    // kilograms a locomotive burns in one hexagon
constexpr int kSingleTrack = 2, kDoubleTrack = 6;           // trains an hour on one stretch, both ways together
constexpr std::size_t kLogLimit = 20000;

// --- orders ---------------------------------------------------------------------------
struct AddService { int from, to; Load load; int every, first, priority = 1, net = kBroad; };
struct SetService { int id, priority; bool running; };
struct RemoveService { int id; };                           // trains already out finish their trip
using Order = std::variant<AddService, SetService, RemoveService>;

enum class Refusal { kNone, kNotYours, kUnknown, kTooHeavy, kNothing, kBadTimes, kNoWay };

int minutes_to(const HexMap& map, int hex);                 // time a goods train needs for the stretch that ends there

class Engine {
public:
    explicit Engine(const HexMap& map);
    const HexMap& map() const { return map_; }

    Refusal give(World& w, Holder side, const Order& order);
    void tick(World& w);
    void run(World& w, int hours) { for (int i = 0; i < hours; ++i) tick(w); }
    World ahead(const World& w, int hours);                 // its log holds only what is to come

    // --- what other systems do to the railway
    void cut(World& w, int link, int hours, int net = kBroad);
    void capture(World& w, int hex, Holder side);

    // --- asking
    int link(int hex, int side) const;                      // one number for a stretch of line, from either end; -1 outside
    int link_between(int a, int b) const;
    bool open(const World& w, int a, int b, Holder side, int net = kBroad) const;  // can a train of that side pass?
    int minutes(int a, int b) const { (void)a; return minutes_to(map_, b); }
    // the quickest on one network, or empty; mended: as if nothing were cut. a and b may be towns next to their station
    std::vector<std::int32_t> way(const World& w, int a, int b, Holder side, bool mended = false, int net = kBroad);
    int minutes(const std::vector<std::int32_t>& path, std::size_t from = 0) const;

private:
    void repair(World& w); void depart(World& w); void move(World& w); void arrive(World& w, Train& t, int minute);
    bool plan(World& w, Train& t);
    void say(World& w, What what, int hex, Holder side, int who, std::int64_t a = 0, std::int64_t b = 0);

    const HexMap& map_;
    std::vector<std::int32_t> cost_, from_, stamp_; std::int32_t search_ = 0;  // for way()
    std::vector<std::uint8_t> used_; std::vector<std::int32_t> touched_;       // trains on each stretch this hour
};

// --- files ------------------------------------------------------------------------------
std::string save(const World& w);
std::optional<World> load(const HexMap& map, std::string_view file);           // nothing if it is damaged
std::uint64_t fingerprint(const World& w);                                     // equal for equal worlds
std::optional<World> read_scenario(const HexMap& map, std::string_view text, std::string& error);
}  // namespace war
