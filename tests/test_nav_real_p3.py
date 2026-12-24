"""test_nav_real_p3.py (p3): LoadNavigationMap on the map's real .nav file (REALMAP, default de_aztec; from /home/claude/disc/MAP.SXWad,
cached in /home/claude/sx_extract like test_model_real_p4.py; never committed), original vs C, the whole mesh compared
(areas, connections, hiding spots, encounters, overlaps, the grid).  No case runs when the disc is not there.

Profile mode (instructions per function, both sides; docs/bot_cost.md):
    cd tools && PYTHONPATH=../tests python3 ../tests/test_nav_real_p3.py prof [orig|new]"""
import os, sys, struct, bisect, csv
from botlib_c24 import *
from test_nav_area_c24 import mal
from test_nav_file_c24 import empty, u32
FS = 0x438C28
def fs(e, data, file=0x1234):
    """the engine's file system with one open file; Read returns the bytes it gave (test_nav_file_c24.fs returns what
    is left after the read, which the original ignores but a buffered reader cannot)"""
    o = e.alloc(16); e.wu(o, e.vtable('IFileSystem', 60)); e.wu(FS, o); pos = [0]; n = [0]
    def rd(e, a): b = data[pos[0]:pos[0] + a[2]]; pos[0] += len(b); e.u.mem_write(a[1], b) if b else None; n[0] = len(b)
    e.virtual(o, 'IFileSystem', 'Open', file); e.virtual(o, 'IFileSystem', 'Close'); e.virtual(o, 'IFileSystem', 'Read', lambda a: n[0], fn=rd); return o
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = '/home/claude/sx_extract'
DISC = '/home/claude/disc'
sys.path.insert(0, ROOT + '/tools')
def real(archive, name):
    p = os.path.join(CACHE, archive + '__' + name.replace('\\', '_'))
    if not os.path.exists(p):
        import sxwad_extract
        if not os.path.exists(os.path.join(DISC, archive)): return None
        os.makedirs(CACHE, exist_ok=True)
        open(p, 'wb').write(sxwad_extract.extract(os.path.join(DISC, archive), name))
    return open(p, 'rb').read()
import realmap_p4 as M                       # the map: REALMAP (default de_aztec; tests/realmap_p4.py)
NAV = M.real(M.ARCH, M.NAV_NAME)            # (None: the map has no .nav; cs_training, de_training)

def _real(e):
    e.mc.maxcalls = 2_000_000                    # one call per field read (243 182 Reads) and per malloc
    empty(e); mal(e)
    n = struct.unpack_from('<I', NAV, nav_count_offset())[0]
    e.set(e.globals, 'globalvars_t', mapname=e.string(M.MAP)); fs(e, NAV, 0x1234); e.f(0x3A0698, 300.0); e.b(0x552B54, 0)
    # as test_nav_file_c24._map: NavAreaVector_Resize is tested on its own (it copies uninitialised stack here)
    p = e.alloc(0x238 * n + 4); e.wu(p, *[0] * (0x8E * n))
    e.stub('NavAreaVector_Resize', fn=lambda e, a: e.u.mem_write(0x56237C, u32(p, p + 0x238 * a[1], p + 0x238 * a[1])))
    return [e.cstr('maps\\%s.nav' % M.MAP)]
def nav_count_offset():
    o = 12                                       # magic, version, bspSize (version >= 4)
    if struct.unpack_from('<I', NAV, 4)[0] < 5: return o     # no place table before version 5 (de_corruption: 4)
    pc = struct.unpack_from('<H', NAV, o)[0]; o += 2
    for i in range(pc): o += 2 + struct.unpack_from('<H', NAV, o)[0]
    return o

