// The screens as RML text. No state changes here: every button carries an
// action ("verb argument") that App::act carries out.
#include "app.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace syl {
using std::string; using std::string_view; using std::to_string;

string esc(string_view s) { string o; for (char c : s) { if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else o += c; } return o; }
string lower(string_view s) {
    string o(s);
    for (std::size_t i = 0; i < o.size(); ++i) { if (o[i] >= 'A' && o[i] <= 'Z') o[i] = char(o[i] + 32); else if (std::uint8_t(o[i]) == 0xC3 && i + 1 < o.size() && std::uint8_t(o[i + 1]) >= 0x80 && std::uint8_t(o[i + 1]) <= 0x9E) { o[i + 1] = char(o[i + 1] + 0x20); ++i; } else if (std::uint8_t(o[i]) >= 0x80) ++i; }
    return o;
}
string plural(long n, string_view one, string_view many) { return to_string(n) + " " + string(n == 1 ? one : many); }
string hex(std::uint32_t c) { return put_in("#{:06x}", c); }
string date(int week) {
    static constexpr const char* kMonth[] = {"noviembre", "diciembre", "enero", "febrero", "marzo", "abril", "mayo"}; static constexpr int kDays[] = {30, 31, 31, 28, 31, 30, 31};
    int d = 1 + (week - 1) * 7, m = 0; while (d > kDays[m]) d -= kDays[m++];
    return put_in("{} de {} de {}"_t, d, tr(kMonth[m]), m < 2 ? 1936 : 1937);
}
std::uint32_t site_color(Building k, Good p) {
    switch (k) {
        case kMine: return kGoodInfo[kIron].color; case kChemPlant: return kGoodInfo[kChem].color; case kFarm: return kGoodInfo[kGrain].color; case kFoundry: return kGoodInfo[kSteel].color;
        case kBakery: return kGoodInfo[kFood].color; case kAmmoPlant: return kGoodInfo[kAmmo].color; case kOffice: return kGoodInfo[kRecruits].color; case kTraining: return 0x1f5561; case kDepot: return 0x8a5a1c;
        case kHospital: return 0xb23a55; case kArrivals: return 0x44515c; case kCoalYard: return kGoodInfo[kCoal].color; case kRailShop: return 0x24513f; case kFlak: return 0x5a4a7a; default: return kGoodInfo[p == kNoGood ? kRifles : p].color;
    }
}
char good_icon(Good g) { return char('a' + g); }
char site_icon(Building k) { return char('A' + k); }
Health health(double v, double low, double mid) { return v < low ? Health::kBad : v < mid ? Health::kWarn : Health::kGood; }
Health health(const Unit& u) { return u.ammo < 25 || u.food < 20 || u.morale < 35 || u.men < 35 ? Health::kBad : u.ammo < 50 || u.morale < 55 || u.men < 60 || u.food < 40 ? Health::kWarn : Health::kGood; }
const char* css(Health h) { return h == Health::kGood ? "good" : h == Health::kWarn ? "warn" : "bad"; }

namespace {
string_view zname(int z) { return map().zones[z].name; }
string ename(int e) { return put_in("{}–{}", zname(map().edges[e].a), zname(map().edges[e].b)); }
string ic(char c, std::uint32_t color, string_view cls = "") { return put_in("<i class=\"ic {}\" style=\"color: {};\">{}</i>", cls, hex(color), c); }
string ic(Good g) { return ic(good_icon(g), kGoodInfo[g].color); }
string n0(double v) { return to_string(long(std::floor(v + .5))); }
string dec(double v) { const long t = long(std::floor(v * 10 + .5)); return t % 10 ? put_in("{}{}{}", t / 10, language() == Language::kEnglish ? "." : ",", t % 10) : to_string(t / 10); }
string weeks(long n) { return plural(n, "semana"_t, "semanas"_t); }
string button(string_view action, string_view text, string_view cls = "b", bool off = false) { return off ? put_in("<button class=\"{} off\">{}</button>", cls, text) : put_in("<button class=\"{}\" a=\"{}\">{}</button>", cls, action, text); }
string link(string_view action, string_view text) { return button(action, text, "x"); }
// A division in figures and words, never bars. The thresholds of the colours are the ones of its card on the map.
string marked(double v, double low, double mid, string_view text) { const Health h = health(v, low, mid); return h == Health::kGood ? string(text) : put_in("<span class=\"{}\">{}</span>", css(h), text); }
string morale_word(double m) {
    static constexpr const char* word[] = {"con ganas de atacar", "firme", "cansada", "inquieta", "a punto de romperse", "en desbandada"};
    return tr(word[m >= 85 ? 0 : m >= 70 ? 1 : m >= 55 ? 2 : m >= 35 ? 3 : m >= 15 ? 4 : 5]);   // below 35 the card of the map says it too
}
string days(int d) { return d == 1 ? string("1 día"_t) : put_in("{} días"_t, days_of(d)); }
string men_now(const Unit& u) { return marked(u.men, 35, 60, men_of(stats(u.mix).men * u.men / 100)); }
string figures(const Unit& u, bool front) {
    return put_in("<div class=\"figures\"><span>{}</span><span tip=\"Días que aguanta sin recibir nada y sin combatir\">Munición: {}</span><span tip=\"Días que aguanta sin recibir nada\">Víveres: {}</span><span>Moral: {}</span></div>"_t,
                  put_in("{} hombres"_t, men_now(u)), marked(u.ammo, 25, 50, days(quiet_days(u, front))), marked(u.food, 20, 40, days(food_days(u))), marked(u.morale, 35, 55, morale_word(u.morale)));
}
string goods(const std::array<double, kGoods>& q, bool wide = false) {
    string h;
    for (int g = 0; g < kGoods; ++g) if (q[g] > .5) h += put_in("<div class=\"good\">{}<b>{}</b><span>{}</span></div>", ic(Good(g)), amount(Good(g), q[g]), kGoodInfo[g].name);
    return h.empty() ? "<p class=\"soft\">Nada.</p>"_t : put_in("<div class=\"goods{}\">{}</div>", wide ? " wide" : "", h);
}
string of(string_view good) { return (language() == Language::kEnglish ? "" : "de ") + lower(good); }  // 8 de acero, 8 steel
string short_name(int k) {
    static constexpr const char* n[] = {"Mina", "Química", "Granja", "Acero", "Víveres", "Munición", "Armas", "Reclutas", "Cuartel", "Depósito", "Hospital", "Llegadas", "Carbón", "Trenes", "Antiaérea"};
    return k == kAmmoPlant && language() == Language::kEnglish ? "Ammo" : tr(n[k]);  // the full word does not fit the bar
}
string factors(const std::vector<Factor>& F) { string h; for (const Factor& f : F) h += put_in("<div class=\"factor {}\"><b>{}</b><span>{}</span></div>", f.good ? "good" : "bad", f.good ? "+" : "−", esc(f.text)); return h; }
bool seen(const Game& g, int z) { return g.owns(z, g.player) || g.home.spies_until > g.week || std::any_of(map().next[z].begin(), map().next[z].end(), [&](auto& n) { return g.owns(n.zone, g.player); }); }
Building maker(Good g) { static constexpr Building b[] = {kMine, kChemPlant, kFarm, kFoundry, kAmmoPlant, kBakery, kOffice, kArmsPlant, kArmsPlant, kArmsPlant, kArmsPlant, kCoalYard}; return b[g]; }
string cost(double v) { return n0(v) + (v == 1 ? " fondo"_t : " fondos"_t); }
string signed_n(double v) { return (v < 0 ? "−" : "+") + n0(std::abs(v)); }
string lots(std::initializer_list<std::pair<string, string>> l) { string h; for (auto& [a, t] : l) h += button(a, t); return h; }
}  // namespace

