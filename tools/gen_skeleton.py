#!/usr/bin/env python3
"""gen_skeleton.py: everything the Vita build needs besides the decompiled sources, generated into port/gen/:
- stubs.c: one stub per game function not decompiled yet (FUN_xxxxxx, logs and stops when reached)
- symbols.ld: original globals the decompiled code uses (src/test/*.ld names in the data range), placed at their offset
  in xdata (the original .rdata/.data contents, port/gen/xdata.S); functions named there get a named stub
- protos.h: prototypes of the stubs
A function counts as decompiled when a `/* XXXXXX: Name` header in src/ names it."""
import subprocess, sys, os, re, csv, json
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = ROOT + '/port/gen'; os.makedirs(out, exist_ok=True)
done = {}
for dp, dn, fns in os.walk(ROOT + '/src'):
    if '/src/test' in dp: continue
    for fn in fns:
        if fn.endswith('.c'):
            for m in re.finditer(r'/\* ([0-9A-F]{6}): (\w+)', open(os.path.join(dp, fn), errors='replace').read()): done[int(m.group(1), 16)] = m.group(2)
funcs = [r for r in csv.DictReader(open(ROOT + '/ghidra/export/functions.tsv'), delimiter='\t')]
game = [r for r in funcs if 0x12000 <= int(r['addr'], 16) < 0x240220]
XDATA_LO, XDATA_HI = 0x3210C0, 0x807FE0
named = {}
for f in os.listdir(ROOT + '/src/test'):
    if f.endswith('.ld'):
        for m in re.finditer(r'^\s*(?:PROVIDE\s*\(\s*)?(\w+)\s*=\s*0x([0-9A-Fa-f]+)\s*\)?\s*;', open(ROOT + '/src/test/' + f).read(), re.M): named[m.group(1)] = int(m.group(2), 16)
# functions declared in headers with their original address (/* XXXXXX ... */) but defined only by test thunks
for dp, _, fs in os.walk(ROOT + '/src'):
    if '/test' in dp or '/platform' in dp: continue
    for f in fs:
        if f.endswith('.h'):
            for m in re.finditer(r'^[A-Za-z_][^;(\n]*?\b(\w+)\s*\([^;]*\)\s*;[ \t]*/\*\s*([0-9A-Fa-f]{6})\b', open(os.path.join(dp, f)).read(), re.M):
                named.setdefault(m.group(1), int(m.group(2), 16))
# names that test thunks map to original functions: ('Name', 0xADDR, ...) in tests/*thunks*.py
for f in os.listdir(ROOT + '/tests'):
    if 'thunk' in f and f.endswith('.py'):
        for m in re.finditer(r"\(\s*'(\w+)'\s*,\s*0x([0-9A-Fa-f]+)", open(ROOT + '/tests/' + f).read()): named.setdefault(m.group(1), int(m.group(2), 16))
for l in open(ROOT + '/docs/extern_funcs.tsv'):
    if l.strip() and not l.startswith('#'): n, a = l.split()[:2]; named.setdefault(n, int(a, 16))
# chat2's signature lists: ADDR NAME ... in src/test/sigs_c2*.txt (tools/gen_c2.py)
import glob as _g
for f in _g.glob(ROOT + '/src/test/sigs_c2*.txt'):
    for l in open(f):
        l = l.split('#')[0].split()
        if len(l) >= 2 and re.fullmatch(r'[0-9A-Fa-f]{5,8}', l[0]): named.setdefault(l[1], int(l[0], 16))
if os.path.exists(ROOT + '/tools/gen_c2.py'): subprocess.call([sys.executable, ROOT + '/tools/gen_c2.py'])
NOT_NAMES = {'__attribute__', '__asm__', 'if', 'for', 'while', 'switch', 'return', 'sizeof', 'defined'}
# function names actually defined in the decompiled C (a header comment alone does not define one)
defined = set()
for dp, _, fs in os.walk(ROOT + '/src'):
    if '/test' in dp: continue
    for f in fs:
        if f.endswith('.c'):
            defined |= set(re.findall(r'^(?!static\b)[A-Za-z_][\w \*\(\),]*?\b(\w+)\s*\([^;{]*\)\s*\{', open(os.path.join(dp, f), errors='replace').read(), re.M))
