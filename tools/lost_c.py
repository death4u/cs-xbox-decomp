#!/usr/bin/env python3
"""lost_c.py: functions that a header comment or a test claims but that have no C definition in build/decomp.elf (lost in a merge): the
weak alias of the original stands in for them and every test would pass."""
import subprocess, re, sys, glob
sys.path[:0] = ['tools', 'tests']; import gen_c2
S = gen_c2.load_sigs(); sym = {}
for l in subprocess.run(['nm', 'build/decomp.elf'], capture_output=True, text=True).stdout.split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
stand = lambda n, a: n not in sym or sym[n] == a or sym[n] == sym.get('c2o_' + n)
bad = {}
for l in subprocess.run(['git', 'grep', '-nE', r'^/\* [0-9A-F]{6}: \w+', '--', 'src/*_c2*.c'], capture_output=True, text=True).stdout.split('\n'):
    m = re.match(r'(\S+?):\d+:/\* ([0-9A-F]{6}): (\w+)', l)
    if m and stand(m[3], int(m[2], 16)): bad.setdefault(m[3], set()).add(m[2] + ' header in ' + m[1])
for f in glob.glob('tests/test_*_c2*.py'):
    for n in re.findall(r"case\(\s*'(\w+)'", open(f).read()):
        if n in S and stand(n, S[n][0]): bad.setdefault(n, set()).add('%06X test in %s' % (S[n][0], f))
for n in sorted(bad): print(n, '; '.join(sorted(bad[n])))
print('%d without C' % len(bad)); sys.exit(bool(bad))
