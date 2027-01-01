#!/usr/bin/env python3
"""rails.py <folder with the vias_*.zip> [where to write, data/spain/rail.txt]
Writes the railways open on 20 July 1936 in the format of hexmap.py. Needs nothing but Python. From:
  the zips: G. Esteban-Oliver and J. Martí-Henneberg, Railways of Spain GIS (1848-2023), University of Lleida,
    https://doi.org/10.34810/data917, CC BY 4.0. Not kept here: put the four of them (lines and stations of the
    Iberian and the narrow gauge) in a folder.
  data/spain/rail_changes.txt (ours): what other sources correct, and the gauge of each narrow line.
  data/spain/rail_abroad.txt (ours): the lines outside Spain, which the database does not cover.
The database gives only years, and those near the war are not safe. Open means opened in 1936 or before and not
closed by then; but what it opens from 1936 to 1945 or closes from 1930 to 1936 has to be settled one by one in
rail_changes.txt, and this program stops if something is not.
It also stops if the database does not add up to the control count below. Then lay the map:
  python3 tools/hexmap.py data/spain.map data/spain/rail.txt"""
import glob, math, os, struct, sys, unicodedata, zipfile
sys.dont_write_bytecode = True
import hexmap

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data', 'spain')
YEAR = 1936
DOUBT = 1930, 1945                                            # years in which the word of the database is not enough
CONTROL = {'broad': (12135, 2012), 'narrow': (5058, 1346)}    # km in the projection of the database, and stations
FILES = {'broad': 'Iberian', 'narrow': 'Narrow'}
TOUCH = 100                                                   # metres at which a station is on a track; where two gauges meet, on both
BEND = 1.5                                                    # kilometres around a bend where the course gives way
LOOSE = 20                                                    # metres a simplified course may leave the real one
MARK = ' | '

# --- shapefiles ------------------------------------------------------------------
def table(b):
    """Rows of a .dbf as dictionaries of texts."""
    count, head, size = struct.unpack_from('<IHH', b, 4); fields, at = [], 32
    while b[at] != 13: fields.append((b[at:at + 11].split(b'\0')[0].decode(), b[at + 16])); at += 32
    rows = []
    for i in range(count):
        at = head + i * size + 1; row = {}
        for name, n in fields:
            raw = b[at:at + n]; at += n
            try: row[name] = raw.decode('utf-8').strip()
            except UnicodeDecodeError: row[name] = raw.decode('latin-1').strip()
        rows.append(row)
    return rows

def shapes(b):
    """Each shape of a .shp as a list of parts, each a list of points; a point is one part of one point."""
    at, out = 100, []
    while at < len(b):
        n, = struct.unpack_from('>i', b, at + 4); at += 8; kind = struct.unpack_from('<i', b, at)[0] % 10
        if kind == 1: out.append([[struct.unpack_from('<2d', b, at + 4)]])
        elif kind == 3:
            parts, points = struct.unpack_from('<2i', b, at + 36); first = [*struct.unpack_from(f'<{parts}i', b, at + 44), points]
            p = [struct.unpack_from('<2d', b, at + 44 + 4 * parts + 16 * i) for i in range(points)]
            out.append([p[i:j] for i, j in zip(first, first[1:])])
        else: out.append([])
        at += 2 * n
    return out

def layer(folder, gauge, what):
    path = f'{folder}/vias_{FILES[gauge]}Gauge_{what}.zip'
    if not os.path.exists(path): sys.exit(f'{path}: not there')
    with zipfile.ZipFile(path) as z:
        get = lambda end: z.read(next(n for n in z.namelist() if n.lower().endswith(end)))
        if 'ETRS_1989_LCC' not in get('.prj').decode(): sys.exit(f'{path}: not in the projection expected')
        rows, geometry = table(get('.dbf')), shapes(get('.shp'))
    if len(rows) != len(geometry): sys.exit(f'{path}: {len(rows)} rows and {len(geometry)} shapes')
    return list(zip(rows, geometry))

