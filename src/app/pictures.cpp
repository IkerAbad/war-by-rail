// Everything drawn by hand: the map, the trains, the links of the production
// chain and the poster of the start screen.
#include "app.hpp"
#include "atlas.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace syl {
namespace {
constexpr std::uint32_t kInk = 0x1c1f15, kPaper = 0xe9dfbf, kAmber = 0xd9a92f;
constexpr std::uint32_t kGround[7] = {0xb39d79, 0xb9a686, 0x83905f, 0x8b8f69, 0xa59d70, 0xb4aa7d, 0x97a173};
constexpr std::uint32_t kGreen = 0x5d7a2b, kYellow = 0xb98a1e, kRed = 0xa63220;
struct Dice {                                               // decoration only: never touches the game's own dice
    std::uint32_t h = 2166136261u;
    explicit Dice(std::string_view s) { for (char c : s) h = (h ^ std::uint8_t(c)) * 16777619u; }
    float operator()() { h = (h ^ (h >> 13)) * 1540483477u; return float(h) / 4294967296.f; }
};
std::string rounded(double v) { return std::to_string(long(std::floor(v + .5))); }

// --- division counters, as on a staff map
constexpr float kCounterW = 40, kCounterH = 30;            // in units of u
constexpr double kDry = 15;                                // Game::strength: below this a division fights at less than half
Battalion arm(const Mix& m) {                              // what the division mostly is; a few tanks are enough to make it armoured
    int size = 0; for (auto [b, c] : m) size += c;
    if (m.count(kTankBn) * 5 >= size) return kTankBn;
    for (Battalion b : {kArtillery, kCavalry, kAntiTank, kSappers, kMgBn, kTrucks, kMedics, kMilitia}) if (m.count(b) * 2 >= size) return b;
    return m.count(kMilitia) > m.count(kInfantry) ? kMilitia : kInfantry;
}
void arm_symbol(Canvas& c, Battalion b, Vec p, float w, float h, float u) {  // inside the box with its corner at p
    const float t = 1.9f * u; const Ink k{kInk}; auto at = [&](float x, float y) { return Vec{p.x + x * w, p.y + y * h}; };
    switch (b) {
        case kMilitia: { const Vec m[] = {at(.27f, .84f), at(.27f, .18f), at(.5f, .6f), at(.73f, .18f), at(.73f, .84f)}; c.line(m, t, k); break; }  // an M in both languages
        case kCavalry: c.line(at(0, 1), at(1, 0), t, k); break;
        case kArtillery: c.circle(at(.5f, .5f), h * .3f, k); break;
        case kTankBn: c.frame(p.x + w * .16f, p.y + h * .2f, w * .68f, h * .6f, h * .3f, t, k); break;
        case kMgBn: c.line(at(.5f, .12f), at(.5f, .9f), t, k); c.line(at(.3f, .9f), at(.7f, .9f), t, k); c.line(at(.36f, .4f), at(.5f, .1f), t, k); c.line(at(.64f, .4f), at(.5f, .1f), t, k); break;
        case kSappers: c.line(at(.22f, .3f), at(.78f, .3f), t, k); for (float x : {.22f, .5f, .78f}) c.line(at(x, .3f), at(x, .78f), t, k); break;
        case kAntiTank: c.line(at(0, 1), at(.5f, 0), t, k); c.line(at(1, 1), at(.5f, 0), t, k); break;
        case kTrucks: c.line(at(.15f, .4f), at(.85f, .4f), t, k); c.circle(at(.28f, .68f), h * .17f, k); c.circle(at(.72f, .68f), h * .17f, k); break;
        case kMedics: c.line(at(.5f, .15f), at(.5f, .85f), t * 1.5f, k); c.line(at(.25f, .5f), at(.75f, .5f), t * 1.5f, k); break;
        default: c.line(at(0, 0), at(1, 1), t, k); c.line(at(0, 1), at(1, 0), t, k);
    }
}
// Side in the colour of the card, arm in the box, men in the bar below and, for your own, a clip with the
// rounds left. What is running out hangs from the top edge. The enemy's supply is not known, so it has no clip.
void counter(Canvas& c, Vec p, float u, const Unit& n, bool own, bool marked) {
    const float w = kCounterW * u, h = kCounterH * u, in = (own ? 23.f : 33.f) * u; const bool spent = own && !n.ready, dry = own && n.ammo < kDry;
    if (marked) c.box(p.x - 3.5f * u, p.y - 3.5f * u, w + 7 * u, h + 7 * u, 0, {kInk}), c.box(p.x - 2.5f * u, p.y - 2.5f * u, w + 5 * u, h + 5 * u, 0, {0xf0c04a});
    else if (!spent) c.box(p.x + 2 * u, p.y + 2 * u, w, h, 0, {kInk, .4f});
    c.box(p.x, p.y, w, h, 0, {kInk}); c.box(p.x + u, p.y + u, w - 2 * u, h - 2 * u, 0, {kSideColor[n.side]});
    c.box(p.x + u, p.y + u, w - 2 * u, u, 0, {0xffffff, .3f}); c.box(p.x + u, p.y + u, u, h - 2 * u, 0, {0xffffff, .2f}); c.box(p.x + u, p.y + h - 2 * u, w - 2 * u, u, 0, {0x000000, .3f});
    const Vec b{p.x + 3.5f * u, p.y + 4 * u}; const float bh = 15 * u;
    c.box(b.x, b.y, in, bh, 0, {dry ? 0xe8998au : kPaper}); arm_symbol(c, arm(n.mix), b, in, bh, u); c.frame(b.x, b.y, in, bh, 0, 1.3f * u, {kInk});
    const float y = p.y + 21.5f * u, men = float(std::clamp(n.men / 100, 0., 1.));
    c.box(b.x - .6f * u, y, in + 1.2f * u, 5.5f * u, 0, {kInk}); c.box(b.x + .4f * u, y + u, (in - .8f * u) * men, 3.5f * u, 0, {own ? health_color(health(n)) : 0xd8cfae});
    if (own) {
        const float x = p.x + 29 * u; c.box(x, p.y + 3.4f * u, 8 * u, 23.6f * u, 0, {kInk});
        const int rounds = dry ? 0 : std::clamp(int(std::lround(n.ammo / 20)), 1, 5);
        for (int i = 0; i < 5; ++i) {
            const float q = p.y + (4.6f + float(4 - i) * 4.5f) * u; const Ink k = i < rounds ? Ink{0xe0b64a} : Ink{0x5b6347, .55f};
            c.box(x + 1.2f * u, q, 3.8f * u, 3.3f * u, 0, k); c.triangle({x + 5 * u, q}, {x + 7.2f * u, q + 1.65f * u}, {x + 5 * u, q + 3.3f * u}, k);
        }
        if (dry) for (float s : {-1.f, 1.f}) c.line(Vec{x + 4 * u - s * 3 * u, p.y + 5 * u}, Vec{x + 4 * u + s * 3 * u, p.y + 25.5f * u}, 2.2f * u, {0xff5a43});
    }
    if (spent) c.box(p.x, p.y, w, h, 0, {0x3a3d30, .5f});
    if (!own) return;
    float x = p.x + w - 11 * u;
    for (auto [bad, icon] : {std::pair{n.ammo < 25, 'e'}, {n.food < 20, 'f'}, {n.morale < 35, 'H'}}) if (bad) {
        const bool none = icon == 'e' && dry;              // the one that decides a battle is the loudest
        c.box(x, p.y - 9 * u, 14 * u, 14 * u, 0, {none ? 0xf0e8cd : kInk}); c.box(x + u, p.y - 8 * u, 12 * u, 12 * u, 0, {none ? 0xc4210fu : 0xf0e8cdu}); c.icon(icon, {x + 7 * u, p.y - 2 * u}, 11.5f * u, {none ? 0xffffffu : 0xb3200fu}); x -= 13 * u;
    }
}
}  // namespace

