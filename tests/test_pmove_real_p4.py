"""test_pmove_real_p4.py (p4, round 3): player-movement collision on a real map (REALMAP, default de_aztec), original vs
C bit for bit. The map is loaded once by the original; pmove gets PM_Init (the original) and a physent list built from
the map: physents[0] the world, then every brush entity of the entity lump ("model" "*N", its origin and angles,
SOLID_BSP) and player boxes at the spawn points. Inputs from test_geom_real_p4.World (vertices, points on slanted
planes, near-tangent and axis-aligned rays, steps). Functions: PM_PlayerTraceExt (all hulls, flags), PM_PlayerTrace,
PM_PointContents, PM_TestPlayerPositionExt, PM_TraceLine."""
import struct, random, re, os
from w10env import *
import test_lightcache_real_p4 as LC
import test_model_real_p4 as R
import test_geom_real_p4 as G
import realmap_p4 as M
from difftest import REG
from pm_w2_env import PM, PMOVE_PTR, PHYSENTS, VISENTS, STUB
OUT = SCRATCH + 0x9000; VEC = SCRATCH + 0x8000
G_MOD_KNOWN, G_MOD_NUMKNOWN = 0x6E88E0, 0x551984
def physent(u, base, i, model=0, origin=(0, 0, 0), solid=4, angles=(0, 0, 0), mins=(0, 0, 0), maxs=(0, 0, 0), info=0):
    b = bytearray(0xD4)
    struct.pack_into('<3fII6fi3fiii', b, 0x24, *origin, model, 0, *mins, *maxs, info, *angles, solid, 0, 0)
    u.mem_write(base + 0xD4 * i, bytes(b))
def setup_pmove(m, w):
    u = m.u
    u.mem_write(STUB, b'\xc3'); u.mem_write(PMOVE_PTR, struct.pack('<I', PM))
    u.mem_write(PM, b'\0' * 0x4BA84)
    u.mem_write(PM + 0x4BA08, struct.pack('<31I', *[STUB] * 31))
    m.call(0x074830, [PM])                                   # PM_Init (the original): box hull, player hull sizes
    sub = {}
    for k in range(struct.unpack('<i', u.mem_read(G_MOD_NUMKNOWN, 4))[0]):
        a = G_MOD_KNOWN + 0x188 * k; nm = bytes(u.mem_read(a, 8)).split(b'\0')[0]
        if nm.startswith(b'*'): sub[nm.decode()] = a
    ents = [dict(re.findall(r'"([^"]*)"\s*"([^"]*)"', b)) for b in R.lump_of(0).decode('latin1').split('}')]
    n = 0; physent(u, PHYSENTS, n, model=MOD, solid=4); n += 1
    for e in ents:
        mdl = e.get('model', '')
        if mdl in sub and n < 500:
            org = tuple(float(x) for x in e.get('origin', '0 0 0').split()) if 'origin' in e else (0.0, 0.0, 0.0)
            ang = tuple(float(x) for x in e.get('angles', '0 0 0').split()) if 'angles' in e else (0.0, 0.0, 0.0)
            physent(u, PHYSENTS, n, model=sub[mdl], origin=org, solid=4, angles=ang, info=n); n += 1
    for o in w.org[:40]:
        if n >= 560: break
        physent(u, PHYSENTS, n, origin=tuple(o), solid=3, mins=(-16, -16, -36), maxs=(16, 16, 36), info=n); n += 1
    u.mem_write(PM + 0x240, struct.pack('<i', n))
    # visents = physents (PM_TraceLine with flags 1)
    u.mem_write(VISENTS, bytes(u.mem_read(PHYSENTS, 0xD4 * n))); u.mem_write(PM + 0x22828, struct.pack('<i', n))
    return n
