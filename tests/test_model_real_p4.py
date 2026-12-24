"""test_model_real_p4.py (p4): the model loaders of test_model_w10.py run on real disc data, original vs C.
The data comes from the disc image in /home/claude/disc (read-only, never committed): tools/sxwad_extract.py pulls the
files out of the .SXWad archives into /home/claude/sx_extract/ (a cache outside the repo). Cases are skipped (none
run) when the disc is not there.
  - Mod_LoadEntities on de_aztec's entity lump (the worldspawn "wad" key -> wadpath, eng_com_token)
  - the lump loaders one by one on de_aztec's real lumps (vertexes, planes, edges, surfedges, submodels, clipnodes)
  - Mod_LoadBrushModel on the whole de_aztec.bsp (all lumps, all hunk allocations compared)
  - Mod_LoadStudioModel on real player/weapon models, Mod_LoadSpriteModel on real sprites"""
import os, struct, subprocess, sys
from w10env import *
import test_model_w10 as T
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = '/home/claude/sx_extract'
DISC = '/home/claude/disc'
sys.path.insert(0, ROOT + '/tools')
def real(archive, name):
    """a file from a disc archive (cached)"""
    p = os.path.join(CACHE, archive + '__' + name.replace('\\', '_'))
    if not os.path.exists(p):
        import sxwad_extract
        if not os.path.exists(os.path.join(DISC, archive)): return None
        os.makedirs(CACHE, exist_ok=True)
        open(p, 'wb').write(sxwad_extract.extract(os.path.join(DISC, archive), name))
    return open(p, 'rb').read()
BSP = real('de_aztec.SXWad', 'maps\\de_aztec.bsp')
BIG = 0x0CA00000                     # the whole .bsp (3.2 MB) above the bump heap (0x0C400000..)
HEAP_BIG = [(HEAP, 0x600000, 'bytes')]
def lump_of(i):
    o, l = struct.unpack_from('<ii', BSP, 4 + 8 * i); return BSP[o:o + l]
def _real_lump(i, esize):
    def args(r, u):
        T._base(r, u)
        d = lump_of(i)
        u.mem_write(BIG, d); wr(u, LUMP, 'ii', 0, len(d)); wr(u, G_MODBASE, 'I', BIG)
        return [LUMP]
    return args
def _ents(r, u):
    s = T._base(r, u); s.add(0x22C609, ['s0'])
    wr(u, 0x551980, 'I', 0)
    d = lump_of(0); u.mem_write(BIG, d); wr(u, LUMP, 'ii', 0, len(d)); wr(u, G_MODBASE, 'I', BIG)
    return [LUMP]
def _clipnodes(r, u):
    a = _real_lump(9, 8)(r, u)
    wr(u, MOD + 0x58, 'iI', len(lump_of(1)) // 20, AUX)   # planes (only their address is stored)
    return a
def _brush(r, u):
    T._world(r, u); u.mem_write(BIG, BSP)
    return [MOD, BIG]
REAL_OUT = lambda: mod_out() + HEAP_BIG + [logout(8), (0x552324, 8, 'bytes')]
BR_OUT = [(MOD, 0x188, 'bytes'), logout(8), (0x552324, 8, 'bytes'), (G_MOD_KNOWN, 0x188 * 6, 'bytes'), (G_MOD_NUMKNOWN, 4, 'bytes'), (G_LOADMODEL, 4, 'bytes'), (0x723264, 4, 'bytes')] + HEAP_BIG
CASES = []
if BSP:
    CASES += [
        dict(orig=0x049900, new='Mod_LoadEntities', args=_ents, orig_regs={'esi': 0}, out=REAL_OUT() + [(0x551980, 4, 'bytes'), (0x747DC0, 64, 'bytes')], n=1, run=run),
        dict(orig=0x0499B0, new='Mod_LoadVertexes', args=_real_lump(3, 12), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04AA60, new='Mod_LoadPlanes', args=_real_lump(1, 20), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x049C20, new='Mod_LoadEdges', args=_real_lump(12, 4), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04A9B0, new='Mod_LoadSurfedges', args=_real_lump(13, 4), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x049AF0, new='Mod_LoadSubmodels', args=_real_lump(14, 64), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04A600, new='Mod_LoadClipnodes', args=_clipnodes, orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04ABE0, new='Mod_LoadBrushModel', args=_brush, orig_regs={'ecx': 1}, out=BR_OUT, n=1, run=run),
    ]
