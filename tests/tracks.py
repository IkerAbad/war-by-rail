#!/usr/bin/env python3
"""What tools/hexmap.py promises about laying real track."""
import os, struct, sys, tempfile
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
import hexmap

W, H, SIZE = 40, 40, 4.0
grid = hexmap.Grid(W, H, SIZE, -80, 70)
land = lambda c, r: True
def lonlat(x, y):                                             # back from kilometres, by search
    lon, lat = -3.0, 40.0
    for _ in range(40):
        X, Y = hexmap.km(lon, lat); lon += (x - X) / 85; lat += (y - Y) / 111
    return lon, lat
def reach(net, a):
    seen, todo = {a}, [a]
    while todo:
        c, r = todo.pop()
        for d, n in enumerate(grid.around(c, r)):
            if net[r][c] >> d & 1 and n not in seen: seen.add(n); todo.append(n)
    return seen

def track(gauge, points): return 'track', gauge, 0, [lonlat(*p) for p in points]
main = [(-60, -20), (-20, -8), (20, 9), (60, 22)]             # a bent main line, a branch that meets it between two of its
branch = [(0, -40), (2, -20), (0, .5)]                        # points, and a narrow line alongside the branch
items = [track(0, main), track(0, branch), track(1, branch), ('station', 0, lonlat(0, .5), 'Empalme')]
def quiet(f, *a):
    stdout, sys.stdout = sys.stdout, open(os.devnull, 'w')
    try: return f(*a)
    finally: sys.stdout = stdout
networks, layers, stations, _ = quiet(hexmap.lay_rails, grid, items, land, {}, None)
broad, narrow = layers[0][0], layers[1][0]
start = grid.cell(*main[0])
for end in (main[-1], branch[0]): assert grid.cell(*end) in reach(broad, start), end
assert grid.cell(*branch[-1]) in reach(narrow, grid.cell(*branch[0]))
assert grid.cell(*main[0]) not in reach(narrow, grid.cell(*branch[0])), 'the gauges joined'
(c, r, gauge, name), = stations
assert broad[r][c] and (c, r) == grid.cell(0, .5)
run, = grid.trace(main, land)
assert all(b in grid.around(*a) for a, b in zip(run, run[1:]))
assert not any(b in grid.around(*a) for a, b in zip(run, run[2:])), 'clipped corners left in'
# a course that looks into the hexagon next door and comes back leaves no stub there, unless a station stands in it
_, northeast, _, _, _, southeast = grid.around(20, 20); west, middle, out = grid.centre(18, 20), grid.centre(20, 20), grid.centre(*northeast)
peep = [m + .6 * (s - m) for m, s in zip(middle, grid.centre(*southeast))]
course = [west, middle, peep, middle, out]; straight = [(18, 20), (19, 20), (20, 20), northeast]
assert grid.cell(*peep) == southeast and grid.trace(course, land) == [straight], 'a stub was left beside the line'
(run,) = grid.trace(course, land, {southeast}); assert southeast in run and set(straight) < set(run)

def refused(f, *a):
    try: quiet(f, *a)
    except SystemExit as e: return str(e)
    raise AssertionError('should have given up')
def words(items, names=hexmap.NETS):
    return ''.join(
        (f'track {names[i[1]]} single ' + ' '.join('%.6f,%.6f' % p for p in i[3]) if i[0] == 'track' else 'station %s %.6f,%.6f %s' % (names[i[1]], *i[2], i[3])) + '\n' for i in items)

with tempfile.TemporaryDirectory() as d:                      # a "HEX2" file comes back as it was written
    path, rails = os.path.join(d, 'm.map'), os.path.join(d, 'r.txt')
    blank = [bytes([1]) * (W * H)] + [bytes(W * H)] * 8
    write = lambda rest=b'\0\0\0\0', stations=(): hexmap.write(path, (W, H, SIZE, -80, 80, -70, 70), [''], blank, bytes(2 * W * H), rest, list(stations))
    def say(s): open(rails, 'w', encoding='utf-8').write('# source: pending\n' + s)
    def net(i, other=None):                                   # a grid of the file, or of one of its other networks
        got = hexmap.read(path); g = got[2][i] if other is None else got[6][other][2]
        return [bytearray(g[r * W:(r + 1) * W]) for r in range(H)]
    write(stations=[(1, 2, 1, 'Irún')])
    assert hexmap.read(path)[2] == blank and hexmap.read(path)[5] == [(1, 2, 1, 'Irún')]
    say(words(items)); quiet(hexmap.relay, path, rails)
    got = hexmap.read(path)
    assert got[2][4] == b''.join(layers[0][0]) and got[2][7] == b''.join(layers[1][0]) and got[5] == stations and got[6] == []

    # longitude and latitude swapped, nearly everything off the map, or nothing at all: the map is left as it was
    before = open(path, 'rb').read()
    say(words([('track', 0, 0, [(y, x) for x, y in items[0][3]]), ('station', 0, items[3][2][::-1], 'Empalme')]))
    assert 'swapped' in refused(hexmap.relay, path, rails)
    say(words([track(0, [(500, 500), (560, 520)])]))
    assert 'outside' in refused(hexmap.relay, path, rails)
    say(''); assert 'no railway' in refused(hexmap.relay, path, rails)
    say('track ancha single 1,1\n'); assert 'ancha' in refused(hexmap.relay, path, rails)
    assert open(path, 'rb').read() == before

    # two networks that share hexagons stay two
    other = [(-60, -20), (-20, -8), (20, 9)]                  # the same ground as the main line
    say('net mina narrow\n' + words([track(1, main), ('track', 2, 0, [lonlat(*p) for p in other])], ('broad', 'narrow', 'mina')))
    quiet(hexmap.relay, path, rails)
    (name, narrow, _, _), = hexmap.read(path)[6]
    assert name == 'mina' and narrow == 1 and grid.cell(*main[-1]) in reach(net(7), start) and grid.cell(*main[-1]) not in reach(net(0, 0), start)
    assert grid.cell(*other[-1]) in reach(net(0, 0), start) and not any(map(any, net(4)))

    # lines with no course go between the towns of the map
    towns = [('West', 2, 10), ('East', 30, 10), ('South', 2, 30), ('North', 30, 30)]
    write(struct.pack('<HH', 0, len(towns)) + b''.join(struct.pack('<hhHB', c, r, 0, 0) + hexmap.text(n) for n, c, r in towns))
    say('net francia broad\nd West, East\nn West, South\non francia d East, North\n'); quiet(hexmap.relay, path, rails)
    assert (30, 10) in reach(net(4), (2, 10)) and (2, 30) in reach(net(7), (2, 10)) and (2, 30) not in reach(net(4), (2, 10))
    assert (30, 30) in reach(net(0, 0), (30, 10)) and (30, 30) not in reach(net(4), (2, 10))
    assert net(5) == net(4) and not any(map(any, net(8)))
print('tracks: all promises hold')

# other names for some towns: nothing else of the map changes, and the rivers before them are stepped over
word = hexmap.text
def places(*names): return struct.pack('<HBH', 1, 2, 2) + bytes(16) + struct.pack('<H', len(names)) + b''.join(struct.pack('<hhHB', i, 7, 12, 1) + word(n) for i, n in enumerate(names))
assert hexmap.rename(places('Ontinyent', 'Albaida'), {'Ontinyent': 'Onteniente'}) == places('Onteniente', 'Albaida')
assert hexmap.rename(places('Ontinyent', 'Albaida'), {}) == places('Ontinyent', 'Albaida')
