#include "hexmap.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <utility>

namespace syl {
namespace {
struct Reader {
    std::span<const std::uint8_t> s; std::size_t at = 0; bool ok = true;
    template <class T> T get() { T v{}; if (s.size() - at < sizeof v) { ok = false; return v; } std::memcpy(&v, s.data() + at, sizeof v); at += sizeof v; return v; }
    std::string text() { const std::size_t n = get<std::uint8_t>(); if (!ok || s.size() - at < n) { ok = false; return {}; } std::string t(reinterpret_cast<const char*>(s.data() + at), n); at += n; return t; }
    template <class T> void grid(std::vector<T>& v, int n, int limit) {
        v.resize(std::size_t(n));
        if (!ok || s.size() - at < std::size_t(n)) { ok = false; return; }
        for (int i = 0; i < n; ++i) { const std::uint8_t b = s[at++]; if (b >= limit) ok = false; v[std::size_t(i)] = T(b); }
    }
};

// Words of a name, without capitals or accents: " penarroya pueblonuevo ".
std::string words(const std::string& name) {
    static constexpr std::pair<char, const char*> kFolded[] = {{'a', "\x80\x81\x82\x84\xa0\xa1\xa2\xa4"}, {'c', "\x87\xa7"}, {'e', "\x88\x89\x8a\x8b\xa8\xa9\xaa\xab"}, {'i', "\x8c\x8d\x8e\x8f\xac\xad\xae\xaf"}, {'n', "\x91\xb1"}, {'o', "\x92\x93\x94\x96\xb2\xb3\xb4\xb6"}, {'u', "\x99\x9a\x9b\x9c\xb9\xba\xbb\xbc"}};
    std::string out = " ";
    for (std::size_t i = 0; i < name.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(name[i]);
        if (c == 0xc3 && i + 1 < name.size()) { const char d = name[++i]; c = static_cast<unsigned char>(d); for (const auto& [plain, marked] : kFolded) if (std::strchr(marked, d)) c = static_cast<unsigned char>(plain); }
        else if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 0x80) out += char(c); else if (out.back() != ' ') out += ' ';
    }
    if (out.back() != ' ') out += ' ';
    for (const std::string_view article : {" el ", " la ", " los ", " las ", " els ", " les ", " l "}) if (out.size() > article.size() && out.starts_with(article)) { out.erase(0, article.size() - 1); break; }
    return out;
}
// How much a station is named after a town: 3 the same name, 2 one begins with the other, 1 the station holds
// the town's, 0 none of those. A town that ends in a neighbour's name ("Herreruela de Oropesa") is not that one's.
int likeness(const std::string& town, const std::string& station) {
    if (town == station) return 3;
    if (town.size() < 2 || station.size() < 2) return 0;
    if (station.starts_with(town) || town.starts_with(station)) return 2;
    return station.find(town) != std::string::npos;
}
}  // namespace

