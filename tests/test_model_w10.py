from w10env import *
import struct
def _base(r, u):
    heap(u); model(u); s = Stubs(u); syserr(s, 1); return s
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