def run_buffered(c):
    """the C with the Vita build's buffered reads (g_navBufferedRead = 1) against the original: the same return value
    and the same memory (the mesh), with far fewer IFileSystem::Read calls (so the call logs are not compared)"""
    mc = machine(); flag = mc.sym['g_navBufferedRead']
    e1, r1, f1, p1 = side(mc, c, 'orig', 1)
    mc.u.mem_write(flag, struct.pack('<i', 1))
    try: e2, r2, f2, p2 = side(mc, c, 'new', 1)
    finally: mc.u.mem_write(flag, struct.pack('<i', 0))
    bad = []
    if f1 or f2: bad.append('fault: %s / %s' % (f1, f2))
    if r1 != r2: bad.append('returns %d / %d' % (r1, r2))
    for pg in sorted(set(p1) | set(p2)):
        x, y = p1.get(pg) or mc.page0(pg), p2.get(pg) or mc.page0(pg)
        if x == y: continue
        for o in range(0, PG, 4):
            v, w = struct.unpack_from('<I', x, o)[0], struct.unpack_from('<I', y, o)[0]
            if v == w or ptr_equiv(mc, v, w): continue
            fv, fw = i2f(v), i2f(w)                 # the tolerance of c2lib.run (x87 vs float rounding of the portals)
            if (1e-6 < abs(fv) < 1e9 or 1e-6 < abs(fw) < 1e9) and fclose(fv, fw, c['tol'], c['atol']): continue
            bad.append('%08X: %08X / %08X' % (pg + o, v, w))
    reads = lambda e: sum(1 for k in e.log if k[0] == 'v:Read')
    print('  buffered reads: IFileSystem::Read calls %d (original) / %d (C), %d memory differences' % (reads(e1), reads(e2), len(bad)))
    for b in bad[:5]: print('    ' + b)
    return len(bad)

CASES = []
_ONLY = os.environ.get('NAV_ONLY')          # 'query': only the GetNavArea / GetNearestNavArea sweep (tools/real_maps.py runs)
if NAV:
    c = case('LoadNavigationMap', _real, n=1, mincov=60); c['count'] = 4_000_000_000; c['insns'] = True; c['label'] = M.MAP; CASES.append(c)
    b = case('LoadNavigationMap', _real, n=1); b['count'] = 4_000_000_000; b['run'] = lambda m, cc, rng: run_buffered(cc); CASES.append(b)
    # NavAreaBuildPath with the reverse-connection table (p3 round 13), 300 random pairs x 2 routes on the real mesh
    p = case('LoadNavigationMap', _real, n=1); p['count'] = 4_000_000_000; p['run'] = lambda m, cc, rng: path_sides(300); CASES.append(p)
    q = case('LoadNavigationMap', _real, n=1); q['count'] = 4_000_000_000; q['run'] = lambda m, cc, rng: query_sides(int(os.environ.get('REALSWEEP_N', 1500))); q['label'] = M.MAP + ' nav queries'; CASES.append(q)
    if _ONLY == 'query': CASES[:] = [q]