TRACE_N = 0x44
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    LC.loaded(m); u = m.u; w = G.World(u); n = setup_pmove(m, w); r = random.Random(5)
    print('  %d physents (world, %s brush entities, player boxes)' % (n, n - 1 - min(40, len(w.org))))
    from inscount import InsCount
    ic = InsCount(u); N = int(os.environ.get('REALSWEEP_N', c.get('ncase', 1500))); total = 0
    pm0 = bytes(u.mem_read(PM, 0x4BA84))
    def compare(name, setup, sides, reads, n=N):
        nonlocal total
        bad = 0; cost = {'orig': 0, 'new': 0}; first = None
        for i in range(n):
            st = setup(r); res = {}
            for which in ('orig', 'new'):
                u.mem_write(PM, pm0); st['pre']()
                ic.start(); eax = sides[which](st); cost[which] += ic.stop()
                res[which] = (eax, b''.join(bytes(u.mem_read(a, k)) for a, k in reads))
            if res['orig'] != res['new']:
                bad += 1
                if first is None: first = (st.get('desc'), res['orig'], res['new'])
        total += bad
        print('  %-26s %5d cases  %4d differ  insns/call orig %6.0f  C %6.0f' % (name, n, bad, cost['orig'] / n, cost['new'] / n))
        if first: print('    first: %s\n      orig %s\n      C    %s' % (first[0], first[1][0], first[1][1].hex()), '\n      C   ', first[2][0], first[2][1].hex())
    def s_trace(r):
        a, b = w.ray(r); h = r.randrange(4); fl = r.choice([0, 0, 0, 1, 2, 4, 8]); ig = r.choice([-1, -1, -1, 0, 1])
        def pre():
            u.mem_write(VEC, struct.pack('<6f', *a, *b)); u.mem_write(OUT, b'\xcc' * TRACE_N); u.mem_write(PM + 0xBC, struct.pack('<i', h))
        return {'desc': (h, fl, ig, a, b), 'pre': pre, 'fl': fl, 'ig': ig}
    compare('PM_PlayerTraceExt', s_trace, {'orig': lambda s: m.call(0x0756D0, [OUT, VEC, VEC + 12, s['fl'], n, PHYSENTS, s['ig'], 0]),
                                           'new': lambda s: m.call(m.sym['PM_PlayerTraceExt'], [OUT, VEC, VEC + 12, s['fl'], n, PHYSENTS, s['ig'], 0])}, [(OUT, TRACE_N)])
    compare('PM_PlayerTrace', s_trace, {'orig': lambda s: m.call(0x076030, [OUT, VEC, VEC + 12, s['fl'], s['ig']]),
                                        'new': lambda s: m.call(m.sym['PM_PlayerTrace'], [OUT, VEC, VEC + 12, s['fl'], s['ig']])}, [(OUT, TRACE_N)], n=N // 3)
    def s_point(r):
        p = w.point(r)
        def pre(): u.mem_write(VEC, struct.pack('<3f', *p)); u.mem_write(OUT, b'\x55' * 4)
        return {'desc': p, 'pre': pre}
    compare('PM_PointContents', s_point, {'orig': lambda s: m.call(0x0750B0, [VEC, OUT]),
                                          'new': lambda s: m.call(m.sym['PM_PointContents'], [VEC, OUT])}, [(OUT, 4)])
    def s_pos(r):
        p = w.point(r); h = r.randrange(4)
        def pre():
            u.mem_write(VEC, struct.pack('<3f', *p)); u.mem_write(OUT, b'\xcc' * TRACE_N); u.mem_write(PM + 0xBC, struct.pack('<i', h))
            u.mem_write(0x49EEA4, b'\0' * 4)
        return {'desc': (h, p), 'pre': pre}
    compare('PM_TestPlayerPositionExt', s_pos, {'orig': lambda s: m.call(0x075330, [VEC, 0], {REG['eax']: OUT}),
                                                'new': lambda s: m.call(m.sym['PM_TestPlayerPositionExt'], [VEC, 0, OUT])}, [(OUT, TRACE_N), (0x49EEA4, 4)])
    def s_line(r):
        a, b = w.ray(r); fl = r.choice([0, 1]); h = r.randrange(4); ig = r.choice([-1, -1, 0, 1])
        def pre(): u.mem_write(VEC, struct.pack('<6f', *a, *b)); u.mem_write(0x49EE60, b'\xcc' * TRACE_N)
        return {'desc': (fl, h, ig, a, b), 'pre': pre, 'fl': fl, 'h': h, 'ig': ig}
    compare('PM_TraceLine', s_line, {'orig': lambda s: m.call(0x0760D0, [VEC, VEC + 12, s['fl'], s['h'], s['ig']]),
                                     'new': lambda s: m.call(m.sym['PM_TraceLine'], [VEC, VEC + 12, s['fl'], s['h'], s['ig']])}, [(0x49EE60, TRACE_N), (PM + 0xBC, 4)], n=N // 3)
    return total
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x0756D0, new='PM_PlayerTraceExt', args=None, n=1, run=run, label=M.MAP + ' pmove sweep'))
