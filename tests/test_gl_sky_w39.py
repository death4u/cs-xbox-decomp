"""agent w39: R_LoadSkys (the .xpr sky textures, else the TGA ones)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, cstr
from w22env import qgl
from w34util import Heap
QS = ['glDeleteTextures', 'glTexParameterf', 'glBindTexture', 'glTexImage2D', 'glColorTableEXT' if False else 'glTexParameterf']
def _sky(r, u):
    s = Stubs(u); Heap(s, u)
    qgl(s, u, ['glDeleteTextures', 'glTexParameterf', 'glBindTexture', 'glTexImage2D'], args={'glDeleteTextures': ['s0', 's1*4'], 'glTexImage2D': ['s%d' % i for i in range(8)] + ['s8*8']})
    xpr = r.choice([-1, -1, 7]); nfail = r.choice([0, 0, 1, 6])
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], eax=xpr)
    s.add(0x0C2FE0, ['s0$', 's1', 's2'])
    s.add(0x040790, ['s0$', 's1$']); s.add(0x0487E0, [])
    bad = set(r.sample(range(6), nfail)); sides = ['rt', 'bk', 'lf', 'ft', 'up', 'dn']
    def tga(uc, regs, esp):
        n = cstr(uc, regs['ecx']).decode(); b = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        k = sides.index(n[-6:-4]) if n[-6:-4] in sides else 0
        if k in bad and 'desert' not in n: return 0
        uc.mem_write(b, bytes([k * 10 + 1] * 8)); return 1
    s.add(0x057810, ['ecx$', 's1', 's2', 's3'], fn=tga)
    wr(u, 0x551D6C, 'i', r.choice([0, 1, 1, 1])); u.mem_write(0x6A9544, r.choice([b'desert\0', b'office\0', b'des\0']))
    wr(u, 0x723268, 'i', r.choice([10, 1499, 1498])); wr(u, 0x377788, 'i', 20)
    wr(u, 0x5520B4, 'i', r.choice([0, 1])); wr(u, 0x37A5B8, 'i', r.choice([-3, 4])); wr(u, 0x5520A8, 'i', r.choice([0, 6]))
    wr(u, 0x6A88D8, 'I', r.choice([0, 0x1234])); wr(u, 0x3729A4, 'f', r.choice([0.0, 1.0])); wr(u, 0x372954, 'f', 0.0)
    wr(u, 0x6CE1E0, '6i', *([5] * 6))
    return []
CASES = [dict(orig=0x057E50, new='R_LoadSkys', args=_sky, out=[(0x6CE1E0, 24, 'bytes'), (0x6A9544, 16, 'bytes'), (0x723268, 4, 'bytes'),
              (0x377788, 4, 'bytes'), (0x37A5B8, 4, 'bytes'), (0x5520A8, 4, 'bytes'), (0x551D6C, 4, 'bytes'), (0x526BE8, 0x40, 'bytes'), logout(0x60)], n=600)]
