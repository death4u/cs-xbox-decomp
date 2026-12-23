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

def bsp(r, u, base=BUF, version=30, nsub=None):
    """a small consistent BSP v30 file at base (no textures: the textures lump is empty)"""
    L = {}
    np_, nv, ne, nse, nti, nf, nl, nn = 8, 20, 30, 60, 6, 10, 8, 7
    L[1] = b''.join(struct.pack('<4fi', *[r.uniform(-1, 1) for _ in range(3)], rf(r, -500, 500), r.randrange(6)) for _ in range(np_))
    L[3] = struct.pack('<%df' % (3 * nv), *[rf(r, -1000, 1000) for _ in range(3 * nv)])
    L[12] = b''.join(struct.pack('<HH', r.randrange(nv), r.randrange(nv)) for _ in range(ne))
    L[13] = b''.join(struct.pack('<i', r.choice([1, -1]) * r.randrange(1, ne)) for _ in range(nse))
    L[6] = b''.join(struct.pack('<8fii', *[r.uniform(-1, 1) for _ in range(3)], rf(r, -50, 50), *[r.uniform(-1, 1) for _ in range(3)], rf(r, -50, 50), r.randrange(4), r.choice([0, 1])) for _ in range(nti))
    L[7] = b''.join(struct.pack('<hhihhBBBBi', r.randrange(np_), r.randrange(2), r.randrange(0, 50), r.randrange(0, 10), r.randrange(nti), 0, 255, 255, 255, r.choice([-1, r.randrange(0, 290)])) for _ in range(nf))
    L[8] = bytes(r.randrange(256) for _ in range(r.choice([0, 300])))
    L[11] = struct.pack('<15h', *[r.randrange(nf) for _ in range(15)])
    L[4] = bytes(r.randrange(256) for _ in range(r.choice([0, 50, 51])))
    L[10] = b''.join(struct.pack('<ii6hHH4B', -1 - (i % 2), r.choice([-1, r.randrange(0, 40)]), *[r.randrange(-4096, 4096) for _ in range(6)], r.randrange(10), r.randrange(5), 1, 2, 3, 4) for i in range(nl))
    L[5] = b''.join(struct.pack('<ihh6hHH', r.randrange(np_), 2 * i + 1 if 2 * i + 1 < nn else -1 - r.randrange(nl), 2 * i + 2 if 2 * i + 2 < nn else -1 - r.randrange(nl), *[r.randrange(-4096, 4096) for _ in range(6)], r.randrange(nf), r.randrange(3)) for i in range(nn))
    L[9] = b''.join(struct.pack('<ihh', r.randrange(np_), r.randrange(-2, 10), r.randrange(-2, 10)) for _ in range(10))
    ns = nsub if nsub is not None else r.randrange(1, 4)
    L[14] = b''.join(struct.pack('<9f7i', *[rf(r, -1000, 0) for _ in range(3)], *[rf(r, 0, 1000) for _ in range(3)], *[rf(r) for _ in range(3)], *[r.randrange(8) for _ in range(4)], r.randrange(8), r.randrange(10), r.randrange(10)) for _ in range(ns))
    L[0] = r.choice([b'{\n"classname" "worldspawn"\n"wad" "x.wad"\n}\n\0', b''])
    L[2] = b''
    ofs = 4 + 8 * 15; hdr = struct.pack('<i', version); data = b''
    for i in range(15):
        d = L.get(i, b'')
        hdr += struct.pack('<ii', ofs + len(data), len(d)); data += d + b'\0' * ((-len(d)) % 4)
    u.mem_write(base, hdr + data)
    return base
def _world(r, u, n=3):
    s = _base(r, u, n); s.add(0x057480, ['s0']); s.add(0x0AC240, [], st0=0.0); wr(u, 0x551988, 'i', 1); s.add(0x22C609, ['s0'])
    wr(u, 0x6E7FC0, 'I', TEX); u.mem_write(TEX, b'notexture\0')
    wr(u, G_MOD_NUMKNOWN, 'i', 2)
    return s
def _brush(r, u):
    _world(r, u); bsp(r, u, version=r.choice([30, 30, 30, 29, 31]))
    return [MOD, BUF]
