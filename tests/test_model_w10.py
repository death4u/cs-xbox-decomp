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
NODES, LEAFS, MARKS, VIS = AUX + 0x8000, AUX + 0xA000, AUX + 0xC000, AUX + 0xD000
def _leafs(r, u):
    _base(r, u); wr(u, MOD + 0xC8, 'iI', 10, MARKS); wr(u, MOD + 0x178, 'I', r.choice([0, VIS])); n = r.randrange(0, 20)
    d = b''.join(struct.pack('<ii6hHH4B', r.choice([-1, -2, -3]), r.choice([-1, r.randrange(0, 100)]), *[r.randrange(-4096, 4096) for _ in range(6)],
                             r.randrange(65536), r.randrange(65536), *[r.randrange(256) for _ in range(4)]) for _ in range(n))
    return [lump(r, u, d, 28)]
def _nodes(r, u):
    _base(r, u); wr(u, MOD + 0x80, 'iI', 10, PLANES); n = r.randrange(1, 20); nl = 10
    wr(u, MOD + 0x88, 'iI', nl, LEAFS)
    for i in range(nl): wr(u, LEAFS + 0x3C * i, 'i', -1 - (i % 3))
    d = b''
    for i in range(n):
        ch = [r.randrange(i + 1, n) if i + 1 < n and r.random() < 0.6 else -1 - r.randrange(nl) for _ in range(2)]
        d += struct.pack('<ihh6hHH', r.randrange(10), *ch, *[r.randrange(-4096, 4096) for _ in range(6)], r.randrange(65536), r.randrange(65536))
    return [lump(r, u, d, 24)]
def _clipnodes(r, u):
    _base(r, u); wr(u, MOD + 0x80, 'iI', 10, PLANES); n = r.randrange(0, 30)
    return [lump(r, u, b''.join(struct.pack('<ihh', r.randrange(10), r.randrange(-3, 30), r.randrange(-3, 30)) for _ in range(n)), 8)]
def _hull0(r, u):
    _base(r, u); n = r.randrange(0, 20); wr(u, MOD + 0x80, 'iI', 10, PLANES); wr(u, MOD + 0xA0, 'iI', n, NODES)
    for i in range(10): wr(u, LEAFS + 0x3C * i, 'i', -1 - (i % 3))
    for i in range(n):
        ch = [NODES + 0x34 * r.randrange(i + 1, n) if i + 1 < n and r.random() < 0.6 else LEAFS + 0x3C * r.randrange(10) for _ in range(2)]
        u.mem_write(NODES + 0x34 * i, struct.pack('<ii6fII2I', r.randrange(0, 5), 0, *[0.0] * 6, 0, PLANES + 0x14 * r.randrange(10), *ch))
    return []
def _marks(r, u):
    _base(r, u, 0); wr(u, MOD + 0xB0, 'iI', 30, AUX); n = r.randrange(0, 40)
    return [lump(r, u, struct.pack('<%dh' % n, *[r.randrange(-5, 31) if r.random() < 0.1 else r.randrange(30) for _ in range(n)]), 2)]
CASES += [
    dict(orig=0x04A490, new='Mod_LoadLeafs', args=_leafs, orig_regs={'eax': 0}, out=OUT(), n=200, run=run),
    dict(orig=0x04A2D0, new='Mod_LoadNodes', args=_nodes, orig_regs={'eax': 0}, out=OUT() + [(LEAFS, 0x3C * 10, 'bytes')], n=200, run=run),
    dict(orig=0x04A600, new='Mod_LoadClipnodes', args=_clipnodes, orig_regs={'eax': 0}, out=OUT(), n=100, run=run),
    dict(orig=0x04A7B0, new='Mod_MakeHull0', args=_hull0, out=OUT(), n=200, run=run),
    dict(orig=0x04A8E0, new='Mod_LoadMarksurfaces', args=_marks, orig_regs={'eax': 0}, out=OUT(), n=200, run=run),
]
from w3lib import ftramp, FT_O, OUTF
def _radius(r, u):
    ftramp(u, 0x04AB70, 'RadiusFromBounds'); a = AUX
    wr(u, a, '6f', *[r.choice([rf(r), 0.0, -0.0, 1e30]) for _ in range(6)]); return [a, a + 12]