void App::draw(CanvasElement& e, Canvas& c, Rml::Vector2f size) {
    const Rml::String& id = e.GetId();
    if (id == "poster") return draw_poster(c, size);
    if (id == "map" && view_ == View::kAtlas) return atlas_->draw(c, *e.GetRenderManager(), size, ctx_->GetDensityIndependentPixelRatio());
    if (!playing_) return;
    if (id == "map") draw_map(c, size);
    if (id == "links") draw_links(c, e);
    if (const Incident* i = incident(inset_); id == "inset" && i) {   // the same map, looking closely at one spot
        const Camera keep = cam_; const Point p = spot(*i); cam_.k = 1.15f * ctx_->GetDensityIndependentPixelRatio(); cam_.x = size.x / 2 - p.x * cam_.k; cam_.y = size.y / 2 - p.y * cam_.k;
        const Layer was = layer_; layer_ = i->kind == Kind::kBattle || i->kind == Kind::kStrike ? Layer::kTroops : Layer::kSupply; cam_ready_ = true;
        draw_map(c, size); cam_ = keep; layer_ = was;
    }
}

void App::draw_map(Canvas& c, Rml::Vector2f size) {
    const MapInfo& M = map();
    if (!cam_ready_) home_camera();
    const float k = cam_.k, dp = ctx_->GetDensityIndependentPixelRatio(), u = dp * std::clamp(k / dp / .8f, .72f, 1.5f);  // u: size of symbols
    auto S = [&](Point p) { return Vec{p.x * k + cam_.x, p.y * k + cam_.y}; };
    auto line = [&](const std::vector<Point>& p) { std::vector<Vec> v; v.reserve(p.size()); for (Point q : p) v.push_back(S(q)); return v; };
    const Side me = g_.player; const bool supply = layer_ == Layer::kSupply;
    c.box(0, 0, size.x, size.y, 0, {0x8e9270});

    std::vector<std::vector<Vec>> shape(kZones);
    for (int z = 0; z < kZones; ++z) { shape[z].reserve(shapes_[z].size()); for (Vec p : shapes_[z]) shape[z].push_back(S({p.x, p.y})); }
    for (int z = 0; z < kZones; ++z) c.mesh(shape[z], triangles_[z], {kGround[M.zones[z].terrain]});

    // relief, woods, fields and houses
    for (int z = 0; z < kZones; ++z) {
        const ZoneInfo& i = M.zones[z]; Dice r(i.key);
        auto scatter = [&](int n, float a, float b, auto draw) {
            for (int j = 0; j < n; ++j) {
                const float t = r() * 6.28f, q = .6f + r() * .4f; const Point p{i.pos.x + std::cos(t) * a * q, i.pos.y + std::sin(t) * b * q};
                if (std::abs(p.x - i.pos.x) < 58 && p.y > i.pos.y - 40 && p.y < i.pos.y + 52) continue;
                const Vec s = S(p);
                if (s.x > -40 && s.y > -40 && s.x < size.x + 40 && s.y < size.y + 40) draw(s);
            }
        };
        auto at = [&](Vec s, float x, float y) { return Vec{s.x + x * k, s.y + y * k}; };
        if (i.terrain == kSierra) scatter(26, 96, 66, [&](Vec s) {
            c.triangle(at(s, -13, 7), at(s, -2, -11), at(s, 13, 7), {0x737a55}); c.triangle(at(s, -2, -11), at(s, 13, 7), at(s, 2, 7), {0x5a6142}); c.triangle(at(s, -5, -6), at(s, -2, -11), at(s, 2, -6), {0xf2f3ea}); });
        if (i.terrain == kHills) scatter(15, 96, 66, [&](Vec s) {
            std::vector<Vec> h; for (int j = 0; j <= 8; ++j) { const float t = float(j) / 8; h.push_back(at(s, -11 + 22 * t, 4 - 26 * t * (1 - t))); }
            for (int j = 1; j + 1 < int(h.size()); ++j) c.triangle(h[0], h[std::size_t(j)], h[std::size_t(j + 1)], {0x968c5d});
            c.line(h, std::max(1.f, k), {0x7f764b}); });
        if (i.terrain == kForest) scatter(30, 64, 50, [&](Vec s) { c.circle(s, 5 * k, {0x5c6f3d}); c.circle(at(s, -1.5f, -1.5f), 2.6f * k, {0x71854d}); });
        if (i.terrain == kPlain) scatter(11, 96, 66, [&](Vec s) { for (int j = -1; j <= 1; ++j) c.line(at(s, -9, float(j) * 3), at(s, 9, float(j) * 3), std::max(1.f, 1.1f * k), {0x9a9064}); });
        if (i.terrain == kRiverside) scatter(14, 96, 66, [&](Vec s) { c.circle(s, 3.6f * k, {0x6d814b}); });
        const int houses = z == kMadrid ? 90 : std::min(26, i.people * 3 + 2); const float spread = z == kMadrid ? 66.f : 20 + float(houses);
        for (int j = 0; j < houses; ++j) {
            const float t = r() * 6.28f, q = std::sqrt(r()), w = 5 + r() * 5, h = 4 + r() * 4; const Vec s = S({i.pos.x + std::cos(t) * spread * q, i.pos.y + std::sin(t) * spread * .7f * q});
            c.box(s.x, s.y, w * k, h * k, 0, {r() < .5f ? 0xb98a68u : 0xa8765au, .75f}); c.box(s.x, s.y + h * k * .55f, w * k, h * k * .45f, 0, {0xf0e6cf, .75f});
        }
    }
    for (const RiverInfo& r : M.rivers) { const auto p = line(r.line); c.line(p, 6 * k, {0x52707a}); c.line(p, 3.4f * k, {0x7f9ba0}); }

    // what each zone means right now
    std::array<bool, kZones> covered{};
    if (supply && (tool_ < 0 || tool_ == kDepot)) for (const Site& s : g_.log.sites) if (s.kind == kDepot && g_.works_here(s)) {
        std::array<int, kZones> d; d.fill(-1); d[s.zone] = 0; std::vector<int> q{s.zone}; covered[s.zone] = true;
        for (std::size_t i = 0; i < q.size(); ++i) if (d[q[i]] < g_.depot_range()) for (const Neighbour& n : M.next[q[i]]) if (d[n.zone] < 0 && g_.owns(n.zone, me)) { d[n.zone] = d[q[i]] + 1; covered[n.zone] = true; q.push_back(n.zone); }
    }
    std::array<bool, kZones> go{}, hit{}; bool ordering = false;
    if (!supply && zone_ >= 0 && g_.owns(zone_, me)) for (int i : g_.units_in(zone_)) if (marked_.count(g_.units[i].id) && g_.units[i].ready) {
        ordering = true;
        for (int z : g_.reach(g_.units[i])) go[z] = true;
    }
    if (ordering) for (const Neighbour& n : M.next[zone_]) hit[n.zone] = !g_.owns(n.zone, me);
    auto fits = [&](int z) {
        if (tool_ != kRailTool) return g_.can_build(Building(tool_), z);
        if (!g_.owns(z, me)) return false;
        if (from_ < 0) return true;
        const int e = M.edge(from_, z); return e >= 0 && g_.log.rail[e] < 3;
    };
    for (int z = 0; z < kZones; ++z) {
        const bool own = g_.owns(z, me);
        if (tool_ >= 0) { const bool ok = fits(z); c.mesh(shape[z], triangles_[z], {ok ? 0x2f9a5au : 0x1b2531u, ok ? .42f : .36f}); }
        else if (go[z]) c.mesh(shape[z], triangles_[z], {0x3f9d5c, .5f});
        else if (hit[z]) c.mesh(shape[z], triangles_[z], {0xd8301f, .52f});
        else if (!own) c.mesh(shape[z], triangles_[z], {kSideColor[other(me)], .34f});
        else if (supply && !covered[z]) c.mesh(shape[z], triangles_[z], {kRed, g_.stacked(z) ? .32f : .1f});
        c.line(shape[z], std::max(1.f, 1.3f * k), {0x3c3d28, .55f}, true);
    }
    if (hover_ >= 0) c.mesh(shape[hover_], triangles_[hover_], {0xffffff, .13f});

    // rails and roads in use
    for (std::size_t e = 0; e < M.edges.size(); ++e) {
        const Vec a = S(M.zones[M.edges[e].a].pos), b = S(M.zones[M.edges[e].b].pos);
        const int n = g_.log.rail[e]; const bool alive = g_.owns(M.edges[e].a, me) && g_.owns(M.edges[e].b, me);
        const double load = alive ? f_.t.used[e] / f_.capacity[e] : 0; const bool stuck = alive && f_.t.stuck[e] > 0;
        if (int(e) == edge_) c.line(a, b, (n ? 14 + float(n) * 3.5f : 12) * u, {kAmber, .55f});
        if (n) {
            const float w = (4.5f + float(n) * 3.2f) * u; const std::uint32_t col = !alive ? 0x77807f : !supply ? 0x4b4a43 : stuck ? kRed : load > .75 ? kYellow : 0x3b4722;
            c.line(a, b, w + 3.5f * u, {0xe2d7b4, .92f}); c.line(a, b, w, {col, alive ? 1 : .5f}); c.dashes(a, b, std::max(1.4f, w - 5 * u), 6 * u, 6 * u, {0xe2d7b4});
        } else if (supply && f_.t.used[e] > .5) c.dashes(a, b, 3 * u, 4 * u, 5 * u, {stuck ? kRed : 0x7a5a3cu});
    }
    // lines cut by bombs: the hole is where the bombs fell
    for (std::size_t e = 0; e < M.edges.size(); ++e) if (g_.log.harm[e] > .02) {
        float at = .5f; for (const Incident& i : g_.incidents) if (i.edge == int(e) && !i.repelled) at = float(i.at);
        const Vec a = S(M.zones[M.edges[e].a].pos), b = S(M.zones[M.edges[e].b].pos), d = b - a; const float l = std::max(1.f, std::hypot(d.x, d.y)), half = (9 + 16 * float(g_.log.harm[e])) * u / l;
        const Vec p = a + d * std::max(.02f, at - half), q = a + d * std::min(.98f, at + half), n{-d.y / l, d.x / l};
        c.line(p, q, 16 * u, {0xa39a78}); c.line(p, q, 10 * u, {0x5b4b3c});
        for (Vec x : {p, q}) c.line(x + n * (9 * u), x - n * (9 * u), 4 * u, {kRed});
        Dice r(std::string("hole") + std::to_string(e)); for (int j = 0; j < 7; ++j) { const Vec h = p + (q - p) * r() + n * ((r() - .5f) * 26 * u); c.circle(h, (2.5f + r() * 3.5f) * u, {0x3c3129}); c.circle(h + Vec{-1.f * u, -1.f * u}, 1.6f * u, {0x8b7a60}); }
    }
    // the front line and the selection
    for (const EdgeInfo& e : M.edges) if (g_.zones[e.a].owner != g_.zones[e.b].owner) { const auto p = line(e.border); c.line(p, 7.5f * u, {kInk}); }
    for (const EdgeInfo& e : M.edges) if (g_.zones[e.a].owner != g_.zones[e.b].owner) { const auto p = line(e.border); c.line(p, 2.8f * u, {0xc7342a}); }
    if (zone_ >= 0) { c.line(shape[zone_], 5 * u, {kInk}, true); c.line(shape[zone_], 2.6f * u, {kAmber}, true); }
    if (from_ >= 0) c.ring(S(M.zones[from_].pos), 30 * u, 5 * u, {kAmber});

    c.layer();

    for (int z = 0; z < kZones; ++z) {
        const ZoneInfo& i = M.zones[z]; const Vec p = S(i.pos); const auto here = g_.units_in(z); const bool own = g_.owns(z, me);
        if (p.x < -120 || p.y < -80 || p.x > size.x + 120 || p.y > size.y + 80) continue;
        const bool seen = own || g_.home.spies_until > g_.week || std::any_of(M.next[z].begin(), M.next[z].end(), [&](auto& n) { return g_.owns(n.zone, me); });
        if (!supply || !own) {
            if (!here.empty() && seen) {
                const int N = int(here.size());              // two in a row, the rest above: the name below stays clear
                for (int j = 0; j < N; ++j) {
                    const int row = j / 2, in_row = std::min(2, N - row * 2); const Unit& n = g_.units[std::size_t(here[std::size_t(j)])];
                    const Vec at{p.x + (float(j % 2) * (kCounterW + 4) - (float(in_row) * (kCounterW + 4) - 4) / 2) * u, p.y + (-18 - float(row) * (kCounterH + 11)) * u};
                    counter(c, at, u, n, own, own && zone_ == z && marked_.count(n.id));
                }
            } else if (!here.empty()) { c.circle({p.x, p.y - 10 * u}, 14 * u, {0x2f3526}); c.text("?", {p.x, p.y - 4.5f * u}, 17 * u, 700, {0xffffff}); }
        } else {
            struct Tile { char icon; std::uint32_t color; int level; bool ghost; float harm = 0; };
            std::vector<Tile> t;
            for (const Site& s : g_.log.sites) if (s.zone == z) t.push_back({site_icon(s.kind), s.broken ? 0x8b8b85 : site_color(s.kind, s.product), s.level, false, s.broken ? 1.f : float(s.harm)});
            for (const Work& w : g_.log.works) if (w.job == Job::kBuild && w.zone == z) t.push_back({site_icon(w.kind), 0xffffff, 1, true});
            const std::size_t row = t.size() > 4 ? (t.size() + 1) / 2 : t.size();
            for (std::size_t j = 0; j < t.size(); ++j) {
                const std::size_t line_no = j / row, in_row = line_no ? t.size() - row : row;
                const float x = p.x + (-float(in_row) * 15.5f + float(j % row) * 31 + 15.5f) * u, y = p.y + (-(t.size() > row ? 31.f : 14.f) + float(line_no) * 31) * u;
                c.box(x - 15.5f * u, y - 15.5f * u, 31 * u, 31 * u, 8 * u, {t[j].ghost ? 0x8a5a1cu : 0xe9dfbfu}); c.box(x - 13.5f * u, y - 13.5f * u, 27 * u, 27 * u, 6.5f * u, {t[j].color});
                if (t[j].harm > 0) { const float h = 27 * u * t[j].harm; c.box(x - 13.5f * u, y + 13.5f * u - h, 27 * u, h, 3 * u, {0x2a1512, .62f}); }
                c.icon(t[j].icon, {x, y}, 19 * u, {t[j].ghost ? 0x8a5a1cu : 0xffffffu});
                if (t[j].harm > 0) c.frame(x - 15.5f * u, y - 15.5f * u, 31 * u, 31 * u, 8 * u, 2.6f * u, {kRed});
            }
            c.layer();
            for (std::size_t j = 0; j < t.size(); ++j) if (t[j].level > 1) {
                const std::size_t line_no = j / row, in_row = line_no ? t.size() - row : row;
                const float x = p.x + (-float(in_row) * 15.5f + float(j % row) * 31 + 28.5f) * u, y = p.y + (-(t.size() > row ? 31.f : 14.f) + float(line_no) * 31 - 12) * u;
                c.circle({x, y}, 8 * u, {kAmber}); c.text(std::to_string(t[j].level), {x, y + 4.2f * u}, 12.5f * u, 700, {kInk});
            }
            if (t.empty() && tool_ < 0) c.circle(p, 5 * u, {kInk});
            for (std::size_t j = 0; j < here.size(); ++j) {   // here the buildings come first: small cards, struck out if they lack ammunition or food
                const Unit& n = g_.units[std::size_t(here[j])]; const float x = p.x + (float(j) * 15 - float(here.size()) * 7.5f + 1) * u, y = p.y + 38 * u; const bool lacks = n.ammo < 25 || n.food < 20;
                c.box(x, y, 13 * u, 11 * u, 0, {kInk}); c.box(x + 1.2f * u, y + 1.2f * u, 10.6f * u, 8.6f * u, 0, {lacks ? 0xf0e8cd : health_color(health(n))});
                if (lacks) for (float s : {0.f, 1.f}) c.line(Vec{x + 2.5f * u, y + (2.5f + s * 6) * u}, Vec{x + 10.5f * u, y + (8.5f - s * 6) * u}, 2.2f * u, {0xb3200f});
            }
        }
        const bool big = i.value >= 3; const float fs = (big ? 21.f : 17.5f) * u;
        c.text(i.name, {p.x - (i.key == "cas" ? 24 * u : 0), p.y + 32 * u}, fs, 600 + 100 * big, {0x1c1f15}, Align::kCentre, {kPaper, .95f}, 2.1f * u);
        if (z == kMadrid && g_.madrid_lines < 3) for (int j = 0; j < 3; ++j) c.box(p.x + (float(j) * 20 - 28) * u, p.y - 66 * u, 16 * u, 7 * u, 3 * u, {j < g_.madrid_lines ? kGreen : kRed});
        if (tool_ >= 0 && tool_ < kBuildings && own && i.site != kNoGood && kBuildingInfo[tool_].site == i.site) { c.circle({p.x + 40 * u, p.y - 34 * u}, 11 * u, {0xffffff}); c.circle({p.x + 40 * u, p.y - 34 * u}, 9 * u, {kGoodInfo[i.site].color}); }
    }
    // how full each rail is: the number goes where it covers no name, no building and no other number
    if (supply && tool_ < 0) {
        c.layer();
        struct Rect { float x0, y0, x1, y1; }; std::vector<Rect> busy;
        for (int z = 0; z < kZones; ++z) {
            const ZoneInfo& i = M.zones[z]; const Vec p = S(i.pos); const float lw = float(i.name.size()) * (i.value >= 3 ? 5.f : 4.2f) * u;
            busy.push_back({p.x - lw, p.y + 14 * u, p.x + lw, p.y + 50 * u});
            int n = 0; for (const Site& s : g_.log.sites) n += s.zone == z && g_.owns(z, me);
            const float iw = (n > 4 ? float((n + 1) / 2) : float(std::max(n, 1))) * 16 * u; if (n || !g_.owns(z, me)) busy.push_back({p.x - iw, p.y - (n > 4 ? 48 : 32) * u, p.x + iw, p.y + (n > 4 ? 16 : 4) * u});
        }
        for (std::size_t e = 0; e < M.edges.size(); ++e) {
            const EdgeInfo& i = M.edges[e];
            if (f_.t.used[e] < .5 || !g_.owns(i.a, me) || !g_.owns(i.b, me)) continue;
            const Vec a = S(M.zones[i.a].pos), b = S(M.zones[i.b].pos), d = b - a; const float l = std::max(1.f, std::hypot(d.x, d.y)); const Vec n{-d.y / l, d.x / l};
            const std::string t = rounded(f_.t.used[e]) + "/" + rounded(f_.capacity[e]); const float w = (15 + float(t.size()) * 7) * u;
            Vec best = (a + b) * .5f; float cost = 1e9f;
            for (float side : {0.f, -24.f, 24.f, -40.f, 40.f}) for (float at : {.5f, .4f, .6f, .3f, .7f}) {
                const Vec m = a + d * at + n * (side * u); float q = std::abs(side) * u * 4 + std::abs(at - .5f) * 60 * u;
                for (const Rect& r : busy) q += 12 * std::max(0.f, std::min(r.x1, m.x + w / 2) - std::max(r.x0, m.x - w / 2)) * std::max(0.f, std::min(r.y1, m.y + 11 * u) - std::max(r.y0, m.y - 11 * u)) / u;
                if (q < cost) cost = q, best = m;
            }
            busy.push_back({best.x - w / 2, best.y - 11 * u, best.x + w / 2, best.y + 11 * u});
            c.box(best.x - w / 2, best.y - 11 * u, w, 22 * u, 11 * u, {f_.t.stuck[e] > 0 ? kRed : f_.t.used[e] / f_.capacity[e] > .75 ? 0xa86c00 : 0x3b4722});
            c.text(t, {best.x, best.y + 5 * u}, 14.5f * u, 700, {0xffffff});
        }
    }
    // where something happened lately
    if (tool_ < 0) {
        c.layer();
        for (const Incident& i : g_.incidents) if (marked_on_map(i)) {
            const Vec p = S(spot(i)); const float r = (i.week == g_.week - 1 || i.week == g_.week ? 13.f : 9.f) * u; const bool fight = i.kind == Kind::kBattle;
            if (!i.repelled && !fight) { c.circle(p + Vec{7 * u, -15 * u}, 9 * u, {0x3a3a3a, .28f}); c.circle(p + Vec{13 * u, -26 * u}, 11 * u, {0x3a3a3a, .2f}); c.circle(p + Vec{21 * u, -39 * u}, 13 * u, {0x3a3a3a, .13f}); }
            c.circle(p, r + 2.5f * u, {kPaper}); c.circle(p, r, {i.repelled ? 0x5a4a7au : fight ? kInk : i.ours ? 0x3b4722u : kRed});
            c.icon(i.repelled ? 'O' : fight ? '2' : '1', p, r * 1.35f, {0xffffff});
        }
    }
    draw_trains(c);
}

