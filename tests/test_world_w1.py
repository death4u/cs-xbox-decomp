from difftest import SCRATCH
from w1_lib import *
import struct
E = [SCRATCH + 0x400 * i for i in range(8)]
MOD, CN, PL, ARG = SCRATCH + 0x2000, SCRATCH + 0x2200, SCRATCH + 0x2400, SCRATCH + 0x2800
NODES, LEAFS, BPL, WMOD = SCRATCH + 0x3000, SCRATCH + 0x3600, SCRATCH + 0x3E00, SCRATCH + 0x4000
MOD2 = SCRATCH + 0x5000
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
    wr_u(u, SV_MODELS + 8, MOD2); wr_i(u, MOD2 + 0x44, 3)   # a studio model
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
def _linkcontents(r, u):
    nodes = area_tree(r, u)
    brush_model(r, u, MOD, CN, PL); wr_u(u, SV_MODELS + 4, MOD)
    wr_u(u, SV_MODELS + 8, MOD2); wr_i(u, MOD2 + 0x44, 3)
    wr_i(u, GROUPOP, r.choice([0, 1, 2])); wr_i(u, 0x551EC8, r.choice([0, 1, 2, 3]))
    for i in range(1, 8):
        t = edict(r, u, E[i], origin=[r.uniform(-200, 200) for _ in range(3)], size=[r.uniform(100, 400) for _ in range(3)])
        wr_i(u, t + O['solid'], r.choice([0, 0, 0, 2])); wr_i(u, t + O['groupinfo'], r.choice([0, 0, 1, 2, 3]))
        wr_i(u, t + O['modelindex'], r.choice([0, 1, 1, 1, 2])); wr_i(u, t + O['skin'], r.randrange(-20, 0))
        insert_before(u, t + 0x8, r.choice(nodes) + 0x18)
    p = [r.uniform(-200, 200) for _ in range(3)]
    if r.random() < 0.2: p[r.randrange(2)] = 0.0
    wr_f(u, ARG, *p)
    return [nodes[0], ARG]
def _pointcontents(r, u):
    a = _linkcontents(r, u)
    wr_u(u, SV_WORLDMODEL, WMOD); rand_clip_hull(r, u, WMOD + 0xD0, SCRATCH + 0x4800, SCRATCH + 0x4A00)
    cn = SCRATCH + 0x4800   # some current contents
    for i in range(30):
        if r.random() < 0.2: u.mem_write(cn + 8 * i + 4 + 2 * r.randrange(2), struct.pack('<h', r.randrange(-15, -8)))
    return [ARG]
def _clip(r, u, single):
    init_box_hull(u)
    brush_model(r, u, MOD, CN, PL); wr_u(u, SV_MODELS + 4, MOD)
    wr_u(u, SV_MODELS + 8, MOD2); wr_i(u, MOD2 + 0x44, 1)    # a sprite: box hull
    ent = edict(r, u, E[0], size=[r.uniform(10, 200) for _ in range(3)])
    bsp = r.random() < 0.6
    wr_i(u, ent + O['modelindex'], 1 if bsp else 2); wr_i(u, ent + O['solid'], 4 if bsp else r.choice([2, 3]))
    wr_i(u, ent + O['movetype'], 7)
    if r.random() < 0.6: wr_f(u, ent + O['angles'], *[r.choice([0.0, r.uniform(-180, 180)]) for _ in range(3)])
    mins = [-r.choice([0, 2, 16, 32]) for _ in range(3)]; maxs = [-x for x in mins]
    st = [r.uniform(-300, 300) for _ in range(3)]; en = [r.uniform(-300, 300) for _ in range(3)]
    wr_f(u, ARG, *st, *mins, *maxs, *en)
    if single: return [ent, ARG, ARG + 12, ARG + 24, ARG + 36, ARG + 0x40]
    return [ARG + 0x40, ent, ARG, ARG + 12, ARG + 24, ARG + 36]
