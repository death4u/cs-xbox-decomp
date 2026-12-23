#!/usr/bin/env python3
"""sig_clash.py: every disagreement between the src/test/sigs_c2*.txt files (names, argument places, types) at once."""
import glob, collections
A = collections.defaultdict(list); N = collections.defaultdict(set)
for f in sorted(glob.glob('src/test/sigs_c2*.txt')):
    for l in open(f):
        p = l.split('#')[0].split()
        if len(p) > 3: A[p[0].upper().zfill(6)].append((f[14:-4], p[1], ' '.join(p[2:4] + [':'.join(x.split(':')[:2]) for x in p[4:]]))); N[p[1]].add(p[0].upper().zfill(6))
for a in sorted(A):
    if len({x[1:] for x in A[a]}) > 1:
        for x in A[a]: print(a, *x)
for n in N:
    if len(N[n]) > 1: print('one name, several addresses:', n, *sorted(N[n]))