def query_sides(npts, seed=21):
    """(p4, round 3) CNavAreaGrid_GetNavArea and CNavAreaGrid_GetNearestNavArea on the real mesh, original vs C: each
    side loads the mesh with its own LoadNavigationMap, then answers the same points: the areas' corners and edges
    exactly and one ulp / 1/32 beside them, points at the area's height (GetZ) and just above / below, random points in
    the areas' boxes, the map's entity origins. Compared: the index of the area returned. Returns the number of
    differences and prints the instruction counts."""
    import random
    from inscount import InsCount
    mc = machine(); out = {}; cost = {}
    def ulp(x, k):
        b = struct.unpack('<i', struct.pack('<f', x))[0]
        if x == 0.0: return 0.0
        return struct.unpack('<f', struct.pack('<i', b + (k if x > 0 else -k)))[0]
    for which in ('orig', 'new'):
        e, rv, fault, pages = side(mc, CASES[0], which, 1)
        assert not fault, fault
        begin, end = e.ru(0x56237C), e.ru(0x56237C + 4); n = (end - begin) // 0x238; A = [begin + 0x238 * i for i in range(n)]
        r = random.Random(seed); pos = e.alloc(12); res = []; ic = InsCount(mc.u); cst = [0, 0]
        def trace(e, a):
            # the same deterministic world on both sides (the harness has no server world): a floor 40 units below
            # the start, nothing else; pHit NULL
            v1, v2 = e.rv(a[0], 3), e.rv(a[1], 3); g = v1[2] - 40.0
            f32 = lambda x: struct.unpack('<f', struct.pack('<f', x))[0]
            frac = f32((v1[2] - g) / (v1[2] - v2[2])) if v2[2] < g else 1.0
            end = [f32(v1[i] + (v2[i] - v1[i]) * frac) for i in range(3)]
            e.wu(a[4], 0, 0, 1, 0); e.f(a[4] + 0x10, frac, *end, g, 0.0, 0.0, 1.0); e.wu(a[4] + 0x30, 0, 0)
        e.engine('TraceLine', ret=0, fn=trace)
        pts = []
        for k in range(npts):
            a = r.choice(A); lo = e.rv(a + 4, 6); kind = r.random()
            if kind < 0.3:
                p = [r.choice([lo[0], lo[3]]), r.choice([lo[1], lo[4]]), r.choice([lo[2], lo[5]])]
                i = r.randrange(2); p[i] = r.choice([p[i], ulp(p[i], 1), ulp(p[i], -1), p[i] + 0.03125, p[i] - 0.03125])
                p[2] += r.choice([0.0, 0.0, 1.0, 17.0, 60.0, -1.0])
            elif kind < 0.6:
                p = [r.uniform(lo[0], lo[3]), r.uniform(lo[1], lo[4]), 0.0]
                p[2] = r.uniform(min(lo[2], lo[5]), max(lo[2], lo[5])) + r.choice([0.0, 0.03125, -0.03125, 18.0, 120.0, -5.0])
            else:
                x = r.choice([lo[0], lo[3], r.uniform(lo[0], lo[3])]); y = r.choice([lo[1], lo[4], r.uniform(lo[1], lo[4])])
                p = [x + r.choice([0.0, 0.5, -0.5, 300.0]), y, max(lo[2], lo[5]) + r.choice([0.0, 40.0, 200.0])]
            pts.append([struct.unpack('<f', struct.pack('<f', v))[0] for v in p])
        for p in pts:
            e.f(pos, *p); bl = r.choice([120.0, 300.0, 1e5]); anyz = r.choice([0, 1])
            ic.start()
            if which == 'orig': g = callr(mc, 0x180B60, {'eax': 0x3A0698, 'edi': pos}, [bl])
            else: g = call(mc, mc.sym['CNavAreaGrid_GetNavArea'], [0x3A0698, pos, bl])
            cst[0] += ic.stop(); ic.start()
            if which == 'orig': h = callr(mc, 0x180CB0, {'eax': 0x3A0698, 'ecx': pos, 'ebx': anyz}, [])
            else: h = call(mc, mc.sym['CNavAreaGrid_GetNearestNavArea'], [0x3A0698, pos, anyz])
            cst[1] += ic.stop()
            idx = lambda q: (q - begin) // 0x238 if q else -1
            res.append((idx(g), idx(h)))
        out[which] = (res, pts); cost[which] = cst
    bad = [0, 0]
    for k, (x, y) in enumerate(zip(out['orig'][0], out['new'][0])):
        for j in range(2):
            if x[j] != y[j]:
                bad[j] += 1
                if bad[j] <= 3: print('  %s at %s: area %d / %d' % (('GetNavArea', 'GetNearestNavArea')[j], out['orig'][1][k], x[j], y[j]))
    nn = len(out['orig'][0])
    print('  CNavAreaGrid_GetNavArea         %5d points  %4d differ  insns/call orig %6.0f  C %6.0f' % (nn, bad[0], cost['orig'][0] / nn, cost['new'][0] / nn))
    print('  CNavAreaGrid_GetNearestNavArea  %5d points  %4d differ  insns/call orig %6.0f  C %6.0f' % (nn, bad[1], cost['orig'][1] / nn, cost['new'][1] / nn))
    return bad[0] + bad[1]

def profile(which):
    """instructions per function of one LoadNavigationMap on the real file (UC_HOOK_BLOCK, capstone counts)"""
    import capstone
    mc = machine(); u = mc.u
    starts = sorted((int(r['addr'], 16), r['name']) for r in csv.DictReader(open(ROOT + '/ghidra/export/functions.tsv'), delimiter='\t'))
    starts += sorted((a, n) for n, a in mc.sym.items() if a >= 0x10000000)
    starts.sort(); keys = [s[0] for s in starts]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); ncache = {}; per = {}
    def blk(u, a, sz, ud):
        k = (a, sz); n = ncache.get(k)
        if n is None: n = ncache[k] = sum(1 for _ in md.disasm_lite(bytes(u.mem_read(a, sz)), a))
        i = bisect.bisect_right(keys, a) - 1; nm = starts[i][1] if i >= 0 else '?'
        per[nm] = per.get(nm, 0) + n
    h = u.hook_add(UC_HOOK_BLOCK, blk); u.ctl_flush_tb()
    import time; t0 = time.time()
    try: e, rv, fault, pages = side(mc, CASES[0], which, 1)
    finally: u.hook_del(h)
    tot = sum(per.values())
    print('%s side: %s, returned %d, %.1f M instructions (%.0f s host)' % (which, fault or 'ok', rv, tot / 1e6, time.time() - t0))
    for nm, n in sorted(per.items(), key=lambda x: -x[1])[:25]: print('  %10.2f M  %5.1f %%  %s' % (n / 1e6, 100.0 * n / tot, nm))

