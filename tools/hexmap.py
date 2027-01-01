#!/usr/bin/env python3
"""The file of the big map, and how railways are laid on it. Needs nothing but Python.

Railways are written one per line, # for comments:
  net <name> <broad|narrow>    a network that joins no other: a foreign railway, a mine line of its own width.
                               broad or narrow is only how it is drawn. Written before it is used
  track <net> <single|double> <lon>,<lat> <lon>,<lat> ...   the real course of a line
  station <net> <lon>,<lat> <name>
  [on <net>] [d |n |nd ]Town, Town, ...   course unknown: the easiest ground is taken. d double, n narrow, nd both
<net> is broad (the Spanish gauge), narrow (the narrow lines nobody has set apart) or a declared name.
Trains pass from one to another only by unloading at a depot, so lines that do meet must share a name.
Longitude and latitude are degrees (WGS84). Lines that meet must give the same point where they meet.

hexmap.py <map> <rails> replaces the railways and stations of a map with those of that file, and
touches nothing else, so it needs none of the downloads of spain.py. Lines with no course come out
close to those of spain.py but not identical: the map does not keep how rough each hexagon is.
It also gives the towns of names.txt, beside <rails>, the name they had in 1936.

The file, all little-endian, grids row by row with one byte a hexagon:
  "HEX2"  i16 w, h  f32 size, west, east, south, north  u16 provinces, each a text (u8 length, UTF-8)
  grids: terrain, owner, province, river, rail, double rail, road, narrow, double narrow
  i16 height of each hexagon
  u16 rivers, each u8 rank, u16 points, f32 x, y
  u16 towns, each i16 column, row, u16 thousands of people, u8 flags, text
  u8 other networks, each text, u8 narrow, u32 hexagons, each u32 index, u8 track, u8 double track
  u16 stations, each i16 column, row, u8 network (0 broad, 1 narrow, 2 the first of the others), text
"HEX1" had neither the narrow grids, the networks nor the stations."""
import heapq, math, os, struct, sys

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

NETS = ('broad', 'narrow')
RESERVED = (*NETS, 'every', 'food', 'ammo', 'arms', 'fuel', 'coal', 'materials')   # words of a scenario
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

    def path(self, a, b, per_metre, shared, land, height, rough, river):
        """The easiest ground from a to b, both included, for a line whose course is not known; [] if none.
        Following a line already in shared[r][c] costs less. height, rough and river take (column, row)."""
        goal = self.centre(*b); best, came, heap = {a: 0}, {}, [(0, a)]
        while heap:
            f, n = heapq.heappop(heap)
            if n == b: break
            if f > best[n] + math.dist(self.centre(*n), goal) * .3 + 1e-6: continue
            for d, m in enumerate(self.around(*n)):
                if not self.inside(*m) or not land(*m): continue
                step = self.size * (.3 if shared[n[1]][n[0]] >> d & 1 else 1) + abs(height(*m) - height(*n)) * per_metre + rough(*m) * per_metre * .25 + (1.5 if river(*n) >> d & 1 else 0)
                g = best[n] + step
                if g < best.get(m, 1e18): best[m] = g; came[m] = n; heapq.heappush(heap, (g + math.dist(self.centre(*m), goal) * .3, m))
        if b not in came: return []
        out = [b]
        while out[-1] != a: out.append(came[out[-1]])
        return out[::-1]

    def trace(self, points, land, keep=frozenset()):
        """The real course through the points (kilometres) as runs of neighbouring hexagons. A run ends
        where the course leaves the map or crosses open sea. A hexagon the course only clips, between two
        that already touch or are the same, is left out (it would make the line about 15% too long, or leave
        a stub beside it), unless it is in keep."""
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
                while len(run) > 1 and run[-1] not in keep and c in (run[-2], *self.around(*run[-2])): run.pop()
                if not run or run[-1] != c: run.append(c)
        end()
        return runs

def lay(way, around, *grids):
    """Marks on each grid[r][c] the sides crossed by a run of neighbouring hexagons."""
    for a, b in zip(way, way[1:]):
        for g in grids: g[a[1]][a[0]] |= 1 << around(*a).index(b); g[b[1]][b[0]] |= 1 << around(*b).index(a)

