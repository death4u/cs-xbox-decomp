"""the scoreboard, hud_servers.cpp, cl_util and ev_common, the scheme manager"""
from hud23lib import *
import xui21lib as X
from vgui21lib import new, vt
S = 'ScorePanel_'; TI = 0x548A28
size(a1A7560=6, a1BA910=27, a1BB030=22, a1BB050=22)
NAMES = ['TERRORIST', 'CT', 'terrorist', 'ct', 'SPECTATOR', '']
def scrubheap(e):
    """malloc / free that clears a block when it is freed: the unused end of the short strings in it is not compared"""
    sz = {}
    def m(a): p = e.alloc(max(4, a[0]), 16); sz[p] = a[0]; return p
    def f(e, a):
        if a[0] in sz: e.w(a[0], bytes(sz[a[0]]))
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], m); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')], fn=f)
def teams(e, n):
    rbytes(e, TI, 0x2C * 18)
    for i in range(18):
        e.w(TI + 0x2C * i, (e.r.choice(NAMES) if B(e, .3) else ['', 'TERRORIST', 'CT', 'SPECTATOR'][i % 4]).encode().ljust(18, b'\0')); e.h(TI + 0x2C * i + 0x12, *[e.r.randrange(-5, 40) for _ in range(4)], B(e), e.r.choice([0, 1, 1, 2, 5]))
        e.wi(TI + 0x2C * i + 0x20, B(e, .2), B(e), e.r.choice([1, 2]))
def sp(e, table=0, ui=0):
    cl(e); X.heap(e); scrubheap(e) if table else 0; infos(e); pinfos(e); viewport(e); e.stub('CounterStrikeViewport_GetAllPlayersInfo'); s = e.alloc(0x294); rbytes(e, s, 0x294); n = e.r.choice([0, 1, 2, 2, 2, 3, 3]); teams(e, n)
    for i in range(18):
        a = XINFO + 0x4C * i; t = e.ri(a + 0x2A) & 0xFFFF; nm = e.r.choice(NAMES) if B(e, .15) else ['SPECTATOR', 'TERRORIST', 'CT', 'x'][t & 3]; e.w(a + 0x2C, nm.encode().ljust(16, b'\0'))
        if table and nm.lower() in ('terrorist', 'ct'): e.h(a + 0x2A, 1 + (nm.lower() == 'ct'))        # a team without a number: see MakeTeamRow
        e.b(a + 0x3C, B(e, .3)); e.wi(a + 0x48, e.r.choice([0, 0, 5]))
        if i and e.ru(PINFO + 0x14 * i): e.h(PINFO + 0x14 * i + 4, e.r.randrange(300)); e.b(PINFO + 0x14 * i + 8, e.r.randrange(9))
    e.wu(PINFO, 0); e.wi(s + 0x190, n, e.r.randrange(17)); r = e.r.choice([0, 0, 1, 5]); e.wi(s + 0x19C, r); e.b(s + 0x278, *[B(e, .1) for _ in range(18)])
    for i in range(27): k = e.r.choice([0, 0, 0, 1, 2, 3]); e.wi(s + 0x20C + 4 * i, k); e.wi(s + 0x1A0 + 4 * i, e.r.choice([1, 2]) if k == 1 else e.r.randrange(1, 17))
    X.localize(e); e.tbl = X.table(e, e.r.randrange(3)) if table else 0; e.wu(s + 0xBC, e.tbl); e.b(0x554344, B(e, .3)); e.f(0x37772C, e.r.choice([0.0, 0.0, 1.0])); e.w(0x5548E8, b'Player%d\0' % e.r.randrange(17)); e.wi(0x74A27C, e.r.choice([0, 0, 1]))
    for i in (1, 2, 3): e.wi(TI + 0x2C * i + 0x28, 1 + (i == 2))
    e.f(0x552F04, *([0.0] * 4)); ent = [B(e, .9) * 0x5000 for _ in range(18)]; clset(e, 'GetEntityByIndex', lambda a: ent[a[0]]); hud(e, m_flTime=e.r.uniform(0, 500), m_iIntermission=B(e, .3)); return s
