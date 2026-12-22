from difftest import SCRATCH
from w1_lib import *
from test_world_w1 import _world, E, MOD, CN, PL
import struct
def _floor_ent(r, u):
    _world(r, u)
    x0, h1, h2 = step_world(r, u, MOD, CN, PL)
    wr_u(u, SV_WORLDMODEL, MOD)
    wr_f(u, 0x379A2C, r.choice([18.0, 18.0, 8.0]))
    s = [r.uniform(8, 40), r.uniform(8, 40), r.uniform(20, 72)]
    org = [x0 + r.uniform(-s[0], s[0]), r.uniform(-50, 50), max(h1, h2) + s[2] / 2 + r.choice([0.0, 0.0, r.uniform(-20, 30), 1.0, 0.5])]
    e = SCRATCH + 0x7000
    edict(r, u, e, origin=org, size=s)
    wr_i(u, e + O['flags'], r.choice([0, 0x800000])); wr_i(u, e + O['groupinfo'], r.choice([0, 1]))
    return e
CASES = [
    dict(orig=0x0A2CD0, new='SV_CheckBottom', args=lambda r, u: [_floor_ent(r, u)], ret='eax',
         out=[(0x5EF7B0, 8, 'bytes'), (0x551EC8, 4, 'bytes')], n=500),
]
