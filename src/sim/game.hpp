// Game state and rules. Pure C++, no graphics, deterministic: the same seed and
// the same orders give the same game. Between platforms std::pow may differ in the
// last bit, so compare outcomes, not the bytes of two saves.
#pragma once
#include "data.hpp"
#include "formation.hpp"
#include "text.hpp"
#include <algorithm>
#include <cmath>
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

enum Stance : std::int8_t { kNormalStance, kHoldFast, kElastic, kStances };
enum Care : std::int8_t { kFirst, kNormalCare, kSaving, kCares };
enum Plan : std::int8_t { kPlainAttack, kBarrage, kNightAttack, kPlans };
enum : int { kDepotFull = -1, kDepotFar = -2 };
struct Unit {
    int id = 0; Side side = kRepublic; std::string name; Mix mix; int zone = 0;
    double men = 100, ammo = 85, food = 90, morale = 80, xp = 0;
    bool ready = true; int depot = kDepotFar;
    std::optional<Provenance> from; std::vector<Event> history;
    Stance stance = kNormalStance; Care care = kNormalCare;  // standing orders of the player
    Formation formation{};
};

constexpr double kDry = 15;                                // with less ammunition a division fights at less than half
constexpr double kStarved = 15;                            // with less food morale falls every week
constexpr double kFrontAmmo = 9, kRearAmmo = 2, kWeekFood = 24;  // spent in a week in which nobody fights
// What a division spends in a week in which nobody fights, and the whole days until it falls
// to kDry or kStarved at that rate. A battle takes much more.
double quiet_ammo(const Unit& u, bool front); double quiet_food(const Unit& u);
int quiet_days(const Unit& u, bool front); int food_days(const Unit& u);

struct Zone { Side owner = kRepublic; double trench = 0; };

struct EnemyForming { std::string name; Mix mix; int weeks; Formation formation{}; };
struct SideState {
    std::array<double, kEnemyGoods> stock{}; double recruits = 0; std::array<int, kEnemyGoods> workshops{}; double works = 0;
    std::array<bool, kTechs> tech{}; std::array<double, kTechs> progress{}; std::vector<Tech> researching;
    std::vector<Template> designs; std::vector<EnemyForming> forming; int raised = 0; long losses = 0;
};

struct Site { int id = 0; Building kind{}; int zone = 0, level = 1; Good product = kNoGood; bool broken = false; double made = 0;
              bool automatic = false;                       // an arms plant that chooses what to make
              bool paused = false;                          // closed by the player to free its workers
              double harm = 0; };                           // part of it out of action, 0 to 1; broken: all of it                       // closed by the player to free its workers
struct Output { Good good = kNoGood; double qty = 0, max = 0; Good missing = kNoGood; bool full = false; bool active = false; };

enum class Job : std::int8_t { kBuild, kUpgrade, kRepair, kRail, kMend };
struct Work { int id = 0; Job job{}; Building kind = kNoBuilding; int target = -1, zone = 0; double steel = 0; int weeks = 1, left = 1; bool started = false; std::string name; };

struct Raising {                                           // a division being raised
    int id = 0; std::string name, design; Mix mix; std::vector<GoodAmount> need; Provenance got; int drill = -1; int zone = 0, since = 0; std::int8_t course = 1;  // course: the training law when it began
    Formation formation{};
};

enum Priority : std::int8_t { kFront, kDivisions, kIndustry, kCities, kPriorities, kTrade = 10, kWorks = -1 };
struct Shipment { Good good; double qty; std::vector<int> path; Priority why; };  // path: destination first
struct Shortage { double qty = 0, blocked = 0; };
struct Transport {
    std::map<int, int> depot_of;                           // unit id -> building id or kDepotFull / kDepotFar
    std::vector<double> used, stuck; std::vector<Shipment> sent; std::array<Shortage, kGoods> missing{};
    double road = 0, road_max = 0, no_truck = 0;            // the same for roads and trucks
    std::map<int, int> hops; double trucks_wanted = 0;      // unit id -> zones from its depot; trucks to serve them all
    double work = 0, work_max = 0, no_engine = 0;           // wagons times rail sections; wagons left without a locomotive
};

struct Logistics {
    int last_id = 0;
    std::vector<Site> sites; std::vector<Output> out;       // out[i] is what sites[i] did last
    std::vector<int> rail;                                  // level per edge
    std::vector<std::array<Lots, kGoods>> stock;            // per zone
    std::vector<Work> works; std::vector<Raising> raising;
    std::array<Priority, kPriorities> order{kFront, kDivisions, kCities, kIndustry};
    double engines = 8;                                     // locomotives; a workshop adds fractions
    std::vector<double> harm;                               // per edge, 0 to 1: part of the line cut
    double trucks = 160; std::int8_t truck_share = 1;       // share on the roads: a quarter, half or three quarters
    double wounded = 0; bool cold = false;                  // cold: the trains ran out of coal last week
};

