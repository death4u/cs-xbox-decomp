"""test_svmove_real_p4.py (p4, round 3): the server's collision with entities on a real map (REALMAP, default de_aztec),
original vs C bit for bit. The map is loaded once by the original; then the server world is built from it: sv.worldmodel
and sv.models (the world and its "*N" brush models), the area nodes (SV_CreateAreaNode, the original, over the world's
bounds), sv.edicts: edict 0 the world, every brush entity of the entity lump (its origin and angles, SOLID_BSP, linked
with the original SV_LinkEdict), and player-sized SLIDEBOX edicts at the spawn points. Inputs from
test_geom_real_p4.World. Functions: SV_Move (point and player hulls, the trace types, pass-edicts), SV_MoveNoEnts,
SV_TestEntityPosition, SV_PointContents."""
import struct, random, re, os
from w10env import *
import test_lightcache_real_p4 as LC
import test_model_real_p4 as R
import test_geom_real_p4 as G
import realmap_p4 as M
from difftest import REG
from w1_lib import O, V, EDICT_SIZE, SV_MODELS, SV_WORLDMODEL, SV_EDICTS, PR_STRINGS, NUMAREANODES, ENTITY_IFACE, init_box_hull, wr_f, wr_i, wr_u
G_MOD_KNOWN, G_MOD_NUMKNOWN = 0x6E88E0, 0x551984
EDICTS = 0x20600000; STR = 0x205F0000; SPRITE = 0x205E0000; STUB = 0x205D0000
ARG = SCRATCH + 0x2800; OUTT = ARG + 0x40
def build(m, w):
    u = m.u; M.map_big(u)
    init_box_hull(u)
    u.mem_write(STUB, b'\xc3')
    for k in range(0, 0x100, 4): wr_u(u, ENTITY_IFACE + k, STUB)       # the game DLL's functions: empty
    wr_u(u, 0x5EF4C8, 0)                                                # no pfnShouldCollide
    wr_u(u, SV_WORLDMODEL, MOD)
    u.mem_write(SPRITE, b'\0' * 0x188); wr_i(u, SPRITE + 0x44, 1)
    models = [0, MOD]; names = {}
    for k in range(struct.unpack('<i', u.mem_read(G_MOD_NUMKNOWN, 4))[0]):
        a = G_MOD_KNOWN + 0x188 * k; nm = bytes(u.mem_read(a, 8)).split(b'\0')[0]
        if nm.startswith(b'*'): names[nm.decode()] = a
    sub = {}
    for nm in sorted(names, key=lambda s: int(s[1:])): sub[nm] = len(models); models.append(names[nm])
    spr = len(models); models.append(SPRITE)
    for i, a in enumerate(models): wr_u(u, SV_MODELS + 4 * i, a)
    # strings: "" at 0, then "*N"
    s = b'\0'; soff = {}
    for nm in sub: soff[nm] = len(s); s += nm.encode() + b'\0'
    u.mem_write(STR, s); wr_u(u, PR_STRINGS, STR)
    # area nodes over the world's bounds
    wr_i(u, NUMAREANODES, 0)
    mins, maxs = rd3(u, MOD + 0x54), rd3(u, MOD + 0x60)
    wr_f(u, ARG, *mins, *maxs); m.call(0x0B7590, [0, ARG, ARG + 12])
    ents = [dict(re.findall(r'"([^"]*)"\s*"([^"]*)"', b)) for b in R.lump_of(0).decode('latin1').split('}')]
    n = 0
    def edict(origin=(0, 0, 0), mins=(0, 0, 0), maxs=(0, 0, 0), modelindex=0, solid=0, movetype=0, angles=(0, 0, 0), model=0, skin=0):
        nonlocal n
        a = EDICTS + EDICT_SIZE * n; n += 1
        u.mem_write(a, b'\0' * EDICT_SIZE)
        wr_f(u, a + O['origin'], *origin); wr_f(u, a + O['mins'], *mins); wr_f(u, a + O['maxs'], *maxs)
        wr_f(u, a + O['absmin'], *[origin[i] + mins[i] - 1 for i in range(3)]); wr_f(u, a + O['absmax'], *[origin[i] + maxs[i] + 1 for i in range(3)])
        wr_f(u, a + O['size'], *[maxs[i] - mins[i] for i in range(3)])
        wr_i(u, a + O['modelindex'], modelindex); wr_i(u, a + O['solid'], solid); wr_i(u, a + O['movetype'], movetype)
        wr_f(u, a + O['angles'], *angles); wr_i(u, a + O['model'], model); wr_i(u, a + O['skin'], skin)
        return a
    world = edict(modelindex=1, solid=4, movetype=7); wr_u(u, SV_EDICTS, world)
    linked = []
    for e in ents:
        mdl = e.get('model', '')
        if mdl in sub:
            org = tuple(float(x) for x in e['origin'].split()) if 'origin' in e else (0.0, 0.0, 0.0)
            ang = tuple(float(x) for x in e['angles'].split()) if 'angles' in e else (0.0, 0.0, 0.0)
            mm = names[mdl]
            cls = e.get('classname', '')
            solid = 0 if cls.startswith('func_water') or cls.startswith('func_illusionary') or cls.startswith('trigger') else 4
            skin = int(e.get('skin', '0')) if solid == 0 else 0           # func_water: its contents (-3 water)
            linked.append(edict(org, rd3(u, mm + 0x54), rd3(u, mm + 0x60), sub[mdl], solid, 7, ang, soff[mdl], skin))
    # (p4 round 4) every map also gets a contents-carrying entity: the first brush entity's model once more, as a
    # func_water (SOLID_NOT, skin CONTENTS_WATER) at its own place (de_piranesi has a real one)
    if sub:
        nm = sorted(sub, key=lambda x: int(x[1:]))[0]; mm = names[nm]
        linked.append(edict((0.0, 0.0, 0.0), rd3(u, mm + 0x54), rd3(u, mm + 0x60), sub[nm], 0, 7, (0, 0, 0), soff[nm], -3))
    for o in w.org[:40]:
        linked.append(edict(tuple(o), (-16, -16, -36), (16, 16, 36), spr, 3, 3))
    for a in linked: m.call(0x0B79C0, [0], {REG['esi']: a})          # SV_LinkEdict (the original)
    return n, linked
