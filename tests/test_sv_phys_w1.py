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
EDB = SCRATCH + 0x8000
ED = [EDB + 0x318 * i for i in range(8)]
MOVED_FROM, MOVED_EDICT = SCRATCH + 0xA000, SCRATCH + 0xA400
PMOD, PCN, PPL, SMOD = SCRATCH + 0x5200, SCRATCH + 0x5400, SCRATCH + 0x5600, SCRATCH + 0x5000
def _pushworld(r, u):
    init_box_hull(u)
    nodes = area_tree(r, u)
    box_model(u, MOD, CN, PL, [-1000, -1000, -1000], [1000, 1000, -200])   # a floor far below
    wr_u(u, SV_MODELS + 4, MOD)
    bx = [r.uniform(16, 64), r.uniform(16, 64), r.uniform(4, 16)]
    box_model(u, PMOD, PCN, PPL, [-x for x in bx], bx); wr_u(u, SV_MODELS + 12, PMOD)
    u.mem_write(SMOD, b'\0' * 0x170); wr_i(u, SMOD + 0x44, 1); wr_u(u, SV_MODELS + 8, SMOD)
    w = edict(r, u, ED[0], origin=[0, 0, 0], size=[0, 0, 0])
    wr_i(u, w + O['modelindex'], 1); wr_i(u, w + O['solid'], 4); wr_i(u, w + O['movetype'], 7)
    wr_u(u, SV_EDICTS, w); wr_i(u, 0x62B418, 7)
    bsp_tree(r, u, SCRATCH + 0x4000, SCRATCH + 0x3000, SCRATCH + 0x3600, SCRATCH + 0x3E00); wr_u(u, SV_WORLDMODEL, SCRATCH + 0x4000)
    p = edict(r, u, ED[1], origin=[0, 0, 0], size=[2 * x for x in bx])
    wr_i(u, p + O['modelindex'], 3); wr_i(u, p + O['solid'], r.choice([4, 4, 4, 0])); wr_i(u, p + O['movetype'], 7)
    wr_f(u, p + O['velocity'], *[r.choice([0.0, r.uniform(-200, 200)]) for _ in range(3)])
    wr_f(u, p + O['ltime'], r.uniform(0, 10))
    insert_before(u, p + 8, nodes[0] + 0x18)
    for i in range(2, 7):
        s = [r.uniform(8, 32), r.uniform(8, 32), r.uniform(8, 72)]
        where = r.random()
        if where < 0.4: o = [r.uniform(-bx[0], bx[0]), r.uniform(-bx[1], bx[1]), bx[2] + s[2] / 2 + r.choice([0.0, 0.5, 2.0])]
        elif where < 0.7: o = [r.choice([-1, 1]) * (bx[0] + s[0] / 2 + r.uniform(-2, 6)), r.uniform(-bx[1], bx[1]), r.uniform(-10, 10)]
        else: o = [r.uniform(-200, 200), r.uniform(-200, 200), r.uniform(-100, 100)]
        e = edict(r, u, ED[i], origin=o, size=s)
        sol = r.choice([3, 3, 2, 0, 1])
        wr_i(u, e + O['modelindex'], 2); wr_i(u, e + O['solid'], sol)
        wr_i(u, e + O['movetype'], r.choice([3, 4, 5, 6, 0, 7, 12, 8]))
        if r.random() < 0.4: wr_i(u, e + O['flags'], 0x200); wr_u(u, e + O['groundentity'], p)
        if r.random() < 0.1: wr_f(u, e + O['maxs'], *struct.unpack('<f', bytes(u.mem_read(e + O['mins'], 4))))
        if r.random() < 0.05: wr_i(u, e, 1)
        if r.choice([1, 1, 1, 0]): insert_before(u, e + 8, nodes[0] + (0x10 if sol == 1 else 0x18))
    wr_u(u, 0x5EF7AC, MOVED_FROM); wr_u(u, 0x5EF7A8, MOVED_EDICT)
    wr_u(u, ENTITY_IFACE + 0x24, recorder(u, 1, 1)); wr_u(u, ENTITY_IFACE + 0x10, recorder(u, 2, 0)); wr_u(u, ENTITY_IFACE + 0x14, recorder(u, 2, 2))
    u.mem_write(SV_TIME, struct.pack('<d', r.uniform(0, 100)))
    return p