// --- what is holding you back ----------------------------------------------------
struct Notice { int level; string title, text; std::vector<std::pair<string, string>> links; };
static std::vector<Notice> notices(const Game& g, const Forecast& f, const Balance& b) {
    std::vector<Notice> L; const Logistics& l = g.log;
    auto list = [](std::vector<int> z) { std::vector<int> u; for (int x : z) if (std::find(u.begin(), u.end(), x) == u.end()) u.push_back(x); string s; for (std::size_t i = 0; i < u.size() && i < 3; ++i) s += (i ? ", " : "") + string(zname(u[i])); return s + (u.size() > 3 ? "…" : ""); };
    auto look = [](int z, bool troops = false) { return std::pair{put_in("{} {}", troops ? "gotroops" : "go", z), "Ver "_t + string(zname(z))}; };
    std::vector<int> far, full;
    for (const Unit& u : g.units) if (u.side == g.player) { auto it = f.t.depot_of.find(u.id); if (it != f.t.depot_of.end() && it->second <= 0) (it->second == kDepotFull ? full : far).push_back(u.zone); }
    if (!far.empty()) L.push_back({2, plural(long(far.size()), "división"_t, "divisiones"_t) + " sin depósito cerca"_t, put_in("{}. No les llega nada. Un depósito alcanza {} zonas."_t, list(far), g.depot_range()), {look(far[0]), {put_in("tool {}", int(kDepot)), "Construir depósito"_t}}});
    if (!full.empty()) L.push_back({2, plural(long(full.size()), "división se queda"_t, "divisiones se quedan"_t) + " fuera del reparto"_t, list(full) + ". Sus depósitos ya atienden al máximo. Amplía uno o pon otro."_t, {look(full[0])}});
    std::vector<int> stuck; for (std::size_t e = 0; e < f.t.stuck.size(); ++e) if (f.t.stuck[e] > 0) stuck.push_back(int(e));
    std::stable_sort(stuck.begin(), stuck.end(), [&](int x, int y) { return f.t.stuck[x] > f.t.stuck[y]; });
    bool rail = false;
    for (Good k : {kFood, kAmmo, kSteel, kCoal, kIron, kChem, kGrain}) {
        const Shortage& s = f.t.missing[k]; const Site* waiting = nullptr;
        for (std::size_t i = 0; i < l.sites.size() && !waiting; ++i) if (g.works_here(l.sites[i]) && f.out[i].missing == k) waiting = &l.sites[i];
        const bool blocked = s.blocked > s.qty * .5; const int level = k == kFood || k == kAmmo ? 2 : 1;
        if (s.qty < 3 || (!blocked && !waiting && b[k].in >= b[k].out - 1)) continue;
        if (blocked) { if (!rail && !stuck.empty()) { rail = true; L.push_back({level, "Vía llena: "_t + ename(stuck[0]), put_in("Hay {}, pero {} vagones no caben por ahí."_t, lower(kGoodInfo[k].name), n0(s.blocked)), {{put_in("edge {}", stuck[0]), "Ver la vía"_t}}}); } }
        else L.push_back({level, "Falta "_t + lower(kGoodInfo[k].name), put_in("Haces {} por semana y se gastan {}.{}"_t, n0(b[k].in), n0(b[k].out), waiting ? put_in(" Frena a: {} de {}."_t, lower(kBuildingInfo[waiting->kind].name), zname(waiting->zone)) : ""), {{"view chain", "Ver la cadena"_t}}});
    }
    std::vector<int> open; for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && g.front(z) && !g.stacked(z)) open.push_back(z);
    if (!open.empty()) L.push_back({1, plural(long(open.size()), "zona del frente vacía"_t, "zonas del frente vacías"_t), list(open) + ". El enemigo puede entrar sin combatir."_t, {look(open[0], true)}});
    struct Risk { int z; double ratio, weight; int sites; }; std::vector<Risk> risk;
    for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && g.stacked(z)) { const double r = g.danger(z, g.player); const int n = int(std::count_if(l.sites.begin(), l.sites.end(), [&](const Site& s) { return s.zone == z; })); if (r > 1.2) risk.push_back({z, r, r * (map().zones[z].value + n), n}); }
    std::stable_sort(risk.begin(), risk.end(), [](auto& x, auto& y) { return x.weight > y.weight; });
    for (std::size_t i = 0; i < risk.size() && i < 2; ++i) L.push_back({risk[i].ratio > 1.7 ? 2 : 1, string(zname(risk[i].z)) + " puede caer"_t, "Enfrente hay fuerzas superiores. "_t + (risk[i].sites ? "Perderías "_t + plural(risk[i].sites, "edificio"_t, "edificios"_t) + ". " : "") + "Envía refuerzos."_t, {look(risk[i].z, true)}});
    if (g.player == kRepublic && g.madrid_lines < 3) L.push_back({2, g.madrid_lines == 1 ? "A Madrid le queda 1 línea de defensa"_t : put_in("A Madrid le quedan {} líneas de defensa"_t, g.madrid_lines), "Refuérzalo: se rehace una cada dos semanas sin perder otra."_t, {look(kMadrid, true)}});
    const Home& H = g.home;
    if (H.dilemma >= 0) L.push_back({2, string(kDilemmas[std::size_t(H.dilemma)].title), "Hay que decidir. Si no contestas esta semana, se hará lo último de la lista."_t, {{"dilemma", "Decidir"_t}}});
    if (f.t.no_engine > 4) L.push_back({1, "Faltan locomotoras"_t, put_in("{} vagones cargados se quedan sin máquina. {}"_t, n0(f.t.no_engine), l.cold ? "La semana pasada faltó carbón y la mitad no pudo salir."_t : "Compra una fuera o levanta un taller ferroviario."_t), {{"view home", "Comprar"_t}, {put_in("tool {}", int(kRailShop)), "Construir taller"_t}}});
    else if (l.cold) L.push_back({1, "Trenes sin carbón"_t, "La mitad de las locomotoras no puede salir. Haz una carbonera o compra carbón."_t, {{put_in("tool {}", int(kCoalYard)), "Construir carbonera"_t}, {"view home", "Comprar"_t}}});
    if (H.fed < .95) L.push_back({H.fed < .8 ? 2 : 1, "Hambre en las ciudades"_t, put_in("Han comido al {} %. El apoyo cae y con él la producción."_t, n0(H.fed * 100)), {{"view home", "Ver raciones"_t}, {"view chain", "Prioridad de los trenes"_t}}});
    if (H.support < 35) L.push_back({2, "La retaguardia no aguanta más"_t, H.support < 30 ? "Hay disturbios que paran fábricas. Si el apoyo se agota, pierdes la guerra."_t : "Por debajo de 30 empezarán los disturbios."_t, {{"view home", "Ver por qué"_t}}});
    if (g.labour() < .97) L.push_back({1, "Faltan trabajadores"_t, put_in("Tus fábricas piden {} y hay {}: todo rinde al {} %."_t, number(g.jobs() * 100), number(g.workers() * 100), n0(g.labour() * 100)), {{"view home", "Ver mano de obra"_t}}});
    if (const int idle = g.crews() - int(l.works.size()); idle > 0) L.push_back({0, plural(idle, "cuadrilla parada"_t, "cuadrillas paradas"_t), "Elige algo que construir en la barra de abajo del mapa."_t, {{"view map", "Ir al mapa"_t}}});
    if (l.raising.empty() && std::any_of(l.sites.begin(), l.sites.end(), [&](const Site& s) { return s.kind == kTraining && g.works_here(s); })) L.push_back({0, "No estás formando ninguna división"_t, "Diseña una y encárgala."_t, {{"view divisions", "Ir a Divisiones"_t}}});
    bool any = false; for (int t = 0; t < kPlayerTechs; ++t) any |= g.open(Tech(t));
    if (g.sides[g.player].researching.empty() && any) L.push_back({0, "No investigas nada"_t, "Cada semana sin elegir se pierde."_t, {{"view research", "Ir a Investigación"_t}}});
    if (f.t.no_truck > 3 || f.t.trucks_wanted > l.trucks * (1 - g.road_share())) L.push_back({1, "Faltan camiones"_t, f.t.no_truck > 3 ? put_in("{} vagones de carga esperan en las carreteras."_t, n0(f.t.no_truck)) : put_in("El reparto a las divisiones pide {} y hay {}. Les llega menos."_t, n0(f.t.trucks_wanted), n0(l.trucks * (1 - g.road_share()))), {{"view home", "Comprar"_t}, {"view chain", "Repartirlos"_t}}});
    std::vector<int> cut; for (std::size_t e = 0; e < l.harm.size(); ++e) if (l.harm[e] > .15 && g.owns(map().edges[e].a, g.player) && g.owns(map().edges[e].b, g.player) && !g.in_works(Job::kMend, int(e))) cut.push_back(int(e));
    if (!cut.empty()) L.push_back({1, plural(long(cut.size()), "línea dañada"_t, "líneas dañadas"_t), ename(cut[0]) + (cut.size() > 1 ? "…" : "") + ". Las cuadrillas de la línea tardan semanas: una obra lo arregla en una."_t, {{put_in("edge {}", cut[0]), "Ver la vía"_t}, {"repairall", "Reparar todo"_t}}});
    std::vector<int> broken; for (const Site& s : l.sites) if ((s.broken || s.harm > 0) && g.owns(s.zone, g.player) && !g.in_works(Job::kRepair, s.id)) broken.push_back(s.zone);
    if (!broken.empty()) L.push_back({1, plural(long(broken.size()), "edificio dañado"_t, "edificios dañados"_t), list(broken) + ".", {look(broken[0]), {"repairall", "Reparar todo"_t}}});
    std::stable_sort(L.begin(), L.end(), [](auto& x, auto& y) { return x.level > y.level; });
    return L;
}

string App::rml_left() const {
    string h;
    static constexpr const char* step[] = {"Mira la cadena de producción", "Construye algo", "Encarga una división", "Elige una investigación", "Termina la semana"};
    int n = 0; for (int i = 0; i < 5; ++i) n += (g_.tutorial >> i) & 1;
    if (n < 5 && !(g_.tutorial >> 8 & 1)) {
        h += put_in("<div class=\"steps\"><h3>Primeros pasos <small>{} de 5</small></h3>"_t, n);
        for (int i = 0; i < 5; ++i) { const bool ok = g_.tutorial >> i & 1; h += put_in("<div class=\"step{}\"><i class=\"ic\">{}</i><span>{}</span></div>", ok ? " ok" : "", ok ? "v" : " ", tr(step[i])); }
        h += link("hidesteps", "Ocultar"_t) + "</div>";
    }
    h += "<h2>Qué te frena</h2>"_t;
    const auto L = notices(g_, f_, b_);
    if (L.empty()) h += "<p>Nada grave. Buen momento para crecer o atacar.</p>"_t;
    for (const Notice& x : L) { h += put_in("<div class=\"notice n{}\"><div class=\"dot\"/><div class=\"body\"><h4>{}</h4><p>{}</p>", x.level, esc(x.title), esc(x.text)); for (auto& [a, t] : x.links) h += link(a, t); h += "</div></div>"; }
    return h;
}

// --- frame -------------------------------------------------------------------
string App::rml_header() const {
    auto chip = [&](Good g) {
        const Flow& b = b_[g]; const bool flow = is_bulk(g); const double d = flow ? b.in - b.out : b.in; const bool low = flow && d < 0 && b.have < -d * 3;
        return put_in("<div class=\"chip{}\" tip=\"{}: lo que tienes y lo que cambia cada semana\">{}<div><b>{}</b><small>{}{}</small></div></div>", low ? " low" : "", kGoodInfo[g].name, ic(good_icon(g), 0xffffff), amount(g, b.have), d > -.5 / kGoodInfo[g].scale ? "+" : "−", amount(g, std::abs(d)));
    };
    auto group = [&](string_view name, std::initializer_list<Good> l) { string h = put_in("<div class=\"group\"><div class=\"gname\">{}</div><div class=\"chips\">", name); for (Good g : l) if (g != kTanks || g_.mine(kTankTech) || b_[kTanks].have > .5) h += chip(g); return h + "</div></div>"; };
    return put_in("<div class=\"brand\"><b>{}</b><span>Semana {} de {}, {}</span></div><div class=\"stock\">{}{}{}</div>{}"_t, game_title(), g_.week, kWeeks, date(g_.week),
                  group("Materias"_t, {kIron, kChem, kGrain, kCoal, kSteel}), group("Frente"_t, {kAmmo, kFood}), group("Ejército"_t, {kRecruits, kRifles, kMg, kGuns, kTanks}), button("endweek", "Terminar semana"_t, "end"));
}
string App::rml_nav() const {
    string h; int i = 0;
    for (auto [v, k, n] : {std::tuple{View::kMap, "map", "Mapa"_t}, {View::kChain, "chain", "Cadena"_t}, {View::kDivisions, "divisions", "Divisiones"_t}, {View::kHome, "home", "Gobierno"_t}, {View::kResearch, "research", "Investigación"_t}, {View::kReports, "reports", "Partes"_t}, {View::kHelp, "help", "Cómo se juega"_t}})
        h += put_in("<button class=\"{}\" a=\"view {}\" tip=\"Tecla {}\">{}</button>"_t, view_ == v ? "on" : "", k, ++i, n);
    const Home& H = g_.home;
    auto stat = [&](char c, string_view tip, string v, bool bad) { return put_in("<button class=\"stat{}\" a=\"view home\" tip=\"{}\">{}<span>{}</span></button>", bad ? " low" : "", tip, ic(c, bad ? 0xffab9c : 0xcdd6de), v); };
    h += "<div class=\"grow\"/>" + stat('s', "Apoyo de la población, de 0 a 100. Cambia lo que producen las fábricas, los reclutas y la moral"_t, n0(H.support), H.support < 40) + stat('t', "Fondos y lo que ganas cada semana"_t, put_in("{} ({})", n0(H.funds), signed_n(g_.income())), H.funds < 3)
        + stat('y', "Trabajadores que piden tus edificios y los que hay"_t, put_in("{} de {}"_t, number(g_.jobs() * 100), number(g_.workers() * 100)), g_.labour() < .97) + stat('N', "Locomotoras"_t, n0(std::floor(g_.log.engines)), f_.t.no_engine > 4 || g_.log.cold) + stat('3', "Camiones: los que hay y los que pide el reparto a las divisiones"_t, n0(g_.log.trucks), f_.t.no_truck > 3 || f_.t.trucks_wanted > g_.log.trucks * (1 - g_.road_share()));
    return h + put_in("<div class=\"score\"><b style=\"background-color: {};\">{}</b> puntos tuyos, {} del enemigo</div>"_t, hex(kSideColor[g_.player]), g_.points(g_.player), g_.points(other(g_.player)));
}
string App::rml_start() const {
    string h = put_in("<h1>{}</h1><div class=\"sub\">{}</div><p>Madrid, noviembre de 1936. Levanta fábricas, tiende vías y forma divisiones de las que conoces cada fusil.</p>"_t, game_title(), "SPAIN 1936");
    if (saved_) h += put_in("<button class=\"big\" a=\"continue\">Seguir la partida<small>{}, semana {}</small></button>"_t, side_info(saved_->player).name, saved_->week);
    h += put_in("<h2>{}</h2><div class=\"sides\">", saved_ ? "O empieza otra"_t : "Elige bando"_t);
    for (Side s : {kRepublic, kNational}) h += put_in("<button a=\"side {}\" class=\"{}\" style=\"{}\"><b>{}</b><span>{}</span></button>", int(s), start_side_ == s ? "on" : "", start_side_ == s ? "background-color: " + hex(kSideColor[s]) + ";" : "", side_info(s).name, s ? "Ataca Madrid. Industria segura, pero líneas más largas."_t : "Defiende Madrid. Industria junta y cerca del frente."_t);
    h += "</div><div class=\"levels\">";
    for (int d = 0; d < 3; ++d) h += put_in("<button a=\"level {}\" class=\"{}\">{}</button>", d, start_dif_ == d ? "on" : "", std::array{"Fácil"_t, "Normal"_t, "Difícil"_t}[d]);
    return h + put_in("</div><button class=\"big{}\" a=\"new\">{}</button><div class=\"foot\">{}{}</div>", saved_ ? " second" : "", confirm_new_ ? "Se borrará la partida guardada. Pulsa otra vez"_t : "Empezar"_t, link("atlas", "Ver el mapa nuevo de España"_t) + link("lang", language() == Language::kEnglish ? "Español" : "English") + link("fullscreen", "Pantalla completa (F11)"_t), link("exit", "Salir"_t));
}

