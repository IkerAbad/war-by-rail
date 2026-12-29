#!/usr/bin/env python3
"""i18n.py <english.inc>: turns data/en.txt into a table of whole texts.
data/en.txt holds pairs of lines, Spanish and English, with a blank line between pairs. A
text with markup is cut at its tags and each piece is translated on its own, so markup never
appears in the file. A lone "-" means that nothing is said in English.
Fails, naming them, if a text of the game has no translation or loses a placeholder."""
import os, re, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
LITERAL = r'"((?:[^"\\\n]|\\.)*)"'
def read(p): return open(os.path.join(ROOT, p), encoding='utf-8').read()
def spoken(t): return re.search(r'[A-Za-zÁ-ú]', re.sub(r'\{[^}]*\}', '', t))
def texts():
    found = {}
    for folder in ('src/sim', 'src/app'):
        for f in sorted(os.listdir(os.path.join(ROOT, folder))):
            if not f.endswith('.cpp') or f == 'text.cpp': continue
            s = re.sub(r'(?m)^\s*(//|#include).*$', '', read(f'{folder}/{f}'))
            tagged = re.findall(LITERAL + '_t', s)
            if f in ('data.cpp', 'game.cpp'): tagged += [x for x in re.findall(LITERAL, s) if not re.fullmatch(r'[a-z]{3}', x)]
            for a in re.findall(r'static constexpr const char\*(?! views)[^=]*= \{(.*?)\};', s): tagged += re.findall(LITERAL, a)
            for x in tagged: found.setdefault(x.replace('\\"', '"'), f)
    return {x: f for x, f in found.items() if spoken(re.sub(r'<[^>]*>', '', x)) or 'tip=' in x}
def pieces(x):
    """(is_text, piece) pairs that join back into x."""
    out = []
    head = re.match(r'[^<>]*"[^<>]*>', x)                    # x begins inside a tag
    if head: out.append((False, head.group())); x = x[head.end():]
    for p in re.split(r'(<[^<>]*>|<[^<>]*$)', x):
        if p.startswith('<') and 'tip="' in p:
            before, rest = p.split('tip="', 1); tip, after = rest.split('"', 1)
            out += [(False, before + 'tip="'), (True, tip), (False, '"' + after)]
        else: out.append((not p.startswith('<'), p))
    return [(t, p) for t, p in out if p]
def main():
    english = {}
    for pair in re.split(r'\n\s*\n', read('data/en.txt').strip('\n')) if os.path.exists(os.path.join(ROOT, 'data/en.txt')) else []:
        es, en = pair.split('\n'); english[es] = '' if en == '-' else en
    missing, rows, holes = {}, [], lambda t: sorted(re.findall(r'\{[^}]*\}', t))
    for x, f in texts().items():
        y = ''
        for is_text, p in pieces(x):
            core = p.strip()
            if not is_text or not spoken(core): y += p; continue
            if core not in english: missing.setdefault(core, f); continue
            en = english[core]
            if holes(en) != holes(core): missing.setdefault(core + '   [placeholders differ]', f)
            y += p[:len(p) - len(p.lstrip())] + en + p[len(p.rstrip()):] if en else ''
        rows.append((x, y))
    if missing:
        print(f'{len(missing)} texts without English:', file=sys.stderr); print('\n'.join(missing), file=sys.stderr); sys.exit(1)
    q = lambda t: '"' + t.replace('\\n', '\x01').replace('\\', '\\\\').replace('"', '\\"').replace('\x01', '\\n') + '"'
    out = sys.argv[1]; os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'w', encoding='utf-8').write(''.join(f'{{{q(a)}, {q(b)}}},\n' for a, b in rows if a != b)); print(len(rows), 'texts in English')
if __name__ == '__main__': main()