# address -> the name actually defined right after its header comment
defname = {}
for dp, _, fs in os.walk(ROOT + '/src'):
    if '/test' in dp: continue
    for f in fs:
        if f.endswith('.c'):
            for m in re.finditer(r'/\*\s*([0-9A-Fa-f]{6}):[^*]*(?:\*(?!/)[^*]*)*\*/\s*\n(?:[^\n{;]*\n){0,2}?[^\n{;(]*?\b(\w+)\s*\([^;{]*\)\s*\{', open(os.path.join(dp, f), errors='replace').read()):   # a definition, not a declaration (p4)
                if m.group(2) in defined and m.group(2) not in NOT_NAMES: defname.setdefault(int(m.group(1), 16), m.group(2))
dnames = set(done.values())
libc = set(open(ROOT + '/port/libc_symbols.txt').read().split()) | set(open(ROOT + '/src/platform/provided.txt').read().split())
# XAPI / CRT functions the platform supplies natively (docs/xapi_names.tsv: address, native name): another name of the
# same original address (e.g. CreateEvent_xb) becomes an alias of the native function instead of a stub
native_at = {}
for l in open(ROOT + '/docs/xapi_names.tsv'):
    f = l.split()
    if len(f) >= 2 and re.fullmatch(r'[0-9A-Fa-f]{6}', f[0]) and f[1] in libc: native_at[int(f[0], 16)] = f[1]
for m in re.finditer(r'^/\*\s*([0-9A-Fa-f]{6})\s*\*/[^;(]*?\b(\w+)\s*\(', open(ROOT + '/src/platform/xapi/xapi.h').read(), re.M):
    if m.group(2) in libc or m.group(2) in defined: native_at.setdefault(int(m.group(1), 16), m.group(2))
# and any provided name whose original address is known (CloseHandle_xb = CloseHandle: same address) (agent p4)
for n, a in sorted(named.items()):
    if n in libc and n in set(open(ROOT + '/src/platform/provided.txt').read().split()): native_at.setdefault(a, n)
xapi_alias = {n: native_at[a] for n, a in named.items() if a in native_at and n != native_at[a] and n not in defined and n not in libc and a < XDATA_LO}
with open(out + '/stubs.c', 'w') as w:
    w.write('/* generated by tools/gen_skeleton.py: game functions not decompiled yet */\n#include "decomp_missing.h"\n')
    for r in game:
        a = int(r['addr'], 16)
        if a in done: continue
        w.write('void FUN_%08x(void) { decomp_missing(0x%06X); }\n' % (a, a))
    for n, a in sorted(named.items()):
        if a < XDATA_LO and n not in defined and n not in libc and n not in xapi_alias and (a not in done or a not in defname):
            w.write('__attribute__((weak)) void %s(void) { decomp_missing(0x%06X); }\n' % (n, a))
with open(out + '/symbols.ld', 'w') as w:
    w.write('/* generated by tools/gen_skeleton.py: original globals inside xdata */\n')
    for n, a in sorted(named.items()):
        if XDATA_LO <= a < XDATA_HI: continue   # in xdata.S: a linker-script "xdata_start + offset" is an absolute symbol, which the Vita loader does not relocate
        elif a in defname and n != defname[a] and n not in defined and n not in libc and n not in dnames: w.write('%s = %s;\n' % (n, defname[a]))   # same original function under another name
        elif n in xapi_alias: w.write('%s = %s;\n' % (n, xapi_alias[n]))   # another name of a natively supplied XAPI/CRT function
with open(out + '/xdata.S', 'w') as w:
    w.write('/* the original .rdata .. .XTLID contents (0x%X-0x%X) */\n    .section .xdata, "aw"\n    .balign 4096\n    .global xdata_start\nxdata_start:\n    .incbin "%s/ref/cs_image.bin", 0x%X, 0x%X\n'
            % (XDATA_LO, XDATA_HI, ROOT, XDATA_LO - 0xFFF8, XDATA_HI - XDATA_LO))
    # the original globals as section-relative symbols (the Vita loads the data segment wherever it likes:
    # Vita3K put it 0xD0000 above the linked address, so absolute symbols pointed into nothing)
    for n, a in sorted(named.items()):
        if XDATA_LO <= a < XDATA_HI: w.write('    .global %s\n    .set %s, xdata_start + 0x%X\n' % (n, n, a - XDATA_LO))
print('decompiled %d, stubs %d, data symbols %d' % (len([a for a in done if 0x12000 <= a < 0x240220]), len(game) - len([a for a in done if 0x12000 <= a < 0x240220]), sum(1 for a in named.values() if XDATA_LO <= a < XDATA_HI)))
# pointers inside xdata (vtables, function tables, pointers to data), the kernel imports and the static constructors:
# port/gen/relocs.c (tools/gen_relocs.py)
sys.path.insert(0, ROOT + '/tools'); import gen_relocs
gen_relocs.run(done, defname, named, defined, libc, game, out)
