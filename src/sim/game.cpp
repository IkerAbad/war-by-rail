// Setting up a game, the weekly turn and the enemy's abstract economy.
#include "game.hpp"
#include <algorithm>
#include <cmath>

namespace syl {

namespace {
constexpr double kEnemyRate[3] = {.38, .55, .75};
using B = Battalion;
Mix mix(std::initializer_list<std::pair<Battalion, int>> l) { Mix m; for (auto [b, c] : l) m.add(b, c); return m; }
std::vector<Template> default_designs() {
    return {{"División de línea", {{kInfantry, kInfantry, kInfantry, kMgBn}, {kInfantry, kInfantry, kInfantry, kEmpty}}, {kArtillery, kEmpty, kEmpty}},
            {"División de asalto", {{kInfantry, kInfantry, kInfantry, kEmpty}, {kInfantry, kInfantry, kInfantry, kEmpty}}, {kArtillery, kArtillery, kEmpty}},
            {"Columna de defensa", {{kMilitia, kMilitia, kMgBn, kEmpty}}, {kEmpty, kEmpty, kEmpty}}};
}
}  // namespace

Game::Game(Side p, int dif, std::uint32_t seed) : difficulty(dif), player(p), rng(seed) {
    const auto& M = map();
    auto Z = [&](const char* k) { return M.zone(k); };
    zones.resize(kZones);
    for (int z = 0; z < kZones; ++z) zones[z].owner = M.zones[z].owner;
    for (auto [k, t] : std::initializer_list<std::pair<const char*, int>>{{"mad", 2}, {"cas", 1}, {"car", 1}, {"esc", 1}, {"bui", 2}, {"nav", 2}, {"seg", 1}, {"tol", 1}}) zones[Z(k)].trench = t;
    for (Side s : {kRepublic, kNational}) {
        SideState& S = sides[s]; const bool r = s == kRepublic;
        S.stock = {r ? 55. : 70., 70, r ? 30. : 24., 6, r ? 3. : 5., 0, 0}; S.recruits = r ? 6500 : 4500; S.workshops = {4, 3, 2, 1, 1, 0, 0}; S.designs = default_designs();
    }
    struct Start { const char* name; Mix m; const char* z; Echelon size = Echelon::kPending; int number = 0; };
    constexpr Echelon brigade = Echelon::kBrigade;
    const Mix green = mix({{kInfantry, 3}, {kMilitia, 2}}), militia = mix({{kMilitia, 4}, {kMgBn, 1}}), line = mix({{kInfantry, 5}, {kMgBn, 1}, {kArtillery, 1}}), assault = mix({{kInfantry, 6}, {kArtillery, 2}});
    const Mix sierra = mix({{kMilitia, 3}, {kInfantry, 2}, {kMgBn, 1}}), brig = mix({{kInfantry, 4}, {kMgBn, 2}}), town = mix({{kMilitia, 4}, {kMgBn, 2}}), col = mix({{kMilitia, 3}, {kInfantry, 1}, {kMgBn, 1}});
    // source: pending. The size and number of the five brigades below come from their prototype names.
    for (const Start& x : std::initializer_list<Start>{{"Columna de la Sierra", sierra, "nav"}, {"Columna del Escorial", sierra, "esc"}, {"Columna de Buitrago", sierra, "bui"}, {"1.ª Brigada", mix({{kInfantry, 4}, {kMgBn, 1}, {kArtillery, 1}}), "car", brigade, 1},
             {"2.ª Brigada", brig, "cas", brigade, 2}, {"3.ª Brigada", brig, "mad", brigade, 3}, {"Milicias de Madrid", town, "mad"}, {"4.ª Brigada", green, "val", brigade, 4}, {"Milicias de Vallecas", town, "val"}, {"Milicias de Las Rozas", militia, "roz"},
             {"Milicias de Aranjuez", militia, "ara"}, {"Reserva de Tarancón", mix({{kMilitia, 3}, {kInfantry, 1}}), "arg"}, {"Milicias de Mora", mix({{kMilitia, 3}}), "mor"}, {"Columna de Guadalajara", col, "cog"}, {"Columna de Brihuega", col, "bri"},
             {"5.ª Brigada", green, "alc", brigade, 5}, {"Milicias de Colmenar", militia, "col"}}) { Unit& u = add_unit(kRepublic, x.name, x.m, Z(x.z)); u.morale = 75; u.formation = {x.size, x.number}; }
    for (const Start& x : std::initializer_list<Start>{{"Columna de Getafe", line, "get"}, {"Columna de Brunete", line, "bru"}, {"Columna de Navalcarnero", assault, "nvc"}, {"Columna de Illescas", mix({{kInfantry, 5}, {kArtillery, 1}, {kMgBn, 1}}), "ill"},
             {"Caballería de Seseña", mix({{kCavalry, 4}, {kInfantry, 1}}), "ses"}, {"Guarnición de Toledo", mix({{kInfantry, 3}, {kMgBn, 2}}), "tol"}, {"Guarnición de San Martín", mix({{kInfantry, 3}, {kMgBn, 1}}), "smv"}, {"Columna de Segovia", mix({{kInfantry, 4}, {kMgBn, 2}}), "seg"},
             {"Columna de Ávila", mix({{kInfantry, 3}, {kMgBn, 1}}), "avi"}, {"Columna de Sepúlveda", mix({{kInfantry, 4}, {kMgBn, 1}}), "sep"}, {"Columna de Sigüenza", mix({{kInfantry, 4}, {kMgBn, 1}, {kArtillery, 1}}), "sig"}, {"Reserva de Torrijos", line, "tor"}, {"Columna de Talavera", mix({{kInfantry, 3}}), "tal"}}) {
        Unit& u = add_unit(kNational, x.name, x.m, Z(x.z)); u.morale = 85; u.xp = 1; u.formation = {x.size, x.number};
    }
    for (const Unit& u : units) sides[u.side].raised++;

    log.stock.resize(kZones); log.rail.assign(M.edges.size(), 0); log.harm.assign(M.edges.size(), 0); home.raiders = std::array{7., 9., 12.}[std::size_t(dif)];
    struct S { const char* z; Building k; int n = 1; };
    struct K { const char* z; std::vector<GoodAmount> g; };
    const std::vector<S> sr{{"bui", kMine}, {"ara", kChemPlant}, {"alc", kFarm}, {"gua", kFarm}, {"mad", kFoundry}, {"alc", kBakery, 2}, {"mad", kArmsPlant}, {"mad", kAmmoPlant}, {"mad", kOffice}, {"mad", kTraining}, {"mad", kDepot}, {"gua", kDepot}, {"ara", kDepot}, {"tar", kArrivals}};
    const std::vector<S> sn{{"smv", kMine}, {"tol", kChemPlant}, {"tal", kFarm}, {"tor", kFarm}, {"tor", kFoundry}, {"tor", kBakery, 2}, {"tol", kAmmoPlant}, {"tol", kArmsPlant}, {"tal", kOffice}, {"tor", kTraining}, {"nvc", kDepot, 2}, {"seg", kDepot}, {"sig", kDepot}, {"tal", kArrivals}};
    using Pair = std::pair<const char*, const char*>;
    const std::vector<Pair> vr{{"bui", "col"}, {"col", "mad"}, {"mad", "val"}, {"val", "alc"}, {"alc", "gua"}, {"val", "arg"}, {"arg", "tar"}, {"arg", "chi"}, {"chi", "ara"}};
    const std::vector<Pair> vn{{"smv", "tor"}, {"tal", "tor"}, {"tal", "tor"}, {"tol", "tor"}, {"tor", "nvc"}, {"nvc", "smv"}, {"smv", "avi"}, {"avi", "seg"}, {"ill", "tor"}, {"get", "ill"}};
    const std::vector<K> kr{{"mad", {{kAmmo, 45}, {kFood, 35}, {kRifles, 20}, {kMg, 4}, {kGuns, 3}, {kRecruits, 30}, {kSteel, 16}, {kIron, 8}, {kChem, 5}, {kCoal, 14}}}, {"gua", {{kAmmo, 8}, {kFood, 10}}}, {"ara", {{kAmmo, 6}, {kFood, 8}}}, {"alc", {{kGrain, 8}}}};
    const std::vector<K> kn{{"nvc", {{kAmmo, 40}, {kFood, 30}}}, {"tor", {{kRifles, 20}, {kMg, 4}, {kGuns, 5}, {kRecruits, 25}, {kSteel, 12}, {kGrain, 6}, {kIron, 6}, {kCoal, 14}}}, {"seg", {{kAmmo, 14}, {kFood, 14}}}, {"sig", {{kAmmo, 25}, {kFood, 30}}}, {"tol", {{kSteel, 8}, {kChem, 4}}}};
    const bool r = p == kRepublic;
    for (const S& s : r ? sr : sn) add_site(s.k, Z(s.z), s.n);
    for (const Pair& v : r ? vr : vn) log.rail[M.edge(Z(v.first), Z(v.second))]++;
    for (const K& k : r ? kr : kn) for (const GoodAmount& a : k.g) put(Z(k.z), a.good, a.qty);
    choose_products();
    log.out.resize(log.sites.size());
    last.used.assign(M.edges.size(), 0); last.stuck.assign(M.edges.size(), 0);
    enemy_cap = int(std::count_if(units.begin(), units.end(), [&](const Unit& u) { return u.side != p; })) + std::array{1, 3, 6}[dif];
    for (Unit& u : units) if (u.side == p) u.history = {{1, "En "_t + std::string(M.zones[u.zone].name) + " desde el principio"_t}};
}

bool Game::open(Tech t) const {
    const TechInfo& x = kPlayerTech[t];
    return x.cost && !mine(t) && (x.before == kNoTech || mine(x.before));
}

// --- the enemy's economy: workshops and totals, no map -------------------------
double Game::enemy_rate(Side s, EnemyGood g) const {
    double m = kEnemyOutput[g] * (has(s, kNightShift) ? 1.15 : 1) * (has(s, kMobilised) ? 1.2 : 1);
    if (g == eAmmo && has(s, kSerialAmmo)) m *= 1.3;
    return m * kEnemyRate[difficulty];
}
int Game::enemy_recruits(Side s) const {
    return int(std::floor(kEnemyRate[difficulty] * (900 + points(s) * 32) * (has(s, kFieldHospitals) ? 1.15 : 1) / 50 + .5)) * 50;
}
std::vector<bool> Game::connected(Side s) const {
    std::vector<bool> in(kZones); std::vector<int> q;
    for (int z : side_info(s).sources) if (owns(z, s)) in[z] = true, q.push_back(z);
    for (std::size_t i = 0; i < q.size(); ++i) for (const Neighbour& n : map().next[q[i]]) if (owns(n.zone, s) && !in[n.zone]) in[n.zone] = true, q.push_back(n.zone);
    return in;
}
void Game::enemy_workshops(Side s) {
    SideState& S = sides[s]; int n = 0; for (int w : S.workshops) n += w;
    const double k = has(s, kForwardDumps) ? .75 : 1; double m = 0, v = 0, fm = 0, fv = 0;
    for (const Unit& u : units) if (u.side == s) {
        const MixStats d = stats(u.mix);
        m += d.ammo * (front(u.zone) ? .09 : .02) * k; v += d.men / 450. * .24 * k; fm += d.ammo * (100 - u.ammo) / 100; fv += d.men / 450. * (100 - u.food) / 100;
    }
    const double ammo = m * 1.6 + fm * .25, food = v + fv * .2;
    std::array<int, kEnemyGoods> F{};
    const double lack_a = S.stock[eAmmo] < 25 ? 30 : 0, lack_f = S.stock[eFood] < 25 ? 20 : 0;
    F[eFood] = int(std::min<double>(n, std::max(1., std::ceil((food + lack_f * .3 - std::max(0., S.stock[eFood] - 40) * .2) / enemy_rate(s, eFood))))); n -= F[eFood];
    F[eAmmo] = int(std::min<double>(std::max(0, n), std::max(1., std::ceil((ammo + lack_a * .35 - std::max(0., S.stock[eAmmo] - 60) * .2) / enemy_rate(s, eAmmo))))); n -= F[eAmmo];
    const MixStats c = stats(S.designs[0].mix());
    std::array<double, 4> w{}; constexpr EnemyGood g[4] = {eRifles, eMg, eGuns, eVehicles};
    for (int i = 0; i < 4; ++i) w[i] = std::max(0., c.abstract[g[i]] * 1.5 + 4 - S.stock[g[i]]) / kEnemyOutput[g[i]];
    while (n > 0) {
        int b = 0; for (int i = 1; i < 4; ++i) if (w[i] > w[b]) b = i;
        if (w[b] <= .4) {
            if (F[eWorks] < 2) { F[eWorks]++; n--; continue; }
            F[eAmmo] += (n + 1) / 2; F[eFood] += n / 2; break;
        }
        F[g[b]]++; w[b] -= 2; n--;
    }
    S.workshops = F;
}
void Game::enemy_plan(Side s) {
    SideState& S = sides[s];
    static constexpr Tech want[] = {kDrill, kNightShift, kRangedFire, kSapperTech, kSerialAmmo, kCrossfire, kAntiTankGun, kTankTech, kFortify, kFieldHospitals, kInfiltration, kCombinedArms, kMotor, kMobilised, kForwardDumps, kVeteranStaff};
    if (S.researching.empty()) for (Tech t : want) if (!S.tech[t] && (kEnemyTech[t].before == kNoTech || S.tech[kEnemyTech[t].before])) { S.researching = {t}; break; }
    enemy_workshops(s);
    if (S.tech[kTankTech] && std::none_of(S.designs.begin(), S.designs.end(), [](const Template& t) { return t.name == "División blindada"; }))
        S.designs.insert(S.designs.begin(), {"División blindada", {{kInfantry, kInfantry, kInfantry, kMgBn}, {kInfantry, kInfantry, kTankBn, kTankBn}}, {kArtillery, kEmpty, kEmpty}});
    for (const Template& t : S.designs) {
        const Mix m = t.mix(); const MixStats c = stats(m);
        const int have = int(std::count_if(units.begin(), units.end(), [&](const Unit& u) { return u.side == s; }) + long(S.forming.size()));
        bool enough = S.recruits >= c.men && !blocked(s, m);
        for (int g = 0; g < kEnemyGoods; ++g) enough = enough && (c.abstract[g] <= 0 || S.stock[g] >= c.abstract[g]);
        if (S.forming.size() >= 3 || have >= enemy_cap || !enough) continue;
        S.recruits -= c.men;
        for (int g = 0; g < kEnemyGoods; ++g) S.stock[g] -= c.abstract[g];
        const int n = ++S.raised; S.forming.push_back({nth_division(n), m, c.weeks, {Echelon::kDivision, n}});
    }
}
void Game::enemy_economy(Side s) {
    SideState& S = sides[s]; const std::vector<bool> in = connected(s);
    S.recruits += enemy_recruits(s);
    for (int g = 0; g < eWorks; ++g) S.stock[g] += S.workshops[g] * enemy_rate(s, EnemyGood(g));
    S.works += S.workshops[eWorks] * enemy_rate(s, eWorks);
    for (const double cost = has(s, kMobilised) ? 8 : 12; S.works >= cost;) { S.works -= cost; S.workshops[eWorks]++; }
    if (!S.researching.empty()) {
        const double x = 12. / double(S.researching.size());
        for (Tech t : std::vector(S.researching)) if ((S.progress[t] += x) >= kEnemyTech[t].cost) { S.tech[t] = true; std::erase(S.researching, t); }
    }
    const double k = has(s, kForwardDumps) ? .75 : 1;
    std::vector<Unit*> U, L;
    for (Unit& u : units) if (u.side == s) U.push_back(&u);
    for (Unit* u : U) { u->ammo = std::max(0., u->ammo - (front(u->zone) ? kFrontAmmo : kRearAmmo) * k); u->food = std::max(0., u->food - kWeekFood * k); if (in[u->zone]) L.push_back(u); }
    std::stable_sort(L.begin(), L.end(), [&](auto a, auto b) { const bool x = front(a->zone), y = front(b->zone); return x != y ? x : a->ammo < b->ammo; });
    for (Unit* u : L) {
        const MixStats d = stats(u->mix);
        auto fill = [&](double& v, double cap, double& from) { if (!cap) return; const double x = std::min((100 - v) / 100 * cap, from); v = std::min(100., v + x / cap * 100); from -= x; };
        fill(u->food, d.men / 450., S.stock[eFood]); fill(u->ammo, d.ammo, S.stock[eAmmo]);
    }
    for (Unit* u : L) {
        if (u->men >= 100 || u->food < 20) continue;
        const MixStats d = stats(u->mix);
        double x = std::min({12., 100 - u->men, S.recruits / d.men * 100});
        for (int g = 0; g < kEnemyGoods; ++g) if (d.abstract[g] > 0) x = std::min(x, S.stock[g] / d.abstract[g] * 100 / .6);
        x = std::max(0., x); u->men += x; S.recruits = std::max(0., S.recruits - d.men * x / 100);
        for (int g = 0; g < kEnemyGoods; ++g) if (d.abstract[g] > 0) S.stock[g] = std::max(0., S.stock[g] - d.abstract[g] * x / 100 * .6);
    }
    for (Unit* u : U) {
        if (u->food < kStarved) u->morale = std::max(5., u->morale - 12);
        else u->morale = std::min(100., u->morale + (front(u->zone) ? 7 : 14) * (in[u->zone] ? 1 : .4) * (has(s, kVeteranStaff) ? 1.5 : 1));
        u->ready = true;
    }
    static const std::array<std::vector<int>, 2> musters = [] {
        auto ids = [](std::initializer_list<const char*> k) { std::vector<int> v; for (auto x : k) v.push_back(map().zone(x)); return v; };
        return std::array{ids({"mad", "alc", "gua", "tar", "sac", "vil"}), ids({"tor", "tal", "seg", "avi", "sep", "sig"})};
    }();
    std::vector<EnemyForming> left;
    for (EnemyForming& f : S.forming) {
        int z = -1;
        if (--f.weeks <= 0) {
            for (int m : musters[s]) if (owns(m, s) && stacked(m) < kStack) { z = m; break; }
            for (int i = 0; i < kZones && z < 0; ++i) if (owns(i, s) && stacked(i) < kStack) z = i;
        }
        if (z < 0) { left.push_back(f); continue; }
        Unit& u = add_unit(s, f.name, f.mix, z); u.ammo = 60; u.morale = 70; u.formation = f.formation;
    }
    S.forming = std::move(left);
    for (int z = 0; z < kZones; ++z) if (owns(z, s)) {
        const auto here = units_in(z);
        if (!here.empty()) zones[z].trench = std::min(has(s, kFortify) ? 5. : 3., zones[z].trench + (std::any_of(here.begin(), here.end(), [&](int i) { return units[i].mix.count(kSappers); }) ? 1 : .5));
    }
}

// --- the week ----------------------------------------------------------------
Battle Game::attack(const std::vector<int>& at, int z, bool keep_front, Plan plan) {
    Battle refused; refused.side = player; refused.zone = z; refused.won = false; refused.chance = 0;
    if (over || at.empty() || z < 0 || z >= kZones || owns(z, player) || plan < 0 || plan >= kPlans) return refused;
    std::vector<int> ids;
    for (int i : at) {
        if (i < 0 || i >= int(units.size()) || units[i].side != player || !units[i].ready || map().edge(units[i].zone, z) < 0) return refused;
        if (std::find(ids.begin(), ids.end(), units[i].id) != ids.end()) return refused;
        ids.push_back(units[i].id);
    }
    const Battle R = fight(at, z, keep_front, plan);
    battles.pop_back(); record_battle(R);
    log.wounded += double(R.attacker_wounded) / 100;
    home.mood += R.won ? (R.line ? 2 : 1 + map().zones[z].value * .4) : -1.5;
    if (R.won && !R.line && !over) { put(z, kAmmo, 4); put(z, kFood, 4); }
    for (int id : ids) if (const int i = unit_index(id); i >= 0)
        units[i].history.push_back({week, (R.line ? "Rompe una línea en "_t : R.won ? "Toma "_t : "Fracasa ante "_t) + std::string(map().zones[z].name)});
    return R;
}
void Game::after_battles(const std::vector<Zone>& before) {
    for (Site& s : log.sites) if (before[s.zone].owner == player && !owns(s.zone, player)) s.broken = true, s.harm = 0;
    for (int z = 0; z < kZones; ++z) if (before[z].owner == player && !owns(z, player)) home.mood -= 1.5 + map().zones[z].value * .6;
    for (int z = 0; z < kZones; ++z) if (before[z].owner == player && !owns(z, player)) for (Lots& l : log.stock[z]) l.clear();
}
void Game::research() {
    SideState& S = sides[player];
    if (S.researching.empty()) return;
    const double x = 12. / double(S.researching.size());
    for (Tech t : std::vector(S.researching)) if ((S.progress[t] += x) >= kPlayerTech[t].cost) {
        S.tech[t] = true; std::erase(S.researching, t);
        news.push_back("Investigación terminada: "_t + std::string(kPlayerTech[t].name) + ". " + std::string(kPlayerTech[t].help));
    }
}
void Game::arrivals() {
    struct Arrival { int week; Side side; const char* text; std::vector<std::pair<EnemyGood, double>> goods; double recruits = 0; const char* unit = nullptr; Mix m{}; const char* zone = nullptr; Formation formation{}; };
    static const std::vector<Arrival> plan{
        // source: pending. Brigade, number XI.
        {2, kRepublic, "Llegan las primeras Brigadas Internacionales al frente de Madrid.", {}, 0, "XI Brigada Internacional", mix({{kInfantry, 4}, {kMgBn, 2}}), "mad", {Echelon::kBrigade, 11, true}},
        {2, kNational, "Llega material alemán e italiano.", {{eGuns, 8}, {eVehicles, 6}, {eAmmo, 20}}},
        {3, kRepublic, "Desembarca material soviético: carros y cañones.", {{eVehicles, 9}, {eGuns, 6}, {eAmmo, 20}}},
        {7, kNational, "Llegan refuerzos desde el sur.", {}, 0, "Columna del Sur", mix({{kInfantry, 6}, {kMgBn, 1}, {kArtillery, 1}}), "tal"},
        {8, kRepublic, "Se organiza el Ejército Popular con nuevas brigadas mixtas.", {{eRifles, 24}}, 4000},
        {14, kNational, "Se concentran fuerzas para una ofensiva en el Jarama.", {{eAmmo, 35}, {eGuns, 5}}, 3500},
        {14, kRepublic, "Llegan reservas de Levante.", {{eAmmo, 25}, {eRifles, 18}}, 3000},
        // source: pending. Division, number unknown.
        {18, kNational, "Un cuerpo italiano se despliega cerca de Sigüenza.", {{eAmmo, 15}}, 0, "División italiana", mix({{kInfantry, 6}, {kArtillery, 2}, {kMgBn, 1}}), "sig", {Echelon::kDivision}},
        {18, kRepublic, "La aviación y los camiones refuerzan la carretera de Aragón.", {{eVehicles, 6}, {eAmmo, 20}}}};
    for (const Arrival& a : plan) {
        if (a.week != week) continue;
        news.push_back((a.side == player ? "" : "Informe del enemigo: "_t) + tr(a.text)); bool lost = false;
        if (a.unit) {
            int z = map().zone(a.zone);
            if (!owns(z, a.side) || stacked(z) >= kStack) { z = -1; for (int s : side_info(a.side).sources) if (owns(s, a.side) && stacked(s) < kStack) { z = s; break; } }
            if (z >= 0) { Unit& u = add_unit(a.side, a.unit, a.m, z); u.xp = 1; u.morale = 90; u.formation = a.formation; u.history = {{week, "Llega de fuera del mapa"_t}}; } else lost = true;
        }
        if (a.side != player) { sides[a.side].recruits += a.recruits; for (auto [g, q] : a.goods) sides[a.side].stock[g] += q; continue; }
        const Site* st = nullptr;
        for (const Site& s : log.sites) if (s.kind == kArrivals && works_here(s)) { st = &s; break; }
        if (lost) news.back() += " No tienen por dónde entrar y se pierden."_t;
        if (!st) { if (a.recruits > 0 || !a.goods.empty()) news.back() += " La estación de llegadas no funciona: el envío se pierde."_t; continue; }
        put(st->zone, kRecruits, a.recruits / 100, st->id);
        for (auto [g, q] : a.goods) {
            const Good to = g == eVehicles ? kTanks : g == eGuns ? kGuns : g == eRifles ? kRifles : g == eMg ? kMg : g == eFood ? kFood : kAmmo;
            put(st->zone, to, g == eRifles ? q * .7 : q, st->id);
        }
    }
}
void Game::finish() {
    const int r = points(kRepublic); week = kWeeks;
    if (r >= 47) over = Verdict{kRepublic, "La República resiste en Madrid y además ha ganado terreno."_t};
    else if (r >= 36) over = Verdict{kRepublic, "Madrid resiste. El frente queda en tablas y la República conserva la capital."_t};
    else over = Verdict{kNational, "Madrid no ha caído, pero el bando nacional domina sus accesos."_t};
}
void Game::end_week() {
    if (over) return;
    const Side e = other(player); const std::vector<Zone> before = zones;
    battles.clear(); news.clear();
    enemy_plan(e); ai_military(e); after_battles(before);
    for (const Battle& b : battles) log.wounded += double(b.side == player ? b.attacker_wounded : b.defender_wounded) / 100;
    for (const Battle& b : battles) for (int id : b.defenders) if (const int i = unit_index(id); i >= 0 && units[i].side == player)
        units[i].history.push_back({week, (b.line ? "Pierde una línea en "_t : b.won ? "Pierde "_t : "Resiste en "_t) + std::string(map().zones[b.zone].name)});
    for (const Battle& b : battles) record_battle(b);
    if (over) return;
    enemy_economy(e);
    produce(); do_works(); last = transport();
    const auto rank = [&](Priority p) { return std::find(log.order.begin(), log.order.end(), p); };
    if (rank(kDivisions) < rank(kFront)) collect(training_places());  // the player's order also decides who takes first
    if (rank(kCities) < rank(kFront)) feed_cities();
    supply(last);
    if (rank(kCities) >= rank(kFront)) feed_cities();
    drill(); research(); burn_coal(last.work); trade(); raids(); home_front();
    if (over) return;
    for (int z = 0; z < kZones; ++z) if (owns(z, player)) {
        const auto here = units_in(z);
        if (!here.empty()) zones[z].trench = std::min(3., zones[z].trench + (std::any_of(here.begin(), here.end(), [&](int i) { return units[i].mix.count(kSappers); }) ? 1 : .5));
    }
    if (madrid_lines < 3 && week - madrid_week >= 2) { madrid_lines++; madrid_week = week; }
    ++week;
    arrivals(); next_dilemma(); choose_products();
    if (week > kWeeks) finish();
    else if (points(player) < 12) over = Verdict{e, "Tu frente se ha hundido: ya no te quedan zonas con las que rehacerte."_t};
}

std::string number(double v) {
    std::string s = std::to_string(long(std::floor(std::abs(v) + .5)));
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(std::size_t(i), language() == Language::kEnglish ? "," : ".");
    return (v < -.5 ? "-" : "") + s;
}
std::string amount(Good g, double crates) { return number(crates * kGoodInfo[g].scale); }

}  // namespace syl
