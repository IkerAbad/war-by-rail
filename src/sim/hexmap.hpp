// The map of the whole war: hexagons 4 km across, pointy-topped, odd rows half a hexagon to the
// right. tools/spain.py makes the file and tools/hexmap.py describes it. Positions are kilometres from
// the north-west corner, y down.
#pragma once
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace syl {

enum class Land : std::uint8_t { kSea, kPlain, kHills, kMountain, kPeaks, kTown, kCity };
enum class Holder : std::uint8_t { kNobody, kRepublic, kNational, kNeutral };

// Networks never join: a train cannot pass from one to another. kBroad is the Spanish broad gauge, kNarrow
// the narrow lines nobody has set apart; the map may bring more (a foreign railway, a mine line of its own width).
enum : std::uint8_t { kBroad, kNarrow };

struct Network { std::string name; bool narrow = false; std::vector<std::uint8_t> line, twin; };  // narrow: only how it is drawn
struct Station { std::string name; int hex = 0; std::uint8_t net = kBroad; };
struct Town { std::string name; int hex = 0, people = 0; bool port = false, works = false, industry = false, abroad = false; };  // people: thousands, 0 for a village
struct Stream { int rank = 0; std::vector<float> x, y; };

struct HexMap {
    int w = 0, h = 0; float size = 4, width = 0, height = 0;   // hexagons; kilometres
    float west = 0, north = 0;                              // where the map sits in the projection of tools/hexmap.py
    std::vector<Land> land; std::vector<Holder> holder;
    std::vector<std::uint8_t> province, river, rail, twin, road, narrow, narrow_twin;  // from river on: one bit per side, E NE NW W SW SE; twin: double track
    std::vector<std::int16_t> elevation;
    std::vector<std::string> provinces; std::vector<Stream> streams; std::vector<Town> towns; std::vector<int> town_at;  // hexagon -> town or -1
    std::vector<Station> stations; std::vector<Network> others;  // others: networks 2 and up; rail and narrow are 0 and 1

    bool load(std::span<const std::uint8_t> file);         // false, and empty, if the file is not a map
    int hexes() const { return w * h; }
    int nets() const { return 2 + int(others.size()); }
    const std::vector<std::uint8_t>& line(int net) const { return net == kBroad ? rail : net == kNarrow ? narrow : others[std::size_t(net - 2)].line; }
    const std::vector<std::uint8_t>& double_line(int net) const { return net == kBroad ? twin : net == kNarrow ? narrow_twin : others[std::size_t(net - 2)].twin; }
    int yard(int i, int net) const;                        // where a town loads: its own hexagon, or a station next to it; -1 if neither
    int hex(int c, int r) const { return c >= 0 && c < w && r >= 0 && r < h ? r * w + c : -1; }
    float x(int i) const { return (float(i % w) + .5f + .5f * float(i / w & 1)) * size; }
    float y(int i) const { return (float(i / w) + .667f) * row(); }
    float row() const { return size * .8660254f; }
    int next(int i, int side) const;                       // the neighbour across a side, or -1
    int at(float x, float y) const;                        // the hexagon under a point, or -1
    int place(double lat, double lon) const;               // the hexagon at a latitude and longitude, or -1
    int distance(int a, int b) const;                      // in hexagons
    int near_town(int i) const;
    std::vector<int> route(int a, int b, const std::vector<std::uint8_t>& lines) const;  // along a network, both ends included; empty if there is none
};
}  // namespace syl
