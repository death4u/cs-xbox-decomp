"""the players' movement on the server (src/engine/sv_pmove_c2.c)"""
from eng22lib import *
from sv21lib import *
from sv21lib import C, NC, B
sizes(F0A6910=0x46, F0A6960=0x41, F0A69B0=0x56)
PM, SVPM, PL, TRUEP, GLOB, NOFIND = 0x552C34, 0x6524E0, 0x5EF7A4, 0x4E46C0, 0x63B000, 0x551F8C
CV = dict(unlag=0x379C4C, maxunlag=0x379C60, push=0x379C74, samples=0x379C88, maxspeed=0x379BFC)
V = lambda f: CLASSES['entvars_t'][1][f][0]
def pv(e, s=100): return [e.r.choice([0.0, 1.0, e.r.uniform(-s, s)]) for _ in range(3)]
def ents(e, n=12, cl=None, **kw):
    clients(e, cl if cl is not None else e.r.choice([1, 2, 4, 5, 6]), 32); edicts(e, max(n, len(e.cl) + 2), 40); e.wu(PL, e.ru(e.ru(HOSTCL) + C['edict'])); e.wu(PM, SVPM); e.ents[:] = [x + 0x80 for x in e.ed]     # fields of e.set(x, 'entvars_t')
    for x in e.ed:
        v = x + 0x80; e.set(v, 'entvars_t', origin=pv(e), angles=pv(e), absmin=pv(e), absmax=pv(e), mins=pv(e, 20), maxs=pv(e, 20), size=pv(e, 30), velocity=pv(e), basevelocity=pv(e), v_angle=pv(e), view_ofs=pv(e), movedir=pv(e), punchangle=pv(e))
        for i in range(17): e.wu(v + V('iuser1') + 4 * i, *[e.r.choice([0, f2i(e.r.uniform(-9, 9))])])
def _pbe(e): e.stub('EV_SV_Playback'); return [e.r.randrange(8), 3, 0x1234, 0.5, e.alloc(12), e.alloc(12), 1.5, 2.5, 4, 5, 6, 7]
def _snd(e): ents(e, cl=2); e.stub('SV_StartSound'); return [e.r.randrange(8), e.cstr('player/step.wav'), e.r.choice([0.0, 1.0, 0.5, e.r.random()]), 0.8, e.r.randrange(4), 100]
def _tex(e):
    ents(e, cl=1); e.stub('PF_TraceTexture', 0x5000); n = e.r.randrange(4); e.wu(SVPM + 0x240, n); g = e.r.randrange(-1, 4); p = SVPM + 0x244 + 0xD4 * max(g, 0); e.wu(p + 0x30, B(e, .8)); e.wi(p + 0x50, e.r.choice([-1, 0, 3, 39, 40])); return [g, e.alloc(12), e.alloc(12)]
def _tele(e): a = [e.r.uniform(-300, 300) for _ in range(3)]; p = e.alloc(12); q = e.alloc(12); e.f(p, *a); e.f(q, *[x + e.r.choice([0, 128, -128, 100, 129, -200]) * B(e, .4) for x in a]); return [p, q]
def lag(e, n=None):
    ents(e, 14, n); h = e.ru(HOSTCL); [e.wu(c, B(e, .85)) for c in e.cl]; e.wu(h, B(e, .95)); e.wu(h + C['lw'], B(e, .95), B(e, .95)); cvarf(e, CV['unlag'], float(B(e, .93))); return h
def truep(e):
    for i in range(17): e.wu(TRUEP + 0x58 * i, B(e, .8), B(e, .8)); [e.f(TRUEP + 0x58 * i + 8 + 4 * k, e.r.choice([1.0, 2.0])) for k in range(16)]
def _true(e): h = lag(e); truep(e); e.wu(SVS + 8, len(e.cl)); return [e.r.randrange(-1, len(e.cl) + 1), e.alloc(12)]
def _mm(e): return _true(e) + [e.alloc(4)]
def pack(e, a, nums, base=None):
    """packet_entities_t"""
    e.wu(a, len(nums))
    for i, n in enumerate(nums):
        s = e.alloc(0x100); e.wu(a + 0x24 + 4 * i, s); e.h(s + 0xA, n); o = base[n % len(base)] if base else pv(e); e.f(s + 0x44, *[x + e.r.uniform(-3, 3) + 200 * B(e, .04) for x in o]); e.wu(s + 0x9B, e.r.choice([0, 100, 100, 100, 100, 100, 100, 0x10000, -5, 100])); e.h(s + 0x14, 0x20 * B(e, .06) | 5)
