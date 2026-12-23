from w10env import *
import struct
def _base(r, u, n=1):
    heap(u); model(u); s = Stubs(u); syserr(s, n); return s
def _verts(r, u):
    _base(r, u); n = r.randrange(0, 40)
    return [lump(r, u, struct.pack('<%df' % (3 * n), *[rf(r) for _ in range(3 * n)]), 12)]
def _submodels(r, u):
    _base(r, u); n = r.randrange(0, 10)
    d = b''.join(struct.pack('<9f7i', *[rf(r) for _ in range(9)], *[r.randrange(-5, 500) for _ in range(7)]) for _ in range(n))
    return [lump(r, u, d, 64)]
def _edges(r, u):
    _base(r, u); n = r.randrange(0, 40)
    return [lump(r, u, bytes(r.randrange(256) for _ in range(4 * n)), 4)]
def _surfedges(r, u):
    _base(r, u); n = r.randrange(0, 40)
    return [lump(r, u, bytes(r.randrange(256) for _ in range(4 * n)), 4)]
def _planes(r, u):
    _base(r, u); n = r.randrange(0, 30)
    d = b''.join(struct.pack('<4fi', *[r.choice([0.0, -0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r), r.randrange(0, 6)) for _ in range(n))
    return [lump(r, u, d, 20)]
CASES = [
    dict(orig=0x0499B0, new='Mod_LoadVertexes', args=_verts, orig_regs={'eax': 0}, out=OUT(), n=100, run=run),
    dict(orig=0x049AF0, new='Mod_LoadSubmodels', args=_submodels, orig_regs={'eax': 0}, out=OUT(), n=100, run=run),
    dict(orig=0x049C20, new='Mod_LoadEdges', args=_edges, orig_regs={'eax': 0}, out=OUT(), n=100, run=run),
    dict(orig=0x04A9B0, new='Mod_LoadSurfedges', args=_surfedges, orig_regs={'eax': 0}, out=OUT(), n=100, run=run),
    dict(orig=0x04AA60, new='Mod_LoadPlanes', args=_planes, orig_regs={'eax': 0}, out=OUT(), n=100, run=run),
]
TEX = AUX + 0x8000                  # texture_t's (0x48 apart) and the textures[] array
TEXNAMES = [b'sky', b'skyb', b'scroll', b'scrollx', b'!water', b'LASER1', b'water2', b'Water', b'wall', b'+0btn', b'sk', b'']
def textures(r, u, n=12):
    for i in range(n):
        u.mem_write(TEX + 0x48 * i, (TEXNAMES[i % len(TEXNAMES)] + b'\0').ljust(16, b'\0'))
    arr = TEX + 0x1000
    for i in range(n): wr(u, arr + 4 * i, 'I', 0 if r.random() < 0.15 else TEX + 0x48 * i)
    return arr
def _texinfo(r, u):
    _base(r, u, 0); n = r.randrange(0, 20); nt = 12
    if r.random() < 0.8: wr(u, MOD + 0x170, 'iI', nt, textures(r, u, nt))
    d = b''
    for _ in range(n):
        s = r.choice([0.1, 0.25, 0.4, 0.5, 1.0, 2.0, r.uniform(0.05, 2)])
        v = [r.uniform(-1, 1) * s for _ in range(3)] + [rf(r)] + [r.uniform(-1, 1) * s for _ in range(3)] + [rf(r)]
        d += struct.pack('<8fii', *v, r.randrange(0, nt + (1 if r.random() < 0.05 else 0)), r.randrange(0, 4))
    return [lump(r, u, d, 40)]
CASES += [
    dict(orig=0x049CE0, new='Mod_LoadTexinfo', args=_texinfo, orig_regs={'eax': 0}, out=OUT(), n=300, run=run),
]
# a face set: vertexes, edges, surfedges, texinfo with textures, planes, lightdata on the model
VERTS, EDGES, SEDGES, TINFO, PLANES, LIGHT = AUX, AUX + 0x1000, AUX + 0x2000, AUX + 0x3000, AUX + 0x5000, AUX + 0x6000
def faceworld(r, u, nv=30, ne=40, nse=80, nti=12):
    for i in range(nv): wr(u, VERTS + 12 * i, '3f', *[rf(r, -2000, 2000) for _ in range(3)])
    for i in range(ne): wr(u, EDGES + 8 * i, 'HHI', r.randrange(nv), r.randrange(nv), 0)
    for i in range(nse): wr(u, SEDGES + 4 * i, 'i', r.choice([1, -1]) * r.randrange(1, ne))
    textures(r, u)
    for i in range(nti):
        s = r.choice([1.0, 0.5, 0.25, 2.0, 0.1])
        v = [r.uniform(-1, 1) * s for _ in range(3)] + [rf(r, -100, 100)] + [r.uniform(-1, 1) * s for _ in range(3)] + [rf(r, -100, 100)]
        wr(u, TINFO + 0x2C * i, '9fIi', *v, 1.0, TEX + 0x48 * r.randrange(12), r.choice([0, 0, 1, 2]))
    wr(u, MOD + 0x90, 'iI', nv, VERTS); wr(u, MOD + 0x98, 'iI', ne, EDGES); wr(u, MOD + 0xB8, 'iI', nse, SEDGES)
    wr(u, MOD + 0xA8, 'iI', nti, TINFO); wr(u, MOD + 0x80, 'iI', 10, PLANES); wr(u, MOD + 0x17C, 'I', LIGHT)
def _extents(r, u):
    _base(r, u, 7); faceworld(r, u)
    s = AUX + 0x7000; u.mem_write(s, b'\0' * 0x5C)
    wr(u, s + 0xC, 'ii', r.randrange(0, 70), r.randrange(0, 10)); wr(u, s + 0x2C, 'I', TINFO + 0x2C * r.randrange(12))
    return [s]
def _faces(r, u):
    s = _base(r, u); s.add(0x057480, ['s0']); faceworld(r, u); n = r.randrange(0, 20)
    d = b''.join(struct.pack('<hhihhBBBBi', r.randrange(10), r.choice([0, 0, 1, 2]), r.randrange(0, 70), r.randrange(0, 10), r.randrange(12),
                             *[r.randrange(256) for _ in range(4)], r.choice([-1, r.randrange(0, 5000)])) for _ in range(n))
    return [lump(r, u, d, 20)]
CASES += [
    dict(orig=0x049EC0, new='CalcSurfaceExtents', args=_extents, out=[(AUX + 0x7000, 0x5C, 'bytes'), logout(4)], n=500, run=run),
    dict(orig=0x04A0A0, new='Mod_LoadFaces', args=_faces, orig_regs={'eax': 0}, out=OUT(), n=300, run=run),
]
