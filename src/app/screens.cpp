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
string upper(string_view s) {
    string o(s);
    for (std::size_t i = 0; i < o.size(); ++i) { if (o[i] >= 'a' && o[i] <= 'z') o[i] = char(o[i] - 32); else if (std::uint8_t(o[i]) == 0xC3 && i + 1 < o.size() && std::uint8_t(o[i + 1]) >= 0xA0 && std::uint8_t(o[i + 1]) <= 0xBE && std::uint8_t(o[i + 1]) != 0xB7) { o[i + 1] = char(o[i + 1] - 0x20); ++i; } else if (std::uint8_t(o[i]) >= 0x80) ++i; }
    return o;
}
string plural(long n, string_view one, string_view many) { return to_string(n) + " " + string(n == 1 ? one : many); }
string hex(std::uint32_t c) { return put_in("#{:06x}", c); }
string date(int week) {
    static constexpr const char* kMonth[] = {"November", "December", "January", "February", "March", "April", "May"}; static constexpr int kDays[] = {30, 31, 31, 28, 31, 30, 31};
    int d = 1 + (week - 1) * 7, m = 0; while (d > kDays[m]) d -= kDays[m++];
    return put_in("{} {} {}^date"_t, d, tr(kMonth[m]), m < 2 ? 1936 : 1937);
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
string weeks(long n) { return plural(n, "week"_t, "weeks"_t); }
string button(string_view action, string_view text, string_view cls = "b", bool off = false) { return off ? put_in("<button class=\"{} off\">{}</button>", cls, text) : put_in("<button class=\"{}\" a=\"{}\">{}</button>", cls, action, text); }
string link(string_view action, string_view text) { return button(action, text, "x"); }
// A division in figures and words, never bars. The thresholds of the colours are the ones of its card on the map.
string marked(double v, double low, double mid, string_view text) { const Health h = health(v, low, mid); return h == Health::kGood ? string(text) : put_in("<span class=\"{}\">{}</span>", css(h), text); }
string days(int d) { return d == 1 ? string("1 day"_t) : put_in("{} days"_t, days_of(d)); }
string men_now(const Unit& u) { return marked(u.men, 35, 60, men_of(stats(u.mix).men * u.men / 100)); }
string figures(const Unit& u, bool front) {
    return put_in("<div class=\"figures\"><span>{}</span><span tip=\"Days it lasts with nothing arriving and no fighting\">Ammunition: {}</span><span tip=\"Days it lasts with nothing arriving\">Food: {}</span><span>Morale: {}</span></div>"_t,
                  put_in("{} men"_t, men_now(u)), marked(u.ammo, 25, 50, days(quiet_days(u, front))), marked(u.food, 20, 40, days(food_days(u))), marked(u.morale, 35, 55, morale_word(u.morale)));
}
string goods(const std::array<double, kGoods>& q, bool wide = false) {
    string h;
    for (int g = 0; g < kGoods; ++g) if (q[g] > .5) h += put_in("<div class=\"good\">{}<b>{}</b><span>{}</span></div>", ic(Good(g)), amount(Good(g), q[g]), kGoodInfo[g].name);
    return h.empty() ? "<p class=\"soft\">Nothing.</p>"_t : put_in("<div class=\"goods{}\">{}</div>", wide ? " wide" : "", h);
}
string of(string_view good) { return (language() == Language::kEnglish ? "" : "de ") + lower(good); }  // 8 de acero, 8 steel
string short_name(int k) {
    static constexpr const char* n[] = {"Mine", "Chemicals^short", "Farm", "Steel", "Food", "Ammo", "Weapons", "Recruits", "Barracks", "Depot", "Hospital", "Arrivals", "Coal", "Trains", "Flak"};
    return tr(n[k]);                                        // "Ammo": the full word does not fit the bar
}
string factors(const std::vector<Factor>& F) { string h; for (const Factor& f : F) h += put_in("<div class=\"factor {}\"><b>{}</b><span>{}</span></div>", f.good ? "good" : "bad", f.good ? "+" : "−", esc(f.text)); return h; }
bool seen(const Game& g, int z) { return g.owns(z, g.player) || g.home.spies_until > g.week || std::any_of(map().next[z].begin(), map().next[z].end(), [&](auto& n) { return g.owns(n.zone, g.player); }); }
Building maker(Good g) { static constexpr Building b[] = {kMine, kChemPlant, kFarm, kFoundry, kAmmoPlant, kBakery, kOffice, kArmsPlant, kArmsPlant, kArmsPlant, kArmsPlant, kCoalYard}; return b[g]; }
string cost(double v) { return n0(v) + (v == 1 ? " fund"_t : " funds"_t); }
string signed_n(double v) { return (v < 0 ? "−" : "+") + n0(std::abs(v)); }
string lots(std::initializer_list<std::pair<string, string>> l) { string h; for (auto& [a, t] : l) h += button(a, t); return h; }
}  // namespace

// --- what is holding you back ----------------------------------------------------
struct Notice { int level; string title, text; std::vector<std::pair<string, string>> links; };
static std::vector<Notice> notices(const Game& g, const Forecast& f, const Balance& b) {
    std::vector<Notice> L; const Logistics& l = g.log;
    auto list = [](std::vector<int> z) { std::vector<int> u; for (int x : z) if (std::find(u.begin(), u.end(), x) == u.end()) u.push_back(x); string s; for (std::size_t i = 0; i < u.size() && i < 3; ++i) s += (i ? ", " : "") + string(zname(u[i])); return s + (u.size() > 3 ? "…" : ""); };
    auto look = [](int z, bool troops = false) { return std::pair{put_in("{} {}", troops ? "gotroops" : "go", z), "See "_t + string(zname(z))}; };
    std::vector<int> far, full;
    for (const Unit& u : g.units) if (u.side == g.player) { auto it = f.t.depot_of.find(u.id); if (it != f.t.depot_of.end() && it->second <= 0) (it->second == kDepotFull ? full : far).push_back(u.zone); }
    if (!far.empty()) L.push_back({2, plural(long(far.size()), "division"_t, "divisions"_t) + " with no depot nearby"_t, put_in("{}. Nothing reaches them. A depot covers {} zones."_t, list(far), g.depot_range()), {look(far[0]), {put_in("tool {}", int(kDepot)), "Build depot"_t}}});
    if (!full.empty()) L.push_back({2, plural(long(full.size()), "division is left"_t, "divisions are left"_t) + " without supplies"_t, list(full) + ". Their depots are already at full stretch. Expand one or add another."_t, {look(full[0])}});
    std::vector<int> stuck; for (std::size_t e = 0; e < f.t.stuck.size(); ++e) if (f.t.stuck[e] > 0) stuck.push_back(int(e));
    std::stable_sort(stuck.begin(), stuck.end(), [&](int x, int y) { return f.t.stuck[x] > f.t.stuck[y]; });
    bool rail = false;
    for (Good k : {kFood, kAmmo, kSteel, kCoal, kIron, kChem, kGrain}) {
        const Shortage& s = f.t.missing[k]; const Site* waiting = nullptr;
        for (std::size_t i = 0; i < l.sites.size() && !waiting; ++i) if (g.works_here(l.sites[i]) && f.out[i].missing == k) waiting = &l.sites[i];
        const bool blocked = s.blocked > s.qty * .5; const int level = k == kFood || k == kAmmo ? 2 : 1;
        if (s.qty < 3 || (!blocked && !waiting && b[k].in >= b[k].out - 1)) continue;
        if (blocked) { if (!rail && !stuck.empty()) { rail = true; L.push_back({level, "Railway full: "_t + ename(stuck[0]), put_in("There is {}, but {} wagons do not fit through there."_t, lower(kGoodInfo[k].name), n0(s.blocked)), {{put_in("edge {}", stuck[0]), "See the railway"_t}}}); } }
        else L.push_back({level, "Short of "_t + lower(kGoodInfo[k].name), put_in("You make {} a week and use {}.{}"_t, n0(b[k].in), n0(b[k].out), waiting ? put_in(" It holds back: {} at {}."_t, lower(kBuildingInfo[waiting->kind].name), zname(waiting->zone)) : ""), {{"view chain", "See the chain"_t}}});
    }
    std::vector<int> open; for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && g.front(z) && !g.stacked(z)) open.push_back(z);
    if (!open.empty()) L.push_back({1, plural(long(open.size()), "empty zone at the front"_t, "empty zones at the front"_t), list(open) + ". The enemy can walk in without a fight."_t, {look(open[0], true)}});
    struct Risk { int z; double ratio, weight; int sites; }; std::vector<Risk> risk;
    for (int z = 0; z < kZones; ++z) if (g.owns(z, g.player) && g.stacked(z)) { const double r = g.danger(z, g.player); const int n = int(std::count_if(l.sites.begin(), l.sites.end(), [&](const Site& s) { return s.zone == z; })); if (r > 1.2) risk.push_back({z, r, r * (map().zones[z].value + n), n}); }
    std::stable_sort(risk.begin(), risk.end(), [](auto& x, auto& y) { return x.weight > y.weight; });
    for (std::size_t i = 0; i < risk.size() && i < 2; ++i) L.push_back({risk[i].ratio > 1.7 ? 2 : 1, string(zname(risk[i].z)) + " may fall"_t, "Stronger forces stand opposite. "_t + (risk[i].sites ? "You would lose "_t + plural(risk[i].sites, "building"_t, "buildings"_t) + ". " : "") + "Send reinforcements."_t, {look(risk[i].z, true)}});
    if (g.player == kRepublic && g.madrid_lines < 3) L.push_back({2, g.madrid_lines == 1 ? "Madrid has 1 line of defence left"_t : put_in("Madrid has {} lines of defence left"_t, g.madrid_lines), "Reinforce it: one is rebuilt every two weeks without losing another."_t, {look(kMadrid, true)}});
    const Home& H = g.home;
    if (H.dilemma >= 0) L.push_back({2, string(kDilemmas[std::size_t(H.dilemma)].title), "You must decide. If you do not answer this week, the last option is taken."_t, {{"dilemma", "Decide^button"_t}}});
    if (f.t.no_engine > 4) L.push_back({1, "Not enough locomotives"_t, put_in("{} loaded wagons are left without an engine. {}"_t, n0(f.t.no_engine), l.cold ? "Coal ran out last week and half of them could not leave."_t : "Buy one abroad or build a railway workshop."_t), {{"view home", "Buy"_t}, {put_in("tool {}", int(kRailShop)), "Build workshop"_t}}});
    else if (l.cold) L.push_back({1, "Trains without coal"_t, "Half of the locomotives cannot leave. Build a charcoal works or buy coal."_t, {{put_in("tool {}", int(kCoalYard)), "Build charcoal works"_t}, {"view home", "Buy"_t}}});
    if (H.fed < .95) L.push_back({H.fed < .8 ? 2 : 1, "Hunger in the cities"_t, put_in("They have eaten {}% of what they need. Support falls, and output with it."_t, n0(H.fed * 100)), {{"view home", "See rations"_t}, {"view chain", "Train priorities"_t}}});
    if (H.support < 35) L.push_back({2, "The home front cannot take any more"_t, H.support < 30 ? "Riots are stopping factories. If support runs out, you lose the war."_t : "Below 30, riots begin."_t, {{"view home", "See why"_t}}});
    if (g.labour() < .97) L.push_back({1, "Not enough workers"_t, put_in("Your factories ask for {} and there are {}: everything runs at {}%."_t, number(g.jobs() * 100), number(g.workers() * 100), n0(g.labour() * 100)), {{"view home", "See labour"_t}}});
    if (const int idle = g.crews() - int(l.works.size()); idle > 0) L.push_back({0, plural(idle, "idle crew"_t, "idle crews"_t), "Choose something to build in the bar below the map."_t, {{"view map", "Go to the map"_t}}});
    if (l.raising.empty() && std::any_of(l.sites.begin(), l.sites.end(), [&](const Site& s) { return s.kind == kTraining && g.works_here(s); })) L.push_back({0, "You are not raising any division"_t, "Design one and order it."_t, {{"view divisions", "Go to Divisions"_t}}});
    bool any = false; for (int t = 0; t < kPlayerTechs; ++t) any |= g.open(Tech(t));
    if (g.sides[g.player].researching.empty() && any) L.push_back({0, "You are not researching anything"_t, "Every week without a choice is lost."_t, {{"view research", "Go to Research"_t}}});
    if (f.t.no_truck > 3 || f.t.trucks_wanted > l.trucks * (1 - g.road_share())) L.push_back({1, "Not enough trucks"_t, f.t.no_truck > 3 ? put_in("{} wagons of cargo are waiting on the roads."_t, n0(f.t.no_truck)) : put_in("Supplying the divisions takes {} and there are {}. Less reaches them."_t, n0(f.t.trucks_wanted), n0(l.trucks * (1 - g.road_share()))), {{"view home", "Buy"_t}, {"view chain", "Assign them"_t}}});
    std::vector<int> cut; for (std::size_t e = 0; e < l.harm.size(); ++e) if (l.harm[e] > .15 && g.owns(map().edges[e].a, g.player) && g.owns(map().edges[e].b, g.player) && !g.in_works(Job::kMend, int(e))) cut.push_back(int(e));
    if (!cut.empty()) L.push_back({1, plural(long(cut.size()), "damaged line"_t, "damaged lines"_t), ename(cut[0]) + (cut.size() > 1 ? "…" : "") + ". The line gangs take weeks: a repair work fixes it in one."_t, {{put_in("edge {}", cut[0]), "See the railway"_t}, {"repairall", "Repair everything"_t}}});
    std::vector<int> broken; for (const Site& s : l.sites) if ((s.broken || s.harm > 0) && g.owns(s.zone, g.player) && !g.in_works(Job::kRepair, s.id)) broken.push_back(s.zone);
    if (!broken.empty()) L.push_back({1, plural(long(broken.size()), "damaged building"_t, "damaged buildings"_t), list(broken) + ".", {look(broken[0]), {"repairall", "Repair everything"_t}}});
    std::stable_sort(L.begin(), L.end(), [](auto& x, auto& y) { return x.level > y.level; });
    return L;
}