bool HexMap::load(std::span<const std::uint8_t> file) {
    *this = {}; Reader in{file};
    const std::uint32_t magic = in.get<std::uint32_t>();
    if (magic != 0x31584548 && magic != 0x32584548) return false;  // "HEX1", or "HEX2": narrow gauge apart, and stations
    const bool gauges = magic == 0x32584548;
    w = in.get<std::int16_t>(); h = in.get<std::int16_t>(); size = in.get<float>();
    west = in.get<float>(); const float east = in.get<float>(), south = in.get<float>(); north = in.get<float>();
    width = east - west; height = north - south;
    const int n = w * h, p = in.get<std::uint16_t>();
    if (!in.ok || w < 1 || h < 1 || n > 4'000'000 || !(size > .1f && size < 100) || p > 255) { *this = {}; return false; }
    for (int i = 0; i < p; ++i) provinces.push_back(in.text());
    in.grid(land, n, 7); in.grid(holder, n, 4); in.grid(province, n, p); in.grid(river, n, 64); in.grid(rail, n, 64); in.grid(twin, n, 64); in.grid(road, n, 64);
    if (gauges) in.grid(narrow, n, 64), in.grid(narrow_twin, n, 64); else narrow.assign(std::size_t(n), 0), narrow_twin.assign(std::size_t(n), 0);
    for (int i = 0; i < n && in.ok; ++i) elevation.push_back(in.get<std::int16_t>());
    for (int i = in.get<std::uint16_t>(); i > 0 && in.ok; --i) {
        Stream s; s.rank = in.get<std::uint8_t>();
        for (int j = in.get<std::uint16_t>(); j > 0 && in.ok; --j) { s.x.push_back(in.get<float>() - west); s.y.push_back(north - in.get<float>()); }
        streams.push_back(std::move(s));
    }
    town_at.assign(std::size_t(n), -1);
    for (int i = in.get<std::uint16_t>(); i > 0 && in.ok; --i) {
        const int c = in.get<std::int16_t>(), r = in.get<std::int16_t>(); Town t; t.hex = hex(c, r); t.people = in.get<std::uint16_t>();
        const int f = in.get<std::uint8_t>(); t.port = f & 1; t.works = f & 2; t.industry = f & 4; t.abroad = f & 8; t.name = in.text();
        if (t.hex < 0) { in.ok = false; break; }
        if (town_at[std::size_t(t.hex)] < 0) town_at[std::size_t(t.hex)] = int(towns.size());
        towns.push_back(std::move(t));
    }
    for (int i = gauges ? in.get<std::uint8_t>() : 0; i > 0 && in.ok; --i) {    // networks set apart: only the hexagons they use
        Network net; net.name = in.text(); net.narrow = in.get<std::uint8_t>() != 0; net.line.assign(std::size_t(n), 0); net.twin = net.line;
        for (std::uint32_t j = in.get<std::uint32_t>(); j > 0 && in.ok; --j) {
            const std::uint32_t at = in.get<std::uint32_t>(); const std::uint8_t line = in.get<std::uint8_t>(), twin = in.get<std::uint8_t>();
            if (at >= std::uint32_t(n) || line > 63 || (twin & ~line)) { in.ok = false; break; }
            net.line[at] = line; net.twin[at] = twin;
        }
        others.push_back(std::move(net));
    }
    for (int i = gauges ? in.get<std::uint16_t>() : 0; i > 0 && in.ok; --i) {
        const int c = in.get<std::int16_t>(), r = in.get<std::int16_t>(), g = in.get<std::uint8_t>(); Station s{in.text(), hex(c, r), std::uint8_t(g)};
        if (s.hex < 0 || g >= nets()) { in.ok = false; break; }
        stations.push_back(std::move(s));
    }
    if (!in.ok) *this = {};
    return in.ok;
}
int HexMap::next(int i, int side) const {
    const int c = i % w, r = i / w, s = r & 1;
    switch (side) { case 0: return hex(c + 1, r); case 1: return hex(c + s, r - 1); case 2: return hex(c + s - 1, r - 1); case 3: return hex(c - 1, r); case 4: return hex(c + s - 1, r + 1); default: return hex(c + s, r + 1); }
}
int HexMap::at(float px, float py) const {
    const float r0 = py / row() - .667f; int best = -1; float bd = size * size * .36f;
    for (int r = int(std::floor(r0)); r <= int(std::floor(r0)) + 1; ++r) for (int k = 0; k < 2; ++k) {
        const int i = hex(int(std::floor(px / size - .5f - .5f * float(r & 1))) + k, r); if (i < 0) continue;
        const float dx = x(i) - px, dy = y(i) - py, d = dx * dx + dy * dy; if (d < bd) bd = d, best = i;
    }
    return best;
}
// The projection of tools/hexmap.py: Lambert conformal conic, true at 37.5 N and 42 N, in kilometres
// from 40 N 3 W.
int HexMap::place(double lat, double lon) const {
    if (!(lat > -85 && lat < 85 && lon >= -180 && lon <= 180)) return -1;
    constexpr double kEarth = 6371, kDegree = 3.14159265358979323846 / 180;
    auto tn = [](double d) { return std::tan(45 * kDegree + d * kDegree / 2); };
    const double cn = std::log(std::cos(37.5 * kDegree) / std::cos(42 * kDegree)) / std::log(tn(42) / tn(37.5));
    const double cf = std::cos(37.5 * kDegree) * std::pow(tn(37.5), cn) / cn;
    const double r = kEarth * cf / std::pow(tn(lat), cn), r0 = kEarth * cf / std::pow(tn(40), cn), a = cn * (lon + 3) * kDegree;
    return at(float(r * std::sin(a) - double(west)), float(double(north) - (r0 - r * std::cos(a))));
}
int HexMap::distance(int a, int b) const {
    const int ra = a / w, rb = b / w, qa = a % w - (ra - (ra & 1)) / 2, qb = b % w - (rb - (rb & 1)) / 2;
    return (std::abs(qa - qb) + std::abs(ra - rb) + std::abs(qa + ra - qb - rb)) / 2;
}
int HexMap::near_town(int i) const {
    if (i < 0) return -1;
    if (town_at[std::size_t(i)] >= 0) return town_at[std::size_t(i)];
    std::vector<int> q{i}; std::vector<int> seen{i};       // rings outwards; there is a village every few hexagons
    for (std::size_t j = 0; j < q.size() && q.size() < 1500; ++j) for (int d = 0; d < 6; ++d) {
        const int m = next(q[j], d); if (m < 0 || std::find(seen.begin(), seen.end(), m) != seen.end()) continue;
        if (town_at[std::size_t(m)] >= 0) return town_at[std::size_t(m)];
        seen.push_back(m); q.push_back(m);
    }
    return -1;
}
int HexMap::yard(int i, int net) const {
    if (i < 0 || i >= hexes() || net < 0 || net >= nets()) return -1;
    const auto& track = line(net);
    if (track[std::size_t(i)]) return i;
    const int town = town_at[std::size_t(i)]; int best = -1, most = -1;
    const std::string name = town >= 0 ? words(towns[std::size_t(town)].name) : std::string();
    for (const Station& s : stations) {                    // the one named most like the town, else the first written
        if (s.net != net || !track[std::size_t(s.hex)] || distance(i, s.hex) != 1) continue;
        const int like = town >= 0 ? likeness(name, words(s.name)) : 0;
        if (like > most) best = s.hex, most = like;
    }
    return best;
}
std::vector<int> HexMap::route(int a, int b, const std::vector<std::uint8_t>& lines) const {
    if (a < 0 || b < 0 || lines.size() != std::size_t(hexes())) return {};
    std::vector<int> from(std::size_t(hexes()), -1), q{a}; from[std::size_t(a)] = a;
    for (std::size_t j = 0; j < q.size() && from[std::size_t(b)] < 0; ++j) for (int d = 0; d < 6; ++d) if (lines[std::size_t(q[j])] >> d & 1) {
        const int m = next(q[j], d); if (m >= 0 && from[std::size_t(m)] < 0) from[std::size_t(m)] = q[j], q.push_back(m);
    }
    if (from[std::size_t(b)] < 0) return {};
    std::vector<int> p{b}; while (p.back() != a) p.push_back(from[std::size_t(p.back())]);
    std::reverse(p.begin(), p.end());
    return p;
}
}  // namespace syl
