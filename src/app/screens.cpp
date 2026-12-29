// The screens as RML text. No state changes here: every button carries an
// action ("verb argument") that App::act carries out.
#include "app.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>

namespace syl {
using std::format; using std::string; using std::string_view; using std::to_string;

string esc(string_view s) { string o; for (char c : s) { if (c == '&') o += "&amp;"; else if (c == '<') o += "&lt;"; else if (c == '>') o += "&gt;"; else if (c == '"') o += "&quot;"; else o += c; } return o; }
string lower(string_view s) {
    string o(s);
    for (std::size_t i = 0; i < o.size(); ++i) { if (o[i] >= 'A' && o[i] <= 'Z') o[i] = char(o[i] + 32); else if (std::uint8_t(o[i]) == 0xC3 && i + 1 < o.size() && std::uint8_t(o[i + 1]) >= 0x80 && std::uint8_t(o[i + 1]) <= 0x9E) { o[i + 1] = char(o[i + 1] + 0x20); ++i; } else if (std::uint8_t(o[i]) >= 0x80) ++i; }
    return o;
}
string plural(long n, string_view one, string_view many) { return to_string(n) + " " + string(n == 1 ? one : many); }
string hex(std::uint32_t c) { return format("#{:06x}", c); }
string date(int week) {
    static constexpr const char* kMonth[] = {"noviembre", "diciembre", "enero", "febrero", "marzo", "abril", "mayo"}; static constexpr int kDays[] = {30, 31, 31, 28, 31, 30, 31};
    int d = 1 + (week - 1) * 7, m = 0; while (d > kDays[m]) d -= kDays[m++];
    return format("{} de {} de {}", d, kMonth[m], m < 2 ? 1936 : 1937);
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
std::uint32_t health_color(Health h) { return h == Health::kGood ? 0x2f8f55 : h == Health::kWarn ? 0xdf9a17 : 0xcf3327; }

namespace {
string_view zname(int z) { return map().zones[z].name; }
string ename(int e) { return format("{}–{}", zname(map().edges[e].a), zname(map().edges[e].b)); }
string ic(char c, std::uint32_t color, string_view cls = "") { return format("<i class=\"ic {}\" style=\"color: {};\">{}</i>", cls, hex(color), c); }
string ic(Good g) { return ic(good_icon(g), kGoodInfo[g].color); }
string n0(double v) { return to_string(long(std::floor(v + .5))); }
string dec(double v) { const long t = long(std::floor(v * 10 + .5)); return t % 10 ? format("{},{}", t / 10, t % 10) : to_string(t / 10); }
string weeks(long n) { return plural(n, "semana", "semanas"); }
string bar(double pct, std::uint32_t c) { return format("<div class=\"bar\"><div style=\"width: {:.1f}%; background-color: {};\"></div></div>", std::clamp(pct, 0., 100.), hex(c)); }
string button(string_view action, string_view text, string_view cls = "b", bool off = false) { return off ? format("<button class=\"{} off\">{}</button>", cls, text) : format("<button class=\"{}\" a=\"{}\">{}</button>", cls, action, text); }
string link(string_view action, string_view text) { return button(action, text, "x"); }
string gauge(string_view name, double v) { return format("<div class=\"gauge\" tip=\"{}: {} de 100\"><span>{}</span>{}</div>", name, n0(v), name, bar(v, health_color(health(v)))); }
string gauges(const Unit& u) { return "<div class=\"gauges\">" + gauge("Hombres", u.men) + gauge("Munición", u.ammo) + gauge("Víveres", u.food) + gauge("Moral", u.morale) + "</div>"; }
string goods(const std::array<double, kGoods>& q, bool wide = false) {
    string h;
    for (int g = 0; g < kGoods; ++g) if (q[g] > .5) h += format("<div class=\"good\">{}<b>{}</b><span>{}</span></div>", ic(Good(g)), amount(Good(g), q[g]), kGoodInfo[g].name);
    return h.empty() ? "<p class=\"soft\">Nada.</p>" : format("<div class=\"goods{}\">{}</div>", wide ? " wide" : "", h);
}
string short_name(int k) {
    static constexpr const char* n[] = {"Mina", "Química", "Granja", "Acero", "Víveres", "Munición", "Armas", "Reclutas", "Cuartel", "Depósito", "Hospital", "Llegadas", "Carbón", "Trenes", "Antiaérea"};
    return n[k];
}
string factors(const std::vector<Factor>& F) { string h; for (const Factor& f : F) h += format("<div class=\"factor {}\"><b>{}</b><span>{}</span></div>", f.good ? "good" : "bad", f.good ? "+" : "−", esc(f.text)); return h; }
bool seen(const Game& g, int z) { return g.owns(z, g.player) || g.home.spies_until > g.week || std::any_of(map().next[z].begin(), map().next[z].end(), [&](auto& n) { return g.owns(n.zone, g.player); }); }
Building maker(Good g) { static constexpr Building b[] = {kMine, kChemPlant, kFarm, kFoundry, kAmmoPlant, kBakery, kOffice, kArmsPlant, kArmsPlant, kArmsPlant, kArmsPlant, kCoalYard}; return b[g]; }
string cost(double v) { return n0(v) + (v == 1 ? " fondo" : " fondos"); }
string signed_n(double v) { return (v < 0 ? "−" : "+") + n0(std::abs(v)); }
string lots(std::initializer_list<std::pair<string, string>> l) { string h; for (auto& [a, t] : l) h += button(a, t); return h; }
}  // namespace

// --- what is holding you back ----------------------------------------------------
struct Notice { int level; string title, text; std::vector<std::pair<string, string>> links; };
static std::vector<Notice> notices(const Game& g, const Forecast& f, const Balance& b) {
    std::vector<Notice> L; const Logistics& l = g.log;
    auto list = [](std::vector<int> z) { std::vector<int> u; for (int x : z) if (std::find(u.begin(), u.end(), x) == u.end()) u.push_back(x); string s; for (std::size_t i = 0; i < u.size() && i < 3; ++i) s += (i ? ", " : "") + string(zname(u[i])); return s + (u.size() > 3 ? "…" : ""); };
    auto look = [](int z, bool troops = false) { return std::pair{format("{} {}", troops ? "gotroops" : "go", z), "Ver " + string(zname(z))}; };
    std::vector<int> far, full;
    for (const Unit& u : g.units) if (u.side == g.player) { auto it = f.t.depot_of.find(u.id); if (it != f.t.depot_of.end() && it->second <= 0) (it->second == kDepotFull ? full : far).push_back(u.zone); }
    if (!far.empty()) L.push_back({2, plural(long(far.size()), "división", "divisiones") + " sin depósito cerca", format("{}. No les llega nada. Un depósito alcanza {} zonas.", list(far), g.depot_range()), {look(far[0]), {format("tool {}", int(kDepot)), "Construir depósito"}}});
    if (!full.empty()) L.push_back({2, plural(long(full.size()), "división se queda", "divisiones se quedan") + " fuera del reparto", list(full) + ". Sus depósitos ya atienden al máximo. Amplía uno o pon otro.", {look(full[0])}});
    std::vector<int> stuck; for (std::size_t e = 0; e < f.t.stuck.size(); ++e) if (f.t.stuck[e] > 0) stuck.push_back(int(e));
    std::stable_sort(stuck.begin(), stuck.end(), [&](int x, int y) { return f.t.stuck[x] > f.t.stuck[y]; });
    bool rail = false;
    for (Good k : {kFood, kAmmo, kSteel, kCoal, kIron, kChem, kGrain}) {
        const Shortage& s = f.t.missing[k]; const Site* waiting = nullptr;
        for (std::size_t i = 0; i < l.sites.size() && !waiting; ++i) if (g.works_here(l.sites[i]) && f.out[i].missing == k) waiting = &l.sites[i];
        const bool blocked = s.blocked > s.qty * .5; const int level = k == kFood || k == kAmmo ? 2 : 1;
        if (s.qty < 3 || (!blocked && !waiting && b[k].in >= b[k].out - 1)) continue;
        if (blocked) { if (!rail && !stuck.empty()) { rail = true; L.push_back({level, "Vía llena: " + ename(stuck[0]), format("Hay {}, pero {} vagones no caben por ahí.", lower(kGoodInfo[k].name), n0(s.blocked)), {{format("edge {}", stuck[0]), "Ver la vía"}}}); } }
        else L.push_back({level, "Falta " + lower(kGoodInfo[k].name), format("Haces {} por semana y se gastan {}.{}", n0(b[k].in), n0(b[k].out), waiting ? format(" Frena a: {} de {}.", lower(kBuildingInfo[waiting->kind].name), zname(waiting->zone)) : ""), {{"view chain", "Ver la cadena"}}});
    }
    std::vector<int> open; for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && g.front(z) && !g.stacked(z)) open.push_back(z);
    if (!open.empty()) L.push_back({1, plural(long(open.size()), "zona del frente vacía", "zonas del frente vacías"), list(open) + ". El enemigo puede entrar sin combatir.", {look(open[0], true)}});
    struct Risk { int z; double ratio, weight; int sites; }; std::vector<Risk> risk;
    for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && g.stacked(z)) { const double r = g.danger(z, g.player); const int n = int(std::count_if(l.sites.begin(), l.sites.end(), [&](const Site& s) { return s.zone == z; })); if (r > 1.2) risk.push_back({z, r, r * (map().zones[z].value + n), n}); }
    std::stable_sort(risk.begin(), risk.end(), [](auto& x, auto& y) { return x.weight > y.weight; });
    for (std::size_t i = 0; i < risk.size() && i < 2; ++i) L.push_back({risk[i].ratio > 1.7 ? 2 : 1, string(zname(risk[i].z)) + " puede caer", "Enfrente hay fuerzas superiores. " + (risk[i].sites ? "Perderías " + plural(risk[i].sites, "edificio", "edificios") + ". " : "") + "Envía refuerzos.", {look(risk[i].z, true)}});
    if (g.player == kRepublic && g.madrid_lines < 3) L.push_back({2, g.madrid_lines == 1 ? "A Madrid le queda 1 línea de defensa" : format("A Madrid le quedan {} líneas de defensa", g.madrid_lines), "Refuérzalo: se rehace una cada dos semanas sin perder otra.", {look(kMadrid, true)}});
    const Home& H = g.home;
    if (H.dilemma >= 0) L.push_back({2, string(kDilemmas[std::size_t(H.dilemma)].title), "Hay que decidir. Si no contestas esta semana, se hará lo último de la lista.", {{"dilemma", "Decidir"}}});
    if (f.t.no_engine > 4) L.push_back({1, "Faltan locomotoras", format("{} vagones cargados se quedan sin máquina. {}", n0(f.t.no_engine), l.cold ? "La semana pasada faltó carbón y la mitad no pudo salir." : "Compra una fuera o levanta un taller ferroviario."), {{"view home", "Comprar"}, {format("tool {}", int(kRailShop)), "Construir taller"}}});
    else if (l.cold) L.push_back({1, "Trenes sin carbón", "La mitad de las locomotoras no puede salir. Haz una carbonera o compra carbón.", {{format("tool {}", int(kCoalYard)), "Construir carbonera"}, {"view home", "Comprar"}}});
    if (H.fed < .95) L.push_back({H.fed < .8 ? 2 : 1, "Hambre en las ciudades", format("Han comido al {} %. El apoyo cae y con él la producción.", n0(H.fed * 100)), {{"view home", "Ver raciones"}, {"view chain", "Prioridad de los trenes"}}});
    if (H.support < 35) L.push_back({2, "La retaguardia no aguanta más", H.support < 30 ? "Hay disturbios que paran fábricas. Si el apoyo se agota, pierdes la guerra." : "Por debajo de 30 empezarán los disturbios.", {{"view home", "Ver por qué"}}});
    if (g.labour() < .97) L.push_back({1, "Faltan trabajadores", format("Tus fábricas piden {} y hay {}: todo rinde al {} %.", number(g.jobs() * 100), number(g.workers() * 100), n0(g.labour() * 100)), {{"view home", "Ver mano de obra"}}});
    if (const int idle = g.crews() - int(l.works.size()); idle > 0) L.push_back({0, plural(idle, "cuadrilla parada", "cuadrillas paradas"), "Elige algo que construir en la barra de abajo del mapa.", {{"view map", "Ir al mapa"}}});
    if (l.raising.empty() && std::any_of(l.sites.begin(), l.sites.end(), [&](const Site& s) { return s.kind == kTraining && g.works_here(s); })) L.push_back({0, "No estás formando ninguna división", "Diseña una y encárgala.", {{"view divisions", "Ir a Divisiones"}}});
    bool any = false; for (int t = 0; t < kPlayerTechs; ++t) any |= g.open(Tech(t));
    if (g.sides[g.player].researching.empty() && any) L.push_back({0, "No investigas nada", "Cada semana sin elegir se pierde.", {{"view research", "Ir a Investigación"}}});
    std::vector<int> broken; for (const Site& s : l.sites) if (s.broken && g.owns(s.zone, g.player) && !g.in_works(Job::kRepair, s.id)) broken.push_back(s.zone);
    if (!broken.empty()) L.push_back({1, plural(long(broken.size()), "edificio dañado", "edificios dañados"), list(broken) + ". Repáralo desde su zona.", {look(broken[0])}});
    std::stable_sort(L.begin(), L.end(), [](auto& x, auto& y) { return x.level > y.level; });
    return L;
}

