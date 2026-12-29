// Static game data: goods, buildings, battalions, technologies and the map.
// Nothing here changes during a game.
#pragma once
#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

namespace syl {

enum Side : std::int8_t { kRepublic, kNational, kSides };
constexpr Side other(Side s) { return s == kRepublic ? kNational : kRepublic; }

enum Good : std::int8_t { kIron, kChem, kGrain, kSteel, kAmmo, kFood, kRecruits, kRifles, kMg, kGuns, kTanks, kCoal, kGoods, kNoGood = -1 };
enum Building : std::int8_t { kMine, kChemPlant, kFarm, kFoundry, kBakery, kAmmoPlant, kArmsPlant, kOffice, kTraining, kDepot, kHospital, kArrivals, kCoalYard, kRailShop, kFlak, kBuildings, kNoBuilding = -1 };
enum Battalion : std::int8_t { kMilitia, kInfantry, kMgBn, kArtillery, kCavalry, kSappers, kAntiTank, kTankBn, kTrucks, kMedics, kBattalions, kEmpty = -1 };
enum Terrain : std::int8_t { kCity, kSuburb, kForest, kSierra, kHills, kPlain, kRiverside };
enum Tech : std::int8_t {
    // player tree
    kSleepers, kMotor, kFarDepots, kRailCorps, kNightShift, kNewFurnaces, kSerialAmmo, kAssembly,
    kRangedFire, kAntiTankGun, kTankTech, kCombinedArms, kDrill, kSapperTech, kFieldHospitals, kVeteranStaff,
    kPlayerTechs,
    // only the enemy's abstract economy uses these
    kCrossfire = kPlayerTechs, kInfiltration, kFortify, kForwardDumps, kMobilised, kTechs, kNoTech = -1
};
// Raw materials and supplies, counted in wagons; the rest are men and weapons.
constexpr bool is_bulk(Good g) { return g <= kFood || g == kCoal; }
enum Law : std::int8_t { kHours, kRations, kDraft, kLabour, kPress, kTrainingLaw, kLaws };
enum EnemyGood : std::int8_t { eAmmo, eFood, eRifles, eMg, eGuns, eVehicles, eWorks, kEnemyGoods };

struct GoodAmount { Good good = kNoGood; double qty = 0; };

struct LawOption { std::string_view name, help; double effect, support, cost = 0; };
struct LawInfo { std::string_view name, help; std::array<LawOption, 3> option; };
struct MarketItem { std::string_view name; Good good; double qty, price; };  // kNoGood: locomotives or trucks
struct Effects { double funds = 0, support = 0, steel = 0, food = 0, ammo = 0, coal = 0, recruits = 0, rifles = 0, engines = 0, morale = 0, wounded = 0; };
struct Choice { std::string_view name; Effects effect; };
struct Dilemma { std::string_view title, text; std::vector<Choice> choice; };

struct GoodInfo { std::string_view name, unit; std::uint32_t color; int scale; };
struct Recipe { std::array<GoodAmount, 2> in{}; GoodAmount out{}; };
struct BuildingInfo {
    std::string_view name, help; int steel, weeks; int jobs = 0; Good site = kNoGood; Tech tech = kNoTech; Recipe recipe{}; bool fixed = false;
};
struct BattalionInfo {
    std::string_view name, help; int men; double attack, defence, ammo;
    std::array<GoodAmount, 3> needs{};                      // crates and hundreds of men, player side
    std::array<std::pair<EnemyGood, double>, 2> abstract{}; // enemy side
    Tech tech = kNoTech;
};
struct TechInfo { std::string_view branch, name, help; int cost = 0; Tech before = kNoTech; };
struct TerrainInfo { std::string_view name; double defence; };
struct SideInfo { std::string_view name; std::vector<int> sources; };

extern const std::array<GoodInfo, kGoods>& kGoodInfo;
extern const std::array<BuildingInfo, kBuildings>& kBuildingInfo;
extern const std::array<LawInfo, kLaws>& kLawInfo;
extern const std::array<MarketItem, 10>& kMarket;
constexpr int kEngineItem = 8, kTruckItem = 9;
extern const std::vector<Dilemma>& kDilemmas;
extern const std::array<BattalionInfo, kBattalions>& kBattalionInfo;
extern const std::array<TechInfo, kTechs>& kPlayerTech;   // cost 0: not in the player's tree
extern const std::array<TechInfo, kTechs>& kEnemyTech;
extern const std::array<TerrainInfo, 7>& kTerrainInfo;
extern const std::array<double, kEnemyGoods> kEnemyOutput;
const SideInfo& side_info(Side s);
void each_table_text(void (*f)(std::string_view&));         // names and explanations, for set_language
const Recipe& arms_recipe(Good product);                 // rifles, mg, guns or tanks

constexpr double kKmPerUnit = .163;                         // map units to kilometres
constexpr int kWeeks = 26, kStack = 4, kZones = 34, kMaxZonePower = 90;

struct Point { float x, y; };
struct ZoneInfo {
    std::string_view key, name; Terrain terrain; int value; Side owner; Point pos; std::vector<Point> shape;
    Good site = kNoGood; int people = 1; int slots = 3;
};
struct EdgeInfo { int a, b; bool river; std::vector<Point> border; };
struct Neighbour { int zone, edge; };
struct RiverInfo { std::string_view name; std::vector<Point> line; };
struct MapInfo {
    float w, h;
    std::vector<ZoneInfo> zones;
    std::vector<EdgeInfo> edges;
    std::vector<RiverInfo> rivers;
    std::vector<std::vector<Neighbour>> next;             // next[zone]
    int zone(std::string_view key) const;
    int edge(int a, int b) const;                         // -1 if they are not neighbours
};
const MapInfo& map();
extern const int kMadrid;

}  // namespace syl