# --- ETRS89 / LCC Europe (EPSG:3034) back to degrees --------------------------------
_A, _F = 6378137.0, 1 / 298.257222101
_E = math.sqrt(2 * _F - _F * _F)
_m = lambda p: math.cos(p) / math.sqrt(1 - (_E * math.sin(p)) ** 2)
_t = lambda p: math.tan(math.pi / 4 - p / 2) / ((1 - _E * math.sin(p)) / (1 + _E * math.sin(p))) ** (_E / 2)
_P1, _P2, _P0 = map(math.radians, (35, 65, 52))
_N = math.log(_m(_P1) / _m(_P2)) / math.log(_t(_P1) / _t(_P2))
_K = _A * _m(_P1) / (_N * _t(_P1) ** _N)
def degrees(point):
    x, y = point[0] - 4e6, _K * _t(_P0) ** _N - (point[1] - 2.8e6)
    t = (math.hypot(x, y) / _K) ** (1 / _N); p = math.pi / 2 - 2 * math.atan(t)
    for _ in range(8): p = math.pi / 2 - 2 * math.atan(t * ((1 - _E * math.sin(p)) / (1 + _E * math.sin(p))) ** (_E / 2))
    return math.degrees(math.atan2(x, y) / _N) + 10, math.degrees(p)

# --- which are open, and where they go ------------------------------------------------
def year(row, *names): return int(float(next(row[n] for n in names if n in row) or 0))
def open_then(row): return 0 < year(row, 'OPENING') <= YEAR and not 0 < year(row, 'CLOSURE', 'CLOUSURE') <= YEAR
def doubtful(row):
    opened, closed = year(row, 'OPENING'), year(row, 'CLOSURE', 'CLOUSURE')
    return YEAR <= opened <= DOUBT[1] or 0 < opened < YEAR and DOUBT[0] <= closed <= YEAR

def read_changes(path):
    """The networks, [(what, gauge file, line, section or *, station, #track or '')], [(line, lon, lat)] and
    {(gauge file, line or *, station): its name in 1936}; see the file itself."""
    nets, rules, bends, names = [], [], [], {}
    for number, text in enumerate(open(path, encoding='utf-8'), 1):
        text = text.strip()
        if not text or text[0] == '#': continue
        cell = [c.strip() for c in text.split('|')]
        if cell[0] == 'net' and len(cell) == 3: nets.append((cell[1], cell[2]))
        elif cell[0] == 'bend' and len(cell) == 3: bends.append((cell[1], tuple(map(float, cell[2].split(',')))))
        elif cell[0] == 'name' and len(cell) == 5 and cell[1] in FILES and tuple(cell[1:4]) not in names: names[tuple(cell[1:4])] = cell[4]
        elif len(cell) == 5 and cell[1] in FILES and cell[0].removeprefix('open ') in ('shut', 'stay', *hexmap.NETS, *(n for n, _ in nets)): rules.append(tuple(cell))
        else: sys.exit(f'{path}:{number}: cannot read this line')
    return nets, rules, bends, names

def bare(name): return ''.join(c for c in unicodedata.normalize('NFD', name.lower()) if c.isalnum())

def speller():
    """A station named like the town in its hexagon or in the next one, but for accents, capitals and spaces,
    is written as the town is: the game takes the station of a town by its name."""
    header, *_, rest, _, _ = hexmap.read(f'{HERE}/../spain.map'); w, h, size, west, _, _, north = header
    grid = hexmap.Grid(w, h, size, west, north); towns = {}
    for town, hexagon in hexmap.towns_of(hexmap.rename(rest, hexmap.names_1936(HERE))).items(): towns.setdefault(hexagon, []).append(town)
    def spell(name, lon, lat):
        c = grid.cell(*hexmap.km(lon, lat))
        return next((t for n in (c, *grid.around(*c)) for t in towns.get(n, ()) if bare(t) == bare(name)), name)
    return spell

def length(points): return sum(math.dist(p, q) for p, q in zip(points, points[1:])) / 1000

def simplify(points, fixed):
    """Douglas-Peucker: drops the points that are less than LOOSE metres from the line, never the ends nor those in fixed."""
    keep = [i for i, p in enumerate(points) if i in (0, len(points) - 1) or p in fixed]; todo = list(zip(keep, keep[1:])); keep = set(keep)
    while todo:
        a, b = todo.pop(); (x0, y0), (x1, y1) = points[a], points[b]; d = (x1 - x0) ** 2 + (y1 - y0) ** 2; far, worst = 0, 0
        for i in range(a + 1, b):
            x, y = points[i]; t = max(0, min(1, ((x - x0) * (x1 - x0) + (y - y0) * (y1 - y0)) / d)) if d else 0
            away = math.hypot(x0 + t * (x1 - x0) - x, y0 + t * (y1 - y0) - y)
            if away > far: far, worst = away, i
        if far > LOOSE: keep.add(worst); todo += [(a, worst), (worst, b)]
    return [points[i] for i in sorted(keep)]

