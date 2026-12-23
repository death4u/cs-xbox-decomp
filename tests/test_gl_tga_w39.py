"""agent w39: LoadTGA (type 2 / type 10 targa files over a fake file system)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w34util import FakeFS, Heap
OUT = SCRATCH + 0x60000; NAME = SCRATCH + 0x100; WH = SCRATCH + 0x180
def tga(r):
    w, h = r.choice([(1, 1), (2, 3), (8, 8), (5, 4), (16, 2)]); bpp = r.choice([24, 32])
    typ = r.choice([2, 10, 10]); idl = r.choice([0, 0, 3])
    if r.random() < 0.05: typ = 3
    if r.random() < 0.05 and typ == 2: bpp = 16
    hd = bytes([idl, 1 if r.random() < 0.03 else 0, typ]) + struct.pack('<HHB', 0, 0, 0) + struct.pack('<HHHH', 0, 0, w, h) + bytes([bpp, 8])
    px = bpp // 8; body = bytes(r.randrange(256) for _ in range(idl))
    if typ == 10:
        n = 0
        while n < w * h:
            k = r.randrange(1, 20)
            if r.random() < 0.5: body += bytes([0x80 | (k - 1)]) + bytes(r.randrange(256) for _ in range(px))
            else: body += bytes([k - 1]) + bytes(r.randrange(256) for _ in range(px * k))
            n += k
    else:
        body += bytes(r.randrange(256) for _ in range(w * h * px))
    return hd + body
def _tga(r, u):
    s = Stubs(u); files = {'gfx/env/desertup.tga': tga(r)}
    FakeFS(s, u, files); Heap(s, u); s.add(0x0AC090, ['s0$'])
    u.mem_write(OUT, b'\x11' * 0x500)
    u.mem_write(NAME, r.choice([b'gfx/env/desertup.tga\0', b'gfx/env/desertup.tga\0', b'missing.tga\0']))
    wr(u, WH, 'ii', 7, 7)
    return [NAME, OUT, r.choice([0x40000, 3, 4, 2]), r.choice([0, WH]), r.choice([0, WH + 4])]
CASES = [dict(orig=0x057810, new='LoadTGA', args=_tga, orig_regs={'ecx': 0}, ret='eax',
              out=[(OUT, 0x500, 'bytes'), (WH, 8, 'bytes'), (0x6CE1A0, 0x14, 'bytes'), logout(0x10)], n=1000)]
