"""test_decal_real_p4.py (p4, round 4): decal clipping on a real map's surfaces (REALMAP, default de_aztec), original vs
C. The map is loaded by the original with its textures, and the original GL_BuildLightmaps gives every surface its
polygon (as test_load_real_p4's lightmap case). Then, for decals placed on real surfaces (positions at and near the
polygon's vertices, scales 0.25-4, decal textures 8-128 texels, with and without the flip / clip-test flags):
  - R_DecalVertsClip: the original against the C, the clipped polygon, its vertex count and the decal's flags;
  - the clipped-decal cache (R_DecalVertsClipCached, g_decalClipCache on): three "frames" per decal (the first clip
    clears FDECAL_CLIPTEST; a decal moved between frames 2 and 3 half the time), each frame's polygon and flags against
    the original's for the same frame.
Prints instructions per call (test build) for the clip, a cache miss and a hit."""
import struct, random, os
from w10env import *
import test_load_real_p4 as L
import realmap_p4 as M
from difftest import REG
DEC = SCRATCH + 0x700; TEXD = SCRATCH + 0x780; CNT = SCRATCH + 0x7C0; OUTV = SCRATCH + 0xC0000
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def surfaces(u):
    n, base = struct.unpack('<iI', u.mem_read(MOD + 0xB0, 8)); out = []
    for i in range(n):
        s = base + 0x5C * i
        flags, = struct.unpack('<i', u.mem_read(s + 8, 4)); poly, = struct.unpack('<I', u.mem_read(s + 0x24, 4))
        if poly and not flags & 0x34: out.append(s)
    return out
def _run(m, c, rng):
    m.reset(); r0 = random.Random(1); L._lightmaps(r0, m.u)
    m.call(0x0529C0, [])                                  # GL_BuildLightmaps (the original): the surfaces' polygons
    M.check_fatal()
    u = m.u; S = surfaces(u); r = random.Random(17)
    gen = m.sym['g_lightCacheGen']; u.mem_write(gen, struct.pack('<I', struct.unpack('<I', u.mem_read(gen, 4))[0] + 1))
    flag = m.sym['g_decalClipCache']; pool = 0x43AC90
    from inscount import InsCount
    ic = InsCount(u); N = int(os.environ.get('REALSWEEP_N', c.get('ncase', 1200)))
    bad = [0, 0]; cost = [0, 0, 0, 0]; first = None; nclip = 0
    def decal(r, s):
        poly, = struct.unpack('<I', u.mem_read(s + 0x24, 4)); nv, = struct.unpack('<i', u.mem_read(poly + 8, 4)); vp, = struct.unpack('<I', u.mem_read(poly + 0x10, 4))
        v = struct.unpack('<7f', u.mem_read(vp + 28 * r.randrange(nv), 28))
        dx = v[3] + r.choice([0.0, 0.0, r.uniform(-0.5, 0.5), -0.25]); dy = v[4] + r.choice([0.0, 0.0, r.uniform(-0.5, 0.5), -0.25])
        flags = r.choice([0, 0x20, 0x20, 0x1, 0x2, 0x21, 0x22])          # FDECAL_CLIPTEST, the flips (1 HFLIP, 2 VFLIP)
        return [dx, dy, r.choice([1.0, 0.5, 2.0, 0.25, 4.0, r.uniform(0.3, 3)]), flags]
    def put(slot, d, s):
        u.mem_write(slot, struct.pack('<IIfffhhh', 0, s, d[0], d[1], d[2], 3, d[3], 0))
    def orig(slot, s):
        u.mem_write(CNT, b'\0' * 4)
        v = m.call(0x054800, [0, CNT], {REG['edi']: slot, REG['edx']: s, REG['ecx']: TEXD})
        n, = struct.unpack('<i', u.mem_read(CNT, 4))
        return n, bytes(u.mem_read(v, 28 * n)), bytes(u.mem_read(slot + 0x16, 2))
    def plain(slot, s):
        u.mem_write(CNT, b'\0' * 4)
        v = m.call(m.sym['R_DecalVertsClip'], [0, slot, s, TEXD, CNT])
        n, = struct.unpack('<i', u.mem_read(CNT, 4))
        return n, bytes(u.mem_read(v, 28 * n)), bytes(u.mem_read(slot + 0x16, 2))
    def mask(res):
        """the lightmap coordinates (v[5], v[6]) of the vertices a clip edge made are not computed by the clip: in
        the original they are whatever g_DecalClipVerts held, in the cache whatever the entry held. R_DrawDecals
        never reads them: R_DecalVertsLight writes them before R_DecalMPoly, and R_DecalPoly uses x y z s t only. So
        the cache's frames are compared on x y z s t"""
        n, b, f = res
        return n, b''.join(b[28 * i:28 * i + 20] for i in range(n)), f
    def cached(slot, s):
        u.mem_write(CNT, b'\0' * 4)
        v = m.call(m.sym['R_DecalVertsClipCached'], [slot, s, TEXD, CNT])
        n, = struct.unpack('<i', u.mem_read(CNT, 4))
        return n, bytes(u.mem_read(v, 28 * n)), bytes(u.mem_read(slot + 0x16, 2))
    for i in range(N):
        s = r.choice(S); d = decal(r, s); slot = pool + 0x1C * r.randrange(4096)
        u.mem_write(TEXD + 0x10, struct.pack('<ii', r.choice([8, 16, 32, 64, 128]), r.choice([8, 16, 32, 64, 128])))
        move = r.random() < 0.5; d2 = [d[0] + r.choice([0.0, 0.125]), d[1], d[2], d[3]]
        # the plain function, one call
        put(slot, d, s); ic.start(); a = orig(slot, s); cost[0] += ic.stop()
        put(slot, d, s); ic.start(); b = plain(slot, s); cost[1] += ic.stop()
        if mask(a) != mask(b):                             # (v[5], v[6] of clip-made vertices: leftovers, see mask)
            bad[0] += 1
            if first is None: first = ('R_DecalVertsClip', d, a, b)
        nclip += a[0] > 0
        # three frames through the cache
        frames = {}
        for which in ('orig', 'new'):
            u.mem_write(flag, struct.pack('<i', 1 if which == 'new' else 0)); put(slot, d, s); res = []
            for k in range(3):
                if k == 2 and move: wr(u, slot + 8, 'f', d2[0])
                if which == 'orig': res.append(orig(slot, s))
                else:
                    ic.start(); res.append(cached(slot, s)); n = ic.stop(); cost[2 if k == 0 else 3] += n if k != 2 else 0
            frames[which] = res
        u.mem_write(flag, struct.pack('<i', 0))
        if [mask(x) for x in frames['orig']] != [mask(x) for x in frames['new']]:
            bad[1] += 1
            if first is None: first = ('cache', d, move, frames['orig'], frames['new'])
    print('  R_DecalVertsClip          %5d decals (%d with a polygon)  %3d differ  insns/call orig %5.0f  C %5.0f' % (N, nclip, bad[0], cost[0] / N, cost[1] / N))
    print('  R_DecalVertsClipCached    %5d decals x 3 frames             %3d differ  insns: miss %5.0f  hit %5.0f' % (N, bad[1], cost[2] / N, cost[3] / N))
    if first: print('    first: %s' % (first,))
    return sum(bad)
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x054800, new='R_DecalVertsClip', args=None, n=1, run=run, label=M.MAP + ' decal clipping'))