const Incident* App::incident(int id) const { for (const Incident& i : g_.incidents) if (i.id == id) return &i; return nullptr; }
bool App::marked_on_map(const Incident& i) const { return i.week >= g_.week - 2 && (i.kind != Kind::kBattle || layer_ == Layer::kTroops); }
Point App::spot(const Incident& i) const {
    const MapInfo& M = map();
    if (i.edge >= 0) { const Point a = M.zones[std::size_t(M.edges[std::size_t(i.edge)].a)].pos, b = M.zones[std::size_t(M.edges[std::size_t(i.edge)].b)].pos; return {a.x + (b.x - a.x) * float(i.at), a.y + (b.y - a.y) * float(i.at)}; }
    const Point p = M.zones[std::size_t(i.zone)].pos;
    if (i.kind == Kind::kBattle) return {p.x + (g_.stacked(i.zone) > 1 ? 74.f : 46.f), p.y - 30};   // beside the counters
    const float t = 3.35f + float(i.side) * 2.7f;          // around the buildings, never over the name
    return {p.x + std::cos(t) * 66, p.y - 12 + std::sin(t) * 44};
}
int App::incident_at(Vec s) const {
    const float r = 17 * ctx_->GetDensityIndependentPixelRatio(); int best = 0;
    for (const Incident& i : g_.incidents) if (marked_on_map(i)) { const Point p = spot(i); if (std::hypot(p.x * cam_.k + cam_.x - s.x, p.y * cam_.k + cam_.y - s.y) < r) best = i.id; }
    return best;
}

