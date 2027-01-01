#!/usr/bin/env python3
"""What tools/hexmap.py promises about laying real track."""
import os, sys, tempfile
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
layers = [[[bytearray(W) for _ in range(H)] for _ in range(2)] for _ in range(2)]
stations = []
hexmap.lay_real(grid, items, land, layers, stations)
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

with tempfile.TemporaryDirectory() as d:                      # a "HEX2" file comes back as it was written
    path, rails = os.path.join(d, 'm.map'), os.path.join(d, 'r.txt')
    blank = [bytes([1]) * (W * H)] + [bytes(W * H)] * 8
    hexmap.write(path, (W, H, SIZE, -80, 80, -70, 70), [''], blank, bytes(2 * W * H), b'\0\0\0\0', [(1, 2, 1, 'Irún')])
    assert hexmap.read(path)[2] == blank and hexmap.read(path)[5] == [(1, 2, 1, 'Irún')]
    open(rails, 'w', encoding='utf-8').write('# source: pending\n' + ''.join(
        f'track {hexmap.GAUGES[i[1]]} single ' + ' '.join('%.6f,%.6f' % p for p in i[3]) + '\n' for i in items[:3])
        + 'station broad %.6f,%.6f Empalme\n' % items[3][2])
    stdout, sys.stdout = sys.stdout, open(os.devnull, 'w'); hexmap.relay(path, rails); sys.stdout = stdout
    got = hexmap.read(path)
    assert got[2][4] == b''.join(broad) and got[2][7] == b''.join(narrow) and got[5] == stations
print('tracks: all promises hold')