BR_OUT = [(MOD, 0x188, 'bytes'), (HEAP, 0x10000, 'bytes'), logout(8), (0x552324, 8, 'bytes'), (G_MOD_KNOWN, 0x188 * 6, 'bytes'), (G_MOD_NUMKNOWN, 4, 'bytes'), (G_LOADMODEL, 4, 'bytes'), (0x723264, 4, 'bytes')]
CASES += [
    dict(orig=0x04ABE0, new='Mod_LoadBrushModel', args=_brush, orig_regs={'ecx': 1}, out=BR_OUT, n=100, run=run),
]
FSCFG = SCRATCH + 0x8F00
def _loadmodel(r, u, nerr=0):
    s = _world(r, u, nerr); wr(u, 0x438C28, 'I', sym('w10_test_fs'))
    s.add(0x0C9080, ['s0'], eax=r.choice([0, 0, AUX + 0x500]))
    tmp = SCRATCH + 0x50000; s.add(0x0C8FA0, ['s0'], eax=r.choice([tmp, tmp, tmp, 0]))
    s.add(0x0C89E0, ['s0']); s.add(0x1948C0, ['s0']); s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7*16', 's8'], eax=7)
    i = r.randrange(0, 4); m = G_MOD_KNOWN + 0x188 * i
    u.mem_write(m, b'\0' * 0x188); u.mem_write(m, r.choice([b'models/x.mdl', b'sprites/y.spr', b'maps/z.bsp']) + b'\0')
    wr(u, m + 0x40, 'ii', r.randrange(4), r.randrange(4)); wr(u, G_MOD_NUMKNOWN, 'i', 4)
    wr(u, G_MOD_INFO + 12 * i, 'iiI', r.choice([0, 1]), r.choice([0, 1]), r.choice([0, 0x12345678, 0x9F3D3F5B]))
    kind = r.choice(['IDPO', 'IDSP', 'IDST', 'bsp'])
    if kind == 'bsp': bsp(r, u, AUX + 0x10000); data = bytes(u.mem_read(AUX + 0x10000, 0x1000))
    elif kind == 'IDSP': data = sprite_bytes(r)
    elif kind == 'IDST': data = bytes(u.mem_read(studio(r, u, AUX + 0x10000), 0x1000))
    else: data = kind.encode() + bytes(r.randrange(256) for _ in range(60))
    rb = AUX + 0x10000; u.mem_write(rb, data)
    wr(u, FSCFG, 'IIIII', r.choice([0, 0x777, 0x777, 0x777]), r.choice([0, rb]), len(data), len(data), rb)
    return [m, r.choice([0, 1]), r.choice([0, 1, 1])]
LM_OUT = BR_OUT + [(FSCFG, 0x100, 'bytes'), (G_MOD_INFO, 48, 'bytes'), (G_LOADNAME, 32, 'bytes'), (SCRATCH + 0x50000, 0x1000, 'bytes')]
def _extradata(r, u):
    a = _loadmodel(r, u, 0); return [r.choice([a[0], a[0], 0])]
CASES += [
    dict(orig=0x048F30, new='Mod_LoadModel', args=_loadmodel, orig_regs={'eax': 0}, ret='eax', out=LM_OUT, n=300, run=run),
    dict(orig=0x048D60, new='Mod_Extradata', args=_extradata, ret='eax', out=LM_OUT, n=200, run=run),
]

def _sprite_env(r, u):
    s = _base(r, u, 0)
    s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7*64', 's8'], eax=r.randrange(1, 1000))
    wr(u, 0x43A8E8, 'i', r.choice([0, 1, 2, 3, 4, -1])); wr(u, 0x371930, 'i', r.choice([0, 1, 3]))
    wr(u, 0x3729B4, 'i', r.randrange(5))
    pal = AUX + 0x9000; u.mem_write(pal, bytes(r.randrange(256) for _ in range(0x300))); wr(u, 0x723220, 'I', pal)
    return s
def sprframe(r):
    w, h = r.choice([1, 2, 4, 8, 16]), r.choice([1, 2, 4, 8])
    return struct.pack('<4i', r.randrange(-20, 20), r.randrange(-20, 20), w, h) + bytes(r.randrange(256) for _ in range(w * h))
def sprgroup(r):
    n = r.randrange(1, 4)
    return struct.pack('<i', n) + struct.pack('<%df' % n, *[r.choice([0.1, 0.5, 0.0, -1.0]) for _ in range(n)]) + b''.join(sprframe(r) for _ in range(n))
def _sprframe(r, u):
    _sprite_env(r, u); u.mem_write(BUF, sprframe(r)); return [BUF, AUX + 0x7000, r.randrange(0, 300)]
