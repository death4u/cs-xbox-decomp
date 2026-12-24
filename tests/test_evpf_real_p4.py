"""test_evpf_real_p4.py (p4, round 5): the prefetched world traces (evpf_p4.c, EV_TracePrefetchWorldHull, the lookup
in EV_PlayerTrace) on a real map (REALMAP, default de_aztec), against the original EV_PlayerTrace. The map is loaded
by the original and pmove is built as in test_pmove_real_p4 (world, brush entities, player boxes). Per batch:
  - rain-drop segments (a point above an entity origin, one frame of fall at 500-800 units/s with wind) and rain
    sky-point rays (up to z = 8000) are prefetched with hull 2, flags 10 or 8, from a pmove whose usehull is
    something else (the prefetch must put it back);
  - then EV_PlayerTrace (the C, with the table) runs on the same segments, on segments one ulp off, with another
    hull or flags, with ignore_pe 0, and after the world physent was changed (origin, solid): every result must equal
    the original EV_PlayerTrace's, and the hits must come from the table only where every input matched.
Prints the table's hit count and the instructions of a hit against a computed trace."""
import struct, random, os
from w10env import *
import test_lightcache_real_p4 as LC
import test_geom_real_p4 as G
import test_pmove_real_p4 as P
import realmap_p4 as M
TRN = 0x44
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    LC.loaded(m); u = m.u; w = G.World(u); P.setup_pmove(m, w); r = random.Random(23)
    from inscount import InsCount
    ic = InsCount(u)
    S = SCRATCH + 0x90000; E = S + 12 * 1024; T1 = SCRATCH + 0x9A00; T2 = SCRATCH + 0x9B00; V = SCRATCH + 0x9C00
    flag = m.sym['g_evPrefetch']; hits = m.sym['g_evpfHits']
    usehull = P.PM + 0xBC; pe0 = P.PHYSENTS
    pe0_bytes = bytes(u.mem_read(pe0, 0xD4))
    N = int(os.environ.get('REALSWEEP_N', c.get('ncase', 30)))
    bad = 0; cases = 0; nhit = 0; cost = {'hit': 0, 'nhit': 0, 'calc': 0, 'ncalc': 0}; first = None
    for b in range(N):
        n = r.choice([8, 40, 200, 600])
        segs = []
        for i in range(n):
            o = r.choice(w.org)
            a = [G.f32(o[0] + r.uniform(-400, 400)), G.f32(o[1] + r.uniform(-400, 400)), G.f32(o[2] + r.uniform(-40, 300))]
            if r.random() < 0.7:
                dt = r.uniform(0.02, 0.2); v = [r.uniform(-30, 30), r.uniform(-30, 30), r.uniform(-800, -500)]
                e = [G.f32(a[k] + dt * v[k]) for k in range(3)]
            else: e = [a[0], a[1], 8000.0]
            segs.append((a, e))
        fl = r.choice([10, 10, 8]); hull0 = r.choice([0, 1, 3])
        u.mem_write(S, b''.join(struct.pack('<3f', *a) for a, e in segs)); u.mem_write(E, b''.join(struct.pack('<3f', *e) for a, e in segs))
        u.mem_write(pe0, pe0_bytes); wr(u, usehull, 'i', hull0); wr(u, flag, 'i', 1)
        m.call(m.sym['EV_TracePrefetchWorldHull'], [n, S, E, fl, -1, 2])
        if struct.unpack('<i', u.mem_read(usehull, 4))[0] != hull0: bad += 1; print('  usehull not put back')
        changed = r.random() < 0.15
        if changed:                                    # the world physent changes after the prefetch: no hit allowed
            wr(u, pe0 + 0x24 + 4 * r.randrange(3), 'f', r.uniform(-1, 1))
        for i in range(min(n, 60)):
            a, e = segs[r.randrange(n)]
            k = r.random(); h, f2, ig = 2, fl, -1; expect = not changed
            if k < 0.1: a = list(a); a[0] = G.ulp(a[0], 1); expect = False
            elif k < 0.15: h = r.choice([0, 1, 3]); expect = False
            elif k < 0.2: f2 = 8 if fl == 10 else 10; expect = False
            elif k < 0.25: ig = 0; expect = False
            wr(u, usehull, 'i', h); u.mem_write(V, struct.pack('<6f', *a, *e))
            u.mem_write(T1, b'\xcc' * TRN); m.call(0x0464F0, [V, V + 12, f2, ig, T1])
            h0 = struct.unpack('<I', u.mem_read(hits, 4))[0]
            u.mem_write(T2, b'\xcc' * TRN); ic.start(); m.call(m.sym['EV_PlayerTrace'], [V, V + 12, f2, ig, T2]); n_ins = ic.stop()
            hit = struct.unpack('<I', u.mem_read(hits, 4))[0] != h0
            cases += 1; nhit += hit
            cost['hit' if hit else 'calc'] += n_ins; cost['nhit' if hit else 'ncalc'] += 1
            if bytes(u.mem_read(T1, TRN)) != bytes(u.mem_read(T2, TRN)) or hit != expect:
                bad += 1
                if first is None: first = (a, e, h, f2, ig, changed, hit, expect)
        wr(u, flag, 'i', 0)
    print('  EV_PlayerTrace with the prefetch table: %d lookups (%d hits), %d differ from the original or hit wrongly; instructions: hit %.0f, computed %.0f' %
          (cases, nhit, bad, cost['hit'] / max(cost['nhit'], 1), cost['calc'] / max(cost['ncalc'], 1)))
    if first: print('    first: %s' % (first,))
    return bad
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x0464F0, new='EV_PlayerTrace', args=None, n=1, run=run, label=M.MAP + ' prefetched world traces'))