def _find(e): p = e.alloc(0x428); pack(e, p, [e.r.randrange(6) for _ in range(e.r.randrange(6))]); return [e.r.randrange(6), p]
def _setup(e):
    h = lag(e, e.r.choice([1, 2, 5, 6, 7, 9])); e.w(TRUEP, b'\1' * 100); e.stub('SV_LinkEdict'); e.stub('Cvar_SetValue'); e.wu(0x5EF264, e.fn('AllowLag', 'i', val=B(e, .95)))
    k = e.r.choice([8, 8, 16, 1]); e.wu(0x379970, k); fr = e.alloc(0x828 * k); e.wu(h + C['frames'], fr); seq = e.r.randrange(100, 300); e.wu(h + 0x68, seq); now = 500 + e.r.random(); D(e, REALTIME, now); e.f(h + C['latency'], e.r.choice([0.0, 0.0, 0.05, 0.2, 1.6, e.r.random() * .5]))
    step = e.r.choice([.03, .1, .3, 0.0]); base = [pv(e) for _ in range(12)]; far = B(e, .1)
    for i in range(k): f = fr + 0x828 * ((seq + k * 64 - 1 - i) % k); D(e, f, now - (i + 0.02) * step - far * 5); pack(e, f + 0x3FC, [e.r.randrange(0, len(e.cl) + 3) for _ in range(e.r.randrange(7))], base)
    cvarf(e, CV['maxunlag'], e.r.choice([0.0, 0.5, 0.1, -1.0])); cvarf(e, CV['push'], e.r.choice([0.0, 0.0, 0.05, -0.05, 3.0])); e.h(h + C['lastcmd'], e.r.choice([0, 0, 50, 99, 100, 101, 200, -20])); D(e, h + C['next_messageinterval'], e.r.choice([0.0, 0.05, 0.12])); return [h]
def _restore(e):
    h = lag(e); truep(e); e.wu(NOFIND, B(e, .1)); e.stub('SV_LinkEdict'); e.wu(0x5EF264, e.fn('AllowLag', 'i', val=B(e, .95)))
    for i, c in enumerate(e.cl): e.w(e.ed[i + 1] + 0x88, e.rd(TRUEP + 0x58 * i + 0x20, 12)) if B(e, .8) else None
    return [h]
MODEL = {}
def models(e):
    m = [e.alloc(0x100) for _ in range(4)]
    for x, s in zip(m, ('models/a.mdl', '*12', 'models/player/' + 'x' * 30 + '.mdl', '')): S(e, x, s); e.wu(x + 0x50, B(e) << 9 | 1)
    e.wu(0x620110, 0, *m); return m
def world(e, n=12, cl=None):
    ents(e, n, cl); models(e); st = e.string('func_wall'); e.wu(0x5E0F80 - 0, 0)
    for i, x in enumerate(e.ed):
        v = x + 0x80; e.set(v, 'entvars_t', solid=e.r.choice([0, 1, 2, 2, 3, 3, 4, 4, 5]), modelindex=e.r.randrange(4), skin=e.r.choice([0, -16, -16, 3]), classname=st * B(e, .8), rendermode=e.r.randrange(6), frame=e.r.random() * 9, sequence=e.r.randrange(9), movetype=e.r.randrange(13), flags=8 * B(e, .4) | B(e, .2) << 23, health=e.r.choice([0.0, 100.0, 100.0, -5.0]), groupinfo=e.r.choice([0, 0, 0, 1, 2, 3]), owner=e.r.choice([0, 0, 0, 0, e.ed[1]]))
        e.w(v + V('controller'), bytes(e.r.randrange(256) for _ in range(6)))
        if B(e, .1): e.set(v, 'entvars_t', mins=[0.0, 0.0, 0.0], maxs=[1.0, 1.0, 1.0])
        if B(e, .1): e.set(v, 'entvars_t', size=[0.0, 0.0, 0.0])
        if B(e, .5): e.set(v, 'entvars_t', absmin=[-200.0] * 3, absmax=[200.0] * 3)
def _copy(e): lag(e); truep(e); models(e); x = e.r.choice(e.ed); world2 = e.string('func_wall'); e.set(x + 0x80, 'entvars_t', solid=e.r.randrange(6), modelindex=e.r.randrange(5) if B(e, .8) else 0, skin=5, classname=world2 * B(e), frame=2.5, sequence=7, movetype=3, rendermode=2); p = e.alloc(0xD4 + 8); e.w(p, b'\7' * 0xD4); return [p, e.r.randrange(0, len(e.cl) + 2), x]
def tree(e, depth=2):
    a = e.alloc(0x20); d = e.r.randrange(depth + 1) if depth < 2 else depth; e.wi(a, e.r.randrange(3) if d else -1); e.f(a + 4, e.r.choice([0.0, 50.0, -300.0, 300.0])); e.wu(a + 0x18, a + 0x18, a + 0x18); e.wu(a + 0x10, a + 0x10, a + 0x10)
    if d: e.wu(a + 8, tree(e, d - 1), tree(e, d - 1))
    e.nodes.append(a); return a
