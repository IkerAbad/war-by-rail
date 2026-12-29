// The home front: workers, support, laws, trade, air raids and dilemmas.
#include "game.hpp"
#include <algorithm>
#include <cmath>

namespace syl {

namespace {
constexpr double kExportLot = 6, kExportPrice[] = {.5, .8, .4};   // iron, chemicals, grain: funds per wagon
constexpr double kRaid[3] = {.2, .35, .5};
bool factory(const Site& s) { return s.kind != kArrivals && kBuildingInfo[s.kind].jobs >= 10; }
}  // namespace

int Game::people() const { int n = 0; for (int z = 0; z < kZones; ++z) if (owns(z, player)) n += map().zones[z].people; return n; }
double Game::workers() const { return std::max(0., people() * 5.6 * effect(kLabour) - home.enlisted * .3); }
double Game::jobs() const { double n = 0; for (const Site& s : log.sites) if (works_here(s)) n += kBuildingInfo[s.kind].jobs * s.level; return n; }
double Game::income() const { return (2 + people() * .11) * std::min(1.3, home.support / 60) - kLawInfo[kPress].option[std::size_t(home.law[kPress])].cost; }
double Game::city_food(int z) const { const int n = map().zones[z].people; return n >= 3 ? n * .27 * effect(kRations) : 0; }  // villages feed themselves
bool Game::gate_open() const { return std::any_of(log.sites.begin(), log.sites.end(), [&](const Site& s) { return s.kind == kArrivals && works_here(s); }); }

std::vector<Part> Game::support_parts() const {
    std::vector<Part> P{{"Punto de partida"_t, 62}};
    for (int l = 0; l < kLaws; ++l) if (const LawOption& o = kLawInfo[l].option[std::size_t(home.law[l])]; o.support) P.push_back({std::string(kLawInfo[l].name) + ": " + std::string(o.name), o.support});
    if (home.fed < .97) P.push_back({"Hambre en las ciudades"_t, -35 * (1 - home.fed)});
    if (log.wounded > 3) P.push_back({"Heridos sin atender"_t, -std::min(12., log.wounded * .4)});
    if (std::abs(home.mood) >= .5) P.push_back({home.mood > 0 ? "Buenas noticias"_t : "Malas noticias"_t, home.mood});
    return P;
}
double Game::support_target() const { double t = 0; for (const Part& p : support_parts()) t += p.value; return std::clamp(t, 0., 100.); }

// Cities eat from their own stores after the trains have run.
void Game::feed_cities() {
    double want = 0, got = 0;
    for (int z = 0; z < kZones; ++z) if (owns(z, player)) if (const double q = city_food(z); q > 0) { want += q; got += total(take(z, kFood, q)); }
    home.fed = want > 0 ? got / want : 1;
}

void Game::home_front() {
    log.wounded *= .85; home.mood *= .8;
    home.support = std::clamp(home.support + std::clamp(support_target() - home.support, -5., 4.), 0., 100.);
    home.funds = std::max(0., home.funds + income());
    if (home.funds <= 0 && home.law[kPress]) { home.law[kPress] = 0; news.push_back("Sin fondos: la propaganda se detiene."_t); }
    // strikes and worn-out machines
    std::vector<Site*> F;
    for (Site& s : log.sites) if (works_here(s) && factory(s)) F.push_back(&s);
    const bool strike = home.support < 30 && random() < (30 - home.support) / 30 + .2, worn = home.law[kHours] == 2 && random() < .3;
    if (!F.empty() && (strike || worn)) {
        Site* s = F[std::size_t(random() * double(F.size()))]; s->broken = true;
        news.push_back((strike ? "Disturbios por el descontento: "_t : "Una avería por tanto turno: "_t) + site_name(*s) + " deja de funcionar."_t);
    }
    if (home.support <= 5) over = Verdict{other(player), "La retaguardia se ha levantado contra la guerra: sin fábricas ni trenes, el frente se deshace."_t};
}

// The enemy's aircraft; an anti-aircraft battery covers its zone and the ones around it.
void Game::raids() {
    if (week < 3 || random() >= kRaid[difficulty]) return;
    std::vector<Site*> T;
    for (Site& s : log.sites) if (works_here(s) && s.kind != kArrivals && s.kind != kFlak) for (int i = 0; i < s.level; ++i) T.push_back(&s);
    if (T.empty()) return;
    Site& s = *T[std::size_t(random() * double(T.size()))];
    const std::string where(map().zones[s.zone].name);
    const bool covered = std::any_of(log.sites.begin(), log.sites.end(), [&](const Site& f) { return f.kind == kFlak && works_here(f) && (f.zone == s.zone || map().edge(f.zone, s.zone) >= 0); });
    if (covered && random() < .75) { news.push_back("La defensa antiaérea rechaza un bombardeo sobre "_t + where + "."); return; }
    if (log.engines > 4 && random() < .25) { log.engines -= 1; news.push_back("Bombardeo sobre "_t + where + ": perdemos una locomotora."_t); return; }
    s.broken = true; news.push_back("Bombardeo sobre "_t + where + ": " + std::string(kBuildingInfo[s.kind].name) + " fuera de servicio."_t);
}

// --- trade -------------------------------------------------------------------
bool Game::buy(int item, bool border) {
    if (over || item < 0 || item >= int(kMarket.size()) || home.orders.size() >= 8 || home.funds < price(item, border)) return false;
    home.funds -= price(item, border);
    home.orders.push_back({++log.last_id, item, border ? 2 : 4, border});
    return true;
}
void Game::set_export(Good g, int lots) { if (!over && g >= kIron && g <= kGrain && lots >= 0 && lots <= 2) home.exports[g] = std::int8_t(lots); }
void Game::trade() {
    const Site* gate = nullptr;
    for (const Site& s : log.sites) if (s.kind == kArrivals && works_here(s)) { gate = &s; break; }
    if (gate) for (Good g : {kIron, kChem, kGrain}) if (home.exports[g]) {
        double keep = 0;                                   // factories at the station come first
        for (const Site& s : log.sites) if (s.zone == gate->zone && works_here(s)) for (const GoodAmount& a : recipe(s).in) if (a.good == g) keep += a.qty * level_factor(s) * 1.6;
        home.funds += total(take(gate->zone, g, std::clamp(stock(gate->zone, g) - keep, 0., home.exports[g] * kExportLot))) * kExportPrice[g];
    }
    for (Purchase& p : home.orders) {
        if (p.left > 0) --p.left;
        if (p.left > 0 || !gate) continue;
        p.left = -1; const MarketItem& m = kMarket[std::size_t(p.item)];
        if (random() < (p.border ? .05 : .2)) { news.push_back("Se pierde por el camino una compra: "_t + std::string(m.name) + "."); continue; }
        if (m.good == kNoGood) log.engines += m.qty; else put(gate->zone, m.good, m.qty, gate->id);
        news.push_back("Llega una compra del extranjero: "_t + std::string(m.name) + ".");
    }
    std::erase_if(home.orders, [](const Purchase& p) { return p.left < 0; });
}

// --- laws and orders ------------------------------------------------------------
bool Game::set_law(Law l, int o) {
    if (over || l < 0 || l >= kLaws || o < 0 || o > 2 || home.law[l] == o || (home.changed[l] && week - home.changed[l] < 3)) return false;
    home.law[l] = std::int8_t(o); home.changed[l] = week;
    return true;
}
bool Game::set_paused(int id, bool on) {
    Site* s = site(id);
    if (over || !s || !owns(s->zone, player) || (kBuildingInfo[s->kind].jobs == 0 && s->kind != kOffice)) return false;
    s->paused = on; choose_products();
    return true;
}
void Game::set_orders(int id, Stance s, Care c) {
    const int i = unit_index(id);
    if (over || i < 0 || units[i].side != player || s < 0 || s >= kStances || c < 0 || c >= kCares) return;
    units[i].stance = s; units[i].care = c;
}
bool Game::sabotage() {
    if (over || home.funds < 10) return false;
    home.funds -= 10;
    SideState& e = sides[other(player)];
    if (random() < .65) { e.stock[eAmmo] *= .65; e.stock[eFood] *= .75; news.push_back("Sabotaje conseguido: arde un tercio de la munición enemiga."_t); }
    else { home.mood -= 2; news.push_back("El sabotaje fracasa y el enemigo lo cuenta por la radio."_t); }
    return true;
}
bool Game::hire_spies() {
    if (over || home.funds < 5 || home.spies_until > week) return false;
    home.funds -= 5; home.spies_until = week + 4;
    return true;
}
bool Game::bomb(int z) {
    if (over || z < 0 || z >= kZones || owns(z, player) || home.funds < 12 || home.struck == week) return false;
    home.funds -= 12; home.struck = week;
    zones[z].trench = std::max(0., zones[z].trench - 1);
    for (int i : units_in(z)) { Unit& u = units[i]; u.morale = std::max(5., u.morale - 14); u.men = std::max(std::min(u.men, 10.), u.men - 4 - random() * 5); }
    return true;
}

// --- dilemmas ---------------------------------------------------------------------
double Game::take_any(Good g, double q) {                  // from the fullest stores first
    double got = 0;
    for (int guard = 0; guard < kZones && q - got > 1e-6; ++guard) {
        int z = -1; for (int i = 0; i < kZones; ++i) if (owns(i, player) && stock(i, g) > 1e-6 && (z < 0 || stock(i, g) > stock(z, g))) z = i;
        if (z < 0) break;
        got += total(take(z, g, q - got));
    }
    return got;
}
void Game::give(Good g, double q) {
    if (q < 0) { take_any(g, -q); return; }
    int best = -1, most = -1;                              // the biggest town you hold
    for (int z = 0; z < kZones; ++z) if (owns(z, player) && map().zones[z].people > most) best = z, most = map().zones[z].people;
    if (best >= 0) put(best, g, q, origin_zone(best));
}
void Game::apply(const Effects& e) {
    home.funds = std::max(0., home.funds + e.funds); home.support = std::clamp(home.support + e.support, 6., 100.);
    for (auto [g, q] : {std::pair{kSteel, e.steel}, {kFood, e.food}, {kAmmo, e.ammo}, {kCoal, e.coal}, {kRecruits, e.recruits}, {kRifles, e.rifles}}) if (q) give(g, q);
    log.engines = std::max(1., log.engines + e.engines); log.wounded = std::max(0., log.wounded + e.wounded);
    if (e.morale) for (Unit& u : units) if (u.side == player) u.morale = std::clamp(u.morale + e.morale, 5., 100.);
}
// You cannot promise what you do not have. The last option is always there.
bool Game::can_choose(int o) const {
    if (over || home.dilemma < 0) return false;
    const auto& c = kDilemmas[std::size_t(home.dilemma)].choice;
    if (o < 0 || o >= int(c.size())) return false;
    const Effects& e = c[std::size_t(o)].effect;
    if (o == int(c.size()) - 1) return true;
    if (home.funds + e.funds < 0) return false;
    for (auto [g, q] : {std::pair{kSteel, e.steel}, {kFood, e.food}, {kAmmo, e.ammo}, {kCoal, e.coal}, {kRecruits, e.recruits}, {kRifles, e.rifles}}) if (q < 0) {
        double have = 0; for (int z = 0; z < kZones; ++z) if (owns(z, player)) have += stock(z, g);
        if (have + q < 0) return false;
    }
    return true;
}
void Game::choose(int o) {
    if (!can_choose(o)) return;
    apply(kDilemmas[std::size_t(home.dilemma)].choice[std::size_t(o)].effect); home.dilemma = -1;
}
// An unanswered one takes its last option, which never costs funds; a new one comes about every other week.
void Game::next_dilemma() {
    if (home.dilemma >= 0) choose(int(kDilemmas[std::size_t(home.dilemma)].choice.size()) - 1);
    const int n = int(kDilemmas.size());
    if (random() >= .55) return;
    std::vector<int> fresh; for (int i = 0; i < n; ++i) if (!(home.seen >> i & 1)) fresh.push_back(i);
    if (fresh.empty()) return;
    home.dilemma = fresh[std::size_t(random() * double(fresh.size()))]; home.seen |= 1u << home.dilemma;
}
}  // namespace syl
