// Random legal and illegal orders, weekly invariants, and damaged saves.
//   fuzz [games] [seed]
#include "../src/sim/game.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <string>
#if defined(__unix__)
#include <sys/wait.h>
#include <unistd.h>
#endif
using namespace syl;

struct Found { int count = 0; std::string first; };
static std::map<std::string, Found> found;                  // one entry per kind of violation
static std::string context;
static void violation(const std::string& what, const std::string& detail = {}) {
    Found& f = found[what]; if (!f.count++) f.first = context + (detail.empty() ? "" : " " + detail);
}
#define CHECK(x) do { if (!(x)) violation(std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": " #x); } while (0)

static std::mt19937 rnd;
static int pick(int n) { return n > 0 ? int(rnd() % unsigned(n)) : 0; }

static void invariants(const Game& g) {
    for (const Unit& u : g.units) {
        CHECK(u.men >= 0 && u.men <= 100); CHECK(u.ammo >= 0 && u.ammo <= 100);
        CHECK(u.food >= 0 && u.food <= 100); CHECK(u.morale >= 0 && u.morale <= 100);
        CHECK(u.xp >= 0 && u.xp <= 4);
        CHECK(u.zone >= 0 && u.zone < kZones && g.owns(u.zone, u.side));
    }
    for (int z = 0; z < kZones; ++z) {
        CHECK(g.stacked(z) <= kStack); CHECK(g.zones[z].trench >= 0 && g.zones[z].trench <= 5);
        for (const Lots& l : g.log.stock[z]) for (const Lot& x : l) CHECK(x.qty >= 0 && std::isfinite(x.qty));
    }
    for (const SideState& S : g.sides) { for (double v : S.stock) CHECK(v >= -1e-9); CHECK(S.recruits >= -1e-9); CHECK(S.works >= -1e-9); }
    for (const Raising& r : g.log.raising) for (const GoodAmount& a : r.need) { CHECK(total(r.got[a.good]) <= a.qty + 1e-6); }
    for (const Site& s : g.log.sites) { CHECK(s.level >= 1 && s.level <= 3); }
    for (int v : g.log.rail) CHECK(v >= 0 && v <= 3);
    CHECK(g.log.wounded >= 0); CHECK(g.madrid_lines >= 0 && g.madrid_lines <= 3);
    CHECK(g.home.support >= 0 && g.home.support <= 100); CHECK(g.home.funds >= 0); CHECK(g.log.engines >= 0);
    CHECK(g.home.fed >= 0 && g.home.fed <= 1); CHECK(g.home.orders.size() <= 8);
}
static void after_week(const Game& g) {
    for (std::size_t e = 0; e < g.last.used.size(); ++e) CHECK(g.last.used[e] <= g.edge_capacity(int(e)) / std::max(.05, 1 - g.log.harm[e]) + 1e-6);  // a raid may have cut it afterwards
    CHECK(g.last.work <= g.last.work_max + 1e-6);
    std::map<int, int> served;
    for (auto [unit, depot] : g.last.depot_of) if (depot > 0) ++served[depot];
    for (auto [id, n] : served) { const Site* s = g.site(id); CHECK(s && s->kind == kDepot && n <= 5 * s->level); }
}

// A refused order must leave the game exactly as it was.
template <class F> static void refused(Game& g, const char* what, F order) {
    const std::string before = save(g);
    if (order() || save(g) != before) violation(std::string("illegal order had an effect: ") + what);
}

static Template random_design(const Game& g) {
    if (pick(2)) return g.sides[g.player].designs[pick(int(g.sides[g.player].designs.size()))];
    Template t; t.name = "azar"; t.regiments.resize(1 + pick(3));
    for (auto& r : t.regiments) for (Battalion& b : r) b = Battalion(pick(kBattalions + 1) - 1);
    for (Battalion& b : t.support) b = Battalion(pick(kBattalions + 1) - 1);
    return t;
}

