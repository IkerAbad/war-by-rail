#include "atlas.hpp"
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_surface.h>
#include <algorithm>
#include <cmath>

namespace syl {
namespace {
constexpr std::uint32_t kInk = 0x1c1f15, kPaper = 0xe9dfbf, kAmber = 0xd9a92f, kSea = 0x5c8aa2;
constexpr std::uint32_t kHolderColor[4] = {0, kSideColor[0], kSideColor[1], 0x6b6f66};

// Paints a texture with a picture from the executable, at full or half size.
Rml::CallbackTexture picture(Rml::RenderManager& rm, const char* file, bool half) {
    return rm.MakeCallbackTexture([file, half](const Rml::CallbackTextureInterface& t) {
        Rml::String bytes; if (!Rml::GetFileInterface()->LoadFile(file, bytes)) return false;
        SDL_Surface* raw = SDL_LoadPNG_IO(SDL_IOFromConstMem(bytes.data(), bytes.size()), true); if (!raw) return false;
        SDL_Surface* s = SDL_ConvertSurface(raw, SDL_PIXELFORMAT_RGBA32); SDL_DestroySurface(raw); if (!s) return false;
        const int f = half ? 2 : 1, w = s->w / f, h = s->h / f; std::vector<Rml::byte> out(std::size_t(w) * std::size_t(h) * 4);
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) for (int b = 0; b < 4; ++b) {
            int v = 0; for (int j = 0; j < f; ++j) for (int i = 0; i < f; ++i) v += static_cast<const std::uint8_t*>(s->pixels)[(y * f + j) * s->pitch + (x * f + i) * 4 + b];
            out[(std::size_t(y) * std::size_t(w) + std::size_t(x)) * 4 + std::size_t(b)] = Rml::byte(v / (f * f));
        }
        SDL_DestroySurface(s);
        return t.GenerateTexture({out.data(), out.size()}, {w, h});
    });
}
Vec corner(const HexMap& m, int hex, int k) {               // clockwise from the upper right one
    static constexpr float dx[6] = {.5f, .5f, 0, -.5f, -.5f, 0}, dy[6] = {-.288675f, .288675f, .57735f, .288675f, -.288675f, -.57735f};
    return {m.x(hex) + dx[k] * m.size, m.y(hex) + dy[k] * m.size};
}
// the two corners of each side, E NE NW W SW SE
constexpr int kSide[6][2] = {{0, 1}, {5, 0}, {4, 5}, {3, 4}, {2, 3}, {1, 2}};
std::string holder_name(Holder h) { return h == Holder::kRepublic ? std::string(side_info(kRepublic).name) : h == Holder::kNational ? std::string(side_info(kNational).name) : h == Holder::kNeutral ? "Fuera de la guerra"_t : "–"; }
std::string land_name(Land l) {
    switch (l) { case Land::kSea: return "Mar"_t; case Land::kPlain: return "Llano"_t; case Land::kHills: return "Colinas"_t; case Land::kMountain: return "Sierra"_t; case Land::kPeaks: return "Alta montaña"_t; case Land::kTown: return "Pueblo grande"_t; default: return "Ciudad"_t; }
}
std::string row(const std::string& a, const std::string& b) { return put_in("<div class=\"row\"><span>{}</span><b>{}</b></div>", a, b); }
// for searching: small letters without accents
std::string plain(std::string_view s) {
    static constexpr std::pair<std::string_view, char> marks[] = {{"á", 'a'}, {"é", 'e'}, {"í", 'i'}, {"ó", 'o'}, {"ú", 'u'}, {"ü", 'u'}, {"à", 'a'}, {"è", 'e'}, {"ò", 'o'}, {"ç", 'c'}, {"Á", 'a'}, {"É", 'e'}, {"Í", 'i'}, {"Ó", 'o'}, {"Ú", 'u'}, {"À", 'a'}, {"ñ", 'n'}, {"Ñ", 'n'}, {"ã", 'a'}, {"ï", 'i'}};
    std::string o; for (std::size_t i = 0; i < s.size();) { bool hit = false; for (auto& [m, c] : marks) if (s.substr(i, m.size()) == m) { o += c; i += m.size(); hit = true; break; } if (!hit) { o += (s[i] >= 'A' && s[i] <= 'Z') ? char(s[i] + 32) : s[i]; ++i; } }
    return o;
}
}  // namespace