def _clean(e):
    """the unused end of a short std::wstring holds whatever was on the stack"""
    a, z = e.ru(e.tbl + 0x60), e.ru(e.tbl + 0x64)
    for r in range(a, z, 32):
        for c in range(e.ru(r + 0xC), e.ru(r + 0x10), 0x78):
            for t in range(e.ru(c + 0xC), e.ru(c + 0x10), 28):
                n = e.ru(t + 0x14); long = e.ru(t + 0x18) >= 8; k = 4 if long else 2 * n + 2; e.u.mem_write(t + 4 + k, bytes(16 - k))
def _ctor(e):
    cl(e); X.heap(e); s = e.alloc(0x294); e.on['app'] = 0; world(e); d = e.alloc(0x398); e.wu(d + 0x384 - 0, 0 if 0 else (X.table(e, 0) if B(e, .7) else 0)); e.stub('UI_FindDialog', d if B(e, .8) else 0); rbytes(e, XINFO, 0x4C * 18); rbytes(e, TI, 0x2C * 18); rbytes(e, 0x576C78, 240); return [s, 64, 48, 512, 384]
def world(e):
    from vgui21lib import world as w
    e.on.pop('app', 0); w(e)
def _self(e): return [sp(e)]
def _upd(e): return [sp(e, 1)]
def _fill(e): s = sp(e, 1); e.wi(s + 0x19C, e.r.choice([-1, 0, 5, 20])); return [s]
def _sortp(e): return [sp(e), e.r.choice([0, 2]), 0 if B(e, .4) else e.cstr(e.r.choice(NAMES))]
def row(e): r = e.alloc(0x20); X.row(e, r, cells=0); return r
def _team(e): s = sp(e); i = e.r.randrange(27); e.wi(s + 0x1A0 + 4 * i, e.r.choice([1, 2])); return [i, row(e), s]
def _spec(e): sp(e); return [row(e)]
def _player(e): s = sp(e); return [s, row(e), e.r.randrange(20)]
def _death(e): s = sp(e); p = e.ri(s + 0x194); return [s, e.r.choice([0, p, 3]), e.r.choice([0, p, 5]), B(e)]
def _open(e): s = sp(e, 1); [e.stub(n) for n in ('UI_CloseAll', 'ClientUI_Command')]; v = e.ru(G['gViewPort']); e.set(v, 'CounterStrikeViewport', m_pSpectatorPanel=obj(e, 'SpectatorPanel', 0x100)); return [s]
# hud_servers
def req(e, k, base=0):
    """a list of k requests"""
    a = [e.alloc(0x1C) for _ in range(k)]
    for i, p in enumerate(a): rbytes(e, p + 4, 20); e.wu(p, a[i + 1] if i + 1 < k else 0); e.wi(p + 0x18, base + i)
    return a[0] if a else 0
def server(e, info=1): p = e.alloc(0x20); rbytes(e, p + 4, 20); e.wu(p + 0x18, e.cstr('\\hostname\\s%d' % e.r.randrange(4)) if B(e, info) else 0); e.wi(p + 0x1C, e.r.choice([20, 20, 30, 40])); return p
def srv(e, active=None, sorted_=0):
    cl(e); X.heap(e); s = e.alloc(0x440); e.randomize(s + 0x400, 16); w = lambda o, *v: e.wi(s + o, *v); w(0x400, B(e, .8), B(e, .2)); e.w(s + 0x408, struct.pack('<d', 3.5)); e.w(s + 0x428, struct.pack('<d', 7.25))
    e.wu(s + 0x410, req(e, e.r.choice([0, 0, 1, 3, 25])), req(e, e.r.choice([0, 0, 1, 2, 4]) if active is None else active, 40)); n = [server(e, .8) for _ in range(e.r.randrange(5))]
    if sorted_: n.sort(key=lambda p: e.ri(p + 0x1C))
    for i, p in enumerate(n): e.wu(p, n[i + 1] if i + 1 < len(n) else 0)
    e.wu(s + 0x418, n[0] if n else 0); w(0x41C, len(n), e.r.choice([0, 1, 19, 20, 21, 22]), B(e, .8)); e.wu(s + 0x430, *[e.alloc(28) * B(e) for _ in range(3)]); e.wu(G['g_pServers'], s); e.wi(0x548E58, 5)
    a = e.alloc(0x40); e.wu(0x543240, a); f = lambda n, r, at, val=0: e.fn(n, r, at, val=val); e.wu(a + 8, f('SendRequest', 'v', 'iiidpi')); e.wu(a + 0x14, f('AdrToString', 's', 'v', e.cstr('1.2.3.4'))); noname = B(e, .15)
    e.wu(a + 0x20, f('ValueForKey', 's', 'ss', lambda a: 0 if noname else a[0])); e.wu(a + 0x28, f('SetValueForKey', 'v', 'sssi')); return s
