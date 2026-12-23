#!/usr/bin/env python3
"""ld_clash.py: names that src/test/*.ld (and the signature lists) bind to two addresses: the linker silently takes one."""
import glob, re, collections
N = collections.defaultdict(set)
for f in glob.glob('src/test/*.ld'):
    t = re.sub(r'/\*.*?\*/', '', open(f).read(), flags=re.S)
    for m in re.finditer(r'(?:PROVIDE\s*\(\s*)?\b(\w+)\s*=\s*0x([0-9A-Fa-f]+)', t): N[m[1]].add((int(m[2], 16), f[13:]))
for f in glob.glob('src/test/sigs_c2*.txt'):
    for l in open(f):
        p = l.split('#')[0].split()
        if len(p) > 3: N[p[1]].add((int(p[0], 16), f[9:]))
import subprocess
for l in subprocess.run(['git', 'grep', '-nE', r'^/\* [0-9A-F]{6}: \w+', '--', 'src/*.c'], capture_output=True, text=True).stdout.split('\n'):
    m = re.match(r'(\S+?):\d+:/\* ([0-9A-F]{6}): (\w+)', l)          # functions defined in C
    if m: N[m[3]].add((int(m[2], 16), m[1]))
for n in sorted(N):
    if len({a for a, f in N[n]}) > 1: print(n, ' '.join('%06X(%s)' % x for x in sorted(N[n])))
# inline helpers in headers that have the name of an original function: a file that includes the header calls something else than one that does not
for l in subprocess.run(['git', 'grep', '-nE', r'^static inline .*\w+ ?\(', '--', 'src/*_c2*.h'], capture_output=True, text=True).stdout.split('\n'):
    m = re.match(r'(\S+?):\d+:static inline [^(=]*?\b(\w+)\s*\(', l)
    if m and m[2] in N: print('inline helper named like a function: %s (%s)' % (m[2], m[1]), ' '.join('%06X(%s)' % x for x in sorted(N[m[2]])))
