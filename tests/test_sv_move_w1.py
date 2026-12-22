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
ENT = SCRATCH + 0x7000
def _movetest(r, u):
    e = _floor_ent(r, u)
    wr_u(u, ENTITY_IFACE + 0x24, recorder(u, 1, 1)); wr_u(u, ENTITY_IFACE + 0x10, recorder(u, 2, 0))
    wr_i(u, e + O['solid'], 3); wr_i(u, e + O['flags'], r.choice([0, 0x400, 0x600, 0x800000]))
    wr_f(u, SCRATCH + 0x7800, r.uniform(-20, 20), r.uniform(-20, 20), r.choice([0.0, 0.0, r.uniform(-10, 10)]))
    return [e, SCRATCH + 0x7800, r.choice([0, 1])]
ENT_OUT = [(ENT + 0x88, 12, 'f32'), (ENT + O['flags'], 4, 'bytes'), (ENT + O['groundentity'], 4, 'bytes'), (ENT + 8, 0x10, 'bytes')]
CASES += [
    dict(orig=0x0A2FF0, new='SV_movetest', args=_movetest, orig_regs={'ebx': 0}, ret='eax', out=ENT_OUT + [(LOG, 0x20, 'bytes')], n=500),
]
def _movestep(r, u):
    a = _movetest(r, u); e = a[0]
    wr_i(u, e + O['flags'], r.choice([0, 0x400, 0x600, 0x800000, 1, 2, 3, 0x401]))
    if r.random() < 0.5: wr_u(u, e + V + 0x190, E[2])
    return a
CASES += [
    dict(orig=0x0A3240, new='SV_movestep', args=_movestep, orig_regs={'ebx': 0}, ret='eax', out=ENT_OUT + [(LOG, 0x20, 'bytes')], n=600),
]
def _stepdir(r, u):
    a = _movestep(r, u)
    return [a[0], f2i(r.choice([0.0, 45.0, 90.0, 135.0, 180.0, 315.0, r.uniform(0, 360)])), f2i(r.uniform(0, 20))]
def _chase(r, u):
    a = _movestep(r, u); e = a[0]
    wr_f(u, e + V + 0xAC, r.choice([0.0, 45.0, 270.0, r.uniform(0, 360), r.uniform(-360, 720)]))
    wr_f(u, SCRATCH + 0x7810, *[r.uniform(-100, 100) for _ in range(3)])
    wr_u(u, ENTITY_IFACE + 0x24, recorder(u, 1, 1))
    return [e, SCRATCH + 0x7810, f2i(r.uniform(1, 20))]
CASES += [
    dict(orig=0x0A3610, new='SV_StepDirection', args=_stepdir, orig_regs={'eax': 0}, ret='eax', out=ENT_OUT + [(LOG, 0x20, 'bytes')], n=400),
    dict(orig=0x0A3680, new='SV_NewChaseDir2', args=_chase, orig_regs={'esi': 0, 'eax': 1},
         out=ENT_OUT + [(LOG, 0x80, 'bytes'), (ENT + V + 0xAC, 4, 'f32')], n=600),
]
def _moveto(r, u):
    a = _chase(r, u)
    wr_i(u, a[0] + O['flags'], r.choice([0, 0x200, 0x600, 0x201, 1, 2, 0x800200]))
    return [a[0], a[1], a[2], r.choice([0, 1])]
CASES += [
    dict(orig=0x0A3A10, new='SV_MoveToOrigin_I', args=_moveto, out=ENT_OUT + [(LOG, 0x80, 'bytes'), (ENT + V + 0xAC, 4, 'f32')], n=500),
]