def _pushmove(r, u):
    p = _pushworld(r, u)
    return [p, f2i(r.choice([0.1, 0.05, r.uniform(0, 1)]))]
EDICTS_OUT = [(EDB, 0x318 * 7, 'bytes'), (LOG, 0x100, 'bytes')]
CASES += [
    dict(orig=0x0A4600, new='SV_PushMove', args=_pushmove, orig_regs={'eax': 0}, out=EDICTS_OUT, n=500),
]
def _pushrot(r, u):
    p = _pushworld(r, u)
    wr_f(u, p + O['avelocity'], *[r.choice([0.0, 0.0, r.uniform(-90, 90)]) for _ in range(3)])
    wr_f(u, p + O['angles'], *[r.choice([0.0, r.uniform(-180, 180)]) for _ in range(3)])
    wr_i(u, 0x62B41C, 900)
    for i in range(2, 7):
        if r.random() < 0.3: wr_i(u, ED[i] + O['flags'], r.choice([8, 0x208]))
        if r.random() < 0.2: wr_i(u, ED[i] + O['movetype'], 13)
    return [p, f2i(r.choice([0.1, 0.05, r.uniform(0, 1)]))]
CASES += [
    dict(orig=0x0A4A30, new='SV_PushRotate', args=_pushrot, ret='eax', out=EDICTS_OUT, n=500),
]
def _pusher(r, u):
    a = _pushrot(r, u); p = a[0]
    if r.random() < 0.3: wr_f(u, p + O['velocity'], 0.0, 0.0, 0.0)
    lt = r.uniform(0, 10); wr_f(u, p + O['ltime'], lt)
    u.mem_write(0x6CE0E0, struct.pack('<d', r.choice([0.1, 0.05])))
    wr_f(u, p + O['nextthink'], r.choice([0.0, lt - 0.05, lt + 0.03, lt + 0.2, lt]))
    wr_i(u, p + O['flags'], r.choice([0, 0x200000]))
    wr_u(u, ENTITY_IFACE + 8, recorder(u, 1, 3))
    return [p]
CASES += [
    dict(orig=0x0A50A0, new='SV_Physics_Pusher', args=_pusher, orig_regs={'esi': 0}, out=EDICTS_OUT + [(GV_TIME, 4, 'bytes')], n=500),
]
from test_world_w1 import _linkcontents
WOUT = SCRATCH + 0x7E00
def _waterent(r, u):
    nodes = _world(r, u)
    hf, hw = water_world(r, u, MOD, CN, PL, r.choice([-3, -3, -4, -5, -9, -12]))
    wr_u(u, SV_WORLDMODEL, MOD)
    if r.random() < 0.4:   # a SOLID_NOT brush (func_water / current) over the area
        t = E[3]
        u.mem_write(t + 8, struct.pack('<II', 0, 0)) if False else None
        wr_i(u, t + O['solid'], 0); wr_i(u, t + O['skin'], r.choice([-3, -9, -10, -11, -13, -14])); wr_i(u, t + O['groupinfo'], 0)
        wr_f(u, t + O['absmin'], -500, -500, -500); wr_f(u, t + O['absmax'], 500, 500, 500)
    e = _ent(r, u)
    s = [r.uniform(8, 40), r.uniform(8, 40), r.uniform(0, 72) if r.random() < 0.9 else 0.0]
    edict(r, u, e, origin=[r.uniform(-50, 50), r.uniform(-50, 50), r.uniform(hf + s[2] / 2, hw + s[2])], size=s)
    wr_f(u, e + V + 0x174, 0, 0, r.uniform(0, 30))
    wr_f(u, e + O['basevelocity'], *[r.uniform(-50, 50) for _ in range(3)])
    wr_i(u, e + O['groupinfo'], r.choice([0, 0, 1]))
    return e
