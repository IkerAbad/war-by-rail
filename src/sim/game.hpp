// Game state and rules. Pure C++, no graphics, deterministic: the same seed and
// the same orders give the same game. Between platforms std::pow may differ in the
// last bit, so compare outcomes, not the bytes of two saves.
#pragma once
#include "data.hpp"
#include <map>
#include <optional>
#include <string>
#include <utility>

namespace syl {

// Where a crate or a hundred recruits came from: 0 initial reserves,
// >0 building id, <0 the zone -(zone+1) where the men were enlisted.
using Origin = std::int32_t;
constexpr Origin origin_zone(int z) { return -(z + 1); }

struct Lot { Origin from; double qty; };
using Lots = std::vector<Lot>;
double total(const Lots& l);
void merge(Lots& into, Origin from, double qty);

struct Mix {                                               // battalions of a division, in order of appearance
    std::array<std::pair<Battalion, int>, kBattalions> item{};
    int n = 0;
    void add(Battalion b, int count = 1);
    int count(Battalion b) const;
    auto begin() const { return item.begin(); }
    auto end() const { return item.begin() + n; }
};
struct MixStats { double attack = 0, defence = 0, ammo = 0; int men = 0, size = 0, speed = 2, weeks = 2; std::array<double, kEnemyGoods> abstract{}; };
MixStats stats(const Mix& m);
std::vector<GoodAmount> needs(const Mix& m);               // goods to raise it, in order of appearance

struct Template {
    std::string name;
    std::vector<std::array<Battalion, 4>> regiments;
    std::array<Battalion, 3> support{kEmpty, kEmpty, kEmpty};
    Mix mix() const;
};

struct Event { int week; std::string text; };
using Provenance = std::array<Lots, kGoods>;

enum : int { kDepotFull = -1, kDepotFar = -2 };
struct Unit {
    int id = 0; Side side = kRepublic; std::string name; Mix mix; int zone = 0;
    double men = 100, ammo = 85, food = 90, morale = 80, xp = 0;
    bool ready = true; int depot = kDepotFar;
    std::optional<Provenance> from; std::vector<Event> history;
};

struct Zone { Side owner = kRepublic; double trench = 0; };

struct EnemyForming { std::string name; Mix mix; int weeks; };
struct SideState {
    std::array<double, kEnemyGoods> stock{}; double recruits = 0; std::array<int, kEnemyGoods> workshops{}; double works = 0;
    std::array<bool, kTechs> tech{}; std::array<double, kTechs> progress{}; std::vector<Tech> researching;
    std::vector<Template> designs; std::vector<EnemyForming> forming; int raised = 0; long losses = 0;
};

struct Site { int id = 0; Building kind{}; int zone = 0, level = 1; Good product = kNoGood; bool broken = false; double made = 0;
              bool automatic = false; };                    // an arms plant that chooses what to make
struct Output { Good good = kNoGood; double qty = 0, max = 0; Good missing = kNoGood; bool full = false; bool active = false; };

enum class Job : std::int8_t { kBuild, kUpgrade, kRepair, kRail };
struct Work { int id = 0; Job job{}; Building kind = kNoBuilding; int target = -1, zone = 0; double steel = 0; int weeks = 1, left = 1; bool started = false; std::string name; };

struct Raising {                                           // a division being raised
    int id = 0; std::string name, design; Mix mix; std::vector<GoodAmount> need; Provenance got; int drill = -1; int zone = 0, since = 0;
};

enum Priority : std::int8_t { kFront, kDivisions, kIndustry, kWorks = -1 };
struct Shipment { Good good; double qty; std::vector<int> path; Priority why; };  // path: destination first
struct Shortage { double qty = 0, blocked = 0; };
struct Transport {
    std::map<int, int> depot_of;                           // unit id -> building id or kDepotFull / kDepotFar
    std::vector<double> used, stuck; std::vector<Shipment> sent; std::array<Shortage, kGoods> missing{};
};

struct Logistics {
    int last_id = 0;
    std::vector<Site> sites; std::vector<Output> out;       // out[i] is what sites[i] did last
    std::vector<int> rail;                                  // level per edge
    std::vector<std::array<Lots, kGoods>> stock;            // per zone
    std::vector<Work> works; std::vector<Raising> raising;
    std::array<Priority, 3> order{kFront, kDivisions, kIndustry};
    double wounded = 0;
};

struct Factor { bool good; std::string text; };
struct Odds { double attack = 0, defence = 0, ratio = 0, chance = 0; };
struct Battle {
    Side side; int zone; bool won; double chance; std::vector<int> attackers, defenders; long attacker_losses = 0, defender_losses = 0;
    long attacker_wounded = 0, defender_wounded = 0;        // the part of the losses a hospital can recover
    std::vector<std::string> destroyed; int line = 0;       // line: lines left in Madrid when one falls, else 0
    std::vector<Factor> factors;
};
struct Verdict { Side winner; std::string text; };

struct Forecast { Transport t; std::vector<double> capacity; std::vector<Site> sites; std::vector<Output> out; std::vector<std::array<Lots, kGoods>> stock; };
struct Flow { double have = 0, in = 0, out = 0; };
using Balance = std::array<Flow, kGoods>;

class Game {
public:
    Game(Side player, int difficulty, std::uint32_t seed);
    Game() = default;

