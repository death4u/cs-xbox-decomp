from difftest import SCRATCH
from w1_lib import *
import struct
E = [SCRATCH + 0x400 * i for i in range(8)]
MOD, CN, PL, ARG = SCRATCH + 0x2000, SCRATCH + 0x2200, SCRATCH + 0x2400, SCRATCH + 0x2800
NODES, LEAFS, BPL, WMOD = SCRATCH + 0x3000, SCRATCH + 0x3600, SCRATCH + 0x3E00, SCRATCH + 0x4000
def _size(r):
    return r.choice([r.uniform(0, 8), 8.0, r.uniform(8, 36), 36.0, r.uniform(36, 80)])
def _hullforbsp(r, u):
    brush_model(r, u, MOD, CN, PL)
    ent = edict(r, u, E[0]); wr_i(u, ent + O['modelindex'], 5); wr_u(u, SV_MODELS + 20, MOD)
    mins = [r.uniform(-40, 0) for _ in range(3)]; maxs = [mins[0] + _size(r), mins[1] + 10, mins[2] + _size(r)]
    wr_f(u, ARG, *mins, *maxs)
    return [ent, ARG, ARG + 12, ARG + 0x20]
def _hullforent(r, u):
    a = _hullforbsp(r, u)
    solid = r.choice([2, 3, 4]); wr_i(u, E[0] + O['solid'], solid); wr_i(u, E[0] + O['movetype'], r.choice([7, 13]))
    return a
def _areanode(r, u):
    wr_i(u, NUMAREANODES, 0)
    mn = [r.uniform(-4000, 0) for _ in range(3)]; mx = [mn[0] + r.uniform(1, 8000), mn[1] + r.choice([r.uniform(1, 8000), 0]), mn[2] + 10]
    if r.random() < 0.2: mx[1] = mn[1] + (mx[0] - mn[0])
    wr_f(u, ARG, *mn, *mx)
    return [0, ARG, ARG + 12]
def _touchlinks(r, u):
    nodes = area_tree(r, u)
    brush_model(r, u, MOD, CN, PL); wr_u(u, SV_MODELS + 4, MOD)
    wr_u(u, SV_MODELS + 8, MOD + 0x200); wr_i(u, MOD + 0x244, 3)   # a studio model
    ent = edict(r, u, E[0], origin=[r.uniform(-150, 150) for _ in range(3)], size=[r.uniform(4, 100) for _ in range(3)])
    wr_i(u, ent + O['groupinfo'], r.choice([0, 0, 1, 2, 3]))
    wr_i(u, GROUPOP, r.choice([0, 1, 2]))
    u.mem_write(SV_TIME, struct.pack('<d', r.uniform(0, 1000)))
    wr_u(u, ENTITY_IFACE + 0x10, recorder(u, 2))
    for i in range(1, 8):
        t = edict(r, u, E[i], origin=[r.uniform(-200, 200) for _ in range(3)], size=[r.uniform(100, 400) for _ in range(3)])
        wr_i(u, t + O['solid'], r.choice([1, 1, 1, 2])); wr_i(u, t + O['groupinfo'], r.choice([0, 0, 1, 2, 3]))
        wr_i(u, t + O['modelindex'], r.choice([0, 1, 1, 2]))
        insert_before(u, t + 8, r.choice(nodes) + 0x10)
    if r.random() < 0.3: insert_before(u, ent + 8, nodes[0] + 0x10)
    return [ent, nodes[0]]
def _leafs(r, u):
    bsp_tree(r, u, WMOD, NODES, LEAFS, BPL); wr_u(u, SV_WORLDMODEL, WMOD)
    ent = edict(r, u, E[0], size=[r.uniform(4, 300) for _ in range(3)])
    wr_i(u, ent + 0x14, r.choice([0, 0, 10, 47, 48]))
    wr_i(u, ARG, -1)
    return [ent, NODES, ARG]
def _linkedict(r, u):
    a = _touchlinks(r, u)
    bsp_tree(r, u, WMOD, NODES, LEAFS, BPL); wr_u(u, SV_WORLDMODEL, WMOD)
    ent = E[0]
    wr_u(u, ENTITY_IFACE + 0x24, recorder(u, 1, 1))
    wr_i(u, ent + O['modelindex'], r.choice([0, 1, 1, 2, 7]))
    wr_i(u, ent + O['solid'], r.choice([0, 1, 2, 3, 4])); wr_i(u, ent + O['skin'], r.choice([0, -1, -2]))
    wr_i(u, ent + O['movetype'], r.choice([0, 12]))
    if r.random() < 0.5: wr_u(u, ent + O['aiment'], E[3]); wr_i(u, E[3] + 0x10, 7); wr_i(u, E[3] + 0x14, 3); wr_u(u, E[3] + 0x18, 0x12345678, 0x9ABC)
    wr_u(u, PR_STRINGS, ARG + 0x40); u.mem_write(ARG + 0x40, b'\0*1\0'); wr_i(u, ent + O['model'], r.choice([0, 1]))
    if r.random() < 0.1: wr_u(u, SV_EDICTS, ent)
    if r.random() < 0.1: wr_i(u, ent, 1)
    return [ent, r.choice([0, 1])]
ANODES = (AREANODES, 0x400, 'bytes')
CASES = [
    dict(orig=0x0B7380, new='SV_HullForBsp', args=_hullforbsp, orig_regs={'ebx': 0, 'esi': 3}, out=[(ARG + 0x20, 12, 'f32')], ret='eax', n=300),
    dict(orig=0x0B74B0, new='SV_HullForEntity', args=_hullforent, orig_regs={'ecx': 0, 'edi': 2, 'eax': 3},
         out=[(ARG + 0x20, 12, 'f32'), (0x525768, 0x78, 'f32')], ret='eax', n=300),
    dict(orig=0x0B7590, new='SV_CreateAreaNode', args=_areanode, out=[ANODES, (NUMAREANODES, 4, 'bytes')], ret='eax', n=200),
    dict(orig=0x0B76B0, new='SV_TouchLinks', args=_touchlinks, out=[(LOG, 0x80, 'bytes'), (GV_TIME, 4, 'bytes')], n=400),
    dict(orig=0x0B78A0, new='SV_FindTouchedLeafs', args=_leafs, out=[(E[0] + 0x10, 0x68, 'bytes'), (ARG, 4, 'bytes')], n=400),
    dict(orig=0x0B79C0, new='SV_LinkEdict', args=_linkedict, orig_regs={'esi': 0},
         out=[(E[0], 0x80, 'bytes'), ANODES, (LOG, 0x80, 'bytes'), (0x55203C, 4, 'bytes')], n=400),
]
