"""functions the other rounds left over: the dirty disc screen, vector::_Xlen, a CNavArea vector and CCSBot::MoveTowardsPosition"""
from botlib_c24 import *
import test_nav_containers_c24 as nc
def symbol(e, name): return e.mc.sym.get(name) or e.mc.sym['c2o_' + name]      # library functions are thunks
def leave(e, name, nth=1):
    """a function that never returns: its nth call ends the test (the caller's return address and stack are restored)"""
    a, rt, conv, args = SIGS[name]; k = [0]; own = symbol(e, name)
    def h(cb):
        def f(u):
            cb(u); k[0] += 1
            if k[0] == nth: u.reg_write(UC_X86_REG_ESP, c2lib._d.STACK_TOP - 0x1000); u.reg_write(UC_X86_REG_EIP, RET)
        return f
    e.mc.hook(a, h(e._mk(name, rt, args, conv, None, 0)))
    if own != a: e.mc.hook(own, h(e._mk(name, rt, [('s', t) for l, t in args], 'c', None, 0)))
def words(e, a, n): e.log[-1][1].extend(('i', x) for x in struct.unpack('<%dI' % n, bytes(e.u.mem_read(a, 4 * n))))
def d3d(e):
    """the variables of the Direct3D library (314000-318000) are outside the memory c2lib watches: watch them too"""
    if not hasattr(e.mc, 'd3d'): e.mc.d3d = e.u.hook_add(UC_HOOK_MEM_WRITE, e.mc._w, begin=0x314000, end=0x317FFF); e.u.ctl_flush_tb()
    def w(a, *v): e.u.mem_write(a, struct.pack('<%dI' % len(v), *v)); [e.mc.dirty.add(p) for p in range(a & ~0xFFF, a + 4 * len(v), 0x1000)]
    return w
def _screen(e):
    w = d3d(e)
    e.stub('DirtyDisc_LoadTexture'); e.b(0x55272C, flip(e, .8)); e.wu(0x527488, e.r.randrange(4, 12) << 20 | e.r.randrange(4, 12) << 24 | 0x10C2A); w(0x316FE8, flip(e) * 0x314B40); w(0x316FF0, e.r.getrandbits(32) & 0xFFFF)
    w(0x314930, *[0x99] * 128); w(0x316FF8, *[0x99] * 164)
    e.stub('D3D_CreateDevice', fn=lambda e, a: words(e, a[1], 17)); e.stub('D3DDevice_Reset', fn=lambda e, a: words(e, a[0], 17))
    def quad(e, a): e.log[-1][1].extend(('f' if i % 8 in (0, 1, 2, 3, 6, 7) else 'i', c2lib.i2f(x) if i % 8 in (0, 1, 2, 3, 6, 7) else x) for i, x in enumerate(struct.unpack('<32I', bytes(e.u.mem_read(a[2], 128)))))
    e.stub('D3DDevice_DrawVerticesUP', fn=quad); e.stub('SetThreadPriority_xb', 1)
    for n in SIGS:
        if n.startswith('D3DDevice_Set') or n in ('D3DDevice_Clear', 'D3DDevice_Swap'): e.stub(n)
    leave(e, 'Sleep_xb', 3); return []
def _throw(e):
    mal = e.alloc(64); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], mal); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
    a, rt, conv, args = SIGS['CxxThrowException']
    def look(e, r):                          # the exception: virtual table, what(), flag and the message
        o = r[0]; w = struct.unpack('<10I', bytes(e.u.mem_read(o, 40))); size, cap = w[8], w[9]; t = bytes(e.u.mem_read(w[4] if cap >= 16 else o + 16, size)); e.log[-1][1].extend([('i', w[0]), ('i', w[1]), ('i', w[2]), ('s', t), ('i', cap)])
    leave(e, 'CxxThrowException'); f = [e.mc.act[a], e.mc.act[symbol(e, 'CxxThrowException')]]
    def wrap(cb):
        def g(u): r = struct.unpack('<2I', bytes(u.mem_read(u.reg_read(UC_X86_REG_ESP) + 4, 8))); cb(u); look(e, r)
        return g
    e.mc.act[a] = wrap(f[0]); e.mc.act[symbol(e, 'CxxThrowException')] = wrap(f[1]); return []
