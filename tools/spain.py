#!/usr/bin/env python3
"""spain.py <folder with the downloads> [metres per hexagon, 4000]
Builds the map of the whole war from free data:
  Natural Earth 10m (public domain): coast, rivers, provinces.
  GeoNames (CC BY 4.0, must be credited): towns, and the height of 600,000 points.
  data/spain/*.txt (ours): the towns that mattered, railways of 1936, who held what.
Writes data/spain.map (hexagons and towns) and data/spain.png (the painted relief).
Hexagons are pointy-topped; odd rows are shifted half a hexagon to the right."""
import collections, heapq, json, math, os, struct, sys
import numpy as np
from PIL import Image
from scipy.interpolate import LinearNDInterpolator
from scipy.ndimage import distance_transform_edt, gaussian_filter, maximum_filter, minimum_filter
import shapely
from shapely.geometry import LineString, Point, box, shape
from shapely.ops import unary_union

SRC, SIZE = sys.argv[1], float(sys.argv[2]) / 1000 if len(sys.argv) > 2 else 4.0
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'data')
WEST, EAST, SOUTH, NORTH = -632, 652, -588, 492              # kilometres from 40 N 3 W
ROW = SIZE * math.sqrt(3) / 2
W, H = int((EAST - WEST) / SIZE), int((NORTH - SOUTH) / ROW)

# Lambert conformal conic, true at 37.5 N and 42 N
R, F1, F2, F0 = 6371.0, *map(math.radians, (37.5, 42, 40))
tn = lambda f: np.tan(math.pi / 4 + np.asarray(f) / 2)
CN = math.log(math.cos(F1) / math.cos(F2)) / math.log(tn(F2) / tn(F1)); CF = math.cos(F1) * tn(F1) ** CN / CN; R0 = R * CF / tn(F0) ** CN
def km(lon, lat):
    r = R * CF / tn(np.radians(lat)) ** CN; a = CN * np.radians(np.asarray(lon) + 3.0)
    return r * np.sin(a), R0 - r * np.cos(a)
def flat(g): return shapely.transform(g, lambda c: np.column_stack(km(c[:, 0], c[:, 1])))
def centre(c, r): return WEST + (c + .5 + .5 * (r & 1)) * SIZE, NORTH - (r + .667) * ROW
def cell(x, y):
    r0 = (NORTH - y) / ROW - .667; best = None
    for r in (math.floor(r0), math.ceil(r0)):
        c = round((x - WEST) / SIZE - .5 - .5 * (r & 1)); X, Y = centre(c, r); d = (X - x) ** 2 + (Y - y) ** 2
        if best is None or d < best[0]: best = d, c, r
    return best[1], best[2]
def around(c, r):                                            # E, NE, NW, W, SW, SE
    s = r & 1; return ((c + 1, r), (c + s, r - 1), (c + s - 1, r - 1), (c - 1, r), (c + s - 1, r + 1), (c + s, r + 1))
def features(name): return json.load(open(f'{SRC}/ne_10m_{name}.geojson'))['features']

window = box(-13, 33.5, 7, 45.5)
land = shapely.make_valid(unary_union([shapely.make_valid(shape(f['geometry'])).intersection(window) for f in features('land')])); land = flat(shapely.segmentize(land, .05)); shapely.prepare(land)

# --- heights ------------------------------------------------------------------
P, Z, names = [], [], collections.defaultdict(list); villages = []
for cc in ('ES', 'PT', 'FR', 'MA', 'DZ', 'AD', 'GI'):
    for line in open(f'{SRC}/gn/{cc}.txt', encoding='utf-8'):
        a = line.rstrip('\n').split('\t'); lat, lon = float(a[4]), float(a[5])
        if not (33.8 < lat < 45.2 and -11.5 < lon < 6): continue
        h = a[15] if a[15] and a[6] == 'T' else a[16]
        if h not in ('', '-9999'): P.append((lon, lat)); Z.append(float(h))
        if a[6] == 'P' or a[7] in ('RSTN', 'RSTNQ', 'RSTP'):
            for n in {a[1], a[2], *a[3].split(',')}: names[cc, n].append((a[6] == 'P', a[7] in ('PPLC', 'PPLA', 'PPLA2', 'PPLA3'), int(a[14] or 0), lon, lat))
            if a[7] in ('PPLA', 'PPLA2', 'PPLA3', 'PPLC') or (cc in ('PT', 'FR', 'MA', 'DZ') and int(a[14] or 0) > 3000): villages.append((a[1], cc, lon, lat, int(a[14] or 0)))