static void order(Game& g) {
    const Side p = g.player;
    const int z = pick(kZones), z2 = pick(kZones), wrong = pick(2) ? -pick(5) : g.log.last_id + 1 + pick(100);
    const int some_site = g.log.sites.empty() ? 0 : g.log.sites[pick(int(g.log.sites.size()))].id;
    switch (pick(24)) {
        case 0: {                                                   // move: legal or not
            if (g.units.empty() || g.over) break;
            const int i = pick(int(g.units.size()));
            if (g.units[i].side != p) { refused(g, "move of an enemy division", [&] { return g.move(i, z); }); break; }
            const auto r = g.reach(g.units[i]);
            if (!r.empty() && pick(3)) CHECK(g.move(i, r[pick(int(r.size()))]));
            else if (std::find(r.begin(), r.end(), z) == r.end()) refused(g, "move out of reach", [&] { return g.move(i, z); });
            break;
        }
        case 1: {                                                   // legal attack
            if (g.over || g.owns(z, p)) break;
            std::vector<int> at;
            for (std::size_t i = 0; i < g.units.size() && at.size() < 5; ++i) { const Unit& u = g.units[i]; if (u.side == p && u.ready && map().edge(u.zone, z) >= 0 && pick(4)) at.push_back(int(i)); }
            if (!at.empty()) g.attack(at, z, pick(2), Plan(pick(kPlans)));
            break;
        }
        case 2: {                                                   // illegal attack, tried on a copy
            if (g.units.empty() || g.over) break;
            const int i = pick(int(g.units.size())); const Unit& u = g.units[i];
            if (u.side != p) break;
            const char* why = g.owns(z, p) ? "attack on own zone" : map().edge(u.zone, z) < 0 ? "attack on a zone that is not a neighbour" : !u.ready ? "attack by a division that already acted" : nullptr;
            if (!why) break;
            Game h = g; h.attack({i}, z, false, Plan(pick(kPlans + 4) - 2));
            if (save(h) != save(g)) violation(std::string("illegal order had an effect: ") + why);
            break;
        }
        case 3: { const Building k = Building(pick(kBuildings)); if (g.can_build(k, z)) CHECK(g.build(k, z)); else refused(g, "build", [&] { return g.build(k, z) != nullptr; }); break; }
        case 4: if (pick(3)) g.upgrade(some_site); else refused(g, "upgrade wrong id", [&] { return g.upgrade(wrong) != nullptr; }); break;
        case 5: if (pick(3)) g.repair(some_site); else refused(g, "repair wrong id", [&] { return g.repair(wrong) != nullptr; }); break;
        case 6: {
            const auto& n = map().next[z]; const int b = pick(2) ? n[pick(int(n.size()))].zone : z2;
            if (map().edge(z, b) < 0 || !g.owns(z, p) || !g.owns(b, p)) refused(g, "lay_rail", [&] { return g.lay_rail(z, b) != nullptr; }); else g.lay_rail(z, b);
            break;
        }
        case 7: {                                                   // cancel a work, twice
            const int id = g.log.works.empty() || !pick(4) ? wrong : g.log.works[pick(int(g.log.works.size()))].id;
            g.cancel_work(id);
            refused(g, "double cancel_work", [&] { g.cancel_work(id); return false; });
            break;
        }
        case 8: {                                                   // raise, anywhere
            const Template t = random_design(g);
            if (!t.mix().n || g.blocked(p, t.mix())) refused(g, "raise blocked design", [&] { return g.raise(t, z); });
            else if (!g.owns(z, p)) { Game h = g; if (h.raise(t, z)) violation("illegal order had an effect: raise in enemy zone"); }
            else if (g.log.raising.size() < 4) g.raise(t, z);
            for (const Site& s : g.log.sites) if (s.kind == kTraining && g.works_here(s) && g.log.raising.size() < 3) { g.raise(g.sides[p].designs[pick(3)], s.zone); break; }
            break;
        }
        case 9: {
            const int id = g.log.raising.empty() || !pick(4) ? wrong : g.log.raising[pick(int(g.log.raising.size()))].id;
            g.cancel_raising(id);
            refused(g, "double cancel_raising", [&] { g.cancel_raising(id); return false; });
            break;
        }
        case 10: {
            const Good good = Good(pick(kGoods + 1) - 1); const Site* s = g.site(some_site);
            if (!s || s->kind != kArmsPlant || good < kRifles || (good == kTanks && !g.mine(kTankTech))) refused(g, "set_product", [&] { g.set_product(some_site, good); return false; });
            else g.set_product(some_site, good);
            refused(g, "set_product wrong id", [&] { g.set_product(wrong, good); return false; });
            break;
        }
        case 11: {                                                  // research only what the tree allows
            auto& R = g.sides[p].researching; const Tech t = Tech(pick(kPlayerTechs));
            if (g.open(t) && R.size() < 2 && std::find(R.begin(), R.end(), t) == R.end()) R.push_back(t);
            break;
        }
        case 12: std::swap(g.log.order[pick(kPriorities)], g.log.order[pick(kPriorities)]); break;
        case 13: {
            const int l = pick(kLaws + 3) - 1, o = pick(6) - 2;
            const bool legal = !g.over && l >= 0 && l < kLaws && o >= 0 && o <= 2 && g.home.law[std::size_t(l)] != o && (!g.home.changed[std::size_t(l)] || g.week - g.home.changed[std::size_t(l)] >= 3);
            if (legal) CHECK(g.set_law(Law(l), o)); else refused(g, "set_law", [&] { return g.set_law(Law(l), o); });
            break;
        }
        case 14: {
            const int item = pick(int(kMarket.size()) + 4) - 2; const bool border = pick(2);
            const bool legal = !g.over && item >= 0 && item < int(kMarket.size()) && g.home.orders.size() < 8 && g.home.funds >= g.price(item, border);
            if (legal) CHECK(g.buy(item, border)); else refused(g, "buy", [&] { return g.buy(item, border); });
            break;
        }
        case 15: {
            const Good good = Good(pick(kGoods + 4) - 2); const int lots = pick(6) - 2;
            if (g.over || good < kIron || good > kGrain || lots < 0 || lots > 2) refused(g, "set_export", [&] { g.set_export(good, lots); return false; });
            else g.set_export(good, lots);
            break;
        }
        case 23: {
            const int e = pick(int(map().edges.size()) + 2) - 1; if (!g.mend(e)) refused(g, "mend", [&] { return g.mend(e) != nullptr; });
            const int share = pick(5) - 1; if (g.over || share < 0 || share > 2) refused(g, "truck share", [&] { return g.set_truck_share(share); }); else CHECK(g.set_truck_share(share));
            if (pick(6) == 0) g.repair_all();
            break;
        }
        case 16: {
            const int o = pick(7) - 2, d = g.home.dilemma;
            const bool legal = g.can_choose(o); if (g.over || d < 0) CHECK(!legal);
            if (legal) { g.choose(o); CHECK(g.home.dilemma == -1); } else refused(g, "choose", [&] { g.choose(o); return false; });
            break;
        }
        case 17: if (!g.over && g.home.funds >= 10 && !pick(3)) CHECK(g.sabotage()); else if (g.over || g.home.funds < 10) refused(g, "sabotage", [&] { return g.sabotage(); }); break;
        case 18: if (!g.over && g.home.funds >= 5 && g.home.spies_until <= g.week) CHECK(g.hire_spies()); else refused(g, "hire_spies", [&] { return g.hire_spies(); }); break;
        case 19: {
            const int at = pick(kZones + 6) - 3;
            if (!g.over && at >= 0 && at < kZones && !g.owns(at, p) && g.home.funds >= 12 && g.home.struck != g.week) CHECK(g.bomb(at));
            else refused(g, "bomb", [&] { return g.bomb(at); });
            break;
        }
        case 20: {
            const bool on = !pick(3); const Site* s = g.site(some_site);
            if (!g.over && s && g.owns(s->zone, p) && (kBuildingInfo[s->kind].jobs || s->kind == kOffice)) CHECK(g.set_paused(some_site, on)); else refused(g, "set_paused", [&] { return g.set_paused(some_site, on); });
            refused(g, "set_paused wrong id", [&] { return g.set_paused(wrong, on); });
            break;
        }
        case 21: {
            const int id = pick(g.last_unit + 6) - 3, i = g.unit_index(id);
            const Stance st = Stance(pick(kStances + 4) - 2); const Care c = Care(pick(kCares + 4) - 2);
            if (!g.over && i >= 0 && g.units[std::size_t(i)].side == p && st >= 0 && st < kStances && c >= 0 && c < kCares) g.set_orders(id, st, c);
            else refused(g, "set_orders", [&] { g.set_orders(id, st, c); return false; });
            break;
        }
        default: if (!pick(3) && !g.over) g.ai_military(p); break;
    }
}