bool Atlas::load() {
    Rml::String bytes;
    if (!Rml::GetFileInterface()->LoadFile("spain.map", bytes) || !map_.load({reinterpret_cast<const std::uint8_t*>(bytes.data()), bytes.size()})) return false;
    for (int r = 0; r < map_.h; ++r) for (int c = 0; c < map_.w; ++c) {
        const Holder o = map_.holder[std::size_t(map_.hex(c, r))]; if (o == Holder::kNobody) continue;
        if (!strips_.empty() && strips_.back().row == r && strips_.back().last == c - 1 && strips_.back().holder == o) strips_.back().last = c; else strips_.push_back({r, c, c, o});
    }
    auto fights = [&](int i) { return map_.holder[std::size_t(i)] == Holder::kRepublic || map_.holder[std::size_t(i)] == Holder::kNational; };
    for (int i = 0; i < map_.hexes(); ++i) if (fights(i)) for (int d : {0, 4, 5}) if (const int j = map_.next(i, d); j >= 0 && fights(j) && map_.holder[std::size_t(j)] != map_.holder[std::size_t(i)]) front_.push_back({corner(map_, i, kSide[d][0]), corner(map_, i, kSide[d][1])});
    for (int i = 0; i < int(map_.towns.size()); ++i) by_size_.push_back(i);
    std::stable_sort(by_size_.begin(), by_size_.end(), [&](int a, int b) { return map_.towns[std::size_t(a)].people > map_.towns[std::size_t(b)].people; });
    lay_tracks(); return true;
}
// Joins the sides that each hexagon keeps into long lines, once, so that dashes and sleepers run on without a break
// and only what is in the window has to be looked at.
void Atlas::lay_tracks() {
    std::vector<std::uint8_t> known(std::size_t(map_.hexes())), wider(std::size_t(map_.hexes()));   // known: in Spain, by the database. wider: networks already laid here
    for (std::size_t i = 0; i < known.size(); ++i) known[i] = map_.province[i] > 0;
    for (const Station& s : map_.stations) known[std::size_t(s.hex)] = 1;
    std::vector<std::vector<int>> here(std::size_t(map_.nets())); for (int s = 0; s < int(map_.stations.size()); ++s) here[map_.stations[std::size_t(s)].net].push_back(s);
    for (int net = 0; net < map_.nets(); ++net) {
        const auto &line = map_.line(net), &twin = map_.double_line(net); const bool narrow = net == kNarrow || (net > kNarrow && map_.others[std::size_t(net - 2)].narrow);
        auto centre = [&](int i) { return Vec{map_.x(i), map_.y(i)}; };
        struct Link { int to; bool twin, doubt; };
        auto link = [&](int i, int d) { const int j = map_.next(i, d); return Link{j, (twin[std::size_t(i)] >> d & 1) != 0, j < 0 || (!known[std::size_t(i)] && !known[std::size_t(j)])}; };
        auto sides = [&](int i) { std::vector<int> v; for (int d = 0; d < 6; ++d) if (line[std::size_t(i)] >> d & 1 && map_.next(i, d) >= 0) v.push_back(d); return v; };
        auto through = [&](int i) { const auto v = sides(i); if (v.size() != 2) return false; const Link a = link(i, v[0]), b = link(i, v[1]); return a.twin == b.twin && a.doubt == b.doubt; };
        auto bend = [&](int i, Vec a, Vec b, float t) { const Vec m = centre(i); return map_.town_at[std::size_t(i)] >= 0 ? (t < .5f ? a + (m - a) * (2 * t) : m + (b - m) * (2 * t - 1)) : a * ((1 - t) * (1 - t)) + m * (2 * t * (1 - t)) + b * (t * t); };
        std::vector<std::uint8_t> done(line.size());
        auto walk = [&](int from, int d) {
            const Link first = link(from, d); Track t{{centre(from)}, {float(wider[std::size_t(from)])}, {}, {}, narrow, first.twin, first.doubt};
            auto add = [&](Vec p, float n) { t.p.push_back(p); t.aside.push_back(n); };
            for (int i = from;;) {
                const int j = map_.next(i, d); done[std::size_t(i)] |= std::uint8_t(1 << d); done[std::size_t(j)] |= std::uint8_t(1 << (d + 3) % 6);
                const float n = float(wider[std::size_t(j)]); const Vec a = (centre(i) + centre(j)) * .5f; add(a, (float(wider[std::size_t(i)]) + n) / 2);
                int out = -1; if (through(j)) for (int s : sides(j)) if (!(done[std::size_t(j)] >> s & 1)) out = s;
                if (out < 0) { add(centre(j), n); break; }
                const Vec b = (centre(j) + centre(map_.next(j, out))) * .5f; for (float s : {.25f, .5f, .75f}) add(bend(j, a, b, s), n);
                i = j; d = out;
            }
            t.low = t.high = t.p[0]; for (Vec p : t.p) t.low = {std::min(t.low.x, p.x), std::min(t.low.y, p.y)}, t.high = {std::max(t.high.x, p.x), std::max(t.high.y, p.y)};
            tracks_.push_back(std::move(t));
        };
        for (const bool rings : {false, true}) for (int i = 0; i < map_.hexes(); ++i) if (line[std::size_t(i)] && (rings || !through(i))) for (int d : sides(i)) if (!(done[std::size_t(i)] >> d & 1)) walk(i, d);
        for (int s : here[std::size_t(net)]) {              // on the line, not in the middle of the hexagon
            const int i = map_.stations[std::size_t(s)].hex; const auto v = sides(i); Vec p = centre(i);
            if (v.size() == 2 && through(i)) p = bend(i, (p + centre(map_.next(i, v[0]))) * .5f, (p + centre(map_.next(i, v[1]))) * .5f, .5f);
            stops_.push_back({p, float(wider[std::size_t(i)]), s, narrow});
        }
        for (std::size_t i = 0; i < line.size(); ++i) wider[i] = std::uint8_t(wider[i] + (line[i] != 0));
    }
    std::stable_sort(tracks_.begin(), tracks_.end(), [](const Track& a, const Track& b) { return a.narrow > b.narrow; });   // the broad ones on top
}

