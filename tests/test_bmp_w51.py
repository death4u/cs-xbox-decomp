"""w51: LoadBMP8"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs
OUT = SCRATCH + 0x20000
HEAP = SCRATCH + 0x40000
FN = lambda k: fake(40 + k)
def heap(st, u):
    wr(u, HEAP, 'I', HEAP + 0x10)
    def m(uc, regs, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        p = struct.unpack('<I', uc.mem_read(HEAP, 4))[0]
        uc.mem_write(HEAP, struct.pack('<I', p + ((n + 15) & ~15))); return p
    st.add(0x22D86A, ['s0'], fn=m).add(0x22C609, ['s0'])
def bmp(r):
    w, h = r.randrange(0, 13), r.randrange(0, 9)
    tw = (w + 3) & ~3
    ncol = r.choice([0, 0, 4, 16])
    pal = bytes(r.randrange(256) for _ in range((ncol or 256) * 4))
    bits = bytes(r.randrange(256) for _ in range(tw * h))
    off = 14 + 40 + len(pal)
    bfh = struct.pack('<HIHHI', 0x4D42, off + len(bits), r.choice([0] * 9 + [1]), 0, off)
    bih = struct.pack('<IiiHHIIiiII', r.choice([40] * 9 + [12]), w, h, r.choice([1] * 9 + [2]), r.choice([8] * 9 + [24]),
                      r.choice([0] * 9 + [1]), len(bits), 0, 0, ncol, 0)
    data = bfh + bih + pal + bits
    return data[:r.choice([len(data)] * 8 + [10, 30, 100, len(data) - 1])]
def _load(r, u):
    st = W8Stubs(u); heap(st, u)
    data = bmp(r); pos = [0]
    FS, VT = OUT + 0x100, OUT + 0x200
    wr(u, 0x438C28, 'I', FS); wr(u, FS, 'I', VT)
    for off, k in ((0x54, 12), (0x30, 13), (0x38, 14)): wr(u, VT + off, 'I', FN(k))
    def rd(uc, rg, esp):
        p, n = struct.unpack('<II', uc.mem_read(esp + 4, 8)); d = data[pos[0]:pos[0] + n]; pos[0] += len(d)
        uc.mem_write(p, d); return len(d)
    st.add(FN(12), ['s1', 's2'], retn=12, fn=rd)
    st.add(FN(13), ['s0'], retn=4)
    st.add(FN(14), ['s0'], retn=4, fn=lambda uc, rg, esp: pos[0])
    u.mem_write(OUT, b'\xEE' * 16)
    return [OUT, r.choice([fake(3), 0]), OUT + 4, r.choice([OUT + 8, 0]), r.choice([OUT + 12, 0])]
CASES = [dict(orig=0x01BBC0, new='LoadBMP8', args=lambda r, u: (lambda a: [a[1], a[0]] + a[2:])(_load(r, u)), orig_regs={'eax': 1},
              out=[(OUT, 16, 'bytes'), (HEAP, 0x800, 'bytes'), logout(12)], n=300)]
