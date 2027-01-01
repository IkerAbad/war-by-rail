#!/usr/bin/env python3
"""Every file of historical data must say where it comes from, in lines "# source: ...".
Fails if one says nothing. Lists the ones still pending; with --release those fail too."""
import glob, os, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
silent, pending = [], []
for f in sorted(glob.glob(ROOT + '/data/spain/*.txt') + glob.glob(ROOT + '/data/scenarios/*.txt')):
    name, said = os.path.relpath(f, ROOT), [l[9:].strip() for l in open(f, encoding='utf-8') if l.startswith('# source:')]
    if not any(said): silent.append(name)
    pending += [f'{name}: {s}' for s in said if s.startswith('pending')]
for s in silent: print('no source:', s)
for s in pending: print('pending:', s)
sys.exit(1 if silent or (pending and '--release' in sys.argv) else 0)