// --- camera ---------------------------------------------------------------------------
void Atlas::clamp(Rml::Vector2f s) {
    const float lo = std::min(s.x / map_.width, s.y / map_.height) * .98f; cam_.k = std::clamp(cam_.k, lo, std::max(lo, 26.f));
    const float w = map_.width * cam_.k, h = map_.height * cam_.k;
    cam_.x = w < s.x ? (s.x - w) / 2 : std::clamp(cam_.x, s.x - w, 0.f); cam_.y = h < s.y ? (s.y - h) / 2 : std::clamp(cam_.y, s.y - h, 0.f);
}
void Atlas::whole(Rml::Vector2f s) { cam_.k = 0; clamp(s); }
void Atlas::zoom(float f, Vec at, Rml::Vector2f s) { const float x = (at.x - cam_.x) / cam_.k, y = (at.y - cam_.y) / cam_.k; cam_.k *= f; clamp(s); cam_.x = at.x - x * cam_.k; cam_.y = at.y - y * cam_.k; clamp(s); }
void Atlas::drag(const Camera& start, Vec d, Rml::Vector2f s) { cam_ = start; cam_.x += d.x; cam_.y += d.y; clamp(s); }
void Atlas::go(int town, Rml::Vector2f s, float dp) {
    if (town < 0 || town >= int(map_.towns.size())) return;
    centre(map_.towns[std::size_t(town)].hex, s, dp);
}
void Atlas::centre(int h, Rml::Vector2f s, float dp) {
    if (h < 0 || h >= map_.hexes()) return;
    cam_.k = std::max(cam_.k, 6 * dp); cam_.x = s.x / 2 - map_.x(h) * cam_.k; cam_.y = s.y / 2 - map_.y(h) * cam_.k; clamp(s); pick(h);
}
void Atlas::pick(int hex) {
    pick_ = hex; trip_.clear();
    if (from_ >= 0 && hex >= 0 && hex != from_) { for (int n = 0; n < map_.nets(); ++n) if (auto way = map_.route(from_, hex, map_.line(n)); !way.empty() && (trip_.empty() || way.size() < trip_.size())) trip_ = std::move(way); trip_rail_ = !trip_.empty(); if (!trip_rail_) trip_ = map_.route(from_, hex, map_.road); }
}