// --- map: right panel and building bar ------------------------------------------
string App::rml_site(const Site& s) const {
    const BuildingInfo& i = kBuildingInfo[s.kind]; Output o;
    for (std::size_t j = 0; j < g_.log.sites.size() && j < f_.out.size(); ++j) if (g_.log.sites[j].id == s.id) o = f_.out[j];
    string t;
    if (s.broken) t = "<span class=\"bad\">Dañado: no funciona</span>"_t;
    else if (s.kind == kDepot) t = put_in("Atiende a {} de {} divisiones"_t, std::count_if(f_.t.depot_of.begin(), f_.t.depot_of.end(), [&](auto& x) { return x.second == s.id; }), 5 * s.level);
    else if (s.kind == kTraining) t = plural(s.level, "división"_t, "divisiones"_t) + " a la vez"_t;
    else if (s.paused) t = "Parado por orden tuya: sus trabajadores están libres"_t;
    else if (s.kind == kArrivals) t = "Trae 4 de hierro, 2 de químicos, 5 de carbón y 1 de acero por semana, más lo que compres"_t;
    else if (s.kind == kRailShop) t = put_in("Una locomotora cada {} semanas"_t, dec(1 / std::max(.05, g_.capacity(s))));
    else if (s.kind == kFlak) t = "Protege esta zona y las vecinas: rechaza tres de cada cuatro bombardeos"_t;
    else if (o.good != kNoGood) t = put_in("Hará <b>{}</b> de {} {}"_t, amount(o.good, o.qty), amount(o.good, o.max), is_bulk(o.good) ? of(kGoodInfo[o.good].name) : string(kGoodInfo[o.good].unit));
    if (s.harm > 0) t += put_in(" <span class=\"bad\">Dañado al {} %</span>"_t, n0(s.harm * 100));
    if (o.missing != kNoGood) t += put_in(" <span class=\"bad\">Le falta {}</span>"_t, lower(kGoodInfo[o.missing].name));
    if (o.full) t += " <span class=\"bad\">Parado: almacén lleno, nadie se lo lleva</span>"_t;
    string h = put_in("<div class=\"site\"><div class=\"tile\" style=\"background-color: {};\">{}</div><div class=\"body\"><h4>{}{}</h4><p>{}</p>", hex(s.broken ? 0x8b8b85 : site_color(s.kind, s.product)), ic(site_icon(s.kind), 0xffffff), i.name, i.fixed ? "" : put_in(" <small>nivel {}</small>"_t, s.level), t);
    if (s.kind == kArmsPlant) {
        h += put_in("<div class=\"choose\"><button a=\"product {} -1\" class=\"wide {}\" tip=\"Fabrica lo que más retrasa a las divisiones que has encargado\">Automático: lo que más falte</button>"_t, s.id, s.automatic ? "on" : "");
        for (Good g : {kRifles, kMg, kGuns, kTanks}) if (g != kTanks || g_.mine(kTankTech)) h += put_in("<button a=\"product {} {}\" class=\"{}\">{}<span>{}</span></button>", s.id, int(g), !s.automatic && s.product == g ? "on" : "", ic(good_icon(g), !s.automatic && s.product == g ? 0xffffff : kGoodInfo[g].color), kGoodInfo[g].name);
        h += "</div>";
    }
    const Work* w = nullptr; for (const Work& x : g_.log.works) if ((x.job == Job::kUpgrade || x.job == Job::kRepair) && x.target == s.id) w = &x;
    if (w) h += put_in("<p class=\"busy\">En obras: {}</p>"_t, w->started ? weeks(w->left) : "esperando acero"_t);
    else if (s.broken || s.harm > 0) h += button(put_in("repair {}", s.id), put_in("Reparar<small>{}, {}</small>"_t, g_.repair_steel(s) ? put_in("{} acero"_t, g_.repair_steel(s)) : "gratis"_t, weeks(g_.build_weeks(1))), "b tall");
    else if (!i.fixed && s.level < 3) h += button(put_in("upgrade {}", s.id), put_in("Ampliar<small>{} acero, {}</small>"_t, i.steel + s.level, weeks(g_.build_weeks(1 + s.level))), "b tall");
    if (const double n = kBuildingInfo[s.kind].jobs * s.level * 100.; (n > 0 || s.kind == kOffice) && !s.broken) h += link(put_in("pause {}", s.id), s.paused ? "Volver a abrir"_t : n > 0 ? put_in("Parar ({} trabajadores)"_t, number(n)) : "Parar"_t);
    return h + "</div></div>";
}
string App::rml_unit(const Unit& u) const {
    const bool on = marked_.count(u.id);
    return put_in("<div class=\"unit\"><button class=\"check {} {}\" {}><i class=\"ic\">{}</i></button><div class=\"body\"><button class=\"name\" a=\"unit {}\">{}</button>{}{}</div></div>", on ? "on" : "", u.ready ? "" : "off", u.ready ? put_in("a=\"mark {}\"", u.id) : "", on ? "v" : " ", u.id, esc(tr(u.name)), (u.ready ? string() : string(" <small>ya ha actuado</small>"_t)) + (u.stance == kHoldFast ? " <small>resiste</small>"_t : u.stance == kElastic ? " <small>cede</small>"_t : "") + (u.care == kFirst ? " <small>preferente</small>"_t : u.care == kSaving ? " <small>ahorra</small>"_t : ""), figures(u, g_.front(u.zone)));
}
string App::rml_edge() const {
    const EdgeInfo& e = map().edges[edge_]; const int n = g_.log.rail[edge_]; const double used = f_.t.used[edge_], cap = f_.capacity[edge_];
    std::array<double, kGoods> load{};
    for (const Shipment& s : f_.t.sent) for (std::size_t i = 1; i < s.path.size(); ++i) if (map().edge(s.path[i - 1], s.path[i]) == edge_) load[s.good] += s.qty;
    const Work* w = nullptr; for (const Work& x : g_.log.works) if (x.job == Job::kRail && x.target == edge_) w = &x;
    const bool stuck = f_.t.stuck[edge_] > 0, ours = g_.owns(e.a, g_.player) && g_.owns(e.b, g_.player);
    string h = put_in("<h2>{}</h2><p class=\"soft\">{}</p><div class=\"huge {}\"><b>{}</b><span>de {} vagones esta semana</span></div>{}<h3>Qué lleva</h3>{}"_t, ename(edge_), n ? put_in("Vía de nivel {}."_t, n) : "Solo hay carretera."_t, stuck ? "bad" : used / cap > .75 ? "warn" : "good", n0(used), n0(cap),
                      stuck ? put_in("<p class=\"alert\">Se quedan {} vagones sin pasar.</p>"_t, n0(f_.t.stuck[edge_])) : "", goods(load));
    if (const double d = g_.log.harm[std::size_t(edge_)]; d > .02) {
        h += put_in("<p class=\"alert\">Cortada en parte: pierde un {} % de lo que cabe.</p>"_t, n0(d * 100));
        const Incident* last = nullptr; for (const Incident& i : g_.incidents) if (i.edge == edge_ && !i.repelled) last = &i;
        if (last) h += link(put_in("incident {}", last->id), "Ver el informe"_t);
        if (g_.in_works(Job::kMend, edge_)) h += "<p class=\"busy\">Reparación en marcha.</p>"_t; else if (ours) h += button(put_in("mend {}", edge_), put_in("Reparar la línea<small>{}, {}</small>"_t, n ? "1 acero"_t : "gratis"_t, weeks(g_.build_weeks(1))), "b main tall");
    }
    if (w) h += put_in("<p class=\"busy\">En obras: {}</p>"_t, w->started ? weeks(w->left) : "esperando acero"_t);
    else if (n < 3 && ours) h += button(put_in("rail {}", edge_), put_in("{}<small>{} acero, {}</small>"_t, n ? "Ampliar vía"_t : "Tender vía"_t, 4 + n, weeks(g_.build_weeks(2 + e.river))), "b tall");
    else if (n >= 3) h += "<p class=\"soft\">Ya está al máximo.</p>"_t;
    if (e.river) h += "<p class=\"soft\">Cruza un río: tarda una semana más.</p>"_t;
    return h + "<p>" + link(put_in("go {}", e.a), "Ver "_t + string(zname(e.a))) + link(put_in("go {}", e.b), "Ver "_t + string(zname(e.b))) + "</p>";
}
string App::rml_zone() const {
    const ZoneInfo& z = map().zones[zone_]; const TerrainInfo& t = kTerrainInfo[z.terrain]; const auto here = g_.units_in(zone_); const bool own = g_.owns(zone_, g_.player);
    string h = put_in("<h2>{}</h2><p class=\"soft\">{}. {}{}. Trincheras {}. {}.</p>"_t, z.name, side_info(g_.zones[zone_].owner).name, t.name, t.defence > 1 ? put_in(", +{} % al defender"_t, n0(t.defence * 100 - 100)) : "", int(g_.zones[zone_].trench), plural(z.value, "punto"_t, "puntos"_t));
    if (zone_ == kMadrid) h += put_in("<p class=\"note\"><b>Líneas de defensa: {} de 3.</b> Madrid solo cae cuando se rompen las tres. Se rehace una cada dos semanas sin perder otra.</p>"_t, g_.madrid_lines);
    if (!own) {
        if (!seen(g_, zone_)) return h + "<p>Está lejos del frente: no sabes qué hay.</p>"_t;
        if (here.empty()) h += "<p>No se ve a nadie defendiendo.</p>"_t; else h += "<h3>Defensores vistos</h3>"_t;
        for (int i : here) { const Unit& u = g_.units[i]; h += put_in("<div class=\"row\"><b>{}</b><span>{}, moral {}</span></div>"_t, esc(tr(u.name)), u.men > 75 ? "completa"_t : u.men > 45 ? "con bajas"_t : "muy castigada"_t, u.morale > 65 ? "alta"_t : u.morale > 40 ? "media"_t : "baja"_t); }
        if (!here.empty() || g_.zones[zone_].trench >= 1) h += "<p>" + button(put_in("bomb {}", zone_), "Bombardear desde el aire<small>12 fondos. −1 trinchera, −14 de moral</small>"_t, "b tall", g_.home.struck == g_.week || g_.home.funds < 12) + "</p>";
        return h + (can_attack(zone_).empty() ? "<p>No tienes divisiones vecinas que puedan atacar esta semana.</p>"_t : button(put_in("attack {}", zone_), "Preparar ataque"_t, "b main"));
    }
    string troops, industry;
    if (!here.empty()) {
        troops = "<h3>Divisiones</h3>"_t;
        if (layer_ == Layer::kTroops) { const bool some = std::any_of(here.begin(), here.end(), [&](int i) { return marked_.count(g_.units[i].id) && g_.units[i].ready; }); troops += put_in("<p class=\"note\">{}</p>", some ? string("Pulsa una zona <b class=\"good\">verde</b> para mover"_t) + (g_.front(zone_) ? " o una <b class=\"bad\">roja</b> para atacar"_t : "") + "." : "Marca una división para darle órdenes."_t); }
        for (int i : here) troops += rml_unit(g_.units[i]);
    }
    industry = put_in("<h3>Edificios <small>{} de {} huecos</small></h3>"_t, g_.slots_used(zone_), z.slots);
    bool any = false; for (const Site& s : g_.log.sites) if (s.zone == zone_) { industry += rml_site(s); any = true; }
    if (!any) industry += "<p class=\"soft\">Nada construido.</p>"_t;
    if (z.site != kNoGood) industry += put_in("<p class=\"soft\">{} Yacimiento o tierra buena para {}.</p>"_t, ic(z.site), lower(kGoodInfo[z.site].name));
    industry += put_in("<p class=\"soft\">Una oficina de reclutamiento aquí daría {} reclutas por semana.</p><h3>Almacén</h3>"_t, amount(kRecruits, z.people * g_.effect(kDraft) * std::clamp(g_.home.support / 60, .4, 1.3)));
    std::array<double, kGoods> st{}; for (int g = 0; g < kGoods; ++g) st[g] = g_.stock(zone_, Good(g));
    industry += goods(st) + "<h3>Vías</h3>"_t;
    for (const Neighbour& n : map().next[zone_]) if (g_.owns(n.zone, g_.player)) industry += put_in("<div class=\"row\"><button class=\"name\" a=\"edge {}\">{}</button><span>{}</span></div>", n.edge, zname(n.zone), g_.log.rail[n.edge] ? put_in("{} de {}"_t, n0(f_.t.used[n.edge]), n0(f_.capacity[n.edge])) : "solo carretera"_t);
    return h + (layer_ == Layer::kTroops ? troops + industry : industry + troops);
}
string App::rml_right() const {
    if (edge_ >= 0) return rml_edge();
    if (zone_ >= 0) return rml_zone();
    auto key = [](std::uint32_t c, string_view t, string_view extra = "") { return put_in("<div class=\"key\"><div class=\"sw\" style=\"background-color: {}{};\"/><span>{}</span></div>", hex(c), extra, t); };
    string h = layer_ == Layer::kSupply
        ? "<h2>Suministro</h2><p>Cada número es lo que pasará esta semana por esa vía y lo que cabe. Pulsa una zona para ver sus edificios o una vía para ampliarla.</p>"_t + key(0x24513f, "Va holgada"_t) + key(0xdf9a17, "Casi llena"_t) + key(0xcf3327, "Llena: hay carga que no cabe"_t) + key(0xcf3327, "Zona sin depósito cerca"_t, "4d")
        : "<h2>Tropas</h2><p>Pulsa una zona tuya y luego otra: verde para mover, roja para atacar.</p>"_t + "<h3>Las fichas</h3><p>El signo del recuadro es el arma: aspa, infantería; diagonal, caballería; punto, artillería. Relleno caqui: milicia.</p>"_t +
          "<p>Encima va el tamaño (X brigada, XX división) y al lado el número. «×4» son cuatro unidades en una sola ficha.</p>"_t +
          "<p>Las cifras son los hombres y los días de munición que quedan si no combate: «d» son días. En ámbar, poco; en rojo, apuros.</p>"_t +
          "<p>Del enemigo solo se ve lo que se sabe.</p>"_t;
    std::array<double, kGoods> q{}; for (int g = 0; g < kGoods; ++g) q[g] = b_[g].have;
    return h + "<h3>Lo que hay en todo tu territorio</h3>"_t + goods(q);
}
string App::rml_works() const {
    const auto& W = g_.log.works; const int crews = g_.crews(); string h = "<div class=\"crews\">";
    for (int i = 0; i < crews; ++i) {
        if (i >= int(W.size())) { h += "<div class=\"crew free\"><b>Cuadrilla libre</b><span>Elige abajo qué construir</span></div>"_t; continue; }
        const Work& w = W[std::size_t(i)]; string s;
        if (w.started) s = weeks(w.left);
        else if (g_.stock(w.zone, kSteel) >= w.steel - .05) s = "empieza esta semana"_t;
        else { double way = g_.stock(w.zone, kSteel); for (const Shipment& x : f_.t.sent) if (x.good == kSteel && x.why == kWorks && x.path.back() == w.zone) way += x.qty; s = way >= w.steel - .1 ? string("acero en camino"_t) : put_in("falta acero: {}"_t, n0(w.steel)); }
        h += put_in("<div class=\"crew\" tip=\"{}\"><b>{}</b><span>{}</span><button class=\"no\" a=\"cancel {}\"><i class=\"ic\">x</i></button></div>", esc(w.name), esc(w.name), s, w.id);
    }
    if (int(W.size()) > crews) h += put_in("<div class=\"crew free\"><b>+{} en espera</b><button class=\"no\" a=\"cancel {}\"><i class=\"ic\">x</i></button></div>"_t, W.size() - std::size_t(crews), W.back().id);
    h += "</div><div class=\"palette\">";
    for (int k = 0; k < kBuildings; ++k) {
        const BuildingInfo& b = kBuildingInfo[k]; if (b.fixed) continue;
        const bool on = tool_ == k, off = b.tech != kNoTech && !g_.mine(b.tech);
        h += put_in("<button class=\"{}{}\" {} tip=\"{}: {}{}\">{}<span>{}</span><small>{}</small></button>", on ? "on" : "", off ? " off" : "", off ? "" : put_in("a=\"tool {}\"", k), b.name, b.help, off ? " Hay que investigarlo."_t : "", ic(site_icon(Building(k)), on ? 0xffffff : site_color(Building(k), kNoGood)), short_name(k), b.steel ? put_in("{} acero"_t, b.steel) : "gratis"_t);
    }
    h += put_in("<button class=\"{}\" a=\"tool {}\" tip=\"Vía: une dos zonas vecinas. Pulsa una y luego la otra.\">{}<span>Vía</span><small>4 acero</small></button></div>"_t, tool_ == kRailTool ? "on" : "", kRailTool, ic('r', tool_ == kRailTool ? 0xffffff : 0x24513f));
    if (tool_ >= 0) h += put_in("<div class=\"hint\"><b>{}</b> {} {}</div>", tool_ == kRailTool ? (from_ >= 0 ? put_in("Desde {}: pulsa la zona vecina."_t, zname(from_)) : string("Pulsa la zona donde empieza la vía."_t)) : put_in("{}: pulsa una zona verde."_t, kBuildingInfo[tool_].name), tool_ == kRailTool ? "" : kBuildingInfo[tool_].help, link("tool -1", "Cancelar (Esc)"_t));
    return h;
}

