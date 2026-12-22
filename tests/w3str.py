#!/usr/bin/env python3
"""w3str.py ADDR..: the strings an original function pushes (immediates that point at strings), in code order"""
import sys, re, subprocess, os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
img = open(ROOT + '/ref/cs_image.bin', 'rb').read()
def s(a):
    o = a - 0xFFF8
    if o < 0 or o >= len(img): return None
    e = img.find(b'\0', o)
    t = img[o:e]
    return t.decode('latin1') if 2 <= len(t) < 200 and all(32 <= c < 127 for c in t) else None
for a in sys.argv[1:]:
    out = subprocess.run(['python3', ROOT + '/tools/disasm.py', a, '400'], capture_output=True, text=True).stdout
    print('==', a)
    for l in out.split('\n'):
        if 'int3' in l: break
        for m in re.findall(r'0x([0-9a-f]{6})\b', l):
            t = s(int(m, 16))
            if t: print('  %s  %s  "%s"' % (l.split()[0], m, t))
