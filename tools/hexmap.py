#!/usr/bin/env python3
"""The file of the big map, and how railways are laid on it. Needs nothing but Python.

Railways are written one per line, # for comments:
  track <broad|narrow> <single|double> <lon>,<lat> <lon>,<lat> ...   the real course of a line
  station <broad|narrow> <lon>,<lat> <name>
  [d |n |nd ]Town, Town, ...    course unknown: spain.py takes the easiest ground. d double, n narrow
Longitude and latitude are degrees (WGS84). Lines that meet must give the same point where they meet.

hexmap.py <map> <rails> replaces the railways and stations of a map with the track and station lines
of that file, and touches nothing else, so it needs none of the downloads of spain.py.

The file, all little-endian, grids row by row with one byte a hexagon:
  "HEX2"  i16 w, h  f32 size, west, east, south, north  u16 provinces, each a text (u8 length, UTF-8)
  grids: terrain, owner, province, river, rail, double rail, road, narrow, double narrow
  i16 height of each hexagon
  u16 rivers, each u8 rank, u16 points, f32 x, y
  u16 towns, each i16 column, row, u16 thousands of people, u8 flags, text
  u16 stations, each i16 column, row, u8 gauge (0 broad, 1 narrow), text
"HEX1" had neither the narrow grids nor the stations."""
import math, struct, sys

# Lambert conformal conic, true at 37.5 N and 42 N; kilometres from 40 N 3 W
_R = 6371.0
_F1, _F2, _F0 = map(math.radians, (37.5, 42, 40))
_tn = lambda f: math.tan(math.pi / 4 + f / 2)
_CN = math.log(math.cos(_F1) / math.cos(_F2)) / math.log(_tn(_F2) / _tn(_F1))
_CF = math.cos(_F1) * _tn(_F1) ** _CN / _CN
_R0 = _R * _CF / _tn(_F0) ** _CN
def km(lon, lat):
    r = _R * _CF / _tn(math.radians(lat)) ** _CN; a = _CN * math.radians(lon + 3.0)
    return r * math.sin(a), _R0 - r * math.cos(a)

GAUGES = ('broad', 'narrow')
GRIDS = ('terrain', 'owner', 'province', 'river', 'rail', 'twin', 'road', 'narrow', 'narrow_twin')
text = lambda s: struct.pack('<B', len(s.encode())) + s.encode()

class Grid:
    """Where the hexagons are: pointy-topped, odd rows half a hexagon to the right."""
    def __init__(self, w, h, size, west, north):
        self.w, self.h, self.size, self.west, self.north = w, h, size, west, north
        self.row = size * math.sqrt(3) / 2
    def centre(self, c, r): return self.west + (c + .5 + .5 * (r & 1)) * self.size, self.north - (r + .667) * self.row
    def cell(self, x, y):
        r0 = (self.north - y) / self.row - .667; best = None
        for r in (math.floor(r0), math.ceil(r0)):
            c = round((x - self.west) / self.size - .5 - .5 * (r & 1)); X, Y = self.centre(c, r); d = (X - x) ** 2 + (Y - y) ** 2
            if best is None or d < best[0]: best = d, c, r
        return best[1], best[2]
    def around(self, c, r):                                  # E, NE, NW, W, SW, SE
        s = r & 1; return ((c + 1, r), (c + s, r - 1), (c + s - 1, r - 1), (c - 1, r), (c + s - 1, r + 1), (c + s, r + 1))
    def inside(self, c, r): return 0 <= c < self.w and 0 <= r < self.h

    def ashore(self, x, y, land):
        """The land hexagon of a point, or a neighbouring one for a quay a little out at sea; None if there is none."""
        c = self.cell(x, y)
        if self.inside(*c) and land(*c): return c
        near = [n for m in self.around(*c) for n in (m, *self.around(*m)) if self.inside(*n) and land(*n)]
        return min(near, key=lambda n: math.dist(self.centre(*n), (x, y))) if near else None

    def join(self, a, b, land):
        """The shortest run of land hexagons from a to b, a left out; None if it takes more than five."""
        paths, seen = [[a]], {a}
        for _ in range(5):
            longer = []
            for p in paths:
                for m in self.around(*p[-1]):
                    if m == b: return p[1:] + [b]
                    if m not in seen and self.inside(*m) and land(*m): seen.add(m); longer.append(p + [m])
            paths = longer
        return None

    def trace(self, points, land, keep=frozenset()):
        """The real course through the points (kilometres) as runs of neighbouring hexagons. A run ends
        where the course leaves the map or crosses open sea. A hexagon the course only clips, between two
        that already touch, is left out (it would make the line about 15% too long), unless it is in keep."""
        runs, run = [], []
        def end():
            nonlocal run
            if run: runs.append(run)
            run = []
        for (x0, y0), (x1, y1) in zip(points, points[1:] or points):
            n = max(1, int(math.hypot(x1 - x0, y1 - y0) / .1))
            for i in range(n + 1):
                c = self.ashore(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, land)
                if c is None: end(); continue
                if run and run[-1] == c: continue
                if run and c not in self.around(*run[-1]):
                    between = self.join(run[-1], c, land)
                    if between is None: end()
                    else: run += between; continue
                while len(run) > 1 and run[-1] not in keep and c in self.around(*run[-2]): run.pop()
                if not run or run[-1] != c: run.append(c)
        end()
        return runs