string App::rml_left() const {
    string h;
    static constexpr const char* step[] = {"Mira la cadena de producción", "Construye algo", "Encarga una división", "Elige una investigación", "Termina la semana"};
    int n = 0; for (int i = 0; i < 5; ++i) n += (g_.tutorial >> i) & 1;
    if (n < 5 && !(g_.tutorial >> 8 & 1)) {
        h += format("<div class=\"steps\"><h3>Primeros pasos <small>{} de 5</small></h3>", n);
        for (int i = 0; i < 5; ++i) { const bool ok = g_.tutorial >> i & 1; h += format("<div class=\"step{}\"><i class=\"ic\">{}</i><span>{}</span></div>", ok ? " ok" : "", ok ? "v" : " ", step[i]); }
        h += link("hidesteps", "Ocultar") + "</div>";
    }
    h += "<h2>Qué te frena</h2>";
    const auto L = notices(g_, f_, b_);
    if (L.empty()) h += "<p>Nada grave. Buen momento para crecer o atacar.</p>";
    for (const Notice& x : L) { h += format("<div class=\"notice n{}\"><div class=\"dot\"/><div class=\"body\"><h4>{}</h4><p>{}</p>", x.level, esc(x.title), esc(x.text)); for (auto& [a, t] : x.links) h += link(a, t); h += "</div></div>"; }
    return h;
}

// --- frame -------------------------------------------------------------------
string App::rml_header() const {
    auto chip = [&](Good g) {
        const Flow& b = b_[g]; const bool flow = is_bulk(g); const double d = flow ? b.in - b.out : b.in; const bool low = flow && d < 0 && b.have < -d * 3;
        return format("<div class=\"chip{}\" tip=\"{}: lo que tienes y lo que cambia cada semana\">{}<div><b>{}</b><small>{}{}</small></div></div>", low ? " low" : "", kGoodInfo[g].name, ic(good_icon(g), 0xffffff), amount(g, b.have), d > -.5 / kGoodInfo[g].scale ? "+" : "−", amount(g, std::abs(d)));
    };
    auto group = [&](string_view name, std::initializer_list<Good> l) { string h = format("<div class=\"group\"><div class=\"gname\">{}</div><div class=\"chips\">", name); for (Good g : l) if (g != kTanks || g_.mine(kTankTech) || b_[kTanks].have > .5) h += chip(g); return h + "</div></div>"; };
    return format("<div class=\"brand\"><b>Sierra y Llano</b><span>Semana {} de {}, {}</span></div><div class=\"stock\">{}{}{}</div>{}", g_.week, kWeeks, date(g_.week),
                  group("Materias", {kIron, kChem, kGrain, kCoal, kSteel}), group("Frente", {kAmmo, kFood}), group("Ejército", {kRecruits, kRifles, kMg, kGuns, kTanks}), button("endweek", "Terminar semana", "end"));
}
string App::rml_nav() const {
    string h; int i = 0;
    for (auto [v, k, n] : {std::tuple{View::kMap, "map", "Mapa"}, {View::kChain, "chain", "Cadena"}, {View::kDivisions, "divisions", "Divisiones"}, {View::kHome, "home", "Retaguardia"}, {View::kResearch, "research", "Investigación"}, {View::kHelp, "help", "Cómo se juega"}})
        h += format("<button class=\"{}\" a=\"view {}\" tip=\"Tecla {}\">{}</button>", view_ == v ? "on" : "", k, ++i, n);
    const Home& H = g_.home;
    auto stat = [&](char c, string_view tip, string v, bool bad) { return format("<button class=\"stat{}\" a=\"view home\" tip=\"{}\">{}<span>{}</span></button>", bad ? " low" : "", tip, ic(c, bad ? 0xffab9c : 0xcdd6de), v); };
    h += "<div class=\"grow\"/>" + stat('s', "Apoyo de la población, de 0 a 100. Cambia lo que producen las fábricas, los reclutas y la moral", n0(H.support), H.support < 40) + stat('t', "Fondos y lo que ganas cada semana", format("{} ({})", n0(H.funds), signed_n(g_.income())), H.funds < 3)
        + stat('y', "Trabajadores que piden tus edificios y los que hay", format("{} de {}", number(g_.jobs() * 100), number(g_.workers() * 100)), g_.labour() < .97) + stat('N', "Locomotoras", n0(std::floor(g_.log.engines)), f_.t.no_engine > 4 || g_.log.cold);
    return h + format("<div class=\"score\"><b style=\"background-color: {};\">{}</b> puntos tuyos, {} del enemigo</div>", hex(kSideColor[g_.player]), g_.points(g_.player), g_.points(other(g_.player)));
}
string App::rml_start() const {
    string h = "<h1>Sierra<br/>y Llano</h1><p>Madrid, noviembre de 1936. Levanta fábricas, tiende vías y forma divisiones de las que conoces cada fusil.</p>";
    if (saved_) h += format("<button class=\"big\" a=\"continue\">Seguir la partida<small>{}, semana {}</small></button>", side_info(saved_->player).name, saved_->week);
    h += format("<h2>{}</h2><div class=\"sides\">", saved_ ? "O empieza otra" : "Elige bando");
    for (Side s : {kRepublic, kNational}) h += format("<button a=\"side {}\" class=\"{}\" style=\"{}\"><b>{}</b><span>{}</span></button>", int(s), start_side_ == s ? "on" : "", start_side_ == s ? "background-color: " + hex(kSideColor[s]) + ";" : "", side_info(s).name, s ? "Ataca Madrid. Industria segura, pero líneas más largas." : "Defiende Madrid. Industria junta y cerca del frente.");
    h += "</div><div class=\"levels\">";
    for (int d = 0; d < 3; ++d) h += format("<button a=\"level {}\" class=\"{}\">{}</button>", d, start_dif_ == d ? "on" : "", std::array{"Fácil", "Normal", "Difícil"}[d]);
    return h + format("</div><button class=\"big{}\" a=\"new\">{}</button><div class=\"foot\">{}{}</div>", saved_ ? " second" : "", confirm_new_ ? "Se borrará la partida guardada. Pulsa otra vez" : "Empezar", link("fullscreen", "Pantalla completa (F11)"), link("exit", "Salir"));
}

