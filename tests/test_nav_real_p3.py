"""test_nav_real_p3.py (p3): LoadNavigationMap on de_aztec's real .nav file (from /home/claude/disc/de_aztec.SXWad,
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
NAV = real('de_aztec.SXWad', 'D:\\cstrike\\maps\\de_aztec.nav')

def _real(e):
    e.mc.maxcalls = 2_000_000                    # one call per field read (243 182 Reads) and per malloc
    empty(e); mal(e)
    n = struct.unpack_from('<I', NAV, nav_count_offset())[0]
    e.set(e.globals, 'globalvars_t', mapname=e.string('de_aztec')); fs(e, NAV, 0x1234); e.f(0x3A0698, 300.0); e.b(0x552B54, 0)
    # as test_nav_file_c24._map: NavAreaVector_Resize is tested on its own (it copies uninitialised stack here)
    p = e.alloc(0x238 * n + 4); e.wu(p, *[0] * (0x8E * n))
    e.stub('NavAreaVector_Resize', fn=lambda e, a: e.u.mem_write(0x56237C, u32(p, p + 0x238 * a[1], p + 0x238 * a[1])))
    return [e.cstr('maps\\de_aztec.nav')]
def nav_count_offset():
    o = 12; pc = struct.unpack_from('<H', NAV, o)[0]; o += 2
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
if NAV:
    c = case('LoadNavigationMap', _real, n=1, mincov=60); c['count'] = 4_000_000_000; CASES.append(c)
    b = case('LoadNavigationMap', _real, n=1); b['count'] = 4_000_000_000; b['run'] = lambda m, cc, rng: run_buffered(cc); CASES.append(b)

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

def profile_bot(npairs=40):
    """per-call cost of the mesh queries a bot think frame makes, on the real de_aztec mesh (C side): A* path searches
    (NavAreaBuildPath with the bots' PathCost, fastest and safest route), the area under a point (GetNavArea)"""
    import capstone, random
    from test_nav_area_c24 import cost
    mc = machine(); u = mc.u
    e, rv, fault, pages = side(mc, CASES[0], 'new', 1)
    assert not fault, fault
    begin, end = e.ru(0x56237C), e.ru(0x56237C + 4); n = (end - begin) // 0x238; A = [begin + 0x238 * i for i in range(n)]
    c = cost(e)                                              # a bot and its PathCost, as test_nav_area_c24 builds them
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
    finally: u.hook_del(h)

if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'prof':
    profile(sys.argv[2] if len(sys.argv) > 2 else 'new')
if __name__ == '__main__' and len(sys.argv) > 1 and sys.argv[1] == 'bot':
    profile_bot()
