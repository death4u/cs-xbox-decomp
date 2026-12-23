"""agent w36: R_BuildLightMap and R_AddDynamicLights (gl_rsurf.c)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import rf, vec, styles
SURF = SCRATCH + 0x100; TEXI = SCRATCH + 0x200; TEX = SCRATCH + 0x300; PLANE = SCRATCH + 0x380; ENT = SCRATCH + 0x1000
SAMP = SCRATCH + 0x2000; DEST = SCRATCH + 0x20000; WM = SCRATCH + 0x3000
BL, DL = 0x6E63A0, 0x780DE0
def surf(r, u, big=False):
    ex = [r.choice([0, 16, 64, 128, 256, 272]) for _ in range(2)]
    if big and r.random() < 0.05: ex = [320, 320]
    wr(u, SURF + 4, 'I', PLANE); wr(u, SURF + 0x14, '4h', r.randrange(-300, 300), r.randrange(-300, 300), *ex)
    wr(u, SURF + 0x2C, 'I', TEXI); wr(u, SURF + 0x30, 'iI', r.choice([5, 6]), r.getrandbits(32))
    wr(u, SURF + 0x3C, '4B', *sorted([r.choice([0, 1, 2, 30, 63, 255, 255]) for _ in range(4)], key=lambda x: x == 255))
    if r.random() < 0.1: wr(u, SURF + 0x3C, 'B', 255)
    wr(u, SURF + 0x54, 'I', r.choice([SAMP, SAMP, SAMP, 0]))
    u.mem_write(SAMP, bytes(r.getrandbits(8) for _ in range(18 * 18 * 3 * 4)))
    vec(u, PLANE, *[r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r, -300, 300))
    wr(u, TEXI, '8f', *[r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r, -100, 100), *[r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(3)], rf(r, -100, 100))
    wr(u, TEXI + 0x24, 'I', TEX); u.mem_write(TEX, b'wall01\0')
    for i in range(32):
        a = DL + 0x28 * i
        wr(u, a, '4f4B4f', rf(r, -300, 300), rf(r, -300, 300), rf(r, -300, 300), r.choice([0.0, 50.0, 200.0, 400.0]),
           r.getrandbits(8), r.getrandbits(8), r.getrandbits(8), 0, 0.0, 0.0, r.choice([0.0, 0.0, 10.0, 100.0]), 0.0)
    wr(u, 0x6E7FA4, 'I', ENT); vec(u, ENT + 0x6C0, *[r.choice([0.0, rf(r, -50, 50)]) for _ in range(3)])
def _dl(r, u):
    surf(r, u); u.mem_write(BL, bytes(r.getrandbits(8) for _ in range(18 * 18 * 16)))
    return [SURF]
def _bl(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$']); surf(r, u, True); styles(r, u)
    wr(u, 0x377584, 'f', r.choice([0.0, 1.0])); wr(u, 0x3775DC, 'i', r.choice([0, 1])); wr(u, 0x37A1B8, 'f', r.choice([2.5, 1.8, 1.0, 3.0]))
    wr(u, 0x6E88C0, 'I', r.choice([0xFFFFFFFF, r.getrandbits(32)]))
    wr(u, 0x551994, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x3775E0, '4f', r.random(), r.random(), r.random(), r.choice([0.5, 1.0, 2.0]))
    wr(u, 0x3772F0, 'f', r.choice([0.0, 0.0, 0.0, 1.0])); wr(u, 0x778A68, 'I', WM); wr(u, WM + 0x17C, 'I', r.choice([SAMP, SAMP, 0]))
    wr(u, 0x6E7FA0, 'i', 5); wr(u, 0x3775C0, 'f', r.choice([0.0, 0.0, 1.0]))
    wr(u, 0x3729AC, 'i', r.choice([0x1908, 0x1908, 0x1909, 0x8049, 0x1907]))
    u.mem_write(DEST, b'\xCC' * 0x10000)
    return [SURF, DEST, r.choice([128 * 4, 128, 512 * 4])]
CASES = [
    dict(orig=0x04FB10, new='R_AddDynamicLights', args=_dl, out=[(BL, 18 * 18 * 16, 'bytes')], n=1500),
    dict(orig=0x04FD80, new='R_BuildLightMap', args=_bl, orig_regs={'eax': 1},
         out=[(BL, 18 * 18 * 16, 'bytes'), (DEST, 0x10000, 'bytes'), (SURF, 0x5C, 'bytes'), logout(4)], n=1500),
]