// --- map: right panel and building bar ------------------------------------------
string App::rml_site(const Site& s) const {
    const BuildingInfo& i = kBuildingInfo[s.kind]; Output o;
    for (std::size_t j = 0; j < g_.log.sites.size() && j < f_.out.size(); ++j) if (g_.log.sites[j].id == s.id) o = f_.out[j];
    string t;
    if (s.broken) t = "<span class=\"bad\">Dañado: no funciona</span>";
    else if (s.kind == kDepot) t = format("Atiende a {} de {} divisiones", std::count_if(f_.t.depot_of.begin(), f_.t.depot_of.end(), [&](auto& x) { return x.second == s.id; }), 5 * s.level);
    else if (s.kind == kTraining) t = plural(s.level, "división", "divisiones") + " a la vez";
    else if (s.paused) t = "Parado por orden tuya: sus trabajadores están libres";
    else if (s.kind == kArrivals) t = "Trae 4 de hierro, 2 de químicos, 5 de carbón y 1 de acero por semana, más lo que compres";
    else if (s.kind == kRailShop) t = format("Una locomotora cada {} semanas", dec(1 / std::max(.05, g_.capacity(s))));
    else if (s.kind == kFlak) t = "Protege esta zona y las vecinas: rechaza tres de cada cuatro bombardeos";
    else if (o.good != kNoGood) t = format("Hará <b>{}</b> de {} {}", amount(o.good, o.qty), amount(o.good, o.max), is_bulk(o.good) ? "de " + lower(kGoodInfo[o.good].name) : string(kGoodInfo[o.good].unit));
    if (o.missing != kNoGood) t += format(" <span class=\"bad\">Le falta {}</span>", lower(kGoodInfo[o.missing].name));
    if (o.full) t += " <span class=\"bad\">Parado: almacén lleno, nadie se lo lleva</span>";
    string h = format("<div class=\"site\"><div class=\"tile\" style=\"background-color: {};\">{}</div><div class=\"body\"><h4>{}{}</h4><p>{}</p>", hex(s.broken ? 0x8b8b85 : site_color(s.kind, s.product)), ic(site_icon(s.kind), 0xffffff), i.name, i.fixed ? "" : format(" <small>nivel {}</small>", s.level), t);
    if (s.kind == kArmsPlant) {
        h += format("<div class=\"choose\"><button a=\"product {} -1\" class=\"wide {}\" tip=\"Fabrica lo que más retrasa a las divisiones que has encargado\">Automático: lo que más falte</button>", s.id, s.automatic ? "on" : "");
        for (Good g : {kRifles, kMg, kGuns, kTanks}) if (g != kTanks || g_.mine(kTankTech)) h += format("<button a=\"product {} {}\" class=\"{}\">{}<span>{}</span></button>", s.id, int(g), !s.automatic && s.product == g ? "on" : "", ic(good_icon(g), !s.automatic && s.product == g ? 0xffffff : kGoodInfo[g].color), kGoodInfo[g].name);
        h += "</div>";
    }
    const Work* w = nullptr; for (const Work& x : g_.log.works) if ((x.job == Job::kUpgrade || x.job == Job::kRepair) && x.target == s.id) w = &x;
    if (w) h += format("<p class=\"busy\">En obras: {}</p>", w->started ? weeks(w->left) : "esperando acero");
    else if (s.broken) h += button(format("repair {}", s.id), format("Reparar<small>{}, {}</small>", s.kind == kArrivals ? "gratis" : "1 acero", weeks(g_.build_weeks(1))), "b tall");
    else if (!i.fixed && s.level < 3) h += button(format("upgrade {}", s.id), format("Ampliar<small>{} acero, {}</small>", i.steel + s.level, weeks(g_.build_weeks(1 + s.level))), "b tall");
    if (const double n = kBuildingInfo[s.kind].jobs * s.level * 100.; (n > 0 || s.kind == kOffice) && !s.broken) h += link(format("pause {}", s.id), s.paused ? "Volver a abrir" : n > 0 ? format("Parar ({} trabajadores)", number(n)) : "Parar");
    return h + "</div></div>";
}
string App::rml_unit(const Unit& u) const {
    const bool on = marked_.count(u.id);
    return format("<div class=\"unit\"><button class=\"check {} {}\" {}><i class=\"ic\">{}</i></button><div class=\"body\"><button class=\"name\" a=\"unit {}\">{}</button>{}{}</div></div>", on ? "on" : "", u.ready ? "" : "off", u.ready ? format("a=\"mark {}\"", u.id) : "", on ? "v" : " ", u.id, esc(u.name), (u.ready ? string() : string(" <small>ya ha actuado</small>")) + (u.stance == kHoldFast ? " <small>resiste</small>" : u.stance == kElastic ? " <small>cede</small>" : "") + (u.care == kFirst ? " <small>preferente</small>" : u.care == kSaving ? " <small>ahorra</small>" : ""), gauges(u));
}
string App::rml_edge() const {
    const EdgeInfo& e = map().edges[edge_]; const int n = g_.log.rail[edge_]; const double used = f_.t.used[edge_], cap = f_.capacity[edge_];
    std::array<double, kGoods> load{};
    for (const Shipment& s : f_.t.sent) for (std::size_t i = 1; i < s.path.size(); ++i) if (map().edge(s.path[i - 1], s.path[i]) == edge_) load[s.good] += s.qty;
    const Work* w = nullptr; for (const Work& x : g_.log.works) if (x.job == Job::kRail && x.target == edge_) w = &x;
    const bool stuck = f_.t.stuck[edge_] > 0, ours = g_.owns(e.a, g_.player) && g_.owns(e.b, g_.player);
    string h = format("<h2>{}</h2><p class=\"soft\">{}</p><div class=\"huge {}\"><b>{}</b><span>de {} vagones esta semana</span></div>{}<h3>Qué lleva</h3>{}", ename(edge_), n ? format("Vía de nivel {}.", n) : "Solo hay carretera.", stuck ? "bad" : used / cap > .75 ? "warn" : "good", n0(used), n0(cap),
                      stuck ? format("<p class=\"alert\">Se quedan {} vagones sin pasar.</p>", n0(f_.t.stuck[edge_])) : "", goods(load));
    if (w) h += format("<p class=\"busy\">En obras: {}</p>", w->started ? weeks(w->left) : "esperando acero");
    else if (n < 3 && ours) h += button(format("rail {}", edge_), format("{}<small>{} acero, {}</small>", n ? "Ampliar vía" : "Tender vía", 4 + n, weeks(g_.build_weeks(2 + e.river))), "b tall");
    else if (n >= 3) h += "<p class=\"soft\">Ya está al máximo.</p>";
    if (e.river) h += "<p class=\"soft\">Cruza un río: tarda una semana más.</p>";
    return h + "<p>" + link(format("go {}", e.a), "Ver " + string(zname(e.a))) + link(format("go {}", e.b), "Ver " + string(zname(e.b))) + "</p>";
}
string App::rml_zone() const {
    const ZoneInfo& z = map().zones[zone_]; const TerrainInfo& t = kTerrainInfo[z.terrain]; const auto here = g_.units_in(zone_); const bool own = g_.owns(zone_, g_.player);
    string h = format("<h2>{}</h2><p class=\"soft\">{}. {}{}. Trincheras {}. {}.</p>", z.name, side_info(g_.zones[zone_].owner).name, t.name, t.defence > 1 ? format(", +{} % al defender", n0(t.defence * 100 - 100)) : "", int(g_.zones[zone_].trench), plural(z.value, "punto", "puntos"));
    if (zone_ == kMadrid) h += format("<p class=\"note\"><b>Líneas de defensa: {} de 3.</b> Madrid solo cae cuando se rompen las tres. Se rehace una cada dos semanas sin perder otra.</p>", g_.madrid_lines);
    if (!own) {
        if (!seen(g_, zone_)) return h + "<p>Está lejos del frente: no sabes qué hay.</p>";
        if (here.empty()) h += "<p>No se ve a nadie defendiendo.</p>"; else h += "<h3>Defensores vistos</h3>";
        for (int i : here) { const Unit& u = g_.units[i]; h += format("<div class=\"row\"><b>{}</b><span>{}, moral {}</span></div>", esc(u.name), u.men > 75 ? "completa" : u.men > 45 ? "con bajas" : "muy castigada", u.morale > 65 ? "alta" : u.morale > 40 ? "media" : "baja"); }
        if (!here.empty() || g_.zones[zone_].trench >= 1) h += "<p>" + button(format("bomb {}", zone_), "Bombardear desde el aire<small>12 fondos. −1 trinchera, −14 de moral</small>", "b tall", g_.home.struck == g_.week || g_.home.funds < 12) + "</p>";
        return h + (can_attack(zone_).empty() ? "<p>No tienes divisiones vecinas que puedan atacar esta semana.</p>" : button(format("attack {}", zone_), "Preparar ataque", "b main"));
    }
    string troops, industry;
    if (!here.empty()) {
        troops = "<h3>Divisiones</h3>";
        if (layer_ == Layer::kTroops) { const bool some = std::any_of(here.begin(), here.end(), [&](int i) { return marked_.count(g_.units[i].id) && g_.units[i].ready; }); troops += format("<p class=\"note\">{}</p>", some ? string("Pulsa una zona <b class=\"good\">verde</b> para mover") + (g_.front(zone_) ? " o una <b class=\"bad\">roja</b> para atacar" : "") + "." : "Marca una división para darle órdenes."); }
        for (int i : here) troops += rml_unit(g_.units[i]);
    }
    industry = format("<h3>Edificios <small>{} de {} huecos</small></h3>", g_.slots_used(zone_), z.slots);
    bool any = false; for (const Site& s : g_.log.sites) if (s.zone == zone_) { industry += rml_site(s); any = true; }
    if (!any) industry += "<p class=\"soft\">Nada construido.</p>";
    if (z.site != kNoGood) industry += format("<p class=\"soft\">{} Yacimiento o tierra buena para {}.</p>", ic(z.site), lower(kGoodInfo[z.site].name));
    industry += format("<p class=\"soft\">Una oficina de reclutamiento aquí daría {} reclutas por semana.</p><h3>Almacén</h3>", amount(kRecruits, z.people * g_.effect(kDraft) * std::clamp(g_.home.support / 60, .4, 1.3)));
    std::array<double, kGoods> st{}; for (int g = 0; g < kGoods; ++g) st[g] = g_.stock(zone_, Good(g));
    industry += goods(st) + "<h3>Vías</h3>";
    for (const Neighbour& n : map().next[zone_]) if (g_.owns(n.zone, g_.player)) industry += format("<div class=\"row\"><button class=\"name\" a=\"edge {}\">{}</button><span>{}</span></div>", n.edge, zname(n.zone), g_.log.rail[n.edge] ? format("{} de {}", n0(f_.t.used[n.edge]), n0(f_.capacity[n.edge])) : "solo carretera");
    return h + (layer_ == Layer::kTroops ? troops + industry : industry + troops);
}
string App::rml_right() const {
    if (edge_ >= 0) return rml_edge();
    if (zone_ >= 0) return rml_zone();
    auto key = [](std::uint32_t c, string_view t, string_view extra = "") { return format("<div class=\"key\"><div class=\"sw\" style=\"background-color: {}{};\"/><span>{}</span></div>", hex(c), extra, t); };
    string h = layer_ == Layer::kSupply
        ? "<h2>Suministro</h2><p>Cada número es lo que pasará esta semana por esa vía y lo que cabe. Pulsa una zona para ver sus edificios o una vía para ampliarla.</p>" + key(0x24513f, "Va holgada") + key(0xdf9a17, "Casi llena") + key(0xcf3327, "Llena: hay carga que no cabe") + key(0xcf3327, "Zona sin depósito cerca", "4d")
        : "<h2>Tropas</h2><p>Pulsa una zona tuya y luego otra: verde para mover, roja para atacar.</p>" + key(0x2f8f55, "Lista") + key(0xdf9a17, "Le falta algo") + key(0xcf3327, "En apuros");
    std::array<double, kGoods> q{}; for (int g = 0; g < kGoods; ++g) q[g] = b_[g].have;
    return h + "<h3>Lo que hay en todo tu territorio</h3>" + goods(q);
}
string App::rml_works() const {
    const auto& W = g_.log.works; const int crews = g_.crews(); string h = "<div class=\"crews\">";
    for (int i = 0; i < crews; ++i) {
        if (i >= int(W.size())) { h += "<div class=\"crew free\"><b>Cuadrilla libre</b><span>Elige abajo qué construir</span></div>"; continue; }
        const Work& w = W[std::size_t(i)]; string s;
        if (w.started) { s = "<div class=\"pips\">"; for (int j = 0; j < w.weeks; ++j) s += format("<div class=\"{}\"/>", j < w.weeks - w.left ? "on" : ""); s += "</div>" + weeks(w.left); }
        else if (g_.stock(w.zone, kSteel) >= w.steel - .05) s = "empieza esta semana";
        else { double way = g_.stock(w.zone, kSteel); for (const Shipment& x : f_.t.sent) if (x.good == kSteel && x.why == kWorks && x.path.back() == w.zone) way += x.qty; s = way >= w.steel - .1 ? string("acero en camino") : format("falta acero: {}", n0(w.steel)); }
        h += format("<div class=\"crew\" tip=\"{}\"><b>{}</b><span>{}</span><button class=\"no\" a=\"cancel {}\"><i class=\"ic\">x</i></button></div>", esc(w.name), esc(w.name), s, w.id);
    }
    if (int(W.size()) > crews) h += format("<div class=\"crew free\"><b>+{} en espera</b><button class=\"no\" a=\"cancel {}\"><i class=\"ic\">x</i></button></div>", W.size() - std::size_t(crews), W.back().id);
    h += "</div><div class=\"palette\">";
    for (int k = 0; k < kBuildings; ++k) {
        const BuildingInfo& b = kBuildingInfo[k]; if (b.fixed) continue;
        const bool on = tool_ == k, off = b.tech != kNoTech && !g_.mine(b.tech);
        h += format("<button class=\"{}{}\" {} tip=\"{}: {}{}\">{}<span>{}</span><small>{}</small></button>", on ? "on" : "", off ? " off" : "", off ? "" : format("a=\"tool {}\"", k), b.name, b.help, off ? " Hay que investigarlo." : "", ic(site_icon(Building(k)), on ? 0xffffff : site_color(Building(k), kNoGood)), short_name(k), b.steel ? format("{} acero", b.steel) : "gratis");
    }
    h += format("<button class=\"{}\" a=\"tool {}\" tip=\"Vía: une dos zonas vecinas. Pulsa una y luego la otra.\">{}<span>Vía</span><small>4 acero</small></button></div>", tool_ == kRailTool ? "on" : "", kRailTool, ic('r', tool_ == kRailTool ? 0xffffff : 0x24513f));
    if (tool_ >= 0) h += format("<div class=\"hint\"><b>{}</b> {} {}</div>", tool_ == kRailTool ? (from_ >= 0 ? format("Desde {}: pulsa la zona vecina.", zname(from_)) : string("Pulsa la zona donde empieza la vía.")) : format("{}: pulsa una zona verde.", kBuildingInfo[tool_].name), tool_ == kRailTool ? "" : kBuildingInfo[tool_].help, link("tool -1", "Cancelar (Esc)"));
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
            if (s.blocked > s.qty * .5 && s.qty > 2) t = "Hay, pero no llega: vía llena", c = "bad";
            else if (d < -1) { const bool ok = b.have / -d > 4; t = ok ? "Gastas más de lo que haces, pero tienes reserva" : format("Faltan {} por semana", n0(-d)); c = ok ? "warn" : "bad"; }
            else if (waiting) t = "Llega justo: hay una fábrica esperando", c = "warn";
            else t = d > mx * .5 ? "Te sobra" : "Equilibrado";
        } else if (const double x = std::max(0., ordered[g] - b.have); x > .05) { t = format("Faltan {} para lo encargado{}", amount(g, x), b.in > 0 ? ": " + weeks(long(std::ceil(x / b.in))) : ""); c = b.in > 0 ? "warn" : "bad"; }
        else t = "Cubierto";
        string h = format("<div class=\"card {}\" id=\"card-{}\"><div class=\"top\">{}<h3>{}</h3><b>{}</b></div><p class=\"state\">{}</p>", c, int(g), ic(g), kGoodInfo[g].name, amount(g, b.have), t);
        if (flow) h += format("<div class=\"flow\"><span>Entra</span>{}<em>{}</em></div><div class=\"flow\"><span>Se usa</span>{}<em>{}</em></div>", bar(b.in / mx * 100, kGoodInfo[g].color), n0(b.in), bar(b.out / mx * 100, 0x8c979e), n0(b.out));
        else h += format("<p class=\"soft\">{}</p>", b.in > 0 ? format("Haces {} por semana.", amount(g, b.in)) : g == kRecruits ? "Nadie recluta." : "Ahora no lo fabrica nadie.");
        h += "<div class=\"makers\">";
        for (std::size_t i = 0; i < g_.log.sites.size(); ++i) {
            const Site& x = g_.log.sites[i]; const Output& o = f_.out[i];
            if (x.kind != maker(g) || (x.kind == kArmsPlant && x.product != g) || !g_.owns(x.zone, g_.player)) continue;
            const bool up = g_.in_works(Job::kUpgrade, x.id) || g_.in_works(Job::kRepair, x.id);
            h += format("<div class=\"maker\"><button class=\"name\" a=\"go {}\">{}</button><span>{}</span>{}</div>", x.zone, zname(x.zone), x.broken ? "dañado" : o.active ? amount(g, o.qty) + (o.missing != kNoGood || o.full ? " de " + amount(g, o.max) : "") : "", up ? "<small>en obras</small>" : x.broken ? button(format("repair {}", x.id), "Reparar", "mini") : x.level < 3 ? button(format("upgrade {}", x.id), "Ampliar", "mini") : "<small>máx.</small>");
            if (o.missing != kNoGood || o.full) h += format("<p class=\"bad\">{}</p>", o.full ? "almacén lleno" : "falta " + lower(kGoodInfo[o.missing].name));
        }
        if (g >= kRifles && g <= kTanks) for (const Site& x : g_.log.sites) if (x.kind == kArmsPlant && g_.works_here(x) && x.product != g) h += format("<div class=\"maker\"><span class=\"grow\">{}: {}</span>{}</div>", zname(x.zone), lower(kGoodInfo[x.product].name), button(format("product {} {}", x.id, int(g)), "Pasar a esto", "mini"));
        return h + format("</div><div class=\"bottom\"><small>Para {}</small>{}</div></div>", use[g], link(format("tool {}", int(maker(g))), "Construir"));
    };
    auto col = [&](string_view n, std::initializer_list<Good> l) { string h = format("<div class=\"col\"><h2>{}</h2>", n); for (Good g : l) if (g != kTanks || g_.mine(kTankTech)) h += card(g); return h + "</div>"; };
    string h = "<div class=\"title\"><h1>Cadena de producción</h1><p>De izquierda a derecha: lo que sacas, lo que haces con ello y para quién es. Rojo es lo que te está frenando.</p></div><div class=\"chain\"><canvas id=\"links\"/>"
        + col("Sacar", {kIron, kCoal, kChem, kGrain}) + col("Fundir", {kSteel}) + col("Fabricar", {kAmmo, kFood}) + col("Armar", {kRifles, kMg, kGuns, kTanks}) + col("Gente", {kRecruits}) + "</div><h2>Si no cabe todo en los trenes, primero va…</h2><div class=\"order\">";
    static constexpr const char* what[4][2] = {{"El frente", "Munición, víveres y reemplazos"}, {"Divisiones nuevas", "Reclutas y armas a los centros"}, {"Las fábricas", "Materias primas"}, {"Las ciudades", "Víveres para la población"}};
    for (int i = 0; i < kPriorities; ++i) h += format("<div class=\"prio\"><b class=\"num\">{}</b><div><b>{}</b><span>{}</span></div>{}</div>", i + 1, what[g_.log.order[i]][0], what[g_.log.order[i]][1], i ? button(format("first {}", i), "Subir") : "");
    return h + format("</div><p class=\"soft\">El acero de las obras va siempre por delante y lo que vendes fuera, siempre al final. Tus {} locomotoras mueven {} de carga por tramo a la semana; ahora usas {}.</p>", n0(std::floor(g_.log.engines)), n0(f_.t.work_max), n0(f_.t.work));
}