def _resize(e):
    x = nc.other(e); v = [e.ru(x + 4 * i) for i in range(142)]
    if flip(e, .15): nc.empty(e); nc.mal(e); e.b(0x552B54, 1); n = 0
    else: _, L = nc.areas(e, spare=e.r.choice([0, 1, 5])); n = len(L)
    return [0x562378, e.r.choice([0, max(n - 1, 0), n, n, n + 1, n + 3]), *v]
def _towards(e):
    b = csbot(e, m_isRunning=flip(e) * 1, m_isJumpCrouching=flip(e, .1) * 1); o = e.rv(e.pev(b) + 8); y = uni(e, -10, 370); e.set(e.pev(b), 'entvars_t', v_angle=[0.0, y, 0.0], movetype=e.r.choice([3, 3, 3, 3, 3, 5])); e.wu(0x7D6D4C, flip(e, .1) * 1)
    a = navarea(e); e.b(a + 0x28, e.r.choice([0, 0, 1, 2, 4, 8])); e.wu(b + 0xA74, a if flip(e, .85) else 0); handle(e, b + 0xA78, e.r.choice([0, 0, player(e)]))
    def floor(e, a):
        if a[2]: e.u.mem_write(a[2], struct.pack('<f', o[2] + e.rs.uniform(-150, 50)))
        if a[3]: e.u.mem_write(a[3], struct.pack('<3f', 0, 0, e.rs.choice([1.0, .9, .91, .5])))
    # the normal is a pointer to the stack or NULL, the height is always one
    e.stub('CCSBot_GetSimpleGroundHeightWithFloor', lambda a: int(e.rs.random() < .85), floor); e.stub('CCSBot_DiscontinuityJump', lambda a: int(e.rs.random() < .4))
    d = e.r.choice([0, 0, 0, 1]); w = math.radians(y + e.r.choice([0, 90, 180, -90, 45, -135, 75.5, 76, 104, 284])); r = e.r.choice([5, 100, 900]); return [b, V3(e, v=[o[0] + r * math.cos(w), o[1] + r * math.sin(w), o[2] + 9] if d == 0 else list(o) if flip(e, .3) else None)]
# instructions of the fragments in docs/fragments_c2.tsv that the tests of their functions did not reach
import test_nav_area_c24 as na, test_player_client_c21 as pc
_getn = next(c for c in na.CASES if c['new'] == 'CNavAreaGrid_GetNavArea')['setup']; _ucd = next(c for c in pc.CASES if c['new'] == 'CBasePlayer_UpdateClientData')['setup']
def _outside(e): g, p, b = _getn(e); v = [x + e.r.choice([0, 0, -5000, 5000]) for x in e.rv(p)[:2]]; e.f(p, *v); return [g, p, b]     # beyond the grid: the cells at its edge
def _noareas(e): e.wu(0x56237C, 0, 0, 0); return [V3(e)]
def _dying(e): a = _ucd(e); e.set(e.pev(a[0]), 'entvars_t', health=e.r.choice([-20.0, 0.0, .5])); return a
CASES = [case('DirtyDisc_ShowScreen', _screen, n=60), case('SpotVector_ThrowTooLong', _throw, n=3), case('NavAreaVector_ResizeWith', _resize, n=250), case('CCSBot_MoveTowardsPosition', _towards, n=600), case('CNavAreaGrid_GetNavArea', _outside, n=200), case('FindMinimumCostArea_FarAway', _noareas, n=3, mincov=10, note='only the branch for an empty list; the rest is in test_cs_bot_states_c24.py'),
    case('CBasePlayer_UpdateClientData', _dying, n=60, mincov=50, note='only the health of the dead; the rest is in test_player_client_c21.py')]
c2lib.fsize(0); c2lib._fsize[0x180B60], c2lib._fsize[0x187990], c2lib._fsize[0x121DE0], c2lib._fsize[0x108470] = 0x180CB0 - 0x180B60, 0x187C59 - 0x187990, 0x122840 - 0x121DE0, 0x108990 - 0x108470
