"""agent w22: gl_rlight.c (R_RenderDlight 04B620, R_RenderDlights 04B790)"""
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w22env import qgl, rf, vec
G_ORIGIN, G_VPN, G_VRIGHT, G_VUP, G_DL, G_TIME, G_FLASH, G_FRAME, G_DLFRAME, G_VBLEND = \
    0x6E7FD0, 0x6E8890, 0x6E7AC0, 0x6E7FE0, 0x780DE0, 0x74A290, 0x37746C, 0x6E7FA0, 0x6E88AC, 0x5E4320
GL = ['glBegin', 'glColor3f', 'glVertex3fv', 'glEnd', 'glDepthMask', 'glDisable', 'glShadeModel', 'glEnable', 'glBlendFunc']
def view(r, u):
    for a in (G_ORIGIN, G_VPN, G_VRIGHT, G_VUP): vec(u, a, rf(r, -1, 1) * r.choice([1, 1000]), rf(r, -1, 1), rf(r, -1, 1))
    vec(u, G_VBLEND, r.random(), r.random(), r.random(), r.random())
def dlight(r, u, a):
    o = [rf(r) for _ in range(3)]
    if r.random() < 0.3: o = [x + d for x, d in zip(struct.unpack('<3f', u.mem_read(G_ORIGIN, 12)), (rf(r, -50, 50) for _ in range(3)))]
    vec(u, a, *o, r.choice([0.0, 0.0, rf(r, 1, 300), 200.0]))
    wr(u, a + 0x10, 'I', r.randrange(1 << 32)); vec(u, a + 0x14, r.choice([rf(r, 0, 20), 10.0]), r.random(), r.random()); wr(u, a + 0x20, 'ii', 3, 0)
import struct
def _one(r, u):
    s = Stubs(u); qgl(s, u, GL); s.add(0x04B5B0, ['s0', 's1', 's2', 's3']); view(r, u)
    dlight(r, u, SCRATCH + 0x100)
    if r.random() < 0.4: vec(u, SCRATCH + 0x10C, 1e6)
    return [SCRATCH + 0x100]
def _all(r, u):
    s = Stubs(u); qgl(s, u, GL); view(r, u)
    wr(u, G_FLASH, 'f', r.choice([0.0, 1.0, 1.0])); wr(u, G_TIME, 'd', 10.0); wr(u, G_FRAME, 'i', r.randrange(1000))
    for i in range(32): dlight(r, u, G_DL + 0x28 * i)
    return []
OUT = [(SCRATCH + 0x100, 0x28, 'bytes'), (G_VBLEND, 16, 'f32'), logout(0x60)]
CASES = [
    dict(orig=0x04B620, new='R_RenderDlight', args=_one, orig_regs={'esi': 0}, out=OUT, n=300),
    dict(orig=0x04B790, new='R_RenderDlights', args=_all, out=[(G_DLFRAME, 4, 'bytes'), logout(0x60)], n=60),
]