// --- divisions ---------------------------------------------------------------------
string App::rml_divisions() const {
    const auto& S = g_.sides[g_.player]; std::vector<const Site*> centres; for (const Site& s : g_.log.sites) if (s.kind == kTraining && g_.works_here(s)) centres.push_back(&s);
    string h = "<div class=\"title\"><h1>Divisiones</h1><p>Encargas una, los trenes le llevan gente y armas, se instruye y sale al mapa. Siempre sabrás de dónde vino cada cosa.</p></div><h2>En formación</h2>";
    if (g_.log.raising.empty()) h += "<p>Ninguna. Diseña una abajo y encárgala.</p>";
    for (const Raising& r : g_.log.raising) {
        h += format("<div class=\"panel\"><div class=\"top\"><h3>{}</h3><span>{}, en {}</span>{}</div>{}<div class=\"supplies\">", r.name, esc(r.design), zname(r.zone), link(format("drop {}", r.id), "Anular"), r.drill >= 0 ? format("<p class=\"busy\">Completa. {}</p>", r.drill > 0 ? "En instrucción: " + weeks(r.drill) + "." : "Lista: espera sitio en la zona.") : "");
        for (const GoodAmount& a : r.need) {
            const double q = total(r.got[a.good]); string from;
            if (a.good >= kRecruits) { Lots l = r.got[a.good]; std::stable_sort(l.begin(), l.end(), [](auto& x, auto& y) { return x.qty > y.qty; }); for (const Lot& x : l) from += format("<span><b>{}</b> {}</span>", amount(a.good, x.qty), g_.origin_name(x.from)); }
            h += format("<div class=\"supply\"><div class=\"flow\">{}<span>{}</span>{}<em>{} de {}</em></div><div class=\"from\">{}</div></div>", ic(a.good), kGoodInfo[a.good].name, bar(q / a.qty * 100, kGoodInfo[a.good].color), amount(a.good, q), amount(a.good, a.qty), from);
        }
        h += "</div></div>";
    }
    // designer
    const Mix m = draft_.mix(); const MixStats d = stats(m); const bool blocked = g_.blocked(g_.player, m);
    h += "<div class=\"two\"><div class=\"grow\"><h2>Diseñar</h2><div class=\"tabs\">";
    for (std::size_t i = 0; i < S.designs.size(); ++i) h += button(format("design {}", i), esc(S.designs[i].name), int(i) == design_ ? "b on" : "b");
    h += button("design -1", "Nueva", design_ < 0 ? "b on" : "b") + format("</div><div class=\"field\"><span>Nombre</span><input type=\"text\" id=\"dname\" maxlength=\"28\" value=\"{}\"/></div><div class=\"regs\">", esc(draft_.name));
    auto slot = [&](Battalion v, string_view where) {
        string s = format("<select class=\"{}\" slot=\"{}\"><option value=\"-1\"{}>(vacío)</option>", v == kEmpty ? "" : "full", where, v == kEmpty ? " selected" : "");
        for (int b = 0; b < kBattalions; ++b) { const bool off = kBattalionInfo[b].tech != kNoTech && !g_.mine(kBattalionInfo[b].tech); s += format("<option value=\"{}\"{}{}>{}{}</option>", b, v == b ? " selected" : "", off ? " disabled" : "", kBattalionInfo[b].name, off ? " (sin investigar)" : ""); }
        return s + "</select>";
    };
    for (std::size_t r = 0; r < draft_.regiments.size(); ++r) { h += format("<div class=\"reg\"><h4>{}.º regimiento</h4>", r + 1); for (std::size_t i = 0; i < 4; ++i) h += slot(draft_.regiments[r][i], format("{} {}", r, i)); if (draft_.regiments.size() > 1) h += link(format("delreg {}", r), "Quitar"); h += "</div>"; }
    h += "<div class=\"reg\"><h4>Apoyo</h4>"; for (std::size_t i = 0; i < 3; ++i) h += slot(draft_.support[i], format("-1 {}", i));
    h += "</div></div>" + (draft_.regiments.size() < 3 ? button("addreg", "Añadir regimiento") : string()) + "</div><div class=\"panel result\"><h2>Qué sabrá hacer</h2>";
    auto meter = [&](string_view n, double v, double mx) { return format("<div class=\"flow wide\"><span>{}</span>{}<em>{}</em></div>", n, bar(v / mx * 100, 0x14202e), n0(v)); };
    h += meter("Ataque", d.attack, 50) + meter("Defensa", d.defence, 50) + meter("Munición que gasta", d.ammo, 25);
    string advice;
    if (d.size) {
        if (!m.count(kArtillery) && !m.count(kTankBn)) advice += " Sin artillería ni carros le costará tomar posiciones.";
        if (!m.count(kInfantry) && !m.count(kMilitia)) advice += " Sin infantería casi no aguanta el terreno.";
        if (m.count(kMgBn) >= 3) advice += " Muy buena defensa, poco útil atacando.";
        if (m.count(kArtillery) >= 2 && m.count(kInfantry) >= 5) advice += " Buena para romper el frente.";
        if (advice.empty()) advice = " Vale para cualquier tarea.";
        advice = format("<p>Se mueve {} zonas por semana.{}</p>", d.speed, advice);
    }
    h += advice + "<h3>Necesita</h3>";
    for (const GoodAmount& a : needs(m)) { const double lack = a.qty - b_[a.good].have; h += format("<div class=\"need\">{}<b>{}</b> {} <small class=\"{}\">{}</small></div>", ic(a.good), amount(a.good, a.qty), lower(kGoodInfo[a.good].name), lack > .05 ? "bad" : "", lack > .05 ? format("tienes {}{}", amount(a.good, b_[a.good].have), b_[a.good].in > 0 ? ", " + plural(long(std::ceil(lack / b_[a.good].in)), "semana más", "semanas más") : " y nadie lo fabrica") : "hay de sobra"); }
    if (centres.size() > 1) { h += "<div class=\"field\"><span>Centro</span>"; for (const Site* s : centres) h += button(format("centre {}", s->zone), zname(s->zone), s->zone == design_zone_ ? "b on" : "b"); h += "</div>"; }
    h += "<div class=\"actions\">" + button("raise", "Encargar", "b main", blocked || !d.size || centres.empty()) + button("savedesign", "Guardar diseño", "b", !d.size) + "</div>";
    if (blocked) { string miss; for (auto [b, c] : m) if (kBattalionInfo[b].tech != kNoTech && !g_.mine(kBattalionInfo[b].tech)) miss += (miss.empty() ? "" : ", ") + string(kBattalionInfo[b].name); h += format("<p class=\"alert\">Falta investigar: {}.</p>", miss); }
    else if (centres.empty()) h += "<p class=\"alert\">No tienes centro de instrucción.</p>";
    h += "</div></div>";
    // table
    std::vector<const Unit*> U; for (const Unit& u : g_.units) if (u.side == g_.player) U.push_back(&u);
    std::stable_sort(U.begin(), U.end(), [](auto a, auto b) { return int(health(*a)) > int(health(*b)); });
    h += format("<h2>Todas tus divisiones ({})</h2><div class=\"table\"><div class=\"tr th\"><span class=\"c0\">División</span><span class=\"c1\">Zona</span><span class=\"c2\">Hombres</span><span class=\"c2\">Munición</span><span class=\"c2\">Víveres</span><span class=\"c2\">Moral</span><span class=\"c1\">Recibe de</span></div>", U.size());
    for (const Unit* u : U) {
        const auto it = f_.t.depot_of.find(u->id); const int dep = it == f_.t.depot_of.end() ? int(kDepotFar) : it->second; string from = dep == kDepotFull ? "<b class=\"bad\">depósito lleno</b>" : "<b class=\"bad\">nadie</b>";
        for (const Site& s : f_.sites) if (s.id == dep) from = "Depósito de " + string(zname(s.zone));
        h += format("<div class=\"tr\" a=\"unit {}\"><span class=\"c0\"><span class=\"dot {}\"/>{}</span><span class=\"c1\">{}</span>", u->id, css(health(*u)), esc(u->name), zname(u->zone));
        for (double v : {u->men, u->ammo, u->food, u->morale}) h += format("<span class=\"c2 {}\">{}</span>", css(health(v)), n0(v));
        h += format("<span class=\"c1\">{}</span></div>", from);
    }
    h += "</div><h2>Las piezas</h2><div class=\"pieces\">";
    for (const BattalionInfo& b : kBattalionInfo) {
        string k; for (const GoodAmount& a : b.needs) if (a.good != kNoGood) k += (k.empty() ? "" : ", ") + amount(a.good, a.qty) + " " + lower(kGoodInfo[a.good].name);
        h += format("<div class=\"piece{}\"><h4>{}</h4><p>{}</p><small>Ataque {}, defensa {}, munición {}. {}.</small></div>", b.tech != kNoTech && !g_.mine(b.tech) ? " shut" : "", b.name, b.help, dec(b.attack), dec(b.defence), dec(b.ammo), k);
    }
    return h + "</div>";
}