// --- production chain -------------------------------------------------------------
string App::rml_chain() const {
    std::array<double, kGoods> ordered{};
    for (const Raising& r : g_.log.raising) if (r.drill < 0) for (const GoodAmount& a : r.need) ordered[a.good] += a.qty - total(r.got[a.good]);
    static constexpr const char* use[] = {"fundiciones", "munición", "víveres", "armas, munición y obras", "divisiones", "divisiones y ciudades", "divisiones nuevas y bajas", "divisiones nuevas y bajas", "divisiones nuevas", "divisiones nuevas", "divisiones nuevas", "fundiciones y trenes"};
    auto card = [&](Good g) {
        const Flow& b = b_[g]; const Shortage& s = f_.t.missing[g]; const bool flow = is_bulk(g); const double mx = std::max({b.in, b.out, 1.});
        bool waiting = false; for (std::size_t i = 0; i < g_.log.sites.size(); ++i) waiting |= g_.works_here(g_.log.sites[i]) && f_.out[i].missing == g;
        string t; const char* c = "good";
        if (flow) {
            const double d = b.in - b.out;
            if (s.blocked > s.qty * .5 && s.qty > 2) t = "Hay, pero no llega: vía llena"_t, c = "bad";
            else if (d < -1) { const bool ok = b.have / -d > 4; t = ok ? "Gastas más de lo que haces, pero tienes reserva"_t : put_in("Faltan {} por semana"_t, n0(-d)); c = ok ? "warn" : "bad"; }
            else if (waiting) t = "Llega justo: hay una fábrica esperando"_t, c = "warn";
            else t = d > mx * .5 ? "Te sobra"_t : "Equilibrado"_t;
        } else if (const double x = std::max(0., ordered[g] - b.have); x > .05) { t = put_in("Faltan {} para lo encargado{}"_t, amount(g, x), b.in > 0 ? ": " + weeks(long(std::ceil(x / b.in))) : ""); c = b.in > 0 ? "warn" : "bad"; }
        else t = "Cubierto"_t;
        string h = put_in("<div class=\"card {}\" id=\"card-{}\"><div class=\"top\">{}<h3>{}</h3><b>{}</b></div><p class=\"state\">{}</p>", c, int(g), ic(g), kGoodInfo[g].name, amount(g, b.have), t);
        if (flow) h += put_in("<div class=\"flow\"><span>Entra</span><em>{}</em></div><div class=\"flow\"><span>Se usa</span><em>{}</em></div>"_t, n0(b.in), n0(b.out));
        else h += put_in("<p class=\"soft\">{}</p>", b.in > 0 ? put_in("Haces {} por semana."_t, amount(g, b.in)) : g == kRecruits ? "Nadie recluta."_t : "Ahora no lo fabrica nadie."_t);
        h += "<div class=\"makers\">";
        for (std::size_t i = 0; i < g_.log.sites.size(); ++i) {
            const Site& x = g_.log.sites[i]; const Output& o = f_.out[i];
            if (x.kind != maker(g) || (x.kind == kArmsPlant && x.product != g) || !g_.owns(x.zone, g_.player)) continue;
            const bool up = g_.in_works(Job::kUpgrade, x.id) || g_.in_works(Job::kRepair, x.id);
            h += put_in("<div class=\"maker\"><button class=\"name\" a=\"go {}\">{}</button><span>{}</span>{}</div>", x.zone, zname(x.zone), x.broken ? "dañado"_t : o.active ? amount(g, o.qty) + (o.missing != kNoGood || o.full ? " de "_t + amount(g, o.max) : "") : "", up ? "<small>en obras</small>"_t : x.broken ? button(put_in("repair {}", x.id), "Reparar"_t, "mini") : x.level < 3 ? button(put_in("upgrade {}", x.id), "Ampliar"_t, "mini") : "<small>máx.</small>"_t);
            if (o.missing != kNoGood || o.full) h += put_in("<p class=\"bad\">{}</p>", o.full ? "almacén lleno"_t : "falta "_t + lower(kGoodInfo[o.missing].name));
        }
        if (g >= kRifles && g <= kTanks) for (const Site& x : g_.log.sites) if (x.kind == kArmsPlant && g_.works_here(x) && x.product != g) h += put_in("<div class=\"maker\"><span class=\"grow\">{}: {}</span>{}</div>", zname(x.zone), lower(kGoodInfo[x.product].name), button(put_in("product {} {}", x.id, int(g)), "Pasar a esto"_t, "mini"));
        return h + put_in("</div><div class=\"bottom\"><small>Para {}</small>{}</div></div>"_t, tr(use[g]), link(put_in("tool {}", int(maker(g))), "Construir"_t));
    };
    auto col = [&](string_view n, std::initializer_list<Good> l) { string h = put_in("<div class=\"col\"><h2>{}</h2>", n); for (Good g : l) if (g != kTanks || g_.mine(kTankTech)) h += card(g); return h + "</div>"; };
    string h = "<div class=\"title\"><h1>Cadena de producción</h1><p>De izquierda a derecha: lo que sacas, lo que haces con ello y para quién es. Rojo es lo que te está frenando.</p></div><div class=\"chain\"><canvas id=\"links\"/>"_t
        + col("Sacar"_t, {kIron, kCoal, kChem, kGrain}) + col("Fundir"_t, {kSteel}) + col("Fabricar"_t, {kAmmo, kFood}) + col("Armar"_t, {kRifles, kMg, kGuns, kTanks}) + col("Gente"_t, {kRecruits}) + "</div><h2>Si no cabe todo en los trenes, primero va…</h2><div class=\"order\">"_t;
    static constexpr const char* what[4][2] = {{"El frente", "Munición, víveres y reemplazos"}, {"Divisiones nuevas", "Reclutas y armas a los centros"}, {"Las fábricas", "Materias primas"}, {"Las ciudades", "Víveres para la población"}};
    for (int i = 0; i < kPriorities; ++i) h += put_in("<div class=\"prio\"><b class=\"num\">{}</b><div><b>{}</b><span>{}</span></div>{}</div>", i + 1, tr(what[g_.log.order[i]][0]), tr(what[g_.log.order[i]][1]), i ? button(put_in("first {}", i), "Subir"_t) : "");
    return h + put_in("</div><p class=\"soft\">El acero de las obras va siempre por delante y lo que vendes fuera, siempre al final. Tus {} locomotoras mueven {} de carga por tramo a la semana; ahora usas {}.</p>"_t, n0(std::floor(g_.log.engines)), n0(f_.t.work_max), n0(f_.t.work))
        + put_in("<h2>Camiones</h2><p>Tienes {}. Llevan carga por las carreteras y reparten del depósito a las divisiones. Unos pocos se rompen cada semana.</p><div class=\"opts trucks\">"_t, n0(g_.log.trucks))
        + button("trucks 0", "<b>Casi todos a repartir</b><small>Tres cuartos para las divisiones</small>"_t, g_.log.truck_share == 0 ? "opt on" : "opt") + button("trucks 1", "<b>Mitad y mitad</b><small>Sirve para casi todo</small>"_t, g_.log.truck_share == 1 ? "opt on" : "opt") + button("trucks 2", "<b>Casi todos a la carretera</b><small>Tres cuartos para la carga</small>"_t, g_.log.truck_share == 2 ? "opt on" : "opt")
        + put_in("</div><p class=\"soft\">El reparto pide {} y tiene {}. La carretera usa {} de carga por tramo y podría mover {}.</p>"_t, n0(f_.t.trucks_wanted), n0(g_.log.trucks * (1 - g_.road_share())), n0(f_.t.road), n0(f_.t.road_max));
}

