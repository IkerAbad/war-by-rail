#include "data.hpp"
#include <algorithm>

namespace syl {

static std::array<GoodInfo, kGoods> kGoodInfoText{{
    {"Iron", "wagons", 0x7d5a4a, 1}, {"Chemicals", "wagons", 0x8a6bb0, 1}, {"Grain", "wagons", 0xc99a2e, 1},
    {"Steel", "wagons", 0x5b6f82, 1}, {"Ammunition", "wagons", 0xc4472f, 1}, {"Food", "wagons", 0x5a8f3c, 1},
    {"Recruits", "recruits", 0x2f7f86, 100}, {"Rifles", "rifles", 0xa0622d, 100}, {"Machine guns", "machine guns", 0x6b4b86, 10},
    {"Guns", "guns", 0x3f4c5c, 4}, {"Tanks", "tanks", 0x70622a, 5}, {"Coal", "wagons", 0x33302e, 1}}};

static std::array<BuildingInfo, kBuildings> kBuildingInfoText{{
    {"Iron mine", "Digs iron for steel or to sell abroad. Only where there is ore.", 3, 3, 20, kIron, kNoTech, {{}, {kIron, 8}}},
    {"Chemical plant", "Makes the chemicals for gunpowder. Only where there is a deposit.", 4, 3, 15, kChem, kNoTech, {{}, {kChem, 6}}},
    {"Farm", "Grows the grain that becomes food. Only on fertile land.", 2, 2, 15, kGrain, kNoTech, {{}, {kGrain, 9}}},
    {"Foundry", "Turns iron and coal into steel. Without steel there are no weapons, ammunition or works.", 6, 4, 25, kNoGood, kNoTech, {{{{kIron, 8}, {kCoal, 3}}}, {kSteel, 8}}},
    {"Bakery", "Turns grain into food for the troops and the cities.", 3, 2, 15, kNoGood, kNoTech, {{{{kGrain, 8}}}, {kFood, 16}}},
    {"Ammunition plant", "Turns steel and chemicals into ammunition.", 5, 3, 25, kNoGood, kNoTech, {{{{kSteel, 2}, {kChem, 3}}}, {kAmmo, 12}}},
    {"Arms factory", "Makes rifles, machine guns, guns or tanks. You choose which.", 6, 4, 30},
    {"Recruiting office", "Enlists the people of the zone. Cities give many more recruits, but those people stop working.", 1, 1},
    {"Training centre", "Recruits and weapons gather here to form each division. One at a time per level.", 4, 3, 5},
    {"Depot", "Hands out ammunition, food and replacements to nearby divisions. Serves 5 per level.", 3, 2, 5},
    {"Hospital", "Saves half of the wounded and returns them as recruits. Untreated wounded lower support.", 3, 3, 10, kNoGood, kFieldHospitals},
    {"Arrivals station", "Whatever comes from or leaves for outside the map passes through here.", 0, 0, 0, kNoGood, kNoTech, {}, true},
    {"Charcoal works", "Makes charcoal for foundries and locomotives. Half as much again in forest and mountains. Not in cities.", 0, 2, 10, kNoGood, kNoTech, {{}, {kCoal, 6}}},
    {"Railway workshop", "Builds a locomotive every two weeks per level. Without locomotives, cargo stays on the platform.", 4, 3, 20},
    {"Anti-aircraft battery", "Protects this zone and its neighbours from bombing.", 3, 2, 5}}};

static std::array<LawInfo, kLaws> kLawInfoText{{
    {"Working week", "How long people work in factories, mines and farms.", {{{"48 hours", "Normal output", 1, 0}, {"60 hours", "+12% output", 1.12, -6}, {"Day and night", "+25% output, but any week a building may break down", 1.25, -14}}}},
    {"Rations", "How much the cities eat.", {{{"Short", "Cities eat 35% less", .65, -10}, {"Normal^rations", "Normal consumption", 1, 0}, {"Generous", "Cities eat 35% more", 1.35, 7}}}},
    {"Recruitment", "Who the offices call up.", {{{"Volunteers", "−30% recruits", .7, 5}, {"Conscription", "Normal recruits", 1, 0}, {"General mobilisation", "+50% recruits", 1.5, -10}}}},
    {"Labour", "Who works on the home front.", {{{"Voluntary", "Normal workforce", 1, 0}, {"Call for workers", "+15% workers", 1.15, -3}, {"Compulsory work", "+30% workers", 1.3, -9}}}},
    {"Propaganda", "Costs funds every week.", {{{"None", "Costs nothing", 0, 0}, {"Radio and posters", "2 funds a week", 1, 5, 2}, {"Great campaign", "5 funds a week", 2, 10, 5}}}},
    {"Training", "How well each new division is prepared.", {{{"Quick", "1 week. Leaves with lower morale", 1, 0}, {"Normal", "2 weeks", 2, 0}, {"Full", "4 weeks. Leaves with experience and higher morale", 4, 0}}}}}};

static std::array<MarketItem, 10> kMarketText{{{"Rifles", kRifles, 10, 12}, {"Machine guns", kMg, 4, 11}, {"Guns", kGuns, 4, 14}, {"Tanks", kTanks, 3, 16}, {"Ammunition", kAmmo, 14, 10},
    {"Food", kFood, 16, 7}, {"Coal", kCoal, 16, 6}, {"Steel", kSteel, 8, 8}, {"Locomotive", kNoGood, 1, 9}, {"Trucks", kNoGood, 40, 10}}};

static std::vector<Dilemma> kDilemmasText{
    {"Refugees at the station", "Thousands of people have arrived, fleeing the front. They bring nothing, but they can work and enlist.", {{"Take them in and feed them", {.support = 6, .food = -12, .recruits = 6}}, {"Put them to work on construction", {.support = -3, .steel = 6, .food = -5}}, {"Send them further away", {.support = -6}}}},
    {"The railwaymen ask for rest", "They have worked for weeks without a break, and so have the locomotives.", {{"Give them extra pay", {.funds = -7, .support = 4}}, {"Stop two engines and repair them", {.support = 2, .coal = -5, .engines = 1}}, {"Keep them going", {.support = -5, .engines = -1}}}},
    {"A foreign trader", "He offers used rifles at a good price. Nobody vouches for their condition.", {{"Buy them all", {.funds = -12, .rifles = 14}}, {"Buy half", {.funds = -7, .rifles = 7}}, {"Do not trust him", {}}}},
    {"Bells to melt down", "A workshop suggests melting down railings and bells to make steel.", {{"Melt it all down", {.support = -8, .steel = 14}}, {"Only the railings", {.support = -2, .steel = 6}}, {"Touch nothing", {.support = 2}}}},
    {"Blood and bandages are running out", "The doctors warn that without supplies many wounded will not return.", {{"Buy supplies", {.funds = -9, .support = 4, .recruits = 5, .wounded = -8}}, {"Ask the people for donors", {.support = 1, .recruits = 2, .wounded = -3}}, {"There is nothing to spare", {.support = -5, .morale = -4}}}},
    {"Leave for the troops", "The commanders ask for a few days of rest before the next attack.", {{"Grant leave", {.support = 4, .recruits = -3, .morale = 10}}, {"Only hot meals and tobacco", {.funds = -4, .food = -6, .morale = 6}}, {"Refuse", {.morale = -6}}}},
    {"Hoarders", "Private warehouses are full while people queue.", {{"Seize the goods", {.funds = -3, .support = 3, .food = 14}}, {"Buy at their price", {.funds = -9, .food = 14}}, {"Look the other way", {.funds = 5, .support = -7}}}},
    {"A coal train without an owner", "It is standing on a siding. The foundries and the neighbourhoods both claim it.", {{"For industry", {.support = -4, .coal = 14}}, {"To heat homes", {.support = 7}}, {"Sell it", {.funds = 7}}}},
    {"A public collection", "Local people want to organise a collection for the front.", {{"Ask for money", {.funds = 10, .support = -2}}, {"Ask for clothes and food", {.food = 8, .morale = 5}}, {"Leave it for another time", {.support = 1}}}},
    {"Foreign press", "Some journalists want to visit the front and the factories.", {{"Show them everything", {.funds = 8, .support = 2, .ammo = -4}}, {"A prepared visit", {.funds = 4}}, {"Refuse them entry", {.support = -2}}}},
    {"Faulty ammunition", "A whole batch is failing. It may be carelessness or sabotage.", {{"Withdraw it and inspect it", {.steel = -3, .ammo = -10}}, {"Hand it out anyway", {.support = -2, .morale = -8}}, {"Look for someone to blame", {.support = -6, .ammo = -5}}}},
    {"Machinery for sale", "A workshop is closing and sells its machines and an old locomotive.", {{"Buy the locomotive", {.funds = -7, .engines = 1}}, {"Buy the scrap", {.funds = -4, .steel = 8}}, {"Buy nothing", {}}}},
    {"Young people who want to enlist", "A whole group turns up at the offices. They are skilled workers.", {{"Send them to the front", {.support = -2, .recruits = 12, .morale = 3}}, {"Keep them in the factories", {.support = -1, .steel = 5, .ammo = 5}}, {"Let each one choose", {.support = 4, .recruits = 4}}}},
    {"Cold in the trenches", "The frost has come early.", {{"Hand out coal and blankets", {.funds = -3, .coal = -8, .morale = 8}}, {"Ask homes for blankets", {.support = -4, .morale = 5}}, {"Hold on", {.morale = -9}}}}};

static std::array<BattalionInfo, kBattalions> kBattalionInfoText{{
    {"Militia", "Volunteers with little training. Cheap and quick to raise, useful to hold quiet zones.", 500, 1.5, 2.5, .6, {{{kRecruits, 5}, {kRifles, 3}}}, {{{eRifles, 4}}}},
    {"Infantry", "The base of everything. Attacks and defends reasonably well, and it is what holds ground.", 600, 3, 4, 1, {{{kRecruits, 6}, {kRifles, 5}}}, {{{eRifles, 6}}}},
    {"Machine guns", "Very strong in defence, almost useless in attack.", 400, 1, 6.5, 1.5, {{{kRecruits, 4}, {kMg, 4}}}, {{{eMg, 4}}}},
    {"Artillery", "It breaks defences. Uses a lot of ammunition.", 300, 6, 3, 3.5, {{{kRecruits, 3}, {kGuns, 3}}}, {{{eGuns, 3}}}},
    {"Cavalry", "Moves further. Good at exploiting gaps, bad against trenches.", 400, 3, 2, .7, {{{kRecruits, 4}, {kRifles, 3}}}, {{{eRifles, 4}}}},
    {"Sappers", "Dig trenches twice as fast, cancel the penalty for crossing a river and reduce enemy trenches.", 400, 2, 3, 1, {{{kRecruits, 4}, {kRifles, 3}, {kSteel, 1}}}, {{{eRifles, 4}, {eMg, 1}}}, kSapperTech},
    {"Anti-tank", "Halves the strength of enemy tanks.", 250, .5, 3, 1.5, {{{kRecruits, 3}, {kGuns, 2}}}, {{{eGuns, 2}}}, kAntiTankGun},
    {"Tanks", "The hardest blow on open ground. Poor in mountains and cities, and vulnerable to anti-tank guns.", 200, 10, 4, 3, {{{kRecruits, 2}, {kTanks, 4}}}, {{{eVehicles, 4}}}, kTankTech},
    {"Trucks", "The division moves twice as far.", 150, 0, .5, 0, {{{kRecruits, 2}, {kSteel, 3}}}, {{{eVehicles, 2}}}, kMotor},
    {"Medics", "Cut casualties by 30% in every battle.", 200, 0, 0, 0, {{{kRecruits, 2}}}, {{{eRifles, 1}}}, kFieldHospitals}}};

const std::array<double, kEnemyGoods> kEnemyOutput{9, 11, 12, 4, 2.2, 1.6, 1};
static std::array<TerrainInfo, 7> kTerrainInfoText{{{"City", 2}, {"Suburbs", 1.5}, {"Forest", 1.3}, {"Mountains", 1.6}, {"Hills", 1.2}, {"Plain", 1}, {"Riverside", 1.1}}};

static std::array<TechInfo, kTechs> kPlayerTechText = [] {
    std::array<TechInfo, kTechs> t{};
    t[kSleepers] = {"Transport", "Stronger sleepers", "All railways carry 50% more.", 18};
    t[kMotor] = {"Transport", "Motor transport", "Roads go from 5 to 12 wagons and you can give trucks to divisions.", 26, kSleepers};
    t[kFarDepots] = {"Transport", "Forward depots", "Depots reach 3 zones instead of 2.", 30, kMotor};
    t[kRailCorps] = {"Transport", "Railway corps", "One more construction crew, and works take one week less.", 34, kFarDepots};
    t[kNightShift] = {"Industry", "Night shifts", "+20% in all factories, mines and farms.", 18};
    t[kNewFurnaces] = {"Industry", "New furnaces", "+40% steel.", 24, kNightShift};
    t[kSerialAmmo] = {"Industry", "Mass-produced ammunition", "+40% ammunition.", 28, kNewFurnaces};
    t[kAssembly] = {"Industry", "Assembly line", "+50% weapons.", 36, kSerialAmmo};
    t[kRangedFire] = {"Fire", "Corrected fire", "+20% artillery attack.", 18};
    t[kAntiTankGun] = {"Fire", "Anti-tank gun", "Allows anti-tank battalions.", 22, kRangedFire};
    t[kTankTech] = {"Fire", "Battle tanks", "Lets you build tanks and use them in divisions.", 30, kAntiTankGun};
    t[kCombinedArms] = {"Fire", "Combined arms", "+20% when attacking if the division combines infantry, artillery and tanks.", 36, kTankTech};
    t[kDrill] = {"Troops^branch", "Training", "+10% attack and defence for infantry and militia.", 16};
    t[kSapperTech] = {"Troops^branch", "Sappers", "Allows sapper battalions: they dig faster and cross rivers.", 22, kDrill};
    t[kFieldHospitals] = {"Troops^branch", "Field hospitals", "Lets you build hospitals and use medic battalions.", 26, kSapperTech};
    t[kVeteranStaff] = {"Troops^branch", "Veteran staff", "Morale recovers 50% faster and +10% in combat.", 36, kFieldHospitals};
    return t;
}();

static std::array<TechInfo, kTechs> kEnemyTechText = [] {
    std::array<TechInfo, kTechs> t{};
    auto set = [&](Tech k, int cost, Tech before = kNoTech) { t[k].cost = cost; t[k].before = before; };
    set(kDrill, 16); set(kCrossfire, 24, kDrill); set(kInfiltration, 30, kCrossfire); set(kVeteranStaff, 38, kInfiltration);
    set(kRangedFire, 18); set(kAntiTankGun, 22, kRangedFire); set(kTankTech, 30, kAntiTankGun); set(kCombinedArms, 38, kTankTech);
    set(kSapperTech, 16); set(kFortify, 24, kSapperTech); set(kMotor, 28, kFortify); set(kForwardDumps, 34, kMotor);
    set(kNightShift, 18); set(kSerialAmmo, 24, kNightShift); set(kFieldHospitals, 28, kSerialAmmo); set(kMobilised, 36, kFieldHospitals);
    return t;
}();

const std::array<GoodInfo, kGoods>& kGoodInfo = kGoodInfoText;
const std::array<BuildingInfo, kBuildings>& kBuildingInfo = kBuildingInfoText;
const std::array<LawInfo, kLaws>& kLawInfo = kLawInfoText;
const std::array<MarketItem, 10>& kMarket = kMarketText;
const std::vector<Dilemma>& kDilemmas = kDilemmasText;
const std::array<BattalionInfo, kBattalions>& kBattalionInfo = kBattalionInfoText;
const std::array<TechInfo, kTechs>& kPlayerTech = kPlayerTechText;
const std::array<TechInfo, kTechs>& kEnemyTech = kEnemyTechText;
const std::array<TerrainInfo, 7>& kTerrainInfo = kTerrainInfoText;

const Recipe& arms_recipe(Good product) {
    static const Recipe rifles{{{{kSteel, 4}}}, {kRifles, 12}}, mg{{{{kSteel, 3}}}, {kMg, 4}}, guns{{{{kSteel, 4}}}, {kGuns, 3}}, tanks{{{{kSteel, 7}}}, {kTanks, 2}};
    return product == kMg ? mg : product == kGuns ? guns : product == kTanks ? tanks : rifles;
}

int MapInfo::zone(std::string_view key) const {
    for (std::size_t i = 0; i < zones.size(); ++i) if (zones[i].key == key) return int(i);
    return -1;
}
int MapInfo::edge(int a, int b) const {
    for (const Neighbour& n : next[a]) if (n.zone == b) return n.edge;
    return -1;
}

static MapInfo load_map() {
    MapInfo M;
    auto add_edge = [&](int a, int b, bool ordered, bool river, std::vector<Point> border) {
        if (M.next.empty()) M.next.resize(M.zones.size());
        const int e = int(M.edges.size());
        M.edges.push_back({ordered ? a : b, ordered ? b : a, river, std::move(border)});
        M.next[a].push_back({b, e});
        M.next[b].push_back({a, e});
    };
#include "map_data.inc"
    auto each = [&](Good g, std::initializer_list<const char*> keys) { for (auto k : keys) M.zones[M.zone(k)].site = g; };
    each(kIron, {"bui", "nav", "cog", "sep", "smv", "sig", "esc"});
    each(kChem, {"ara", "val", "tol", "seg", "sac"});
    each(kGrain, {"alc", "gua", "vil", "oca", "mor", "tar", "chi", "tor", "tal", "avi", "bru", "ill", "nvc", "get", "ses"});
    for (auto [k, v] : std::initializer_list<std::pair<const char*, int>>{{"mad", 13}, {"val", 6}, {"car", 3}, {"alc", 4}, {"gua", 4}, {"tar", 3}, {"ara", 3}, {"arg", 2}, {"oca", 2}, {"col", 2}, {"tal", 12}, {"tol", 7}, {"seg", 6}, {"avi", 5}, {"tor", 5}, {"get", 3}, {"nvc", 3}, {"sig", 2}, {"ill", 2}})
        M.zones[M.zone(k)].people = v;
    for (ZoneInfo& z : M.zones) {
        z.slots = z.value >= 3 || z.terrain == kSuburb ? 5 : 3;
        if (z.key == "mad") z.slots = 7;
        if (z.key == "tor") z.slots = 6;
        if (z.key == "val") z.slots = 5;
    }
    return M;
}
const MapInfo& map() { static const MapInfo m = load_map(); return m; }
const int kMadrid = map().zone("mad");

static std::array<SideInfo, 2>& side_text() {
    static std::array<SideInfo, 2> info = [] {
        auto ids = [](std::initializer_list<const char*> k) { std::vector<int> v; for (auto x : k) v.push_back(map().zone(x)); return v; };
        return std::array<SideInfo, 2>{{{"Republic", ids({"tar", "vil", "sac"})}, {"Nationalists", ids({"tal", "avi", "seg", "sep", "sig"})}}};
    }();
    return info;
}
const SideInfo& side_info(Side s) { return side_text()[s]; }

void each_table_text(void (*f)(std::string_view&)) {
    for (auto& x : kGoodInfoText) f(x.name), f(x.unit);
    for (auto& x : kBuildingInfoText) f(x.name), f(x.help);
    for (auto& x : kLawInfoText) { f(x.name); f(x.help); for (auto& o : x.option) f(o.name), f(o.help); }
    for (auto& x : kMarketText) f(x.name);
    for (auto& x : kDilemmasText) { f(x.title); f(x.text); for (auto& c : x.choice) f(c.name); }
    for (auto& x : kBattalionInfoText) f(x.name), f(x.help);
    for (auto& x : kPlayerTechText) f(x.branch), f(x.name), f(x.help);
    for (auto& x : kTerrainInfoText) f(x.name);
    for (auto& x : side_text()) f(x.name);
}

}  // namespace syl