def call(mc, addr, args, count=500_000_000):
    """call a C function (cdecl) of the image on the machine as it is now; returns eax"""
    import difftest as _dd
    u = mc.u; sp = _dd.STACK_TOP - 0x1000
    for a in reversed(args): sp -= 4; u.mem_write(sp, struct.pack('<I', (f2i(a) if isinstance(a, float) else a) & 0xFFFFFFFF))
    sp -= 4; u.mem_write(sp, struct.pack('<I', _dd.RET))
    u.reg_write(UC_X86_REG_ESP, sp); u.reg_write(UC_X86_REG_FPCW, 0x37F)
    u.emu_start(addr, _dd.RET, count=count)
    return u.reg_read(UC_X86_REG_EAX)

def callr(mc, addr, regs, stack, count=500_000_000):
    """call an original function with register arguments (LTCG) and stack arguments (cdecl: the caller pops)"""
    import difftest as _dd
    u = mc.u; sp = _dd.STACK_TOP - 0x1000
    for a in reversed(stack): sp -= 4; u.mem_write(sp, struct.pack('<I', (f2i(a) if isinstance(a, float) else a) & 0xFFFFFFFF))
    sp -= 4; u.mem_write(sp, struct.pack('<I', _dd.RET))
    for r, v in regs.items(): u.reg_write(R[r], v & 0xFFFFFFFF)
    u.reg_write(UC_X86_REG_ESP, sp); u.reg_write(UC_X86_REG_FPCW, 0x37F)
    u.emu_start(addr, _dd.RET, count=count)
    return u.reg_read(UC_X86_REG_EAX)