string App::rml_left() const {
    string h;
    static constexpr const char* step[] = {"Look at the production chain", "Build something", "Order a division", "Choose a research project", "End the week"};
    int n = 0; for (int i = 0; i < 5; ++i) n += (g_.tutorial >> i) & 1;
    if (n < 5 && !(g_.tutorial >> 8 & 1)) {
        h += put_in("<div class=\"steps\"><h3>First steps <small>{} of 5</small></h3>"_t, n);
        for (int i = 0; i < 5; ++i) { const bool ok = g_.tutorial >> i & 1; h += put_in("<div class=\"step{}\"><i class=\"ic\">{}</i><span>{}</span></div>", ok ? " ok" : "", ok ? "v" : " ", tr(step[i])); }
        h += link("hidesteps", "Hide"_t) + "</div>";
    }
    h += "<h2>What holds you back</h2>"_t;
    const auto L = notices(g_, f_, b_);
    if (L.empty()) h += "<p>Nothing serious. A good time to grow or attack.</p>"_t;
    for (const Notice& x : L) { h += put_in("<div class=\"notice n{}\"><div class=\"dot\"/><div class=\"body\"><h4>{}</h4><p>{}</p>", x.level, esc(x.title), esc(x.text)); for (auto& [a, t] : x.links) h += link(a, t); h += "</div></div>"; }
    return h;
}

// --- frame -------------------------------------------------------------------
string App::rml_header() const {
    auto chip = [&](Good g) {
        const Flow& b = b_[g]; const bool flow = is_bulk(g); const double d = flow ? b.in - b.out : b.in; const bool low = flow && d < 0 && b.have < -d * 3;
        return put_in("<div class=\"chip{}\" tip=\"{}: lo que tienes y lo que cambia cada semana\">{}<div><b>{}</b><small>{}{}</small></div></div>", low ? " low" : "", kGoodInfo[g].name, ic(good_icon(g), 0xffffff), amount(g, b.have), d > -.5 / kGoodInfo[g].scale ? "+" : "−", amount(g, std::abs(d)));
    };
    auto group = [&](string_view name, std::initializer_list<Good> l) { string h = put_in("<div class=\"group\"><div class=\"gname\">{}</div><div class=\"chips\">", upper(name)); for (Good g : l) if (g != kTanks || g_.mine(kTankTech) || b_[kTanks].have > .5) h += chip(g); return h + "</div></div>"; };
    return put_in("<div class=\"brand\"><b>{}</b><span>Week {} of {}, {}</span></div><div class=\"stock\">{}{}{}</div>{}"_t, game_title(), g_.week, kWeeks, date(g_.week),
                  group("Materials"_t, {kIron, kChem, kGrain, kCoal, kSteel}), group("Front"_t, {kAmmo, kFood}), group("Army"_t, {kRecruits, kRifles, kMg, kGuns, kTanks}), button("endweek", "End week"_t, "end"));
}
string App::rml_nav() const {
    string h; int i = 0;
    for (auto [v, k, n] : {std::tuple{View::kMap, "map", "Map"_t}, {View::kChain, "chain", "Chain"_t}, {View::kDivisions, "divisions", "Divisions"_t}, {View::kHome, "home", "Government"_t}, {View::kResearch, "research", "Research"_t}, {View::kReports, "reports", "Reports"_t}, {View::kHelp, "help", "How to play"_t}})
        h += put_in("<button class=\"{}\" a=\"view {}\" tip=\"Key {}\">{}</button>"_t, view_ == v ? "on" : "", k, ++i, upper(n));
    const Home& H = g_.home;
    auto stat = [&](char c, string_view tip, string v, bool bad) { return put_in("<button class=\"stat{}\" a=\"view home\" tip=\"{}\">{}<span>{}</span></button>", bad ? " low" : "", tip, ic(c, bad ? 0xffab9c : 0xcdd6de), v); };
    h += "<div class=\"grow\"/>" + stat('s', "Support of the people, from 0 to 100. It changes factory output, recruits and morale"_t, n0(H.support), H.support < 40) + stat('t', "Funds, and what you earn every week"_t, put_in("{} ({})", n0(H.funds), signed_n(g_.income())), H.funds < 3)
        + stat('y', "Workers your buildings ask for, and those you have"_t, put_in("{} of {}"_t, number(g_.jobs() * 100), number(g_.workers() * 100)), g_.labour() < .97) + stat('N', "Locomotives"_t, n0(std::floor(g_.log.engines)), f_.t.no_engine > 4 || g_.log.cold) + stat('3', "Trucks: those you have, against those needed to supply the divisions"_t, n0(g_.log.trucks), f_.t.no_truck > 3 || f_.t.trucks_wanted > g_.log.trucks * (1 - g_.road_share()));
    return h + put_in("<div class=\"score\"><b style=\"background-color: {};\">{}</b> points yours, {} for the enemy</div>"_t, hex(kSideColor[g_.player]), g_.points(g_.player), g_.points(other(g_.player)));
}
string App::rml_start() const {
    string h = put_in("<h1>{}</h1><div class=\"sub\">{}</div><p>Madrid, November 1936. Build factories, lay railways and raise divisions whose every rifle you can trace.</p>"_t, game_title(), "SPAIN 1936");
    if (saved_) h += put_in("<button class=\"big\" a=\"continue\">Continue the game<small>{}, week {}</small></button>"_t, side_info(saved_->player).name, saved_->week);
    h += put_in("<h2>{}</h2><div class=\"sides\">", saved_ ? "Or start another"_t : "Choose a side"_t);
    for (Side s : {kRepublic, kNational}) h += put_in("<button a=\"side {}\" class=\"{}\" style=\"{}\"><b>{}</b><span>{}</span></button>", int(s), start_side_ == s ? "on" : "", start_side_ == s ? "background-color: " + hex(kSideColor[s]) + ";" : "", side_info(s).name, s ? "Attacks Madrid. Safe industry, but longer lines."_t : "Defends Madrid. Industry close together and near the front."_t);
    h += "</div><div class=\"levels\">";
    for (int d = 0; d < 3; ++d) h += put_in("<button a=\"level {}\" class=\"{}\">{}</button>", d, start_dif_ == d ? "on" : "", std::array{"Easy"_t, "Normal"_t, "Hard"_t}[d]);
    return h + put_in("</div><button class=\"big{}\" a=\"new\">{}</button><div class=\"foot\">{}{}</div>", saved_ ? " second" : "", confirm_new_ ? "The saved game will be erased. Press again"_t : "Start"_t, link("atlas", "See the new map of Spain"_t) + link("lang", language() == Language::kEnglish ? "Español" : "English") + link("fullscreen", "Full screen (F11)"_t), link("exit", "Quit"_t));
}

