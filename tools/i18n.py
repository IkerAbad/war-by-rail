#!/usr/bin/env python3
"""i18n.py <texts.inc>: turns the texts of the game and data/es.txt into a table of whole texts.
The game is written in English. data/es.txt holds pairs of lines, English and Spanish, with a
blank line between pairs. A text with markup is cut at its tags and each piece is translated on
its own, so markup never appears in the file. A "^word" at the end of a piece tells apart two
texts that read the same in English and not in Spanish; it is part of the key and never shown.
Warns, naming them, of the texts that have no Spanish or whose Spanish loses a placeholder:
those are shown in English."""
import os, re, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
LITERAL = r'"((?:[^"\\\n]|\\.)*)"'
def read(p): return open(os.path.join(ROOT, p), encoding='utf-8').read()
def spoken(t): return re.search(r'[A-Za-zÁ-ú]', re.sub(r'\{[^}]*\}', '', t))
def shown(piece): return re.sub(r'\^[a-z]+(?=\s*$)', '', piece)
def texts():
    found = {}
    for folder in ('src/sim', 'src/app'):
        for f in sorted(os.listdir(os.path.join(ROOT, folder))):
            if not f.endswith('.cpp') or f == 'text.cpp': continue
            s = re.sub(r'(?m)^\s*(//|#include).*$', '', read(f'{folder}/{f}'))
            tagged = re.findall(LITERAL + '_[tk]', s)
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
def translations():
    """The pairs of data/es.txt, and what is wrong in the file, for the warning."""
    spanish, wrong = {}, []
    if not os.path.exists(os.path.join(ROOT, 'data/es.txt')): return spanish, wrong
    for block in re.split(r'\n\s*\n', read('data/es.txt').strip('\n')):
        lines = block.split('\n')
        if len(lines) == 1:
            if lines[0]: wrong.append(f'{lines[0]}   [no Spanish line]')
        elif len(lines) > 2: wrong.append(' / '.join(lines) + '   [not one English line and one Spanish line, all left out]')
        else:
            if lines[0] in spanish: wrong.append(f'{lines[0]}   [repeated, the last one counts]')
            spanish[lines[0]] = lines[1]
    return spanish, wrong
def main():
    spanish, wrong = translations()
    if wrong:
        print(f'warning: {len(wrong)} entries of data/es.txt to fix:', file=sys.stderr); print('\n'.join(f'  data/es.txt: {x}' for x in wrong), file=sys.stderr)
    missing, rows, holes = {}, [], lambda t: sorted(re.findall(r'\{[^}]*\}', t))
    for x, f in texts().items():
        en, es = '', ''
        for is_text, p in pieces(x):
            core = p.strip()
            if not is_text or not spoken(core): en += p; es += p; continue
            english = shown(core)
            other = spanish.get(core)
            if other is None: missing.setdefault(core, f)
            elif holes(other) != holes(english): missing.setdefault(core + '   [placeholders differ]', f); other = None
            left, right = p[:len(p) - len(p.lstrip())], p[len(p.rstrip()):]
            en += left + english + right
            es += left + (english if other is None else other) + right
        rows.append((x, en, es))
    if missing:
        print(f'warning: {len(missing)} texts without Spanish, shown in English:', file=sys.stderr); print('\n'.join(f'  {f}: {x}' for x, f in missing.items()), file=sys.stderr)
    q = lambda t: '"' + t.replace('\\n', '\x01').replace('\\', '\\\\').replace('"', '\\"').replace('\x01', '\\n') + '"'
    out = sys.argv[1]; os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'w', encoding='utf-8').write(''.join(f'{{{q(k)}, {q(en)}, {q(es)}}},\n' for k, en, es in rows if not k == en == es)); print(len(rows), 'texts')
if __name__ == '__main__': main()