// --- picture ------------------------------------------------------------------------------
void Atlas::outline(Canvas& c, int hex, float width, Ink k) const { Vec p[6]; for (int i = 0; i < 6; ++i) { const Vec q = corner(map_, hex, i); p[i] = S(q.x, q.y); } c.line(p, width, k, true); }
void Atlas::network(Canvas& c, const std::vector<std::uint8_t>& lines, int c0, int c1, int r0, int r1, float width, Ink k, float dash) const {
    for (int r = r0; r <= r1; ++r) for (int q = c0; q <= c1; ++q) {
        const int i = map_.hex(q, r); const std::uint8_t b = lines[std::size_t(i)]; if (!b) continue;
        const Vec a = S(i); Vec out[6]; int n = 0;         // half of each stretch belongs to each hexagon
        for (int d = 0; d < 6; ++d) if (b >> d & 1) if (const int j = map_.next(i, d); j >= 0) out[n++] = (a + S(j)) * .5f;
        if (n == 2 && map_.town_at[std::size_t(i)] < 0) {  // just passing through: a curve
            Vec p[5]; for (int s = 0; s < 5; ++s) { const float t = float(s) / 4; p[s] = out[0] * ((1 - t) * (1 - t)) + a * (2 * t * (1 - t)) + out[1] * (t * t); }
            if (dash > 0) c.dashes(p[0], p[2], width, dash, dash, k), c.dashes(p[2], p[4], width, dash, dash, k); else if (map_.size * cam_.k < 9) { const Vec q[3] = {p[0], p[2], p[4]}; c.line(q, width, k); } else c.line(p, width, k);
        } else { if (width > 2.5f && dash <= 0) c.circle(a, width / 2, k); for (int s = 0; s < n; ++s) if (dash > 0) c.dashes(a, out[s], width, dash, dash, k); else c.line(a, out[s], width, k); }
    }
}
// Told apart by their shape, without a key: broad gauge, a thick line, with a pale one inside where the track is double;
// narrow gauge, a thin line with sleepers across it; broken, what nobody has checked yet.
void Atlas::draw_tracks(Canvas& c, Rml::Vector2f size, float dp, float u) const {
    const bool close = map_.size * cam_.k >= 9 * u; const float m = std::max(u, 1.2f * dp); u = std::max(u, .8f * dp);   // m: sleepers and dashes, which stay big enough to be seen with all of Spain in the window
    const float margin = 12 * u; std::vector<Vec> p;
    std::vector<std::vector<Vec>> inside;
    for (const Track& t : tracks_) {
        const Vec a = S(t.low.x, t.low.y), b = S(t.high.x, t.high.y); if (b.x < -margin || b.y < -margin || a.x > size.x + margin || a.y > size.y + margin) continue;
        p.clear(); for (std::size_t i = 0; i < t.p.size(); ++i) if (close || i + 1 == t.p.size() || i % 2 == 0) p.push_back(aside(t.p[i], t.aside[i], u));
        const float wide = t.narrow ? 1.25f * u : t.twin ? 3.8f * u : 2.3f * u; const Ink ink{t.doubt ? 0x4a4d40u : kInk};
        if (!t.doubt) c.line(p, wide, ink);
        // along the line, one sleeper or one dash at a time
        if (t.doubt || t.narrow) {
            const float step = (t.doubt ? 8.5f : 6.5f) * m, on = t.doubt ? 5 * m : 0; float next = step / 2, gone = 0; Vec from{}; bool open = false;
            for (std::size_t i = 1; i < p.size(); ++i) {
                const Vec d = p[i] - p[i - 1]; const float l = std::hypot(d.x, d.y); if (l <= 0) continue;
                const Vec f = d * (1 / l), n{-f.y, f.x};
                auto seen = [&](Vec q) { return q.x > -margin && q.y > -margin && q.x < size.x + margin && q.y < size.y + margin; };
                for (; next <= gone + l; ) {
                    const Vec q = p[i - 1] + f * (next - gone);
                    if (!t.doubt) { if (seen(q)) c.line(q - n * (2.7f * m), q + n * (2.7f * m), 1.25f * u, ink); next += step; }
                    else if (!open) from = q, open = true, next += on;
                    else { if (seen(q)) { c.line(from, q, wide, ink); if (t.narrow) { const Vec h = (from + q) * .5f; c.line(h - n * (2.7f * m), h + n * (2.7f * m), 1.25f * u, ink); } } open = false; next += step - on; }
                }
                gone += l;
            }
        }
        if (t.twin && !t.doubt && !t.narrow) inside.push_back(p);
    }
    if (close && !inside.empty()) { c.layer(); for (const auto& q : inside) c.line(q, 1.4f * u, {kPaper}); }
}
void Atlas::draw_stops(Canvas& c, Rml::Vector2f size, float dp, float u) const {
    const float r = std::clamp(map_.size * cam_.k / (9 * dp), 1.5f, 2.6f) * 1.5f * dp;
    for (const Stop& s : stops_) {
        const Vec p = aside(s.at, s.aside, u); if (p.x < -r || p.y < -r || p.x > size.x + r || p.y > size.y + r) continue;
        if (s.narrow) c.circle(p, r * .95f, {kInk}), c.circle(p, r * .95f - 1.2f * dp, {kPaper});
        else c.box(p.x - r, p.y - r, 2 * r, 2 * r, 0, {kInk}), c.box(p.x - r + 1.3f * dp, p.y - r + 1.3f * dp, 2 * r - 2.6f * dp, 2 * r - 2.6f * dp, 0, {kPaper});
    }
}
void Atlas::draw(Canvas& c, Rml::RenderManager& rm, Rml::Vector2f size, float dp) {
    if (!map_.w) return;
    if (cam_.k <= 0) whole(size);
    if (!relief_) relief_ = picture(rm, "spain.png", false), relief_small_ = picture(rm, "spain.png", true);
    const float k = cam_.k, cell = map_.size * k, u = std::clamp(cell / (9 * dp), .6f, 2.2f) * dp;   // u: how thick things look
    c.box(0, 0, size.x, size.y, 0, {kSea}); c.picture(k < .8f ? Rml::Texture(relief_small_) : Rml::Texture(relief_), S(0, 0), {map_.width * k, map_.height * k});
    c.box(0, 0, size.x, size.y, 0, {0x3a3f22, .38f});      // the colours of a staff map, not of an atlas
    const int r0 = std::clamp(int(-cam_.y / k / map_.row()) - 1, 0, map_.h - 1), r1 = std::clamp(int((size.y - cam_.y) / k / map_.row()) + 1, 0, map_.h - 1);
    const int c0 = std::clamp(int(-cam_.x / k / map_.size) - 2, 0, map_.w - 1), c1 = std::clamp(int((size.x - cam_.x) / k / map_.size) + 1, 0, map_.w - 1);

    if (show_[kHolders]) for (const Strip& s : strips_) if (s.row >= r0 && s.row <= r1 && s.last >= c0 && s.first <= c1) {
        const int a = map_.hex(std::max(s.first, c0), s.row), b = map_.hex(std::min(s.last, c1), s.row); const float t = map_.y(a) - map_.row() / 2, half = map_.size / 2;
        const Vec p = S(map_.x(a) - half, t), q = S(map_.x(b) + half, t + map_.row()); c.quad(p, {q.x, p.y}, q, {p.x, q.y}, {kHolderColor[int(s.holder)], s.holder == Holder::kNeutral ? .4f : .25f});
    }
    if (show_[kRivers]) for (const Stream& s : map_.streams) {
        if (s.rank > (cell < 5 * dp ? 5 : cell < 11 * dp ? 7 : 12)) continue;
        std::vector<Vec> p; bool seen = false; for (std::size_t i = 0; i < s.x.size(); ++i) { p.push_back(S(s.x[i], s.y[i])); seen |= p.back().x > -200 && p.back().x < size.x + 200 && p.back().y > -200 && p.back().y < size.y + 200; }
        if (seen) c.line(p, (s.rank <= 4 ? 2.4f : 1.5f) * u, {0x4f8fb4, .95f});
    }
    if (show_[kGrid] && cell >= 13 * dp) {
        const float width = std::max(1.f, .8f * dp); const Ink ink{kInk, std::min(.3f, (cell / dp - 10) * .018f)};
        for (int r = r0; r <= r1; ++r) for (int q = c0; q <= c1; ++q) { const int i = map_.hex(q, r); if (map_.land[std::size_t(i)] == Land::kSea) continue; for (int d : {0, 4, 5}) { const Vec a = corner(map_, i, kSide[d][0]), b = corner(map_, i, kSide[d][1]); c.line(S(a.x, a.y), S(b.x, b.y), width, ink); } }
    }
    if (show_[kRoads]) { network(c, map_.road, c0, c1, r0, r1, 2.6f * u, {0x7a5a36}); if (cell >= 9 * dp) network(c, map_.road, c0, c1, r0, r1, 1.3f * u, {0xf3e3b4}); }
    if (show_[kRails]) {
        draw_tracks(c, size, dp, u); if (cell >= 12 * dp) c.layer(), draw_stops(c, size, dp, u);
    }
    if (show_[kHolders]) for (float w : {4.6f, 2.f}) for (const Side& s : front_) { const Vec a = S(s.a.x, s.a.y), b = S(s.b.x, s.b.y); if (std::max(a.x, b.x) < 0 || std::min(a.x, b.x) > size.x || std::max(a.y, b.y) < 0 || std::min(a.y, b.y) > size.y) continue; const Ink ink{w > 4 ? kInk : 0xc7342au}; c.line(a, b, w * u, ink); if (cell > 7 * dp) c.circle(a, w * u / 2, ink), c.circle(b, w * u / 2, ink); }
    if (!trip_.empty()) { std::vector<Vec> p; for (int i : trip_) p.push_back(S(i)); c.line(p, 7 * u, {kInk, .8f}); c.line(p, 4 * u, {kAmber}); }

    // towns, the biggest first; a name is left out if it would cover another
    c.layer();
    struct Box { float x0, y0, x1, y1; }; std::vector<Box> taken;
    for (int i : by_size_) {
        const Town& t = map_.towns[std::size_t(i)]; const float z = cell / dp; const Vec p = S(t.hex);
        if (p.x < -80 || p.y < -30 || p.x > size.x + 80 || p.y > size.y + 30) continue;
        const bool main = t.people > 0; if (z < (t.people >= 70 ? 0 : t.people >= 35 ? 5 : t.people >= 15 ? 7 : t.people >= 5 ? 11 : main ? 15 : 34)) { if (main && z >= 4) c.circle(p, 1.6f * dp, {kInk, .8f}); continue; }
        const float r = (t.people >= 300 ? 6.5f : t.people >= 70 ? 5 : t.people >= 15 ? 3.8f : main ? 3 : 2.2f) * std::clamp(z / 12, .75f, 1.6f) * dp;
        c.circle(p, r + 1.4f * dp, {kPaper}); c.circle(p, r, {t.industry ? 0x8a3b22u : kInk}); if (t.port && z >= 9) c.ring(p, r + 3.2f * dp, 1.5f * dp, {0x1f5f86});
        if (!show_[kNames]) continue;
        const float f = (t.people >= 300 ? 20.f : t.people >= 70 ? 16.5f : t.people >= 15 ? 14.5f : main ? 13 : 12) * dp, wide = float(t.name.size()) * f * .46f, y = p.y + r + f * .95f;
        const Box b{p.x - wide / 2, y - f, p.x + wide / 2, y + f * .2f};
        if (std::any_of(taken.begin(), taken.end(), [&](const Box& o) { return b.x0 < o.x1 && b.x1 > o.x0 && b.y0 < o.y1 && b.y1 > o.y0; })) continue;
        taken.push_back(b); c.text(t.name, {p.x, y}, f, t.people >= 15 ? 700 : 600, {t.abroad ? 0x4d5551u : kInk}, Align::kCentre, {kPaper, .92f}, 2.4f * dp);
    }
    if (show_[kRails] && show_[kNames] && cell >= 30 * dp) for (const Stop& s : stops_) {   // stations, where no town has written its name
        const Station& t = map_.stations[std::size_t(s.station)]; const Vec p = aside(s.at, s.aside, u); if (p.x < -80 || p.y < -30 || p.x > size.x + 80 || p.y > size.y + 30) continue;
        if (const int town = map_.town_at[std::size_t(t.hex)]; town >= 0 && plain(map_.towns[std::size_t(town)].name) == plain(t.name)) continue;
        const float f = 12 * dp, wide = float(t.name.size()) * f * .46f, y = p.y + 16 * dp; const Box b{p.x - wide / 2, y - f, p.x + wide / 2, y + f * .2f};
        if (std::any_of(taken.begin(), taken.end(), [&](const Box& o) { return b.x0 < o.x1 && b.x1 > o.x0 && b.y0 < o.y1 && b.y1 > o.y0; })) continue;
        taken.push_back(b); c.text(t.name, {p.x, y}, f, 600, {0x4d5551}, Align::kCentre, {kPaper, .92f}, 2.2f * dp);
    }
    c.layer(); draw_war(c, size, dp);
    if (hover_ >= 0 && cell >= 7 * dp) outline(c, hover_, 2 * dp, {kPaper, .9f});
    if (from_ >= 0) outline(c, from_, 3.4f * dp, {0x2f8f55});
    if (pick_ >= 0) { outline(c, pick_, 5.5f * dp, {kInk}); outline(c, pick_, 2.8f * dp, {kAmber}); }

    // scale: the longest round distance that fits
    float long_km = 200; for (float v : {100.f, 50.f, 20.f, 10.f, 5.f}) if (long_km * k > 190 * dp) long_km = v;
    const Vec a{18 * dp, size.y - 20 * dp}, b = a + Vec{long_km * k, 0}; c.box(a.x - 8 * dp, a.y - 25 * dp, b.x - a.x + 16 * dp, 34 * dp, 7 * dp, {kPaper, .88f});
    c.line(a, b, 3 * dp, {kInk}); for (Vec q : {a, b}) c.line(q + Vec{0, -5 * dp}, q + Vec{0, 1.5f * dp}, 3 * dp, {kInk}); c.text(put_in("{} km", int(long_km)), {(a.x + b.x) / 2, a.y - 7 * dp}, 14 * dp, 600, {kInk});
}

