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
from test_world_w1 import _world, E, MOD, CN, PL
TR = SCRATCH + 0x7C00
def _impact(r, u):
    e1 = _ent(r, u); e2 = E[2]
    edict(r, u, e2)
    for e in (e1, e2):
        wr_i(u, e + O['flags'], r.choice([0, 0, 0, 0x40000000])); wr_i(u, e + O['groupinfo'], r.choice([0, 0, 1, 2, 3]))
        wr_i(u, e + O['solid'], r.choice([0, 2, 3]))
    wr_i(u, GROUPOP, r.choice([0, 1, 2]))
    wr_u(u, ENTITY_IFACE + 0x10, recorder(u, 2))
    u.mem_write(SV_TIME, struct.pack('<d', r.uniform(0, 100)))
    u.mem_write(TR, struct.pack('<4if3f4fIi', 0, r.choice([0, 1]), 1, 0, r.random(), *[r.uniform(-9, 9) for _ in range(7)], e2, 3))
    return [e1, e2, TR]
def _clipvel(r, u):
    v = [r.choice([r.uniform(-300, 300), 0.05, 0.0]) for _ in range(3)]
    n = [r.uniform(-1, 1) for _ in range(3)]
    if r.random() < 0.3: n = [0.0, 0.0, 1.0]
    if r.random() < 0.3: n[2] = 0.0
    l = math.sqrt(sum(x * x for x in n)) or 1; n = [x / l for x in n]
    if r.random() < 0.2: n = [x for x in v]; l = math.sqrt(sum(x * x for x in n)) or 1; n = [x / l + 1e-4 for x in n]
    wr_f(u, TR, *v, *n)
    return [TR, TR + 12, TR + 24, f2i(r.choice([1.0, 1.5, r.uniform(1, 2)]))]
GT = (0x63B04C, 0x38, 'f32')
def _flymove(r, u):
    _world(r, u)
    x0, h1, h2 = step_world(r, u, MOD, CN, PL)
    e = _ent(r, u)
    sz = [r.uniform(8, 40), r.uniform(8, 40), r.uniform(20, 72)]
    org = [x0 + r.uniform(-60, 60), r.uniform(-50, 50), max(h1, h2) + sz[2] / 2 + r.choice([0.0, 0.1, r.uniform(0, 30)])]
    edict(r, u, e, origin=org, size=sz); wr_i(u, e + O['classname'], 1)
    wr_i(u, e + O['solid'], 3); wr_i(u, e + O['movetype'], r.choice([3, 3, 5, 6, 10]))
    wr_i(u, e + O['flags'], r.choice([0, 0x200, 8, 0x800000, 0x208]))
    wr_f(u, e + V + 0x120, r.choice([1.0, 1.0, 0.5, 0.0]))
    wr_f(u, 0x379A54, r.choice([1.0, 0.0, 0.5]))
    wr_f(u, e + O['velocity'], r.choice([r.uniform(-400, 400), 0.0]), r.choice([r.uniform(-200, 200), 0.0]), r.choice([r.uniform(-400, 100), 0.0]))
    wr_u(u, ENTITY_IFACE + 0x10, recorder(u, 2))
    u.mem_write(TR, b'\xAA' * 0x38)
    return [e, f2i(r.choice([0.1, 0.05, r.uniform(0, 0.6)])), r.choice([0, TR])]
CASES += [
    dict(orig=0x0A3C40, new='SV_Impact', args=_impact, orig_regs={'edi': 0, 'esi': 1, 'ebx': 2}, out=[(LOG, 0x10, 'bytes'), (GV_TIME, 4, 'bytes'), GT], n=300),
    dict(orig=0x0A3CD0, new='ClipVelocity', args=_clipvel, orig_regs={'esi': 0, 'ecx': 1, 'edx': 2}, ret='eax', out=[(TR + 24, 12, 'bytes')], n=500),
    dict(orig=0x0A3DB0, new='SV_FlyMove', args=_flymove, ret='eax',
         out=[(ENT + 0x88, 12, 'bytes'), (ENT + 0xA0, 12, 'bytes'), (ENT + O['flags'], 4, 'bytes'), (ENT + O['groundentity'], 4, 'bytes'),
              (TR, 0x38, 'bytes'), (LOG, 0x40, 'bytes'), GT], n=800),
]
def _gravity(r, u):
    e = _ent(r, u)
    wr_f(u, 0x379A04, r.choice([800.0, 600.0])); wr_f(u, 0x379A18, 2000.0)
    u.mem_write(0x6CE0E0, struct.pack('<d', r.choice([0.1, 0.05, 1 / 60, r.random()])))
    wr_f(u, e + V + 0x11C, r.choice([0.0, 0.0, 1.0, 0.5, r.uniform(-1, 2)]))
    wr_f(u, e + O['velocity'], *[r.uniform(-500, 500) for _ in range(3)])
    wr_f(u, e + O['basevelocity'], *[r.choice([0.0, r.uniform(-300, 300)]) for _ in range(3)])
    return [e]
def _pushent(r, u):
    a = _flymove(r, u); e = a[0]
    wr_u(u, ENTITY_IFACE + 0x24, recorder(u, 1, 1))
    wr_i(u, e + O['movetype'], r.choice([9, 3, 5])); wr_i(u, e + O['solid'], r.choice([0, 1, 2, 3]))
    wr_f(u, SCRATCH + 0x7810, *[r.uniform(-60, 60) for _ in range(3)])
    return [TR, e, SCRATCH + 0x7810]
CASES += [
    dict(orig=0x0A4480, new='SV_AddGravity', args=_gravity, orig_regs={'eax': 0}, out=[(ENT + 0xA0, 12, 'bytes'), (ENT + O['basevelocity'], 12, 'bytes')], n=400),
    dict(orig=0x0A44F0, new='SV_PushEntity', args=_pushent, orig_regs={'ecx': 2},
         out=[(ENT + 0x88, 12, 'bytes'), (ENT + 8, 0x10, 'bytes'), (LOG, 0x40, 'bytes')] + TRACE_OUT(TR) + [GT], n=500),
]
