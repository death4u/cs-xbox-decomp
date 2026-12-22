#!/usr/bin/env python3
"""show.py ADDR...: Ghidra's C for functions of the image (from ghidra/export)."""
import sys, re
for a in sys.argv[1:]:
    a = int(a, 16); f = 'ghidra/export/fn_%04X.c' % (a >> 16)
    s = open(f, errors='replace').read()
    m = re.search(r'/\* %06X size (\d+) \*/\n(.*?)(?=\n/\* [0-9A-F]{6} size |\Z)' % a, s, re.S)
    print(m.group(0) if m else 'not found %06X' % a)
