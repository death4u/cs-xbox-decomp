#!/usr/bin/env python3
"""dual_names.py (p4): calls and reads in the Vita build that reach a different original function or global than
the original code did, because a name stands for two original addresses (proto_check stage 7).

The bug class: the engine and the game DLL (or two agents' headers) both use a name for different originals, e.g.
COM_Parse = 03EF80 (the engine's, in w10/w24 headers) and COM_Parse = 149F10 (the game DLL's C definition). The
signatures match, so the type stages cannot see it; on the Vita the caller links to whichever C definition carries
the name. This tool compares, for every decompiled function, what the Vita object actually calls and reads with what
the original function calls and reads:
  - the Vita side: the relocations of the function's section in its object (-ffunction-sections, port/vita/build):
    R_ARM_*CALL/JUMP24 -> called symbol, MOVW/MOVT/ABS32 -> referenced symbol;
  - a called symbol's original address: the `/* XXXXXX: name` header of its C definition (aliases of symbols.ld
    resolved); a data symbol's: its place in port/gen/xdata.S;
  - the original side: the function's disassembly (ghidra/export/functions.tsv sizes): direct call targets, and every
    absolute address in an operand;
  - a name's other addresses: every address any source gives it (declaration comments `/* XXXXXX`, GLOBAL comments,
    tests/*thunks*.py, src/test/sigs_c2*.txt, src/test/*.ld).
A finding: the Vita function calls (reads) name N, whose linked definition is at A, the original function never calls
A (never touches [A, A+0x40)), and it does call (touch) another address B of N. That is the original calling B where
the Vita build calls A.
usage: dual_names.py [--all]   (needs a built port/vita/build; exit 1 when anything is found that is not listed in
docs/proto_check.md under "dual names")"""
import os, re, sys, glob, struct, subprocess, collections
import capstone
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = ROOT + '/port/vita/build'
READELF = os.environ.get('VITASDK', '/home/claude/vitasdk') + '/bin/arm-vita-eabi-readelf'
IMGB, XLO, XHI = 0xFFF8, 0x3210C0, 0x807FE0
img = open(ROOT + '/ref/cs_image.bin', 'rb').read()

def sources():
    for dp, dn, fs in os.walk(ROOT + '/src'):
        if '/src/test' in dp + '/': continue
        for f in fs:
            if f.endswith(('.c', '.h')): yield os.path.join(dp, f)

# ---- original addresses of names
defaddr = {}                                   # C definition name -> its original address
addrs = collections.defaultdict(set)           # name -> every address any source gives it
for p in sources():
    t = open(p, errors='replace').read()
    if p.endswith('.c'):
        for m in re.finditer(r'^/\* ([0-9A-F]{6}): (\w+)', t, re.M):
            defaddr.setdefault(m.group(2), int(m.group(1), 16)); addrs[m.group(2)].add(int(m.group(1), 16))
    for l in t.split('\n'):
        m = re.match(r'^[A-Za-z_][^;(]*?\b(\w+)\s*\([^;]*\)\s*(?:W\d+O\(\w+\))?\s*;\s*/\*\s*([0-9A-Fa-f]{6})\b', l)
        if m: addrs[m.group(1)].add(int(m.group(2), 16))
        g = re.findall(r'GLOBAL\(\s*[^,]+,\s*\(?\*?\s*(\w+)', l)
        c = re.search(r';\s*/\*\s*([0-9A-Fa-f]{6}(?:\s*,\s*[0-9A-Fa-f]{6})*)\b', l)
        if g and c:
            al = [int(x, 16) for x in re.split(r'\s*,\s*', c.group(1))]
            if len(al) == len(g):                      # several GLOBALs on a line: their addresses in order
                for n, a in zip(g, al): addrs[n].add(a)
for f in glob.glob(ROOT + '/tests/*thunks*.py'):
    for m in re.finditer(r"\(\s*'(\w+)'\s*,\s*0x([0-9A-Fa-f]+)", open(f).read()): addrs[m.group(1)].add(int(m.group(2), 16))
for f in glob.glob(ROOT + '/src/test/sigs_c2*.txt'):
    for l in open(f):
        p = l.split('#')[0].split()
        if len(p) >= 2 and re.fullmatch(r'[0-9A-Fa-f]{6}', p[0]): addrs[p[1]].add(int(p[0], 16))
for f in glob.glob(ROOT + '/src/test/*.ld'):
    for m in re.finditer(r'^\s*(?:PROVIDE\s*\(\s*)?(\w+)\s*=\s*0x([0-9A-Fa-f]+)', open(f).read(), re.M): addrs[m.group(1)].add(int(m.group(2), 16))