P = np.column_stack(km(*np.array(P).T)); Z = np.clip(np.array(Z), 0, 3500)
key = np.round(P * 2).astype(int); _, first = np.unique(key, axis=0, return_index=True); P, Z = P[first], Z[first]
PX = .5                                                       # kilometres per pixel of the picture
GW, GH = int((EAST - WEST) / PX), int((NORTH - SOUTH) / PX)
gx, gy = np.meshgrid(WEST + (np.arange(GW) + .5) * PX, NORTH - (np.arange(GH) + .5) * PX)
wet = ~shapely.contains_xy(land, gx, gy)
shore = np.argwhere(wet & (distance_transform_edt(wet) < 1.5)); shore = shore[::3]
P = np.vstack([P, np.column_stack([gx[tuple(shore.T)], gy[tuple(shore.T)]])]); Z = np.concatenate([Z, np.zeros(len(shore))])
height = LinearNDInterpolator(P, Z, fill_value=0)(gx, gy); height[wet] = 0
# where the known heights are far apart the triangles between them show: round them off there
dots = np.ones((GH, GW), bool); dots[np.clip(((NORTH - P[:, 1]) / PX).astype(int), 0, GH - 1), np.clip(((P[:, 0] - WEST) / PX).astype(int), 0, GW - 1)] = False
sparse = gaussian_filter(distance_transform_edt(dots), 6); soft = [gaussian_filter(height, s) for s in (1, 2.5, 5)]
mix = np.clip((sparse - 1.6) / 2.2, 0, 2)[None]; height = np.where(mix[0] < 1, soft[0] * (1 - mix[0]) + soft[1] * mix[0], soft[1] * (2 - mix[0]) + soft[2] * (mix[0] - 1)); height[wet] = 0
print(f'{W} x {H} hexagons of {SIZE} km, {len(Z)} heights, highest {height.max():.0f} m')

# --- hexagons -----------------------------------------------------------------
cc, rr = np.meshgrid(np.arange(W), np.arange(H)); X = WEST + (cc + .5 + .5 * (rr & 1)) * SIZE; Y = NORTH - (rr + .667) * ROW
frac = sum(shapely.contains_xy(land, X + dx * SIZE, Y + dy * SIZE).astype(int) for dx, dy in ((0, 0), (.33, 0), (-.33, 0), (.17, .3), (-.17, .3), (.17, -.3), (-.17, -.3)))
is_land = frac >= 4
k = int(round(SIZE / PX)); smooth = gaussian_filter(height, 1.2)
px, py = np.clip(((X - WEST) / PX).astype(int), 0, GW - 1), np.clip(((NORTH - Y) / PX).astype(int), 0, GH - 1)
elevation = gaussian_filter(height, k / 4)[py, px]; rough = (maximum_filter(smooth, k) - minimum_filter(smooth, k))[py, px]
SEA, PLAIN, HILLS, MOUNTAIN, PEAKS, TOWN, CITY = range(7)
terrain = np.where(~is_land, SEA, np.where((elevation > 1750) | ((rough > 520) & (elevation > 1200)), PEAKS, np.where(rough > 260, MOUNTAIN, np.where(rough > 115, HILLS, PLAIN)))).astype(np.uint8)

# --- rivers run along the sides of hexagons --------------------------------------
river = np.zeros((H, W), np.uint8); water = []
for f in features('rivers_lake_centerlines') + features('rivers_europe'):
    g = f['geometry'] and shape(f['geometry'])
    if not g or not g.intersects(window) or not g.intersection(window).length: continue
    g = flat(g.intersection(window)); water.append((f['properties'].get('name') or '', f['properties'].get('scalerank') or 9, g))