// --- the home front ------------------------------------------------------------------
static string effects_text(const Effects& e) {
    string s; auto add = [&](double v, string t) { if (v) s += (s.empty() ? "" : ", ") + format("{} {}", signed_n(v), t); };
    add(e.support, "apoyo"); add(e.funds, "fondos"); add(e.food, "víveres"); add(e.steel, "acero"); add(e.ammo, "munición"); add(e.coal, "carbón"); add(e.recruits * 100, "reclutas"); add(e.rifles * 100, "fusiles");
    add(e.engines, std::abs(e.engines) == 1 ? "locomotora" : "locomotoras"); add(e.morale, "moral de la tropa"); add(e.wounded * 100, "heridos");
    return s.empty() ? "Sin efecto" : s;
}
void App::show_dilemma() {
    const Dilemma& d = kDilemmas[std::size_t(g_.home.dilemma)]; string h = format("<h2>{}</h2><p>{}</p><div class=\"answers\">", d.title, d.text);
    for (std::size_t i = 0; i < d.choice.size(); ++i) { const bool poor = !g_.can_choose(int(i)); h += button(format("choose {}", i), format("<b>{}</b><small>{}{}</small>", d.choice[i].name, effects_text(d.choice[i].effect), poor ? ". No tienes con qué pagarlo" : ""), "answer", poor); }
    open_dialog(h + "</div><p class=\"soft\">Si terminas la semana sin decidir, se hará lo último.</p>" + link("close", "Pensarlo luego"));
}
string App::rml_home() const {
    const Home& H = g_.home; const double target = g_.support_target();
    string h = "<div class=\"title\"><h1>Retaguardia</h1><p>La gente que trabaja, come y se alista. Sin ella no hay fábricas ni divisiones.</p></div>";
    if (H.dilemma >= 0) h += format("<div class=\"panel\"><div class=\"top\"><h3>{}</h3><span>Espera tu decisión</span>{}</div></div>", kDilemmas[std::size_t(H.dilemma)].title, button("dilemma", "Decidir", "b main"));
    h += format("<div class=\"trio\"><div class=\"panel\"><h3>Apoyo de la población</h3><div class=\"huge {}\"><b>{}</b><span>va hacia {}</span></div>", H.support < 30 ? "bad" : H.support < 45 ? "warn" : "good", n0(H.support), n0(target));
    bool base = true; for (const Part& p : g_.support_parts()) h += format("<div class=\"row\"><span>{}</span><b class=\"{}\">{}</b></div>", p.text, p.value < 0 ? "bad" : "", std::exchange(base, false) ? n0(p.value) : signed_n(p.value));
    h += format("<p class=\"soft\">Con este apoyo las fábricas y la moral van al {} % y se alista un {} % de lo normal.</p></div>", n0(g_.zeal() * 100), n0(std::clamp(H.support / 60, .4, 1.3) * 100));
    h += format("<div class=\"panel\"><h3>Trabajadores</h3><div class=\"huge {}\"><b>{}</b><span>para {} puestos</span></div>", g_.labour() < .85 ? "bad" : g_.labour() < .97 ? "warn" : "good", number(g_.workers() * 100), number(g_.jobs() * 100));
    std::vector<std::pair<double, string>> J; for (int k = 0; k < kBuildings; ++k) { double n = 0; for (const Site& s : g_.log.sites) if (s.kind == k && g_.works_here(s)) n += kBuildingInfo[k].jobs * s.level; if (n > 0) J.push_back({n, string(kBuildingInfo[k].name)}); }
    std::stable_sort(J.begin(), J.end(), [](auto& a, auto& b) { return a.first > b.first; });
    for (std::size_t i = 0; i < J.size() && i < 5; ++i) h += format("<div class=\"row\"><span>{}</span><b>{}</b></div>", J[i].second, number(J[i].first * 100));
    h += format("<p class=\"soft\">{} De cada diez reclutas, tres dejan un puesto de trabajo. Puedes parar cualquier edificio desde su zona.</p></div>", g_.labour() < 1 ? format("Falta gente: todo rinde al {} %.", n0(g_.labour() * 100)) : "Hay gente para todo.");
    h += format("<div class=\"panel\"><h3>Fondos</h3><div class=\"huge {}\"><b>{}</b><span>{} por semana</span></div><div class=\"row\"><span>Lo que comen las ciudades</span><b class=\"{}\">{} %</b></div><div class=\"row\"><span>Heridos esperando</span><b>{}</b></div><div class=\"row\"><span>Locomotoras</span><b>{}</b></div>", H.funds < 5 ? "warn" : "good", n0(H.funds), signed_n(g_.income()), H.fed < .95 ? "bad" : "", n0(H.fed * 100), number(g_.log.wounded * 100), dec(g_.log.engines));
    h += "<p class=\"soft\">Los fondos suben con las zonas que tienes, con el apoyo y con lo que vendes fuera.</p></div></div><h2>Leyes</h2><p class=\"soft\">Cada una se puede cambiar cada tres semanas.</p><div class=\"laws\">";
    for (int l = 0; l < kLaws; ++l) {
        const LawInfo& x = kLawInfo[l]; const int wait = H.changed[l] ? 3 - (g_.week - H.changed[l]) : 0;
        h += format("<div class=\"law\"><h3>{}</h3><p>{}{}</p><div class=\"opts\">", x.name, x.help, wait > 0 ? format(" <span class=\"busy\">Fija {} más.</span>", weeks(wait)) : "");
        for (int o = 0; o < 3; ++o) { const LawOption& y = x.option[std::size_t(o)]; const bool on = H.law[l] == o; h += button(format("law {} {}", l, o), format("<b>{}</b><small>{}{}</small>", y.name, y.help, y.support ? format(". {} de apoyo", signed_n(y.support)) : ""), on ? "opt on" : "opt", wait > 0 && !on); }
        h += "</div></div>";
    }
    h += format("</div><div class=\"two\"><div class=\"grow\"><h2>Comprar fuera</h2><p class=\"soft\">Por mar tarda 4 semanas y uno de cada cinco se pierde. Por la frontera cuesta la mitad más, tarda 2 y casi nunca falla.{}</p><div class=\"table\">", g_.gate_open() ? "" : " <b class=\"bad\">Tu estación de llegadas no funciona: los pedidos esperan.</b>");
    for (std::size_t i = 0; i < kMarket.size(); ++i) {
        const MarketItem& m = kMarket[i]; const int n = int(i); auto b = [&](bool border) { const double p = g_.price(n, border); return button(format("buy {} {}", n, border ? 1 : 0), format("{}: {}", border ? "Frontera" : "Mar", n0(p)), "mini", H.funds < p || H.orders.size() >= 8); };
        h += format("<div class=\"tr\"><span class=\"c0\">{}{}</span><span class=\"c1\">{}</span><span>{} {}</span></div>", m.good == kNoGood ? ic('N', 0x24513f) : ic(m.good), m.good == kNoGood ? " Locomotora" : " " + string(m.name), m.good == kNoGood ? string("1") : amount(m.good, m.qty) + (is_bulk(m.good) ? " vagones" : ""), b(false), b(true));
    }
    h += "</div>"; if (!H.orders.empty()) h += "<h3>En camino</h3>";
    for (const Purchase& p : H.orders) h += format("<div class=\"row\"><b>{}</b><span>por {}, {}</span></div>", kMarket[std::size_t(p.item)].name, p.border ? "la frontera" : "mar", p.left > 0 ? weeks(p.left) : "esperando la estación");
    h += "</div><div class=\"grow\"><h2>Vender fuera</h2><p class=\"soft\">Los trenes lo llevan a la estación de llegadas cuando les sobra sitio.</p><div class=\"table\">";
    static constexpr double price[] = {.5, .8, .4};
    for (Good g : {kIron, kChem, kGrain}) { h += format("<div class=\"tr\"><span class=\"c0\">{} {}</span><span class=\"c1\">tienes {}</span><span>", ic(g), kGoodInfo[g].name, n0(b_[g].have)); for (int n = 0; n < 3; ++n) h += button(format("export {} {}", int(g), n), n ? format("{} por {}", n * 6, dec(n * 6 * price[g])) : "Nada", H.exports[g] == n ? "mini on" : "mini") + " "; h += "</span></div>"; }
    h += "</div><h2>Operaciones</h2><div class=\"table\">";
    h += "<div class=\"tr\"><span class=\"c0\"><b>Red de informadores</b> Cuatro semanas viendo todas las divisiones enemigas</span>" + (H.spies_until > g_.week ? format("<span>{}</span>", weeks(H.spies_until - g_.week)) : button("spies", "5 fondos", "mini", H.funds < 5)) + "</div>";
    h += "<div class=\"tr\"><span class=\"c0\"><b>Sabotaje</b> Dos de cada tres veces quema un tercio de su munición y un cuarto de sus víveres</span>" + button("sabotage", "10 fondos", "mini", H.funds < 10) + "</div>";
    h += "<div class=\"tr\"><span class=\"c0\"><b>Bombardeo aéreo</b> Ablanda una zona antes de atacarla. Se ordena desde el mapa, pulsando la zona</span><span>12 fondos</span></div>";
    return h + "</div></div></div>";
}