CASES += [
    dict(orig=0x0B7C00, new='SV_LinkContents', args=_linkcontents, ret='eax', n=400),
    dict(orig=0x0B7DC0, new='SV_PointContents', args=_pointcontents, orig_regs={'eax': 0}, ret='eax', n=400),
    dict(orig=0x0B8240, new='SV_SingleClipMoveToEntity', args=lambda r, u: _clip(r, u, True), orig_regs={'edx': 3, 'ebx': 5},
         out=TRACE_OUT(ARG + 0x40), n=600),
    dict(orig=0x0B8720, new='SV_ClipMoveToEntity', args=lambda r, u: _clip(r, u, False), orig_regs={'edx': 2, 'ecx': 3, 'eax': 5},
         out=TRACE_OUT(ARG + 0x40), n=300),
]
MOD3, CN3, PL3 = SCRATCH + 0x5200, SCRATCH + 0x5400, SCRATCH + 0x5600
CLIP = SCRATCH + 0x6000
def _world(r, u):
    """sv.edicts[0] = a brush world (model 1), ents 1..7 in an area tree (brush model 3, sprites 2)"""
    init_box_hull(u)
    nodes = area_tree(r, u)
    brush_model(r, u, MOD, CN, PL); wr_u(u, SV_MODELS + 4, MOD)
    brush_model(r, u, MOD3, CN3, PL3); wr_u(u, SV_MODELS + 12, MOD3)
    wr_u(u, SV_MODELS + 8, MOD2); wr_i(u, MOD2 + 0x44, 1)
    w = edict(r, u, E[0], origin=[0, 0, 0], size=[0, 0, 0])
    wr_i(u, w + O['modelindex'], 1); wr_i(u, w + O['solid'], 4); wr_i(u, w + O['movetype'], 7)
    wr_u(u, SV_EDICTS, w)
    if r.random() < 0.6:   # an open world, so the traces reach the entities
        u.mem_write(SCRATCH + 0x5F00, struct.pack('<ihh', 0, -1, -1))
        for h in range(4): wr_u(u, MOD + 0xD0 + 0x28 * h, SCRATCH + 0x5F00); wr_i(u, MOD + 0xD0 + 0x28 * h + 8, 0, 0)
    wr_i(u, GROUPOP, r.choice([0, 1, 2]))
    if r.random() < 0.2: u.mem_write(STUBS + 0x80, b'\xB8' + struct.pack('<i', r.choice([0, 1])) + b'\xC3'); wr_u(u, 0x5EF4C8, STUBS + 0x80)
    for i in range(1, 8):
        t = edict(r, u, E[i], origin=[r.uniform(-200, 200) for _ in range(3)], size=[r.uniform(10, 120) for _ in range(3)])
        bsp = r.random() < 0.4
        wr_i(u, t + O['modelindex'], 3 if bsp else 2)
        wr_i(u, t + O['solid'], 4 if bsp else r.choice([0, 2, 2, 3]))
        wr_i(u, t + O['movetype'], r.choice([7, 13]) if bsp else r.choice([0, 13]))
        if bsp and r.random() < 0.5: wr_f(u, t + O['angles'], *[r.choice([0.0, r.uniform(-180, 180)]) for _ in range(3)])
        wr_i(u, t + O['flags'], r.choice([0, 0, 0x20, 0x800000, 0x2000000, 0x2800020]))
        wr_i(u, t + V + 0x148, r.choice([0, 0, 0, 2]))   # rendermode
        wr_i(u, t + O['groupinfo'], r.choice([0, 0, 0, 1, 2]))
        if r.random() < 0.1: wr_f(u, t + O['size'], 0.0)
        else: wr_f(u, t + O['size'], 1.0)
        if r.random() < 0.15: wr_u(u, t + O['owner'], E[r.randrange(1, 8)])
        insert_before(u, t + 8, r.choice(nodes) + 0x18)
    return nodes
def _vecs(r, u, at):
    s = r.choice([0, 2, 16, 32]); mins = [-s] * 3; maxs = [s] * 3
    if r.random() < 0.3: maxs[2] = 2 * s
    st = [r.uniform(-250, 250) for _ in range(3)]; en = [r.uniform(-250, 250) for _ in range(3)]
    if r.random() < 0.2: en = list(st)
    wr_f(u, at, *st, *mins, *maxs, *en)
    return at, at + 12, at + 24, at + 36