def _setparent(r, u):
    _hull0(r, u); return [NODES, r.choice([0, AUX])]
CASES += [
    dict(orig=FT_O, new='w3_ftramp', args=_radius, orig_regs={'edx': 0, 'ecx': 1}, out=[(OUTF, 4, 'bytes')], n=200),
    dict(orig=0x04A2A0, new='Mod_SetParent', args=_setparent, out=[(NODES, 0x34 * 20, 'bytes'), (LEAFS, 0x3C * 10, 'bytes')], n=100, run=run),
]
ENTS = [b'{\n"wad" "\\\\half-life\\\\cstrike.wad"\n"classname" "worldspawn"\n}\n{\n"classname" "light"\n}\n',
        b'{\n"classname" "worldspawn"\n"skyname" "x"\n"wad" "a.wad;b.wad"\n}\n', b'{\n"classname" "worldspawn"\n}\n{"wad" "late.wad"}',
        b'{ "message" "hi" }', b'', b'{', b'{\n"wad"\n']
def _ents(r, u):
    s = _base(r, u); s.add(0x22C609, ['s0'])
    wr(u, 0x551980, 'I', r.choice([0, AUX])); e = r.choice(ENTS)
    l = lump(r, u, e + b'\0' if r.random() < 0.8 else e, 1)
    if not e and r.random() < 0.5: wr(u, LUMP + 4, 'i', 0)
    return [l]
def _pil(r, u):
    _hull0(r, u); wr(u, MOD + 0xA4, 'I', NODES)
    for i in range(10): wr(u, PLANES + 0x14 * i, '4f', *[r.uniform(-1, 1) for _ in range(3)], rf(r, -100, 100))
    wr(u, AUX + 0x7000, '3f', *[rf(r, -200, 200) for _ in range(3)])
    return [AUX + 0x7000, MOD]
def _clearall(r, u):
    n = r.randrange(0, 20); wr(u, G_MOD_NUMKNOWN, 'i', n)
    for i in range(n): wr(u, G_MOD_KNOWN + 0x188 * i + 0x40, 'ii', r.randrange(4), r.randrange(4))
    return []
NAMES = [b'models/player.mdl', b'maps/de_dust.bsp', b'*1', b'*12', b'sprites/x.spr', b'models/player.mdl2', b'm' * 70]
def _findname(r, u):
    _base(r, u, 0); n = r.choice([0, 3, 7, 611, 612]); wr(u, G_MOD_NUMKNOWN, 'i', n)
    for i in range(min(n, 7)): u.mem_write(G_MOD_KNOWN + 0x188 * i, NAMES[i][:63] + b'\0')
    nm = r.choice(NAMES + [b'new.mdl', b'']); u.mem_write(AUX, nm + b'\0')
    return [AUX, r.randrange(3)]
KN_OUT = [(G_MOD_KNOWN, 0x188 * 8, 'bytes'), (G_MOD_KNOWN + 0x188 * 611, 0x188, 'bytes'), (G_MOD_NUMKNOWN, 4, 'bytes'), (G_MOD_INFO, 12 * 8, 'bytes'), (G_MOD_INFO + 12 * 611, 12, 'bytes'), logout(4)]
CASES += [
    dict(orig=0x049900, new='Mod_LoadEntities', args=_ents, orig_regs={'esi': 0}, out=OUT() + [(0x551980, 4, 'bytes'), (0x747DC0, 64, 'bytes')], n=100, run=run),
    dict(orig=0x048DB0, new='Mod_PointInLeaf', args=_pil, orig_regs={'esi': 0, 'edi': 1}, ret='eax', out=[logout(2)], n=300, run=run),
    dict(orig=0x048E10, new='Mod_ClearAll', args=_clearall, out=[(G_MOD_KNOWN, 0x188 * 20, 'bytes')], n=50, run=run),
    dict(orig=0x048E40, new='Mod_FindName', args=_findname, orig_regs={'eax': 0}, ret='eax', out=KN_OUT, n=300, run=run),
]

import os
if os.environ.get('W10ONLY'): CASES = [c for c in CASES if c['new'] in os.environ['W10ONLY'].split(',')]