// --- map: right panel and building bar ------------------------------------------
string App::rml_site(const Site& s) const {
    const BuildingInfo& i = kBuildingInfo[s.kind]; Output o;
    for (std::size_t j = 0; j < g_.log.sites.size() && j < f_.out.size(); ++j) if (g_.log.sites[j].id == s.id) o = f_.out[j];
    string t;
    if (s.broken) t = "<span class=\"bad\">Damaged: not working</span>"_t;
    else if (s.kind == kDepot) t = put_in("Serves {} of {} divisions"_t, std::count_if(f_.t.depot_of.begin(), f_.t.depot_of.end(), [&](auto& x) { return x.second == s.id; }), 5 * s.level);
    else if (s.kind == kTraining) t = plural(s.level, "division"_t, "divisions"_t) + " at a time"_t;
    else if (s.paused) t = "Stopped on your orders: its workers are free"_t;
    else if (s.kind == kArrivals) t = "Brings 4 iron, 2 chemicals, 5 coal and 1 steel a week, plus whatever you buy"_t;
    else if (s.kind == kRailShop) t = put_in("One locomotive every {} weeks"_t, dec(1 / std::max(.05, g_.capacity(s))));
    else if (s.kind == kFlak) t = "Protects this zone and its neighbours: drives off three raids out of four"_t;
    else if (o.good != kNoGood) t = put_in("Will make <b>{}</b> of {} {}"_t, amount(o.good, o.qty), amount(o.good, o.max), is_bulk(o.good) ? of(kGoodInfo[o.good].name) : string(kGoodInfo[o.good].unit));
    if (s.harm > 0) t += put_in(" <span class=\"bad\">{}% damaged</span>"_t, n0(s.harm * 100));
    if (o.missing != kNoGood) t += put_in(" <span class=\"bad\">Short of {}</span>"_t, lower(kGoodInfo[o.missing].name));
    if (o.full) t += " <span class=\"bad\">Stopped: the store is full and nobody takes it</span>"_t;
    string h = put_in("<div class=\"site\"><div class=\"tile\" style=\"background-color: {};\">{}</div><div class=\"body\"><h4>{}{}</h4><p>{}</p>", hex(s.broken ? 0x8b8b85 : site_color(s.kind, s.product)), ic(site_icon(s.kind), 0xffffff), i.name, i.fixed ? "" : put_in(" <small>level {}</small>"_t, s.level), t);
    if (s.kind == kArmsPlant) {
        h += put_in("<div class=\"choose\"><button a=\"product {} -1\" class=\"wide {}\" tip=\"Makes whatever delays the divisions you ordered the most\">Automatic: whatever is needed most</button>"_t, s.id, s.automatic ? "on" : "");
        for (Good g : {kRifles, kMg, kGuns, kTanks}) if (g != kTanks || g_.mine(kTankTech)) h += put_in("<button a=\"product {} {}\" class=\"{}\">{}<span>{}</span></button>", s.id, int(g), !s.automatic && s.product == g ? "on" : "", ic(good_icon(g), !s.automatic && s.product == g ? 0xffffff : kGoodInfo[g].color), kGoodInfo[g].name);
        h += "</div>";
    }
    const Work* w = nullptr; for (const Work& x : g_.log.works) if ((x.job == Job::kUpgrade || x.job == Job::kRepair) && x.target == s.id) w = &x;
    if (w) h += put_in("<p class=\"busy\">Under construction: {}</p>"_t, w->started ? weeks(w->left) : "waiting for steel"_t);
    else if (s.broken || s.harm > 0) h += button(put_in("repair {}", s.id), put_in("Repair<small>{}, {}</small>"_t, g_.repair_steel(s) ? put_in("{} steel"_t, g_.repair_steel(s)) : "free"_t, weeks(g_.build_weeks(1))), "b tall");
    else if (!i.fixed && s.level < 3) h += button(put_in("upgrade {}", s.id), put_in("Expand<small>{} steel, {}</small>"_t, i.steel + s.level, weeks(g_.build_weeks(1 + s.level))), "b tall");
    if (const double n = kBuildingInfo[s.kind].jobs * s.level * 100.; (n > 0 || s.kind == kOffice) && !s.broken) h += link(put_in("pause {}", s.id), s.paused ? "Open again"_t : n > 0 ? put_in("Stop ({} workers)"_t, number(n)) : "Stop"_t);
    return h + "</div></div>";
}
string App::rml_unit(const Unit& u) const {
    const bool on = marked_.count(u.id);
    return put_in("<div class=\"unit\"><button class=\"check {} {}\" {}><i class=\"ic\">{}</i></button><div class=\"body\"><button class=\"name\" a=\"unit {}\">{}</button>{}{}</div></div>", on ? "on" : "", u.ready ? "" : "off", u.ready ? put_in("a=\"mark {}\"", u.id) : "", on ? "v" : " ", u.id, esc(name_of(u.name)), (u.ready ? string() : string(" <small>has already acted</small>"_t)) + (u.stance == kHoldFast ? " <small>holds fast</small>"_t : u.stance == kElastic ? " <small>gives ground</small>"_t : "") + (u.care == kFirst ? " <small>first served</small>"_t : u.care == kSaving ? " <small>saves</small>"_t : ""), figures(u, g_.front(u.zone)));
}
string App::rml_edge() const {
    const EdgeInfo& e = map().edges[edge_]; const int n = g_.log.rail[edge_]; const double used = f_.t.used[edge_], cap = f_.capacity[edge_];
    std::array<double, kGoods> load{};
    for (const Shipment& s : f_.t.sent) for (std::size_t i = 1; i < s.path.size(); ++i) if (map().edge(s.path[i - 1], s.path[i]) == edge_) load[s.good] += s.qty;
    const Work* w = nullptr; for (const Work& x : g_.log.works) if (x.job == Job::kRail && x.target == edge_) w = &x;
    const bool stuck = f_.t.stuck[edge_] > 0, ours = g_.owns(e.a, g_.player) && g_.owns(e.b, g_.player);
    string h = put_in("<h2>{}</h2><p class=\"soft\">{}</p><div class=\"huge {}\"><b>{}</b><span>of {} wagons this week</span></div>{}<h3>What it carries</h3>{}"_t, ename(edge_), n ? put_in("Railway level {}."_t, n) : "There is only a road."_t, stuck ? "bad" : used / cap > .75 ? "warn" : "good", n0(used), n0(cap),
                      stuck ? put_in("<p class=\"alert\">{} wagons cannot get through.</p>"_t, n0(f_.t.stuck[edge_])) : "", goods(load));
    if (const double d = g_.log.harm[std::size_t(edge_)]; d > .02) {
        h += put_in("<p class=\"alert\">Partly cut: it loses {}% of its capacity.</p>"_t, n0(d * 100));
        const Incident* last = nullptr; for (const Incident& i : g_.incidents) if (i.edge == edge_ && !i.repelled) last = &i;
        if (last) h += link(put_in("incident {}", last->id), "See the report"_t);
        if (g_.in_works(Job::kMend, edge_)) h += "<p class=\"busy\">Repair under way.</p>"_t; else if (ours) h += button(put_in("mend {}", edge_), put_in("Repair the line<small>{}, {}</small>"_t, n ? "1 steel"_t : "free"_t, weeks(g_.build_weeks(1))), "b main tall");
    }
    if (w) h += put_in("<p class=\"busy\">Under construction: {}</p>"_t, w->started ? weeks(w->left) : "waiting for steel"_t);
    else if (n < 3 && ours) h += button(put_in("rail {}", edge_), put_in("{}<small>{} steel, {}</small>"_t, n ? "Expand railway"_t : "Lay railway"_t, 4 + n, weeks(g_.build_weeks(2 + e.river))), "b tall");
    else if (n >= 3) h += "<p class=\"soft\">It is already at its maximum.</p>"_t;
    if (e.river) h += "<p class=\"soft\">Crosses a river: takes one week more.</p>"_t;
    return h + "<p>" + link(put_in("go {}", e.a), "See "_t + string(zname(e.a))) + link(put_in("go {}", e.b), "See "_t + string(zname(e.b))) + "</p>";
}
string App::rml_zone() const {
    const ZoneInfo& z = map().zones[zone_]; const TerrainInfo& t = kTerrainInfo[z.terrain]; const auto here = g_.units_in(zone_); const bool own = g_.owns(zone_, g_.player);
    string h = put_in("<h2>{}</h2><p class=\"soft\">{}. {}{}. Trenches {}. {}.</p>"_t, z.name, side_info(g_.zones[zone_].owner).name, t.name, t.defence > 1 ? put_in(", +{}% when defending"_t, n0(t.defence * 100 - 100)) : "", int(g_.zones[zone_].trench), plural(z.value, "point"_t, "points"_t));
    if (zone_ == kMadrid) h += put_in("<p class=\"note\"><b>Lines of defence: {} of 3.</b> Madrid only falls when all three are broken. One is rebuilt every two weeks without losing another.</p>"_t, g_.madrid_lines);
    if (!own) {
        if (!seen(g_, zone_)) return h + "<p>It is far from the front: you do not know what is there.</p>"_t;
        if (here.empty()) h += "<p>Nobody can be seen defending.</p>"_t; else h += "<h3>Defenders seen</h3>"_t;
        for (int i : here) { const Unit& u = g_.units[i]; h += put_in("<div class=\"row\"><b>{}</b><span>{}, {} morale</span></div>"_t, esc(name_of(u.name)), u.men > 75 ? "at full strength"_t : u.men > 45 ? "with casualties"_t : "badly mauled"_t, u.morale > 65 ? "high"_t : u.morale > 40 ? "fair"_t : "low"_t); }
        if (!here.empty() || g_.zones[zone_].trench >= 1) h += "<p>" + button(put_in("bomb {}", zone_), "Bomb from the air<small>12 funds. −1 trench, −14 morale</small>"_t, "b tall", g_.home.struck == g_.week || g_.home.funds < 12) + "</p>";
        return h + (can_attack(zone_).empty() ? "<p>You have no neighbouring divisions that can attack this week.</p>"_t : button(put_in("attack {}", zone_), "Prepare attack"_t, "b main"));
    }
    string troops, industry;
    if (!here.empty()) {
        troops = "<h3>Divisions</h3>"_t;
        if (layer_ == Layer::kTroops) { const bool some = std::any_of(here.begin(), here.end(), [&](int i) { return marked_.count(g_.units[i].id) && g_.units[i].ready; }); troops += put_in("<p class=\"note\">{}</p>", some ? string("Press a <b class=\"good\">green</b> zone to move"_t) + (g_.front(zone_) ? " or a <b class=\"bad\">red</b> one to attack"_t : "") + "." : "Mark a division to give it orders."_t); }
        for (int i : here) troops += rml_unit(g_.units[i]);
    }
    industry = put_in("<h3>Buildings <small>{} of {} plots</small></h3>"_t, g_.slots_used(zone_), z.slots);
    bool any = false; for (const Site& s : g_.log.sites) if (s.zone == zone_) { industry += rml_site(s); any = true; }
    if (!any) industry += "<p class=\"soft\">Nothing built.</p>"_t;
    if (z.site != kNoGood) industry += put_in("<p class=\"soft\">{} Deposit or good land for {}.</p>"_t, ic(z.site), lower(kGoodInfo[z.site].name));
    industry += put_in("<p class=\"soft\">A recruiting office here would give {} recruits a week.</p><h3>Store</h3>"_t, amount(kRecruits, z.people * g_.effect(kDraft) * std::clamp(g_.home.support / 60, .4, 1.3)));
    std::array<double, kGoods> st{}; for (int g = 0; g < kGoods; ++g) st[g] = g_.stock(zone_, Good(g));
    industry += goods(st) + "<h3>Railways</h3>"_t;
    for (const Neighbour& n : map().next[zone_]) if (g_.owns(n.zone, g_.player)) industry += put_in("<div class=\"row\"><button class=\"name\" a=\"edge {}\">{}</button><span>{}</span></div>", n.edge, zname(n.zone), g_.log.rail[n.edge] ? put_in("{} of {}"_t, n0(f_.t.used[n.edge]), n0(f_.capacity[n.edge])) : "road only"_t);
    return h + (layer_ == Layer::kTroops ? troops + industry : industry + troops);
}
string App::rml_right() const {
    if (edge_ >= 0) return rml_edge();
    if (zone_ >= 0) return rml_zone();
    auto key = [](std::uint32_t c, string_view t, string_view extra = "") { return put_in("<div class=\"key\"><div class=\"sw\" style=\"background-color: {}{};\"/><span>{}</span></div>", hex(c), extra, t); };
    string h = layer_ == Layer::kSupply
        ? "<h2>Supply</h2><p>Each number shows what will travel along that line this week and what fits. Press a zone to see its buildings, or a line to expand it.</p>"_t + key(0x24513f, "Room to spare"_t) + key(0xdf9a17, "Almost full"_t) + key(0xcf3327, "Full: some cargo does not fit"_t) + key(0xcf3327, "Zone with no depot nearby"_t, "4d")
        : "<h2>Troops</h2><p>Press one of your zones and then another: green to move, red to attack.</p>"_t + "<h3>The unit cards</h3><p>The sign in the frame is the arm: crossed lines, infantry; one diagonal, cavalry; dot, artillery. Khaki fill: militia.</p>"_t +
          "<p>Above it, the size (X brigade, XX division); beside it, the number. \"×4\" means four units on one card.</p>"_t +
          "<p>The figures are the men and the days of ammunition left if it does not fight: \"d\" means days. Amber is low; red is trouble.</p>"_t +
          "<p>For the enemy, only what is known is shown.</p>"_t;
    std::array<double, kGoods> q{}; for (int g = 0; g < kGoods; ++g) q[g] = b_[g].have;
    return h + "<h3>All you have in your territory</h3>"_t + goods(q);
}
string App::rml_works() const {
    const auto& W = g_.log.works; const int crews = g_.crews(); string h = "<div class=\"crews\">";
    for (int i = 0; i < crews; ++i) {
        if (i >= int(W.size())) { h += "<div class=\"crew free\"><b>Free crew</b><span>Choose below what to build</span></div>"_t; continue; }
        const Work& w = W[std::size_t(i)]; string s;
        if (w.started) s = weeks(w.left);
        else if (g_.stock(w.zone, kSteel) >= w.steel - .05) s = "starts this week"_t;
        else { double way = g_.stock(w.zone, kSteel); for (const Shipment& x : f_.t.sent) if (x.good == kSteel && x.why == kWorks && x.path.back() == w.zone) way += x.qty; s = way >= w.steel - .1 ? string("steel on its way"_t) : put_in("steel needed: {}"_t, n0(w.steel)); }
        h += put_in("<div class=\"crew\" tip=\"{}\"><b>{}</b><span>{}</span><button class=\"no\" a=\"cancel {}\"><i class=\"ic\">x</i></button></div>", esc(w.name), esc(w.name), s, w.id);
    }
    if (int(W.size()) > crews) h += put_in("<div class=\"crew free\"><b>+{} waiting</b><button class=\"no\" a=\"cancel {}\"><i class=\"ic\">x</i></button></div>"_t, W.size() - std::size_t(crews), W.back().id);
    h += "</div><div class=\"palette\">";
    for (int k = 0; k < kBuildings; ++k) {
        const BuildingInfo& b = kBuildingInfo[k]; if (b.fixed) continue;
        const bool on = tool_ == k, off = b.tech != kNoTech && !g_.mine(b.tech);
        h += put_in("<button class=\"{}{}\" {} tip=\"{}: {}{}\">{}<span>{}</span><small>{}</small></button>", on ? "on" : "", off ? " off" : "", off ? "" : put_in("a=\"tool {}\"", k), b.name, b.help, off ? " It must be researched first."_t : "", ic(site_icon(Building(k)), on ? 0xffffff : site_color(Building(k), kNoGood)), short_name(k), b.steel ? put_in("{} steel"_t, b.steel) : "free"_t);
    }
    h += put_in("<button class=\"{}\" a=\"tool {}\" tip=\"Railway: joins two neighbouring zones. Press one and then the other.\">{}<span>Railway</span><small>4 steel</small></button></div>"_t, tool_ == kRailTool ? "on" : "", kRailTool, ic('r', tool_ == kRailTool ? 0xffffff : 0x24513f));
    if (tool_ >= 0) h += put_in("<div class=\"hint\"><b>{}</b> {} {}</div>", tool_ == kRailTool ? (from_ >= 0 ? put_in("From {}: press the neighbouring zone."_t, zname(from_)) : string("Press the zone where the railway starts."_t)) : put_in("{}: press a green zone."_t, kBuildingInfo[tool_].name), tool_ == kRailTool ? "" : kBuildingInfo[tool_].help, link("tool -1", "Cancel (Esc)"_t));
    return h;
}