// --- divisions ---------------------------------------------------------------------
string App::rml_divisions() const {
    const auto& S = g_.sides[g_.player]; std::vector<const Site*> centres; for (const Site& s : g_.log.sites) if (s.kind == kTraining && g_.works_here(s)) centres.push_back(&s);
    string h = "<div class=\"title\"><h1>Divisiones</h1><p>Encargas una, los trenes le llevan gente y armas, se instruye y sale al mapa. Siempre sabrás de dónde vino cada cosa.</p></div><h2>En formación</h2>"_t;
    if (g_.log.raising.empty()) h += "<p>Ninguna. Diseña una abajo y encárgala.</p>"_t;
    for (const Raising& r : g_.log.raising) {
        h += put_in("<div class=\"panel\"><div class=\"top\"><h3>{}</h3><span>{}, en {}</span>{}</div>{}<div class=\"supplies\">"_t, r.name, esc(tr(r.design)), zname(r.zone), link(put_in("drop {}", r.id), "Anular"_t), r.drill >= 0 ? put_in("<p class=\"busy\">Completa. {}</p>"_t, r.drill > 0 ? "En instrucción: "_t + weeks(r.drill) + "." : "Lista: espera sitio en la zona."_t) : "");
        for (const GoodAmount& a : r.need) {
            const double q = total(r.got[a.good]); string from;
            if (a.good >= kRecruits) { Lots l = r.got[a.good]; std::stable_sort(l.begin(), l.end(), [](auto& x, auto& y) { return x.qty > y.qty; }); for (const Lot& x : l) from += put_in("<span><b>{}</b> {}</span>", amount(a.good, x.qty), g_.origin_name(x.from)); }
            h += put_in("<div class=\"supply\"><div class=\"flow\">{}<span>{}</span><em>{} de {}</em></div><div class=\"from\">{}</div></div>"_t, ic(a.good), kGoodInfo[a.good].name, amount(a.good, q), amount(a.good, a.qty), from);
        }
        h += "</div></div>";
    }
    // designer
    const Mix m = draft_.mix(); const MixStats d = stats(m); const bool blocked = g_.blocked(g_.player, m);
    h += "<div class=\"two\"><div class=\"grow\"><h2>Diseñar</h2><div class=\"tabs\">"_t;
    for (std::size_t i = 0; i < S.designs.size(); ++i) h += button(put_in("design {}", i), esc(tr(S.designs[i].name)), int(i) == design_ ? "b on" : "b");
    h += button("design -1", "Nueva"_t, design_ < 0 ? "b on" : "b") + put_in("</div><div class=\"field\"><span>Nombre</span><input type=\"text\" id=\"dname\" maxlength=\"28\" value=\"{}\"/></div><div class=\"regs\">"_t, esc(tr(draft_.name)));
    auto slot = [&](Battalion v, string_view where) {
        string s = put_in("<select class=\"{}\" slot=\"{}\"><option value=\"-1\"{}>(vacío)</option>"_t, v == kEmpty ? "" : "full", where, v == kEmpty ? " selected" : "");
        for (int b = 0; b < kBattalions; ++b) { const bool off = kBattalionInfo[b].tech != kNoTech && !g_.mine(kBattalionInfo[b].tech); s += put_in("<option value=\"{}\"{}{}>{}{}</option>", b, v == b ? " selected" : "", off ? " disabled" : "", kBattalionInfo[b].name, off ? " (sin investigar)"_t : ""); }
        return s + "</select>";
    };
    for (std::size_t r = 0; r < draft_.regiments.size(); ++r) { h += put_in("<div class=\"reg\"><h4>{}.º regimiento</h4>"_t, r + 1); for (std::size_t i = 0; i < 4; ++i) h += slot(draft_.regiments[r][i], put_in("{} {}", r, i)); if (draft_.regiments.size() > 1) h += link(put_in("delreg {}", r), "Quitar"_t); h += "</div>"; }
    h += "<div class=\"reg\"><h4>Apoyo</h4>"_t; for (std::size_t i = 0; i < 3; ++i) h += slot(draft_.support[i], put_in("-1 {}", i));
    h += "</div></div>" + (draft_.regiments.size() < 3 ? button("addreg", "Añadir regimiento"_t) : string()) + "</div><div class=\"panel result\"><h2>Qué sabrá hacer</h2>"_t;
    auto meter = [&](string_view n, double v) { return put_in("<div class=\"flow wide\"><span>{}</span><em>{}</em></div>", n, n0(v)); };
    h += meter("Ataque"_t, d.attack) + meter("Defensa"_t, d.defence) + meter("Munición que gasta"_t, d.ammo);
    string advice;
    if (d.size) {
        if (!m.count(kArtillery) && !m.count(kTankBn)) advice += " Sin artillería ni carros le costará tomar posiciones."_t;
        if (!m.count(kInfantry) && !m.count(kMilitia)) advice += " Sin infantería casi no aguanta el terreno."_t;
        if (m.count(kMgBn) >= 3) advice += " Muy buena defensa, poco útil atacando."_t;
        if (m.count(kArtillery) >= 2 && m.count(kInfantry) >= 5) advice += " Buena para romper el frente."_t;
        if (advice.empty()) advice = " Vale para cualquier tarea."_t;
        advice = put_in("<p>Se mueve {} zonas por semana.{}</p>"_t, d.speed, advice);
    }
    h += advice + "<h3>Necesita</h3>"_t;
    for (const GoodAmount& a : needs(m)) { const double lack = a.qty - b_[a.good].have; h += put_in("<div class=\"need\">{}<b>{}</b> {} <small class=\"{}\">{}</small></div>", ic(a.good), amount(a.good, a.qty), lower(kGoodInfo[a.good].name), lack > .05 ? "bad" : "", lack > .05 ? put_in("tienes {}{}"_t, amount(a.good, b_[a.good].have), b_[a.good].in > 0 ? ", " + plural(long(std::ceil(lack / b_[a.good].in)), "semana más"_t, "semanas más"_t) : " y nadie lo fabrica"_t) : "hay de sobra"_t); }
    if (centres.size() > 1) { h += "<div class=\"field\"><span>Centro</span>"_t; for (const Site* s : centres) h += button(put_in("centre {}", s->zone), zname(s->zone), s->zone == design_zone_ ? "b on" : "b"); h += "</div>"; }
    h += "<div class=\"actions\">" + button("raise", "Encargar"_t, "b main", blocked || !d.size || centres.empty()) + button("savedesign", "Guardar diseño"_t, "b", !d.size) + "</div>";
    if (blocked) { string miss; for (auto [b, c] : m) if (kBattalionInfo[b].tech != kNoTech && !g_.mine(kBattalionInfo[b].tech)) miss += (miss.empty() ? "" : ", ") + string(kBattalionInfo[b].name); h += put_in("<p class=\"alert\">Falta investigar: {}.</p>"_t, miss); }
    else if (centres.empty()) h += "<p class=\"alert\">No tienes centro de instrucción.</p>"_t;
    h += "</div></div>";
    // table
    std::vector<const Unit*> U; for (const Unit& u : g_.units) if (u.side == g_.player) U.push_back(&u);
    std::stable_sort(U.begin(), U.end(), [](auto a, auto b) { return int(health(*a)) > int(health(*b)); });
    h += put_in("<h2>Todas tus divisiones ({})</h2><div class=\"table\"><div class=\"tr th\"><span class=\"c0\">División</span><span class=\"c1\">Zona</span><span class=\"c2\">Hombres</span><span class=\"c2\">Munición</span><span class=\"c2\">Víveres</span><span class=\"c3\">Moral</span><span class=\"c1\">Recibe de</span></div>"_t, U.size());
    for (const Unit* u : U) {
        const auto it = f_.t.depot_of.find(u->id); const int dep = it == f_.t.depot_of.end() ? int(kDepotFar) : it->second; string from = dep == kDepotFull ? "<b class=\"bad\">depósito lleno</b>"_t : "<b class=\"bad\">nadie</b>"_t;
        for (const Site& s : f_.sites) if (s.id == dep) from = "Depósito de "_t + string(zname(s.zone));
        h += put_in("<div class=\"tr\" a=\"unit {}\"><span class=\"c0\"><span class=\"dot {}\"/>{}</span><span class=\"c1\">{}</span>", u->id, css(health(*u)), esc(tr(u->name)), zname(u->zone));
        h += put_in("<span class=\"c2\">{}</span><span class=\"c2\">{}</span><span class=\"c2\">{}</span><span class=\"c3\">{}</span>", men_now(*u), marked(u->ammo, 25, 50, days_of(quiet_days(*u, g_.front(u->zone))) + " d"), marked(u->food, 20, 40, days_of(food_days(*u)) + " d"), marked(u->morale, 35, 55, morale_word(u->morale)));
        h += put_in("<span class=\"c1\">{}</span></div>", from);
    }
    h += "</div><h2>Las piezas</h2><div class=\"pieces\">"_t;
    for (const BattalionInfo& b : kBattalionInfo) {
        string k; for (const GoodAmount& a : b.needs) if (a.good != kNoGood) k += (k.empty() ? "" : ", ") + amount(a.good, a.qty) + " " + lower(kGoodInfo[a.good].name);
        h += put_in("<div class=\"piece{}\"><h4>{}</h4><p>{}</p><small>Ataque {}, defensa {}, munición {}. {}.</small></div>"_t, b.tech != kNoTech && !g_.mine(b.tech) ? " shut" : "", b.name, b.help, dec(b.attack), dec(b.defence), dec(b.ammo), k);
    }
    return h + "</div>";
}

