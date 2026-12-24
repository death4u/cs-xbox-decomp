"""test_lightcache_real_p4.py (p4): the light-lookup cache (gl_rlight_w22.c LightCache_*, g_lightCache) on a real map
(REALMAP, default de_aztec), original vs C with the cache on. The map is loaded once by the original (with its
textures, as test_brushtex_real_p4); then for rays like R_StudioDynamicLightEngine's (down from entity origins of the
entity lump, the four 16-unit offsets, random points; the sky test along tilted sky vectors):
  - R_LightVec: the original, against the C with the cache primed under DIFFERENT light-style values (so a hit must
    recompute the colour from the current d_lightstylevalue) and with lightspot / lightplane overwritten (so a hit must
    restore them); colour, lightspot, lightplane compared
  - SurfaceAtPoint on the world nodes: the original against LightCache_Surface, primed
Instruction counts (C): the walk without the cache, a miss (walk + record), a hit."""
import struct, random, re
from w10env import *
import test_model_real_p4 as R
import test_brushtex_real_p4 as B
import realmap_p4 as M
from difftest import REG
G_SPOT, G_LPLANE, G_AMB, G_STYLES, G_WORLD = 0x6E88B0, 0x6E88A8, 0x6E7AA8, 0x6E7BA0, 0x778A68
RES = SCRATCH + 0x200; P1 = SCRATCH + 0x300; P2 = SCRATCH + 0x310
def origins():
    out = []
    for k, v in re.findall(rb'"([^"]*)"\s*"([^"]*)"', R.lump_of(0)):
        if k == b'origin':
            try: out.append([float(x) for x in v.split()])
            except ValueError: pass
    return [o for o in out if len(o) == 3]
def loaded(m):
    """the map, loaded once by the original (the hunk and MOD persist: no m.reset after this)"""
    m.reset(); r = random.Random(5)
    a = B._brush_tex(r, m.u)
    m.call(0x04ABE0, [a[0]], {REG['ecx']: a[1]})
    M.check_fatal()
    wr(m.u, G_WORLD, 'I', MOD)
def styles(r, u):
    v = [256] + [r.choice([0, 128, 256, 300, 512, r.randrange(0, 700)]) for _ in range(255)]
    u.mem_write(G_STYLES, struct.pack('<256i', *v))
def rays(r, org, n):
    out = []
    for _ in range(n):
        o = list(r.choice(org)) if org and r.random() < 0.8 else [r.uniform(-3000, 3000) for _ in range(3)]
        o[2] += r.choice([0, 8, 36, -20])
        for dx, dy in ((0, 0), (-16, -16), (16, -16), (16, 16), (-16, 16)):
            s = [o[0] + dx, o[1] + dy, o[2]]; out.append((s, [s[0], s[1], s[2] - 2048]))
    return out
def side_lvec(m, which, s, e):
    u = m.u; vec_w(u, P1, s); vec_w(u, P2, e); u.mem_write(RES, b'\xcc' * 16)
    u.mem_write(G_SPOT, b'\x5a' * 12); wr(u, G_LPLANE, 'I', 0x5A5A5A5A)
    if which == 'orig': m.call(0x04BE50, [P1, P2], {REG['edi']: RES})
    else: m.call(m.sym['R_LightVec'], [RES, P1, P2])
    return bytes(u.mem_read(RES, 16)) + bytes(u.mem_read(G_SPOT, 12)) + bytes(u.mem_read(G_LPLANE, 4))
def vec_w(u, a, v): u.mem_write(a, struct.pack('<3f', *v))
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    loaded(m); u = m.u; flag = m.sym['g_lightCache']; gen = m.sym['g_lightCacheGen']
    wr(u, gen, 'I', struct.unpack('<I', u.mem_read(gen, 4))[0] + 1)          # a new world for the cache
    org = origins(); r = random.Random(11); bad = 0; n = 0
    from inscount import InsCount
    ic = InsCount(u); cost = {'off': 0, 'miss': 0, 'hit': 0}; nc = 0
    for s, e in rays(r, org, 120):
        u.mem_write(G_AMB, bytes(r.choice([0, 0, 10]) for _ in range(3)))
        styles(r, u); want = side_lvec(m, 'orig', s, e)
        # cost without the cache, then a miss, then a hit (first 100 rays)
        if nc < 100:
            wr(u, flag, 'i', 0); ic.start(); side_lvec(m, 'new', s, e); cost['off'] += ic.stop()
        st = bytes(u.mem_read(G_STYLES, 1024))
        wr(u, flag, 'i', 1); styles(random.Random(r.random()), u)           # prime under other light styles
        if nc < 100: ic.start()
        side_lvec(m, 'new', s, e)
        if nc < 100: cost['miss'] += ic.stop()
        u.mem_write(G_STYLES, st)
        if nc < 100: ic.start()
        got = side_lvec(m, 'new', s, e)
        if nc < 100: cost['hit'] += ic.stop(); nc += 1
        wr(u, flag, 'i', 0)
        n += 1
        if got != want:
            bad += 1
            if bad <= 3: print('  R_LightVec %s -> %s: %s / %s' % (s, e, want.hex(), got.hex()))
    print('  R_LightVec: %d rays, C instructions per call: no cache %.0f, miss %.0f, hit %.0f' % (n, cost['off'] / nc, cost['miss'] / nc, cost['hit'] / nc))
    # the sky test: SurfaceAtPoint(world, nodes, origin - 8 units, origin - skyvec * 8192)
    cost = {'off': 0, 'miss': 0, 'hit': 0}; k = 0
    for s, e0 in rays(r, org, 60)[::5]:
        sv = [r.uniform(-0.6, 0.6), r.uniform(-0.6, 0.6), -1.0]; s = [s[0], s[1], s[2] + 8]
        e = [s[0] - sv[0] * 8192, s[1] - sv[1] * 8192, s[2] - sv[2] * 8192]
        vec_w(u, P1, s); vec_w(u, P2, e)
        want = m.call(0x0770C0, [MOD, nodes(u), P1, P2])
        wr(u, flag, 'i', 0); ic.start(); m.call(m.sym['SurfaceAtPoint'], [MOD, nodes(u), P1, P2]); cost['off'] += ic.stop()
        wr(u, flag, 'i', 1)
        ic.start(); m.call(m.sym['LightCache_Surface'], [P1, P2]); cost['miss'] += ic.stop()
        ic.start(); got = m.call(m.sym['LightCache_Surface'], [P1, P2]); cost['hit'] += ic.stop()
        wr(u, flag, 'i', 0); k += 1
        if got != want:
            bad += 1
            if bad <= 3: print('  SurfaceAtPoint %s -> %s: %08X / %08X' % (s, e, want, got))
    print('  SurfaceAtPoint (sky test): %d rays, C instructions per call: no cache %.0f, miss %.0f, hit %.0f' % (k, cost['off'] / k, cost['miss'] / k, cost['hit'] / k))
    return bad
def nodes(u):
    return struct.unpack('<I', u.mem_read(MOD + NODES_OFS, 4))[0]
NODES_OFS = 0xA4                    # model_t.nodes
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x04BE50, new='R_LightVec', args=None, n=1, run=run, label=M.MAP + ' light cache'))