    int week = 1, difficulty = 1, last_unit = 0, enemy_cap = 0;
    Side player = kRepublic; std::uint32_t rng = 0;
    int madrid_lines = 3, madrid_week = 0;
    std::vector<Unit> units; std::vector<Zone> zones; std::array<SideState, 2> sides; Logistics log;
    std::vector<Battle> battles;                            // of the last week
    std::vector<std::string> news; Transport last; std::optional<Verdict> over;
    std::uint32_t tutorial = 0;

    // --- queries
    bool owns(int z, Side s) const { return zones[z].owner == s; }
    bool front(int z) const { return front(z, zones[z].owner); }
    bool front(int z, Side s) const;
    int stacked(int z) const;
    std::vector<int> units_in(int z) const;                 // indices
    int unit_index(int id) const;
    const Site* site(int id) const;
    Site* site(int id) { return const_cast<Site*>(std::as_const(*this).site(id)); }
    bool has(Side s, Tech t) const { return sides[s].tech[t]; }
    bool mine(Tech t) const { return has(player, t); }
    bool open(Tech t) const;
    int points(Side s) const;
    double stock(int z, Good g) const { return total(log.stock[z][g]); }
    std::vector<int> reach(const Unit& u) const;            // zones, in the order they are found
    double danger(int z, Side s) const;
    Odds odds(const std::vector<int>& attackers, int z, std::vector<Factor>* why = nullptr) const;
    bool blocked(Side s, const Mix& m) const;               // needs something not researched yet
    bool works_here(const Site& s) const { return owns(s.zone, player) && !s.broken; }
    double capacity(const Site& s) const;
    Recipe recipe(const Site& s) const;
    double edge_capacity(int e) const;
    int depot_range() const { return mine(kFarDepots) ? 3 : 2; }
    int crews() const { return mine(kRailCorps) ? 4 : 3; }
    int build_weeks(int w) const { int r = w - (mine(kRailCorps) ? 1 : 0); return r < 1 ? 1 : r; }
    int slots_used(int z) const;
    std::string why_not(Building k, int z) const;           // empty string: it can be built
    bool can_build(Building k, int z) const { return owns(z, player) && !kBuildingInfo[k].fixed && why_not(k, z).empty(); }
    bool in_works(Job j, int target) const;
    std::string origin_name(Origin o) const;
    std::string site_name(const Site& s) const;
    Forecast forecast() const;
    Balance balance(const Forecast& f) const;
    double food_need(const Unit& u) const; double ammo_need(const Unit& u) const;

    // --- player orders. An illegal one changes nothing: move and raise return false, attack a
    // battle without attackers and the works a null pointer. A Work* is valid until the next order.
    bool move(int unit, int z);
    Battle attack(const std::vector<int>& attackers, int z, bool keep_front);
    const Work* build(Building k, int z); const Work* upgrade(int site); const Work* repair(int site); const Work* lay_rail(int a, int b);
    void cancel_work(int id);
    bool raise(const Template& t, int z); void cancel_raising(int id);
    void set_product(int site, Good g); void set_automatic(int site);
    void end_week();

    // --- shared with the tests and the AI
    void ai_military(Side s);

private:
    double random();
    bool relocate(int unit, int z);
    void choose_products();
    void collect(std::array<int, kZones> places);
    std::array<int, kZones> training_places() const;
    Unit& add_unit(Side s, std::string name, Mix m, int z);
    double strength(const Unit& u, bool attacking, Terrain t, double trench, bool enemy_at) const;
    Battle fight(std::vector<int> attackers, int z, bool keep_front);
    int retreat(const Unit& u) const;
    // enemy economy
    double enemy_rate(Side s, EnemyGood g) const; int enemy_recruits(Side s) const;
    void enemy_plan(Side s); void enemy_economy(Side s); void enemy_workshops(Side s);
    std::vector<bool> connected(Side s) const;
    // logistics
    Site& add_site(Building k, int z, int level = 1);
    void put(int z, Good g, double q, Origin from = 0); Lots take(int z, Good g, double q);
    double level_factor(const Site& s) const; double tech_factor(const Site& s) const;
    void produce(); void do_works(); Transport transport(); void supply(const Transport& t); void drill(); void research();
    std::map<int, int> assign_depots() const;
    const Work* add_work(Work w);
    template <class Ok, class Free> std::vector<int> route(int from, Ok ok, Free free) const;
    void after_battles(const std::vector<Zone>& before); void arrivals(); void finish();
};

std::string save(const Game& g);
bool load(Game& g, std::string_view bytes);

std::string number(double v);                               // 12345 -> "12.345"
std::string amount(Good g, double crates);
}  // namespace syl