def resp(e, s):
    r = e.alloc(0x2C); rbytes(e, r + 0xC, 20); e.wi(r, B(e, .1), e.r.choice([40, 41, 43, 9]), e.r.choice([4, 4, 4, 2])); e.w(r + 0x20, struct.pack('<d', e.r.uniform(0, 1))); e.wu(r + 0x28, B(e, .9) * e.cstr('\\hostname\\abc')); return r
def _resp(e): s = srv(e, sorted_=1); return [s, resp(e, s)]
def _respf(e): s = srv(e); e.stub('CHudServers_ServerResponse'); r = resp(e, s); e.wu(G['g_pServers'], s * B(e, .7)); return [r]
def _cmp(e): srv(e); return [server(e, .85), server(e, .85)]
def _add(e): s = srv(e, sorted_=1); return [s, B(e, .95) * (s + 0x418), B(e, .95) * server(e)]
def _think(e): s = srv(e); (e.wi(s + 0x410, 0), e.wi(s + 0x414, 0)) if B(e, .4) else 0; return [s, .015]
def _srv(e): return [srv(e)]
def _clear(e): s = srv(e); return [(s + 0x418) * B(e, .9)]
def _init(e): srv(e); e.wu(G['g_pServers'], e.ru(G['g_pServers']) * B(e)); return []
def _initfail(e): r = _init(e); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0); return r
# cl_util
def _retire(e): e.stub('ClientSide_RetireWeapon'); w = e.alloc(0x200); e.wu(w + 0xB0, 0x5000); return [w]
def _va(e):
    p = e.alloc(12); v = vec(e) if B(e, .8) else [0.0, 0.0, e.r.choice([1.0, -1.0, 0.0])]; e.f(p, *(v if B(e, .9) else [v[0], 0.0, 0.0])); return [p, e.alloc(12)]
def _spr(e): cl(e); e.wi(G['g_iScreenWidth'], e.r.choice([640, 320])); return [e.cstr('sprites/%d_logo.spr')]
def _start(e):
    cl(e); X.heap(e); root = obj(e, 'Panel', 0x100, 160); e.virtual(root, 'Panel', 'getWide', 640); e.virtual(root, 'Panel', 'getTall', 480); clset(e, 'VGui_GetPanel', root); e.stub('CounterStrikeViewport_Initialize')
    vp = obj(e, 'CounterStrikeViewport', 0x20, 160); e.stub('CounterStrikeViewport_Construct', lambda a: a[0], fn=lambda e, a: e.wu(a[0], e.ru(vp))); e.wu(G['gViewPort'], 0x5000 * B(e)); return []
def _ucd(e):
    cl(e); hud(e, m_iFOV=e.r.choice([90, 40]), m_iConcussionEffect=e.r.randrange(5)); e.stub('CHud_Think'); e.wi(HUD + 0x90, 3); q = [e.r.randrange(4) for _ in range(2)]; st = {'n': 0}
    def bits(a): st['n'] += 1; return q[(st['n'] - 1) & 1]
    e.stub('CL_ButtonBits', bits); e.stub('KeyDown'); c = e.alloc(0x20); e.f(c, *vec(e), *vec(e), 0, 90.0); e.wi(c + 0x18, e.r.getrandbits(30)); e.wi(G['in_attack'], 1, 2, e.r.randrange(16)); return [HUD, c]