// --- production chain -------------------------------------------------------------
string App::rml_chain() const {
    std::array<double, kGoods> ordered{};
    for (const Raising& r : g_.log.raising) if (r.drill < 0) for (const GoodAmount& a : r.need) ordered[a.good] += a.qty - total(r.got[a.good]);
    static constexpr const char* use[] = {"foundries", "ammunition", "food", "weapons, ammunition and works", "divisions", "divisions and cities", "new divisions and losses", "new divisions and losses", "new divisions", "new divisions", "new divisions", "foundries and trains"};
    auto card = [&](Good g) {
        const Flow& b = b_[g]; const Shortage& s = f_.t.missing[g]; const bool flow = is_bulk(g); const double mx = std::max({b.in, b.out, 1.});
        bool waiting = false; for (std::size_t i = 0; i < g_.log.sites.size(); ++i) waiting |= g_.works_here(g_.log.sites[i]) && f_.out[i].missing == g;
        string t; const char* c = "good";
        if (flow) {
            const double d = b.in - b.out;
            if (s.blocked > s.qty * .5 && s.qty > 2) t = "There is some, but it cannot arrive: railway full"_t, c = "bad";
            else if (d < -1) { const bool ok = b.have / -d > 4; t = ok ? "You use more than you make, but have reserves"_t : put_in("Short by {} a week"_t, n0(-d)); c = ok ? "warn" : "bad"; }
            else if (waiting) t = "Just enough: a factory is waiting"_t, c = "warn";
            else t = d > mx * .5 ? "More than enough"_t : "Balanced"_t;
        } else if (const double x = std::max(0., ordered[g] - b.have); x > .05) { t = put_in("Short by {} for what you ordered{}"_t, amount(g, x), b.in > 0 ? ": " + weeks(long(std::ceil(x / b.in))) : ""); c = b.in > 0 ? "warn" : "bad"; }
        else t = "Covered"_t;
        string h = put_in("<div class=\"card {}\" id=\"card-{}\"><div class=\"top\">{}<h3>{}</h3><b>{}</b></div><p class=\"state\">{}</p>", c, int(g), ic(g), kGoodInfo[g].name, amount(g, b.have), t);
        if (flow) h += put_in("<div class=\"flow\"><span>In^flow</span><em>{}</em></div><div class=\"flow\"><span>Used</span><em>{}</em></div>"_t, n0(b.in), n0(b.out));
        else h += put_in("<p class=\"soft\">{}</p>", b.in > 0 ? put_in("You make {} a week."_t, amount(g, b.in)) : g == kRecruits ? "Nobody is recruiting."_t : "Nobody makes it now."_t);
        h += "<div class=\"makers\">";
        for (std::size_t i = 0; i < g_.log.sites.size(); ++i) {
            const Site& x = g_.log.sites[i]; const Output& o = f_.out[i];
            if (x.kind != maker(g) || (x.kind == kArmsPlant && x.product != g) || !g_.owns(x.zone, g_.player)) continue;
            const bool up = g_.in_works(Job::kUpgrade, x.id) || g_.in_works(Job::kRepair, x.id);
            h += put_in("<div class=\"maker\"><button class=\"name\" a=\"go {}\">{}</button><span>{}</span>{}</div>", x.zone, zname(x.zone), x.broken ? "damaged"_t : o.active ? amount(g, o.qty) + (o.missing != kNoGood || o.full ? " at "_t + amount(g, o.max) : "") : "", up ? "<small>under construction</small>"_t : x.broken ? button(put_in("repair {}", x.id), "Repair"_t, "mini") : x.level < 3 ? button(put_in("upgrade {}", x.id), "Expand"_t, "mini") : "<small>max.</small>"_t);
            if (o.missing != kNoGood || o.full) h += put_in("<p class=\"bad\">{}</p>", o.full ? "store full"_t : "short of "_t + lower(kGoodInfo[o.missing].name));
        }
        if (g >= kRifles && g <= kTanks) for (const Site& x : g_.log.sites) if (x.kind == kArmsPlant && g_.works_here(x) && x.product != g) h += put_in("<div class=\"maker\"><span class=\"grow\">{}: {}</span>{}</div>", zname(x.zone), lower(kGoodInfo[x.product].name), button(put_in("product {} {}", x.id, int(g)), "Switch to this"_t, "mini"));
        return h + put_in("</div><div class=\"bottom\"><small>For {}</small>{}</div></div>"_t, tr(use[g]), link(put_in("tool {}", int(maker(g))), "Build"_t));
    };
    auto col = [&](string_view n, std::initializer_list<Good> l) { string h = put_in("<div class=\"col\"><h2>{}</h2>", n); for (Good g : l) if (g != kTanks || g_.mine(kTankTech)) h += card(g); return h + "</div>"; };
    string h = "<div class=\"title\"><h1>Production chain</h1><p>From left to right: what you extract, what you make with it and who it is for. Red is what holds you back.</p></div><div class=\"chain\"><canvas id=\"links\"/>"_t
        + col("Extract"_t, {kIron, kCoal, kChem, kGrain}) + col("Smelt"_t, {kSteel}) + col("Make"_t, {kAmmo, kFood}) + col("Arm"_t, {kRifles, kMg, kGuns, kTanks}) + col("People"_t, {kRecruits}) + "</div><h2>If the trains cannot carry it all, first goes…</h2><div class=\"order\">"_t;
    static constexpr const char* what[4][2] = {{"The front", "Ammunition, food and replacements"}, {"New divisions", "Recruits and weapons to the centres"}, {"The factories", "Raw materials"}, {"The cities", "Food for the people"}};
    for (int i = 0; i < kPriorities; ++i) h += put_in("<div class=\"prio\"><b class=\"num\">{}</b><div><b>{}</b><span>{}</span></div>{}</div>", i + 1, tr(what[g_.log.order[i]][0]), tr(what[g_.log.order[i]][1]), i ? button(put_in("first {}", i), "Move up"_t) : "");
    return h + put_in("</div><p class=\"soft\">Steel for construction always goes first, and what you sell abroad always goes last. Your {} locomotives move {} of cargo per section a week; you now use {}.</p>"_t, n0(std::floor(g_.log.engines)), n0(f_.t.work_max), n0(f_.t.work))
        + put_in("<h2>Trucks</h2><p>You have {}. They carry cargo along the roads and supplies from depots to divisions. A few break down every week.</p><div class=\"opts trucks\">"_t, n0(g_.log.trucks))
        + button("trucks 0", "<b>Most to the divisions</b><small>Three quarters for supplying divisions</small>"_t, g_.log.truck_share == 0 ? "opt on" : "opt") + button("trucks 1", "<b>Half and half</b><small>Fine for most situations</small>"_t, g_.log.truck_share == 1 ? "opt on" : "opt") + button("trucks 2", "<b>Most to the roads</b><small>Three quarters for road cargo</small>"_t, g_.log.truck_share == 2 ? "opt on" : "opt")
        + put_in("</div><p class=\"soft\">Supplying divisions takes {} and has {}. The roads use {} of cargo per section and could move {}.</p>"_t, n0(f_.t.trucks_wanted), n0(g_.log.trucks * (1 - g_.road_share())), n0(f_.t.road), n0(f_.t.road_max));
}

