from difftest import SCRATCH
from w1_lib import *
import struct, math
ENT = SCRATCH + 0x7000
NAN = struct.unpack('<f', struct.pack('<I', 0x7FC00000))[0]
def _ent(r, u):
    e = edict(r, u, ENT)
    wr_u(u, PR_STRINGS, SCRATCH + 0x7F00); u.mem_write(SCRATCH + 0x7F00, b'\0monster_x\0')
    wr_i(u, e + O['classname'], 1)
    return e
def _checkvel(r, u):
    e = _ent(r, u)
    wr_f(u, 0x379A18, r.choice([2000.0, 100.0]))
    v = [r.choice([r.uniform(-3000, 3000), r.uniform(-50, 50), 2000.0, -2000.0]) for _ in range(3)]
    if r.random() < 0.05: v[r.randrange(3)] = NAN
    wr_f(u, e + O['velocity'], *v)
    if r.random() < 0.05: wr_u(u, e + O['origin'] + 4 * r.randrange(3), 0xFF800000)
    return [e]
def _runthink(r, u):
    e = _ent(r, u)
    wr_u(u, ENTITY_IFACE + 8, recorder(u, 1))
    t = r.uniform(0, 100)
    u.mem_write(SV_TIME, struct.pack('<d', t)); u.mem_write(0x6CE0E0, struct.pack('<d', r.choice([0.1, 0.05, 0.0])))
    wr_f(u, e + O['nextthink'], r.choice([0.0, -1.0, t + r.uniform(-1, 1), t + r.uniform(-0.1, 0.1), t, t + 0.1]))
    wr_i(u, e + O['flags'], r.choice([0, 0, 0, 0x40000000]))
    return [e]
CASES = [
    dict(orig=0x0A3B00, new='SV_CheckVelocity', args=_checkvel, orig_regs={'edi': 0}, out=[(ENT + 0x88, 12, 'bytes'), (ENT + 0xA0, 12, 'bytes')], n=400),
    dict(orig=0x0A3BB0, new='SV_RunThink', args=_runthink, orig_regs={'eax': 0}, ret='eax',
         out=[(ENT, 0x10, 'bytes'), (ENT + O['nextthink'], 4, 'bytes'), (GV_TIME, 4, 'bytes'), (LOG, 8, 'bytes')], n=400),
]