// --- the home front ------------------------------------------------------------------
static string effects_text(const Effects& e) {
    string s; auto add = [&](double v, string t) { if (v) s += (s.empty() ? "" : ", ") + put_in("{} {}", signed_n(v), t); };
    add(e.support, "apoyo"_t); add(e.funds, "fondos"_t); add(e.food, "víveres"_t); add(e.steel, "acero"_t); add(e.ammo, "munición"_t); add(e.coal, "carbón"_t); add(e.recruits * 100, "reclutas"_t); add(e.rifles * 100, "fusiles"_t);
    add(e.engines, std::abs(e.engines) == 1 ? "locomotora"_t : "locomotoras"_t); add(e.morale, "moral de la tropa"_t); add(e.wounded * 100, "heridos"_t);
    return s.empty() ? "Sin efecto"_t : s;
}
void App::show_dilemma() {
    const Dilemma& d = kDilemmas[std::size_t(g_.home.dilemma)]; string h = put_in("<h2>{}</h2><p>{}</p><div class=\"answers\">", d.title, d.text);
    for (std::size_t i = 0; i < d.choice.size(); ++i) { const bool poor = !g_.can_choose(int(i)); h += button(put_in("choose {}", i), put_in("<b>{}</b><small>{}{}</small>", d.choice[i].name, effects_text(d.choice[i].effect), poor ? ". No tienes con qué pagarlo"_t : ""), "answer", poor); }
    open_dialog(h + "</div><p class=\"soft\">Si terminas la semana sin decidir, se hará lo último.</p>"_t + link("close", "Pensarlo luego"_t));
}
string App::rml_home() const {
    const Home& H = g_.home; const double target = g_.support_target();
    string h = "<div class=\"title\"><h1>Gobierno</h1><p>La gente que trabaja, come y se alista. Sin ella no hay fábricas ni divisiones.</p></div>"_t;
    if (H.dilemma >= 0) h += put_in("<div class=\"panel\"><div class=\"top\"><h3>{}</h3><span>Espera tu decisión</span>{}</div></div>"_t, kDilemmas[std::size_t(H.dilemma)].title, button("dilemma", "Decidir"_t, "b main"));
    h += put_in("<div class=\"trio\"><div class=\"panel\"><h3>Apoyo de la población</h3><div class=\"huge {}\"><b>{}</b><span>va hacia {}</span></div>"_t, H.support < 30 ? "bad" : H.support < 45 ? "warn" : "good", n0(H.support), n0(target));
    bool base = true; for (const Part& p : g_.support_parts()) h += put_in("<div class=\"row\"><span>{}</span><b class=\"{}\">{}</b></div>", p.text, p.value < 0 ? "bad" : "", std::exchange(base, false) ? n0(p.value) : signed_n(p.value));
    h += put_in("<p class=\"soft\">Con este apoyo las fábricas y la moral van al {} % y se alista un {} % de lo normal.</p></div>"_t, n0(g_.zeal() * 100), n0(std::clamp(H.support / 60, .4, 1.3) * 100));
    h += put_in("<div class=\"panel\"><h3>Trabajadores</h3><div class=\"huge {}\"><b>{}</b><span>para {} puestos</span></div>"_t, g_.labour() < .85 ? "bad" : g_.labour() < .97 ? "warn" : "good", number(g_.workers() * 100), number(g_.jobs() * 100));
    std::vector<std::pair<double, string>> J; for (int k = 0; k < kBuildings; ++k) { double n = 0; for (const Site& s : g_.log.sites) if (s.kind == k && g_.works_here(s)) n += kBuildingInfo[k].jobs * s.level; if (n > 0) J.push_back({n, string(kBuildingInfo[k].name)}); }
    std::stable_sort(J.begin(), J.end(), [](auto& a, auto& b) { return a.first > b.first; });
    for (std::size_t i = 0; i < J.size() && i < 5; ++i) h += put_in("<div class=\"row\"><span>{}</span><b>{}</b></div>", J[i].second, number(J[i].first * 100));
    h += put_in("<p class=\"soft\">{} De cada diez reclutas, tres dejan un puesto de trabajo. Puedes parar cualquier edificio desde su zona.</p></div>"_t, g_.labour() < 1 ? put_in("Falta gente: todo rinde al {} %."_t, n0(g_.labour() * 100)) : "Hay gente para todo."_t);
    h += put_in("<div class=\"panel\"><h3>Fondos</h3><div class=\"huge {}\"><b>{}</b><span>{} por semana</span></div><div class=\"row\"><span>Lo que comen las ciudades</span><b class=\"{}\">{} %</b></div><div class=\"row\"><span>Heridos esperando</span><b>{}</b></div><div class=\"row\"><span>Locomotoras</span><b>{}</b></div>"_t, H.funds < 5 ? "warn" : "good", n0(H.funds), signed_n(g_.income()), H.fed < .95 ? "bad" : "", n0(H.fed * 100), number(g_.log.wounded * 100), dec(g_.log.engines));
    h += "<p class=\"soft\">Los fondos suben con las zonas que tienes, con el apoyo y con lo que vendes fuera.</p></div></div><h2>Leyes</h2><p class=\"soft\">Cada una se puede cambiar cada tres semanas.</p><div class=\"laws\">"_t;
    for (int l = 0; l < kLaws; ++l) {
        const LawInfo& x = kLawInfo[l]; const int wait = H.changed[l] ? 3 - (g_.week - H.changed[l]) : 0;
        h += put_in("<div class=\"law\"><h3>{}</h3><p>{}{}</p><div class=\"opts\">", x.name, x.help, wait > 0 ? put_in(" <span class=\"busy\">Fija {} más.</span>"_t, weeks(wait)) : "");
        for (int o = 0; o < 3; ++o) { const LawOption& y = x.option[std::size_t(o)]; const bool on = H.law[l] == o; h += button(put_in("law {} {}", l, o), put_in("<b>{}</b><small>{}{}</small>", y.name, y.help, y.support ? put_in(". {} de apoyo"_t, signed_n(y.support)) : ""), on ? "opt on" : "opt", wait > 0 && !on); }
        h += "</div></div>";
    }
    h += put_in("</div><div class=\"two\"><div class=\"grow\"><h2>Comprar fuera</h2><p class=\"soft\">Por mar tarda 4 semanas y uno de cada cinco se pierde. Por la frontera cuesta la mitad más, tarda 2 y casi nunca falla.{}</p><div class=\"table\">"_t, g_.gate_open() ? "" : " <b class=\"bad\">Tu estación de llegadas no funciona: los pedidos esperan.</b>"_t);
    for (std::size_t i = 0; i < kMarket.size(); ++i) {
        const MarketItem& m = kMarket[i]; const int n = int(i); auto b = [&](bool border) { const double p = g_.price(n, border); return button(put_in("buy {} {}", n, border ? 1 : 0), put_in("{}: {}", border ? "Frontera"_t : "Mar"_t, n0(p)), "mini", H.funds < p || H.orders.size() >= 8); };
        h += put_in("<div class=\"tr\"><span class=\"c0\">{}{}</span><span class=\"c1\">{}</span><span>{} {}</span></div>", m.good == kNoGood ? ic(n == kEngineItem ? 'N' : '3', 0x24513f) : ic(m.good), " " + string(m.name), m.good == kNoGood ? n0(m.qty) : amount(m.good, m.qty) + (is_bulk(m.good) ? " vagones"_t : ""), b(false), b(true));
    }
    h += "</div>"; if (!H.orders.empty()) h += "<h3>En camino</h3>"_t;
    for (const Purchase& p : H.orders) h += put_in("<div class=\"row\"><b>{}</b><span>por {}, {}</span></div>"_t, kMarket[std::size_t(p.item)].name, p.border ? "la frontera"_t : "mar"_t, p.left > 0 ? weeks(p.left) : "esperando la estación"_t);
    h += "</div><div class=\"grow\"><h2>Vender fuera</h2><p class=\"soft\">Los trenes lo llevan a la estación de llegadas cuando les sobra sitio.</p><div class=\"table\">"_t;
    static constexpr double price[] = {.5, .8, .4};
    for (Good g : {kIron, kChem, kGrain}) { h += put_in("<div class=\"tr\"><span class=\"c0\">{} {}</span><span class=\"c1\">tienes {}</span><span>"_t, ic(g), kGoodInfo[g].name, n0(b_[g].have)); for (int n = 0; n < 3; ++n) h += button(put_in("export {} {}", int(g), n), n ? put_in("{} por {}"_t, n * 6, dec(n * 6 * price[g])) : "Nada"_t, H.exports[g] == n ? "mini on" : "mini") + " "; h += "</span></div>"; }
    h += "</div><h2>Operaciones</h2><div class=\"table\">"_t;
    h += "<div class=\"tr\"><span class=\"c0\"><b>Red de informadores</b> Cuatro semanas viendo todas las divisiones enemigas</span>"_t + (H.spies_until > g_.week ? put_in("<span>{}</span>", weeks(H.spies_until - g_.week)) : button("spies", "5 fondos"_t, "mini", H.funds < 5)) + "</div>";
    h += "<div class=\"tr\"><span class=\"c0\"><b>Sabotaje</b> Dos de cada tres veces quema un tercio de su munición y un cuarto de sus víveres</span>"_t + button("sabotage", "10 fondos"_t, "mini", H.funds < 10) + "</div>";
    h += "<div class=\"tr\"><span class=\"c0\"><b>Bombardeo aéreo</b> Ablanda una zona antes de atacarla. Se ordena desde el mapa, pulsando la zona</span><span>12 fondos</span></div>"_t;
    return h + "</div></div></div>";
}