string App::rml_research() const {
    const auto& S = g_.sides[g_.player]; string h = "<div class=\"title\"><h1>Investigación</h1><p>12 puntos por semana. Puedes llevar una o dos a la vez; con dos, se reparten. Cada mejora abre la siguiente.</p></div><div class=\"tree\">";
    for (string_view branch : {"Transporte", "Industria", "Fuego", "Tropa"}) {
        h += format("<div class=\"branch\"><h2>{}</h2>", branch); bool first = true;
        for (int t = 0; t < kPlayerTechs; ++t) {
            const TechInfo& x = kPlayerTech[t]; if (x.branch != branch) continue;
            const bool have = g_.mine(Tech(t)), open = g_.open(Tech(t)), on = std::find(S.researching.begin(), S.researching.end(), t) != S.researching.end(); const double p = S.progress[t], left = x.cost - p;
            const string note = have ? "Conseguida" : on ? format("En marcha: {}. Pulsa para parar", weeks(long(std::ceil(left / (12. / double(S.researching.size())))))) : open ? weeks(long(std::ceil(left / 12))) + ". Pulsa para empezar" : "Antes: " + string(kPlayerTech[x.before].name);
            if (!first) h += "<div class=\"wire\"/>"; first = false;
            h += format("<button class=\"tech {}\" {}><b>{}</b><span>{}</span>{}<small>{}</small></button>", have ? "have" : on ? "on" : open ? "" : "shut", open ? format("a=\"tech {}\"", t) : "", x.name, x.help, bar(have ? 100 : p / x.cost * 100, 0xf0b03a), note);
        }
        h += "</div>";
    }
    return h + "</div>";
}
string App::rml_help() const {
    string h = format("<div class=\"title\"><h1>Cómo se juega</h1><p>{}</p></div>", g_.player == kRepublic ? "Conserva Madrid 26 semanas y pierde el menor terreno posible." : "Toma Madrid en 26 semanas o domina las zonas que lo rodean."); int i = 0;
    for (auto [t, p] : {std::pair{"Saca y fabrica", "Hierro para acero. Acero y químicos para munición. Grano para víveres. Acero para armas."}, {"Muévelo", "Todo viaja solo por la mejor ruta, pero cada vía tiene un tope. Si una se pone roja, amplíala o tiende otra. Por carretera caben 5 vagones."},
                        {"Repártelo", "Una división solo recibe munición, víveres y reemplazos si tiene un depósito a dos zonas o menos."}, {"Forma divisiones", "Diseñas, encargas y el centro de instrucción va juntando reclutas de los pueblos y armas de tus fábricas."}, {"Combate", "En la capa Tropas eliges divisiones y pulsas una zona. Antes de atacar eliges el plan y ves la probabilidad con sus razones."}, {"Cuida la retaguardia", "Las ciudades comen, trabajan y se alistan. Si pierdes su apoyo, producen menos, protestan y al final se acabó la guerra."}, {"Decide", "Leyes, compras, ventas, órdenes a cada división y problemas que llegan solos. Todo tiene un precio."}})
        h += format("<div class=\"lesson\"><b>{}</b><div><h3>{}</h3><p>{}</p></div></div>", ++i, t, p);
    h += "<h2>Lo que más efecto tiene</h2><div class=\"table narrow\">";
    for (auto [a, b] : {std::pair{"División sin munición", "Rinde al 45 %"}, {"Locomotoras", "Cada una mueve 25 vagones un tramo de vía por semana. Queman carbón"}, {"Bombardeos", "Dejan un edificio fuera de servicio hasta que lo reparas"}, {"Sin víveres", "Pierde 12 de moral por semana y no recibe reemplazos"}, {"Cada nivel de trinchera", "+14 % para el defensor"}, {"Madrid", "Doble de defensa y tres líneas que romper una a una"}, {"Zona perdida", "Pierdes lo almacenado y sus edificios quedan dañados"}, {"Zona conquistada", "Algo de munición y víveres, y puedes construir en ella"}}) h += format("<div class=\"tr\"><span class=\"c1\"><b>{}</b></span><span class=\"c0\">{}</span></div>", a, b);
    h += "</div><h2>Teclas</h2><div class=\"table narrow\">";
    for (auto [a, b] : {std::pair{"1 a 6", "Cambiar de pantalla"}, {"Tabulador", "Cambiar entre Suministro y Tropas"}, {"Intro", "Terminar la semana o cerrar un aviso"}, {"Esc", "Cancelar o cerrar"}, {"+ y −", "Acercar y alejar el mapa"}, {"F11", "Pantalla completa"}}) h += format("<div class=\"tr\"><span class=\"c1\"><b>{}</b></span><span class=\"c0\">{}</span></div>", a, b);
    return h + "</div><p class=\"soft\">Las cifras, las divisiones y dónde hay fábricas o minas están simplificadas y no son datos históricos.</p>" + button("menu", "Volver al inicio");
}

