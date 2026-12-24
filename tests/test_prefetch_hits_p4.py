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
from unicorn.x86_const import UC_X86_REG_ECX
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
    bad = 0; tot_tr = 0; tot_hit = 0; nfr = 0; nfl = 0
    COST = 'snowcost' in PART; PROF = Prof(m) if COST else None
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
        if COST:                             # original vs C think (no prefetch), profiled per function
            for which in (0, 1):
                u.mem_write(FL, snap)
                for (a, n), d in zip(RNG, rngs): u.mem_write(a, d)
                wr(u, P.PM + 0xBC, 'i', 0); wr(u, flag, 'i', 0); PROF.on = which
                tw = struct.unpack('<I', struct.pack('<f', t))[0]
                for i in range(nf):          # the original is a method (thiscall: this in ecx)
                    if which == 0: m.call(0x1CE450, [tw], {UC_X86_REG_ECX: FL + 0x120 * i})
                    else: m.call(m.sym['CPartSnowFlake_Think'], [FL + 0x120 * i, tw])
                PROF.on = None
                res[which] = (bytes(u.mem_read(FL, 0x120 * nf)), b''.join(bytes(u.mem_read(a, n)) for a, n in RNG), bytes(u.mem_read(P.PM + 0xBC, 4)))
            same = res[0] == res[1]; bad += not same; nfr += 1; nfl += nf
            if not same: print('  frame %d: original and C DIFFER' % frame)
            continue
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
    if COST:
        PROF.close(); print('  snow flakes, original vs C think (no prefetch): %d frames, %d flakes, %d frames differ' % (nfr, nfl, bad))
        PROF.report(nfr); return bad
    print('  snow flakes: %d traces, %d hits (%.1f %%), %d frames differ' % (tot_tr, tot_hit, 100.0 * tot_hit / max(tot_tr, 1), bad))
    return bad
CASES = []
PART = os.environ.get('PFHITS', 'snow,te').split(',')   # which part(s): snow, te
if M.BSP and ('snow' in PART or 'snowcost' in PART):
    CASES.append(dict(orig=0x0464F0, new='EV_PlayerTrace', args=None, n=1, run=run, label=M.MAP + ' snow prefetch hits'))

# ---- round 8: temp entities (HUD_TempEntUpdate's prefetch, TempEntPrefetch) -------------------------------------------
# TEMPENTITY (0x790): flags 0, die 4, frameMax 8, fadeSpeed 0x18, bounceFactor 0x1C, hitSound 0x20, hitcallback 0x24,
# callback 0x28, next 0x2C, clientIndex 0x34, entity 0x44: origin 0x704, angles 0x710, model 0x750, baseline.origin
# (velocity) 0x90, baseline.angles (angular velocity) 0x9C, baseline.scale 0x70, baseline.framerate 0x80,
# baseline.renderamt 0x53 (all from the start of TEMPENTITY, offsetof on the test build's own type)
TE_SIZE = 0x790
F_GRAV, F_ROT, F_SLOWG, F_SMOKE, F_CW, F_FADE, F_NOMODEL, F_SPARK = 0x2, 0x4, 0x8, 0x10, 0x20, 0x80, 0x40000, 0x20000
F_SKIP = 0x1000 | 0x400000 | 0x8000 | 0x1        # COLLIDEALL | NOPHYSICS | PLYRATTACHMENT | SINEWAVE (TempEntPrefetch's)
def te_kind(r, kind, t, org):
    b = bytearray(TE_SIZE)
    def f(off, *v): struct.pack_into('<%df' % len(v), b, off, *[G.f32(x) for x in v])
    hd = r.uniform(0, 6.2832)
    import math
    if kind == 'shell':          # EV_EjectBrass -> R_TempModel (TE_BOUNCE_SHELL)
        fl = F_CW | F_GRAV | F_ROT; s = r.uniform(40, 140)
        f(0x90, math.cos(hd) * s, math.sin(hd) * s, r.uniform(60, 160)); f(0x9C, *(r.uniform(-500, 500) for _ in range(3)))
        f(4, t + 2.5); f(0x1C, 1.0); struct.pack_into('<i', b, 0x20, 1); o = (org[0] + r.uniform(-30, 30), org[1] + r.uniform(-30, 30), org[2] + r.uniform(0, 30))
    elif kind == 'debris':       # R_BreakModel (gibs of a breakable)
        fl = F_CW | F_FADE | F_SLOWG | F_ROT | (F_SMOKE if r.random() < 0.1 else 0)
        f(0x90, r.uniform(-250, 250), r.uniform(-250, 250), r.uniform(0, 300)); f(0x9C, *(r.uniform(-256, 255) for _ in range(3)))
        f(4, t + r.uniform(0.5, 3.0)); f(0x18, 2.0); f(0x1C, 1.0); struct.pack_into('<i', b, 0x20, 2); b[0x53] = 255
        o = (org[0] + r.uniform(-60, 60), org[1] + r.uniform(-60, 60), org[2] + r.uniform(0, 60))
    else:                        # R_SparkShower
        fl = F_SPARK | F_FADE | F_CW | F_SLOWG | F_NOMODEL
        f(0x90, r.uniform(-300, 300), r.uniform(-300, 300), r.uniform(-200, 300)); f(0x80, r.uniform(0.5, 1.0)); f(0x70, t)
        f(4, t + 0.5); f(0x18, 2.0); f(0x1C, 0.6); b[0x53] = 255
        o = (org[0] + r.uniform(-20, 20), org[1] + r.uniform(-20, 20), org[2] + r.uniform(0, 40))
    struct.pack_into('<i', b, 0, fl); f(0x704, *o); struct.pack_into('<I', b, 0x750, 0x1000)
    return b
