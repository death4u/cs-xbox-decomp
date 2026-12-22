#!/usr/bin/env python3
"""w3cmp.py A B [N]: diff two similar original functions (jump targets made relative), to port one decompiled
function to its siblings; constants that are addresses of doubles/floats/strings are shown with their values"""
import sys, re, subprocess, os, difflib, struct
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
img = open(ROOT + '/ref/cs_image.bin', 'rb').read()
def val(a, dbl):
    o = a - 0xFFF8
    if not (0 <= o < len(img)): return ''
    e = img.find(b'\0', o); t = img[o:e]
    if 2 <= len(t) < 100 and all(32 <= c < 127 for c in t): return '"%s"' % t.decode()
    return '=%g' % struct.unpack('<d' if dbl else '<f', img[o:o + (8 if dbl else 4)])[0]
def norm(a, n):
    out = subprocess.run(['python3', ROOT + '/tools/disasm.py', a, str(n)], capture_output=True, text=True).stdout
    base = int(a, 16); lines = []
    for l in out.split('\n'):
        p = l.split(None, 1)
        if len(p) < 2: continue
        ins = p[1]
        if ins.startswith('int3'): break
        ins = re.sub(r'\b(j\w+|call)\s+0x([0-9a-f]+)', lambda m: '%s %s' % (m.group(1), ('+%X' % (int(m.group(2), 16) - base)) if 0 <= int(m.group(2), 16) - base < 0x2000 else m.group(2)), ins)
        ins = re.sub(r'(qword|dword) ptr \[0x([0-9a-f]{6})\]', lambda m: '%s [%s%s]' % (m.group(1), m.group(2), val(int(m.group(2), 16), m.group(1) == 'qword')), ins)
        ins = re.sub(r'(push|mov\s+\w+,|mov\s+dword ptr \[[^\]]+\],)\s*0x([0-9a-f]{6,8})$', lambda m: '%s 0x%s%s' % (m.group(1), m.group(2), (' ' + val(int(m.group(2), 16), False)) if val(int(m.group(2), 16), False).startswith('"') else ('(%g)' % struct.unpack('<f', struct.pack('<I', int(m.group(2), 16)))[0] if len(m.group(2)) == 8 else '')), ins)
        lines.append(ins)
    return lines
a, b = sys.argv[1], sys.argv[2]; n = sys.argv[3] if len(sys.argv) > 3 else '400'
for l in difflib.unified_diff(norm(a, n), norm(b, n), a, b, n=1, lineterm=''): print(l)