def _submerged(r, u):
    e = _waterent(r, u)
    wr_i(u, e + V + 0x1C0, r.choice([0, 1, 2, 3, 3, 4]))
    st0_tramp(u, 0x0A54B0, WOUT)
    return [e, WOUT]
def _rwl(r, u):
    e = _waterent(r, u)
    st0_tramp(u, 0x0A5430, WOUT)
    wr_f(u, WOUT + 0x20, r.uniform(-50, 50), r.uniform(-50, 50), r.uniform(-60, 60))
    return [WOUT + 0x20, f2i(r.uniform(-40, 40)), f2i(r.uniform(-40, 40)), r.choice([0, 0, 3, 5, 6]), WOUT]
CASES += [
    dict(orig=0x0A5250, new='SV_CheckWater', args=lambda r, u: [_waterent(r, u)], orig_regs={'esi': 0}, ret='eax',
         out=[(ENT + V + 0x1C0, 8, 'bytes'), (ENT + O['basevelocity'], 12, 'bytes'), (0x551EC8, 4, 'bytes')], n=500),
    dict(orig=TRAMP, new='t_SV_RecursiveWaterLevel', args=_rwl, out=[(WOUT, 10, 'bytes')], n=400),
    dict(orig=TRAMP, new='t_SV_Submerged', args=_submerged, orig_regs={'esi': 0}, out=[(WOUT, 10, 'bytes'), (0x551EC8, 4, 'bytes')], n=500),
]
def _follow(r, u):
    a = _pusher(r, u)
    e = ED[2]
    wr_f(u, e + O['nextthink'], r.choice([0.0, 0.0, 1.0]))
    u.mem_write(SV_TIME, struct.pack('<d', 5.0))
    wr_u(u, e + O['aiment'], r.choice([0, ED[3], ED[1]]))
    wr_f(u, e + V + 0x74, *[r.uniform(-10, 10) for _ in range(3)])
    wr_f(u, e + O['avelocity'], *[r.uniform(-100, 100) for _ in range(3)])
    wr_f(u, e + O['velocity'], *[r.uniform(-100, 100) for _ in range(3)])
    wr_i(u, e + O['flags'], r.choice([0, 0, 0x40000000]))
    return [e]
CASES += [
    dict(orig=0x0A55B0, new='SV_Physics_Follow', args=_follow, orig_regs={'eax': 0}, out=EDICTS_OUT + [(GV_TIME, 4, 'bytes')], n=300),
    dict(orig=0x0A5640, new='SV_Physics_Noclip', args=_follow, orig_regs={'eax': 0}, out=EDICTS_OUT + [(GV_TIME, 4, 'bytes')], n=300),
]
def _wtrans(r, u):
    e = _waterent(r, u)
    wr_i(u, e + V + 0x1C4, r.choice([0, -1, -1, -3, -4]))
    wr_f(u, e + O['velocity'], *[r.uniform(-300, 300) for _ in range(3)])
    return [e]
CASES += [
    dict(orig=0x0A56E0, new='SV_CheckWaterTransition', args=_wtrans, orig_regs={'eax': 0},
         out=[(ENT + V + 0x1C0, 8, 'bytes'), (ENT + 0xA0, 12, 'bytes'), (0x551EC8, 4, 'bytes')], n=400),
]
def _toss(r, u):
    a = _flymove(r, u); e = a[0]
    if r.random() < 0.3: water_world(r, u, MOD, CN, PL, -3)
    wr_u(u, SV_WORLDMODEL, MOD)
    wr_i(u, e + O['movetype'], r.choice([5, 6, 9, 10, 10, 11]))
    wr_f(u, e + O['nextthink'], 0.0)
    wr_f(u, 0x379A04, 800.0); wr_f(u, 0x379A18, 2000.0)
    u.mem_write(0x6CE0E0, struct.pack('<d', r.choice([0.1, 0.05, 1 / 30])))
    if r.random() < 0.5: wr_f(u, e + O['basevelocity'], *[r.choice([0.0, r.uniform(-100, 100)]) for _ in range(3)])
    else: wr_f(u, e + O['basevelocity'], 0.0, 0.0, 0.0)
    if r.random() < 0.2: wr_f(u, e + O['velocity'], 0.0, 0.0, 0.0)
    wr_f(u, e + O['avelocity'], *[r.choice([0.0, r.uniform(-100, 100)]) for _ in range(3)])
    wr_u(u, e + O['groundentity'], r.choice([0, E[0], E[2]]))
    wr_i(u, e + V + 0x1C4, r.choice([0, -1, -3]))
    wr_u(u, ENTITY_IFACE + 0x24, recorder(u, 1, 1))
    return [e]
