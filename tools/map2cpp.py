#!/usr/bin/env python3
"""Turns data/map.json into src/sim/map_data.inc."""
import json, sys
m = json.load(open(sys.argv[1])); o = []
T = dict(ciudad='kCity', barrios='kSuburb', bosque='kForest', sierra='kSierra', colinas='kHills', llano='kPlain', ribera='kRiverside')
pts = lambda s: '{' + ','.join('{%sf,%sf}' % tuple(repr(float(v)) for v in p.split(',')) for p in s.split()) + '}'
K = list(m['z'])
o.append('M.w=%s;M.h=%s;' % (m['w'], m['h']))
for k, z in m['z'].items():
    o.append('M.zones.push_back({"%s","%s",%s,%d,%s,{%d,%d},%s});' % (k, z['n'], T[z['t']], z['v'], 'kRepublic' if z['o'] == 'R' else 'kNational', z['x'], z['y'], pts(z['p'])))
for a, b, p, r in m['a']:
    # neighbour lists keep the file order; the edge itself is stored with its keys sorted
    o.append('add_edge(%d,%d,%s,%s,%s);' % (K.index(a), K.index(b), 'true' if a < b else 'false', 'true' if r else 'false', pts(p)))
for n, p in m['r']:
    o.append('M.rivers.push_back({"%s",%s});' % (n, pts(p)))
open(sys.argv[2], 'w').write('\n'.join(o) + '\n')