def read_rails(path):
    """('net', name, narrow), ('towns', net, double, names), ('track', net, double, [(lon, lat)]) and ('station', net, (lon, lat), name)."""
    nets = list(NETS)
    for number, line in enumerate(open(path, encoding='utf-8'), 1):
        line = line.strip()
        if not line or line[0] == '#': continue
        word = line.split()
        def net(name):
            if name not in nets: sys.exit(f'{path}:{number}: no network called {name}: declare it first with "net {name} broad" or "net {name} narrow"')
            return nets.index(name)
        def point(s):
            lon, lat = (float(v) for v in s.split(','))
            if not (-180 <= lon <= 180 and -85 <= lat <= 85): raise ValueError
            return lon, lat
        try:
            if word[0] == 'net':
                if len(word) != 3 or word[1] in RESERVED or word[1] in nets or len(nets) > 250: raise ValueError
                nets.append(word[1]); yield 'net', word[1], ('broad', 'narrow').index(word[2])
            elif word[0] == 'track':
                points = [point(s) for s in word[3:]]
                if not points: raise ValueError
                yield 'track', net(word[1]), ('single', 'double').index(word[2]), points
            elif word[0] == 'station':
                yield 'station', net(word[1]), point(word[2]), ' '.join(word[3:])
            else:
                own = None
                if word[0] == 'on': own = net(word[1]); line = line.split(None, 2)[2]; word = line.split()
                kind = word[0] if word[0] in ('d', 'n', 'nd') else ''
                if own is not None and 'n' in kind: raise ValueError
                yield 'towns', int('n' in kind) if own is None else own, int('d' in kind), [s.strip() for s in line[len(kind):].split(',')]
        except (ValueError, IndexError):
            sys.exit(f'{path}:{number}: cannot read this line')

def ground_km(points):
    """Length over the ground of a course given in degrees."""
    total = 0
    for (a, b), (c, d) in zip(points, points[1:]):
        b, d = math.radians(b), math.radians(d)
        total += 2 * _R * math.asin(math.sqrt(math.sin((d - b) / 2) ** 2 + math.cos(b) * math.cos(d) * math.sin(math.radians(c - a) / 2) ** 2))
    return total

def lay(way, around, *grids):
    """Marks on each grid[r][c] the sides crossed by a run of neighbouring hexagons."""
    for a, b in zip(way, way[1:]):
        for g in grids: g[a[1]][a[0]] |= 1 << around(*a).index(b); g[b[1]][b[0]] |= 1 << around(*b).index(a)

def lay_rails(grid, items, land, where, walk):
    """Lays the lines of read_rails(). where is town -> (column, row) and walk(a, b, shared) the run between
    two, for lines with no course. Returns (networks, layers, stations, steps): [(name, narrow)], the
    (track, double) grids of each, [(column, row, network, name)] and the hexagon sides walked. Real track
    goes first; where a line of it ends or has a station is never left out, as there others join it.
    Says what was read and what fell outside the map, and gives up if that is most of it."""
    networks = [('broad', 0), ('narrow', 1)] + [(i[1], i[2]) for i in items if i[0] == 'net']
    layers = [tuple([bytearray(grid.w) for _ in range(grid.h)] for _ in range(2)) for _ in networks]
    ashore = lambda p: grid.ashore(*km(*p), land)
    keep = {ashore(p) for kind, _, x, y in (i for i in items if i[0] in ('track', 'station')) for p in ([y[0], y[-1]] if kind == 'track' else [x])}
    km_read, km_lost, st_read, st_lost = ([0] * len(networks) for _ in range(4)); stations = []; steps = pairs = unknown = 0
    for item in items:
        if item[0] == 'track':
            _, net, twice, points = item; on = [ashore(p) is not None for p in points]
            for i in range(len(points) - 1):
                d = ground_km(points[i:i + 2]); km_read[net] += d
                if not (on[i] and on[i + 1]): km_lost[net] += d
            for way in grid.trace([km(*p) for p in points], land, keep): lay(way, grid.around, *layers[net][:1 + twice])
        elif item[0] == 'station':
            _, net, at, name = item; c = ashore(at); st_read[net] += 1
            if c is None: st_lost[net] += 1
            else: stations.append((*c, net, name))
    for _, net, twice, names in (i for i in items if i[0] == 'towns'):
        for a, b in zip(names, names[1:]):
            pairs += 1
            if a not in where or b not in where: unknown += 1; print('rail:', a, b); continue
            if math.dist(grid.centre(*where[a]), grid.centre(*where[b])) > 150: sys.exit(f'{a} and {b} are too far apart to be neighbours on a line: is one of them another town with the same name?')
            way = walk(where[a], where[b], layers[net][0]); steps += max(0, len(way) - 1); lay(way, grid.around, *layers[net][:1 + twice])
    for (name, _), k, kl, n, nl in zip(networks, km_read, km_lost, st_read, st_lost):
        if k or n: print(f'{name}: {k:.0f} km of real track, {n} stations' + (f'. WARNING: {kl:.0f} km and {nl} stations outside the map' if kl or nl else ''))
    if pairs: print(f'{pairs} stretches between towns, {unknown} with a town that is not on the map')
    if not pairs and not sum(km_read): sys.exit('no railway at all in that file: nothing is written')
    for lost, read, what in ((sum(km_lost), sum(km_read), 'track'), (sum(st_lost), sum(st_read), 'stations'), (unknown, pairs, 'stretches between towns')):
        if lost * 2 > read: sys.exit(f'most of the {what} fell outside the map (are longitude and latitude swapped?): nothing is written')
    return networks, layers, stations, steps