tree = shapely.STRtree([g for _, _, g in water])
for r in range(H):
    for c in range(W):
        if not is_land[r, c]: continue
        a = centre(c, r); near = tree.query(Point(a).buffer(SIZE), predicate='intersects')
        if not len(near): continue
        for d, (c2, r2) in enumerate(around(c, r)):
            if 0 <= c2 < W and 0 <= r2 < H and is_land[r2, c2] and any(water[i][2].crosses(LineString([a, centre(c2, r2)])) for i in near): river[r, c] |= 1 << d

# --- towns --------------------------------------------------------------------
towns, where = [], {}
def add(shown, cc, name, people, flags):
    found = [(1, 1, 0, float(name.split(',')[1]), float(name[1:].split(',')[0]))] if name[0] == '@' else sorted(names[cc, name], reverse=True)
    if not found: print('no such place:', shown, name); return
    x, y = km(found[0][3], found[0][4]); c, r = cell(float(x), float(y))
    if not (0 <= c < W and 0 <= r < H): return
    if not is_land[r, c]:                                     # a harbour a little out at sea
        near = [n for m in around(c, r) for n in around(*m) if 0 <= n[0] < W and 0 <= n[1] < H and is_land[n[1], n[0]]]
        if not near: print('in the sea:', shown); return
        c, r = min(near, key=lambda n: (centre(*n)[0] - x) ** 2 + (centre(*n)[1] - y) ** 2)
    where[shown] = (c, r); towns.append((shown, c, r, people, ('p' in flags) | ('r' in flags) << 1 | ('i' in flags) << 2 | (cc != 'ES') << 3))
    terrain[r, c] = CITY if people >= 60 else TOWN if people >= 8 else terrain[r, c]
def table(f): return [l.rstrip('\n').split('|') for l in open(f'{ROOT}/spain/{f}', encoding='utf-8') if l[0] != '#' and l.strip()]
for shown, name, people, flags in table('places.txt'): add(shown, 'ES', name, int(people), flags)
for shown, name, cc, people, flags in table('abroad.txt'): add(shown, cc, name, int(people), flags)
taken = {(c, r) for c, r in where.values()}; known = {t[0] for t in towns}
for name, cc, lon, lat, people in sorted(villages, key=lambda v: -v[4]):
    x, y = km(lon, lat); c, r = cell(float(x), float(y))
    if 0 <= c < W and 0 <= r < H and is_land[r, c] and (c, r) not in taken: taken.add((c, r)); towns.append((name, c, r, 0, 8 if cc != 'ES' else 0))

# --- railways and roads find the easiest ground between two stations -----------------
def path(a, b, per_metre, shared):
    goal = centre(*b); best, came, heap = {a: 0}, {}, [(0, a)]
    while heap:
        f, n = heapq.heappop(heap)
        if n == b: break
        if f > best[n] + math.dist(centre(*n), goal) * .3 + 1e-6: continue
        for d, m in enumerate(around(*n)):
            if not (0 <= m[0] < W and 0 <= m[1] < H) or not is_land[m[1], m[0]]: continue
            step = SIZE * (.3 if shared[n[1], n[0]] >> d & 1 else 1) + abs(elevation[m[1], m[0]] - elevation[n[1], n[0]]) * per_metre + rough[m[1], m[0]] * per_metre * .25 + (1.5 if river[n[1], n[0]] >> d & 1 else 0)
            g = best[n] + step
            if g < best.get(m, 1e18): best[m] = g; came[m] = n; heapq.heappush(heap, (g + math.dist(centre(*m), goal) * .3, m))
    if b not in came: return []
    out = [b]
    while out[-1] != a: out.append(came[out[-1]])
    return out[::-1]
def lay(way, *grids):
    for a, b in zip(way, way[1:]):
        for g in grids: g[a[1], a[0]] |= 1 << around(*a).index(b); g[b[1], b[0]] |= 1 << around(*b).index(a)
