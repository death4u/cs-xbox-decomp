"""test_geom_real_p4.py (p4, round 3): a real-data fidelity sweep of the geometry functions, original vs C bit for bit
on a real map (REALMAP, default de_aztec), loaded once by the original (as test_lightcache_real_p4). The inputs come
from the map itself, where float vs x87-extended differences show:
  - points: the BSP's vertices (on several planes at once), the vertices nudged by one ulp, 1/32 and 1/8 along each
    axis, points projected onto slanted node planes (within rounding of the plane), entity origins and random points
  - rays: vertex to vertex, origin to vertex, axis-aligned rays through vertices (and 1 ulp beside them), rays almost
    tangent to slanted planes (start on the plane, end along it with a tiny normal offset), player steps, long sight
    lines
  - boxes: the nodes' and leaves' own bounds, boxes around vertices and origins, boxes touching a plane
Functions: Mod_PointInLeaf, SV_HullPointContents, PM_HullPointContents (hulls 0-3), SV_RecursiveHullCheck and
PM_RecursiveHullCheck (hulls 0-3), BoxOnPlaneSide (every real node plane), R_CullBox (frustums from entity origins),
R_LightPoint. Prints one line per function: cases, differences, instructions per call (original / C)."""
import struct, random, math, re, os
from w10env import *
import test_lightcache_real_p4 as LC
import test_model_real_p4 as R
import realmap_p4 as M
from difftest import REG
from w3lib import cstr
TR = SCRATCH + 0x400; P1 = SCRATCH + 0x300; P2 = SCRATCH + 0x310; RES = SCRATCH + 0x200
BMIN = SCRATCH + 0x340; BMAX = SCRATCH + 0x350; PLANE = SCRATCH + 0x360
FRUSTUM = 0x6E8840
def f32(x): return struct.unpack('<f', struct.pack('<f', x))[0]
def ulp(x, k):
    """x moved by k ulps (float)"""
    b = struct.unpack('<i', struct.pack('<f', x))[0]
    if x == 0.0: return struct.unpack('<f', struct.pack('<i', abs(k)))[0] * (1 if k > 0 else -1)
    b += k if x > 0 else -k
    return struct.unpack('<f', struct.pack('<i', b))[0]