def link(e):
    e.nodes = []; r = tree(e)
    for x in e.ed[1:]:
        h = e.r.choice(e.nodes) + 0x18; p = e.ru(h); e.wu(x + 8, p, h); e.wu(p + 4, x + 8); e.wu(h, x + 8)
    return r
def _links(e):
    world(e, 13); lag2 = e.ru(HOSTCL); e.wu(lag2 + C['lw'], B(e), 1); cvarf(e, CV['unlag'], 1.0); truep(e); e.wu(0x551ECC, e.r.randrange(3)); r = link(e); syserror(e)
    e.wu(SVPM + 0x240, e.r.choice([1, 1, 1, 599, 600])); e.wu(SVPM + 0x1F324, e.r.choice([0, 0, 63, 64])); e.wu(SVPM + 0x22828, 1); a = e.alloc(24); c = pv(e, 200); e.f(a, *[x - 256 for x in c]); e.f(a + 12, *[x + 256 for x in c]); e.wu(SV + 0x3BC58, len(e.ed) - B(e, .1)); return [r, a, a + 12]
def _addl(e):
    world(e, 4); r = link(e); e.wu(0x551ECC, 0); m = models(e); e.wu(SV + 0x130, e.r.choice(m + [0])); e.f(0x551DFC, 1.0, 2.0, 3.0) if B(e, .3) else None; e.w(SVPM + 0x244, b'\3' * 0x100); o = e.alloc(12); e.f(o, *pv(e)); return [r, o]
def _pre(e): ents(e); e.wu(0x5EF1FC, e.fn('PreThink', 'v', 'p')); return [e.ru(PL), 12.5]
def _think(e):
    ents(e); x = e.ru(PL); t = 100.0 + e.r.random(); e.wu(0x5EF1A8, e.fn('Think', 'v', 'p', cb=lambda e, a: e.wu(a[0] + 0x80 + V('flags'), 0x40000000 * e.rs.randrange(2)))); e.stub('ED_Free', 0, lambda e, a: e.wu(a[0], 1)); e.set(x + 0x80, 'entvars_t', nextthink=e.r.choice([0.0, -1.0, t, t + .02, t - 5, t + 9]), flags=e.r.choice([0, 0, 0, 1 << 30, 1 << 31, 8])); e.wu(x, B(e, .1)); return [x, 0.02, t]
def _move(e):
    ents(e); x = e.ru(PL); g = e.r.choice(e.ed); e.set(x + 0x80, 'entvars_t', flags=e.r.choice([0, 0x200, 0x200, 0x200]) | B(e) << 22 | 8, groundentity=g * B(e, .9)); e.set(g + 0x80, 'entvars_t', speed=e.r.uniform(-100, 100)); g != x and e.set(g + 0x80, 'entvars_t', flags=4 * B(e, .8)); return [x, e.r.choice([0.0, 0.01, 0.033])]