// --- dialogs -------------------------------------------------------------------------
string App::rml_battle(const Battle& b, bool ours) const {
    const string n(zname(b.zone)); string t;
    if (b.line) t = format("{} una línea de Madrid. {} {}", ours ? "Has roto" : "El enemigo rompe", b.line == 1 ? "Queda" : "Quedan", b.line);
    else t = ours ? (b.won ? "Has tomado " + n : "El ataque a " + n + " ha fallado") : (b.won ? "El enemigo toma " + n : n + " resiste un ataque");
    string h = format("<div class=\"battle {}\"><h3>{}</h3><p>Tus bajas: {}. Bajas enemigas: {}. {} un {} % de ganar.</p>", b.won == ours ? "good" : "bad", t, number(double(ours ? b.attacker_losses : b.defender_losses)), number(double(ours ? b.defender_losses : b.attacker_losses)), ours ? "Tenías" : "El enemigo tenía", n0(b.chance * 100));
    if (!b.destroyed.empty()) { h += "<p>Deshechas: "; for (std::size_t i = 0; i < b.destroyed.size(); ++i) h += (i ? ", " : "") + esc(b.destroyed[i]); h += ".</p>"; }
    return h + "</div>";
}
void App::show_attack() {
    const auto C = can_attack(target_); std::vector<int> A; for (int i : C) if (attackers_.count(g_.units[i].id)) A.push_back(i);
    string h = format("<h2>Ataque a {}</h2><div class=\"two\"><div class=\"grow\"><h3>Quién va</h3>", zname(target_));
    for (int i : C) { const Unit& u = g_.units[i]; const bool on = attackers_.count(u.id), off = !on && A.size() >= 5; h += format("<div class=\"pick\"><button class=\"check {} {}\" {}><i class=\"ic\">{}</i></button><div class=\"grow\"><b>{}</b><small>desde {}, munición {}, moral {}</small></div><span class=\"dot {}\"/></div>", on ? "on" : "", off ? "off" : "", off ? "" : format("a=\"pick {}\"", u.id), on ? "v" : " ", esc(u.name), zname(u.zone), n0(u.ammo), n0(u.morale), css(health(u))); }
    h += format("<div class=\"pick\"><button class=\"check {}\" a=\"keep\"><i class=\"ic\">{}</i></button><span class=\"grow\">Si ganas, no dejar vacía ninguna zona del frente</span></div></div><div class=\"grow\">", keep_front_ ? "on" : "", keep_front_ ? "v" : " ");
    h += "<h3>Cómo</h3><div class=\"opts\">";
    for (auto [p, t, tip] : {std::tuple{kPlainAttack, "Normal", "Sin ventajas ni costes"}, {kBarrage, "Con artillería", "Tus cañones rinden un 60 % más. Gastas casi el doble de munición"}, {kNightAttack, "De noche", "Dos trincheras menos y sin castigo por el río. Atacas un 12 % peor"}}) h += button(format("plan {}", int(p)), format("<b>{}</b><small>{}</small>", t, tip), plan_ == p ? "opt on" : "opt");
    h += "</div>";
    if (A.empty()) h += "<p>Marca al menos una división.</p>";
    else { std::vector<Factor> F; const Odds o = g_.odds(A, target_, &F, plan_); const int p = int(std::floor(o.chance * 100 + .5)); h += format("<div class=\"huge {}\"><b>{} %</b><span>de ganar</span></div><h3>Por qué</h3>{}", p >= 65 ? "good" : p >= 45 ? "warn" : "bad", p, factors(F)); }
    open_dialog(h + "</div></div><div class=\"actions\">" + button("fight", "Atacar", "b main", A.empty()) + button("close", "Dejarlo") + "</div>", true);
}
void App::show_report() {
    report_ = true;
    std::array<double, kGoods> moved{}; for (const Shipment& s : g_.last.sent) moved[s.good] += s.qty;
    string h = "<h2>Parte de la semana</h2><h3>Transportado</h3>" + goods(moved, true), miss;
    for (int g = 0; g < kGoods; ++g) if (g_.last.missing[g].qty > 2) miss += (miss.empty() ? "" : ", ") + lower(kGoodInfo[g].name) + " " + amount(Good(g), g_.last.missing[g].qty);
    if (!miss.empty()) h += format("<p class=\"alert\">No llegó todo: {}.</p>", miss);
    if (g_.battles.empty()) h += "<h3>Frente</h3><p>El enemigo no ha atacado.</p>";
    for (const Battle& b : g_.battles) h += rml_battle(b, false);
    if (!g_.news.empty()) { h += "<h3>Novedades</h3>"; for (const string& n : g_.news) h += format("<div class=\"news\">{}</div>", esc(n)); }
    open_dialog(h + "<div class=\"actions\">" + button("close", "Seguir", "b main") + "</div>", true);
}
void App::show_end() {
    long rails = 0; for (int n : g_.log.rail) rails += n;
    open_dialog(format("<h1>{}</h1><p>{}</p><p>Semana {}. {} puntos tuyos y {} del enemigo. Tienes {} y {}.</p><div class=\"actions\">{}{}</div>", g_.over->winner == g_.player ? "Has ganado" : "Has perdido", g_.over->text, g_.week, g_.points(g_.player), g_.points(other(g_.player)), plural(long(g_.log.sites.size()), "edificio", "edificios"), plural(rails, "tramo de vía", "tramos de vía"), button("menu", "Jugar otra vez", "b main"), button("close", "Ver el mapa")));
}
void App::show_unit(int id) {
    const int i = g_.unit_index(id); if (i < 0 || g_.units[i].side != g_.player) return;
    const Unit& u = g_.units[i]; const MixStats d = stats(u.mix); string mix; for (auto [b, c] : u.mix) mix += (mix.empty() ? "" : ", ") + format("{} de {}", c, lower(kBattalionInfo[b].name));
    string h = format("<h2>{}</h2><p class=\"soft\">En {}. {}. Ataque {}, defensa {}.</p>{}<h3>De dónde viene</h3>", esc(u.name), zname(u.zone), mix, n0(d.attack), n0(d.defence), gauges(u));
    h = h.substr(0, h.size() - string_view("<h3>De dónde viene</h3>").size()) + "<h3>Si la atacan</h3><div class=\"opts\">";
    for (auto [s, t, tip] : {std::tuple{kNormalStance, "Defensa normal", "Se retira si pierde"}, {kHoldFast, "Resistir a toda costa", "+15 % de defensa, pero un 30 % más de bajas"}, {kElastic, "Ceder terreno", "−15 % de defensa, un 40 % menos de bajas y pierde menos moral al retirarse"}}) h += button(format("orders {} {} {}", u.id, int(s), int(u.care)), format("<b>{}</b><small>{}</small>", t, tip), u.stance == s ? "opt on" : "opt");
    h += "</div><h3>Suministro</h3><div class=\"opts\">";
    for (auto [c, t, tip] : {std::tuple{kFirst, "Preferente", "Coge sitio en el depósito y se sirve antes que las demás"}, {kNormalCare, "Normal", "Primero las del frente"}, {kSaving, "Ahorrar", "Gasta un 40 % menos y rinde un 10 % menos. Se sirve la última"}}) h += button(format("orders {} {} {}", u.id, int(u.stance), int(c)), format("<b>{}</b><small>{}</small>", t, tip), u.care == c ? "opt on" : "opt");
    h += "</div><h3>De dónde viene</h3>";
    if (!u.from) h += "<p>Ya existía al empezar o llegó de fuera del mapa.</p>";
    else {
        h += "<div class=\"origins\">";
        for (Good g : {kRecruits, kRifles, kMg, kGuns, kTanks}) {
            Lots l = (*u.from)[g]; const double t = total(l); if (t <= 0) continue;
            std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.qty > b.qty; });
            h += format("<div class=\"origin\"><h4>{} {} {}</h4>", ic(g), amount(g, t), lower(kGoodInfo[g].name));
            for (const Lot& x : l) h += format("<div class=\"flow\"><span>{}</span>{}<em>{}</em></div>", g_.origin_name(x.from), bar(x.qty / t * 100, kGoodInfo[g].color), amount(g, x.qty));
            h += "</div>";
        }
        h += "</div>";
    }
    h += "<h3>Historia</h3>"; for (const Event& e : u.history) h += format("<div class=\"past\"><b>Semana {}</b> {}</div>", e.week, esc(e.text));
    open_dialog(h + "<div class=\"actions\">" + button(format("gotroops {}", u.zone), "Ver en el mapa", "b main") + button("close", "Cerrar") + "</div>", true);
}
}  // namespace syl