// --- damaged saves ----------------------------------------------------------
static int loads = 0, accepted = 0, broken_children = 0;
static std::string hex_of(const std::string& s) { return "len " + std::to_string(s.size()); }

static void damaged(const std::string& bytes, const std::string& how) {
    ++loads;
#if defined(__unix__)
    std::fflush(stdout); std::fflush(stderr);
    int fd[2]; if (pipe(fd)) return;
    const pid_t pid = fork();
    if (pid == 0) {
        close(fd[0]); dup2(fd[1], 2); dup2(fd[1], 1); alarm(3);
        Game h; const bool ok = load(h, bytes);
        if (ok) h.end_week();
        _exit(ok ? 10 : 0);
    }
    close(fd[1]);
    std::string err; char buf[4096];
    for (ssize_t n; (n = read(fd[0], buf, sizeof buf)) > 0;) if (err.size() < 200000) err.append(buf, std::size_t(n));
    close(fd[0]);
    int st = 0; waitpid(pid, &st, 0);
    if (WIFEXITED(st) && WEXITSTATUS(st) == 10) ++accepted;
    bool bad = false;
    for (std::size_t at = 0; (at = err.find("runtime error: ", at)) != std::string::npos; ++at) {
        const std::size_t a = err.rfind('\n', at), from = a == std::string::npos ? 0 : a + 1;
        std::string where = err.substr(from, at - from);                 // file:line:col:
        std::string msg = err.substr(at + 15, err.find('\n', at) - at - 15);
        violation("damaged save, UBSan at " + where, how + " " + msg); bad = true;
    }
    if (const auto at = err.find("ERROR: AddressSanitizer: "); at != std::string::npos) {
        std::string kind = err.substr(at + 25, err.find(' ', at + 25) - at - 25), where;
        for (const char* key : {"/src/sim/", "src/sim/"}) if (const auto s = err.find(key, at); s != std::string::npos) { where = err.substr(s, err.find('\n', s) - s); break; }
        violation("damaged save, ASan " + kind + " at " + where, how); bad = true;
    }
    if (WIFSIGNALED(st)) { violation(WTERMSIG(st) == SIGALRM ? "damaged save: end_week() hangs (>3 s)" : "damaged save: killed by signal " + std::to_string(WTERMSIG(st)), how); bad = true; }
    else if (!bad && WIFEXITED(st) && WEXITSTATUS(st) != 0 && WEXITSTATUS(st) != 10) { violation("damaged save: child exit " + std::to_string(WEXITSTATUS(st)), how); bad = true; }
    broken_children += bad;
#else
    Game h; if (load(h, bytes)) { ++accepted; h.end_week(); }
#endif
}