def rd(u, a, fmt): return struct.unpack('<' + fmt, u.mem_read(a, struct.calcsize('<' + fmt)))
class World:
    def __init__(self, u):
        self.verts = [list(v) for v in struct.iter_unpack('<3f', R.lump_of(3))]
        self.planes = [(list(p[:3]), p[3], p[4]) for p in struct.iter_unpack('<4fi', R.lump_of(1))]
        self.org = LC.origins()
        self.nnodes, self.nodes = rd(u, MOD + 0xA0, 'iI'); self.nleafs, self.leafs = rd(u, MOD + 0x88, 'iI')
        self.nplanes, self.mplanes = rd(u, MOD + 0x80, 'iI')
        self.nodebox = [rd(u, self.nodes + 0x34 * i + 8, '6f') for i in range(self.nnodes)]
        self.leafbox = [rd(u, self.leafs + 0x3C * i + 8, '6f') for i in range(self.nleafs)]
        lo = [min(v[i] for v in self.verts) for i in range(3)]; hi = [max(v[i] for v in self.verts) for i in range(3)]
        self.lo, self.hi = lo, hi
    def slanted(self, r):
        for _ in range(50):
            n, d, t = r.choice(self.planes)
            if t >= 3: return n, d
        return [0.0, 0.0, 1.0], 0.0
    def onplane(self, r):
        n, d = self.slanted(r); q = r.choice(self.verts)
        k = sum(n[i] * q[i] for i in range(3)) - d
        return [f32(q[i] - k * n[i] + r.uniform(-64, 64) * (n[(i + 1) % 3] if r.random() < 0.5 else 0)) for i in range(3)], n, d
    def point(self, r):
        k = r.random(); v = list(r.choice(self.verts))
        if k < 0.25: return v
        if k < 0.5:
            i = r.randrange(3); v[i] = r.choice([ulp(v[i], 1), ulp(v[i], -1), v[i] + 0.03125, v[i] - 0.03125, v[i] + 0.125, v[i] - 0.125]); return v
        if k < 0.7:
            p, n, d = self.onplane(r)
            if r.random() < 0.3: p = [f32(p[i] + n[i] * r.choice([1e-4, -1e-4, 0.03125, -0.03125])) for i in range(3)]
            return p
        if k < 0.85 and self.org: o = list(r.choice(self.org)); return [f32(o[i] + r.choice([0, 0, r.uniform(-40, 40)])) for i in range(3)]
        return [f32(r.uniform(self.lo[i], self.hi[i])) for i in range(3)]
    def ray(self, r):
        k = r.random()
        if k < 0.2: return self.point(r), self.point(r)
        if k < 0.35:
            v = list(r.choice(self.verts)); i = r.randrange(3); L = r.choice([8, 64, 512, 4096])
            if r.random() < 0.5: j = (i + 1) % 3; v[j] = r.choice([ulp(v[j], 1), ulp(v[j], -1), v[j]])
            a = list(v); b = list(v); a[i] -= L; b[i] += L
            return (a, b) if r.random() < 0.5 else (b, a)
        if k < 0.55:
            p, n, d = self.onplane(r)
            t = [n[1], -n[0], 0.0] if abs(n[2]) < 0.9 else [0.0, n[2], -n[1]]
            L = r.choice([16, 128, 1024]); e = r.choice([0.0, 1e-4, -1e-4, 0.03125, -0.03125, 0.01])
            q = [f32(p[i] + t[i] * L + n[i] * e) for i in range(3)]
            return (p, q) if r.random() < 0.5 else (q, p)
        if k < 0.75 and self.org:
            o = list(r.choice(self.org)); d = [r.uniform(-24, 24), r.uniform(-24, 24), r.uniform(-18, 18)]
            return o, [f32(o[i] + d[i]) for i in range(3)]
        if k < 0.9 and self.org: return list(r.choice(self.org)), list(r.choice(self.verts))
        a = self.point(r); return a, [f32(a[i] + r.uniform(-4096, 4096)) for i in range(3)]
    def box(self, r):
        k = r.random()
        if k < 0.35: b = r.choice(self.nodebox)
        elif k < 0.6: b = r.choice(self.leafbox)
        else:
            c = self.point(r); s = [r.choice([0, 16, 36, 1, 1e-3]) for _ in range(3)]
            b = [f32(c[i] - s[i]) for i in range(3)] + [f32(c[i] + s[i]) for i in range(3)]
        return list(b[:3]), list(b[3:])
def wv(u, a, v): u.mem_write(a, struct.pack('<3f', *v))
def plane_of(u, w, r):
    """a real node plane (as loaded, type and signbits), sometimes a frustum-like one"""
    i = r.randrange(w.nplanes); return w.mplanes + 20 * i