string App::rml_research() const {
    const auto& S = g_.sides[g_.player]; string h = "<div class=\"title\"><h1>Investigación</h1><p>12 puntos por semana. Puedes llevar una o dos a la vez; con dos, se reparten. Cada mejora abre la siguiente.</p></div><div class=\"tree\">"_t;
    for (string_view branch : {"Transporte"_t, "Industria"_t, "Fuego"_t, "Tropa"_t}) {
        h += put_in("<div class=\"branch\"><h2>{}</h2>", branch); bool first = true;
        for (int t = 0; t < kPlayerTechs; ++t) {
            const TechInfo& x = kPlayerTech[t]; if (x.branch != branch) continue;
            const bool have = g_.mine(Tech(t)), open = g_.open(Tech(t)), on = std::find(S.researching.begin(), S.researching.end(), t) != S.researching.end(); const double p = S.progress[t], left = x.cost - p;
            const string note = have ? "Conseguida"_t : on ? put_in("En marcha: {}. Pulsa para parar"_t, weeks(long(std::ceil(left / (12. / double(S.researching.size())))))) : open ? weeks(long(std::ceil(left / 12))) + ". Pulsa para empezar"_t : "Antes: "_t + string(kPlayerTech[x.before].name);
            if (!first) h += "<div class=\"wire\"/>"; first = false;
            h += put_in("<button class=\"tech {}\" {}><b>{}</b><span>{}</span><small>{}</small></button>", have ? "have" : on ? "on" : open ? "" : "shut", open ? put_in("a=\"tech {}\"", t) : "", x.name, x.help, note);
        }
        h += "</div>";
    }
    return h + "</div>";
}
// --- reports: what happened, where, and what it cost ----------------------------------
static string line_name(const Game& g, int e) { return (g.log.rail[std::size_t(e)] ? "la vía "_t : "la carretera "_t) + ename(e); }
string App::incident_title(const Incident& i) const {
    const string z(zname(i.zone)), what = i.building == kNoBuilding ? "" : string(kBuildingInfo[i.building].name);
    switch (i.kind) {
        case Kind::kRaidSite: return put_in("Bombardeo sobre {}: {}"_t, z, what);
        case Kind::kRaidLine: return "Bombardeo de "_t + line_name(g_, i.edge);
        case Kind::kBreakdown: return put_in("Avería en {}: {}"_t, z, what);
        case Kind::kRiot: return put_in("Disturbios en {}: {}"_t, z, what);
        case Kind::kStrike: return "Nuestros aviones bombardean "_t + z;
        default: return (i.ours ? i.won ? i.line ? "Rompemos una línea en "_t : "Tomamos "_t : "Falla el ataque a "_t : i.won ? i.line ? "Perdemos una línea en "_t : "Perdemos "_t : "Resistimos en "_t) + z;
    }
}
string App::incident_brief(const Incident& i) const {
    if (i.repelled) return put_in("Rechazado. Aviones derribados: {}"_t, i.downed);
    string s; auto add = [&](double v, const string& t) { if (v >= .5) s += (s.empty() ? "" : ", ") + number(v) + " " + t; };
    for (const Loss& l : i.loss) {
        if (l.what == Loss::kEngines) add(l.qty, l.qty < 1.5 ? "locomotora"_t : "locomotoras"_t);
        if (l.what == Loss::kTrucks) add(l.qty, "camiones"_t);
        if (l.what == Loss::kCargo || l.what == Loss::kStore) add(l.qty * kGoodInfo[l.good].scale, of(kGoodInfo[l.good].name));
        if (l.what == Loss::kDead) add(l.qty, "muertos"_t);
    }
    double us = 0, them = 0; for (const Toll& t : i.toll) (t.ours ? us : them) += t.men;
    if (i.kind == Kind::kBattle && us < 1 && them < 1) return "Sin combate: nadie la defendía"_t;
    if (i.kind == Kind::kBattle) return put_in("Tus bajas: {}. Las suyas: {}"_t, number(us), number(them));
    if (them >= 1) add(them, "bajas enemigas"_t);
    return s.empty() ? "Sin pérdidas de material"_t : "Perdido: "_t + s;
}
string App::rml_toll(const std::vector<Toll>& T) const {
    if (T.empty()) return "";
    string h = "<div class=\"table toll\"><div class=\"tr th\"><span class=\"c0\">División</span><span class=\"c2\">Bajas</span><span class=\"c2\">Fusiles</span><span class=\"c2\">Ametr.</span><span class=\"c2\">Cañones</span><span class=\"c2\">Carros</span></div>"_t;
    for (bool ours : {true, false}) for (const Toll& t : T) if (t.ours == ours) {
        h += put_in("<div class=\"tr\"><span class=\"c0\"><span class=\"dot\" style=\"background-color: {};\"/>{}</span><span class=\"c2\">{}</span>", hex(kSideColor[ours ? g_.player : other(g_.player)]), esc(tr(t.name)), number(t.men));
        for (int k = 0; k < 4; ++k) { const double q = t.arms[std::size_t(k)] * kGoodInfo[kRifles + k].scale; h += put_in("<span class=\"c2\">{}</span>", q >= .5 ? number(q) : "–"); }
        h += "</div>";
    }
    return h + "</div>";
}
void App::show_incident(int id) {
    const Incident* p = incident(id); if (!p) return;
    const Incident& i = *p; inset_ = id; string where, now, acts;
    if (i.edge >= 0) {
        const EdgeInfo& e = map().edges[std::size_t(i.edge)]; const Point a = map().zones[std::size_t(e.a)].pos, b = map().zones[std::size_t(e.b)].pos; const double km = std::hypot(a.x - b.x, a.y - b.y) * kKmPerUnit;
        where = put_in("Semana {}. En el kilómetro {} de {}, entre {} y {}."_t, i.week, n0(std::max(1., km * i.at)), n0(km), zname(e.a), zname(e.b));
        const double harm = g_.log.harm[std::size_t(i.edge)]; const bool ours = g_.owns(e.a, g_.player) && g_.owns(e.b, g_.player);
        if (!i.repelled) {
            now = put_in("<div class=\"row\"><span>Cabían antes del ataque</span><b>{} vagones</b></div><div class=\"row\"><span>Cabían después</span><b class=\"bad\">{} vagones</b></div><div class=\"row\"><span>Caben ahora</span><b>{} vagones</b></div>"_t, n0(i.before), n0(i.after), n0(g_.edge_capacity(i.edge)));
            if (harm > .02 && ours && !g_.in_works(Job::kMend, i.edge)) acts = button(put_in("mend {}", i.edge), put_in("Reparar ({}, {})"_t, g_.log.rail[std::size_t(i.edge)] ? "1 acero"_t : "gratis"_t, weeks(g_.build_weeks(1))), "b main");
            now += harm <= .02 ? "<p class=\"good\">Ya está reparada.</p>"_t : g_.in_works(Job::kMend, i.edge) ? "<p class=\"busy\">Reparación en marcha.</p>"_t : "<p class=\"soft\">Sin obra, las cuadrillas de la línea recuperan un 20 % cada semana.</p>"_t;
        }
    } else {
        where = put_in("Semana {}, en {}."_t, i.week, zname(i.zone));
        if (const Site* s = g_.site(i.site); s && !i.repelled) {
            const double harm = s->broken ? 1 : s->harm;
            now = put_in("<div class=\"row\"><span>{}</span><b class=\"{}\">{}</b></div>", kBuildingInfo[s->kind].name, harm > 0 ? "bad" : "good", s->broken ? "fuera de servicio"_t : harm > 0 ? put_in("rinde al {} %"_t, n0(100 - harm * 100)) : "funciona al completo"_t);
            if (harm > 0 && g_.owns(s->zone, g_.player)) { if (g_.in_works(Job::kRepair, s->id)) now += "<p class=\"busy\">Reparación en marcha.</p>"_t; else acts = button(put_in("repair {}", s->id), put_in("Reparar ({}, {})"_t, g_.repair_steel(*s) ? put_in("{} acero"_t, g_.repair_steel(*s)) : "gratis"_t, weeks(g_.build_weeks(1))), "b main"); }
        }
    }
    string h = put_in("<h2>{}</h2><p class=\"soft\">{}</p><div class=\"two\"><div class=\"grow\"><div class=\"insetbox\"><canvas id=\"inset\"/></div></div><div class=\"grow\">", incident_title(i), where), rows;
    auto row = [&](char c, std::uint32_t color, const string& name, const string& v) { rows += put_in("<div class=\"row\"><span class=\"what\">{} {}</span><b>{}</b></div>", ic(c, color), name, v); };
    if (i.planes) row('5', 0x44515c, i.ours ? "Aviones enviados"_t : "Aviones atacantes"_t, to_string(i.planes));
    if (i.planes) row('O', 0x5a4a7a, "Aviones derribados"_t, to_string(i.downed));
    for (const Loss& l : i.loss) if (l.good == kNoGood || l.qty * kGoodInfo[l.good].scale >= .5) switch (l.what) {
        case Loss::kEngines: row('N', 0x24513f, "Locomotoras destruidas"_t, n0(l.qty)); break;
        case Loss::kTrucks: row('3', 0x24513f, "Camiones destruidos"_t, n0(l.qty)); break;
        case Loss::kTrack: row('r', 0x5b4b3c, g_.log.rail[std::size_t(std::max(0, i.edge))] ? "Vía levantada"_t : "Calzada destrozada"_t, put_in("{} m", n0(l.qty))); break;
        case Loss::kCargo: row(good_icon(l.good), kGoodInfo[l.good].color, "Carga perdida: "_t + lower(kGoodInfo[l.good].name), amount(l.good, l.qty)); break;
        case Loss::kStore: row(good_icon(l.good), kGoodInfo[l.good].color, "Quemado en el almacén: "_t + lower(kGoodInfo[l.good].name), amount(l.good, l.qty)); break;
        case Loss::kDead: row('4', 0x44515c, "Muertos"_t, n0(l.qty)); break;
        case Loss::kHurt: row('K', 0xb23a55, "Heridos"_t, n0(l.qty)); break;
        default: break;
    }
    if (i.repelled) h += "<p class=\"good\">La defensa antiaérea lo rechazó. No hubo daños.</p>"_t;
    if (i.kind == Kind::kBattle) h += put_in("<p>{} un {} % de ganar.</p>"_t, i.ours ? "Tenías"_t : "El enemigo tenía"_t, n0(i.chance * 100));
    if (!rows.empty()) h += "<h3>Qué pasó</h3>"_t + rows;
    if (!now.empty()) h += "<h3>Cómo queda</h3>"_t + now;
    h += "</div></div>" + (i.toll.empty() ? "" : "<h3>Bajas por división</h3>"_t + rml_toll(i.toll));
    open_dialog(h + "<div class=\"actions\">" + acts + button(put_in("spot {}", id), "Ver en el mapa"_t) + (report_ ? button("weekly", "Volver al parte"_t) : string()) + button("close", "Cerrar"_t) + "</div>", true); redraw("inset");
}
string App::rml_reports() const {
    string h = "<div class=\"title\"><h1>Partes</h1><p>Todo lo que ha pasado, dónde y lo que costó. Pulsa uno para ver el informe completo.</p></div>"_t; int week = -1;
    if (g_.incidents.empty()) h += "<p>Todavía no hay nada que contar.</p>"_t;
    for (auto i = g_.incidents.rbegin(); i != g_.incidents.rend(); ++i) {
        if (i->week != week) { h += (week < 0 ? "" : "</div>") + put_in("<h2>Semana {} <small>{}</small></h2><div class=\"table\">"_t, i->week, date(i->week)); week = i->week; }
        const bool good = i->repelled || i->kind == Kind::kStrike || (i->kind == Kind::kBattle && i->won == i->ours);
        h += put_in("<div class=\"tr\" a=\"incident {}\"><span class=\"c0\"><span class=\"dot {}\"/>{}</span><span class=\"c0 soft\">{}</span></div>", i->id, good ? "good" : "bad", esc(incident_title(*i)), esc(incident_brief(*i)));
    }
    return h + (week < 0 ? "" : "</div>");
}
string App::rml_help() const {
    string h = put_in("<div class=\"title\"><h1>Cómo se juega</h1><p>{}</p></div>"_t, g_.player == kRepublic ? "Conserva Madrid 26 semanas y pierde el menor terreno posible."_t : "Toma Madrid en 26 semanas o domina las zonas que lo rodean."_t); int i = 0;
    for (auto [t, p] : {std::pair{"Saca y fabrica"_t, "Hierro para acero. Acero y químicos para munición. Grano para víveres. Acero para armas."_t}, {"Muévelo"_t, "Todo viaja solo por la mejor ruta, pero cada vía tiene un tope. Si una se pone roja, amplíala o tiende otra. Por carretera caben 5 vagones."_t},
                        {"Repártelo"_t, "Una división solo recibe munición, víveres y reemplazos si tiene un depósito a dos zonas o menos."_t}, {"Forma divisiones"_t, "Diseñas, encargas y el centro de instrucción va juntando reclutas de los pueblos y armas de tus fábricas."_t}, {"Combate"_t, "En la capa Tropas eliges divisiones y pulsas una zona. Antes de atacar eliges el plan y ves la probabilidad con sus razones."_t}, {"Cuida la retaguardia"_t, "Las ciudades comen, trabajan y se alistan. Si pierdes su apoyo, producen menos, protestan y al final se acabó la guerra."_t}, {"Decide"_t, "Leyes, compras, ventas, órdenes a cada división y problemas que llegan solos. Todo tiene un precio."_t}})
        h += put_in("<div class=\"lesson\"><b>{}</b><div><h3>{}</h3><p>{}</p></div></div>", ++i, t, p);
    h += "<h2>Lo que más efecto tiene</h2><div class=\"table narrow\">"_t;
    for (auto [a, b] : {std::pair{"División sin munición"_t, "Rinde al 45 %"_t}, {"Locomotoras"_t, "Cada una mueve 25 vagones un tramo de vía por semana. Queman carbón"_t}, {"Bombardeos"_t, "Dejan un edificio fuera de servicio hasta que lo reparas"_t}, {"Sin víveres"_t, "Pierde 12 de moral por semana y no recibe reemplazos"_t}, {"Cada nivel de trinchera"_t, "+14 % para el defensor"_t}, {"Madrid"_t, "Doble de defensa y tres líneas que romper una a una"_t}, {"Zona perdida"_t, "Pierdes lo almacenado y sus edificios quedan dañados"_t}, {"Zona conquistada"_t, "Algo de munición y víveres, y puedes construir en ella"_t}}) h += put_in("<div class=\"tr\"><span class=\"c1\"><b>{}</b></span><span class=\"c0\">{}</span></div>", a, b);
    h += "</div><h2>Teclas</h2><div class=\"table narrow\">"_t;
    for (auto [a, b] : {std::pair{"1–7"_t, "Cambiar de pantalla"_t}, {"Tabulador"_t, "Cambiar entre Suministro y Tropas"_t}, {"Intro"_t, "Terminar la semana o cerrar un aviso"_t}, {"Esc"_t, "Cancelar o cerrar"_t}, {"+ −"_t, "Acercar y alejar el mapa"_t}, {"F11", "Pantalla completa"_t}}) h += put_in("<div class=\"tr\"><span class=\"c1\"><b>{}</b></span><span class=\"c0\">{}</span></div>", a, b);
    return h + "</div><p class=\"soft\">Las cifras, las divisiones y dónde hay fábricas o minas están simplificadas y no son datos históricos.</p>"_t + button("menu", "Volver al inicio"_t);
}