def path_sides(npairs, seed=11):
    """NavAreaBuildPath on de_aztec, original vs C (the C with the reverse-connection table on): for npairs random
    start / goal pairs and both route types, the result, the closest area and the whole area array (parents, costs,
    open-list links, markers) plus m_openList / m_masterMarker after every search.  Returns the number of differences."""
    import random
    mc = machine(); out = {}
    for which in ('orig', 'new'):
        e, rv, fault, pages = side(mc, CASES[0], which, 1)
        assert not fault, fault
        begin, end = e.ru(0x56237C), e.ru(0x56237C + 4); n = (end - begin) // 0x238; A = [begin + 0x238 * i for i in range(n)]
        from test_nav_area_c24 import cost
        c = cost(e); closest = e.alloc(4); goalpos = e.alloc(12)
        if which == 'new':
            mc.u.mem_write(mc.sym['g_navConnCache'], struct.pack('<i', 1)); call(mc, mc.sym['NavConnCacheBuild'], [])
        r = random.Random(seed); res = []
        try:
            for k in range(npairs):
                for route in (0, 1):
                    e.wu(c + 4, route)
                    s, g = r.choice(A), r.choice(A); usepos = r.random() < 0.3
                    if usepos: lo = e.rv(g + 4, 6); e.f(goalpos, r.uniform(lo[0], lo[3]), r.uniform(lo[1], lo[4]), lo[2])
                    gp = goalpos if usepos else 0
                    e.wu(closest, 0)
                    if which == 'orig': ok = callr(mc, 0x17A9F0, {'ecx': s, 'eax': gp}, [g, c, closest]) & 0xFF
                    else: ok = call(mc, mc.sym['NavAreaBuildPath'], [s, g, gp, c, closest]) & 0xFF
                    res.append((ok, e.ru(closest), bytes(mc.u.mem_read(begin, end - begin)), e.ru(0x552B50), e.ru(0x38070C)))
        finally: mc.u.mem_write(mc.sym['g_navConnCache'], struct.pack('<i', 0))
        out[which] = (res, begin)
    bad = 0
    for k, (x, y) in enumerate(zip(out['orig'][0], out['new'][0])):
        if x == y: continue
        d = []
        if x[:2] != y[:2]: d.append('result / closest %s / %s' % (x[:2], y[:2]))
        if x[3:] != y[3:]: d.append('open list / marker %s / %s' % (x[3:], y[3:]))
        for o in range(0, len(x[2]), 4):
            v, w = struct.unpack_from('<I', x[2], o)[0], struct.unpack_from('<I', y[2], o)[0]
            if v == w: continue
            fv, fw = i2f(v), i2f(w)
            if (1e-6 < abs(fv) < 1e9 or 1e-6 < abs(fw) < 1e9) and fclose(fv, fw): continue
            d.append('area %d +%03X: %08X / %08X' % (o // 0x238, o % 0x238, v, w))
        if d:
            bad += 1
            if bad <= 3: print('  search %d (%s route): %s' % (k // 2, ('fastest', 'safest')[k % 2], '; '.join(d[:4])))
    print('  NavAreaBuildPath on de_aztec: %d searches (%d pairs x 2 routes), %d differ' % (len(out['orig'][0]), npairs, bad))
    return bad

def profile_bot(npairs=40, conncache=0):
    """per-call cost of the mesh queries a bot think frame makes, on the real de_aztec mesh (C side): A* path searches
    (NavAreaBuildPath with the bots' PathCost, fastest and safest route), the area under a point (GetNavArea)"""
    import capstone, random
    from test_nav_area_c24 import cost
    mc = machine(); u = mc.u
    e, rv, fault, pages = side(mc, CASES[0], 'new', 1)
    assert not fault, fault
    begin, end = e.ru(0x56237C), e.ru(0x56237C + 4); n = (end - begin) // 0x238; A = [begin + 0x238 * i for i in range(n)]
    c = cost(e)                                              # a bot and its PathCost, as test_nav_area_c24 builds them
    mc.u.mem_write(mc.sym['g_navConnCache'], struct.pack('<i', conncache)); call(mc, mc.sym['NavConnCacheBuild'], [])
    starts = sorted((a, nm) for nm, a in mc.sym.items() if a >= 0x10000000); keys = [s[0] for s in starts]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); ncache = {}; per = {}; tot = [0]
    def blk(u, a, sz, ud):
        k = (a, sz); m = ncache.get(k)
        if m is None: m = ncache[k] = sum(1 for _ in md.disasm_lite(bytes(u.mem_read(a, sz)), a))
        i = bisect.bisect_right(keys, a) - 1; nm = starts[i][1] if i >= 0 else '?'
        per[nm] = per.get(nm, 0) + m; tot[0] += m
    h = u.hook_add(UC_HOOK_BLOCK, blk, begin=0x10000000, end=0x11000000); u.ctl_flush_tb()
    r = random.Random(7)
    try:
        for route in (0, 1):
            e.wu(c + 4, route); per.clear(); tot[0] = 0; found = 0; samples = []
            for i in range(npairs):
                t0 = tot[0]
                found += call(mc, mc.sym['NavAreaBuildPath'], [r.choice(A), r.choice(A), 0, c, 0]) & 0xFF
                samples.append(tot[0] - t0)
            samples.sort()
            print('NavAreaBuildPath, %s route: %d searches (%d found), instructions per search: median %.0f k, max %.0f k' % (
                ('fastest', 'safest')[route], npairs, found, samples[len(samples) // 2] / 1e3, samples[-1] / 1e3))
            for nm, m in sorted(per.items(), key=lambda x: -x[1])[:8]: print('    %5.1f %%  %s' % (100.0 * m / tot[0], nm))
        per.clear(); tot[0] = 0; pos = e.alloc(12)
        for i in range(1000):
            a = r.choice(A); lo = e.rv(a + 4, 6); e.f(pos, r.uniform(lo[0], lo[3]), r.uniform(lo[1], lo[4]), lo[2] + 10.0)
            call(mc, mc.sym['CNavAreaGrid_GetNavArea'], [0x3A0698, pos, 120.0])
        print('CNavAreaGrid_GetNavArea: %.0f instructions per call (1000 points on areas)' % (tot[0] / 1000.0))
    finally: u.hook_del(h); mc.u.mem_write(mc.sym['g_navConnCache'], struct.pack('<i', 0))

def round_start(conncache):
    """the A* part of a round start on de_aztec: 9 bots (5 T at info_player_deathmatch, 4 CT at info_player_start, from the
    map's entities), each as IdleState's "run to the closest bomb site" does it: CCSBotManager_GetClosestZoneByTravel
    (NavAreaTravelDistance to each func_bomb_target's first area, safest route) then the path to the closer one.
    Returns the instructions of the C side (the harness cannot drive the rest of a think: engine, traces)."""
    import re, capstone
    import sxwad_extract
    bsp = sxwad_extract.extract(os.path.join(DISC, M.ARCH), 'maps\\%s.bsp' % M.MAP)
    o, l = struct.unpack_from('<ii', bsp, 4); E = [dict(re.findall(r'"([^"]+)" "([^"]*)"', b)) for b in bsp[o:o + l].decode('latin1').split('}')]
    mo = struct.unpack_from('<i', bsp, 4 + 8 * 14)[0]
    zones = [(struct.unpack_from('<3f', bsp, mo + 64 * int(x['model'][1:])), struct.unpack_from('<3f', bsp, mo + 64 * int(x['model'][1:]) + 12)) for x in E if x.get('classname') == 'func_bomb_target']
    spawns = [[float(v) for v in x['origin'].split()] for x in E if x.get('classname') == 'info_player_deathmatch'][:5] + \
             [[float(v) for v in x['origin'].split()] for x in E if x.get('classname') == 'info_player_start'][:4]
    mc = machine(); u = mc.u
    e, rv, fault, pages = side(mc, CASES[0], 'new', 1)
    begin, end = e.ru(0x56237C), e.ru(0x56237C + 4); n = (end - begin) // 0x238; A = [begin + 0x238 * i for i in range(n)]
    za = []
    for lo, hi in zones:                                 # DetermineMapScenario: the first area of the list in the zone box (z -50 / +50)
        lo = [lo[0], lo[1], lo[2] - 50]; hi = [hi[0], hi[1], hi[2] + 50]
        for a in A:
            r = e.rv(a + 4, 6)
            if all(r[3 + k] >= lo[k] and r[k] <= hi[k] for k in range(3)): za.append(a); break
    from test_nav_area_c24 import cost
    c = cost(e); e.wu(c + 4, 1); pos = e.alloc(12)
    mc.u.mem_write(mc.sym['g_navConnCache'], struct.pack('<i', conncache)); call(mc, mc.sym['NavConnCacheBuild'], [])
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); ncache = {}; tot = [0]
    def blk(u, a, sz, ud):
        k = (a, sz); m = ncache.get(k)
        if m is None: m = ncache[k] = sum(1 for _ in md.disasm_lite(bytes(u.mem_read(a, sz)), a))
        tot[0] += m
    h = u.hook_add(UC_HOOK_BLOCK, blk, begin=0x10000000, end=0x11000000); u.ctl_flush_tb()
    try:
        for sp in spawns:
            e.f(pos, *sp); start = call(mc, mc.sym['CNavAreaGrid_GetNavArea'], [0x3A0698, pos, 120.0])
            d = [i2f(call(mc, mc.sym['NavAreaTravelDistance'], [start, z, c]) and 0) for z in za]     # (the float result is in st0)
            call(mc, mc.sym['NavAreaBuildPath'], [start, za[0], 0, c, 0])
        astar = tot[0]; tot[0] = 0
        for k in range(4):                                # the CTs: GuardRandomZone -> HideNearArea -> FindNearbyHidingSpot
            z = za[k % len(za)]; r6 = e.rv(z + 4, 6); e.f(pos, (r6[0] + r6[3]) / 2, (r6[1] + r6[4]) / 2, r6[2])
            call(mc, mc.sym['FindNearbyHidingSpot'], [e.ru(c), pos, z, 750.0 + 250.0 * k, 0, 0])
        hide = tot[0]; tot[0] = astar
    finally: u.hook_del(h); mc.u.mem_write(mc.sym['g_navConnCache'], struct.pack('<i', 0))
    print('round start, 4 x FindNearbyHidingSpot (750..1500 units around the bomb sites): %.2f M instructions' % (hide / 1e6))
    print('round start, A* part (9 bots x 2 travel distances + 1 path, %d zones, table %s): %.2f M instructions' % (len(za), 'on' if conncache else 'off', tot[0] / 1e6))

if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'round':
    round_start(int(sys.argv[2]) if len(sys.argv) > 2 else 0)
if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'prof':
    profile(sys.argv[2] if len(sys.argv) > 2 else 'new')
if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'bot':
    profile_bot(conncache=int(sys.argv[2]) if len(sys.argv) > 2 else 0)
