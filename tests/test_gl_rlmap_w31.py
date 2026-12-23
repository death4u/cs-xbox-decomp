"""agent w31: lightmap page allocation and surface polygons at map load (gl_rsurf.c)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w22env import rf, vec
G_ALLOC = 0x6D5B80
def _alloc(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$'])
    mode = r.random()
    for t in range(128):
        if mode < 0.3: row = [r.randrange(0, 33) for _ in range(128)]
        elif mode < 0.6: row = [32] * 128 if t < r.randrange(128) else [r.choice([0, 4, 8]) for _ in range(128)]
        else: row = [0] * 128 if t > 3 else [r.randrange(0, 33) for _ in range(128)]
        wr(u, G_ALLOC + 512 * t, '128i', *row)
    if r.random() < 0.05: wr(u, G_ALLOC, '16384i', *([32] * 16384))
    wr(u, SCRATCH, 'ii', 0x1111, 0x2222)
    return [r.choice([0, 1, 4, 7, 16, 33, 64, 120, 128, 200]), r.choice([0, 1, 4, 7, 16, 64, 120, 128, 200]), SCRATCH, SCRATCH + 4]
MODEL = SCRATCH + 0x100; SURF = SCRATCH + 0x300; TEXI = SCRATCH + 0x400; TEX = SCRATCH + 0x480
EDGES = SCRATCH + 0x500; SEDGES = SCRATCH + 0x700; VERTS = SCRATCH + 0x800; POOL = SCRATCH + 0x1000; CUR = SCRATCH + 0x80
def _bsdl(r, u):
    u.mem_write(MODEL, b'\0' * 0x188)
    nv = r.randrange(0, 20)
    for i in range(40):
        p = [rf(r, -2000, 2000) for _ in range(3)]
        if r.random() < 0.3: p = [round(x) for x in p]
        vec(u, VERTS + 12 * i, *p)
    if r.random() < 0.5:   # colinear runs along a line
        base = [rf(r, -500, 500) for _ in range(3)]; d = [r.choice([0, 1, -1, 0.5]) * 16 for _ in range(3)]
        for i in range(40):
            if r.random() < 0.6: vec(u, VERTS + 12 * i, *[base[k] + d[k] * r.randrange(-8, 8) for k in range(3)])
    for i in range(64): wr(u, EDGES + 8 * i, 'HHI', r.randrange(40), r.randrange(40), 0)
    fe = r.randrange(0, 10)
    for i in range(fe + nv): wr(u, SEDGES + 4 * i, 'i', r.choice([1, -1]) * r.randrange(1, 64))
    wr(u, MODEL + 0x98, 'iI', 64, EDGES); wr(u, MODEL + 0xB8, 'iI', 40, SEDGES)
    wr(u, 0x6E77E0, 'I', MODEL); wr(u, 0x6D5940, 'I', VERTS)
    u.mem_write(SURF, b'\0' * 0x5C)
    wr(u, SURF + 8, 'iii', r.choice([0, 0x80, 0x10, 0x20]), fe, nv)
    wr(u, SURF + 0x14, 'hhhh', r.randrange(-100, 100) * 16, r.randrange(-100, 100) * 16, 0, 0)
    wr(u, SURF + 0x1C, 'ii', r.randrange(128), r.randrange(128)); wr(u, SURF + 0x24, 'I', 0x7777); wr(u, SURF + 0x2C, 'I', TEXI)
    v = [r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(8)]
    wr(u, TEXI, '8ffI', *v, 0.0, TEX); wr(u, TEX + 0x10, 'II', r.choice([16, 64, 256, 0x80000010]), r.choice([16, 128]))
    wr(u, 0x37749C + 0xC, 'f', r.choice([0.0, 0.0, 1.0])); wr(u, 0x6D5B60, 'i', 5)
    u.mem_write(POOL, b'\0' * 0x400); wr(u, CUR, 'I', POOL)
    return [SURF, CUR]
CASES = [
    dict(orig=0x0524A0, new='AllocBlock', args=_alloc, orig_regs={'ecx': 0}, ret='eax', out=[(SCRATCH, 8, 'bytes'), (G_ALLOC, 0x10000, 'bytes'), logout(2)], n=2000),
    dict(orig=0x0525B0, new='BuildSurfaceDisplayList', args=_bsdl, orig_regs={'ecx': 0, 'eax': 1},
         out=[(CUR, 4, 'bytes'), (SURF, 0x5C, 'bytes'), (POOL, 0x400, 'bytes'), (0x6D5B60, 4, 'bytes')], n=5000),
]
