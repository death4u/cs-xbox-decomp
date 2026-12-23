#!/usr/bin/env python3
"""sig_unify.py: settle disagreements between sigs_c2*.txt files after a merge.  The owner of the address range decides
(outside all ranges: the first file).  Pure renames are applied to the whole tree; type differences take the owner's line;
a different argument order is only reported (calls must be changed by hand)."""
import glob, re, collections, subprocess
OWN = [(0x090000, 0x0A0000, "1"), (0x0A0000, 0x0B0000, "2"), (0x0B0000, 0x0C0000, "3"), (0x0C0000, 0x0D0000, "4"), (0x0D0000, 0x0E8000, "1"), (0x0E8000, 0x100000, "2"), (0x1A0000, 0x1BD000, "3"), (0x1BD000, 0x1FE800, "4"), (0x193C30, 0x1970D0, "2"), (0x1970D0, 0x19A560, "3"), (0x19A560, 0x19DE80, "4"), (0x19DE80, 0x1A0000, "1"), (0x100000, 0x126000, "1"), (0x126000, 0x13A800, "2"), (0x13A800, 0x160000, "3"), (0x163300, 0x168000, "2"), (0x16A400, 0x172000, "2"), (0x18C000, 0x193C30, "3"), (0x160000, 0x18C000, "4")]
files = sorted(glob.glob('src/test/sigs_c2*.txt')); A = collections.defaultdict(dict); used = collections.defaultdict(set)
for f in files:
    for l in open(f):
        p = l.split('#')[0].split()
        if len(p) > 3: A[p[0].upper().zfill(6)][f if f not in A[p[0].upper().zfill(6)] else f + '#2'] = p; used[p[1]].add(p[0].upper().zfill(6))
ren = {}; todo = 0
import sys; sys.path.insert(0, 'tools'); import gen_c2; tiny = gen_c2.small()
for a, d in sorted(A.items()):
    if int(a, 16) in tiny and len({p[1] for p in d.values()}) > 1: continue
    if len({tuple(p[1:4]) + tuple(':'.join(x.split(':')[:2]) for x in p[4:]) for p in d.values()}) < 2: continue
    o = next((n for x, y, n in OWN if x <= int(a, 16) < y), None); own = 'src/test/sigs_c2%s.txt' % o
    # a name that already has a C definition wins over an owner's guess
    defd = [p[1] for p in d.values() if subprocess.run(['grep', '-rqE', r'^/\* %s: %s\b' % (a, p[1]), 'src'], capture_output=True).returncode == 0]
    ref = next((p for p in d.values() if p[1] in defd), None) or d.get(own) or d[sorted(d)[0]]
    for f, p in d.items():
        if p[1] != ref[1]:
            if used[p[1]] != {a}: print('NAME USED ELSEWHERE', a, p[1], used[p[1]]); todo += 1; continue
            ren[p[1]] = ref[1]
        lo, lr = [x.split(':')[0] for x in p[4:]], [x.split(':')[0] for x in ref[4:]]
        if lo != lr or p[3] != ref[3]: print('ORDER', a, f[14:19], ' '.join(p[1:]), ' <> ', ' '.join(ref[1:])); todo += 1
        else: d[f] = ref
if ren:
    rx = re.compile(r'\b(' + '|'.join(map(re.escape, sorted(ren, key=len, reverse=True))) + r')\b')
    for f in subprocess.run(['git', 'ls-files', 'src', 'tests'], capture_output=True, text=True).stdout.split():
        if f.endswith(('.c', '.h', '.py', '.txt', '.ld')):
            s = open(f).read(); t = rx.sub(lambda m: ren[m[1]], s)
            if t != s: open(f, 'w').write(t)
    for k, v in ren.items(): print('renamed', k, '->', v)
for f in files:
    out = []; have = set()
    for l in open(f):
        p = l.split('#')[0].split()
        if len(p) > 3 and int(p[0], 16) not in tiny:      # a union merge can leave the same function twice
            k = p[0].upper().zfill(6)
            if k in have: continue
            have.add(k)
        if len(p) > 3 and p[0].upper().zfill(6) in A and f in A[p[0].upper().zfill(6)] and A[p[0].upper().zfill(6)][f][1] == p[1]:
            q = A[p[0].upper().zfill(6)][f]
            if q != p: l = ' '.join(q) + '\n'
        out.append(l)
    open(f, 'w').write(''.join(out))
print('left by hand: %d' % todo)