// --- divisions ---------------------------------------------------------------------
string App::rml_divisions() const {
    const auto& S = g_.sides[g_.player]; std::vector<const Site*> centres; for (const Site& s : g_.log.sites) if (s.kind == kTraining && g_.works_here(s)) centres.push_back(&s);
    string h = "<div class=\"title\"><h1>Divisions</h1><p>You order one, trains bring it people and weapons, it trains and joins the map. You will always know where everything came from.</p></div><h2>Being raised</h2>"_t;
    if (g_.log.raising.empty()) h += "<p>None. Design one below and order it.</p>"_t;
    for (const Raising& r : g_.log.raising) {
        h += put_in("<div class=\"panel\"><div class=\"top\"><h3>{}</h3><span>{}, in {}</span>{}</div>{}<div class=\"supplies\">"_t, name_of(r.name), esc(name_of(r.design)), zname(r.zone), link(put_in("drop {}", r.id), "Cancel"_t), r.drill >= 0 ? put_in("<p class=\"busy\">Complete. {}</p>"_t, r.drill > 0 ? "In training: "_t + weeks(r.drill) + "." : "Ready: waiting for room in the zone."_t) : "");
        for (const GoodAmount& a : r.need) {
            const double q = total(r.got[a.good]); string from;
            if (a.good >= kRecruits) { Lots l = r.got[a.good]; std::stable_sort(l.begin(), l.end(), [](auto& x, auto& y) { return x.qty > y.qty; }); for (const Lot& x : l) from += put_in("<span><b>{}</b> {}</span>", amount(a.good, x.qty), g_.origin_name(x.from)); }
            h += put_in("<div class=\"supply\"><div class=\"flow\">{}<span>{}</span><em>{} of {}</em></div><div class=\"from\">{}</div></div>"_t, ic(a.good), kGoodInfo[a.good].name, amount(a.good, q), amount(a.good, a.qty), from);
        }
        h += "</div></div>";
    }
    // designer
    const Mix m = draft_.mix(); const MixStats d = stats(m); const bool blocked = g_.blocked(g_.player, m);
    h += "<div class=\"two\"><div class=\"grow\"><h2>Design</h2><div class=\"tabs\">"_t;
    for (std::size_t i = 0; i < S.designs.size(); ++i) h += button(put_in("design {}", i), esc(name_of(S.designs[i].name)), int(i) == design_ ? "b on" : "b");
    h += button("design -1", "New"_t, design_ < 0 ? "b on" : "b") + put_in("</div><div class=\"field\"><span>Name</span><input type=\"text\" id=\"dname\" maxlength=\"28\" value=\"{}\"/></div><div class=\"regs\">"_t, esc(name_of(draft_.name)));
    auto slot = [&](Battalion v, string_view where) {
        string s = put_in("<select class=\"{}\" slot=\"{}\"><option value=\"-1\"{}>(empty)</option>"_t, v == kEmpty ? "" : "full", where, v == kEmpty ? " selected" : "");
        for (int b = 0; b < kBattalions; ++b) { const bool off = kBattalionInfo[b].tech != kNoTech && !g_.mine(kBattalionInfo[b].tech); s += put_in("<option value=\"{}\"{}{}>{}{}</option>", b, v == b ? " selected" : "", off ? " disabled" : "", kBattalionInfo[b].name, off ? " (not researched)"_t : ""); }
        return s + "</select>";
    };
    for (std::size_t r = 0; r < draft_.regiments.size(); ++r) { h += put_in("<div class=\"reg\"><h4>Regiment {}</h4>"_t, r + 1); for (std::size_t i = 0; i < 4; ++i) h += slot(draft_.regiments[r][i], put_in("{} {}", r, i)); if (draft_.regiments.size() > 1) h += link(put_in("delreg {}", r), "Remove"_t); h += "</div>"; }
    h += "<div class=\"reg\"><h4>Support</h4>"_t; for (std::size_t i = 0; i < 3; ++i) h += slot(draft_.support[i], put_in("-1 {}", i));
    h += "</div></div>" + (draft_.regiments.size() < 3 ? button("addreg", "Add regiment"_t) : string()) + "</div><div class=\"panel result\"><h2>What it will do</h2>"_t;
    auto meter = [&](string_view n, double v) { return put_in("<div class=\"flow wide\"><span>{}</span><em>{}</em></div>", n, n0(v)); };
    h += meter("Attack"_t, d.attack) + meter("Defence"_t, d.defence) + meter("Ammunition use"_t, d.ammo);
    string advice;
    if (d.size) {
        if (!m.count(kArtillery) && !m.count(kTankBn)) advice += " Without artillery or tanks it will struggle to take positions."_t;
        if (!m.count(kInfantry) && !m.count(kMilitia)) advice += " Without infantry it can hardly hold ground."_t;
        if (m.count(kMgBn) >= 3) advice += " Very good in defence, of little use in attack."_t;
        if (m.count(kArtillery) >= 2 && m.count(kInfantry) >= 5) advice += " Good for breaking the front."_t;
        if (advice.empty()) advice = " Fit for any task."_t;
        advice = put_in("<p>It moves {} zones a week.{}</p>"_t, d.speed, advice);
    }
    h += advice + "<h3>Needs</h3>"_t;
    for (const GoodAmount& a : needs(m)) { const double lack = a.qty - b_[a.good].have; h += put_in("<div class=\"need\">{}<b>{}</b> {} <small class=\"{}\">{}</small></div>", ic(a.good), amount(a.good, a.qty), lower(kGoodInfo[a.good].name), lack > .05 ? "bad" : "", lack > .05 ? put_in("you have {}{}"_t, amount(a.good, b_[a.good].have), b_[a.good].in > 0 ? ", " + plural(long(std::ceil(lack / b_[a.good].in)), "more week"_t, "more weeks"_t) : " and nobody makes it"_t) : "plenty"_t); }
    if (centres.size() > 1) { h += "<div class=\"field\"><span>Centre</span>"_t; for (const Site* s : centres) h += button(put_in("centre {}", s->zone), zname(s->zone), s->zone == design_zone_ ? "b on" : "b"); h += "</div>"; }
    h += "<div class=\"actions\">" + button("raise", "Order"_t, "b main", blocked || !d.size || centres.empty()) + button("savedesign", "Save design"_t, "b", !d.size) + "</div>";
    if (blocked) { string miss; for (auto [b, c] : m) if (kBattalionInfo[b].tech != kNoTech && !g_.mine(kBattalionInfo[b].tech)) miss += (miss.empty() ? "" : ", ") + string(kBattalionInfo[b].name); h += put_in("<p class=\"alert\">Not researched yet: {}.</p>"_t, miss); }
    else if (centres.empty()) h += "<p class=\"alert\">You have no training centre.</p>"_t;
    h += "</div></div>";
    // table
    std::vector<const Unit*> U; for (const Unit& u : g_.units) if (u.side == g_.player) U.push_back(&u);
    std::stable_sort(U.begin(), U.end(), [](auto a, auto b) { return int(health(*a)) > int(health(*b)); });
    h += put_in("<h2>All your divisions ({})</h2><div class=\"table\"><div class=\"tr th\"><span class=\"c0\">Division</span><span class=\"c1\">Zone</span><span class=\"c2\">Men</span><span class=\"c2\">Ammunition</span><span class=\"c2\">Food</span><span class=\"c3\">Morale</span><span class=\"c1\">Supplied by</span></div>"_t, U.size());
    for (const Unit* u : U) {
        const auto it = f_.t.depot_of.find(u->id); const int dep = it == f_.t.depot_of.end() ? int(kDepotFar) : it->second; string from = dep == kDepotFull ? "<b class=\"bad\">depot full</b>"_t : "<b class=\"bad\">nobody</b>"_t;
        for (const Site& s : f_.sites) if (s.id == dep) from = "Depot at "_t + string(zname(s.zone));
        h += put_in("<div class=\"tr\" a=\"unit {}\"><span class=\"c0\"><span class=\"dot {}\"/>{}</span><span class=\"c1\">{}</span>", u->id, css(health(*u)), esc(name_of(u->name)), zname(u->zone));
        h += put_in("<span class=\"c2\">{}</span><span class=\"c2\">{}</span><span class=\"c2\">{}</span><span class=\"c3\">{}</span>", men_now(*u), marked(u->ammo, 25, 50, days_of(quiet_days(*u, g_.front(u->zone))) + " d"), marked(u->food, 20, 40, days_of(food_days(*u)) + " d"), marked(u->morale, 35, 55, morale_word(u->morale)));
        h += put_in("<span class=\"c1\">{}</span></div>", from);
    }
    h += "</div><h2>The pieces</h2><div class=\"pieces\">"_t;
    for (const BattalionInfo& b : kBattalionInfo) {
        string k; for (const GoodAmount& a : b.needs) if (a.good != kNoGood) k += (k.empty() ? "" : ", ") + amount(a.good, a.qty) + " " + lower(kGoodInfo[a.good].name);
        h += put_in("<div class=\"piece{}\"><h4>{}</h4><p>{}</p><small>Attack {}, defence {}, ammunition {}. {}.</small></div>"_t, b.tech != kNoTech && !g_.mine(b.tech) ? " shut" : "", b.name, b.help, dec(b.attack), dec(b.defence), dec(b.ammo), k);
    }
    return h + "</div>";
}