// The goods that moved this week: a locomotive and wagons with the colour of what they carry.
void App::draw_trains(Canvas& c) {
    if (trains_.empty()) return;
    c.layer();
    const float dp = ctx_->GetDensityIndependentPixelRatio(), u = dp * std::clamp(cam_.k / dp / .8f, .72f, 1.5f);
    const float t = float(now_ - trains_start_);
    for (const Train& r : trains_) {
        std::vector<Vec> p; std::vector<float> at{0};
        for (Vec v : r.path) p.push_back(v * cam_.k + Vec{cam_.x, cam_.y});
        for (std::size_t i = 1; i < p.size(); ++i) at.push_back(at.back() + std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y));
        const float full = at.back() + float(r.cars) * 15 * u, head = (t - r.delay) / 1.9f * full;
        if (head < 0 || head > full) continue;
        for (int w = r.cars; w >= 0; --w) {
            const float s = head - float(w) * 15 * u;
            if (s < 0 || s > at.back()) continue;
            std::size_t i = 1; while (i + 1 < at.size() && at[i] < s) ++i;
            const Vec d = p[i] - p[i - 1]; const float l = std::max(1.f, at[i] - at[i - 1]); const Vec f = d * (1 / l), n{-f.y, f.x}, m = p[i - 1] + f * (s - at[i - 1]);
            auto slab = [&](float a, float b, Ink k) { c.quad(m - f * a - n * b, m + f * a - n * b, m + f * a + n * b, m - f * a + n * b, k); };
            slab(7.4f * u, 6.4f * u, {0xe9dfbf}); slab(6 * u, 5 * u, {w ? kGoodInfo[r.good].color : kInk});
            if (!w) c.circle(m + f * (3 * u), 2.2f * u, {kAmber});
        }
    }
}