TOSS_OUT = [(ENT, 0x2D0, 'bytes'), (LOG, 0x80, 'bytes'), (0x551EC8, 4, 'bytes')]
CASES += [
    dict(orig=0x0A58F0, new='SV_Physics_Toss', args=_toss, orig_regs={'ebx': 0}, out=TOSS_OUT, n=800),
]
def _watermove(r, u):
    e = _waterent(r, u)
    t = r.uniform(1, 100); u.mem_write(SV_TIME, struct.pack('<d', t))
    u.mem_write(0x6CE0E0, struct.pack('<d', r.choice([0.1, 0.05])))
    wr_i(u, e + O['movetype'], r.choice([3, 3, 4, 8]))
    wr_f(u, e + V + 0x160, r.choice([100.0, 1.0, 0.0, -1.0]))       # health
    wr_i(u, e + V + 0x170, r.choice([0, 0, 2]))                       # deadflag
    wr_i(u, e + V + 0x1C0, r.choice([0, 1, 2, 3])); wr_i(u, e + V + 0x1C4, r.choice([-1, -3, -4, -5]))
    wr_i(u, e + O['flags'], r.choice([0, 0x10, 2, 0x12, 0x40, 0x20000, 0x40000, 0x80000, 0x800, 0x810]))
    for off in (0x1E0, 0x1E4, 0x1FC, 0x200, 0x204):                   # dmg, dmgtime, air/pain/radsuit_finished
        wr_f(u, e + V + off, r.choice([0.0, t - 1, t + 1, 14.0, r.uniform(0, 20)]))
    wr_f(u, e + O['velocity'], *[r.uniform(-300, 300) for _ in range(3)])
    return [e]
CASES += [
    dict(orig=0x0A5D00, new='SV_WaterMove', args=_watermove, orig_regs={'eax': 0}, out=[(ENT, 0x2D0, 'bytes')], n=600),
]
def _step(r, u):
    e = _watermove(r, u)[0]
    if r.random() < 0.5: step_world(r, u, MOD, CN, PL)
    wr_f(u, 0x379A04, 800.0); wr_f(u, 0x379A18, 2000.0); wr_f(u, 0x379A2C, 18.0)
    wr_f(u, 0x3799DC, 4.0); wr_f(u, 0x3799F0, 100.0)
    wr_i(u, e + O['movetype'], 4); wr_i(u, e + O['solid'], 3)
    wr_i(u, e + O['flags'], r.choice([0, 0x200, 0x200, 1, 2, 0x8000, 0x8200, 0x210, 0x800000]))
    wr_i(u, e + O['skin'], r.choice([0, 10, -5]))
    wr_f(u, e + V + 0x120, r.choice([1.0, 0.5]))
    wr_f(u, e + O['nextthink'], 0.0)
    if r.random() < 0.3: wr_f(u, e + O['velocity'], 0.0, 0.0, 0.0)
    if r.random() < 0.5: wr_f(u, e + O['basevelocity'], 0.0, 0.0, 0.0)
    wr_f(u, GV_TIME + 8, r.choice([0.0, 1.0]))
    wr_u(u, ENTITY_IFACE + 0x24, recorder(u, 1, 1)); wr_u(u, ENTITY_IFACE + 0x10, recorder(u, 2, 0))
    return [e]