def lay(way, around, *grids):
    """Marks on each grid[r][c] the sides crossed by a run of neighbouring hexagons."""
    for a, b in zip(way, way[1:]):
        for g in grids: g[a[1]][a[0]] |= 1 << around(*a).index(b); g[b[1]][b[0]] |= 1 << around(*b).index(a)

def read_rails(path):
    """('towns', gauge, double, names), ('track', gauge, double, [(lon, lat)]) and ('station', gauge, (lon, lat), name)."""
    for number, line in enumerate(open(path, encoding='utf-8'), 1):
        line = line.strip()
        if not line or line[0] == '#': continue
        word = line.split()
        try:
            point = lambda s: tuple(float(v) for v in s.split(',', 1))
            if word[0] == 'track':
                points = [point(s) for s in word[3:]]
                if not points or any(len(p) != 2 for p in points): raise ValueError
                yield 'track', GAUGES.index(word[1]), ('single', 'double').index(word[2]), points
            elif word[0] == 'station':
                at = point(word[2])
                if len(at) != 2: raise ValueError
                yield 'station', GAUGES.index(word[1]), at, ' '.join(word[3:])
            else:
                kind = word[0] if word[0] in ('d', 'n', 'nd') else ''
                yield 'towns', int('n' in kind), int('d' in kind), [s.strip() for s in line[len(kind):].split(',')]
        except (ValueError, IndexError):
            sys.exit(f'{path}:{number}: cannot read this line')

def lay_real(grid, items, land, layers, stations):
    """Puts the track and station lines on layers = ((rail, twin), (narrow, narrow_twin)) and stations =
    [(column, row, gauge, name)]. Where a line ends or has a station is never left out: there others join it."""
    keep = {grid.ashore(*km(*p), land) for kind, _, x, y in items for p in ([y[0], y[-1]] if kind == 'track' else [x])}
    for kind, gauge, x, y in items:
        if kind == 'track':
            for way in grid.trace([km(*p) for p in y], land, keep): lay(way, grid.around, *layers[gauge][:1 + x])
        else:
            c = grid.ashore(*km(*x), land)
            if c is None: print('station off the map:', y)
            else: stations.append((*c, gauge, y))

def write(path, header, provinces, grids, heights, rest, stations):
    """header = (w, h, size, west, east, south, north); grids: bytes in the order of GRIDS; rest: rivers and towns as stored."""
    if len(stations) > 0xffff: sys.exit('too many stations for the format')
    with open(path, 'wb') as f:
        f.write(b'HEX2' + struct.pack('<hhfffffH', *header, len(provinces)) + b''.join(map(text, provinces)))
        for g in grids: f.write(g)
        f.write(heights + rest + struct.pack('<H', len(stations)))
        for c, r, gauge, name in stations: f.write(struct.pack('<hhB', c, r, gauge) + text(name[:80]))

def read(path):
    """Everything write() takes, from a "HEX1" or "HEX2" file."""
    b = open(path, 'rb').read(); at = 4
    def take(n):
        nonlocal at
        if at + n > len(b): sys.exit(f'{path}: cut short')
        at += n; return b[at - n:at]
    def get(f): return struct.unpack('<' + f, take(struct.calcsize('<' + f)))
    def word(): return take(get('B')[0]).decode()
    if b[:4] not in (b'HEX1', b'HEX2'): sys.exit(f'{path}: not a map')
    *header, count = get('hhfffffH'); provinces = [word() for _ in range(count)]; n = header[0] * header[1]
    grids = [take(n) for _ in GRIDS[:7]] + [take(n) if b[:4] == b'HEX2' else bytes(n) for _ in GRIDS[7:]]
    heights = take(2 * n); start = at
    for _ in range(get('H')[0]): _, points = get('BH'); take(8 * points)
    for _ in range(get('H')[0]): get('hhHB'); word()
    rest = b[start:at]; stations = []
    if b[:4] == b'HEX2':
        for _ in range(get('H')[0]): c, r, gauge = get('hhB'); stations.append((c, r, gauge, word()))
    return header, provinces, grids, heights, rest, stations

def relay(map_path, rails_path):
    header, provinces, grids, heights, rest, _ = read(map_path)
    w, h, size, west, east, south, north = header; grid = Grid(w, h, size, west, north)
    land = lambda c, r: grids[0][r * w + c] != 0
    new = [[bytearray(w) for _ in range(h)] for _ in range(4)]; layers = (new[0], new[1]), (new[2], new[3]); stations = []
    items = list(read_rails(rails_path))
    for item in items:
        if item[0] == 'towns': sys.exit(f'{rails_path} has lines with no course ({item[3][0]}, ...): only spain.py can lay those')
    lay_real(grid, items, land, layers, stations)
    for i, g in zip((4, 5, 7, 8), new): grids[i] = b''.join(g)
    write(map_path, header, provinces, grids, heights, rest, stations)
    print('hexagons with broad gauge', sum(v != 0 for v in grids[4]), 'narrow', sum(v != 0 for v in grids[7]), 'stations', len(stations))

if __name__ == '__main__':
    if len(sys.argv) != 3: sys.exit(__doc__)
    relay(*sys.argv[1:])
