#include "canvas.hpp"
#include <RmlUi/Core/FontEngineInterface.h>
#include <RmlUi/Core/TextShapingContext.h>
#include <algorithm>
#include <cmath>

namespace syl {
namespace {
constexpr float kTau = 6.2831853f;
Rml::ColourbPremultiplied paint(Ink k) {
    const float a = std::clamp(k.alpha, 0.f, 1.f);
    auto c = [&](int shift) { return Rml::byte(std::lround(float((k.rgb >> shift) & 255) * a)); };
    return {c(16), c(8), c(0), Rml::byte(std::lround(255 * a))};
}
void add(Rml::Mesh& m, std::initializer_list<Vec> p, std::initializer_list<int> tri, Rml::ColourbPremultiplied c) {
    const int base = int(m.vertices.size());
    for (Vec v : p) m.vertices.push_back({{v.x, v.y}, c, {0, 0}});
    for (int t : tri) m.indices.push_back(base + t);
}
}  // namespace

void Canvas::begin(Rml::RenderManager& rm) { rm_ = &rm; items_.clear(); shapes_ = {}; glyphs_.clear(); faces_.clear(); }
void Canvas::layer() {
    if (shapes_) { items_.push_back({rm_->MakeGeometry(std::move(shapes_)), {}}); }
    shapes_ = {};
    for (Glyphs& g : glyphs_) if (g.mesh) items_.push_back({rm_->MakeGeometry(std::move(g.mesh)), g.texture});
    glyphs_.clear();
}
void Canvas::picture(Rml::Texture t, Vec at, Vec size) {
    layer(); Rml::Mesh m; const Rml::ColourbPremultiplied white(255, 255, 255, 255); constexpr float e = .001f;  // textures repeat: keep off the very edge
    m.vertices = {{{at.x, at.y}, white, {e, e}}, {{at.x + size.x, at.y}, white, {1 - e, e}}, {{at.x + size.x, at.y + size.y}, white, {1 - e, 1 - e}}, {{at.x, at.y + size.y}, white, {e, 1 - e}}}; m.indices = {0, 1, 2, 0, 2, 3};
    items_.push_back({rm_->MakeGeometry(std::move(m)), t});
}
bool Canvas::finish() { layer(); return !stale(); }
bool Canvas::stale() const {
    auto* fe = Rml::GetFontEngineInterface();
    return std::any_of(faces_.begin(), faces_.end(), [&](auto& f) { return fe->GetVersion(f.first) != f.second; });
}
void Canvas::render(Rml::Vector2f at) const { for (const Item& i : items_) i.geometry.Render(at, i.texture); }

void Canvas::triangle(Vec a, Vec b, Vec c, Ink k) { add(shapes_, {a, b, c}, {0, 1, 2}, paint(k)); }
void Canvas::quad(Vec a, Vec b, Vec c, Vec d, Ink k) { add(shapes_, {a, b, c, d}, {0, 1, 2, 0, 2, 3}, paint(k)); }
void Canvas::quad(Vec a, Vec b, Vec c, Vec d, Ink top, Ink bottom) {
    const int n = int(shapes_.vertices.size());
    quad(a, b, c, d, top);
    shapes_.vertices[n + 2].colour = shapes_.vertices[n + 3].colour = paint(bottom);
}
void Canvas::mesh(std::span<const Vec> p, std::span<const int> tri, Ink k) {
    const int base = int(shapes_.vertices.size()); const auto c = paint(k);
    for (Vec v : p) shapes_.vertices.push_back({{v.x, v.y}, c, {0, 0}});
    for (int t : tri) shapes_.indices.push_back(base + t);
}
void Canvas::line(std::span<const Vec> p, float width, Ink k, bool closed) {
    const int n = int(p.size());
    if (n < 2) return;
    const auto c = paint(k); const int base = int(shapes_.vertices.size()); const float h = width / 2;
    auto dir = [&](int i, int j) { Vec d = p[std::size_t(j)] - p[std::size_t(i)]; const float l = std::hypot(d.x, d.y); return l > 1e-4f ? d * (1 / l) : Vec{0, 0}; };
    for (int i = 0; i < n; ++i) {
        const bool first = i == 0 && !closed, last = i == n - 1 && !closed;
        Vec a = first ? dir(i, i + 1) : dir((i + n - 1) % n, i), b = last ? a : dir(i, (i + 1) % n);
        if (!a.x && !a.y) a = b;
        if (!b.x && !b.y) b = a;
        Vec m{-(a.y + b.y), a.x + b.x}; const float l = std::hypot(m.x, m.y);
        m = l > 1e-3f ? m * (1 / l) : Vec{-a.y, a.x};
        const float cosine = std::max(.5f, m.x * -a.y + m.y * a.x);   // mitre limit 2
        m = m * (h / cosine);
        const Vec v = p[std::size_t(i)];
        shapes_.vertices.push_back({{v.x + m.x, v.y + m.y}, c, {0, 0}});
        shapes_.vertices.push_back({{v.x - m.x, v.y - m.y}, c, {0, 0}});
    }
    for (int i = 0; i < (closed ? n : n - 1); ++i) {
        const int q = base + i * 2, r = base + (i + 1) % n * 2;
        for (int t : {q, q + 1, r, r, q + 1, r + 1}) shapes_.indices.push_back(t);
    }
}
void Canvas::dashes(Vec a, Vec b, float width, float on, float off, Ink k) {
    const Vec d = b - a; const float l = std::hypot(d.x, d.y);
    if (l < 1) return;
    const Vec u = d * (1 / l);
    for (float t = off / 2; t < l; t += on + off) line(a + u * t, a + u * std::min(l, t + on), width, k);
}
void Canvas::circle(Vec c, float r, Ink k) {
    const int n = std::clamp(int(r * 1.6f) + 8, 10, 72), base = int(shapes_.vertices.size()); const auto col = paint(k);
    for (int i = 0; i < n; ++i) { const float t = kTau * float(i) / float(n); shapes_.vertices.push_back({{c.x + std::cos(t) * r, c.y + std::sin(t) * r}, col, {0, 0}}); }
    for (int i = 2; i < n; ++i) for (int t : {0, i - 1, i}) shapes_.indices.push_back(base + t);
}
void Canvas::ring(Vec c, float r, float width, Ink k) {
    std::vector<Vec> p; const int n = std::clamp(int(r * 1.6f) + 8, 12, 72);
    for (int i = 0; i < n; ++i) { const float t = kTau * float(i) / float(n); p.push_back({c.x + std::cos(t) * r, c.y + std::sin(t) * r}); }
    line(p, width, k, true);
}
void Canvas::corners(std::vector<Vec>& out, float x, float y, float w, float h, float r) const {
    r = std::min({r, w / 2, h / 2}); const int n = r < 1 ? 0 : std::clamp(int(r) + 2, 3, 12);
    const Vec c[4] = {{x + w - r, y + r}, {x + w - r, y + h - r}, {x + r, y + h - r}, {x + r, y + r}};
    for (int q = 0; q < 4; ++q) for (int i = 0; i <= n; ++i) {
        const float t = kTau / 4 * (float(q) - 1 + (n ? float(i) / float(n) : .5f));
        if (!n) { out.push_back({q < 2 ? x + w : x, q == 0 || q == 3 ? y : y + h}); break; }
        out.push_back({c[q].x + std::cos(t) * r, c[q].y + std::sin(t) * r});
    }
}
void Canvas::box(float x, float y, float w, float h, float r, Ink k) {
    std::vector<Vec> p; corners(p, x, y, w, h, r); const int base = int(shapes_.vertices.size()); const auto c = paint(k);
    for (Vec v : p) shapes_.vertices.push_back({{v.x, v.y}, c, {0, 0}});
    for (int i = 2; i < int(p.size()); ++i) for (int t : {0, i - 1, i}) shapes_.indices.push_back(base + t);
}
void Canvas::frame(float x, float y, float w, float h, float r, float width, Ink k) { std::vector<Vec> p; corners(p, x, y, w, h, r); line(p, width, k, true); }

float Canvas::text(std::string_view s, Vec at, float size, int weight, Ink k, Align a, Ink halo, float halo_width, const char* family) {
    auto* fe = Rml::GetFontEngineInterface();
    const auto face = fe->GetFontFaceHandle(family, Rml::Style::FontStyle::Normal, Rml::Style::FontWeight(weight), int(std::lround(size)));
    if (!face) return 0;
    static const Rml::String language = "es";
    const Rml::TextShapingContext shaping{language};
    const Rml::String str(s);
    if (a != Align::kLeft) { const float w = float(fe->GetStringWidth(face, str, shaping)); at.x -= a == Align::kCentre ? w / 2 : w; }
    Rml::TexturedMeshList list;
    const int w = fe->GenerateString(*rm_, face, 0, str, {std::round(at.x), std::round(at.y)}, paint(k), 1.f, shaping, list);
    if (std::none_of(faces_.begin(), faces_.end(), [&](auto& f) { return f.first == face; })) faces_.push_back({face, fe->GetVersion(face)});
    for (Rml::TexturedMesh& t : list) {
        auto it = std::find_if(glyphs_.begin(), glyphs_.end(), [&](const Glyphs& g) { return g.texture == t.texture; });
        if (it == glyphs_.end()) { glyphs_.push_back({t.texture, {}}); it = glyphs_.end() - 1; }
        auto copy = [&](Vec d, const Rml::ColourbPremultiplied* c) {
            const int base = int(it->mesh.vertices.size());
            for (Rml::Vertex v : t.mesh.vertices) { v.position.x += d.x; v.position.y += d.y; if (c) v.colour = *c; it->mesh.vertices.push_back(v); }
            for (int i : t.mesh.indices) it->mesh.indices.push_back(base + i);
        };
        if (halo_width > 0) { const auto c = paint(halo); for (int i = 0; i < 12; ++i) copy({std::cos(kTau * float(i) / 12) * halo_width, std::sin(kTau * float(i) / 12) * halo_width}, &c); }
        copy({0, 0}, nullptr);
    }
    return float(w);
}
float Canvas::width(std::string_view s, float size, int weight, const char* family) {
    auto* fe = Rml::GetFontEngineInterface(); const auto face = fe->GetFontFaceHandle(family, Rml::Style::FontStyle::Normal, Rml::Style::FontWeight(weight), int(std::lround(size)));
    static const Rml::String language = "es"; const Rml::TextShapingContext shaping{language};
    return face ? float(fe->GetStringWidth(face, Rml::String(s), shaping)) : 0;
}
void Canvas::icon(char which, Vec c, float size, Ink k) { text(std::string_view(&which, 1), {c.x, c.y + size * .38f}, size, 400, k, Align::kCentre, {}, 0, "icons"); }

// Ear clipping: zones have about a hundred points and this runs once at start-up.
std::vector<int> triangulate(std::span<const Vec> p) {
    const int n = int(p.size()); std::vector<int> v, out;
    float area = 0;
    for (int i = 0; i < n; ++i) { const Vec a = p[std::size_t(i)], b = p[std::size_t((i + 1) % n)]; area += a.x * b.y - b.x * a.y; }
    for (int i = 0; i < n; ++i) v.push_back(area > 0 ? i : n - 1 - i);
    auto cross = [&](int a, int b, int c) { const Vec A = p[std::size_t(a)], B = p[std::size_t(b)], C = p[std::size_t(c)]; return (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x); };
    for (int guard = 0; v.size() > 3 && guard < n * n; ++guard) {
        bool cut = false;
        for (std::size_t i = 0; i < v.size() && !cut; ++i) {
            const int a = v[(i + v.size() - 1) % v.size()], b = v[i], c = v[(i + 1) % v.size()];
            if (cross(a, b, c) <= 1e-5f) { if (std::abs(cross(a, b, c)) <= 1e-5f) { v.erase(v.begin() + long(i)); cut = true; } continue; }
            bool ear = true;
            for (int k : v) if (k != a && k != b && k != c && cross(a, b, k) >= 0 && cross(b, c, k) >= 0 && cross(c, a, k) >= 0) { ear = false; break; }
            if (ear) { out.insert(out.end(), {a, b, c}); v.erase(v.begin() + long(i)); cut = true; }
        }
        if (!cut) break;
    }
    if (v.size() == 3) out.insert(out.end(), {v[0], v[1], v[2]});
    return out;
}
bool inside(std::span<const Vec> p, Vec q) {
    bool in = false;
    for (std::size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
        if ((p[i].y > q.y) != (p[j].y > q.y) && q.x < (p[j].x - p[i].x) * (q.y - p[i].y) / (p[j].y - p[i].y) + p[i].x) in = !in;
    return in;
}
}  // namespace syl
