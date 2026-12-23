"""agent w43: R_DrawBeams, R_DrawCustomBeams"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import qgl
from test_r_beam_w42 import BEAMS, beams, rnd, rv
from test_r_tracer_w43 import TRI
def tri(s):
    for a, g in TRI.items(): s.add(a, g)
def _draw(r, u):
    s = Stubs(u); tri(s); qgl(s, u, ['glDisable', 'glDepthMask'])
    s.add(0x0896E0, ['s0', 's1']); s.add(0x0871D0, ['s0'])
    t = float(r.randrange(1, 3000)); wr(u, 0x74A290, "dd", t, t - r.choice([0.0, 0.01, 0.3]))
    nact = r.choice([0, 1, 2, 4, 5]); beams(r, u, 1, nact)
    for i in range(6):
        wr(u, BEAMS + 0x7C * i + 8, 'I', r.choice([0, 0, 0x80000000, 3]))
        wr(u, BEAMS + 0x7C * i + 0x38, 'f', t + r.choice([-1.0, 0.0, 1.0]))
    wr(u, 0x6A84C4, 'i', r.choice([0, 0, 1, 3]))
    return []
CASES = [dict(orig=0x089C60, new='R_DrawBeams', args=_draw, out=[(BEAMS, 0x7C * 6, 'bytes'), (0x49F67C, 0x10, 'bytes'), logout(0x20)], n=400)]
ENTS, MOD = SCRATCH + 0x30000, SCRATCH + 0x400
BLOG = ['s0+4*8', 's0+0xC*0x24', 's0+0x34*0x2C', 's0+0x60*0x18', 's0+0x74*4', 's1']
def _custom(r, u):
    s = Stubs(u)
    u.mem_write(MOD, rnd(r, 0x200)); wr(u, MOD + 0x44, 'i', r.choice([1, 3, 0])); wr(u, MOD + 0x184, 'I', MOD + 0x1C0)
    s.add(0x02C200, ['edi'], eax=MOD); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    s.add(0x03AF80, ['eax'], eax=r.randrange(256)); s.add(0x0896E0, BLOG)
    wr(u, 0x74A290, 'd', r.uniform(0, 3000))
    n = r.choice([0, 1, 2, 3]); wr(u, 0x6A84C4, 'i', n)
    for i in range(n):
        e = ENTS + 0x74C * i; u.mem_write(e, rnd(r, 0x74C)); wr(u, 0x6A81C0 + 4 * i, 'I', e)
        wr(u, e + 0x226, 'I', r.choice([1, 2]) | (r.randrange(16) << 4) | (r.randrange(1 << 20) << 8))
        wr(u, e + 0x21E, 'ff', r.uniform(0, 50), r.uniform(0, 100)); wr(u, e + 0x22E, 'f', r.uniform(-50, 50))
        wr(u, e + 0x236, 'i', r.randrange(-300, 300)); wr(u, e + 0x6C0, '3f', *rv(r)); wr(u, e + 0x24E, '3f', *rv(r))
    return [f2i(r.uniform(0, 0.1))]
CASES += [dict(orig=0x0871D0, new='R_DrawCustomBeams', args=_custom, out=[logout(4)], n=300)]