def _sprgroup(r, u):
    _sprite_env(r, u); u.mem_write(BUF, sprgroup(r)); return [BUF, AUX + 0x7000, r.randrange(0, 30)]
def _sprmodel(r, u):
    _sprite_env(r, u); u.mem_write(BUF, sprite_bytes(r)); return [MOD, BUF]
def sprite_bytes(r):
    npal = r.choice([0, 1, 16, 256]); nf = r.choice([0, 1, 2, 3, 5])
    d = struct.pack('<4ifiiifi', 0x50534449, r.choice([2, 2, 2, 1]), r.randrange(5), r.randrange(4), 10.0, r.randrange(-3, 64), r.randrange(-3, 64), nf, r.uniform(0, 100), r.randrange(2))
    d += struct.pack('<h', npal) + bytes(r.randrange(256) for _ in range(3 * npal))
    for _ in range(nf):
        t = r.choice([0, 0, 1]); d += struct.pack('<i', t) + (sprframe(r) if t == 0 else sprgroup(r))
    return d
from w3lib import fake
GLT, SLOTS = 0x723280, 0x741F40
GLNAMES = [b'models/a.spr_0', b'models/a.spr_1', b'x', b'models/a.spr_2', b'', b'y']
def _gltex(r, u):
    s = _base(r, u, 0); n = r.randrange(0, 8); wr(u, 0x723268, 'i', n)
    s.add(0x046900, ['ecx']); s.add(fake(1), ['s0', 's1*4'], retn=8); s.add(fake(2), ['s0', 's1', 's2', 's3', 's4', 's5'], retn=24)
    wr(u, 0x6A8D94, 'I', fake(1)); wr(u, 0x6A88D8, 'I', r.choice([fake(2), fake(2), 0]))
    wr(u, 0x741F30, 'i', r.randrange(100)); wr(u, 0x551D98, 'i', r.randrange(4)); wr(u, 0x372A20, 'i', r.randrange(-1, 4))
    for i in range(8):
        e = GLT + 0x54 * i; u.mem_write(e, bytes(r.randrange(256) for _ in range(0x54)))
        wr(u, e, 'ihh', r.randrange(1000), r.randrange(-1, 4), r.choice([-1, r.randrange(0, 6), 344, 349]))
        u.mem_write(e + 0x14, r.choice(GLNAMES).ljust(64, b'\0'))
    for i in list(range(6)) + list(range(344, 350)): wr(u, SLOTS + 12 * i, 'iiI', r.randrange(10), r.randrange(0, 4), AUX + i)
    return s
GL_OUT = [(GLT, 0x54 * 8, 'bytes'), (SLOTS, 12 * 350, 'bytes'), (0x372A20, 4, 'bytes'), logout(12)]
CASES += [
    dict(orig=0x048630, new='GL_FreeTexture', args=lambda r, u: (_gltex(r, u), [GLT + 0x54 * r.randrange(8)])[1], orig_regs={'ebx': 0}, out=GL_OUT, n=200, run=run),
    dict(orig=0x0486F0, new='GL_UnloadTextures', args=lambda r, u: (_gltex(r, u), [])[1], out=GL_OUT, n=200, run=run),
    dict(orig=0x048740, new='GL_UnloadTexture', args=lambda r, u: (_gltex(r, u), u.mem_write(AUX + 0x7000, r.choice(GLNAMES) + b'\0'), [AUX + 0x7000])[2], orig_regs={'eax': 0}, out=GL_OUT, n=200, run=run),
    dict(orig=0x0487B0, new='GL_ResetPaletteSlots', args=lambda r, u: (_gltex(r, u), [])[1], out=GL_OUT, n=10, run=run),
    dict(orig=0x0487E0, new='GL_ResetReservedPaletteSlots', args=lambda r, u: (_gltex(r, u), [])[1], out=GL_OUT, n=10, run=run),
    dict(orig=0x048830, new='GL_SelectPalette', args=lambda r, u: (_gltex(r, u), [r.choice([-1, 0, 1, 2, 3, 345])])[1], orig_regs={'eax': 0}, out=GL_OUT, n=200, run=run),
]
def _unloadspr(r, u):
    s = _gltex(r, u); wr(u, MOD + 0x44, 'i', r.choice([1, 1, 2]))
    wr(u, MOD + 0x184, 'I', r.choice([0, AUX])); wr(u, AUX + 0xC, 'i', r.randrange(-1, 5)); return [MOD]