TRACE0 = lambda e: struct.pack('<5i', 1, 0, 0, 0, 0x3F800000) + struct.pack('<3f', *e) + b'\0' * 0x20
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    LC.loaded(m); u = m.u; w = World(u); r = random.Random(3)
    from inscount import InsCount
    ic = InsCount(u); N = int(os.environ.get('REALSWEEP_N', c.get('ncase', 1500))); total = 0
    wr(u, 0x5EF8F0, 'I', MOD); wr(u, 0x778A68, 'I', MOD)
    only = os.environ.get('GEOM_ONLY')               # a comma list of name prefixes (to rerun a few)
    def compare(name, setup, sides, reads, n=N):
        nonlocal total
        if only and not any(name.startswith(x) for x in only.split(',')): return
        bad = 0; cost = {'orig': 0, 'new': 0}; first = None
        for i in range(n):
            st = setup(r); res = {}
            for which in ('orig', 'new'):
                pre = st.get('pre')
                if pre: pre()
                ic.start(); eax = sides[which](st); cost[which] += ic.stop()
                res[which] = (eax, b''.join(bytes(u.mem_read(a, k)) for a, k in reads))
            if res['orig'] != res['new']:
                bad += 1
                if first is None: first = (st.get('desc'), res['orig'], res['new'])
        total += bad
        print('  %-26s %5d cases  %4d differ  insns/call orig %6.0f  C %6.0f' % (name, n, bad, cost['orig'] / n, cost['new'] / n))
        if first: print('    first: %s\n      orig %s\n      C    %s' % (first[0], first[1], (first[2])))
    # Mod_PointInLeaf (esi = p, edi = model)
    def s_pil(r):
        p = w.point(r); wv(u, P1, p); return {'desc': p}
    compare('Mod_PointInLeaf', s_pil, {'orig': lambda s: m.call(0x048DB0, [], {REG['esi']: P1, REG['edi']: MOD}),
                                       'new': lambda s: m.call(m.sym['Mod_PointInLeaf'], [P1, MOD])}, [])
    # hull point contents (hulls 0-3)
    def s_hpc(r):
        h = r.randrange(4); p = w.point(r); wv(u, P1, p); hull = MOD + 0xD0 + 0x28 * h
        return {'desc': (h, p), 'hull': hull, 'first': rd(u, hull + 8, 'i')[0]}
    compare('SV_HullPointContents', s_hpc, {'orig': lambda s: m.call(0x0B7B80, [], {REG['edi']: s['hull'], REG['eax']: s['first'], REG['ebx']: P1}),
                                            'new': lambda s: m.call(m.sym['SV_HullPointContents'], [s['hull'], s['first'], P1])}, [])
    compare('PM_HullPointContents', s_hpc, {'orig': lambda s: m.call(0x074F70, [s['hull'], s['first'], P1]),
                                            'new': lambda s: m.call(m.sym['PM_HullPointContents'], [s['hull'], s['first'], P1])}, [])
    # hull traces
    def s_rhc(r):
        h = r.randrange(4); a, b = w.ray(r); hull = MOD + 0xD0 + 0x28 * h
        def pre(): wv(u, P1, a); wv(u, P2, b); u.mem_write(TR, TRACE0(b))
        return {'desc': (h, a, b), 'hull': hull, 'first': rd(u, hull + 8, 'i')[0], 'pre': pre}
    for nm, addr in (('SV_RecursiveHullCheck', 0x0B7E80), ('PM_RecursiveHullCheck', 0x0762D0)):
        compare(nm, s_rhc, {'orig': (lambda a: lambda s: m.call(a, [s['hull'], s['first'], 0, 0x3F800000, P1, P2, TR]))(addr),
                            'new': (lambda nm: lambda s: m.call(m.sym[nm], [s['hull'], s['first'], 0, 0x3F800000, P1, P2, TR]))(nm)}, [(TR, 0x38)])
    # BoxOnPlaneSide (ecx = emins, eax = emaxs, esi = plane) on real node planes; boxes touching the plane too
    def s_bops(r):
        pl = plane_of(u, w, r); lo, hi = w.box(r)
        if r.random() < 0.3:                                   # a box with a corner on the plane
            n = rd(u, pl, '3f'); d = rd(u, pl + 12, 'f')[0]
            c = [f32(x) for x in w.onplane(r)[0]] if False else None
            k = sum(n[i] * lo[i] for i in range(3)) - d
            lo = [f32(lo[i] - k * n[i]) for i in range(3)]; hi = [max(hi[i], lo[i]) for i in range(3)]
        wv(u, BMIN, lo); wv(u, BMAX, hi); return {'desc': (lo, hi, rd(u, pl, '4f2B')), 'pl': pl}
    compare('BoxOnPlaneSide', s_bops, {'orig': lambda s: m.call(0x066AC0, [], {REG['ecx']: BMIN, REG['eax']: BMAX, REG['esi']: s['pl']}),
                                       'new': lambda s: m.call(m.sym['BoxOnPlaneSide'], [BMIN, BMAX, s['pl']])}, [], n=3 * N)
    # R_CullBox (edi = mins, ebx = maxs) against a frustum built at an entity origin
    def frustum(r):
        o = list(r.choice(w.org)) if w.org else w.point(r); yaw = r.uniform(0, 2 * math.pi); pitch = r.uniform(-0.6, 0.6); fov = math.radians(r.choice([90, 74, 45]))
        fwd = [math.cos(pitch) * math.cos(yaw), math.cos(pitch) * math.sin(yaw), -math.sin(pitch)]
        out = b''
        for sgn, ax in ((1, 0), (-1, 0), (1, 1), (-1, 1)):
            a = sgn * (math.pi / 2 - fov / 2)
            if ax == 0: n = [fwd[0] * math.cos(a) - fwd[1] * math.sin(a), fwd[0] * math.sin(a) + fwd[1] * math.cos(a), fwd[2]]
            else: n = [fwd[0], fwd[1], fwd[2] * math.cos(a) + math.sin(a) * sgn]
            l = math.sqrt(sum(x * x for x in n)); n = [f32(x / l) for x in n]
            d = f32(sum(n[i] * o[i] for i in range(3)))
            sb = sum(1 << i for i in range(3) if n[i] < 0)
            out += struct.pack('<4f4B', *n, d, 5, sb, 0, 0)
        u.mem_write(FRUSTUM, out)
    def s_cull(r):
        lo, hi = w.box(r); wv(u, BMIN, lo); wv(u, BMAX, hi)
        return {'desc': (lo, hi), 'pre': None}
    fr = random.Random(9)
    for k in range(10):
        frustum(fr)
        compare('R_CullBox (frustum %d)' % k, s_cull, {'orig': lambda s: m.call(0x04C320, [], {REG['edi']: BMIN, REG['ebx']: BMAX}) & 0xFF,
                                                         'new': lambda s: m.call(m.sym['R_CullBox'], [BMIN, BMAX]) & 0xFF}, [], n=N // 5)
    # SurfaceAtPoint on the world nodes (cdecl): the map's rays, the sky test's long rays, rain-like vertical rays
    def s_sap(r):
        k = r.random()
        if k < 0.5: a, b = w.ray(r)
        elif k < 0.75:
            a = w.point(r); sv = [r.uniform(-0.6, 0.6), r.uniform(-0.6, 0.6), -1.0]; b = [f32(a[i] - sv[i] * 8192) for i in range(3)]
        else:
            a = w.point(r); b = [a[0], a[1], 8000.0]
        def pre(): wv(u, P1, a); wv(u, P2, b)
        return {'desc': (a, b), 'pre': pre}
    compare('SurfaceAtPoint', s_sap, {'orig': lambda s: m.call(0x0770C0, [MOD, w.nodes, P1, P2]),
                                      'new': lambda s: m.call(m.sym['SurfaceAtPoint'], [MOD, w.nodes, P1, P2])}, [])
    # R_LightPoint (eax = p, esi = result)
    import test_lightcache_real_p4 as L2
    def s_lp(r):
        p = w.point(r)
        def pre():
            wv(u, P1, p); u.mem_write(RES, b'\xcc' * 16); u.mem_write(0x6E88B0, b'\x5a' * 12); wr(u, 0x6E88A8, 'I', 0x5A5A5A5A)
        L2.styles(random.Random(len(str(p))), u)
        return {'desc': p, 'pre': pre}
    wr(u, m.sym['g_lightCache'], 'i', 0)
    compare('R_LightPoint', s_lp, {'orig': lambda s: m.call(0x04BF10, [], {REG['eax']: P1, REG['esi']: RES}),
                                   'new': lambda s: m.call(m.sym['R_LightPoint'], [RES, P1])}, [(RES, 16), (0x6E88B0, 12), (0x6E88A8, 4)])
    return total
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x048DB0, new='Mod_PointInLeaf', args=None, n=1, run=run, label=M.MAP + ' geometry sweep'))
