"""agent w42: R_DrawParticles (draws, moves and ages the particles)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, fake
from w22env import qgl
from test_r_part_w42 import POOL, PSZ, RNG, PGLOB, rnd, rng, pout, rv
QP = ['glEnable', 'glAlphaFunc', 'glTexEnvf', 'glBlendFunc', 'glBegin', 'glColor3ubv', 'glTexCoord2f', 'glVertex3fv', 'glVertex3f',
      'glEnd', 'glDisable']
import os
W42N = [int(x) for x in os.environ.get("W42N", "0,1,3,12").split(",")]
PAL = SCRATCH + 0x8000
def _draw(r, u):
    s = Stubs(u); qgl(s, u, QP, args={'glColor3ubv': ['s0*3']}); rng(r, u)
    s.add(0x046900, ['ecx']); s.add(0x083170, ['eax']); s.add(0x086AD0, []); s.add(0x089C60, [])
    s.add(fake(3), ['s0', 's1'])
    t = r.uniform(0, 3000); wr(u, 0x74A290, 'dd', t, t - r.choice([0.0, 0.01, 0.05, 0.3]))
    wr(u, 0x6A9500, 'f', r.choice([800.0, 0.0, r.uniform(-1000, 1000)])); wr(u, 0x6E88A4, 'i', r.randrange(100))
    for a in (0x6E7FD0, 0x6E8890, 0x6E7AC0, 0x6E7FE0): wr(u, a, '3f', *rv(r, r.choice([1, 2000])))
    u.mem_write(PAL, rnd(r, 0x800)); wr(u, 0x6CE0A0, 'I', PAL)
    n = r.choice(W42N); ix = list(range(n)); r.shuffle(ix)
    u.mem_write(POOL, rnd(r, n * PSZ + PSZ))
    for k, i in enumerate(ix):
        a = POOL + PSZ * i
        wr(u, a + 0x10, 'I', POOL + PSZ * ix[k + 1] if k + 1 < n else 0)
        wr(u, a, '3f', *rv(r)); wr(u, a + 0x14, '3f', *rv(r, 300)); wr(u, a + 0xC, 'h', r.randrange(256))
        wr(u, a + 0x20, 'f', r.choice([0.0, 2.0, 5.9, 7.9, 8.9, r.uniform(0, 10)])); wr(u, a + 0x28, 'i', r.choice([int(x) for x in os.environ.get('W42T', ','.join(map(str, range(12)))).split(',')]))
        wr(u, a + 0x30, 'I', r.choice([0, fake(3)]))
    wr(u, 0x6A8198, 'I', POOL + PSZ * ix[0] if n else 0)
    return []
CASES = [dict(orig=0x0865D0, new='R_DrawParticles', args=_draw, out=[pout(13), PGLOB] + RNG + [logout(0x60)], n=400)]
