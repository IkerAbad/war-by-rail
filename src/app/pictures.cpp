// Everything drawn by hand: the map, the trains, the links of the production
// chain and the poster of the start screen.
#include "app.hpp"
#include "atlas.hpp"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <iterator>
#include <numbers>

namespace syl {
namespace {
constexpr double kDry = 15;                                // Game::strength: with less ammunition a division fights at less than half
constexpr double kStarved = 15;                            // Game::supply: with less food morale falls every week
}

// The figures of a unit: the cards of the map and the panels count the same way.
std::string men_of(double men) { return number(std::round(men / 10) * 10); }
// Days until it drops to kDry with what the rules spend each week when nobody fights (Game::supply); a battle takes much more.
int quiet_days(const Unit& n, bool front) { return int(std::max(0., n.ammo - kDry) / ((front ? 9 : 2) * (n.care == kSaving ? .6 : 1)) * 7 + 1e-6); }
int food_days(const Unit& n) { return int(std::max(0., n.food - kStarved) / (24 * (n.care == kSaving ? .6 : 1)) * 7 + 1e-6); }
std::string days_of(int d) { return d > 99 ? "+99" : std::to_string(d); }
std::string morale_word(double m) {                        // from best to worst; the card only speaks below 35
    static constexpr const char* word[] = {"con ganas de atacar", "firme", "cansada", "inquieta", "a punto de romperse", "en desbandada"};
    return tr(word[m >= 85 ? 0 : m >= 70 ? 1 : m >= 55 ? 2 : m >= 35 ? 3 : m >= 15 ? 4 : 5]);
}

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

struct Rect { float x0, y0, x1, y1; };
float overlap(const Rect& a, const Rect& b) { return std::max(0.f, std::min(a.x1, b.x1) - std::max(a.x0, b.x0)) * std::max(0.f, std::min(a.y1, b.y1) - std::max(a.y0, b.y0)); }

Rect moved(const Rect& r, float x, float y) { return {r.x0 + x, r.y0 + y, r.x1 + x, r.y1 + y}; }

Point name_shift(int z) { return {map().zones[std::size_t(z)].key == "cas" ? -24.f : 0.f, 32}; }   // from the middle of the zone, in units of u
float name_size(int z) { return map().zones[std::size_t(z)].value >= 3 ? 21.f : 17.5f; }
Rect name_box(int z, float k, float u) {                   // on a map drawn at scale k from the corner of the window
    const ZoneInfo& i = map().zones[std::size_t(z)]; const float fs = name_size(z) * u, w = Canvas::width(i.name, fs, i.value >= 3 ? 700 : 600) / 2 + 2 * u, x = i.pos.x * k + name_shift(z).x * u, y = i.pos.y * k + name_shift(z).y * u;
    return {x - w, y - fs * .8f, x + w, y + fs * .28f};
}
// Whether a box is inside the border of a zone, in one look: how many squares of the map touch the border or lie outside,
// added up from the corner. Exact to kCell units of the map, and always on the safe side.
class Inside {
    static constexpr float kCell = 1.5f; float x0_ = 1e9f, y0_ = 1e9f; int w_ = 0, h_ = 0; std::vector<int> sum_;
public:
    explicit Inside(std::span<const Vec> zone) {
        float x1 = -1e9f, y1 = -1e9f; for (Vec v : zone) x0_ = std::min(x0_, v.x), y0_ = std::min(y0_, v.y), x1 = std::max(x1, v.x), y1 = std::max(y1, v.y);
        w_ = int((x1 - x0_) / kCell) + 1; h_ = int((y1 - y0_) / kCell) + 1; const std::size_t row = std::size_t(w_) + 1; std::vector<char> out(std::size_t(w_ * h_), 1);
        for (int y = 0; y < h_; ++y) {                     // a line through the middle of each row of squares, between the borders it crosses
            const float at = y0_ + (float(y) + .5f) * kCell; std::vector<float> cross;
            for (std::size_t i = 0, j = zone.size() - 1; i < zone.size(); j = i++) if ((zone[i].y > at) != (zone[j].y > at)) cross.push_back((zone[j].x - zone[i].x) * (at - zone[i].y) / (zone[j].y - zone[i].y) + zone[i].x);
            std::sort(cross.begin(), cross.end());
            for (std::size_t i = 1; i < cross.size(); i += 2) for (int x = int((cross[i - 1] - x0_) / kCell); x <= std::min(w_ - 1, int((cross[i] - x0_) / kCell)); ++x) out[std::size_t(y * w_ + x)] = 0;
        }
        for (std::size_t i = 0, j = zone.size() - 1; i < zone.size(); j = i++) {
            const Vec d = zone[i] - zone[j]; const int n = int(std::hypot(d.x, d.y) / kCell * 4) + 1;
            for (int t = 0; t <= n; ++t) { const Vec q = zone[j] + d * (float(t) / float(n)); out[std::size_t(std::min(h_ - 1, int((q.y - y0_) / kCell)) * w_ + std::min(w_ - 1, int((q.x - x0_) / kCell)))] = 1; }
        }
        sum_.assign(row * (std::size_t(h_) + 1), 0);
        for (std::size_t y = 0; y < std::size_t(h_); ++y) for (std::size_t x = 0; x < std::size_t(w_); ++x) sum_[(y + 1) * row + x + 1] = sum_[y * row + x + 1] + sum_[(y + 1) * row + x] - sum_[y * row + x] + out[y * std::size_t(w_) + x];
    }
    bool holds(const Rect& r) const {                      // in units of the map
        if (r.x0 < x0_ || r.y0 < y0_) return false;
        const int a = int((r.x0 - x0_) / kCell), b = int((r.y0 - y0_) / kCell), c = int((r.x1 - x0_) / kCell) + 1, d = int((r.y1 - y0_) / kCell) + 1; if (c > w_ || d > h_) return false;
        auto at = [&](int x, int y) { return sum_[std::size_t(y) * (std::size_t(w_) + 1) + std::size_t(x)]; }; return at(c, d) - at(a, d) - at(c, b) + at(a, b) == 0;
    }
};

// --- unit cards: NATO signs, and figures instead of bars. Lengths are in units of u.
Battalion arm(const Mix& m) {                              // what the unit mostly is; a few tanks are enough to make it armoured
    int size = 0; for (auto [b, c] : m) size += c;
    if (m.count(kTankBn) * 5 >= size) return kTankBn;
    for (Battalion b : {kArtillery, kCavalry, kAntiTank, kSappers, kMgBn, kTrucks, kMedics, kMilitia}) if (m.count(b) * 2 >= size) return b;
    return m.count(kMilitia) > m.count(kInfantry) ? kMilitia : kInfantry;
}
// The rules keep neither size nor number: both are read from the name, and left out when it does not say.
int size_marks(const Unit& n) { return n.name.find("Brigad") != std::string::npos ? 1 : n.name.find("Divisi") != std::string::npos ? 2 : 0; }  // X, XX
std::string number_of(const Unit& n) {
    std::size_t i = n.name.find_first_not_of("0123456789"); if (i && i != std::string::npos) return n.name.substr(0, i);
    i = n.name.find_first_not_of("IVXLC"); return i && i != std::string::npos && n.name[i] == ' ' ? n.name.substr(0, i) : "";
}
enum Detail { kSign, kRow, kNarrow, kFigures, kWarned, kNamed };   // how much a card says: the frame alone, figures beside it in one line, below it, number, words, name
struct Card {
    std::string name; Side side; bool own, marked; int days; double men, ammo, manned; bool spent = false; int size = 0; std::string number{}; Battalion arm{}; int many = 1, worse = 0, most = 0;  // manned: the share of its men it has; many: units in one card, how many of them are in trouble (the enemy: with casualties) and the days of the best supplied
    Detail detail = kSign; float head = 0, w = 0, h = 0, tab = 0;  // head: room above the frame for the size
    std::string why{}, icons{};                            // what puts it in trouble: words, and an icon for each reason
    std::string state() const { return own ? "" : manned > 75 ? "" : manned > 45 ? "con bajas"_t : "muy castigada"_t; }  // all that is known of the enemy
    std::string words() const { const auto s = state(); return many > 1 && !s.empty() ? put_in("{} de {}"_t, worse, many) + " " + s : s; }
    std::string days_text() const { return many > 1 && most != days ? put_in("{} a {} d"_t, days_of(days), days_of(most)) : days_of(days) + " d"; }
    std::string tag() const { return many > 1 || detail >= kWarned ? why : ""; }   // the words after the icons
};
Card make_card(const Unit& n, bool own, bool marked, bool front) {
    Card k{n.name, n.side, own, marked, own ? quiet_days(n, front) : 0, stats(n.mix).men * n.men / 100, n.ammo, n.men}; k.size = size_marks(n); k.number = number_of(n); k.arm = arm(n.mix); if (!own) return k;
    k.spent = !n.ready;
    std::string mood = morale_word(n.morale); mood[0] = char(std::toupper(static_cast<unsigned char>(mood[0])));
    auto reason = [&](bool bad, std::string why, char icon) { if (bad) { if (k.why.empty()) k.why = std::move(why); k.icons += icon; } };
    reason(n.ammo < 25, n.ammo < kDry ? "Sin munición"_t : "Poca munición"_t, 'e'); reason(n.food < 20, "Con hambre"_t, 'f'); reason(n.morale < 35, mood, 'H'); reason(n.men < 35, "Diezmada"_t, 'g');
    return k;
}
// All the units of a zone in one card, when there is no room for each: how many, the men of all, the days of the worst
// and of the best supplied, and how many are in trouble, so that it never looks as if all of them were.
Card join(const std::vector<Card>& all) {
    Card k = *std::min_element(all.begin(), all.end(), [](const Card& a, const Card& b) { return std::pair(a.days, a.ammo) < std::pair(b.days, b.ammo); });
    k.many = int(all.size()); k.number = "×" + std::to_string(k.many); k.men = 0; k.icons.clear(); k.why.clear(); k.most = k.days; double full = 0;
    std::array<int, 16> arms{};
    for (const Card& c : all) {
        k.men += c.men; full += c.men / std::max(1., c.manned); k.most = std::max(k.most, c.days); k.worse += c.own ? !c.icons.empty() : !c.state().empty();
        k.spent = k.spent && c.spent; k.marked = k.marked || c.marked; if (c.size != k.size) k.size = 0;
        if (++arms[std::size_t(c.arm)] > arms[std::size_t(k.arm)]) k.arm = c.arm;
    }
    if (k.own) k.manned = k.men / std::max(1., full); else for (const Card& c : all) k.manned = std::min(k.manned, c.manned);   // the words of the enemy are about the worst
    for (char i : std::string("efHg")) for (const Card& c : all) if (c.icons.find(i) != std::string::npos) { k.icons += i; break; }
    if (k.own && k.worse) k.why = put_in("{} de {}"_t, k.worse, k.many);
    return k;
}
constexpr float kFrameW = 25, kFrameH = 15.5f, kTab = 12, kRowW = 20, kRowH = 11.5f;
float tab_height(const Card& k) { return k.icons.empty() || k.detail == kRow ? 0 : kTab - 1; }
float tag_width(const Card& k, float u) { return !tab_height(k) ? 0 : float(k.icons.size()) * 11 + 2 + (k.tag().empty() ? 0 : Canvas::width(k.tag(), 11.5f * u, 700) / u + 4); }
float row_tag(const Card& k, float u) { return k.icons.empty() ? 0 : float(k.icons.size()) * 11 + (k.many > 1 ? Canvas::width(k.why, 11.5f * u, 700) / u + 3 : 0); }   // at the end of a card of one line
void fit(Card& k, Detail d, float head, float u) {
    auto wide = [&](const std::string& s, float size) { return Canvas::width(s, size * u, 700) / u; };
    k.detail = d; k.head = head; k.w = kFrameW + 6; k.h = head + kFrameH + 3.5f; const std::string& no = k.number;
    if (k.many > 1 && d < kFigures) k.w += wide(no, 15) + 3;
    if (d == kRow && !k.own) k.detail = kSign;
    k.tab = tag_width(k, u);
    if (k.detail == kRow) k.head = 0, k.h = kRowH + 3, k.w = kRowW + 12 + wide(men_of(k.men), 12.5f) + wide(k.days_text(), 12.5f) + row_tag(k, u) + (k.many > 1 ? wide(no, 12.5f) + 3 : 0);
    if (d == kNarrow && k.own) k.h += 23.5f, k.w = std::max(k.w, std::max(wide(men_of(k.men), 12.5f), wide(k.days_text(), 12.5f)) + 6);
    if (d < kFigures) return;
    if (!no.empty()) k.w += wide(no, 15) + 3;
    if (k.own) k.h += 12.5f, k.w = std::max(k.w, wide(men_of(k.men), 12.5f) + wide(k.days_text(), 12.5f) + 21);
    else if (const auto s = k.words(); !s.empty()) k.h += 12.5f, k.w = std::max(k.w, wide(s, 11.5f) + 7);
    if (d == kNamed) {
        k.h += k.own ? 23 : 12.5f; k.w = std::max(k.w, wide(tr(k.name), 12.5f) + 7);
        if (k.own) k.w = std::max({k.w, kFrameW + 11 + (no.empty() ? 0 : wide(no, 15) + 5) + wide(put_in("{} hombres"_t, men_of(k.men)), 12.5f), wide(put_in("Munición: {} días"_t, days_of(k.days)), 12.5f) + 8, wide("si no combate"_t, 11.5f) + 8});
    }
    if (d >= kWarned) k.w = std::max(k.w, k.tab);
}
void arm_sign(Canvas& c, Battalion b, Vec p, float w, float h, float u) {   // inside the frame with its corner at p
    const float t = 1.7f * u; const Ink k{kInk}; auto at = [&](float x, float y) { return Vec{p.x + x * w, p.y + y * h}; };
    switch (b) {
        case kCavalry: c.line(at(0, 1), at(1, 0), t, k); break;
        case kArtillery: c.circle(at(.5f, .5f), h * .24f, k); break;
        case kTankBn: c.frame(p.x + w * .16f, p.y + h * .22f, w * .68f, h * .56f, h * .28f, t, k); break;
        case kMgBn: c.line(at(.5f, .14f), at(.5f, .86f), t, k); c.line(at(.34f, .86f), at(.66f, .86f), t, k); c.line(at(.38f, .4f), at(.5f, .12f), t, k); c.line(at(.62f, .4f), at(.5f, .12f), t, k); break;
        case kSappers: c.line(at(.22f, .3f), at(.78f, .3f), t, k); for (float x : {.25f, .5f, .75f}) c.line(at(x, .3f), at(x, .76f), t, k); break;
        case kAntiTank: c.line(at(0, 1), at(.5f, 0), t, k); c.line(at(1, 1), at(.5f, 0), t, k); break;
        case kTrucks: c.ring(at(.5f, .5f), h * .34f, t, k); for (float a : {0.f, .785f, 1.571f, 2.356f}) { const Vec d{std::cos(a) * h * .34f, std::sin(a) * h * .34f}; c.line(at(.5f, .5f) - d, at(.5f, .5f) + d, t * .6f, k); } break;
        case kMedics: c.line(at(.5f, 0), at(.5f, 1), t, k); c.line(at(0, .5f), at(1, .5f), t, k); break;
        default: c.line(at(0, 0), at(1, 1), t, k); c.line(at(0, 1), at(1, 0), t, k);   // infantry, and militia too
    }
}
void draw_card(Canvas& c, const Card& k, Vec p, float u) {
    const float w = k.w * u, h = k.h * u; const bool spent = k.spent, bad = !k.icons.empty(); const Battalion b = k.arm;
    if (k.marked) c.box(p.x - 3 * u, p.y - 3 * u, w + 6 * u, h + 6 * u, 0, {kInk}), c.box(p.x - 2 * u, p.y - 2 * u, w + 4 * u, h + 4 * u, 0, {0xf0c04a});
    else if (!spent) c.box(p.x + 1.6f * u, p.y + 1.6f * u, w, h, 0, {kInk, .4f});
    c.box(p.x, p.y, w, h, 0, {kInk}); c.box(p.x + u, p.y + u, w - 2 * u, h - 2 * u, 0, {kSideLook[k.side].plate});
    c.box(p.x + u, p.y + u, w - 2 * u, u, 0, {0xffffff, .3f}); c.box(p.x + u, p.y + u, u, h - 2 * u, 0, {0xffffff, .2f}); c.box(p.x + u, p.y + h - 2 * u, w - 2 * u, u, 0, {0x000000, .3f});
    if (spent) c.box(p.x, p.y, w, h, 0, {0x3a3d30, .45f});
    const Ink pale{kSideLook[k.side].ink}, amber{kSideLook[k.side].low};
    auto put = [&](const std::string& s, float x, float y, float size, Ink ink, Align a = Align::kLeft) { return c.text(s, {p.x + x * u, p.y + y * u}, size * u, 700, ink, a) / u; };
    auto figure = [&](const std::string& s, float x, float y, bool wrong, bool low, Align a = Align::kLeft) {   // a wrong one is written in red on paper
        if (wrong) { const float l = Canvas::width(s, 12.5f * u, 700) / u, left = a == Align::kLeft ? x : x - l; c.box(p.x + (left - 1.5f) * u, p.y + (y - 10) * u, (l + 3) * u, 11.5f * u, 0, {0xf0e8cd}); }
        return put(s, x, y, 12.5f, wrong ? Ink{0xa81a0c} : low ? amber : pale, a);
    };
    auto frame = [&](Vec f, float fw, float fh) { c.box(f.x, f.y, fw * u, fh * u, 0, {b == kMilitia ? 0xb0a06cu : 0xf0e8cdu, spent ? .75f : 1}); arm_sign(c, b, f, fw * u, fh * u, u); c.frame(f.x, f.y, fw * u, fh * u, 0, 1.5f * u, {kInk}); };
    const bool wrong = k.ammo < 25, low = k.ammo < 50; const Ink paper{k.ammo < kDry ? 0xc4210fu : 0xf7f0d9u}, ink{k.ammo < kDry ? 0xffffffu : 0xa81a0cu};   // the tag of a unit in trouble
    if (k.detail == kRow) {                                // all in one line, the reasons at its end
        frame(p + Vec{1.5f, 1.5f} * u, kRowW, kRowH); float x = kRowW + 4.5f; const float end = k.w - 3 - row_tag(k, u);
        if (k.many > 1) x += put(k.number, x, k.h - 2.9f, 12.5f, pale) + 3;
        figure(men_of(k.men), x, k.h - 2.9f, k.manned < 35, k.manned < 60); figure(k.days_text(), end, k.h - 2.9f, wrong, low, Align::kRight);
        if (bad) c.box(p.x + (end + 2) * u, p.y + u, (k.w - end - 3) * u, h - 2 * u, 0, paper);
        for (std::size_t i = 0; i < k.icons.size(); ++i) c.icon(k.icons[i], {p.x + (end + 7.5f + float(i) * 11) * u, p.y + h / 2}, 10 * u, ink);
        if (bad && k.many > 1) put(k.why, end + 3.5f + float(k.icons.size()) * 11, k.h - 3.2f, 11.5f, ink);
        return;
    }
    float y = k.head; if (k.detail == kNamed) { put(tr(k.name), 3.5f, 11.5f, 12.5f, pale); y += 12.5f; }
    const float middle = k.detail < kFigures && k.many == 1 ? k.w / 2 : 3 + kFrameW / 2; const Vec f{p.x + (middle - kFrameW / 2) * u, p.y + y * u};
    if (k.head > 4) for (int i = 0, m = k.size; i < m; ++i) {   // X brigade, XX division
        const Vec q{p.x + (middle + (float(i) - float(m - 1) / 2) * 6.5f) * u, p.y + (y - 4.2f) * u}; const float r = 2.7f * u;
        c.line(q + Vec{-r, -r}, q + Vec{r, r}, 1.5f * u, pale); c.line(q + Vec{-r, r}, q + Vec{r, -r}, 1.5f * u, pale);
    }
    frame(f, kFrameW, kFrameH);
    float x = 3 + kFrameW + 3.5f; const float foot = k.h - 3.6f;
    if (k.detail >= kFigures || k.many > 1) if (const auto& no = k.number; !no.empty()) x += put(no, x, y + 13.2f, 15, pale) + 4;
    if (!k.own) { if (k.detail >= kFigures) put(k.words(), 3.5f, foot, 11.5f, pale); }
    else if (k.detail == kNarrow) {
        const auto d = k.days_text(); const auto half = [&](const std::string& t) { return k.w / 2 - Canvas::width(t, 12.5f * u, 700) / u / 2; };
        figure(men_of(k.men), half(men_of(k.men)), foot - 11.5f, k.manned < 35, k.manned < 60); figure(d, half(d), foot, wrong, low);
    } else if (k.detail == kNamed) {
        figure(put_in("{} hombres"_t, men_of(k.men)), x + 1, y + 12.5f, k.manned < 35, k.manned < 60);
        figure(put_in("Munición: {} días"_t, days_of(k.days)), 4, foot - 10.5f, wrong, low); put("si no combate"_t, 4, foot, 11.5f, pale);
    } else if (k.detail >= kFigures) {
        figure(men_of(k.men), 3.5f, foot, k.manned < 35, k.manned < 60); const auto d = k.days_text(); const float l = Canvas::width(d, 12.5f * u, 700) / u;
        figure(d, k.w - 3.5f, foot, wrong, low, Align::kRight); c.icon('e', {p.x + (k.w - 9.5f - l) * u, p.y + (foot - 4.2f) * u}, 10 * u, pale);
    }
    if (!bad) return;
    const float tw = k.tab; float tx = p.x + std::max(0.f, k.w - tw) / 2 * u; const float ty = p.y - (kTab - 1) * u;   // in trouble: a paper tag on the top edge
    c.box(tx, ty, tw * u, kTab * u, 0, {kInk}); c.box(tx + u, ty + u, (tw - 2) * u, (kTab - 2) * u, 0, paper);
    tx += 6.5f * u;
    for (char i : k.icons) c.icon(i, {tx, ty + kTab / 2 * u}, 10 * u, ink), tx += 11 * u;
    if (!k.tag().empty()) c.text(k.tag(), {tx - 4 * u, ty + 9.8f * u}, 11.5f * u, 700, ink, Align::kLeft);
}
// The cards of one zone, packed together.
struct Group {
    std::vector<Card> cards; std::vector<Vec> at; float w = 0, h = 0; // places from the corner of the group
    void pack(int columns) {
        at.clear(); w = h = 0; const int n = int(cards.size());
        for (int i = 0; i < n; i += columns) {
            float x = 0, row = 0, tab = 0;
            for (int j = i; j < std::min(n, i + columns); ++j) tab = std::max(tab, tab_height(cards[std::size_t(j)]));
            for (int j = i; j < std::min(n, i + columns); ++j) { const Card& k = cards[std::size_t(j)]; at.push_back({x, h + tab}); x += std::max(k.w, k.tab) + 2; row = std::max(row, k.h); }
            w = std::max(w, x - 2); h += tab + row + 2;
        }
        h -= 2;
    }
};
struct Ground { const Inside* zone; Vec middle; float u, k; bool below, close; std::vector<Rect> taken, busy; };   // where a group may go: inside the border, never over what is taken, better not over what is busy, and close to the name, above it or below
struct Place { int zone = -1; Group group; Vec at; float v = 1, cost = 1e18f; Rect box() const { return {at.x - v, at.y - v, at.x + (group.w + 1) * v, at.y + (group.h + 1) * v}; } bool each() const { return group.cards.front().detail > kSign && group.cards.front().many == 1; } };
// The best place for a group drawn at scale v, and how much its cards can say there. What does not fit inside the
// border, or would cover a name or another card, is never used: the cards say less, or become one for all.
Place settle(const std::vector<Card>& cards, int most, float head, const Ground& land, float v) {
    struct Step { float x, y, cost; };
    static const std::vector<Step> steps = [] {
        std::vector<Step> r; for (int x = -20; x <= 20; ++x) for (int y = -24; y <= 26; ++y) { const float a = float(x) * 5, b = float(y) * 5; r.push_back({a, b, std::hypot(a, b) + (b > 0 ? 25.f : 0.f)}); }
        std::stable_sort(r.begin(), r.end(), [](const Step& a, const Step& b) { return a.cost < b.cost; }); return r;
    }();
    constexpr float kLess[] = {400, 110, 70, 40, 0, 0};    // what it costs to say no more than this
    Group g; g.cards = cards;
    const float stride = std::max(1.f, land.k / .8f / v) * v; const int n = int(g.cards.size()); Place best; best.v = v;   // places spread with the map
    const Card all = join(g.cards);
    auto fits = [&](Vec at) {
        for (std::size_t j = 0; j < g.cards.size(); ++j) { const Card& c = g.cards[j]; const Vec a = at + g.at[j] * v; const float i = 1 / land.k; if (!land.zone->holds({a.x * i, (a.y - tab_height(c) * v) * i, (a.x + std::max(c.w, c.tab) * v) * i, (a.y + c.h * v) * i})) return false; }
        return true;
    };
    auto search = [&](float look) {
        const Vec from = land.middle + Vec{-g.w / 2 * v, land.below ? 38 * land.u : 13 * land.u - g.h * v};
        for (const Step& s : steps) {
            float cost = look + s.cost; if (cost >= best.cost) return;
            const Vec at = from + Vec{s.x, s.y} * stride; const Rect r{at.x - v, at.y - v, at.x + (g.w + 1) * v, at.y + (g.h + 1) * v};
            if (!fits(at) || std::any_of(land.taken.begin(), land.taken.end(), [&](const Rect& o) { return overlap(r, o) > 0; })) continue;
            for (const Rect& o : land.busy) if (const float over = overlap(r, o) / (v * v); over > 0) cost += 600 + over;
            if (cost < best.cost) best.cost = cost, best.group = g, best.at = at;
        }
    };
    for (int d = most; d >= kSign; --d) {
        const float less = d < most ? kLess[d] + 4 * float(most - d) : 0; if (less >= best.cost) break;
        for (Card& c : g.cards) fit(c, Detail(d), head, v);
        for (int columns = 1; columns <= n; ++columns) g.pack(columns), search(less);
    }
    if (n > 1) for (const Detail d : {kFigures, kNarrow, kRow, kSign}) if (d <= most) {   // one card for all
        g.cards = {all}; fit(g.cards[0], d, head, v); g.pack(1); search(d == kSign ? 900 : (land.close ? 300 : 500) + float(kFigures - d) * 15);
    }
    if (best.group.cards.empty()) best.group = g, best.at = land.middle;
    return best;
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
        const Layer was = layer_; const auto on_map = hits_; layer_ = i->kind == Kind::kBattle || i->kind == Kind::kStrike ? Layer::kTroops : Layer::kSupply; cam_ready_ = true;
        draw_map(c, size); cam_ = keep; layer_ = was; hits_ = on_map;
    }
}