def _cliptolinks(r, u, which):
    nodes = _world(r, u)
    st, mn, mx, en = _vecs(r, u, ARG)
    u.mem_write(CLIP, b'\0' * 0x84)
    f = lambda a: struct.unpack('<3f', bytes(u.mem_read(a, 12)))
    for i in range(3):
        a, b = f(st)[i], f(en)[i]
        wr_f(u, CLIP + 4 * i, min(a, b) + f(mn)[i] - 1); wr_f(u, CLIP + 12 + 4 * i, max(a, b) + f(mx)[i] + 1)
    wr_u(u, CLIP + 0x18, mn, mx); wr_f(u, CLIP + 0x20, *f(mn), *f(mx)) if r.random() < 0.5 else wr_f(u, CLIP + 0x20, -15, -15, -15, 15, 15, 15)
    wr_u(u, CLIP + 0x38, st, en)
    wr_i(u, CLIP + 0x40, r.choice([0, 0, 0, 1])); wr_i(u, CLIP + 0x44, r.choice([0, 0, 1]))
    wr_f(u, CLIP + 0x50, r.choice([1.0, 1.0, 0.5])); wr_f(u, CLIP + 0x54, *f(en))
    u.mem_write(CLIP + 0x78, struct.pack('<hh', r.choice([0, 0, 1, 2]), r.choice([0, 0, 1])))
    wr_u(u, CLIP + 0x7C, r.choice([0, E[1], E[2]])); wr_i(u, CLIP + 0x80, r.choice([0, 1]))
    return [nodes[0], CLIP]
def _move(r, u, kind):
    _world(r, u)
    st, mn, mx, en = _vecs(r, u, ARG)
    t = r.choice([0, 0, 1, 2, 0x100, 0x101])
    a = [ARG + 0x40, st, mn, mx, en, t, r.choice([0, E[1], E[3]])]
    if kind == 'move': a.append(r.choice([0, 1]))
    return a
def _testpos(r, u):
    _world(r, u)
    e = E[r.randrange(1, 8)]
    return [e]
CLIP_OUT = [(CLIP, 0x18, 'f32'), (CLIP + 0x40, 0x10, 'bytes'), (CLIP + 0x50, 0x20, 'f32'), (CLIP + 0x70, 8, 'bytes')]
CASES += [
    dict(orig=0x0B8760, new='SV_ClipToLinks', args=lambda r, u: _cliptolinks(r, u, 0), out=CLIP_OUT, n=500),
    dict(orig=0x0B8A40, new='SV_ClipToWorldbrush', args=lambda r, u: _cliptolinks(r, u, 1), out=CLIP_OUT, n=400),
    dict(orig=0x0B8BF0, new='SV_MoveBounds', args=lambda r, u: list(_vecs(r, u, ARG)) + [ARG + 0x40, ARG + 0x50],
         orig_regs={'ebx': 2, 'ecx': 3, 'edi': 4, 'esi': 5}, out=[(ARG + 0x40, 0x1C, 'f32')], n=300),
    dict(orig=0x0B8CC0, new='SV_MoveNoEnts', args=lambda r, u: _move(r, u, 'noents'), orig_regs={'edx': 4},
         out=TRACE_OUT(ARG + 0x40) + [(0x63B074, 4, 'bytes')], n=400),
    dict(orig=0x0B8EF0, new='SV_Move', args=lambda r, u: _move(r, u, 'move'), orig_regs={'edx': 4},
         out=TRACE_OUT(ARG + 0x40) + [(0x63B074, 4, 'bytes')], n=600),
    dict(orig=0x0B7E10, new='SV_TestEntityPosition', args=_testpos, orig_regs={'eax': 0}, ret='eax',
         out=[(0x63B04C, 0x38, 'f32')], n=400),
    # p4: the reentrant SV_Move_r (bot vision traces on the job workers) against the original SV_Move: as the serial
    # path runs it, and as a worker runs it (giving up on studio hulls / ShouldCollide, then the real SV_Move)
    dict(orig=0x0B8EF0, new='SV_Move_r_test', args=lambda r, u: _move(r, u, 'move'), orig_regs={'edx': 4},
         out=TRACE_OUT(ARG + 0x40) + [(0x63B074, 4, 'bytes')], n=600),
    dict(orig=0x0B8EF0, new='SV_Move_r_worker_test', args=lambda r, u: _move(r, u, 'move'), orig_regs={'edx': 4},
         out=TRACE_OUT(ARG + 0x40) + [(0x63B074, 4, 'bytes')], n=600),
]