// --- the home front ------------------------------------------------------------------
static string effects_text(const Effects& e) {
    string s; auto add = [&](double v, string t) { if (v) s += (s.empty() ? "" : ", ") + put_in("{} {}", signed_n(v), t); };
    add(e.support, "support"_t); add(e.funds, "funds"_t); add(e.food, "food"_t); add(e.steel, "steel"_t); add(e.ammo, "ammunition"_t); add(e.coal, "coal"_t); add(e.recruits * 100, "recruits"_t); add(e.rifles * 100, "rifles"_t);
    add(e.engines, std::abs(e.engines) == 1 ? "locomotive"_t : "locomotives"_t); add(e.morale, "troop morale"_t); add(e.wounded * 100, "wounded"_t);
    return s.empty() ? "No effect"_t : s;
}
void App::show_dilemma() {
    const Dilemma& d = kDilemmas[std::size_t(g_.home.dilemma)]; string h = put_in("<h2>{}</h2><p>{}</p><div class=\"answers\">", d.title, d.text);
    for (std::size_t i = 0; i < d.choice.size(); ++i) { const bool poor = !g_.can_choose(int(i)); h += button(put_in("choose {}", i), put_in("<b>{}</b><small>{}{}</small>", d.choice[i].name, effects_text(d.choice[i].effect), poor ? ". You cannot pay for it"_t : ""), "answer", poor); }
    open_dialog(h + "</div><p class=\"soft\">If you end the week without deciding, the last option is taken.</p>"_t + link("close", "Think about it later"_t));
}
string App::rml_home() const {
    const Home& H = g_.home; const double target = g_.support_target();
    string h = "<div class=\"title\"><h1>Government</h1><p>The people who work, eat and enlist. Without them there are no factories and no divisions.</p></div>"_t;
    if (H.dilemma >= 0) h += put_in("<div class=\"panel\"><div class=\"top\"><h3>{}</h3><span>Waiting for your decision</span>{}</div></div>"_t, kDilemmas[std::size_t(H.dilemma)].title, button("dilemma", "Decide^button"_t, "b main"));
    h += put_in("<div class=\"trio\"><div class=\"panel\"><h3>Support of the people</h3><div class=\"huge {}\"><b>{}</b><span>moving towards {}</span></div>"_t, H.support < 30 ? "bad" : H.support < 45 ? "warn" : "good", n0(H.support), n0(target));
    bool base = true; for (const Part& p : g_.support_parts()) h += put_in("<div class=\"row\"><span>{}</span><b class=\"{}\">{}</b></div>", p.text, p.value < 0 ? "bad" : "", std::exchange(base, false) ? n0(p.value) : signed_n(p.value));
    h += put_in("<p class=\"soft\">With this support, factories and morale run at {}% and {}% of the usual recruits enlist.</p></div>"_t, n0(g_.zeal() * 100), n0(std::clamp(H.support / 60, .4, 1.3) * 100));
    h += put_in("<div class=\"panel\"><h3>Workers</h3><div class=\"huge {}\"><b>{}</b><span>for {} jobs</span></div>"_t, g_.labour() < .85 ? "bad" : g_.labour() < .97 ? "warn" : "good", number(g_.workers() * 100), number(g_.jobs() * 100));
    std::vector<std::pair<double, string>> J; for (int k = 0; k < kBuildings; ++k) { double n = 0; for (const Site& s : g_.log.sites) if (s.kind == k && g_.works_here(s)) n += kBuildingInfo[k].jobs * s.level; if (n > 0) J.push_back({n, string(kBuildingInfo[k].name)}); }
    std::stable_sort(J.begin(), J.end(), [](auto& a, auto& b) { return a.first > b.first; });
    for (std::size_t i = 0; i < J.size() && i < 5; ++i) h += put_in("<div class=\"row\"><span>{}</span><b>{}</b></div>", J[i].second, number(J[i].first * 100));
    h += put_in("<p class=\"soft\">{} Out of every ten recruits, three leave a job. You can stop any building from its zone.</p></div>"_t, g_.labour() < 1 ? put_in("Not enough people: everything runs at {}%."_t, n0(g_.labour() * 100)) : "There are enough people for everything."_t);
    h += put_in("<div class=\"panel\"><h3>Funds</h3><div class=\"huge {}\"><b>{}</b><span>{} a week</span></div><div class=\"row\"><span>What the cities eat</span><b class=\"{}\">{} %</b></div><div class=\"row\"><span>Wounded waiting</span><b>{}</b></div><div class=\"row\"><span>Locomotives</span><b>{}</b></div>"_t, H.funds < 5 ? "warn" : "good", n0(H.funds), signed_n(g_.income()), H.fed < .95 ? "bad" : "", n0(H.fed * 100), number(g_.log.wounded * 100), dec(g_.log.engines));
    h += "<p class=\"soft\">Funds grow with the zones you hold, with support and with what you sell abroad.</p></div></div><h2>Laws</h2><p class=\"soft\">Each one can be changed every three weeks.</p><div class=\"laws\">"_t;
    for (int l = 0; l < kLaws; ++l) {
        const LawInfo& x = kLawInfo[l]; const int wait = H.changed[l] ? 3 - (g_.week - H.changed[l]) : 0;
        h += put_in("<div class=\"law\"><h3>{}</h3><p>{}{}</p><div class=\"opts\">", x.name, x.help, wait > 0 ? put_in(" <span class=\"busy\">Fixed for {} more.</span>"_t, weeks(wait)) : "");
        for (int o = 0; o < 3; ++o) { const LawOption& y = x.option[std::size_t(o)]; const bool on = H.law[l] == o; h += button(put_in("law {} {}", l, o), put_in("<b>{}</b><small>{}{}</small>", y.name, y.help, y.support ? put_in(". {} support"_t, signed_n(y.support)) : ""), on ? "opt on" : "opt", wait > 0 && !on); }
        h += "</div></div>";
    }
    h += put_in("</div><div class=\"two\"><div class=\"grow\"><h2>Buy abroad</h2><p class=\"soft\">By sea it takes 4 weeks and one order in five is lost. Over the border it costs half as much again, takes 2 and almost never fails.{}</p><div class=\"table\">"_t, g_.gate_open() ? "" : " <b class=\"bad\">Your arrivals station is not working: orders are waiting.</b>"_t);
    for (std::size_t i = 0; i < kMarket.size(); ++i) {
        const MarketItem& m = kMarket[i]; const int n = int(i); auto b = [&](bool border) { const double p = g_.price(n, border); return button(put_in("buy {} {}", n, border ? 1 : 0), put_in("{}: {}", border ? "Border"_t : "Sea"_t, n0(p)), "mini", H.funds < p || H.orders.size() >= 8); };
        h += put_in("<div class=\"tr\"><span class=\"c0\">{}{}</span><span class=\"c1\">{}</span><span>{} {}</span></div>", m.good == kNoGood ? ic(n == kEngineItem ? 'N' : '3', 0x24513f) : ic(m.good), " " + string(m.name), m.good == kNoGood ? n0(m.qty) : amount(m.good, m.qty) + (is_bulk(m.good) ? " wagons"_t : ""), b(false), b(true));
    }
    h += "</div>"; if (!H.orders.empty()) h += "<h3>On the way</h3>"_t;
    for (const Purchase& p : H.orders) h += put_in("<div class=\"row\"><b>{}</b><span>by {}, {}</span></div>"_t, kMarket[std::size_t(p.item)].name, p.border ? "land"_t : "sea"_t, p.left > 0 ? weeks(p.left) : "waiting for the station"_t);
    h += "</div><div class=\"grow\"><h2>Sell abroad</h2><p class=\"soft\">Trains take it to the arrivals station when they have room.</p><div class=\"table\">"_t;
    static constexpr double price[] = {.5, .8, .4};
    for (Good g : {kIron, kChem, kGrain}) { h += put_in("<div class=\"tr\"><span class=\"c0\">{} {}</span><span class=\"c1\">you have {}</span><span>"_t, ic(g), kGoodInfo[g].name, n0(b_[g].have)); for (int n = 0; n < 3; ++n) h += button(put_in("export {} {}", int(g), n), n ? put_in("{} for {}"_t, n * 6, dec(n * 6 * price[g])) : "Nothing"_t, H.exports[g] == n ? "mini on" : "mini") + " "; h += "</span></div>"; }
    h += "</div><h2>Operations</h2><div class=\"table\">"_t;
    h += "<div class=\"tr\"><span class=\"c0\"><b>Network of informers</b> Four weeks seeing every enemy division</span>"_t + (H.spies_until > g_.week ? put_in("<span>{}</span>", weeks(H.spies_until - g_.week)) : button("spies", "5 funds"_t, "mini", H.funds < 5)) + "</div>";
    h += "<div class=\"tr\"><span class=\"c0\"><b>Sabotage</b> Two times out of three, burns a third of their ammunition and a quarter of their food</span>"_t + button("sabotage", "10 funds"_t, "mini", H.funds < 10) + "</div>";
    h += "<div class=\"tr\"><span class=\"c0\"><b>Air strike</b> Softens a zone before you attack it. Order it on the map by pressing the zone</span><span>12 funds</span></div>"_t;
    return h + "</div></div></div>";
}