// What happened somewhere, kept with all its detail for the reports and the map.
enum class Kind : std::int8_t { kRaidSite, kRaidLine, kBreakdown, kRiot, kStrike, kBattle, kKinds };
struct Loss { enum What : std::int8_t { kEngines, kTrucks, kTrack, kCargo, kStore, kDead, kHurt, kWhats } what; double qty; Good good = kNoGood; };
struct Toll { std::string name; bool ours; double men = 0, ammo = 0; std::array<double, 4> arms{}; };  // arms: rifles, machine guns, guns, tanks (crates)
struct Incident {
    int id = 0, week = 0; Kind kind{}; int zone = -1, edge = -1, site = 0; Building building = kNoBuilding;
    double at = .5, side = 0;                               // along the line, or the spot inside the zone
    double harm = 0, before = 0, after = 0; int planes = 0, downed = 0; bool repelled = false;
    std::vector<Loss> loss; std::vector<Toll> toll;
    bool ours = false, won = false; double chance = 0; int line = 0;  // battles: ours, the player attacked
};

// The home front: laws, workers, public support and trade.
struct Purchase { int id = 0, item = 0, left = 0; bool border = false; };
struct Home {
    double support = 62, mood = 0, funds = 40, fed = 1, enlisted = 0;  // enlisted: hundreds of workers gone to the army
    std::array<std::int8_t, kLaws> law{0, 1, 1, 0, 0, 1}; std::array<int, kLaws> changed{};  // week of the last change
    std::array<std::int8_t, kGoods> exports{};              // 0, 1 or 2 lots of iron, chemicals or grain a week
    std::vector<Purchase> orders; std::uint32_t seen = 0;   // dilemmas already used
    double raiders = 9;                                     // enemy bombers in service
    int dilemma = -1, spies_until = 0, struck = 0;          // struck: week of the last own bombing
};
struct Part { std::string text; double value; };

struct Factor { bool good; std::string text; };
struct Odds { double attack = 0, defence = 0, ratio = 0, chance = 0; };
struct Battle {
    Side side; int zone; bool won; double chance; std::vector<int> attackers, defenders; long attacker_losses = 0, defender_losses = 0;
    long attacker_wounded = 0, defender_wounded = 0;        // the part of the losses a hospital can recover
    std::vector<std::string> destroyed; int line = 0;       // line: lines left in Madrid when one falls, else 0
    std::vector<Factor> factors; std::vector<Toll> toll;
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
    std::uint32_t tutorial = 0; Home home; std::vector<Incident> incidents;  // the latest ones, oldest first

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
    Odds odds(const std::vector<int>& attackers, int z, std::vector<Factor>* why = nullptr, Plan plan = kPlainAttack) const;
    bool blocked(Side s, const Mix& m) const;               // needs something not researched yet
    bool works_here(const Site& s) const { return owns(s.zone, player) && !s.broken && !s.paused; }
    double capacity(const Site& s) const;
    Recipe recipe(const Site& s) const;
    double edge_capacity(int e) const;
    double effect(Law l) const { return kLawInfo[l].option[std::size_t(home.law[l])].effect; }
    int people() const;                                     // of your zones
    double workers() const; double jobs() const;            // hundreds of people
    double labour() const { const double j = jobs(); return j > 0 ? std::min(1., std::max(.3, workers() / j)) : 1; }
    double zeal() const { return std::min(1.15, std::max(.75, .7 + home.support / 200)); }  // what support does to output and morale
    std::vector<Part> support_parts() const; double support_target() const;
    double income() const; double city_food(int z) const;
    bool can_choose(int option) const;
    bool gate_open() const;                                 // the arrivals station works
    double price(int item, bool border) const { return std::ceil(kMarket[std::size_t(item)].price * (border ? 1.5 : 1)); }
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
    Battle attack(const std::vector<int>& attackers, int z, bool keep_front, Plan plan = kPlainAttack);
    bool set_law(Law l, int option); bool buy(int item, bool border); void set_export(Good g, int lots); void choose(int option);
    bool sabotage(); bool hire_spies(); bool bomb(int z);   // paid with funds
    bool set_paused(int site, bool on); void set_orders(int unit, Stance s, Care c);
    const Work* build(Building k, int z); const Work* upgrade(int site); const Work* repair(int site); const Work* lay_rail(int a, int b); const Work* mend(int edge); int repair_all();
    int repair_steel(const Site& s) const { return s.kind == kArrivals ? 0 : s.broken ? 2 : std::max(1, int(std::ceil(s.harm * 3))); }
    bool set_truck_share(int s); double road_share() const { return .25 * (log.truck_share + 1); }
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
    double strength(const Unit& u, bool attacking, Terrain t, double trench, bool enemy_at, Plan plan = kPlainAttack) const;
    Battle fight(std::vector<int> attackers, int z, bool keep_front, Plan plan = kPlainAttack);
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
    std::map<int, int> assign_depots(std::map<int, int>* hops = nullptr) const;
    Incident& record(Kind k, int zone, int edge = -1); void record_battle(const Battle& b);
    const Work* add_work(Work w);
    template <class Ok, class Free> std::vector<int> route(int from, Ok ok, Free free) const;
    void feed_cities(); void home_front(); void raids(); void trade(); void apply(const Effects& e); double take_any(Good g, double q); void burn_coal(double work); void give(Good g, double q); void next_dilemma();
    void after_battles(const std::vector<Zone>& before); void arrivals(); void finish();
};

std::string save(const Game& g);
bool load(Game& g, std::string_view bytes);

std::string number(double v);                               // 12345 -> "12.345"
std::string amount(Good g, double crates);
}  // namespace syl
