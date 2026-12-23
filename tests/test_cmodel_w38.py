"""w38: cmodel.c CM_CalcPAS"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs
from w34util import HEAP_OUT, zero
from w38util import Heap38
CASES = []
M = SCRATCH + 0x20000; L = SCRATCH + 0x21000; V = SCRATCH + 0x28000; W = SCRATCH + 0x30000
def rle(r, nbytes):
    o = b''; n = 0
    while n < nbytes:
        if r.random() < 0.3: c = r.randrange(1, 9); o += bytes([0, c]); n += c
        else: o += bytes([r.choice([1, 2, 0x80, 0xFF, r.randrange(1, 256)])]); n += 1
    return o
def _calcpas(r, u):
    st = W8Stubs(u); Heap38(st, u)
    num = r.choice([0, 1, 5, 8, 9, 31, 40])
    u.mem_write(M, b'maps/de_dust.bsp'.ljust(64, b'\0') if r.random() < 0.5 else b'maps\\cs_x.bsp'.ljust(64, b'\0'))
    wr(u, M + 0x88, 'iI', num, L)
    zero(u, L, 0x3C * (num + 1)); p = V
    for i in range(num + 1):
        if r.random() < 0.85:
            d = rle(r, (num + 7) >> 3); u.mem_write(p, d); wr(u, L + 0x3C * i + 0x24, 'I', p); p += len(d) + 4
    lang = r.random() < 0.3
    wr(u, 0x552744, 'I', SCRATCH + 0x2FFF0 if lang else 0); wr(u, SCRATCH + 0x2FFF0, 'I', W)
    zero(u, W, 0x300); wr(u, W + 0x244, 'B', r.choice([0, 1]))
    data = [struct.pack('<i', r.choice([0, 4, 12])), struct.pack('<i', 4)]
    st.add(0x1FC5D0, ['edi', 's0$'], retn=4, eax=r.choice([0xFFFFFFFF, 5]))
    st.add(0x1FC6B0, ['edi', 's0$'], retn=4, eax=r.choice([0, 1]))
    def rd(uc, rg, esp):
        buf, n = struct.unpack('<II', uc.mem_read(esp + 4, 8))
        d = data.pop(0) if data else bytes(r.randrange(256) for _ in range(min(n, 64)))
        uc.mem_write(buf, d[:n]); return n
    st.add(0x1FC970, ['esi', 's1'], retn=8, fn=rd); st.add(0x240860, ['s0'])
    wr(u, 0x5518E8, 'II', r.choice([0, 0x1111]), r.choice([0, 0x2222]))
    return [M]
CASES.append(dict(orig=0x03D040, new='CM_CalcPAS', args=_calcpas, out=[(0x5518E8, 8, 'bytes'), (0x4257F0, 4, 'bytes'), (W + 0x230, 0x18, 'bytes'), HEAP_OUT(0x2000), logout(0x20)], n=300))
