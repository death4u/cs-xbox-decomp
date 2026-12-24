"""test_prefetch_hits_p4.py (p4, round 7): how often the snow flakes' trace prefetch hits, with the real engine trace,
and that the frame is bit-identical with and without it (old vs new C). On a real map (REALMAP) loaded by the original,
with pmove built as in test_pmove_real_p4, a field of snow flakes (as CEnvironment_CreateSnowFlake makes them:
TRI_COLLIDEWORLD, wind / 2, falling 65-100 units/s, spiral on or off, spiral toggle times around now) above the
entity origins runs one particle frame twice from the same state:
  - old: g_evPrefetch 0, every flake's C CPartSnowFlake_Think (its Fade / Spin / CalculateVelocity / CheckCollision
    are the original's, through the original CParticleMan vtable; CheckCollision's EV_SetTraceHull / EV_PlayerTrace are
    the engine's C, so EV_PlayerTrace really traces the map);
  - new: g_evPrefetch 1, RainDropPrefetch (the prefetch of CMiniMem_ProcessAll), then the same thinks.
Compared: every flake's bytes, the random generator, pmove's usehull. Reported: the table's hits per flake trace."""
import struct, random, os
from w10env import *
import test_lightcache_real_p4 as LC
import test_geom_real_p4 as G
import test_pmove_real_p4 as P
import realmap_p4 as M
GENG = 0x5430E8; G_PMAN = 0x552B8C; G_OLDPT = 0x552CE8; G_ENV = 0x57EEF0; G_USED = 0x5BD8D8
SNOW_VT, PMAN_VT = 0x363848, 0x365788
RNG = [(0x551EC0, 8), (0x49EEB8, 128)]
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    LC.loaded(m); u = m.u; w = G.World(u); P.setup_pmove(m, w); r = random.Random(31)
    M.map_big(u); base = 0x20700000                    # flakes, blocks, tables (the .bsp region's spare end)
    TIME = base; STUB = base + 0x10; RET = base + 0x40; EVAPI = base + 0x100; PMAN = base + 0x200; BLK = base + 0x1000; FL = base + 0x10000
    u.mem_write(STUB, b'\xd9\x05' + struct.pack('<I', TIME) + b'\xc3'); u.mem_write(RET, b'\xc3')
    u.mem_write(EVAPI, struct.pack('<64I', *[RET] * 64))
    wr(u, EVAPI + 0x38, 'I', m.sym['EV_SetTraceHull']); wr(u, EVAPI + 0x3C, 'I', m.sym['EV_PlayerTrace'])
    wr(u, GENG + 216, 'I', STUB); wr(u, GENG + 272, 'I', 0x07AB40); wr(u, GENG + 228, 'I', 0x0750B0); wr(u, GENG + 336, 'I', EVAPI)
    u.mem_write(PMAN, struct.pack('<Iff', PMAN_VT, 800.0, 0.0)); wr(u, G_PMAN, 'I', PMAN)
    flag = m.sym['g_evPrefetch']; hits = m.sym['g_evpfHits']; misses = m.sym['g_evpfMisses']
    N = int(os.environ.get('REALSWEEP_N', c.get('ncase', 6)))
    bad = 0; tot_tr = 0; tot_hit = 0
    for frame in range(N):
        t = 100.0 + frame; dt = r.choice([0.016, 0.033, 0.2]); nf = r.choice([60, 200, 600])
        wr(u, TIME, 'f', t); wr(u, G_OLDPT, 'f', G.f32(t - dt)); wr(u, G_ENV + 112, 'f', G.f32(t - dt))
        blocks = b''
        for i in range(nf):
            p = FL + 0x120 * i; o = r.choice(w.org)
            org = [G.f32(o[0] + r.uniform(-500, 500)), G.f32(o[1] + r.uniform(-500, 500)), G.f32(o[2] + r.uniform(0, 400))]
            v = [r.uniform(-20, 20), r.uniform(-20, 20), r.choice([-100.0, -65.0, -75.0])]
            b = bytearray(0x120)
            struct.pack_into('<I', b, 0, SNOW_VT); struct.pack_into('<i', b, 16, 0x20); struct.pack_into('<f', b, 24, 2.0)
            struct.pack_into('<ff', b, 44, 100.0, -1.0); struct.pack_into('<ff', b, 52, t - 1, t + 10); struct.pack_into('<f', b, 60, 0.0)
            struct.pack_into('<3f', b, 92, *org); struct.pack_into('<3f', b, 128, *v); struct.pack_into('<3f', b, 264, *org)
            b[280] = r.choice([0, 1]); b[281] = 0; struct.pack_into('<f', b, 284, t + r.choice([-0.5, 0.5, 2.0]))
            u.mem_write(p, bytes(b))
            blocks += struct.pack('<IIII', 0, p, BLK + 16 * (i + 1) if i + 1 < nf else 0, 0)
        u.mem_write(BLK, blocks); wr(u, G_USED, 'I', BLK)
        snap = bytes(u.mem_read(FL, 0x120 * nf)); rngs = [bytes(u.mem_read(a, n)) for a, n in RNG]
        res = {}
        for which in (0, 1):
            u.mem_write(FL, snap)
            for (a, n), d in zip(RNG, rngs): u.mem_write(a, d)
            wr(u, P.PM + 0xBC, 'i', 0); wr(u, hits, 'I', 0); wr(u, misses, 'I', 0); wr(u, flag, 'i', which)
            m.call(m.sym['EVPF_Clear'], [])
            if which: m.call(m.sym['RainDropPrefetch'], [struct.unpack('<I', struct.pack('<f', t))[0]])
            for i in range(nf): m.call(m.sym['CPartSnowFlake_Think'], [FL + 0x120 * i, struct.unpack('<I', struct.pack('<f', t))[0]])
            res[which] = (bytes(u.mem_read(FL, 0x120 * nf)), b''.join(bytes(u.mem_read(a, n)) for a, n in RNG), bytes(u.mem_read(P.PM + 0xBC, 4)))
            if which: h, mi = struct.unpack('<I', u.mem_read(hits, 4))[0], struct.unpack('<I', u.mem_read(misses, 4))[0]
        wr(u, flag, 'i', 0)
        same = res[0] == res[1]; bad += not same
        tot_tr += h + mi; tot_hit += h
        print('  frame %d: %d flakes, dt %.3f: %d traces, %d prefetch hits (%.1f %%), state %s' % (frame, nf, dt, h + mi, h, 100.0 * h / max(h + mi, 1), 'identical' if same else 'DIFFERS'))
    print('  snow flakes: %d traces, %d hits (%.1f %%), %d frames differ' % (tot_tr, tot_hit, 100.0 * tot_hit / max(tot_tr, 1), bad))
    return bad
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x0464F0, new='EV_PlayerTrace', args=None, n=1, run=run, label=M.MAP + ' snow prefetch hits'))
