// The map of all Spain: loads it, draws what fits in the window and says what each hexagon holds.
#pragma once
#include "../engine/engine.hpp"
#include "app.hpp"
#include <RmlUi/Core/CallbackTexture.h>
#include <map>
#include <memory>

namespace syl {

class Atlas {
public:
    enum Show { kHolders, kRails, kRoads, kRivers, kGrid, kNames, kShows };
    bool load();                                           // from the files inside the executable
    const HexMap& map() const { return map_; }

    void draw(Canvas& c, Rml::RenderManager& rm, Rml::Vector2f size, float dp);
    std::string rml_left() const, rml_right() const, rml_found(const std::string& typed) const;

    void whole(Rml::Vector2f size); void zoom(float f, Vec at, Rml::Vector2f size); void drag(const Camera& start, Vec d, Rml::Vector2f size); void go(int town, Rml::Vector2f size, float dp);
    Camera camera() const { return cam_; }
    int at(Vec screen) const { return map_.at((screen.x - cam_.x) / cam_.k, (screen.y - cam_.y) / cam_.k); }
    bool hover(int hex) { return hex != std::exchange(hover_, hex); }
    void pick(int hex); void measure() { from_ = pick_; trip_.clear(); } void stop_measuring() { from_ = -1; trip_.clear(); } bool measuring() const { return from_ >= 0; }
    void toggle(int show) { if (show >= 0 && show < kShows) show_[show] = !show_[show]; }

    // the war on this map (railway.cpp)
    bool start_war(std::string& error); void play(int speed); bool advance(double now); bool running() const { return speed_ > 0; }
    void cut_here(); void set_priority(int service, int priority); void centre(int hex, Rml::Vector2f size, float dp);
    std::string rml_clock() const, rml_war() const;

private:
    struct Place { float at; int first, steps; };
    void draw_war(Canvas& c, Rml::Vector2f size, float dp) const;
    std::string clock(int hour) const, tell(const war::Event& e) const, town_name(int hex) const, depot_name(int id) const, unit_name(int id) const;
    std::unique_ptr<war::Engine> engine_; war::World war_; std::map<int, Place> before_; int speed_ = 0; double last_ = -1, fraction_ = 0;

    struct Strip { int row, first, last; Holder holder; };
    struct Side { Vec a, b; };
    // A railway from one junction to the next. aside: how far it makes room, 0 to 1 or more, where a wider one takes the same way.
    struct Track { std::vector<Vec> p; std::vector<float> aside; Vec low, high; bool narrow, twin, doubt; };
    struct Stop { Vec at; float aside; int station; bool narrow; };
    Vec S(float x, float y) const { return {x * cam_.k + cam_.x, y * cam_.k + cam_.y}; }
    Vec S(int hex) const { return S(map_.x(hex), map_.y(hex)); }
    void clamp(Rml::Vector2f size); void outline(Canvas& c, int hex, float width, Ink k) const;
    void lay_tracks(); void draw_tracks(Canvas& c, Rml::Vector2f size, float dp, float u) const; void draw_stops(Canvas& c, Rml::Vector2f size, float dp, float u) const;
    Vec aside(Vec p, float n, float u) const { return S(p.x, p.y) + Vec{.866f, .5f} * (n * 4.6f * u); }   // half way between two sides of a hexagon: never along a line
    void network(Canvas& c, const std::vector<std::uint8_t>& lines, int c0, int c1, int r0, int r1, float width, Ink k, float dash = 0) const;

    HexMap map_; std::vector<Strip> strips_; std::vector<Side> front_; std::vector<Track> tracks_; std::vector<Stop> stops_; std::vector<int> by_size_;
    Rml::CallbackTexture relief_, relief_small_;
    Camera cam_{0, 0, 0}; int pick_ = -1, from_ = -1, hover_ = -1; std::vector<int> trip_; bool trip_rail_ = false;
    std::array<bool, kShows> show_{true, true, false, true, true, true};
};
}  // namespace syl
