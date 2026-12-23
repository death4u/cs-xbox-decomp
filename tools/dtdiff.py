#!/usr/bin/env python3
"""dtdiff.py (agent w52): run tools/difftest.py on test files and print each mismatch as the first differing byte of
each differing output (with 40 hex digits of context) instead of the whole hex dump.
Usage: python3 tools/dtdiff.py test_x.py [...]   (from anywhere; set DTDIFF_CTX for more context)"""
import sys, os, re, ast, subprocess
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CTX = int(os.environ.get('DTDIFF_CTX', 40))
p = subprocess.run([sys.executable, '-B', 'difftest.py'] + sys.argv[1:], cwd=ROOT + '/tools',
                   env={**os.environ, 'PYTHONPATH': '../tests'}, capture_output=True, text=True)
for l in (p.stdout + p.stderr).split('\n'):
    m = re.match(r'  mismatch case (\d+): eax (\S+) / (\S+), out (\[.*?\]) / (\[.*\])$', l)
    if not m:
        print(l[:400]); continue
    a, b = ast.literal_eval(m.group(4)), ast.literal_eval(m.group(5))
    s = '  case %s eax %s/%s' % (m.group(1), m.group(2), m.group(3))
    for k, (x, y) in enumerate(zip(a, b)):
        if x == y: continue
        if isinstance(x, str):
            n = min(len(x), len(y)); i = next((i for i in range(n) if x[i] != y[i]), n)
            s += ' out%d@byte%d: %s / %s' % (k, i // 2, x[max(0, i - CTX):i + CTX], y[max(0, i - CTX):i + CTX])
        else:
            s += ' out%d: %s / %s' % (k, str(x)[:200], str(y)[:200])
    print(s)
sys.exit(p.returncode)