CASES += [
    dict(orig=0x0A6060, new='SV_Physics_Step', args=_step, out=TOSS_OUT, n=800),
]
def _physics(r, u):
    p = _pushworld(r, u)
    water_world(r, u, MOD, CN, PL, -3) if r.random() < 0.3 else step_world(r, u, MOD, CN, PL)
    u.mem_write(SCRATCH + 0x4000 + 0xD0, bytes(u.mem_read(MOD + 0xD0, 0xA0)))   # same hulls in sv.worldmodel (which keeps its BSP tree)
    wr_f(u, 0x379A04, 800.0); wr_f(u, 0x379A18, 2000.0); wr_f(u, 0x379A2C, 18.0); wr_f(u, 0x3799DC, 4.0); wr_f(u, 0x3799F0, 100.0)
    u.mem_write(0x6CE0E0, struct.pack('<d', 0.1)); u.mem_write(SV_TIME, struct.pack('<d', 5.0))
    wr_u(u, PR_STRINGS, SCRATCH + 0x7F00); u.mem_write(SCRATCH + 0x7F00, b'\0x\0')
    wr_u(u, ENTITY_IFACE + 0x64, recorder(u, 0, 4)); wr_u(u, ENTITY_IFACE + 8, recorder(u, 1, 3))
    wr_i(u, 0x636CE8, r.choice([0, 1, 2]))
    wr_f(u, GV_TIME + 8, r.choice([0.0, 0.0, 2.0]))
    wr_f(u, p + O['velocity'], *[r.choice([0.0, r.uniform(-50, 50)]) for _ in range(3)])
    for i in range(2, 7):
        e = ED[i]
        mt = r.choice([0, 4, 5, 6, 8, 9, 10, 11, 12, 13, 7])
        wr_i(u, e + O['movetype'], mt)
        if mt == 7: wr_i(u, e + O['solid'], 0)
        if mt == 12: wr_u(u, e + O['aiment'], r.choice([0, p]))
        wr_f(u, e + O['nextthink'], r.choice([0.0, 0.0, 5.05]))
        wr_f(u, e + O['velocity'], *[r.choice([0.0, r.uniform(-100, 100)]) for _ in range(3)])
        wr_f(u, e + O['basevelocity'], *[r.choice([0.0, r.uniform(-50, 50)]) for _ in range(3)])
        fl = r.choice([0, 0x200, 0x400000, 0x400200, 0x40000000])
        wr_i(u, e + O['flags'], fl)
        if fl & 0x200 and r.random() < 0.5: wr_u(u, e + O['groundentity'], p)
        wr_f(u, e + V + 0x160, 100.0)
    if r.random() < 0.5:
        wr_i(u, p + O['flags'], 4); wr_f(u, p + V + 0x1F8, r.uniform(0, 200)); wr_f(u, p + V + 0x44, 1.0, 0.0, 0.0)
    return []
CASES += [
    dict(orig=0x0A6470, new='SV_Physics', args=_physics, out=EDICTS_OUT + [(GV_TIME, 0x10, 'bytes')], n=400),
]
def _tracetoss(r, u):
    p = _pushworld(r, u)
    step_world(r, u, MOD, CN, PL)
    u.mem_write(SCRATCH + 0x4000 + 0xD0, bytes(u.mem_read(MOD + 0xD0, 0xA0)))
    wr_f(u, 0x379A04, 800.0); wr_f(u, 0x379A18, 2000.0)
    u.mem_write(0x6CE0E0, struct.pack('<d', 0.1))
    e = ED[r.randrange(2, 7)]
    wr_f(u, e + O['velocity'], *[r.uniform(-300, 300) for _ in range(3)])
    wr_f(u, e + O['avelocity'], *[r.uniform(-300, 300) for _ in range(3)])
    wr_f(u, e + V + 0x11C, r.choice([0.0, 1.0, 0.5]))
    return [TR, e, 0]   # (an ignore entity the toss keeps hitting loops forever, in the original too)
CASES += [
    dict(orig=0x0A6700, new='SV_Trace_Toss', args=_tracetoss, orig_regs={'ecx': 1, 'ebx': 2}, out=TRACE_OUT(TR) + [(0x6CE0E0, 8, 'bytes'), (0x63B074, 4, 'bytes')], n=300),
]
