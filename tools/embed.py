#!/usr/bin/env python3
"""Writes an assembly file that puts every asset inside the executable."""
import os, sys
out, files = sys.argv[1], sys.argv[2:]
s = ['.section .rodata']
for i, f in enumerate(files):
    s += ['.balign 16', f'asset{i}: .incbin "{os.path.abspath(f)}"', f'asset{i}_end:', f'name{i}: .asciz "{os.path.basename(f)}"']
s += ['.section .data.rel.ro,"aw"' if 'win' not in out else '.data', '.balign 16', '.globl kAssets', 'kAssets:'] + [f'.quad name{i}, asset{i}, asset{i}_end' for i in range(len(files))]
s += ['.globl kAssetCount', '.balign 4', f'kAssetCount: .long {len(files)}']
if len(sys.argv) and 'win' not in out: s += ['.section .note.GNU-stack,"",@progbits']
open(out, 'w').write('\n'.join(s) + '\n')