alias = dict(re.findall(r'^(\w+) = (\w+);', open(ROOT + '/port/gen/symbols.ld').read(), re.M))
xdata = {n: int(o, 16) + XLO for n, o in re.findall(r'\.set (\w+), xdata_start \+ 0x([0-9A-Fa-f]+)', open(ROOT + '/port/gen/xdata.S').read())}
sizes = {}
for l in open(ROOT + '/ghidra/export/functions.tsv'):
    p = l.split('\t')
    if p[0] != 'addr': sizes[int(p[0], 16)] = int(p[1])

# ---- the original function: call targets, absolute addresses
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
_orig = {}
def original(a):
    if a in _orig: return _orig[a]
    calls, refs = set(), set()
    n = sizes.get(a)
    if n:
        for i in md.disasm(img[a - IMGB:a - IMGB + n], a):
            if i.mnemonic in ('call', 'jmp'):
                m = re.fullmatch(r'0x([0-9a-f]+)', i.op_str)
                if m: calls.add(int(m.group(1), 16))
            for m in re.finditer(r'0x([0-9a-f]+)', i.op_str):
                v = int(m.group(1), 16)
                if XLO <= v < XHI: refs.add(v)
                elif v in sizes: calls.add(v)          # function addresses pushed / stored (callbacks)
    _orig[a] = (calls, refs); return _orig[a]

# ---- the Vita side: relocations per function section
CALLREL = ('R_ARM_THM_CALL', 'R_ARM_CALL', 'R_ARM_JUMP24', 'R_ARM_THM_JUMP24', 'R_ARM_PC24')
DATAREL = ('R_ARM_THM_MOVW_ABS_NC', 'R_ARM_THM_MOVT_ABS', 'R_ARM_MOVW_ABS_NC', 'R_ARM_MOVT_ABS', 'R_ARM_ABS32')
def vita_uses(obj):
    out = collections.defaultdict(lambda: (set(), set()))
    r = subprocess.run([READELF, '-rW', obj], stdout=subprocess.PIPE, text=True).stdout
    sec = None
    for l in r.split('\n'):
        m = re.match(r"Relocation section '\.rel\.text\.(\w+)'", l)
        if m: sec = m.group(1); continue
        if l.startswith('Relocation section'): sec = None; continue
        if not sec: continue
        p = l.split()
        if len(p) >= 5 and p[2] in CALLREL: out[sec][0].add(p[4])
        elif len(p) >= 5 and p[2] in DATAREL: out[sec][1].add(p[4].split('+')[0])
    return out

def whitelist():
    w = {}
    p = ROOT + '/docs/proto_check.md'
    if os.path.exists(p):
        t = open(p).read()
        i = t.find('## Dual names')
        if i >= 0:
            for m in re.finditer(r'^- `([\w.]+)`: (.*)', t[i:], re.M): w[m.group(1)] = m.group(2)
    return w

def main():
    findings = []
    for obj in glob.glob(B + '/src/**/*.o', recursive=True):
        if '/platform/' in obj: continue
        for fn, (calls, datas) in vita_uses(obj).items():
            fa = defaddr.get(fn)
            if fa is None or fa not in sizes: continue
            ocalls, orefs = original(fa)
            for s in calls:
                t = alias.get(s, s)
                a = defaddr.get(t)
                if a is None or a in ocalls: continue
                other = (addrs[s] | addrs[t]) - {a}
                hit = sorted(other & ocalls)
                if hit: findings.append((fn, s, 'calls %s (C at %06X); the original %06X calls %s' % (s, a, fa, ','.join('%06X' % x for x in hit))))
            for s in datas:
                a = xdata.get(alias.get(s, s))
                if a is None or any(a <= v < a + 0x40 for v in orefs): continue
                other = {v for v in addrs[s] - {a} if not a <= v < a + 0x80000}   # (an address inside the object: a field of it)
                hit = sorted(v for v in other if any(v <= x < v + 0x40 for x in orefs))
                if hit: findings.append((fn, s, 'reads %s (placed at %06X); the original %06X uses %s' % (s, a, fa, ','.join('%06X' % x for x in hit))))
    wl = whitelist(); left = 0
    for fn, s, msg in sorted(set(findings)):
        key = '%s.%s' % (fn, s)
        if key in wl or s in wl:
            if '--all' in sys.argv: print('[ok: %s] %s: %s' % (wl.get(key) or wl.get(s), fn, msg))
            continue
        left += 1; print('%s: %s' % (fn, msg))
    print('dual_names: %d findings, %d left' % (len(set(findings)), left), file=sys.stderr)
    sys.exit(1 if left else 0)
if __name__ == '__main__': main()