def rnd(e, a, n): e.w(a, b''.join(struct.pack('<f', e.r.uniform(-9, 9)) if B(e) else struct.pack('<i', e.r.randrange(4)) for _ in range(n)))
def _conv(e): a = e.alloc(0x40); b = e.alloc(0x44); rnd(e, b, 17); return [a, b, 0x1230]
def _cmd(e):
    ents(e, 12); [e.stub(n) for n in ('SV_SetupMove', 'SV_RestoreMove', 'SV_ForceFullClientsUpdate', 'SetMinMaxSize', 'SV_LinkEdict')]; e.stub('SV_PlayerRunThink', 1); e.stub('SV_AddLinksToPM')
    if B(e): e.mc.act.pop(SIGS['SV_PlayerRunThink'][0], None); e.mc.act.pop(G('SV_PlayerRunThink'), None)
    h = e.ru(HOSTCL); x = e.ru(PL); v = x + 0x80; now = 200.0; D(e, REALTIME, now); D(e, h + C['ignorecmdtime'], e.r.choice([0.0, 0.0, 0.0, 199.0, 201.0])); D(e, h + C['cmdtime'], 5.25 + e.r.random()); D(e, h + 0x25B8, 100.0 + e.r.random()); e.wu(h + C['fakeclient'], B(e, .3)); S(e, h + C['physinfo'], e.r.choice(['', '\\slj\\1', 'p' * 255]))
    e.set(v, 'entvars_t', fixangle=B(e, .3), flags=e.r.choice([8, 0x208, 0x4008]), health=e.r.choice([0.0, 100.0, -3.0]), solid=e.r.choice([0, 3, 3]), maxspeed=250.0, flDuckTime=e.r.randrange(1000), bInDuck=B(e), flTimeStepSound=5, flSwimTime=e.r.randrange(700), iStepLeft=1, flFallVelocity=3.5, oldbuttons=7, deadflag=B(e), effects=9, gravity=.5, friction=1.0, teleport_time=2.5, movetype=3, animtime=1.0)
    if B(e, .3): e.set(v, 'entvars_t', basevelocity=[0.0] * 3)
    cvarf(e, CV['maxspeed'], 320.0); e.wu(SVPM + 0x240, 5); [e.wu(SVPM + 0x244 + 0xD4 * i + 0x50, i) for i in range(6)]
    def pm(e, a):
        p = a[0]; [e.f(p + o, *[e.rs.uniform(-99, 99) for _ in range(3)]) for o in (0x38, 0x44, 0x5C, 0x68, 0x74, 0x80, 0xA0)]; e.f(p + 0x8C, e.rs.uniform(-2, 900)); e.wu(p + 0x90, 1, 2, 3); e.f(p + 0x9C, 4.5); e.f(p + 0xAC, e.rs.uniform(0, 700)); e.wu(p + 0xB4, 77, e.rs.choice([8, 0x4008])); e.wu(p + 0xBC, e.rs.randrange(4)); e.f(p + 0xC4, 1.5); e.f(p + 0xCC, 8.5); e.wu(p + 0xD4, 2); e.wu(p + 0xDC, 5, e.rs.choice([-1, 0, 2, 4]), 1, -3); e.f(p + 0x1F8, 199.0)
        [e.f(p + 0x1FC + 4 * i, e.rs.uniform(-9, 9)) for i in range(17)]; n = e.rs.choice([0, 0, 1, 3]); e.wu(p + 0x41940, n)
        for i in range(n): t = p + 0x41944 + 0x44 * i; [e.f(t + 4 * k, e.rs.uniform(-9, 9)) for k in range(17)]; e.wu(t + 0x30, e.rs.randrange(5))
        e.h(p + 0x4192A, 0x8001)
    def note(n): return lambda e, a: e.log.append((n + ' trace', [('s', e.rd(a[2], 0x38).hex())]))
    e.stub('SV_Impact', 0, note('impact'))
    for a, n, t, cb in ((0x5EF24C, 'CmdStart', 'ppi', None), (0x5EF1FC, 'PreThink', 'p', lambda e, a: e.f(v + V('basevelocity'), *e.rs.choice([(0, 0, 0), (0, 5, 1)]))), (0x5EF1A8, 'Think', 'p', None), (0x5EF228, 'PM_Move', 'pi', pm), (0x5EF200, 'PostThink', 'p', None), (0x5EF250, 'CmdEnd', 'p', None)): e.wu(a, e.fn(n, 'v', t, cb=cb))
    u = e.alloc(0x34); e.h(u, 40); e.b(u + 2, e.r.choice([0, 10, 33, 50, 51, 101, 255])); e.f(u + 4, *pv(e)); e.f(u + 0x10, 400.0, -250.0, 3.0); e.b(u + 0x1C, 50); e.h(u + 0x1E, e.r.randrange(65536)); e.b(u + 0x20, e.r.choice([0, 0, 0, 101, 204]), 5); return [u, 7]
CASES = [case('PM_SV_PlaybackEventFull', _pbe, n=5), case('PM_SV_PlaySound', _snd, n=20), case('PM_SV_TraceTexture', _tex, n=100), case('SV_UnlagCheckTeleport', _tele), case('SV_GetTrueOrigin', _true), case('SV_GetTrueMinMax', _mm), case('SV_FindEntInPack', _find, n=60), case('SV_SetupMove', _setup, n=600), case('SV_RestoreMove', _restore), case('SV_CopyEdictToPhysent', _copy, n=400), case('SV_AddLinksToPM_', _links, n=600), case('SV_AddLinksToPM', _addl, n=60),
         case('SV_PlayerRunPreThink', _pre, n=3), case('SV_PlayerRunThink', _think), case('SV_CheckMovingGround', _move, n=300), case('SV_ConvertPMTrace', _conv, n=10), case('SV_RunCmd', _cmd, n=300)]