def bent(course, through):
    """The course, in degrees, taken through that point wherever it comes within BEND kilometres of it."""
    near = lambda p: math.dist(hexmap.km(*p), hexmap.km(*through)) < BEND
    out = [through if near(p) else p for p in course]
    return [p for i, p in enumerate(out) if not i or p != out[i - 1]]

def main(folder, target):
    nets, rules, bends, renamed = read_changes(f'{HERE}/rail_changes.txt'); used = [0] * len(rules); called = set(); spell = speller()
    def where(row, gauge, station=''):
        """Network of a track or a station, or shut. The first rule that fits: "stay" and "open" are
        for what the database has closed on the date, the others for what it has open."""
        then = open_then(row)
        for i, (what, file, line, section, name) in enumerate(rules):
            if (what == 'stay' or what.startswith('open ')) == then: continue
            if file == gauge and line in ('*', row['LINE']) and section in ('*', row['SECTION']) and name in ('', station or '#' + row['F_ID']): used[i] += 1; return 'shut' if what == 'stay' else what.removeprefix('open ')
        if doubtful(row): sys.exit(f"{row['LINE']}, {row['SECTION']}, {station or '#' + row['F_ID']}: opened in {row['OPENING']}, and rail_changes.txt does not say whether it was open on 20 July {YEAR}")
        return gauge if then else 'shut'
    tracks, stations, total, away, back = [], [], {}, [], []
    for gauge in FILES:
        lines, stops = layer(folder, gauge, 'Lines'), layer(folder, gauge, 'Stations')
        km = sum(float(r['LENGTH']) for r, _ in lines if open_then(r)); count = sum(open_then(r) for r, _ in stops)
        if (round(km), count) != CONTROL[gauge]: sys.exit(f'{gauge}: {km:.1f} km and {count} stations in the database, and it should be {CONTROL[gauge]}')
        total[gauge] = km, count
        for row, parts in lines:
            to, km = where(row, gauge), sum(map(length, parts))
            if open_then(row) != (to != 'shut'): (away if to == 'shut' else back).append((gauge, row, km, 0))
            if to == 'shut': continue
            for p in parts: tracks.append((to, gauge, row, 0 < year(row, 'D_TRACK') <= YEAR, p))
        for row, parts in stops:
            to = where(row, gauge, row['NAME'])
            if open_then(row) != (to != 'shut'): (away if to == 'shut' else back).append((gauge, row, 0, 1))
            if to == 'shut': continue
            old = ' '.join(row['NAME'].split()); key = next((k for k in ((gauge, row['LINE'], old), (gauge, '*', old)) if k in renamed), None); called.add(key)
            stations.append([to, gauge, {**row, 'NAME': spell(renamed.get(key, old), *degrees(parts[0][0]))}, parts[0][0]])
    for rule, n in zip(rules, used):
        if not n: sys.exit(f'rail_changes.txt: nothing in the database fits {MARK.join(rule)}')
    for key in renamed.keys() - called: sys.exit(f'rail_changes.txt: no open station is called {MARK.join(key)}')

    # a station runs on the track it stands on, whatever line the database writes beside it
    cells = {}
    for i, (_, gauge, _, _, p) in enumerate(tracks):
        for a, b in zip(p, p[1:]):
            n = max(1, int(math.dist(a, b) / 400))
            for k in range(n + 1): cells.setdefault((gauge, round((a[0] + (b[0] - a[0]) * k / n) / 1000), round((a[1] + (b[1] - a[1]) * k / n) / 1000)), set()).add((i, a, b))
    def off(p, a, b):
        d = (b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2; t = max(0, min(1, ((p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1])) / d)) if d else 0
        return math.hypot(a[0] + t * (b[0] - a[0]) - p[0], a[1] + t * (b[1] - a[1]) - p[1])
    fixed, more = set(), []
    for s in stations:
        x, y = round(s[3][0] / 1000), round(s[3][1] / 1000)
        near = [(off(s[3], a, b), i, a, b) for dx in (-1, 0, 1) for dy in (-1, 0, 1) for i, a, b in cells.get((s[1], x + dx, y + dy), ())]
        if not near: sys.exit(f"{s[2]['NAME']} ({s[2]['LINE']}): no open track near it")
        best = {}                                             # the nearest track of each network
        for d, i, a, b in sorted(near): best.setdefault(tracks[i][0], (d, a, b))
        here = [n for n, (d, _, _) in best.items() if d <= TOUCH] or [min(best, key=lambda n: best[n][0])]
        for n in here: fixed |= set(best[n][1:])
        if best[here[0]][0] > TOUCH: print(f"{s[2]['NAME']} ({s[2]['LINE']}): {best[here[0]][0]:.0f} m from the track")
        if s[0] not in here or len(here) > 1: print(f"{s[2]['NAME']} ({s[2]['LINE']}), {s[0]} in the database: {' and '.join(here)}, by the track it stands on")
        s[0] = here[0]; more += [[n, *s[1:]] for n in here[1:]]
    stations += more

    spot = lambda p: '%.5f,%.5f' % p
    def course(line, points):
        points = [*map(degrees, points)]
        for name, through in bends:
            if name == line: points = bent(points, through)
        return ' '.join(map(spot, points))
    names = [*hexmap.NETS, *(n for n, _ in nets)]
    with open(target, 'w', encoding='utf-8', newline='\n') as f:
        f.write('# Written by tools/rails.py: do not edit. Railways open on 20 July 1936, by their real course.\n'
                '# source: G. Esteban-Oliver and J. Martí-Henneberg, Railways of Spain GIS (1848-2023), University of Lleida, https://doi.org/10.34810/data917, CC BY 4.0. Modified: lines and stations open on the date, course simplified to 20 m\n'
                '# source: corrections and gauges, each with its own, in rail_changes.txt\n')
        for n in nets: f.write(f'net {n[0]} {n[1]}\n')
        for name in names:
            title = None
            for to, _, row, twice, p in sorted((t for t in tracks if t[0] == name), key=lambda t: (t[2]['LINE'], t[2]['SECTION'])):
                if title != row['LINE']: title = row['LINE']; f.write(f'# {title}\n')
                f.write(f"track {to} {'double' if twice else 'single'} {course(row['LINE'], simplify(p, fixed))}\n")
            f.write(f'# Stations, {name}\n')
            for to, _, row, p in sorted((s for s in stations if s[0] == name), key=lambda s: s[2]['NAME']): f.write(f"station {to} {spot(degrees(p))} {row['NAME']}\n")
        f.write('# Outside Spain: rail_abroad.txt\n' + open(f'{HERE}/rail_abroad.txt', encoding='utf-8').read())

    print('\nkm in the projection of the database, km over the ground, stations')
    for gauge in FILES:
        lines = [(r, s) for r, s in layer(folder, gauge, 'Lines') if open_then(r)]
        print(f'control {gauge}: {total[gauge][0]:.1f}, {sum(hexmap.ground_km([degrees(p) for p in part]) for _, s in lines for part in s):.1f}, {total[gauge][1]}')
        for what, rows in ('out', away), ('in', back):
            lost = {}
            for g, row, km, n in rows:
                if g == gauge: e = lost.setdefault((row['LINE'], row['SECTION']), [0, 0]); e[0] += km; e[1] += n
            for (line, section), (km, n) in lost.items(): print(f'  {what}: {line}, {section}: {km:.1f} km, {n} stations')
    for name in names:
        real = [p for t in tracks if t[0] == name for p in [t[4]]]; twin = [t[4] for t in tracks if t[0] == name and t[3]]
        print(f'{name}: {sum(map(length, real)):.1f}, {sum(hexmap.ground_km(list(map(degrees, p))) for p in real):.1f}, {sum(s[0] == name for s in stations)}; double {sum(map(length, twin)):.1f}')

if __name__ == '__main__':
    if len(sys.argv) not in (2, 3): sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2] if len(sys.argv) == 3 else f'{HERE}/rail.txt')