string App::rml_research() const {
    const auto& S = g_.sides[g_.player]; string h = "<div class=\"title\"><h1>Research</h1><p>12 points a week. You can follow one or two at a time; two share the points. Each one opens the next.</p></div><div class=\"tree\">"_t;
    for (string_view branch : {"Transport"_t, "Industry"_t, "Fire"_t, "Troops^branch"_t}) {
        h += put_in("<div class=\"branch\"><h2>{}</h2>", branch); bool first = true;
        for (int t = 0; t < kPlayerTechs; ++t) {
            const TechInfo& x = kPlayerTech[t]; if (x.branch != branch) continue;
            const bool have = g_.mine(Tech(t)), open = g_.open(Tech(t)), on = std::find(S.researching.begin(), S.researching.end(), t) != S.researching.end(); const double p = S.progress[t], left = x.cost - p;
            const string note = have ? "Done"_t : on ? put_in("Under way: {}. Press to stop"_t, weeks(long(std::ceil(left / (12. / double(S.researching.size())))))) : open ? weeks(long(std::ceil(left / 12))) + ". Press to start"_t : "First: "_t + string(kPlayerTech[x.before].name);
            if (!first) h += "<div class=\"wire\"/>"; first = false;
            h += put_in("<button class=\"tech {}\" {}><b>{}</b><span>{}</span><small>{}</small></button>", have ? "have" : on ? "on" : open ? "" : "shut", open ? put_in("a=\"tech {}\"", t) : "", x.name, x.help, note);
        }
        h += "</div>";
    }
    return h + "</div>";
}
// --- reports: what happened, where, and what it cost ----------------------------------
static string line_name(const Game& g, int e) { return (g.log.rail[std::size_t(e)] ? "the railway "_t : "the road "_t) + ename(e); }
string App::incident_title(const Incident& i) const {
    const string z(zname(i.zone)), what = i.building == kNoBuilding ? "" : string(kBuildingInfo[i.building].name);
    switch (i.kind) {
        case Kind::kRaidSite: return put_in("Air raid on {}: {}"_t, z, what);
        case Kind::kRaidLine: return "Air raid on "_t + line_name(g_, i.edge);
        case Kind::kBreakdown: return put_in("Breakdown in {}: {}"_t, z, what);
        case Kind::kRiot: return put_in("Riots in {}: {}"_t, z, what);
        case Kind::kStrike: return "Our aircraft bomb "_t + z;
        default: return (i.ours ? i.won ? i.line ? "We break a line in "_t : "We take "_t : "The attack fails at "_t : i.won ? i.line ? "We lose a line in "_t : "We lose "_t : "We hold "_t) + z;
    }
}
string App::incident_brief(const Incident& i) const {
    if (i.repelled) return put_in("Driven off. Aircraft shot down: {}"_t, i.downed);
    string s; auto add = [&](double v, const string& t) { if (v >= .5) s += (s.empty() ? "" : ", ") + number(v) + " " + t; };
    for (const Loss& l : i.loss) {
        if (l.what == Loss::kEngines) add(l.qty, l.qty < 1.5 ? "locomotive"_t : "locomotives"_t);
        if (l.what == Loss::kTrucks) add(l.qty, "trucks"_t);
        if (l.what == Loss::kCargo || l.what == Loss::kStore) add(l.qty * kGoodInfo[l.good].scale, of(kGoodInfo[l.good].name));
        if (l.what == Loss::kDead) add(l.qty, "dead"_t);
    }
    double us = 0, them = 0; for (const Toll& t : i.toll) (t.ours ? us : them) += t.men;
    if (i.kind == Kind::kBattle && us < 1 && them < 1) return "No fight: nobody was defending it"_t;
    if (i.kind == Kind::kBattle) return put_in("Your losses: {}. Theirs: {}"_t, number(us), number(them));
    if (them >= 1) add(them, "enemy casualties"_t);
    return s.empty() ? "No equipment lost"_t : "Lost: "_t + s;
}
string App::rml_toll(const std::vector<Toll>& T) const {
    if (T.empty()) return "";
    string h = "<div class=\"table toll\"><div class=\"tr th\"><span class=\"c0\">Division</span><span class=\"c2\">Losses</span><span class=\"c2\">Rifles</span><span class=\"c2\">MGs</span><span class=\"c2\">Guns</span><span class=\"c2\">Tanks</span></div>"_t;
    for (bool ours : {true, false}) for (const Toll& t : T) if (t.ours == ours) {
        h += put_in("<div class=\"tr\"><span class=\"c0\"><span class=\"dot\" style=\"background-color: {};\"/>{}</span><span class=\"c2\">{}</span>", hex(kSideColor[ours ? g_.player : other(g_.player)]), esc(name_of(t.name)), number(t.men));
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
        where = put_in("Week {}. At kilometre {} of {}, between {} and {}."_t, i.week, n0(std::max(1., km * i.at)), n0(km), zname(e.a), zname(e.b));
        const double harm = g_.log.harm[std::size_t(i.edge)]; const bool ours = g_.owns(e.a, g_.player) && g_.owns(e.b, g_.player);
        if (!i.repelled) {
            now = put_in("<div class=\"row\"><span>Capacity before the raid</span><b>{} wagons</b></div><div class=\"row\"><span>Capacity after it</span><b class=\"bad\">{} wagons</b></div><div class=\"row\"><span>Capacity now</span><b>{} wagons</b></div>"_t, n0(i.before), n0(i.after), n0(g_.edge_capacity(i.edge)));
            if (harm > .02 && ours && !g_.in_works(Job::kMend, i.edge)) acts = button(put_in("mend {}", i.edge), put_in("Repair ({}, {})"_t, g_.log.rail[std::size_t(i.edge)] ? "1 steel"_t : "free"_t, weeks(g_.build_weeks(1))), "b main");
            now += harm <= .02 ? "<p class=\"good\">It is repaired.</p>"_t : g_.in_works(Job::kMend, i.edge) ? "<p class=\"busy\">Repair under way.</p>"_t : "<p class=\"soft\">Without a repair work, the line gangs recover 20% every week.</p>"_t;
        }
    } else {
        where = put_in("Week {}, in {}."_t, i.week, zname(i.zone));
        if (const Site* s = g_.site(i.site); s && !i.repelled) {
            const double harm = s->broken ? 1 : s->harm;
            now = put_in("<div class=\"row\"><span>{}</span><b class=\"{}\">{}</b></div>", kBuildingInfo[s->kind].name, harm > 0 ? "bad" : "good", s->broken ? "out of action"_t : harm > 0 ? put_in("runs at {}%"_t, n0(100 - harm * 100)) : "fully working"_t);
            if (harm > 0 && g_.owns(s->zone, g_.player)) { if (g_.in_works(Job::kRepair, s->id)) now += "<p class=\"busy\">Repair under way.</p>"_t; else acts = button(put_in("repair {}", s->id), put_in("Repair ({}, {})"_t, g_.repair_steel(*s) ? put_in("{} steel"_t, g_.repair_steel(*s)) : "free"_t, weeks(g_.build_weeks(1))), "b main"); }
        }
    }
    string h = put_in("<h2>{}</h2><p class=\"soft\">{}</p><div class=\"two\"><div class=\"grow\"><div class=\"insetbox\"><canvas id=\"inset\"/></div></div><div class=\"grow\">", incident_title(i), where), rows;
    auto row = [&](char c, std::uint32_t color, const string& name, const string& v) { rows += put_in("<div class=\"row\"><span class=\"what\">{} {}</span><b>{}</b></div>", ic(c, color), name, v); };
    if (i.planes) row('5', 0x44515c, i.ours ? "Aircraft sent"_t : "Attacking aircraft"_t, to_string(i.planes));
    if (i.planes) row('O', 0x5a4a7a, "Aircraft shot down"_t, to_string(i.downed));
    for (const Loss& l : i.loss) if (l.good == kNoGood || l.qty * kGoodInfo[l.good].scale >= .5) switch (l.what) {
        case Loss::kEngines: row('N', 0x24513f, "Locomotives destroyed"_t, n0(l.qty)); break;
        case Loss::kTrucks: row('3', 0x24513f, "Trucks destroyed"_t, n0(l.qty)); break;
        case Loss::kTrack: row('r', 0x5b4b3c, g_.log.rail[std::size_t(std::max(0, i.edge))] ? "Track torn up"_t : "Road surface destroyed"_t, put_in("{} m", n0(l.qty))); break;
        case Loss::kCargo: row(good_icon(l.good), kGoodInfo[l.good].color, "Cargo lost: "_t + lower(kGoodInfo[l.good].name), amount(l.good, l.qty)); break;
        case Loss::kStore: row(good_icon(l.good), kGoodInfo[l.good].color, "Burnt in the store: "_t + lower(kGoodInfo[l.good].name), amount(l.good, l.qty)); break;
        case Loss::kDead: row('4', 0x44515c, "Dead"_t, n0(l.qty)); break;
        case Loss::kHurt: row('K', 0xb23a55, "Wounded"_t, n0(l.qty)); break;
        default: break;
    }
    if (i.repelled) h += "<p class=\"good\">Anti-aircraft fire drove it off. There was no damage.</p>"_t;
    if (i.kind == Kind::kBattle) h += put_in("<p>{} a {}% chance to win.</p>"_t, i.ours ? "You had"_t : "The enemy had"_t, n0(i.chance * 100));
    if (!rows.empty()) h += "<h3>What happened</h3>"_t + rows;
    if (!now.empty()) h += "<h3>How things stand</h3>"_t + now;
    h += "</div></div>" + (i.toll.empty() ? "" : "<h3>Losses by division</h3>"_t + rml_toll(i.toll));
    open_dialog(h + "<div class=\"actions\">" + acts + button(put_in("spot {}", id), "See on the map"_t) + (report_ ? button("weekly", "Back to the weekly report"_t) : string()) + button("close", "Close"_t) + "</div>", true); redraw("inset");
}
string App::rml_reports() const {
    string h = "<div class=\"title\"><h1>Reports</h1><p>Everything that has happened, where, and what it cost. Press one to see the full report.</p></div>"_t; int week = -1;
    if (g_.incidents.empty()) h += "<p>There is nothing to report yet.</p>"_t;
    for (auto i = g_.incidents.rbegin(); i != g_.incidents.rend(); ++i) {
        if (i->week != week) { h += (week < 0 ? "" : "</div>") + put_in("<h2>Week {} <small>{}</small></h2><div class=\"table\">"_t, i->week, date(i->week)); week = i->week; }
        const bool good = i->repelled || i->kind == Kind::kStrike || (i->kind == Kind::kBattle && i->won == i->ours);
        h += put_in("<div class=\"tr\" a=\"incident {}\"><span class=\"c0\"><span class=\"dot {}\"/>{}</span><span class=\"c0 soft\">{}</span></div>", i->id, good ? "good" : "bad", esc(incident_title(*i)), esc(incident_brief(*i)));
    }
    return h + (week < 0 ? "" : "</div>");
}
string App::rml_help() const {
    string h = put_in("<div class=\"title\"><h1>How to play</h1><p>{}</p></div>"_t, g_.player == kRepublic ? "Hold Madrid for 26 weeks and lose as little ground as possible."_t : "Take Madrid within 26 weeks or control the zones around it."_t); int i = 0;
    for (auto [t, p] : {std::pair{"Extract and make"_t, "Iron for steel. Steel and chemicals for ammunition. Grain for food. Steel for weapons."_t}, {"Move it"_t, "Everything finds the best route by itself, but each railway has a limit. If one turns red, expand it or lay another. Roads carry 5 wagons."_t},
                        {"Share it out"_t, "A division only gets ammunition, food and replacements if a depot is two zones away or closer."_t}, {"Raise divisions"_t, "You design and order, and the training centre gathers recruits from the towns and weapons from your factories."_t}, {"Fight"_t, "In the Troops layer, choose divisions and press a zone. Before attacking you choose a plan and see the odds and the reasons."_t}, {"Look after the home front"_t, "Cities eat, work and enlist. If you lose their support they produce less, they protest, and in the end the war is over."_t}, {"Decide"_t, "Laws, purchases, sales, orders for each division and problems that turn up on their own. Everything has a price."_t}})
        h += put_in("<div class=\"lesson\"><b>{}</b><div><h3>{}</h3><p>{}</p></div></div>", ++i, t, p);
    h += "<h2>What matters most</h2><div class=\"table narrow\">"_t;
    for (auto [a, b] : {std::pair{"Division without ammunition"_t, "Fights at 45%"_t}, {"Locomotives"_t, "Each moves 25 wagons along one section of railway a week. They burn coal"_t}, {"Air raids"_t, "They put a building out of action until you repair it"_t}, {"Without food"_t, "Loses 12 morale a week and gets no replacements"_t}, {"Each trench level"_t, "+14% for the defender"_t}, {"Madrid"_t, "Double defence and three lines to break one by one"_t}, {"Zone lost"_t, "You lose what was stored there and its buildings are damaged"_t}, {"Zone taken"_t, "Some ammunition and food, and you can build in it"_t}}) h += put_in("<div class=\"tr\"><span class=\"c1\"><b>{}</b></span><span class=\"c0\">{}</span></div>", a, b);
    h += "</div><h2>Keys</h2><div class=\"table narrow\">"_t;
    for (auto [a, b] : {std::pair{"1–7"_t, "Change screen"_t}, {"Tab"_t, "Switch between Supply and Troops"_t}, {"Enter"_t, "End the week or close a message"_t}, {"Esc"_t, "Cancel or close"_t}, {"+ −"_t, "Zoom the map in and out"_t}, {"F11", "Full screen"_t}}) h += put_in("<div class=\"tr\"><span class=\"c1\"><b>{}</b></span><span class=\"c0\">{}</span></div>", a, b);
    return h + "</div><p class=\"soft\">Figures, divisions and the places of factories and mines are simplified and are not historical data.</p>"_t + button("menu", "Back to the start"_t);
}