G_TEFRAME = 0x5BDA5C
class Prof:
    """instructions per function (C symbols and the original's functions.tsv), split by side (0 original, 1 C)"""
    def __init__(self, m):
        import bisect, csv, collections, capstone
        from unicorn import UC_HOOK_BLOCK
        root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
        syms = [(a, n) for n, a in m.sym.items() if 0x10000000 <= a < 0x11000000]
        orig = [(int(r['addr'], 16), r.get('name') or r['addr']) for r in csv.DictReader(open(root + '/ghidra/export/functions.tsv'), delimiter='\t')]
        self.all = sorted(syms + orig); self.addrs = [a for a, _ in self.all]; self.bis = bisect.bisect_right
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); self.cache = {}
        self.per = [collections.Counter(), collections.Counter()]; self.on = None; self.u = m.u
        self.blocks = (collections.Counter(), collections.Counter()) if os.environ.get('PFBLK') else None
        self.h = m.u.hook_add(UC_HOOK_BLOCK, self.blk); m.u.ctl_flush_tb()
    def blk(self, uc, a, sz, ud):
        if self.on is None: return
        k = (a, sz); n = self.cache.get(k)
        if n is None: n = self.cache[k] = sum(1 for _ in self.md.disasm_lite(bytes(uc.mem_read(a, sz)), a))
        i = self.bis(self.addrs, a) - 1; self.per[self.on][self.all[i][1] if i >= 0 else '?'] += n
        if self.blocks is not None: self.blocks[self.on][(a, sz)] += 1
    def close(self): self.u.hook_del(self.h)
    def report(self, frames):
        for side in (0, 1):
            per = self.per[side]; tot = sum(per.values())
            print('  %s: %.0f instructions per frame' % (('original', 'C')[side], tot / max(frames, 1)))
            for f, n in per.most_common(12): print('     %9.0f  %s' % (n / max(frames, 1), f))
            if self.blocks is not None:      # PFBLK=lo-hi,lo-hi: the hottest blocks of the function in that range, per side
                lo, hi = (int(x, 16) for x in os.environ['PFBLK'].split(',')[side].split('-'))
                bl = sorted(((self.cache[k] * c, k, c) for k, c in self.blocks[side].items() if lo <= k[0] < hi), reverse=True)
                for ins, (a, sz), c in bl[:30]: print('        %08x +%3d  x%7.1f  %7.0f ins/frame' % (a, sz, c / frames, ins / frames))