// --- panels ----------------------------------------------------------------------------------
std::string Atlas::rml_left() const {
    long land = 0, spain = 0; for (int i = 0; i < map_.hexes(); ++i) { land += map_.land[std::size_t(i)] != Land::kSea; spain += map_.province[std::size_t(i)] > 0; }
    std::string h = put_in("<h2>España entera</h2><p>El mapa de la guerra completa. Cada hexágono mide {} km. España tiene {}; todo el mapa, {}.</p><p class=\"soft\">De momento solo andan los trenes. El resto de las reglas pasará aquí por partes.</p>"_t, int(map_.size), number(spain), number(map_.hexes()));
    h += "<h3>Buscar un pueblo</h3><input type=\"text\" id=\"find\" value=\"\" maxlength=\"40\"/><div id=\"found\"/><h3>Qué se ve</h3><div class=\"shows\">"_t;
    const std::string names[kShows] = {"Quién manda (20 de julio de 1936)"_t, "Vías de tren"_t, "Carreteras (aproximadas)"_t, "Ríos"_t, "Hexágonos, al acercarse"_t, "Nombres"_t};
    for (int i = 0; i < kShows; ++i) h += put_in("<button class=\"shown {}\" a=\"show {}\"><i class=\"ic\">{}</i><span>{}</span></button>", show_[std::size_t(i)] ? "on" : "", i, show_[std::size_t(i)] ? "v" : " ", names[i]);
    return h + "</div><p class=\"soft\">Costa y ríos: Natural Earth. Pueblos y alturas: GeoNames, CC BY 4.0. Vías y estaciones de 1936: a partir de Guillermo Esteban-Oliver y Jordi Martí-Henneberg, Railways of Spain GIS (1848-2023), Universitat de Lleida, doi.org/10.34810/data917, licencia CC BY 4.0 (creativecommons.org/licenses/by/4.0). Modificado: líneas abiertas el 20 de julio de 1936, corregidas con otras fuentes y pasadas a hexágonos de 4 km. Vías de Portugal, Francia y Marruecos (a trazos), poblaciones y frente: nuestros, por contrastar.</p>"_t;
}
std::string Atlas::rml_found(const std::string& typed) const {
    const std::string want = plain(typed); if (want.size() < 2) return "";
    std::string first, rest; int n = 0;
    for (int i : by_size_) { const Town& t = map_.towns[std::size_t(i)]; const auto p = plain(t.name).find(want); if (p == std::string::npos || n >= 8) continue; (p ? rest : first) += put_in("<button class=\"link\" a=\"town {}\">{}</button>", i, esc(t.name)); ++n; }
    return n ? first + rest : "<p class=\"soft\">No hay ninguno con ese nombre.</p>"_t;
}
std::string Atlas::rml_right() const {
    if (pick_ < 0) return "<h2>Pulsa un hexágono</h2><p>Verás qué hay: terreno, altura, quién lo tiene, vías y carreteras.</p><p>Arrastra para moverte y usa la rueda para acercarte.</p>"_t;
    const std::size_t i = std::size_t(pick_); const int near = map_.near_town(pick_); const Town* t = near >= 0 ? &map_.towns[std::size_t(near)] : nullptr; const bool here = t && t->hex == pick_, sea = map_.land[i] == Land::kSea;
    std::string h = put_in("<h2>{}</h2>", sea ? "Mar"_t : here ? esc(t->name) : t ? put_in("Cerca de {}"_t, esc(t->name)) : land_name(map_.land[i]));
    if (map_.province[i]) h += put_in("<p class=\"soft\">{}</p>", esc(map_.provinces[map_.province[i]]));
    if (!sea) h += row("Lo tiene"_t, holder_name(map_.holder[i])) + row("Terreno"_t, land_name(map_.land[i])) + row("Altura"_t, put_in("{} m", number(map_.elevation[i])));
    if (here && t->people) h += row("Habitantes hacia 1930"_t, number(t->people * 1000.));
    if (here) { std::string w; for (auto [yes, name] : {std::pair{t->port, "puerto"_t}, {t->works, "talleres de tren"_t}, {t->industry, "industria"_t}}) if (yes) w += (w.empty() ? "" : ", ") + name; if (!w.empty()) h += row("Tiene"_t, w); }
    if (map_.rail[i]) h += row("Vía"_t, map_.twin[i] ? "doble"_t : "sencilla"_t);
    if (map_.road[i]) h += row("Carretera"_t, "sí"_t);
    if (map_.river[i]) h += row("Río en el borde"_t, "sí"_t);
    h += row("Hexágono"_t, put_in("{}, {}", pick_ % map_.w, pick_ / map_.w));
    if (from_ < 0) return h + (sea ? std::string() : "<p><button class=\"b\" a=\"measure\">Medir desde aquí</button></p>"_t);
    const int o = map_.near_town(from_); h += put_in("<h3>Desde {}</h3>"_t, o >= 0 ? esc(map_.towns[std::size_t(o)].name) : "–");
    if (from_ == pick_) h += "<p>Pulsa ahora el destino.</p>"_t;
    else {
        h += row("En línea recta"_t, put_in("{} km", number(double(std::hypot(map_.x(from_) - map_.x(pick_), map_.y(from_) - map_.y(pick_))))));
        h += trip_.empty() ? "<p>No hay vía ni carretera entre los dos puntos.</p>"_t : row(trip_rail_ ? "En tren"_t : "Por carretera"_t, put_in("{} km", number(double(trip_.size() - 1) * map_.size)));
    }
    return h + "<p><button class=\"b\" a=\"measure off\">Dejar de medir</button></p>"_t;
}
}  // namespace syl