rail, double, road = (np.zeros((H, W), np.uint8) for _ in range(3)); length = 0
for line in open(f'{ROOT}/spain/rail.txt', encoding='utf-8'):
    if line[0] == '#' or not line.strip(): continue
    kind, line = (line[0], line[2:]) if line[:2] in ('d ', 'n ') else ('', line)
    s = [x.strip() for x in line.split(',')]
    for a, b in zip(s, s[1:]):
        if a not in where or b not in where: print('rail:', a, b); continue
        if math.dist(centre(*where[a]), centre(*where[b])) > 150: sys.exit(f'{a} and {b} are too far apart to be neighbours on a line: is one of them another town with the same name?')
        w = path(where[a], where[b], .03, rail); length += len(w) - 1; lay(w, rail, *([double] if kind == 'd' else []))
main = [(n, where[n]) for n, c, r, p, f in towns if n in where]
for i, (n, a) in enumerate(main):                           # roads: each town with its natural neighbours
    A = np.array(centre(*a)); D = sorted((math.dist(A, centre(*b)), j) for j, (_, b) in enumerate(main) if j != i)[:14]
    for d, j in D:
        if j > i and d < 190 and not any(max(math.dist(A, centre(*main[q][1])), math.dist(centre(*main[j][1]), centre(*main[q][1]))) < d * .92 for _, q in D if q != j): lay(path(a, main[j][1], .02, road), road)

# --- who held what on 20 July 1936, by province with its exceptions ---------------------
NOBODY, REPUBLIC, NATIONAL, NEUTRAL = range(4)
owner = np.where(is_land, NEUTRAL, NOBODY).astype(np.uint8); province = np.zeros((H, W), np.uint8); provinces = ['']
rebel = {'La Coruña', 'Lugo', 'Orense', 'Pontevedra', 'León', 'Zamora', 'Salamanca', 'Valladolid', 'Palencia', 'Burgos', 'Soria', 'Segovia', 'Ávila', 'La Rioja', 'Navarra', 'Álava', 'Cáceres', 'Zaragoza', 'Huesca', 'Teruel', 'Cádiz', 'Ceuta', 'Melilla'}
spain = [f for f in features('admin_1_states_provinces') if f['properties']['adm0_a3'] == 'ESP' and shape(f['geometry']).intersects(window)]
print(sorted(f['properties']['name'] for f in spain))
for f in spain:
    g = flat(shapely.make_valid(shape(f['geometry']))).buffer(1.2); n = f['properties']['name']; provinces.append(n)
    m = shapely.contains_xy(g, X, Y) & is_land & (province == 0); province[m] = len(provinces) - 1; owner[m] = NATIONAL if n in rebel else REPUBLIC
abroad = np.zeros((H, W), bool)
for f in features('admin_0_countries'):
    if f['properties']['ADM0_A3'] in ('PRT', 'FRA', 'MAR', 'DZA', 'AND', 'GIB'): abroad |= shapely.contains_xy(flat(shapely.make_valid(shape(f['geometry']).intersection(window))).buffer(.5), X, Y)
abroad &= province == 0; before = province.copy()
for r, c in np.argwhere(is_land & (before == 0) & ~abroad):   # shores that the provinces miss
    for c2, r2 in around(c, r):
        if 0 <= c2 < W and 0 <= r2 < H and before[r2, c2]: province[r, c] = before[r2, c2]; owner[r, c] = owner[r2, c2]; break
def paint(who, lonlat, only=None):
    g = shapely.Polygon(np.column_stack(km(*np.array(lonlat).T))); m = shapely.contains_xy(g, X, Y) & is_land
    owner[m & ((province > 0) if only is None else only)] = who