void App::draw_links(Canvas& c, Rml::Element& e) {
    const auto o = e.GetAbsoluteOffset(Rml::BoxArea::Content); const float dp = ctx_->GetDensityIndependentPixelRatio();
    struct Card { Vec at, size; bool ok; };
    auto card = [&](Good g) -> Card { auto* x = doc_->GetElementById("card-" + std::to_string(g)); if (!x) return {{}, {}, false}; const auto p = x->GetAbsoluteOffset(Rml::BoxArea::Border) - o; const auto s = x->GetBox().GetSize(Rml::BoxArea::Border); return {{p.x, p.y}, {s.x, s.y}, true}; };
    for (auto [a, b] : {std::pair{kIron, kSteel}, {kCoal, kSteel}, {kSteel, kAmmo}, {kChem, kAmmo}, {kGrain, kFood}, {kSteel, kRifles}, {kSteel, kMg}, {kSteel, kGuns}, {kSteel, kTanks}}) {
        const Card A = card(a), B = card(b);
        if (!A.ok || !B.ok) continue;
        const float x = A.at.x + A.size.x, X = B.at.x, Y = B.at.y + 34 * dp;
        if (X < x) continue;
        if (a == kSteel && b != kAmmo) {
            const float top = A.at.y - 9 * dp; const Vec p[] = {{x - 14 * dp, A.at.y + 14 * dp}, {x - 14 * dp, top}, {X - 20 * dp, top}, {X - 20 * dp, Y}, {X, Y}};
            c.line(p, 6 * dp, {0x5f5a3c}); continue;
        }
        const float y = A.at.y + 34 * dp, m = (x + X) / 2; std::vector<Vec> p;
        for (int i = 0; i <= 28; ++i) { const float t = float(i) / 28, s = 1 - t; p.push_back({s * s * s * x + 3 * s * s * t * m + 3 * s * t * t * m + t * t * t * X, s * s * s * y + 3 * s * s * t * y + 3 * s * t * t * Y + t * t * t * Y}); }
        c.line(p, std::min(16.f, 3 + float(b_[a].in) * .45f) * dp, {kGoodInfo[a].color, .4f});
    }
}

