"""agent w52: the engine's client studio renderer, continued (r_studio.c)"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i, logout
from test_r_beam_w42 import rnd, rv
from test_r_studio_w48 import HDR, ENT, PSTUDIOHDR, entity, tri_stubs, lighting, lxf
from w45util import bigout
N = int(os.environ.get('W52N', 300))
CASES = []
def _bones(r, u):
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); nb = r.randrange(0, 8); wr(u, HDR + 0x8C, 'ii', nb, 0x1000)
    for i in range(nb):
        u.mem_write(HDR + 0x1000 + 0x70 * i, rnd(r, 0x70)); wr(u, HDR + 0x1000 + 0x70 * i + 0x20, 'i', r.choice([-1, r.randrange(max(i, 1)), r.randrange(nb)]))
    lxf(r, u)
    if r.random() < 0.2:   # coincident bones: zero-length vectors
        u.mem_write(0x6A0820 + 48 * 1, bytes(u.mem_read(0x6A0820, 48)))
    lighting(r, u); tri_stubs(u); return []
CASES += [dict(orig=0x08E060, new='R_StudioDrawBones', args=_bones, out=[bigout()], n=N)]