SPR_OUT = [(AUX + 0x7000, 8, 'bytes'), (HEAP, 0x4000, 'bytes'), logout(16), (0x552324, 8, 'bytes'), (MOD, 0x188, 'bytes'), (0x723220, 4, 'bytes'), (0x43A8E8, 4, 'bytes')]
CASES += [
    dict(orig=0x04AF60, new='Mod_LoadSpriteFrame', args=_sprframe, ret='eax', out=SPR_OUT, n=200, run=run),
    dict(orig=0x04B1B0, new='Mod_LoadSpriteGroup', args=_sprgroup, ret='eax', out=SPR_OUT, n=200, run=run),
    dict(orig=0x04B2E0, new='Mod_LoadSpriteModel', args=_sprmodel, out=SPR_OUT, n=300, run=run),
    dict(orig=0x04B140, new='Mod_UnloadSpriteTextures', args=_unloadspr, orig_regs={'ebx': 0}, out=[(MOD, 0x188, 'bytes'), logout(8)], n=50, run=run),
]

def studio(r, u, base):
    nt = r.choice([0, 1, 3]); ver = r.choice([10, 10, 11, 9])
    hdr = bytearray(bytes(r.randrange(256) for _ in range(0xF4)))
    struct.pack_into('<ii', hdr, 0, 0x54534449, ver); hdr[8:8 + 16] = b'model.mdl'.ljust(16, b'\0')
    texi = 0xF4 if nt else 0; texdata = 0xF4 + 0x50 * nt
    texs = b''; pix = b''
    for i in range(nt):
        w, h = r.choice([4, 8]), r.choice([2, 4]); idx = texdata + len(pix)
        texs += (b'tex%d.bmp' % i).ljust(64, b'\0') + struct.pack('<4i', r.choice([0, 8, 0x40, 0x48, 3]), w, h, idx)
        pix += bytes(r.randrange(256) for _ in range(w * h + 0x300))
    length = texdata + len(pix) + r.randrange(0, 64)
    struct.pack_into('<i', hdr, 0x48, length); struct.pack_into('<i', hdr, 0x88, r.randrange(1 << 16))
    struct.pack_into('<3i', hdr, 0xB4, nt, texi, texdata if r.random() < 0.9 else texdata + 4)
    d = bytes(hdr) + texs + pix; d += bytes(r.randrange(256) for _ in range(length - len(d) + 8))
    u.mem_write(base, d); return base
def _studio(r, u):
    s = _base(r, u, 0); s.add(0x0C89E0, ['s0']); s.add(0x1948C0, ['s0'])
    s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8'], eax=r.randrange(1, 100))
    u.mem_write(MOD, r.choice([b'models/v_ak47.mdl', b'models/p_ak47.mdl', b'MODELS/V_x.mdl']) + b'\0')
    wr(u, 0x3729B4, 'i', r.randrange(3))
    return [MOD, studio(r, u, BUF)]
CASES += [
    dict(orig=0x0668A0, new='Mod_LoadStudioModel', args=_studio, out=[(MOD, 0x188, 'bytes'), (HEAP, 0x8000, 'bytes'), logout(8), (0x55232C, 8, 'bytes'), (BUF, 0x2000, 'bytes')], n=200, run=run),
]

def _adinit(r, u):
    s = Stubs(u); i = r.choice([0, 1, 3])
    s.add(0x03F160, ['edi$'], eax=i); s.add(0x03F500, ['s0$'], eax=r.choice([0, -1, 100]))
    s.add(0x040790, ['s0$']); s.add(0x042DC0, ['edi$', 's0', 's1'])
    argv = AUX; wr(u, 0x7482E4, 'I', argv)
    for k in range(6): wr(u, argv + 4 * k, 'I', r.choice([0, AUX + 0x100, AUX + 0x200]))
    u.mem_write(AUX + 0x100, b'ads.wad\0'); u.mem_write(AUX + 0x200, b'\0')
    return []
CASES += [dict(orig=0x049120, new='Mod_AdInit', args=_adinit, out=[(0x723240, 0x2C, 'bytes'), (0x551988, 8, 'bytes'), logout(4)], n=100, run=run)]

from w3lib import cstr
TNAMES = [b'+0lava', b'+1lava', b'+alava', b'+Blava', b'-0x', b'-1x', b'sky', b'skyx', b'wall', b'{fence', b'DEFAULT', b'default', b'xprtex', b'+3gap', b'wadq']
def miptex(r, name, w=None, h=None, ofs=None):
    w = w or r.choice([16, 16, 32, 17]); h = h or r.choice([16, 16, 32])
    pixels = (w * h >> 6) * 85; npal = r.choice([0, 1, 4, 16])
    return (name.ljust(16, b'\0') + struct.pack('<6I', w, h, r.choice([0, 40]) if ofs is None else ofs, 0, 0, 0)
            + bytes(r.randrange(256) for _ in range(pixels)) + struct.pack('<H', npal) + bytes(r.randrange(256) for _ in range(3 * npal)))
