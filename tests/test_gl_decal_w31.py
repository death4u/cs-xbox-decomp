"""agent w31: decals (r_decal.c): pool, unlink, alloc, remove, R_DecalNode"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import rf, vec, world, NODES, LEAFS, SURFS, TEXI, PLANES, WORLD
POOL, CACHE, COUNT = 0x43AC90, 0x6CE540, 0x43CD78
SURF = SCRATCH + 0x100   # msurface_t x 8
def pool(r, u):
    for i in range(300):
        a = POOL + 0x1C * i
        wr(u, a, 'II4fhhh', 0, r.choice([0, 0, SURF + 0x5C * r.randrange(8)]), 0.0, 0.0, 0.0, 0.0, r.randrange(4), r.choice([0, 0, 1, 4, 5]), 0)
    for k in range(8):
        a = SURF + 0x5C * k; u.mem_write(a, b'\0' * 0x5C)
    # chain the decals that point at a surface onto it (sometimes leave one off the list)
    heads = {}
    for i in range(300):
        a = POOL + 0x1C * i; s = struct.unpack('<I', u.mem_read(a + 4, 4))[0]
        if s and r.random() < 0.95:
            wr(u, a, 'I', heads.get(s, 0)); heads[s] = a
    for s, h in heads.items(): wr(u, s + 0x58, 'I', h)
    for i in range(256): wr(u, CACHE + 0x74 * i, 'i', r.choice([-1, i, i + 256, 7]))
    wr(u, COUNT, 'i', r.randrange(300))
POUT = [(POOL, 0x1C * 300, 'bytes'), (SURF, 0x5C * 8, 'bytes'), (COUNT, 4, 'bytes'), logout(4)]
def cacheout(): return [(CACHE + 0x74 * i, 4, 'bytes') for i in range(0, 256, 1)][:1] + [(CACHE, 0x74 * 256, 'bytes')]
def _init(r, u):
    pool(r, u); return []
def _unlink(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$']); pool(r, u)
    i = r.randrange(300)
    if r.random() < 0.1:   # a surface whose list is empty
        a = POOL + 0x1C * i; wr(u, a + 4, 'I', SURF + 0x5C * 7); wr(u, SURF + 0x5C * 7 + 0x58, 'I', 0)
    return [POOL + 0x1C * i]
def _alloc(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$']); pool(r, u)
    wr(u, 0x3772F8 + 0xC, 'f', r.choice([4096.0, 300.0, 299.0, 50.0, 0.0, 0.5, 1.0, 3.7]))
    if r.random() < 0.1:
        for i in range(300): wr(u, POOL + 0x1C * i + 0x16, 'h', 1)
    return [r.choice([0, 0, 0, POOL + 0x1C * r.randrange(300)])]
def _remove(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$']); pool(r, u)
    return [r.randrange(5)]
CASES = [
    dict(orig=0x053020, new='R_DecalInit', args=_init, out=[(POOL, 0x1C * 300, 'bytes'), (COUNT, 4, 'bytes'), (CACHE, 0x74 * 256, 'bytes')], n=20),
    dict(orig=0x053060, new='R_DecalUnlink', args=_unlink, orig_regs={'edi': 0}, out=POUT + [(CACHE, 0x74 * 256, 'bytes')], n=2000),
    dict(orig=0x0530F0, new='R_DecalAlloc', args=_alloc, orig_regs={'eax': 0}, ret='eax', out=POUT + [(CACHE, 0x74 * 256, 'bytes')], n=2000),
    dict(orig=0x053160, new='R_DecalRemoveAll', args=_remove, orig_regs={'esi': 0}, out=POUT + [(CACHE, 0x74 * 256, 'bytes')], n=500),
    dict(orig=0x0531C0, new='R_DecalRemoveNonPermanent', args=_remove, out=POUT + [(CACHE, 0x74 * 256, 'bytes')], n=500),
]
DTEX = SCRATCH + 0x1000; TTEX = SCRATCH + 0x1100
def _node(r, u):
    s = Stubs(u); s.add(0x0541E0, ['esi', 's0', 's1', 's2', 's3'])
    world(r, u, depth=r.choice([1, 2, 3, 4]), nsurf=40)
    for i in range(40):
        a = SURFS + 0x5C * i
        wr(u, a + 4, 'I', PLANES + 0x14 * r.randrange(15)); wr(u, a + 8, 'i', r.choice([0, 0, 2, 0x10, 0x20, 2]))
        wr(u, a + 0x14, 'hhhh', r.randrange(-64, 64) * 16, r.randrange(-64, 64) * 16, r.randrange(0, 32) * 16, r.randrange(0, 32) * 16)
    for i in range(16):
        ti = TEXI + 0x2C * i; wr(u, ti + 0x24, 'I', TTEX)
        if r.random() < 0.5:   # texture axes in the plane, small offsets: decals that fit
            wr(u, ti, '8f', *[r.choice([0.0, 1.0, -1.0, 0.5]) for _ in range(3)], rf(r, -50, 50), *[r.choice([0.0, 1.0, -1.0, 0.5]) for _ in range(3)], rf(r, -50, 50))
    wr(u, TTEX + 0x10, 'II', r.choice([16, 64, 128]), r.choice([16, 64, 128]))
    wr(u, DTEX + 0x10, 'II', r.choice([8, 16, 32, 0x80000010]), r.choice([8, 16, 32]))
    for i in range(15):   # planes near the decal position
        p = PLANES + 0x14 * i; d = rf(r, -10, 10) if r.random() < 0.6 else rf(r, -300, 300)
        wr(u, p + 12, 'f', d)
    vec(u, 0x43CD68, *[r.choice([0.0, rf(r, -20, 20), rf(r, -300, 300)]) for _ in range(3)])
    wr(u, 0x43A904, 'i', r.choice([0, 8, 16, 64])); wr(u, 0x43CD64, 'I', WORLD); wr(u, 0x43CD74, 'I', DTEX)
    wr(u, 0x43DF10, 'i', r.choice([0, 4, 0x1C, 0x14, 1])); wr(u, 0x43A908, 'i', r.randrange(100))
    return [NODES, f2i(r.choice([-1.0, -1.0, 1.0, 0.5, 0.0, 2.0]))]
CASES += [dict(orig=0x053230, new='R_DecalNode', args=_node, out=[(0x43DF10, 4, 'bytes'), logout(0x60)], n=3000)]
LIST = SCRATCH + 0x2000
def posfn(r):
    tab = [(r.choice([0.0, 1.0, 50.0]), r.choice([0.0, 0.5]), r.choice([0.0, 3.0]), r.choice([0, 0, 1, 2])) for _ in range(300)]
    def f(uc, regs, esp):
        i = (regs['eax'] - POOL) // 0x1C; x, y, z, e = tab[i]
        uc.mem_write(regs['edi'], struct.pack('<3f', x, y, z)); return e
    return f
def texfn(uc, regs, esp): return 0x5000 + (regs['ecx'] & 0xFFFF) % 3
def _listadd(r, u):
    n = r.randrange(0, 12)
    for i in range(n + 1):
        wr(u, LIST + 0x14 * i, 'IhBB3f', r.choice([1, 2, 3]), r.choice([0, 1]), 0, 0, *[r.choice([0.0, 1.0, 1.5, 3.0]) for _ in range(3)])
    return [LIST, n]
def _create(r, u):
    s = Stubs(u); pool(r, u); s.add(0x053770, ['eax', 'edi'], fn=posfn(r)); s.add(0x0431C0, ['ecx'], fn=texfn)
    for i in range(300): wr(u, POOL + 0x1C * i + 0x16, 'h', r.choice([0, 0, 1, 4, 5, 2]))
    wr(u, 0x778A68, 'I', r.choice([WORLD, WORLD, WORLD, 0]))
    u.mem_write(LIST, b'\xCC' * 0x14 * 300)
    return [LIST]
CASES += [
    dict(orig=0x053640, new='DecalListAdd', args=_listadd, orig_regs={'eax': 0, 'esi': 1}, ret='eax', n=2000),
    dict(orig=0x0536D0, new='DecalListCreate', args=_create, ret='eax', out=[(LIST, 0x14 * 300, 'bytes'), logout(0x10)], n=300),
]
def _cmp(r, u):
    wr(u, LIST + 6, 'B', r.randrange(4)); wr(u, LIST + 0x20, 'B', r.randrange(4)); return [LIST, LIST + 0x1A]
CASES += [dict(orig=0x0536B0, new='DecalDepthCompare', args=_cmp, ret='eax', n=200)]
EDICTS = SCRATCH + 0x4000; DMODEL = SCRATCH + 0x3000; DPLANE = SCRATCH + 0x3200; PTEX = SCRATCH + 0x3300
def _getpos(r, u):
    s = Stubs(u); s.add(0x0431C0, ['ecx'], eax=PTEX)
    world(r, u, depth=2, nsurf=8)
    d = POOL + 0x1C * r.randrange(300); sf = SURFS + 0x5C * r.randrange(8)
    wr(u, d, 'II2ffhhh', 0, r.choice([sf, sf, sf, 0]), r.random(), r.random(), 1.0, r.randrange(5), 0, r.choice([0, 0, 1, 2, 3]))
    wr(u, sf + 4, 'I', DPLANE); vec(u, DPLANE, *[r.uniform(-1, 1) for _ in range(3)], rf(r, -500, 500))
    ti = struct.unpack('<I', u.mem_read(sf + 0x2C, 4))[0]; wr(u, ti + 0x24, 'I', TTEX)
    if r.random() < 0.1: wr(u, ti, '3f', 0.0, 0.0, 0.0)
    wr(u, TTEX + 0x10, 'II', r.choice([16, 64, 0x80000010]), r.choice([16, 64])); wr(u, PTEX + 0x10, 'II', r.choice([8, 32]), r.choice([8, 32]))
    u.mem_write(EDICTS, b'\0' * 0x318 * 4)
    for e in range(4):
        a = EDICTS + 0x318 * e
        vec(u, a + 0x88, *[rf(r, -100, 100) for _ in range(3)]); vec(u, a + 0xD0, *[r.choice([0.0, 0.0, rf(r, -180, 180)]) for _ in range(3)])
        wr(u, a + 0x134, 'i', r.choice([0, 1, 2, 3]))
    wr(u, 0x62B420, 'I', EDICTS)
    for k in range(4):
        m = DMODEL + 0x188 * (k % 1); 
    u.mem_write(DMODEL, b'\0' * 0x188); wr(u, DMODEL + 0x44, 'i', r.choice([0, 0, 3])); wr(u, DMODEL + 0x70, 'i', r.choice([0, 5]))
    vec(u, DMODEL + 0xE0, *[rf(r, -16, 16) for _ in range(3)])
    wr(u, 0x620110, '4I', 0, DMODEL, 0, DMODEL)
    return [d, SCRATCH]
CASES += [dict(orig=0x053770, new='R_DecalGetPosition', args=_getpos, orig_regs={'eax': 0, 'edi': 1}, ret='eax', out=[(SCRATCH, 12, 'bytes')], n=3000)]
ENTS = SCRATCH + 0x8000; SMODEL = SCRATCH + 0x3000; STEX = SCRATCH + 0x3400; SPOS = SCRATCH + 0x3500
def _shoot(r, u, s=None):
    s = s or Stubs(u); s.add(0x02C200, ['edi'], eax=r.choice([0, SMODEL])); s.add(0x053230, ['s0', 's1']); s.add(0x07AAF0, ['s0', 's1'], st0=0.125)
    ent = r.randrange(3)
    u.mem_write(ENTS, b'\0' * 0x74C * 3)
    for e in range(3):
        a = ENTS + 0x74C * e
        vec(u, a + 0x6C0, *[rf(r, -300, 300) for _ in range(3)]); vec(u, a + 0x6CC, *[r.choice([0.0, 0.0, rf(r, -180, 180)]) for _ in range(3)])
        wr(u, a + 0x70C, 'I', r.choice([0, SMODEL, SMODEL]))
    wr(u, 0x551890, 'I', ENTS)
    u.mem_write(SMODEL, b'\0' * 0x188); wr(u, SMODEL + 0x44, 'i', r.choice([0, 0, 0, 3])); wr(u, SMODEL + 0x70, 'i', r.choice([0, 4]))
    wr(u, SMODEL + 0xA4, 'I', 0x200000); wr(u, SMODEL + 0xD8, 'i', r.randrange(5)); vec(u, SMODEL + 0xE0, *[rf(r, -16, 16) for _ in range(3)])
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); u.mem_write(EDICTS, b'\0' * 0x318 * 3); wr(u, 0x62B420, 'I', EDICTS)
    for e in range(3): wr(u, EDICTS + 0x318 * e + 0x134, 'i', r.choice([0, 1]))
    wr(u, 0x620110, '2I', 0, r.choice([0, SMODEL]))
    u.mem_write(STEX, b'\0' * 0x48); u.mem_write(STEX, r.choice([b'{bigshot', b'}z_blood1', b'{scorch']))
    wr(u, STEX + 0x10, 'II', r.choice([8, 32, 64, 0x80000010]), r.choice([8, 32, 64, 0x80000020]))
    vec(u, SPOS, *[rf(r, -500, 500) for _ in range(3)])
    return [r.choice([STEX, STEX, 0]), r.randrange(50), ent, r.choice([0, 0, 7]), SPOS, r.choice([0, 1, 4, 5, 0x24])]
CASES += [dict(orig=0x053A70, new='R_DecalShoot_', args=_shoot, orig_regs={'ebx': 2, 'eax': 3},
               out=[(0x43CD64, 0x14, 'bytes'), (0x43A904, 8, 'bytes'), (0x43DF10, 8, 'bytes'), logout(4)], n=3000)]
def _shootidx(r, u):
    s = Stubs(u); s.add(0x0431C0, ['ecx'], eax=STEX); s.add(0x053A70, ['s0', 's1', 'ebx', 'eax', 's2', 's3'])
    return [r.randrange(100), r.randrange(5), r.randrange(5), SPOS, r.randrange(8)]
def _scaled(r, u):
    s = Stubs(u); s.add(0x0431C0, ['ecx'], eax=r.choice([STEX, STEX, 0])); a = _shoot(r, u, s)
    return [a[1], a[2], a[3], a[4], a[5], f2i(r.choice([-1.0, 0.5, 2.0]))]
CASES += [dict(orig=0x053D30, new='R_DecalShoot', args=_shootidx, out=[logout(4)], n=100),
          dict(orig=0x053D60, new='R_DecalShootScaled', args=_scaled,
               out=[(0x43CD64, 0x14, 'bytes'), (0x43A904, 8, 'bytes'), (0x43DF10, 8, 'bytes'), logout(4)], n=3000)]
DTEXS = SCRATCH + 0x6000; CSURF = SCRATCH + 0x6400; CTI = SCRATCH + 0x6480; CTEX = SCRATCH + 0x6500
def dtexfn(uc, regs, esp): return DTEXS + 0x50 * ((regs['ecx'] & 0xFFFF) % 4)
def isurf(r, u):
    s = Stubs(u); s.add(0x0431C0, ['ecx'], fn=dtexfn); s.add(0x0AC090, ['s0$'])
    for k in range(4): wr(u, DTEXS + 0x50 * k + 0x10, 'II', r.choice([8, 16, 32, 64, 128]), r.choice([8, 16, 32, 64]))
    u.mem_write(CSURF, b'\0' * 0x5C); wr(u, CSURF + 0x2C, 'I', CTI); wr(u, CTI + 0x24, 'I', CTEX)
    wr(u, CTEX + 0x10, 'II', r.choice([64, 128, 256]), r.choice([64, 128, 256]))
    wr(u, 0x43CD74, 'I', DTEXS + 0x50 * r.randrange(4))
    prev = 0
    for i in reversed(r.sample(range(300), r.randrange(0, 12))):
        a = POOL + 0x1C * i
        wr(u, a, 'II3fhhh', prev, CSURF, r.random(), r.random(), r.choice([1.0, 0.5, 0.1, 0.05]), r.randrange(8), r.choice([0, 0, 0, 1]), 0)
        prev = a
    wr(u, CSURF + 0x58, 'I', prev)
    return s
def _intersect(r, u):
    pool(r, u); isurf(r, u); wr(u, SCRATCH, 'i', 77)
    return [CSURF, SCRATCH, f2i(r.random()), f2i(r.random())]
def _create(r, u):
    pool(r, u); isurf(r, u); wr(u, 0x3772F8 + 0xC, 'f', r.choice([4096.0, 20.0]))
    wr(u, 0x43DF10, 'i', r.randrange(0x40)); wr(u, 0x43DF14, 'i', r.randrange(100))
    return [CSURF, r.randrange(50), f2i(r.choice([1.0, 0.5])), f2i(r.random()), f2i(r.random())]
CASES += [dict(orig=0x054000, new='R_DecalIntersect', args=_intersect, orig_regs={'ecx': 0}, ret='eax', out=[(SCRATCH, 4, 'bytes')], n=3000),
          dict(orig=0x0541E0, new='R_DecalCreate', args=_create, orig_regs={'esi': 0}, out=POUT + [(CSURF, 0x5C, 'bytes')], n=2000)]
