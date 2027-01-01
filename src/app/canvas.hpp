// Immediate-mode 2D drawing on top of the UI renderer: polygons, lines, rounded
// boxes, circles and text. Everything is built once and kept until it changes.
#pragma once
#include <RmlUi/Core.h>
#include <span>
#include <string_view>
#include <vector>

namespace syl {

struct Vec { float x = 0, y = 0; };
inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y}; }
inline Vec operator-(Vec a, Vec b) { return {a.x - b.x, a.y - b.y}; }
inline Vec operator*(Vec a, float k) { return {a.x * k, a.y * k}; }

struct Ink { std::uint32_t rgb = 0; float alpha = 1; };
enum class Align { kLeft, kCentre, kRight };

class Canvas {
public:
    void begin(Rml::RenderManager& rm);                    // drops the previous picture
    bool finish();                                         // false: a font atlas changed meanwhile, draw again
    bool stale() const;
    void render(Rml::Vector2f at) const;

    void triangle(Vec a, Vec b, Vec c, Ink k);
    void quad(Vec a, Vec b, Vec c, Vec d, Ink k);
    void quad(Vec a, Vec b, Vec c, Vec d, Ink top, Ink bottom);
    void mesh(std::span<const Vec> p, std::span<const int> tri, Ink k);
    void line(std::span<const Vec> p, float width, Ink k, bool closed = false);
    void line(Vec a, Vec b, float width, Ink k) { const Vec p[2] = {a, b}; line(p, width, k); }
    void dashes(Vec a, Vec b, float width, float on, float off, Ink k);
    void circle(Vec c, float r, Ink k);
    void ring(Vec c, float r, float width, Ink k);
    void box(float x, float y, float w, float h, float radius, Ink k);
    void frame(float x, float y, float w, float h, float radius, float width, Ink k);
    float text(std::string_view s, Vec at, float size, int weight, Ink k, Align a = Align::kCentre, Ink halo = {0, 0}, float halo_width = 0, const char* family = "barlow semi");
    static float width(std::string_view s, float size, int weight, const char* family = "barlow semi");
    void icon(char which, Vec centre, float size, Ink k);
    void picture(Rml::Texture t, Vec at, Vec size);
    void layer();                                          // later shapes go on top of earlier text

private:
    struct Item { Rml::Geometry geometry; Rml::Texture texture; };
    struct Glyphs { Rml::Texture texture; Rml::Mesh mesh; };
    void corners(std::vector<Vec>& out, float x, float y, float w, float h, float r) const;
    Rml::RenderManager* rm_ = nullptr;
    std::vector<Item> items_;
    Rml::Mesh shapes_;
    std::vector<Glyphs> glyphs_;
    std::vector<std::pair<Rml::FontFaceHandle, int>> faces_;
};

std::vector<int> triangulate(std::span<const Vec> polygon);
bool inside(std::span<const Vec> polygon, Vec p);
}  // namespace syl