// --- dialogs -------------------------------------------------------------------------
string App::rml_battle(const Battle& b, bool ours) const {
    const string n(zname(b.zone)); string t;
    if (b.line) t = put_in("{} a line in Madrid. {} {}"_t, ours ? "You have broken"_t : "The enemy breaks"_t, b.line == 1 ? "Left:^one"_t : "Left:"_t, b.line);
    else t = ours ? (b.won ? "You have taken "_t + n : "The attack on "_t + n + " has failed"_t) : (b.won ? "The enemy takes "_t + n : n + " holds off an attack"_t);
    string h = put_in("<div class=\"battle {}\"><h3>{}</h3><p>Your losses: {}. Enemy losses: {}. {} a {}% chance to win.</p>"_t, b.won == ours ? "good" : "bad", t, number(double(ours ? b.attacker_losses : b.defender_losses)), number(double(ours ? b.defender_losses : b.attacker_losses)), ours ? "You had"_t : "The enemy had"_t, n0(b.chance * 100));
    if (!b.destroyed.empty()) { h += "<p>Destroyed: "_t; for (std::size_t i = 0; i < b.destroyed.size(); ++i) h += (i ? ", " : "") + esc(name_of(b.destroyed[i])); h += ".</p>"; }
    return h + "</div>";
}
void App::show_attack() {
    const auto C = can_attack(target_); std::vector<int> A; for (int i : C) if (attackers_.count(g_.units[i].id)) A.push_back(i);
    string h = put_in("<h2>Attack on {}</h2><div class=\"two\"><div class=\"grow\"><h3>Who goes</h3>"_t, zname(target_));
    for (int i : C) { const Unit& u = g_.units[i]; const bool on = attackers_.count(u.id), off = !on && A.size() >= 5; h += put_in("<div class=\"pick\"><button class=\"check {} {}\" {}><i class=\"ic\">{}</i></button><div class=\"grow\"><b>{}</b><small>from {}, ammunition for {} if it does not fight, morale {}</small></div><span class=\"dot {}\"/></div>"_t, on ? "on" : "", off ? "off" : "", off ? "" : put_in("a=\"pick {}\"", u.id), on ? "v" : " ", esc(name_of(u.name)), zname(u.zone), days(quiet_days(u, g_.front(u.zone))), morale_word(u.morale), css(health(u))); }
    h += put_in("<div class=\"pick\"><button class=\"check {}\" a=\"keep\"><i class=\"ic\">{}</i></button><span class=\"grow\">If you win, leave no zone of the front empty</span></div></div><div class=\"grow\">"_t, keep_front_ ? "on" : "", keep_front_ ? "v" : " ");
    h += "<h3>How</h3><div class=\"opts\">"_t;
    for (auto [p, t, tip] : {std::tuple{kPlainAttack, "Normal"_t, "No advantages and no costs"_t}, {kBarrage, "With artillery"_t, "Your guns hit 60% harder. You use almost twice the ammunition"_t}, {kNightAttack, "At night"_t, "Two trenches fewer and no river penalty. You attack 12% worse"_t}}) h += button(put_in("plan {}", int(p)), put_in("<b>{}</b><small>{}</small>", t, tip), plan_ == p ? "opt on" : "opt");
    h += "</div>";
    if (A.empty()) h += "<p>Mark at least one division.</p>"_t;
    else { std::vector<Factor> F; const Odds o = g_.odds(A, target_, &F, plan_); const int p = int(std::floor(o.chance * 100 + .5)); h += put_in("<div class=\"huge {}\"><b>{} %</b><span>to win</span></div><h3>Why</h3>{}"_t, p >= 65 ? "good" : p >= 45 ? "warn" : "bad", p, factors(F)); }
    open_dialog(h + "</div></div><div class=\"actions\">" + button("fight", "Attack^verb"_t, "b main", A.empty()) + button("close", "Leave it"_t) + "</div>", true);
}
void App::show_report() {
    report_ = true;
    std::array<double, kGoods> moved{}; for (const Shipment& s : g_.last.sent) moved[s.good] += s.qty;
    string h = "<h2>Weekly report</h2><h3>Transported</h3>"_t + goods(moved, true), miss;
    for (int g = 0; g < kGoods; ++g) if (g_.last.missing[g].qty > 2) miss += (miss.empty() ? "" : ", ") + lower(kGoodInfo[g].name) + " " + amount(Good(g), g_.last.missing[g].qty);
    if (!miss.empty()) h += put_in("<p class=\"alert\">Not everything arrived: {}.</p>"_t, miss);
    if (g_.battles.empty()) h += "<h3>Front</h3><p>The enemy has not attacked.</p>"_t;
    std::vector<int> fights; string raids;                 // reports of this week, to open them from here
    for (const Incident& i : g_.incidents) if (i.week == g_.week - 1) {
        if (i.kind == Kind::kBattle) { if (!i.ours) fights.push_back(i.id); continue; }
        if (i.kind != Kind::kStrike) raids += put_in("<div class=\"battle {}\"><h3>{}</h3><p>{}</p>{}{}</div>", i.repelled ? "good" : "bad", esc(incident_title(i)), esc(incident_brief(i)), link(put_in("incident {}", i.id), "See the report"_t), link(put_in("spot {}", i.id), "See on the map"_t));
    }
    for (std::size_t j = 0; j < g_.battles.size(); ++j) { h += rml_battle(g_.battles[j], false); if (fights.size() == g_.battles.size()) h += link(put_in("incident {}", fights[j]), "Losses by division"_t); }
    if (!raids.empty()) h += "<h3>Raids and breakdowns</h3>"_t + raids;
    if (!g_.news.empty()) { h += "<h3>News</h3>"_t; for (const string& n : g_.news) h += put_in("<div class=\"news\">{}</div>", esc(n)); }
    open_dialog(h + "<div class=\"actions\">" + button("close", "Continue"_t, "b main") + "</div>", true);
}
void App::show_end() {
    long rails = 0; for (int n : g_.log.rail) rails += n;
    open_dialog(put_in("<h1>{}</h1><p>{}</p><p>Week {}. {} points for you and {} for the enemy. You have {} and {}.</p><div class=\"actions\">{}{}</div>"_t, g_.over->winner == g_.player ? "You have won"_t : "You have lost"_t, g_.over->text, g_.week, g_.points(g_.player), g_.points(other(g_.player)), plural(long(g_.log.sites.size()), "building"_t, "buildings"_t), plural(rails, "section of railway"_t, "sections of railway"_t), button("menu", "Play again"_t, "b main"), button("close", "See the map"_t)));
}
void App::show_unit(int id) {
    const int i = g_.unit_index(id); if (i < 0 || g_.units[i].side != g_.player) return;
    const Unit& u = g_.units[i]; const MixStats d = stats(u.mix); string mix; for (auto [b, c] : u.mix) mix += (mix.empty() ? "" : ", ") + put_in("{} {}", c, lower(kBattalionInfo[b].name));
    string h = put_in("<h2>{}</h2><p class=\"soft\">In {}. {}. Attack {}, defence {}.</p>{}<h3>Where it comes from</h3>"_t, esc(name_of(u.name)), zname(u.zone), mix, n0(d.attack), n0(d.defence), figures(u, g_.front(u.zone)));
    h = h.substr(0, h.size() - string_view("<h3>Where it comes from</h3>"_t).size()) + "<h3>If it is attacked</h3><div class=\"opts\">"_t;
    for (auto [s, t, tip] : {std::tuple{kNormalStance, "Normal defence"_t, "Withdraws if it loses"_t}, {kHoldFast, "Hold at all costs"_t, "+15% defence, but 30% more casualties"_t}, {kElastic, "Give ground"_t, "−15% defence, 40% fewer casualties and less morale lost when withdrawing"_t}}) h += button(put_in("orders {} {} {}", u.id, int(s), int(u.care)), put_in("<b>{}</b><small>{}</small>", t, tip), u.stance == s ? "opt on" : "opt");
    h += "</div><h3>Supply</h3><div class=\"opts\">"_t;
    for (auto [c, t, tip] : {std::tuple{kFirst, "First served"_t, "Takes a place at the depot and is served before the others"_t}, {kNormalCare, "Normal"_t, "Those at the front first"_t}, {kSaving, "Save"_t, "Uses 40% less and fights 10% worse. Served last"_t}}) h += button(put_in("orders {} {} {}", u.id, int(u.stance), int(c)), put_in("<b>{}</b><small>{}</small>", t, tip), u.care == c ? "opt on" : "opt");
    h += "</div><h3>Where it comes from</h3>"_t;
    if (!u.from) h += "<p>It existed at the start or came from outside the map.</p>"_t;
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
    h += "<h3>History</h3>"_t; for (const Event& e : u.history) h += put_in("<div class=\"past\"><b>Week {}</b> {}</div>"_t, e.week, esc(e.text));
    open_dialog(h + "<div class=\"actions\">" + button(put_in("gotroops {}", u.zone), "See on the map"_t, "b main") + button("close", "Close"_t) + "</div>", true);
}
}  // namespace syl