def rd3(u, a): return struct.unpack('<3f', u.mem_read(a, 12))
HULLS = [((0, 0, 0), (0, 0, 0)), ((-16, -16, -36), (16, 16, 36)), ((-32, -32, -32), (32, 32, 32)), ((-16, -16, -18), (16, 16, 18))]
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    LC.loaded(m); u = m.u; w = G.World(u)
    n, linked = build(m, w); r = random.Random(13)
    print('  %d edicts (world, brush entities, player boxes)' % n)
    from inscount import InsCount
    ic = InsCount(u); N = int(os.environ.get('REALSWEEP_N', c.get('ncase', 1200))); total = 0
    snap = bytes(u.mem_read(EDICTS, EDICT_SIZE * n))
    def compare(name, setup, sides, reads, n=N):
        nonlocal total
        bad = 0; cost = {'orig': 0, 'new': 0}; first = None
        for i in range(n):
            st = setup(r); res = {}
            for which in ('orig', 'new'):
                st['pre']()
                ic.start(); eax = sides[which](st); cost[which] += ic.stop()
                res[which] = (eax, b''.join(bytes(u.mem_read(a, k)) for a, k in reads))
            if res['orig'] != res['new']:
                bad += 1
                if first is None: first = (st.get('desc'), res['orig'], res['new'])
        total += bad
        print('  %-26s %5d cases  %4d differ  insns/call orig %6.0f  C %6.0f' % (name, n, bad, cost['orig'] / n, cost['new'] / n))
        if first: print('    first: %s\n      orig %s %s\n      C    %s %s' % (first[0], first[1][0], first[1][1].hex(), first[2][0], first[2][1].hex()))
    def s_move(r):
        a, b = w.ray(r); h = r.choice([0, 0, 1, 1, 2, 3]); mn, mx = HULLS[h]
        t = r.choice([0, 0, 1, 2, 0x100, 0x101]); p = r.choice([0, 0, linked[r.randrange(len(linked))]])
        mc = r.choice([0, 1])
        def pre():
            wr_f(u, ARG, *a, *mn, *mx, *b); u.mem_write(OUTT, b'\xcc' * 0x38); u.mem_write(0x63B074, b'\0' * 4)
        return {'desc': (h, t, a, b), 'pre': pre, 't': t, 'p': p, 'mc': mc}
    compare('SV_Move', s_move, {'orig': lambda s: m.call(0x0B8EF0, [OUTT, ARG, ARG + 12, ARG + 24, s['t'], s['p'], s['mc']], {REG['edx']: ARG + 36}),
                                'new': lambda s: m.call(m.sym['SV_Move'], [OUTT, ARG, ARG + 12, ARG + 24, ARG + 36, s['t'], s['p'], s['mc']])},
            [(OUTT, 0x38), (0x63B074, 4)])
    for nm in ('SV_Move_r_test', 'SV_Move_r_worker_test'):     # the reentrant copy the Vita's trace prefetch runs on the job workers
        compare(nm, s_move, {'orig': lambda s: m.call(0x0B8EF0, [OUTT, ARG, ARG + 12, ARG + 24, s['t'], s['p'], s['mc']], {REG['edx']: ARG + 36}),
                             'new': (lambda nm: lambda s: m.call(m.sym[nm], [OUTT, ARG, ARG + 12, ARG + 24, ARG + 36, s['t'], s['p'], s['mc']]))(nm)},
                [(OUTT, 0x38), (0x63B074, 4)], n=N // 2)
    def s_line(r):
        a, b = w.ray(r); t = r.choice([0, 0, 1, 2, 0x100, 0x101]); p = r.choice([0, 0, linked[r.randrange(len(linked))]])
        def pre(): wr_f(u, ARG, *a, *b); u.mem_write(0x63B040, b'\0' * 0x60)
        return {'desc': (t, a, b), 'pre': pre, 't': t, 'p': p}
    compare('PF_traceline_Shared', s_line, {'orig': lambda s: m.call(0x076D90, [ARG + 12], {REG['edx']: ARG, REG['ecx']: s['t'], REG['eax']: s['p']}) and 0,
                                            'new': lambda s: m.call(m.sym['PF_traceline_Shared'], [ARG, ARG + 12, s['t'], s['p']]) and 0}, [(0x63B040, 0x60)], n=N // 2)
    compare('SV_MoveNoEnts', s_move, {'orig': lambda s: m.call(0x0B8CC0, [OUTT, ARG, ARG + 12, ARG + 24, s['t'], s['p']], {REG['edx']: ARG + 36}),
                                      'new': lambda s: m.call(m.sym['SV_MoveNoEnts'], [OUTT, ARG, ARG + 12, ARG + 24, ARG + 36, s['t'], s['p']])},
            [(OUTT, 0x38), (0x63B074, 4)], n=N // 2)
    boxes = [a for a in linked if struct.unpack('<i', u.mem_read(a + O['solid'], 4))[0] == 3]
    def s_pos(r):
        e = r.choice(boxes); p = w.point(r)
        def pre():
            u.mem_write(EDICTS, snap); wr_f(u, e + O['origin'], *p); u.mem_write(0x63B04C, b'\0' * 0x38)
        return {'desc': p, 'pre': pre, 'e': e}
    if boxes:
        compare('SV_TestEntityPosition', s_pos, {'orig': lambda s: m.call(0x0B7E10, [], {REG['eax']: s['e']}),
                                                 'new': lambda s: m.call(m.sym['SV_TestEntityPosition'], [s['e']])}, [(0x63B04C, 0x38)])
    u.mem_write(EDICTS, snap)
    water = [(rd3(u, a + O['absmin']), rd3(u, a + O['absmax'])) for a in linked
             if struct.unpack('<i', u.mem_read(a + O['solid'], 4))[0] == 0 and struct.unpack('<i', u.mem_read(a + O['skin'], 4))[0] < -1]
    print('  %d contents-carrying entities linked' % len(water))
    def s_pc(r):
        p = w.point(r)
        if water and r.random() < 0.5:
            lo, hi = r.choice(water); p = [G.f32(r.choice([r.uniform(lo[i], hi[i]), lo[i] + 1, hi[i] - 1])) for i in range(3)]
        def pre(): wr_f(u, ARG, *p)
        return {'desc': p, 'pre': pre}
    compare('SV_PointContents', s_pc, {'orig': lambda s: m.call(0x0B7DC0, [], {REG['eax']: ARG}),
                                       'new': lambda s: m.call(m.sym['SV_PointContents'], [ARG])}, [])
    if water:                                           # how many answers come from the contents entities
        k = 0
        for i in range(200):
            lo, hi = r.choice(water); wr_f(u, ARG, *[G.f32(r.uniform(lo[j], hi[j])) for j in range(3)])
            k += (m.call(0x0B7DC0, [], {REG['eax']: ARG}) & 0xFFFFFFFF) == 0xFFFFFFFD
        print('  (points inside their boxes: %d of 200 are CONTENTS_WATER)' % k)
    return total
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x0B8EF0, new='SV_Move', args=None, n=1, run=run, label=M.MAP + ' server world sweep'))