def _textures(r, u):
    s = _base(r, u, 1); n = r.randrange(0, 9)
    s.add(0x0AC240, [], st0=0.0); s.add(0x22C609, ['s0']); s.add(0x03F160, ['edi$'], eax=0)
    def xpr(uc, regs, esp): return 1 if b'x' in cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]) else 0
    s.add(0x0C4C20, ['edi', 's0$'], retn=4, fn=xpr)
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], eax=r.choice([5, -1]))
    s.add(0x014040, ['s0$', 's1']); s.add(0x0AFD60, ['ecx$']); s.add(0x0B02F0); s.add(0x0B00C0)
    def lump_(uc, regs, esp):
        nm = cstr(uc, regs['ecx'])
        if b'q' in nm: return 0
        uc.mem_write(struct.unpack('<I', uc.mem_read(esp + 4, 4))[0], miptex(r, nm, 16, 16)); return 1
    s.add(0x0B0130, ['ecx$', 's0'], fn=lump_)
    s.add(0x043CF0, ['eax', 's0$'], eax=3); s.add(0x043790, ['ecx', 's0'], eax=r.choice([0, AUX + 0x9000]))
    u.mem_write(AUX + 0x9000, bytes(r.randrange(256) for _ in range(0x800)))
    s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7*16', 's8'], eax=r.randrange(1, 100))
    wr(u, 0x551988, 'ii', r.choice([0, 1, 1]), r.choice([0, 1])); wr(u, 0x3773B8, 'f', r.choice([0.0, 0.0, 1.0]))
    wr(u, 0x723268, 'i', r.choice([3, 1499])); wr(u, 0x551980, 'I', AUX + 0xA000); u.mem_write(AUX + 0xA000, b'a.wad\0')
    d = struct.pack('<i', n); body = b''; ofs = []
    for i in range(n):
        if r.random() < 0.1: ofs.append(-1); continue
        ofs.append(4 + 4 * n + len(body)); body += miptex(r, r.choice(TNAMES))
    d += struct.pack('<%di' % n, *ofs) + body
    l = lump(r, u, d, 1)
    if r.random() < 0.05: wr(u, LUMP + 4, 'i', 0)
    return [l]
TX_OUT = [(MOD, 0x188, 'bytes'), (HEAP, 0x8000, 'bytes'), logout(40), (0x552324, 8, 'bytes'), (0x723268, 4, 'bytes'), (0x377784, 8, 'bytes'), (0x551D6C, 4, 'bytes'), (0x551988, 8, 'bytes'), (BUF, 0x2000, 'bytes')]
CASES += [dict(orig=0x0491F0, new='Mod_LoadTextures', args=_textures, orig_regs={'eax': 0}, out=TX_OUT, n=300, run=run)]

def _bodyvar(r, u):
    s = _base(r, u, 0); hdr = AUX; nb = r.randrange(0, 5)
    s.add(0x0C9080, ['s0'], eax=hdr)
    wr(u, hdr + 0xCC, 'ii', nb, 0x100)
    for i in range(nb): wr(u, hdr + 0x100 + 0x4C * i + 0x40, 'i', r.randrange(0, 5))
    wr(u, MOD + 0x44, 'i', r.choice([1, 3, 3, 0])); wr(u, MOD + 0x184, 'I', AUX + 0x800); wr(u, AUX + 0x80C, 'i', r.randrange(-1, 4))
    return [r.choice([MOD, MOD, MOD, 0]) if True else MOD]
CASES += [
    dict(orig=0x08B9E0, new='R_StudioBodyVariations', args=lambda r, u: [MOD] if _bodyvar(r, u) else 0, orig_regs={'eax': 0}, ret='eax', out=[logout(6)], n=200, run=run),
    dict(orig=0x08BF20, new='ModelFrames2', args=_bodyvar, orig_regs={'ecx': 0}, ret='eax', out=[logout(6)], n=200, run=run),
]


import os
if os.environ.get('W10ONLY'): CASES = [c for c in CASES if c['new'] in os.environ['W10ONLY'].split(',')]