void App::draw_map(Canvas& c, Rml::Vector2f size) {
    const MapInfo& M = map();
    if (!cam_ready_) home_camera();
    const float k = cam_.k, dp = ctx_->GetDensityIndependentPixelRatio(), u = symbol_size();
    auto S = [&](Point p) { return Vec{p.x * k + cam_.x, p.y * k + cam_.y}; };
    auto line = [&](const std::vector<Point>& p) { std::vector<Vec> v; v.reserve(p.size()); for (Point q : p) v.push_back(S(q)); return v; };
    const Side me = g_.player; const bool supply = layer_ == Layer::kSupply;
    c.box(0, 0, size.x, size.y, 0, {0x8e9270}); hits_.clear();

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
        else if (!own) c.mesh(shape[z], triangles_[z], {kSideLook[other(me)].plate, .34f});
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

    auto seen = [&](int z) { return g_.owns(z, me) || g_.home.spies_until > g_.week || std::any_of(M.next[z].begin(), M.next[z].end(), [&](auto& n) { return g_.owns(n.zone, me); }); };
    std::vector<Rect> cards;                               // where the unit cards are, for what is drawn later

    if (tool_ < 0) for (const Incident& i : g_.incidents) if (marked_on_map(i) && !i.repelled && i.kind != Kind::kBattle) {   // smoke, under the cards
        const Vec p = S(spot(i)); c.circle(p + Vec{7 * u, -15 * u}, 9 * u, {0x3a3a3a, .28f}); c.circle(p + Vec{13 * u, -26 * u}, 11 * u, {0x3a3a3a, .2f}); c.circle(p + Vec{21 * u, -39 * u}, 13 * u, {0x3a3a3a, .13f});
    }

    // Unit cards: the cards of a zone never leave it, because pressing them selects what is under them. They take the
    // place nearest to the name where the most telling cards cover nothing else. It is worked out as if the map began
    // at the corner of the window, so dragging it does not move them, and only when something in it changes.
    {
        const float full = std::min(u, std::max(.95f * dp, .8f));   // the cards stop growing before the map does, so that coming closer makes room for figures
        auto readable = [](float v) { return v * 12.5f >= 8.6f; }; const Detail most = k / dp > 1.1f ? kNamed : readable(full) ? kWarned : kSign;   // figures too small to read are not written
        struct Crowd { int zone; bool own; float head; std::vector<Card> cards; }; std::vector<Crowd> crowds; std::vector<Rect> busy, taken;
        auto corner = [&](int z) { const Point p = M.zones[std::size_t(z)].pos; return Vec{p.x * k, p.y * k}; };
        for (int z = 0; z < kZones; ++z) {
            const Vec p = corner(z); const int here = g_.stacked(z); const bool own = g_.owns(z, me); taken.push_back(name_box(z, k, u));
            if (supply && own) {
                int t = 0; for (const Site& s : g_.log.sites) t += s.zone == z;
                for (const Work& x : g_.log.works) t += x.job == Job::kBuild && x.zone == z;
                const float w = t ? float(t > 4 ? (t + 1) / 2 : t) * 16 * u : 6 * u; busy.push_back({p.x - w, p.y - (t > 4 ? 47 : t ? 30 : 6) * u, p.x + w, p.y + (t > 4 ? 16 : t ? 2 : 6) * u});
            }
            if (!here) continue;
            if (!seen(z)) { busy.push_back({p.x - 14 * u, p.y - 24 * u, p.x + 14 * u, p.y + 4 * u}); continue; }
            Crowd& d = crowds.emplace_back(Crowd{z, own, 3, {}});
            for (int i : g_.units_in(z)) { const Unit& n = g_.units[std::size_t(i)]; d.cards.push_back(make_card(n, own, own && !supply && zone_ == z && marked_.count(n.id), g_.front(z))); if (size_marks(n)) d.head = 9; }
        }
        if (g_.madrid_lines < 3) { const Vec p = corner(kMadrid); busy.push_back({p.x - 30 * u, p.y + 39 * u, p.x + 30 * u, p.y + 48 * u}); cards.push_back(moved(busy.back(), cam_.x, cam_.y)); }
        if (tool_ < 0) for (const Incident& i : g_.incidents) if (marked_on_map(i)) { const Point p = spot(i); const float r = (mark_radius(i) + 2.5f) * u; busy.push_back({p.x * k - r, p.y * k - r, p.x * k + r, p.y * k + r}); }
        std::stable_sort(crowds.begin(), crowds.end(), [](const Crowd& a, const Crowd& b) { return std::pair(a.own, a.cards.size()) > std::pair(b.own, b.cards.size()); });   // yours choose first

        std::string key; auto note = [&](const auto& x) { key.append(reinterpret_cast<const char*>(&x), sizeof x); };   // all that the places depend on
        note(k); note(u); note(full); note(supply); for (const auto* l : {&busy, &taken}) { note(l->size()); for (const Rect& r : *l) note(r); }
        for (const Crowd& d : crowds) { note(d.zone); for (const Card& x : d.cards) { note(x.own); note(x.marked); note(x.spent); note(x.size); note(x.arm); note(x.days); note(x.men); note(x.ammo); note(x.manned); for (const std::string& t : {std::string(tr(x.name)), x.number, x.why, x.icons, x.state()}) key += t, key += '\n'; } }
        static std::array<std::pair<std::string, std::vector<Place>>, 2> memo;   // the map, and the close look at an incident beside it
        static const std::vector<Inside> land_of(shapes_.begin(), shapes_.end());
        if (memo[1].first == key) std::swap(memo[0], memo[1]);
        if (memo[0].first != key) {
            std::swap(memo[0], memo[1]); memo[0].first = key; std::vector<Place>& places = memo[0].second; places.clear();
            for (const Crowd& d : crowds) {
                const bool low = supply && d.own, close = k / dp > .9f; const int top = low ? std::min<int>(most, close ? kFigures : kSign) : int(most);   // low: under the name, with the buildings above
                Ground land{&land_of[std::size_t(d.zone)], corner(d.zone), u, k, low, close, {}, {}}; const Vec p = land.middle; const float reach = 290 * std::max(full, k / .8f);
                auto near = [&](const Rect& r) { return r.x1 > p.x - reach && r.x0 < p.x + reach && r.y1 > p.y - reach && r.y0 < p.y + reach; };
                std::copy_if(busy.begin(), busy.end(), std::back_inserter(land.busy), near); std::copy_if(taken.begin(), taken.end(), std::back_inserter(land.taken), near);
                Place best = settle(d.cards, top, d.head, land, full);
                if (d.own && top > kSign) for (float less : {.93f, .865f, .8f}) if (!best.each() && readable(full * less)) if (Place q = settle(d.cards, top, d.head, land, full * less); q.each()) best = std::move(q);   // men and days matter more than the size of the card
                for (float less : {.85f, .7f, .55f}) if (best.cost > 1e17f) best = settle(d.cards, kSign, d.head, land, full * less);
                best.zone = d.zone; taken.push_back(best.box()); places.push_back(std::move(best));
            }
        }
        for (const Place& q : memo[0].second) {
            const Rect r = moved(q.box(), cam_.x, cam_.y); cards.push_back(r); if (r.x0 > size.x || r.y0 > size.y || r.x1 < 0 || r.y1 < 0) continue;
            for (std::size_t j = 0; j < q.group.cards.size(); ++j) {
                const Card& x = q.group.cards[j]; const Vec at = Vec{cam_.x, cam_.y} + q.at + q.group.at[j] * q.v; draw_card(c, x, at, q.v);
                hits_.push_back({at.x, at.y - tab_height(x) * q.v, at.x + std::max(x.w, x.tab) * q.v, at.y + x.h * q.v});
            }
        }
        c.layer();
    }

    for (int z = 0; z < kZones; ++z) {
        const ZoneInfo& i = M.zones[z]; const Vec p = S(i.pos); const auto here = g_.units_in(z); const bool own = g_.owns(z, me);
        if (p.x < -120 || p.y < -80 || p.x > size.x + 120 || p.y > size.y + 80) continue;
        if (!supply || !own) {
            if (!here.empty() && !seen(z)) { c.circle({p.x, p.y - 10 * u}, 14 * u, {0x2f3526}); c.text("?", {p.x, p.y - 4.5f * u}, 17 * u, 700, {0xffffff}); }
        } else {
            struct Tile { char icon; std::uint32_t color; int level; bool ghost; float harm = 0; };
            std::vector<Tile> t;
            for (const Site& s : g_.log.sites) if (s.zone == z) t.push_back({site_icon(s.kind), s.broken ? 0x8b8b85 : site_color(s.kind, s.product), s.level, false, s.broken ? 1.f : float(s.harm)});
            for (const Work& w : g_.log.works) if (w.job == Job::kBuild && w.zone == z) t.push_back({site_icon(w.kind), 0xffffff, 1, true});
            const std::size_t row = t.size() > 4 ? (t.size() + 1) / 2 : t.size();
            for (std::size_t j = 0; j < t.size(); ++j) {
                const std::size_t line_no = j / row, in_row = line_no ? t.size() - row : row;
                const float x = p.x + (-float(in_row) * 15.5f + float(j % row) * 31 + 15.5f) * u, y = p.y + (-(t.size() > row ? 31.f : 14.f) + float(line_no) * 31) * u;
                hits_.push_back({x - 15.5f * u, y - 15.5f * u, x + 15.5f * u, y + 15.5f * u});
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
        }
        { const Rect n = moved(name_box(z, k, u), cam_.x, cam_.y); hits_.push_back({n.x0, n.y0, n.x1, n.y1}); }
        c.text(i.name, p + Vec{name_shift(z).x, name_shift(z).y} * u, name_size(z) * u, i.value >= 3 ? 700 : 600, {0x1c1f15}, Align::kCentre, {kPaper, .95f}, 2.1f * u);
        if (z == kMadrid && g_.madrid_lines < 3) for (int j = 0; j < 3; ++j) c.box(p.x + (float(j) * 20 - 28) * u, p.y + 40 * u, 16 * u, 7 * u, 3 * u, {j < g_.madrid_lines ? kGreen : kRed});
        if (tool_ >= 0 && tool_ < kBuildings && own && i.site != kNoGood && kBuildingInfo[tool_].site == i.site) { c.circle({p.x + 40 * u, p.y - 34 * u}, 11 * u, {0xffffff}); c.circle({p.x + 40 * u, p.y - 34 * u}, 9 * u, {kGoodInfo[i.site].color}); }
    }
    // how full each rail is: the number goes where it covers no name, no building and no other number
    if (supply && tool_ < 0) {
        c.layer();
        std::vector<Rect> busy = cards;
        for (int z = 0; z < kZones; ++z) {
            const Vec p = S(M.zones[z].pos); busy.push_back(moved(name_box(z, k, u), cam_.x, cam_.y));
            int n = 0; for (const Site& s : g_.log.sites) n += s.zone == z && g_.owns(z, me);
            const float iw = (n > 4 ? float((n + 1) / 2) : float(std::max(n, 1))) * 16 * u; if (n || !g_.owns(z, me)) busy.push_back({p.x - iw, p.y - (n > 4 ? 48 : 32) * u, p.x + iw, p.y + (n > 4 ? 16 : 4) * u});
        }
        for (std::size_t e = 0; e < M.edges.size(); ++e) {
            const EdgeInfo& i = M.edges[e];
            if (f_.t.used[e] < .5 || !g_.owns(i.a, me) || !g_.owns(i.b, me)) continue;
            const Vec a = S(M.zones[i.a].pos), b = S(M.zones[i.b].pos), d = b - a; const float l = std::max(1.f, std::hypot(d.x, d.y)); const Vec n{-d.y / l, d.x / l};
            const std::string t = rounded(f_.t.used[e]) + "/" + rounded(f_.capacity[e]); const float w = (15 + float(t.size()) * 7) * u;
            Vec best = (a + b) * .5f; float cost = 1e9f;
            for (float side : {0.f, -24.f, 24.f, -40.f, 40.f, -56.f, 56.f}) for (float at : {.5f, .4f, .6f, .3f, .7f}) {
                const Vec m = a + d * at + n * (side * u); float q = std::abs(side) * u * 4 + std::abs(at - .5f) * 60 * u;
                for (const Rect& r : busy) q += 12 * std::max(0.f, std::min(r.x1, m.x + w / 2) - std::max(r.x0, m.x - w / 2)) * std::max(0.f, std::min(r.y1, m.y + 11 * u) - std::max(r.y0, m.y - 11 * u)) / u;
                if (q < cost) cost = q, best = m;
            }
            busy.push_back({best.x - w / 2, best.y - 11 * u, best.x + w / 2, best.y + 11 * u}); hits_.push_back({best.x - w / 2, best.y - 11 * u, best.x + w / 2, best.y + 11 * u, int(e)});
            c.box(best.x - w / 2, best.y - 11 * u, w, 22 * u, 11 * u, {f_.t.stuck[e] > 0 ? kRed : f_.t.used[e] / f_.capacity[e] > .75 ? 0xa86c00 : 0x3b4722});
            c.text(t, {best.x, best.y + 5 * u}, 14.5f * u, 700, {0xffffff});
        }
    }
    // where something happened lately
    if (tool_ < 0) {
        c.layer();
        for (const Incident& i : g_.incidents) if (marked_on_map(i)) {
            const Vec p = S(spot(i)); const float r = mark_radius(i) * u; const bool fight = i.kind == Kind::kBattle;
            c.circle(p, r + 2.5f * u, {kPaper}); c.circle(p, r, {i.repelled ? 0x5a4a7au : fight ? kInk : i.ours ? 0x3b4722u : kRed});
            c.icon(i.repelled ? 'O' : fight ? '2' : '1', p, r * 1.35f, {0xffffff});
        }
    }
    draw_trains(c);
}

float App::symbol_size() const { const float dp = ctx_->GetDensityIndependentPixelRatio(); return dp * std::clamp(cam_.k / dp / .8f, .72f, 1.5f); }
float App::mark_radius(const Incident& i) const { return i.week >= g_.week - 1 ? 13.f : 9.f; }
const Incident* App::incident(int id) const { for (const Incident& i : g_.incidents) if (i.id == id) return &i; return nullptr; }
bool App::marked_on_map(const Incident& i) const { return i.week >= g_.week - 2 && (i.kind != Kind::kBattle || layer_ == Layer::kTroops); }
Point App::spot(const Incident& i) const {
    const MapInfo& M = map();
    if (i.edge >= 0) { const Point a = M.zones[std::size_t(M.edges[std::size_t(i.edge)].a)].pos, b = M.zones[std::size_t(M.edges[std::size_t(i.edge)].b)].pos; return {a.x + (b.x - a.x) * float(i.at), a.y + (b.y - a.y) * float(i.at)}; }
    const Point p = M.zones[std::size_t(i.zone)].pos;
    const float u = symbol_size(), k = cam_.k, far = std::max(1.f, u / (.8f * k)), r = (mark_radius(i) + 3) * u;   // far: the symbols stop shrinking before the map does
    std::vector<Rect> names; for (int z = 0; z < kZones; ++z) { const Point q = M.zones[std::size_t(z)].pos; if (std::abs(q.x - p.x) * k < 220 * u && std::abs(q.y - p.y) * k < 150 * u) names.push_back(name_box(z, k, u)); }
    std::vector<Point> places;                             // the usual one, and others for when it would cover a name
    if (i.kind == Kind::kBattle) for (auto [x, y] : {std::pair{58, -30}, {-58, -30}, {58, 4}, {-58, 4}, {40, -52}, {-40, -52}, {0, -58}, {44, 58}, {-44, 58}, {0, 62}}) places.push_back({p.x + float(x) * far, p.y + float(y) * far});
    else for (int j = 0; j < 14; ++j) { const float t = 3.35f + float(i.side) * 2.7f + float(j % 2 ? -(j + 1) / 2 : j / 2) * .45f; places.push_back({p.x + std::cos(t) * 66 * far, p.y + (std::sin(t) * 44 - 12) * far}); }
    for (const bool within : {true, false}) for (Point q : places) {
        const Rect mark{q.x * k - r, q.y * k - r, q.x * k + r, q.y * k + r};
        if ((!within || inside(shapes_[std::size_t(i.zone)], {q.x, q.y})) && std::none_of(names.begin(), names.end(), [&](const Rect& n) { return overlap(mark, n) > 0; })) return q;
    }
    return places[0];
}
const App::Hit* App::hit_at(Vec s) const { for (auto h = hits_.rbegin(); h != hits_.rend(); ++h) if (s.x >= h->x0 && s.x <= h->x1 && s.y >= h->y0 && s.y <= h->y1) return &*h; return nullptr; }
int App::incident_at(Vec s) const {                        // the mark itself, and a little around it where nothing else is drawn
    const float near = 17 * ctx_->GetDensityIndependentPixelRatio(); int best = 0; const bool taken = hit_at(s);
    for (const Incident& i : g_.incidents) if (marked_on_map(i)) { const Point p = spot(i); const float r = mark_radius(i) * symbol_size(); if (std::hypot(p.x * cam_.k + cam_.x - s.x, p.y * cam_.k + cam_.y - s.y) < (taken ? r : std::max(r, near))) best = i.id; }
    return best;
}

// The goods that moved this week: a locomotive and wagons with the colour of what they carry.
void App::draw_trains(Canvas& c) {
    if (trains_.empty()) return;
    c.layer();
    const float u = symbol_size();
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