def ring(who, town, radius): c, r = where[town]; x, y = centre(c, r); owner[((X - x) ** 2 + (Y - y) ** 2 < radius ** 2) & is_land & (owner != NEUTRAL)] = who
paint(REPUBLIC, [(-.2, 43), (-.25, 42.5), (-.35, 42.2), (-.35, 41.9), (-.45, 41.6), (-.65, 41.35), (-.75, 41.1), (-.95, 40.6), (-.95, 39.8), (1, 39.8), (1, 43)])   # columns from Catalonia and Valencia
paint(NATIONAL, [(-6.35, 35.02), (-5.6, 34.97), (-4.9, 34.86), (-4, 34.86), (-3.3, 34.95), (-2.9, 35.0), (-2.35, 35.12), (-2.2, 35.4), (-3, 35.6), (-5.2, 36.1), (-6.2, 35.9)], is_land)   # the Protectorate
ring(NATIONAL, 'Sevilla', 34); ring(NATIONAL, 'Utrera', 26); ring(NATIONAL, 'Córdoba', 22); ring(NATIONAL, 'Granada', 16); ring(NATIONAL, 'Oviedo', 7); ring(NATIONAL, 'Palma', 90); ring(NATIONAL, 'Ibiza', 45)
x, y = centre(*where['Tánger']); owner[((X - x) ** 2 + (Y - y) ** 2 < 13 ** 2) & is_land] = NEUTRAL

# --- the painting ----------------------------------------------------------------
stops = [(0, (176, 190, 140)), (150, (196, 201, 150)), (400, (214, 207, 158)), (700, (214, 194, 143)), (1000, (199, 169, 122)), (1400, (172, 139, 104)), (1900, (152, 126, 108)), (2400, (190, 180, 172)), (3400, (246, 246, 244))]
h = gaussian_filter(height, 1.0); rgb = np.stack([np.interp(h, [s[0] for s in stops], [s[1][i] for s in stops]) for i in range(3)], -1)
dx, dy = np.gradient(gaussian_filter(height, .8), PX * 1000)[::-1]; ex = 7.5
light = np.clip((dx * ex * .5 + dy * ex * .5 + .78) / np.sqrt((dx * ex) ** 2 + (dy * ex) ** 2 + 1) / .78, .45, 1.4)
rgb *= light[..., None]; rgb += np.random.default_rng(1).normal(0, 1.6, rgb.shape[:2])[..., None]
away = distance_transform_edt(wet) * PX; deep = np.clip(away / 60, 0, 1) ** .6
sea = np.array([150, 190, 204]) * (1 - deep[..., None]) + np.array([92, 138, 162]) * deep[..., None]
inside = np.clip(distance_transform_edt(~wet) - distance_transform_edt(wet) + .5, 0, 1)[..., None]; rgb = rgb * inside + sea * (1 - inside)
rgb[(away > 0) & (away < 1.1)] *= .86
Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8)).quantize(256, dither=Image.Dither.FLOYDSTEINBERG).save(f'{ROOT}/spain.png', optimize=True)

# --- files -------------------------------------------------------------------------
text = lambda s: struct.pack('<B', len(s.encode())) + s.encode()
with open(f'{ROOT}/spain.map', 'wb') as f:
    f.write(b'HEX1' + struct.pack('<hhfffffH', W, H, SIZE, WEST, EAST, SOUTH, NORTH, len(provinces)) + b''.join(map(text, provinces)))
    for g in (terrain, owner, province, river, rail, double, road): f.write(g.tobytes())
    f.write(np.clip(elevation, 0, 4000).astype('<i2').tobytes())
    parts = [(s, np.asarray(p.simplify(.4).coords)) for n, s, g in water for p in ([g] if g.geom_type == 'LineString' else getattr(g, 'geoms', [])) if p.geom_type == 'LineString' and p.length > 4]
    f.write(struct.pack('<H', len(parts)))
    for s, p in parts: f.write(struct.pack('<BH', int(s), len(p)) + p.astype('<f4').tobytes())
    f.write(struct.pack('<H', len(towns)))
    for n, c, r, p, fl in towns: f.write(struct.pack('<hhHB', c, r, p, fl) + text(n))
n = is_land & (province > 0)
print('land', is_land.sum(), 'Spain', n.sum(), 'terrain', np.bincount(terrain[n], minlength=7), 'owner', np.bincount(owner[n]), 'towns', len(towns), 'rail km', length * SIZE, 'files', [os.path.getsize(f'{ROOT}/{x}') for x in ('spain.map', 'spain.png')])