def _tl(e): X.heap(e); l = e.alloc(24); n = e.r.randrange(4); p = e.alloc(12); e.wi(l, n, e.r.choice([3, 3, 1])); e.wu(l + 0xC, p * (n > 0), p, p); return [l, 5.5]
def ev(e):
    cl(e); X.heap(e); e.wi(G['g_iUser1'], e.r.choice([0, 0, 0, 1, 4])); e.wi(G['g_iUser2'], e.r.randrange(1, 4)); hud(e, m_flTime=9.25); e.wu(HUD + 0x2A0 + 0xF10, cvarp(e, e.r.choice([0.0, 2.0]))); lo = e.r.randrange(3); clset(e, 'GetMaxClients', 16)
    e.evt = {n: None for n in ()}; clset(e, 'EV_IsLocal', lambda a: 7 * (a[0] == lo)); clset(e, 'EV_LocalPlayerViewheight', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', .5, -.25, 17.5)))
def args(e): a = e.alloc(0x48); e.randomize(a, 18); e.wi(a, 0, e.r.choice([1, 2, 3, 3, 0, 17])); e.wi(a + 0x2C, e.r.choice([0, 1, 1, 2])); return a
def V3(e, lo=-1, hi=1): a = e.alloc(12); e.f(a, *[e.r.uniform(lo, hi) for _ in range(3)]); return a
def _loc(e): ev(e); return [e.r.randrange(1, 4)]
def _gun(e): ev(e); return [args(e), e.alloc(12), V3(e, -999, 999)]
def _eject(e):
    ev(e); t = e.alloc(0x800); e.randomize(t, 0x200); clset(e, 'R_TempModel', t * B(e, .8)); q = e.alloc(12); e.wi(G['g_Shells'], *e.r.choice([(0, 5), (5, 5), (3, 5)])); e.wu(G['g_Shells'] + 0xC, q, q, q)
    if e.ri(G['g_Shells']) == 0: e.wu(G['g_Shells'] + 0xC, 0, 0, 0)
    return [e.r.randrange(1, 4), V3(e, -999, 999), V3(e, -99, 99), e.r.uniform(-180, 180), e.r.choice([1, -1, 7]), 55, 1]
def _shell(e): ev(e); return [args(e), V3(e, -999, 999), V3(e, -200, 200), e.alloc(12), e.alloc(12), V3(e), V3(e), V3(e), e.r.uniform(5, 30), e.r.uniform(-12, 5), e.r.choice([-9.0, 0.0, 4.0]), B(e)]
# schemes
def scheme(e, a=None): a = a or e.alloc(0x7C); rbytes(e, a, 0x7C); e.w(a, ('S%d' % e.r.randrange(5)).encode() + b'\0'); e.wu(a + 0x58, B(e, .7) * e.alloc(8), B(e)); return a
def mgr(e): X.heap(e); n = e.r.randrange(1, 5); b = e.alloc(4 + 0x7C * n); e.wi(b, n); [scheme(e, b + 4 + 0x7C * i) for i in range(n)]; m = e.alloc(16); e.wu(m, 0x362348, B(e, .85) * (b + 4)); e.wi(m + 8, n, 640); return m
def _sc(e): X.heap(e); return [scheme(e)]
def _dt(e): return [mgr(e)]
def _dd(e): return [mgr(e), B(e)]
def _hand(e): m = mgr(e); e.wu(m + 4, e.ru(m + 4) or scheme(e)); e.wi(m + 8, min(e.ri(m + 8), 1) if e.ru(m + 4) == 0 else e.ri(e.ru(m + 4) - 4) if 0 < e.ri(e.ru(m + 4) - 4) < 9 else 1); return [m, e.cstr('s%d' % e.r.randrange(6))]
def _load(e): cl(e); ok = e.r.randrange(12); st = [0]; clset(e, 'COM_LoadFile', lambda a: 0x5000 * (int(re.search(rb'\d+', e.cs(a[0])).group()) in (320, 640)) * (ok > 5)); return [e.cstr('p_'), e.r.choice([100, 320, 640, 641, 1599, 1600, 4000]), e.cstr('_x.txt')]
def _rgba(e): X.sscanf(e); return [e.alloc(4), e.cstr(' '.join(str(e.r.randrange(300)) for _ in range(4)))]
KEYS = ['FontName', 'FontSize', 'FontWeight', 'FgColor', 'BgColor', 'FgColorArmed', 'BgColorArmed', 'FgColorMousedown', 'BgColorMousedown', 'BorderColor', 'fgcolor', 'Other']
def text(e):
    t = [] if B(e, .95) else ['FontSize', '=', '3']; c = e.r.choice
    for i in range(c([0, 1, 2, 3, 5])):
        t += [c(['SchemeName', 'schemename']), '=', 'Scheme %d' % i + 'x' * c([0, 0, 40, 90])]
        for k in e.r.sample(KEYS, c([0, 3, 7, 12])): t += [k, '=' if B(e, .98) else '-', c(['Arial', 'Tahoma', 'n' * 70]) if k == 'FontName' else str(c([12, 17])) if k.startswith('Font') else '%d 20 30 %d' % (e.r.randrange(256), e.r.randrange(256))]
    return t
def _mgr(e):
    cl(e); X.heap(e); X.sscanf(e); e.stub_addr(0x22C64D if 0 else 0x22CBE7, 'sscanf', *e.mc.act and ('i', 'c', [('s', 's'), ('s', 's')]), lambda a: e._n, fn=e.sscanf_) if 0 else 0
    t = text(e); st = [0]; e.wi(0x5CBB70, 1); rbytes(e, 0x5C9C70, 0x7C * 64); clset(e, 'COM_LoadFile', 0x5000 * B(e, .9))
    def pf(e, a): s = t[st[0]] if st[0] < len(t) else ''; st[0] += 1; e.u.mem_write(a[1], s.encode() + b'\0')
    clset(e, 'COM_ParseFile', lambda a: 0x5000 + st[0], fn=pf); return [e.alloc(16), e.r.choice([640, 800])]
def _pbe(e): cl(e); st = e.alloc(0x500); e.f(st + 0x44, *vec(e)); e.wu(G['g_finalstate'], st * B(e, .8)); e.wi(G['g_runfuncs'], B(e, .8)); e.f(G['v_angles'], *vec(e)); return [1, 0x5000, 7, .5, e.alloc(12), e.alloc(12), .25, .75, 3, 4, 0, 1]
def _five(e): return [5]
def _none(e): return [e.cstr('x')]
CASES = [case('CLIENT_PlaybackEvent', _pbe, n=30), case('stub_PrecacheModel', _none, n=1), case('stub_NameForFunction', _five, n=1), case(S + 'Construct', _ctor, n=20), case(S + 'Initialize', _self, n=3), case(S + 'Update', _upd, n=30, setup_after=_clean), case(S + 'SortTeams', _self, n=200), case(S + 'SortPlayers', _sortp, n=100), case(S + 'RebuildTeams', _upd, n=100, setup_after=_clean), case(S + 'FillGrid', _fill, n=40, setup_after=_clean),
         case(S + 'MakeTeamRow', _team, n=60, note='a team without a number is left out: the original shows uninitialised memory then'), case(S + 'MakeSpectatorsRow', _spec, n=3), case(S + 'MakePlayerRow', _player, n=200), case(S + 'DeathMsg', _death, n=100), case(S + 'Open', _open, n=30, setup_after=_clean),
         case('ServerResponse_f', _respf, n=8), case('CHudServers_ServerResponse', _resp, n=150), case('CompareServers', _cmp, n=150), case('CHudServers_AddServer', _add, n=100), case('CHudServers_Think', _think, n=100), case('CHudServers_QueryThink', _srv, n=100),
         case('CHudServers_ClearServerList', _clear, n=20), case('CHudServers_Construct', _srv, n=3), case('CHudServers_Destruct', _srv, n=20), case('ServersInit', _init, n=10), case('ServersInit', _initfail, n=4, mincov=0),
         case('CBasePlayerWeapon_RetireWeaponClient', _retire, n=2), case('VectorAngles', _va, n=300), case('LoadSprite', _spr, n=3), case('CL_VGui_Startup', _start, n=10), case('CHud_UpdateClientData', _ucd, n=60), case('TimedList_Add', _tl, n=20),
         case('EV_IsLocal', _loc, n=60), case('EV_GetGunPosition', _gun, n=200), case('EV_EjectBrass', _eject, n=200), case('EV_GetDefaultShellInfo', _shell, n=300),
         case('CScheme_Construct', _sc, n=2), case('CScheme_Destruct', _sc, n=20), case('LoadFileByResolution', _load, n=60), case('ParseRGBAFromString', _rgba, n=20), case('CSchemeManager_Construct', _mgr, n=200, note="the constructor's static array: its set-up at the first call (guard 5CBB70, atexit) is C++ start-up code and left out"),
         case('CSchemeManager_ScalarDeletingDtor', _dd, n=20), case('CSchemeManager_Destruct', _dt, n=20), case('CSchemeManager_getSchemeHandle', _hand, n=40)]