void App::draw_poster(Canvas& c, Rml::Vector2f size) {
    const float k = std::max(size.x / 1600, size.y / 900), ox = (size.x - 1600 * k) / 2, oy = size.y - 900 * k; const float t = float(now_ - start_time_);
    auto P = [&](float x, float y) { return Vec{x * k + ox, y * k + oy}; };
    auto below = [&](const std::vector<Vec>& top, Ink ink) { for (std::size_t i = 1; i < top.size(); ++i) c.quad(top[i - 1], top[i], {top[i].x, size.y}, {top[i - 1].x, size.y}, ink); };
    c.quad({0, 0}, {size.x, 0}, {size.x, size.y}, {0, size.y}, {0x1f241b}, {0xa8803f});
    c.circle(P(1180, 330), 190 * k, {0xd98a3a, .2f}); c.circle(P(1180, 330), 150 * k, {0xd9924a, .75f});
    std::vector<Vec> far, mid; for (auto [x, y] : std::initializer_list<std::pair<float, float>>{{0, 480}, {150, 420}, {280, 455}, {420, 380}, {640, 470}, {800, 410}, {980, 480}, {1130, 440}, {1330, 500}, {1480, 440}, {1600, 480}}) far.push_back(P(x, y));
    below(far, {0x6b5a35});
    for (auto [x, y] : std::initializer_list<std::pair<float, float>>{{0, 560}, {190, 400}, {330, 500}, {520, 300}, {700, 480}, {860, 370}, {1060, 540}, {1240, 420}, {1430, 560}, {1600, 470}}) mid.push_back(P(x, y));
    below(mid, {0x474529});
    auto snow = [&](std::initializer_list<std::pair<float, float>> l) { std::vector<Vec> p; for (auto [x, y] : l) p.push_back(P(x, y)); const auto tri = triangulate(p); c.mesh(p, tri, {0x7c7650}); };
    snow({{520, 300}, {455, 370}, {510, 390}, {540, 360}, {600, 382}}); snow({{190, 400}, {150, 434}, {196, 446}, {226, 426}}); snow({{860, 370}, {816, 412}, {868, 420}, {905, 408}});
    auto hills = [&](float base, float a1, float w1, float p1, float a2, float w2, Ink ink) { std::vector<Vec> v; for (int i = 0; i <= 80; ++i) { const float x = float(i) * 20; v.push_back(P(x, base + a1 * std::sin(x / w1 + p1) + a2 * std::sin(x / w2))); } below(v, ink); };
    hills(620, 26, 210, .4f, 10, 90, {0x34371f}); hills(700, 22, 260, 2, 8, 110, {0x25291a});
    // the line and a train that never stops
    c.box(P(0, 770).x, P(0, 770).y, 1600 * k, 6 * k, 0, {kInk}); for (int i = 0; i < 54; ++i) c.box(P(float(i) * 30 + 4, 776).x, P(0, 776).y, 12 * k, 7 * k, 0, {kInk});
    const float x0 = std::fmod(t * 46 + 900, 2300.f) - 520; auto R = [&](float x, float y, float w, float h, float r, Ink ink) { const Vec p = P(x0 + x, y); c.box(p.x, p.y, w * k, h * k, r * k, ink); };
    for (int i = 0; i < 9; ++i) { const float a = std::fmod(t * .55f + float(i) / 9, 1.f); c.circle(P(x0 + 468 - a * 210, 648 - a * 95), (9 + a * 34) * k, {0xb9ab84, .5f * (1 - a)}); }
    auto wheel = [&](float x, float y, float r) { const Vec p = P(x0 + x, y); c.circle(p, r * k, {kInk}); c.circle(p, r * .45f * k, {0x5b6347}); const float a = t * 46 / r; c.line(p, p + Vec{std::cos(a), std::sin(a)} * (r * .9f * k), 2 * k, {0xa8a380}); };
    for (int i = 0; i < 3; ++i) { const float x = float(i) * 112; R(x, 716, 100, 42, 3, {kInk}); R(x + 6, 722, 88, 5, 0, {0x3a402d}); wheel(x + 22, 760, 10); wheel(x + 78, 760, 10); }
    R(336, 700, 46, 58, 4, {kInk}); R(342, 708, 20, 18, 2, {0xd98a3a}); R(330, 692, 60, 9, 3, {kInk}); R(378, 712, 108, 38, 18, {kInk}); R(378, 730, 112, 28, 2, {kInk}); R(462, 662, 13, 52, 2, {kInk}); R(457, 656, 23, 9, 3, {kInk}); R(420, 700, 18, 16, 8, {kInk}); R(484, 744, 20, 14, 5, {kInk});
    wheel(356, 757, 13); wheel(396, 757, 13); wheel(430, 757, 13); wheel(468, 760, 10);
    hills(822, 16, 330, 1, 6, 140, {kInk});
}
}  // namespace syl
