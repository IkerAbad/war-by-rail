#include "data.hpp"
#include <algorithm>

namespace syl {

static std::array<GoodInfo, kGoods> kGoodInfoText{{
    {"Hierro", "vagones", 0x7d5a4a, 1}, {"Químicos", "vagones", 0x8a6bb0, 1}, {"Grano", "vagones", 0xc99a2e, 1},
    {"Acero", "vagones", 0x5b6f82, 1}, {"Munición", "vagones", 0xc4472f, 1}, {"Víveres", "vagones", 0x5a8f3c, 1},
    {"Reclutas", "reclutas", 0x2f7f86, 100}, {"Fusiles", "fusiles", 0xa0622d, 100}, {"Ametralladoras", "ametralladoras", 0x6b4b86, 10},
    {"Cañones", "cañones", 0x3f4c5c, 4}, {"Carros", "carros", 0x70622a, 5}, {"Carbón", "vagones", 0x33302e, 1}}};

static std::array<BuildingInfo, kBuildings> kBuildingInfoText{{
    {"Mina de hierro", "Saca hierro para el acero o para venderlo fuera. Solo donde hay yacimiento.", 3, 3, 20, kIron, kNoTech, {{}, {kIron, 8}}},
    {"Planta química", "Hace los químicos de la pólvora. Solo donde hay yacimiento.", 4, 3, 15, kChem, kNoTech, {{}, {kChem, 6}}},
    {"Granja", "Da grano para los víveres. Solo en tierra fértil.", 2, 2, 15, kGrain, kNoTech, {{}, {kGrain, 9}}},
    {"Fundición", "Convierte hierro y carbón en acero. Sin acero no hay armas, munición ni obras.", 6, 4, 25, kNoGood, kNoTech, {{{{kIron, 8}, {kCoal, 3}}}, {kSteel, 8}}},
    {"Panificadora", "Convierte grano en víveres para la tropa y las ciudades.", 3, 2, 15, kNoGood, kNoTech, {{{{kGrain, 8}}}, {kFood, 16}}},
    {"Fábrica de munición", "Convierte acero y químicos en munición.", 5, 3, 25, kNoGood, kNoTech, {{{{kSteel, 2}, {kChem, 3}}}, {kAmmo, 12}}},
    {"Fábrica de armas", "Fabrica fusiles, ametralladoras, cañones o carros. Tú eliges qué.", 6, 4, 30},
    {"Oficina de reclutamiento", "Alista a la gente de la zona. Las ciudades dan muchos más reclutas, pero dejan de trabajar.", 1, 1},
    {"Centro de instrucción", "Aquí se juntan reclutas y armas y se forma cada división. Hace una por nivel a la vez.", 4, 3, 5},
    {"Depósito", "Reparte munición, víveres y reemplazos a las divisiones cercanas. Atiende a 5 por nivel.", 3, 2, 5},
    {"Hospital", "Recupera a la mitad de los heridos y los devuelve como reclutas. Los heridos sin atender bajan el apoyo.", 3, 3, 10, kNoGood, kFieldHospitals},
    {"Estación de llegadas", "Por aquí entra y sale lo que viene de fuera del mapa.", 0, 0, 0, kNoGood, kNoTech, {}, true},
    {"Carbonera", "Hace carbón de leña para las fundiciones y las locomotoras. En bosque y sierra rinde la mitad más. No se puede en ciudad.", 0, 2, 10, kNoGood, kNoTech, {{}, {kCoal, 6}}},
    {"Taller ferroviario", "Monta una locomotora cada dos semanas por nivel. Sin locomotoras, la carga se queda en el andén.", 4, 3, 20},
    {"Defensa antiaérea", "Protege esta zona y las vecinas de los bombardeos.", 3, 2, 5}}};

static std::array<LawInfo, kLaws> kLawInfoText{{
    {"Jornada", "Cuánto se trabaja en fábricas, minas y granjas.", {{{"48 horas", "Producción normal", 1, 0}, {"60 horas", "+12 % de producción", 1.12, -6}, {"Día y noche", "+25 % de producción, pero cada semana puede romperse un edificio", 1.25, -14}}}},
    {"Raciones", "Cuánto comen las ciudades.", {{{"Reducidas", "Las ciudades comen un 35 % menos", .65, -10}, {"Normales", "Consumo normal", 1, 0}, {"Generosas", "Las ciudades comen un 35 % más", 1.35, 7}}}},
    {"Reclutamiento", "A quién llaman las oficinas.", {{{"Voluntarios", "−30 % de reclutas", .7, 5}, {"Quintas", "Reclutas normales", 1, 0}, {"Movilización general", "+50 % de reclutas", 1.5, -10}}}},
    {"Mano de obra", "Quién trabaja en la retaguardia.", {{{"Voluntaria", "Trabajadores normales", 1, 0}, {"Llamamiento", "+15 % de trabajadores", 1.15, -3}, {"Trabajo obligatorio", "+30 % de trabajadores", 1.3, -9}}}},
    {"Propaganda", "Cuesta fondos cada semana.", {{{"Ninguna", "No cuesta nada", 0, 0}, {"Radio y carteles", "2 fondos por semana", 1, 5, 2}, {"Gran campaña", "5 fondos por semana", 2, 10, 5}}}},
    {"Instrucción", "Cuánto se prepara cada división nueva.", {{{"Rápida", "1 semana. Sale con menos moral", 1, 0}, {"Normal", "2 semanas", 2, 0}, {"Completa", "4 semanas. Sale con experiencia y más moral", 4, 0}}}}}};

static std::array<MarketItem, 10> kMarketText{{{"Fusiles", kRifles, 10, 12}, {"Ametralladoras", kMg, 4, 11}, {"Cañones", kGuns, 4, 14}, {"Carros", kTanks, 3, 16}, {"Munición", kAmmo, 14, 10},
    {"Víveres", kFood, 16, 7}, {"Carbón", kCoal, 16, 6}, {"Acero", kSteel, 8, 8}, {"Locomotora", kNoGood, 1, 9}, {"Camiones", kNoGood, 40, 10}}};

static std::vector<Dilemma> kDilemmasText{
    {"Refugiados en la estación", "Han llegado miles de personas huyendo del frente. No traen nada, pero pueden trabajar y alistarse.", {{"Acogerlas y darles de comer", {.support = 6, .food = -12, .recruits = 6}}, {"Ponerlas a trabajar en las obras", {.support = -3, .steel = 6, .food = -5}}, {"Mandarlas más lejos", {.support = -6}}}},
    {"Los ferroviarios piden descanso", "Llevan semanas sin parar y las locomotoras tampoco.", {{"Darles una paga extra", {.funds = -7, .support = 4}}, {"Parar dos máquinas y repararlas", {.support = 2, .coal = -5, .engines = 1}}, {"Que sigan", {.support = -5, .engines = -1}}}},
    {"Un comerciante extranjero", "Ofrece fusiles usados a buen precio. Nadie responde de cómo están.", {{"Comprarlos todos", {.funds = -12, .rifles = 14}}, {"Comprar la mitad", {.funds = -7, .rifles = 7}}, {"No fiarse", {}}}},
    {"Campanas para fundir", "Un taller propone fundir verjas y campanas para hacer acero.", {{"Fundirlo todo", {.support = -8, .steel = 14}}, {"Solo las verjas", {.support = -2, .steel = 6}}, {"No tocar nada", {.support = 2}}}},
    {"Falta sangre y vendas", "Los médicos avisan: sin material, muchos heridos no volverán.", {{"Comprar material", {.funds = -9, .support = 4, .recruits = 5, .wounded = -8}}, {"Pedir donantes a la población", {.support = 1, .recruits = 2, .wounded = -3}}, {"No hay medios", {.support = -5, .morale = -4}}}},
    {"Permisos para la tropa", "Los mandos piden unos días de descanso antes del próximo ataque.", {{"Conceder permisos", {.support = 4, .recruits = -3, .morale = 10}}, {"Solo rancho caliente y tabaco", {.funds = -4, .food = -6, .morale = 6}}, {"Negarlos", {.morale = -6}}}},
    {"Acaparadores", "Hay almacenes privados llenos mientras la gente hace cola.", {{"Requisarlos", {.funds = -3, .support = 3, .food = 14}}, {"Comprar a su precio", {.funds = -9, .food = 14}}, {"Mirar a otro lado", {.funds = 5, .support = -7}}}},
    {"Un tren de carbón sin dueño", "Está parado en una vía muerta. Lo reclaman las fundiciones y los barrios.", {{"Para la industria", {.support = -4, .coal = 14}}, {"Para calentar las casas", {.support = 7}}, {"Venderlo", {.funds = 7}}}},
    {"Colecta popular", "Los vecinos quieren organizar una colecta para el frente.", {{"Pedir dinero", {.funds = 10, .support = -2}}, {"Pedir ropa y comida", {.food = 8, .morale = 5}}, {"Dejarlo para otro momento", {.support = 1}}}},
    {"Prensa extranjera", "Unos periodistas quieren visitar el frente y las fábricas.", {{"Enseñárselo todo", {.funds = 8, .support = 2, .ammo = -4}}, {"Una visita preparada", {.funds = 4}}, {"Prohibir la entrada", {.support = -2}}}},
    {"Munición defectuosa", "Una partida entera falla. Puede ser descuido o sabotaje.", {{"Retirarla y revisar", {.steel = -3, .ammo = -10}}, {"Repartirla igual", {.support = -2, .morale = -8}}, {"Buscar culpables", {.support = -6, .ammo = -5}}}},
    {"Maquinaria a la venta", "Un taller que cierra vende sus máquinas y una locomotora vieja.", {{"Comprar la locomotora", {.funds = -7, .engines = 1}}, {"Comprar la chatarra", {.funds = -4, .steel = 8}}, {"No comprar", {}}}},
    {"Jóvenes que quieren alistarse", "Una agrupación entera se presenta en las oficinas. Son obreros cualificados.", {{"Al frente con ellos", {.support = -2, .recruits = 12, .morale = 3}}, {"Que sigan en las fábricas", {.support = -1, .steel = 5, .ammo = 5}}, {"Que elija cada uno", {.support = 4, .recruits = 4}}}},
    {"Frío en las trincheras", "La helada ha llegado antes de tiempo.", {{"Repartir carbón y mantas", {.funds = -3, .coal = -8, .morale = 8}}, {"Pedir mantas a las casas", {.support = -4, .morale = 5}}, {"Aguantar", {.morale = -9}}}}};

static std::array<BattalionInfo, kBattalions> kBattalionInfoText{{
    {"Milicia", "Voluntarios con poca instrucción. Baratos y rápidos de formar, sirven para ocupar zonas tranquilas.", 500, 1.5, 2.5, .6, {{{kRecruits, 5}, {kRifles, 3}}}, {{{eRifles, 4}}}},
    {"Infantería", "La base de todo. Ataca y defiende aceptablemente y es la que conserva el terreno.", 600, 3, 4, 1, {{{kRecruits, 6}, {kRifles, 5}}}, {{{eRifles, 6}}}},
    {"Ametralladoras", "Muy fuertes defendiendo, casi inútiles atacando.", 400, 1, 6.5, 1.5, {{{kRecruits, 4}, {kMg, 4}}}, {{{eMg, 4}}}},
    {"Artillería", "La que rompe las defensas. Gasta mucha munición.", 300, 6, 3, 3.5, {{{kRecruits, 3}, {kGuns, 3}}}, {{{eGuns, 3}}}},
    {"Caballería", "Se mueve más lejos. Buena para explotar huecos, mala contra trincheras.", 400, 3, 2, .7, {{{kRecruits, 4}, {kRifles, 3}}}, {{{eRifles, 4}}}},
    {"Zapadores", "Cavan trincheras el doble de rápido, anulan el castigo por cruzar un río y reducen las trincheras enemigas.", 400, 2, 3, 1, {{{kRecruits, 4}, {kRifles, 3}, {kSteel, 1}}}, {{{eRifles, 4}, {eMg, 1}}}, kSapperTech},
    {"Antitanque", "Reduce a la mitad la fuerza de los carros enemigos.", 250, .5, 3, 1.5, {{{kRecruits, 3}, {kGuns, 2}}}, {{{eGuns, 2}}}, kAntiTankGun},
    {"Carros", "El golpe más fuerte en terreno llano. Rinden mal en sierra y ciudad, y sufren contra el antitanque.", 200, 10, 4, 3, {{{kRecruits, 2}, {kTanks, 4}}}, {{{eVehicles, 4}}}, kTankTech},
    {"Camiones", "La división se mueve el doble de lejos.", 150, 0, .5, 0, {{{kRecruits, 2}, {kSteel, 3}}}, {{{eVehicles, 2}}}, kMotor},
    {"Sanidad", "Reduce las bajas un 30 % en cada combate.", 200, 0, 0, 0, {{{kRecruits, 2}}}, {{{eRifles, 1}}}, kFieldHospitals}}};

const std::array<double, kEnemyGoods> kEnemyOutput{9, 11, 12, 4, 2.2, 1.6, 1};
static std::array<TerrainInfo, 7> kTerrainInfoText{{{"Ciudad", 2}, {"Barrios", 1.5}, {"Bosque", 1.3}, {"Sierra", 1.6}, {"Colinas", 1.2}, {"Llano", 1}, {"Ribera", 1.1}}};

static std::array<TechInfo, kTechs> kPlayerTechText = [] {
    std::array<TechInfo, kTechs> t{};
    t[kSleepers] = {"Transporte", "Traviesas reforzadas", "Todas las vías llevan un 50 % más.", 18};
    t[kMotor] = {"Transporte", "Transporte a motor", "Las carreteras pasan de 5 a 12 vagones y puedes dar camiones a las divisiones.", 26, kSleepers};
    t[kFarDepots] = {"Transporte", "Depósitos avanzados", "Los depósitos llegan a 3 zonas en vez de a 2.", 30, kMotor};
    t[kRailCorps] = {"Transporte", "Cuerpo de ferrocarriles", "Una cuadrilla de obra más y las obras tardan una semana menos.", 34, kFarDepots};
    t[kNightShift] = {"Industria", "Turnos de noche", "+20 % en todas las fábricas, minas y granjas.", 18};
    t[kNewFurnaces] = {"Industria", "Hornos nuevos", "+40 % de acero.", 24, kNightShift};
    t[kSerialAmmo] = {"Industria", "Munición en serie", "+40 % de munición.", 28, kNewFurnaces};
    t[kAssembly] = {"Industria", "Cadena de montaje", "+50 % de armas.", 36, kSerialAmmo};
    t[kRangedFire] = {"Fuego", "Tiro corregido", "+20 % de ataque de la artillería.", 18};
    t[kAntiTankGun] = {"Fuego", "Cañón antitanque", "Permite batallones antitanque.", 22, kRangedFire};
    t[kTankTech] = {"Fuego", "Carros de combate", "Permite fabricar carros y usarlos en las divisiones.", 30, kAntiTankGun};
    t[kCombinedArms] = {"Fuego", "Armas combinadas", "+20 % al atacar si la división une infantería, artillería y carros.", 36, kTankTech};
    t[kDrill] = {"Tropa", "Instrucción", "+10 % de ataque y defensa de infantería y milicia.", 16};
    t[kSapperTech] = {"Tropa", "Zapadores", "Permite batallones de zapadores: cavan más rápido y cruzan ríos.", 22, kDrill};
    t[kFieldHospitals] = {"Tropa", "Hospitales de sangre", "Permite construir hospitales y usar batallones de sanidad.", 26, kSapperTech};
    t[kVeteranStaff] = {"Tropa", "Mandos veteranos", "La moral se recupera un 50 % más rápido y +10 % en combate.", 36, kFieldHospitals};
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
        return std::array<SideInfo, 2>{{{"República", ids({"tar", "vil", "sac"})}, {"Bando nacional", ids({"tal", "avi", "seg", "sep", "sig"})}}};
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