// --- dialogs -------------------------------------------------------------------------
string App::rml_battle(const Battle& b, bool ours) const {
    const string n(zname(b.zone)); string t;
    if (b.line) t = put_in("{} una línea de Madrid. {} {}"_t, ours ? "Has roto"_t : "El enemigo rompe"_t, b.line == 1 ? "Queda"_t : "Quedan"_t, b.line);
    else t = ours ? (b.won ? "Has tomado "_t + n : "El ataque a "_t + n + " ha fallado"_t) : (b.won ? "El enemigo toma "_t + n : n + " resiste un ataque"_t);
    string h = put_in("<div class=\"battle {}\"><h3>{}</h3><p>Tus bajas: {}. Bajas enemigas: {}. {} un {} % de ganar.</p>"_t, b.won == ours ? "good" : "bad", t, number(double(ours ? b.attacker_losses : b.defender_losses)), number(double(ours ? b.defender_losses : b.attacker_losses)), ours ? "Tenías"_t : "El enemigo tenía"_t, n0(b.chance * 100));
    if (!b.destroyed.empty()) { h += "<p>Deshechas: "_t; for (std::size_t i = 0; i < b.destroyed.size(); ++i) h += (i ? ", " : "") + esc(tr(b.destroyed[i])); h += ".</p>"; }
    return h + "</div>";
}
void App::show_attack() {
    const auto C = can_attack(target_); std::vector<int> A; for (int i : C) if (attackers_.count(g_.units[i].id)) A.push_back(i);
    string h = put_in("<h2>Ataque a {}</h2><div class=\"two\"><div class=\"grow\"><h3>Quién va</h3>"_t, zname(target_));
    for (int i : C) { const Unit& u = g_.units[i]; const bool on = attackers_.count(u.id), off = !on && A.size() >= 5; h += put_in("<div class=\"pick\"><button class=\"check {} {}\" {}><i class=\"ic\">{}</i></button><div class=\"grow\"><b>{}</b><small>desde {}, munición para {}, moral {}</small></div><span class=\"dot {}\"/></div>"_t, on ? "on" : "", off ? "off" : "", off ? "" : put_in("a=\"pick {}\"", u.id), on ? "v" : " ", esc(tr(u.name)), zname(u.zone), days(quiet_days(u, g_.front(u.zone))), morale_word(u.morale), css(health(u))); }
    h += put_in("<div class=\"pick\"><button class=\"check {}\" a=\"keep\"><i class=\"ic\">{}</i></button><span class=\"grow\">Si ganas, no dejar vacía ninguna zona del frente</span></div></div><div class=\"grow\">"_t, keep_front_ ? "on" : "", keep_front_ ? "v" : " ");
    h += "<h3>Cómo</h3><div class=\"opts\">"_t;
    for (auto [p, t, tip] : {std::tuple{kPlainAttack, "Normal"_t, "Sin ventajas ni costes"_t}, {kBarrage, "Con artillería"_t, "Tus cañones rinden un 60 % más. Gastas casi el doble de munición"_t}, {kNightAttack, "De noche"_t, "Dos trincheras menos y sin castigo por el río. Atacas un 12 % peor"_t}}) h += button(put_in("plan {}", int(p)), put_in("<b>{}</b><small>{}</small>", t, tip), plan_ == p ? "opt on" : "opt");
    h += "</div>";
    if (A.empty()) h += "<p>Marca al menos una división.</p>"_t;
    else { std::vector<Factor> F; const Odds o = g_.odds(A, target_, &F, plan_); const int p = int(std::floor(o.chance * 100 + .5)); h += put_in("<div class=\"huge {}\"><b>{} %</b><span>de ganar</span></div><h3>Por qué</h3>{}"_t, p >= 65 ? "good" : p >= 45 ? "warn" : "bad", p, factors(F)); }
    open_dialog(h + "</div></div><div class=\"actions\">" + button("fight", "Atacar"_t, "b main", A.empty()) + button("close", "Dejarlo"_t) + "</div>", true);
}
void App::show_report() {
    report_ = true;
    std::array<double, kGoods> moved{}; for (const Shipment& s : g_.last.sent) moved[s.good] += s.qty;
    string h = "<h2>Parte de la semana</h2><h3>Transportado</h3>"_t + goods(moved, true), miss;
    for (int g = 0; g < kGoods; ++g) if (g_.last.missing[g].qty > 2) miss += (miss.empty() ? "" : ", ") + lower(kGoodInfo[g].name) + " " + amount(Good(g), g_.last.missing[g].qty);
    if (!miss.empty()) h += put_in("<p class=\"alert\">No llegó todo: {}.</p>"_t, miss);
    if (g_.battles.empty()) h += "<h3>Frente</h3><p>El enemigo no ha atacado.</p>"_t;
    std::vector<int> fights; string raids;                 // reports of this week, to open them from here
    for (const Incident& i : g_.incidents) if (i.week == g_.week - 1) {
        if (i.kind == Kind::kBattle) { if (!i.ours) fights.push_back(i.id); continue; }
        if (i.kind != Kind::kStrike) raids += put_in("<div class=\"battle {}\"><h3>{}</h3><p>{}</p>{}{}</div>", i.repelled ? "good" : "bad", esc(incident_title(i)), esc(incident_brief(i)), link(put_in("incident {}", i.id), "Ver el informe"_t), link(put_in("spot {}", i.id), "Ver en el mapa"_t));
    }
    for (std::size_t j = 0; j < g_.battles.size(); ++j) { h += rml_battle(g_.battles[j], false); if (fights.size() == g_.battles.size()) h += link(put_in("incident {}", fights[j]), "Bajas por división"_t); }
    if (!raids.empty()) h += "<h3>Ataques y averías</h3>"_t + raids;
    if (!g_.news.empty()) { h += "<h3>Novedades</h3>"_t; for (const string& n : g_.news) h += put_in("<div class=\"news\">{}</div>", esc(n)); }
    open_dialog(h + "<div class=\"actions\">" + button("close", "Seguir"_t, "b main") + "</div>", true);
}
void App::show_end() {
    long rails = 0; for (int n : g_.log.rail) rails += n;
    open_dialog(put_in("<h1>{}</h1><p>{}</p><p>Semana {}. {} puntos tuyos y {} del enemigo. Tienes {} y {}.</p><div class=\"actions\">{}{}</div>"_t, g_.over->winner == g_.player ? "Has ganado"_t : "Has perdido"_t, g_.over->text, g_.week, g_.points(g_.player), g_.points(other(g_.player)), plural(long(g_.log.sites.size()), "edificio"_t, "edificios"_t), plural(rails, "tramo de vía"_t, "tramos de vía"_t), button("menu", "Jugar otra vez"_t, "b main"), button("close", "Ver el mapa"_t)));
}
void App::show_unit(int id) {
    const int i = g_.unit_index(id); if (i < 0 || g_.units[i].side != g_.player) return;
    const Unit& u = g_.units[i]; const MixStats d = stats(u.mix); string mix; for (auto [b, c] : u.mix) mix += (mix.empty() ? "" : ", ") + put_in("{} {}", c, lower(kBattalionInfo[b].name));
    string h = put_in("<h2>{}</h2><p class=\"soft\">En {}. {}. Ataque {}, defensa {}.</p>{}<h3>De dónde viene</h3>"_t, esc(tr(u.name)), zname(u.zone), mix, n0(d.attack), n0(d.defence), figures(u, g_.front(u.zone)));
    h = h.substr(0, h.size() - string_view("<h3>De dónde viene</h3>"_t).size()) + "<h3>Si la atacan</h3><div class=\"opts\">"_t;
    for (auto [s, t, tip] : {std::tuple{kNormalStance, "Defensa normal"_t, "Se retira si pierde"_t}, {kHoldFast, "Resistir a toda costa"_t, "+15 % de defensa, pero un 30 % más de bajas"_t}, {kElastic, "Ceder terreno"_t, "−15 % de defensa, un 40 % menos de bajas y pierde menos moral al retirarse"_t}}) h += button(put_in("orders {} {} {}", u.id, int(s), int(u.care)), put_in("<b>{}</b><small>{}</small>", t, tip), u.stance == s ? "opt on" : "opt");
    h += "</div><h3>Suministro</h3><div class=\"opts\">"_t;
    for (auto [c, t, tip] : {std::tuple{kFirst, "Preferente"_t, "Coge sitio en el depósito y se sirve antes que las demás"_t}, {kNormalCare, "Normal"_t, "Primero las del frente"_t}, {kSaving, "Ahorrar"_t, "Gasta un 40 % menos y rinde un 10 % menos. Se sirve la última"_t}}) h += button(put_in("orders {} {} {}", u.id, int(u.stance), int(c)), put_in("<b>{}</b><small>{}</small>", t, tip), u.care == c ? "opt on" : "opt");
    h += "</div><h3>De dónde viene</h3>"_t;
    if (!u.from) h += "<p>Ya existía al empezar o llegó de fuera del mapa.</p>"_t;
    else {
        h += "<div class=\"origins\">";
        for (Good g : {kRecruits, kRifles, kMg, kGuns, kTanks}) {
            Lots l = (*u.from)[g]; const double t = total(l); if (t <= 0) continue;
            std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.qty > b.qty; });
            h += put_in("<div class=\"origin\"><h4>{} {} {}</h4>", ic(g), amount(g, t), lower(kGoodInfo[g].name));
            for (const Lot& x : l) h += put_in("<div class=\"flow\"><span>{}</span><em>{}</em></div>", g_.origin_name(x.from), amount(g, x.qty));
            h += "</div>";
        }
        h += "</div>";
    }
    h += "<h3>Historia</h3>"_t; for (const Event& e : u.history) h += put_in("<div class=\"past\"><b>Semana {}</b> {}</div>"_t, e.week, esc(e.text));
    open_dialog(h + "<div class=\"actions\">" + button(put_in("gotroops {}", u.zone), "Ver en el mapa"_t, "b main") + button("close", "Cerrar"_t) + "</div>", true);
}
}  // namespace syl