static void damage(const Game& g, int flips, int cuts) {
    const std::string s = save(g);
    for (int i = 0; i < cuts; ++i) {
        const std::size_t n = std::size_t(pick(int(s.size())));
        Game h; if (load(h, std::string_view(s).substr(0, n))) violation("load() accepted a truncated save", hex_of(s) + " cut to " + std::to_string(n));
        damaged(s.substr(0, n), "cut " + std::to_string(n));
    }
    for (int i = 0; i < flips; ++i) {
        std::string t = s, how = "week " + std::to_string(g.week) + " flips";
        for (int k = 1 + (pick(3) ? 0 : pick(6)); k > 0; --k) {
            const int at = pick(int(t.size())), bit = pick(8);
            t[std::size_t(at)] = char(t[std::size_t(at)] ^ (1 << bit)); how += " " + std::to_string(at) + "." + std::to_string(bit);
        }
        damaged(t, how);
    }
}

int main(int argc, char** argv) {
    const int games = argc > 1 ? std::atoi(argv[1]) : 6;
    const std::uint32_t seed = argc > 2 ? std::uint32_t(std::atoi(argv[2])) : 1;
    int weeks = 0;
    for (int n = 0; n < games; ++n) {
        rnd.seed(seed + std::uint32_t(n) * 7919);
        Game g(n % 2 ? kNational : kRepublic, (n / 2) % 3, seed + std::uint32_t(n));
        while (!g.over) {
            context = "[game " + std::to_string(n) + " week " + std::to_string(g.week) + "]";
            for (int i = 30 + pick(30); i > 0; --i) order(g);
            invariants(g);
            if (!g.over) { g.forecast(); g.end_week(); after_week(g); }
            invariants(g); ++weeks;
            { Game h; const std::string b = save(g); CHECK(load(h, b) && save(h) == b); }
            if (weeks % 7 == 3) damage(g, 12, 3);
        }
        for (int i = 0; i < 60; ++i) order(g);                      // a finished game takes no more of these
        refused(g, "set_law after the end", [&] { return g.set_law(kHours, (g.home.law[kHours] + 1) % 3); });
        refused(g, "buy after the end", [&] { return g.buy(0, false); });
        invariants(g);
    }
    std::printf("%d games, %d weeks, %d damaged saves (%d loaded, %d broke something)\n", games, weeks, loads, accepted, broken_children);
    for (const auto& [what, f] : found) std::printf("FAIL x%d %s\n      first: %s\n", f.count, what.c_str(), f.first.c_str());
    std::printf(found.empty() ? "no violations\n" : "%zu kind(s) of violation\n", found.size());
    return found.empty() ? 0 : 1;
}