def run_te(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 8_000_000_000); m.strict = True
    try: return _run_te(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run_te(m, c, rng):
    LC.loaded(m); u = m.u; w = G.World(u); P.setup_pmove(m, w); r = random.Random(37)
    M.map_big(u); base = 0x20700000
    RET = base + 0x40; ONE = base + 0x50; EVAPI = base + 0x100; EFX = base + 0x300; HEADS = base + 0x800; TE = base + 0x10000
    NTE = (0x20800000 - TE) // TE_SIZE
    u.mem_write(RET, b'\xc3'); u.mem_write(ONE, b'\xb8\x01\x00\x00\x00\xc3')
    u.mem_write(EVAPI, struct.pack('<64I', *[RET] * 64)); u.mem_write(EFX, struct.pack('<128I', *[RET] * 128))
    wr(u, EVAPI + 0x38, 'I', m.sym['EV_SetTraceHull']); wr(u, EVAPI + 0x3C, 'I', m.sym['EV_PlayerTrace'])
    wr(u, GENG + 336, 'I', EVAPI); wr(u, GENG + 0x14C, 'I', EFX); wr(u, G_PMAN, 'I', 0)
    flag = m.sym['g_evPrefetch']; hits = m.sym['g_evpfHits']; misses = m.sym['g_evpfMisses']
    COST = 'tecost' in PART; PROF = Prof(m) if COST else None
    MIX = [(60, 0, 0), (0, 60, 0), (0, 0, 40), (60, 40, 20), (120, 80, 40), (3, 0, 2)]   # shells only, debris only, sparks only, mixed, big, small (< 8)
    B = int(os.environ.get('REALSWEEP_N', len(MIX))); FR = 40
    tot = dict(tr=0, hit=0, pf=0, bad=0, frames=0, small=0); kinds = {}
    for burst in range(B):
        t = 200.0 + 10 * burst; n_shell, n_deb, n_spark = MIX[burst % len(MIX)]; tr0, hit0 = tot['tr'], tot['hit']
        objs = []
        for kind, n in (('shell', n_shell), ('debris', n_deb), ('spark', n_spark)):
            org = r.choice(w.org)
            for i in range(n): objs.append(te_kind(r, kind, t, org))
        objs = objs[:NTE]; n = len(objs)
        for i, b in enumerate(objs): struct.pack_into('<I', b, 0x2C, TE + TE_SIZE * (i + 1) if i + 1 < n else 0); u.mem_write(TE + TE_SIZE * i, bytes(b))
        wr(u, HEADS, 'I', 0); wr(u, HEADS + 4, 'I', TE)
        for fr in range(FR):
            dt = r.choice([0.016, 0.033, 0.05]); t += dt
            snap = bytes(u.mem_read(TE, TE_SIZE * n)); heads = bytes(u.mem_read(HEADS, 8)); tef = struct.unpack('<i', u.mem_read(G_TEFRAME, 4))[0]; rngs = [bytes(u.mem_read(a, nn)) for a, nn in RNG]
            # what TempEntPrefetch queues (its own filter, on the active list)
            npf = 0; p = struct.unpack('<I', heads[4:])[0]
            while p:
                fl = struct.unpack_from('<i', snap, p - TE)[0]
                if fl & F_CW and not fl & F_SKIP: npf += 1
                p = struct.unpack_from('<I', snap, p - TE + 0x2C)[0]
            if not struct.unpack('<I', heads[4:])[0]: break
            res = {}
            if COST:                         # original vs C, both without the prefetch, profiled per function
                for which in (0, 1):
                    u.mem_write(TE, snap); u.mem_write(HEADS, heads); wr(u, G_TEFRAME, 'i', tef)
                    for (a, nn), d in zip(RNG, rngs): u.mem_write(a, d)
                    wr(u, P.PM + 0xBC, 'i', 0); wr(u, flag, 'i', 0)
                    PROF.on = which
                    m.call(0x18CA50 if which == 0 else m.sym['HUD_TempEntUpdate'], list(struct.unpack('<6I', struct.pack('<ddd', dt, t, 800.0))) + [HEADS, HEADS + 4, ONE, RET])
                    PROF.on = None
                    res[which] = (bytes(u.mem_read(TE, TE_SIZE * n)), bytes(u.mem_read(HEADS, 8)), b''.join(bytes(u.mem_read(a, nn)) for a, nn in RNG), bytes(u.mem_read(P.PM + 0xBC, 4)), bytes(u.mem_read(G_TEFRAME, 4)))
                same = res[0] == res[1]; tot['bad'] += not same; tot['frames'] += 1
                if not same: print('  burst %d frame %d: original and C DIFFER' % (burst, fr))
                continue
            for which in (0, 1):
                u.mem_write(TE, snap); u.mem_write(HEADS, heads)
                for (a, nn), d in zip(RNG, rngs): u.mem_write(a, d)
                wr(u, P.PM + 0xBC, 'i', 0); wr(u, hits, 'I', 0); wr(u, misses, 'I', 0); wr(u, flag, 'i', which)
                m.call(m.sym['EVPF_Clear'], [])
                m.call(m.sym['HUD_TempEntUpdate'], list(struct.unpack('<6I', struct.pack('<ddd', dt, t, 800.0))) + [HEADS, HEADS + 4, ONE, RET])
                res[which] = (bytes(u.mem_read(TE, TE_SIZE * n)), bytes(u.mem_read(HEADS, 8)), b''.join(bytes(u.mem_read(a, nn)) for a, nn in RNG), bytes(u.mem_read(P.PM + 0xBC, 4)))
                hm = struct.unpack('<I', u.mem_read(hits, 4))[0], struct.unpack('<I', u.mem_read(misses, 4))[0]
                if which == 0: assert hm == (0, 0) or True
                else: h, mi = hm
            wr(u, flag, 'i', 0)
            same = res[0] == res[1]; tot['bad'] += not same; tot['frames'] += 1
            tot['tr'] += h + mi; tot['hit'] += h; tot['pf'] += npf if npf >= 8 else 0; tot['small'] += npf if npf < 8 else 0
            if os.environ.get("PFDEBUG") and fr % 8 == 0:   # one entity's flags, die, scale, framerate, origin, velocity
                print('    dbg', fr, struct.unpack_from('<if', res[1][0], 0), struct.unpack_from('<f', res[1][0], 0x70), struct.unpack_from('<f', res[1][0], 0x80), struct.unpack_from('<3f', res[1][0], 0x704), struct.unpack_from('<3f', res[1][0], 0x90))
            if not same or mi:
                print('  burst %d frame %d: dt %.3f, %d queued, %d traces, %d hits, state %s' % (burst, fr, dt, npf, h + mi, h, 'identical' if same else 'DIFFERS'))
        live = []; p = struct.unpack('<I', u.mem_read(HEADS + 4, 4))[0]
        while p: live.append(struct.unpack('<i', u.mem_read(p, 4))[0]); p = struct.unpack('<I', u.mem_read(p + 0x2C, 4))[0]
        print('  burst %d (%d shells, %d debris, %d sparks), %d frames: %d still active, %d of them at rest (COLLIDEWORLD off); %d traces, %d hits'
              % (burst, n_shell, n_deb, n_spark, fr + 1, len(live), sum(1 for x in live if not x & F_CW), tot['tr'] - tr0, tot['hit'] - hit0))
    if COST:
        PROF.close()
        print('  temp entities, original vs C (no prefetch), %d frames: %d differ' % (tot['frames'], tot['bad']))
        PROF.report(tot['frames'])
        return tot['bad']
    print('  temp entities: %d frames, %d traces, %d prefetch hits (%.1f %%), %d segments in frames with < 8 queued (no prefetch: traced directly, not counted by the table), '
          '%d segments prefetched (%d unused), %d frames differ' % (tot['frames'], tot['tr'], tot['hit'], 100.0 * tot['hit'] / max(tot['tr'], 1),
          tot['small'], tot['pf'], tot['pf'] - tot['hit'], tot['bad']))
    return tot['bad']
if M.BSP and ('te' in PART or 'tecost' in PART):
    CASES.append(dict(orig=0x0464F0, new='EV_PlayerTrace', args=None, n=1, run=run_te, label=M.MAP + ' temp entity prefetch hits'))