def write(path, header, provinces, grids, heights, rest, stations, others=()):
    """header = (w, h, size, west, east, south, north); grids: bytes in the order of GRIDS; rest: rivers and towns
    as stored; others: (name, narrow, track, double) of the networks after narrow, the last two one byte a hexagon."""
    if len(stations) > 0xffff or len(others) > 250: sys.exit('too many stations or networks for the format')
    with open(path, 'wb') as f:
        f.write(b'HEX2' + struct.pack('<hhfffffH', *header, len(provinces)) + b''.join(map(text, provinces)))
        for g in grids: f.write(g)
        f.write(heights + rest + struct.pack('<B', len(others)))
        for name, narrow, track, double in others:
            used = [i for i, v in enumerate(track) if v]
            f.write(text(name) + struct.pack('<BI', narrow, len(used)) + b''.join(struct.pack('<IBB', i, track[i], double[i]) for i in used))
        f.write(struct.pack('<H', len(stations)))
        for c, r, net, name in stations: f.write(struct.pack('<hhB', c, r, net) + text(name[:60]))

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
    rest = b[start:at]; stations = []; others = []
    if b[:4] == b'HEX2':
        for _ in range(get('B')[0]):
            name = word(); narrow, used = get('BI'); track, double = bytearray(n), bytearray(n)
            for _ in range(used): i, track[i], double[i] = get('IBB')
            others.append((name, narrow, bytes(track), bytes(double)))
        for _ in range(get('H')[0]): c, r, net = get('hhB'); stations.append((c, r, net, word()))
    return header, provinces, grids, heights, rest, stations, others

def towns_of(rest):
    """name -> (column, row) from the rivers and towns of a map as stored; the first of that name, as spain.py does."""
    at = 0
    def get(f):
        nonlocal at
        v = struct.unpack_from('<' + f, rest, at); at += struct.calcsize('<' + f); return v
    for _ in range(get('H')[0]): _, points = get('BH'); at += 8 * points
    where = {}
    for _ in range(get('H')[0]):
        c, r, _, _ = get('hhHB'); n = get('B')[0]; where.setdefault(rest[at:at + n].decode(), (c, r)); at += n
    return where

def names_1936(folder):
    """today's name -> that of 1936, from names.txt; nothing if the folder has none."""
    path = os.path.join(folder, 'names.txt')
    if not os.path.exists(path): return {}
    return dict(l.rstrip('\n').split('|') for l in open(path, encoding='utf-8') if l[0] != '#' and l.strip())

def rename(rest, names):
    """The rivers and towns of a map as stored, with other names for some towns."""
    at = 2
    for _ in range(struct.unpack_from('<H', rest)[0]): at += 3 + 8 * struct.unpack_from('<H', rest, at + 1)[0]
    out = [rest[:at + 2]]; count, = struct.unpack_from('<H', rest, at); at += 2
    for _ in range(count):
        n = rest[at + 7]; name = rest[at + 8:at + 8 + n].decode()
        out += rest[at:at + 7], text(names.get(name, name)); at += 8 + n
    return b''.join(out) + rest[at:]

def relay(map_path, rails_path):
    header, provinces, grids, heights, rest, *_ = read(map_path)
    rest = rename(rest, names_1936(os.path.dirname(rails_path)))
    w, h, size, west, east, south, north = header; grid = Grid(w, h, size, west, north)
    land = lambda c, r: grids[0][r * w + c] != 0
    river = lambda c, r: grids[3][r * w + c]
    height = lambda c, r: struct.unpack_from('<h', heights, 2 * (r * w + c))[0]
    walk = lambda a, b, shared: grid.path(a, b, .03, shared, land, height, lambda c, r: 0, river)
    networks, layers, stations, _ = lay_rails(grid, list(read_rails(rails_path)), land, towns_of(rest), walk)
    flat = [[b''.join(g) for g in pair] for pair in layers]
    grids[4], grids[5], grids[7], grids[8] = *flat[0], *flat[1]
    write(map_path, header, provinces, grids, heights, rest, stations, [(*n, *g) for n, g in zip(networks[2:], flat[2:])])
    for (name, _), (track, _) in zip(networks, flat): print(f'{name}: track on {sum(v != 0 for v in track)} hexagons')

if __name__ == '__main__':
    if len(sys.argv) != 3: sys.exit(__doc__)
    relay(*sys.argv[1:])
