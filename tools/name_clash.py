#!/usr/bin/env python3
"""name_clash.py (p1): a name declared in a header with one original address ("void Foo(...); /* 03EF80 */") while the C
function of that name is the decompilation of another address ("/* 149F10: Foo */").  The Vita build links the calls to
the defined one, so the callers run the wrong function (found: COM_Parse 03EF80 vs the game DLL's 149F10).
Prints: name, the declared address and where, the defined address."""
import os, re
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
defined = {}
for dp, _, fs in os.walk(ROOT + '/src'):
    if '/test' in dp: continue
    for f in fs:
        if f.endswith('.c'):
            for m in re.finditer(r'/\* ([0-9A-F]{6}): (\w+)', open(os.path.join(dp, f), errors='replace').read()):
                defined.setdefault(m.group(2), set()).add(m.group(1))
for dp, _, fs in os.walk(ROOT + '/src'):
    if '/test' in dp or '/platform' in dp: continue
    for f in fs:
        if not f.endswith('.h'): continue
        txt = open(os.path.join(dp, f), errors='replace').read()
        for m in re.finditer(r'^[A-Za-z_][^;(\n]*?\b(\w+)\s*\([^;]*\)\s*;[ \t]*/\*\s*([0-9A-Fa-f]{6})\b', txt, re.M):
            n, a = m.group(1), m.group(2).upper()
            if n in defined and a not in defined[n]:
                # a #define of the name to another one in the same header (the fix) silences it
                if re.search(r'#define\s+' + n + r'\s+\w+', txt): continue
                print(n, 'declared', a, 'in', os.path.relpath(os.path.join(dp, f), ROOT), '- defined as', ','.join(sorted(defined[n])))
