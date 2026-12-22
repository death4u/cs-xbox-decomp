from c23lib import *
import itertools
def _srl(e):
    lo = e.r.randrange(-50, 50); return [e.r.getrandbits(32), lo, lo + e.r.choice([0, 0, 1, 7, 1000])]
def _srf(e):
    lo = e.r.uniform(-50, 50); return [e.r.getrandbits(32), lo, lo + e.r.choice([0.0, 0.5, 1.0, 7.3, 1000.0])]
def _none(e): return []
def _v2a(e):
    v = e.r.choice([vec(e), [0.0, 0.0, 5.0], [0.0, 0.0, -5.0], [0.0, 0.0, 0.0]]); return [e.alloc(12), pvec(e, v=v)]
def _inbox(e):
    n = 6; a = e.alloc(0x318 * (n + 1)); c = vec(e, 100)
    for i in range(n):
        ed = a + 0x318 * i; e.wi(ed, e.r.choice([0, 0, 0, 0, 1])); e.wi(ed + 0x7C, e.r.choice([0, 1, 1, 1]) * (0x1000 + i)); m = [x + e.r.choice([0, -40, 40, 130]) * e.r.choice([0, 0, 1]) for x in c]
        e.set(ed + 0x80, 'entvars_t', flags=e.r.choice([0, 8, 0x20]), absmin=m, absmax=[x + 30.0 for x in m])
    mins = [x + e.r.choice([-40, 30, 0]) for x in c]
    if e.r.random() < 0.4: mins = [x - 60 for x in c]
    maxs = [x + e.r.choice([40, 10]) for x in mins] if e.r.random() < .5 else [x + 200 for x in mins]
    if e.r.random() < 0.1: a = 0
    e.wi(e.globals + 0x94, e.r.choice([0, 1, 2, n, n])); e.engine('PEntityOfEntIndex', a)
    return [e.alloc(64), e.r.choice([1, 2, 10]), pvec(e, v=mins), pvec(e, v=maxs), e.r.choice([0, 8, 0x28])]
def _found(e, eng):
    w = e.ent(); o = e.ent(); e.engine(eng, e.r.choice([0, e.edict(w), e.edict(o), e.edict(o), e.edict(o)])); e.engine('EntOffsetOfPEntity', lambda a: 0 if a[0] == e.edict(w) else 0x80); return o
def _sphere(e):
    o = _found(e, 'FindEntityInSphere'); m = vec(e); c = [x + e.r.choice([-20, 0, 10, 50, 80]) for x in m]
    e.set(e.pev(o), 'entvars_t', absmin=m, absmax=[x + 50 for x in m]); return [e.r.choice([0, e.ent()]), pvec(e, v=c), 64.0, e.r.choice([0, e.alloc(4), e.alloc(4), e.alloc(4)])]
def _bycls(e): _found(e, 'FindEntityByString'); return [e.r.choice([0, e.ent()]), e.cstr('weaponbox')]
def _pbi(e):
    players(e)
    if e.r.random() < .05: e.wi(G_GLOBALS, 0)
    if e.r.random() < .1: e.engine('PEntityOfEntIndex', 0)
    return [e.r.randrange(-1, 7)]
def _amb(e):
    e.stub('SENTENCEG_Lookup', e.r.choice([-1, 0, 5]), lambda e, a: e.u.mem_write(a[1], b'!17\0'))
    return [e.edict(e.ent()), pvec(e), e.r.choice([0, e.cstr('ambience/x.wav'), e.cstr('!HG_1'), e.cstr('')]), 0.7, 0.8, 32, 100]
def _shake(e):
    c = vec(e)
    for p in players(e):
        d = e.r.choice([3.0, 100.0, 99.0]); v = e.r.choice([[d, 0, 0], [0, d, 0], [0, 0, d], [d, d, d]])
        e.set(e.pev(p), 'entvars_t', flags=e.r.choice([8, 0x208, 0x208, 0x208]), origin=[x + y for x, y in zip(c, v)])
    return [pvec(e, v=c), e.r.choice([0.0, 5.0, 99.0, -3.0]), e.r.choice([1.5, 300.0, -1.0]), e.r.choice([1.0, 20.0, -1.0]), e.r.choice([0.0, 100.0, 200.0, -1.0])]
def _fadeargs(e): return [pvec(e, v=[e.r.uniform(0, 255) for _ in range(3)]), e.r.choice([1.0, 0.4, 20.0, -1.0]), e.r.choice([1.0, 0.4, 20.0, -1.0]), e.r.randrange(256), e.r.randrange(8)]
def _fb(e): return [e.alloc(12)] + _fadeargs(e)
def _netent(e): p = e.player(); e.virtual(p, 'CBaseEntity', 'IsNetClient', e.r.choice([0, 1, 1])); return e.r.choice([p, p, p, 0])
def _fw(e): f = e.alloc(12); e.b(f, *[e.r.randrange(256) for _ in range(10)]); return [f, _netent(e)]
def _fa(e): players(e); return _fadeargs(e)
def _f1(e): return [_netent(e)] + _fadeargs(e)
def _d(e): return [e.r.randrange(-99999, 99999)]
def _sm(e): return [e.cstr('#Hint'), _netent(e)]
def _sma(e): players(e); return [e.cstr('#Hint')]
def pred(e, p=.2): e.wi(0x7D6D4C, int(e.r.random() < p))
def _so(e): pred(e); return [e.pev(e.ent()), pvec(e)]
def _app(e): v = e.r.uniform(-50, 50); s = e.r.uniform(0, 5); return [v + e.r.choice([0.0, s, -s, 2 * s, -2 * s]), v, s]
def _va(e): return [e.cstr('a %d %s %d'), 5, e.cstr('xyz'), e.r.randrange(99), 0]
def _log(e): pred(e); return [e.cstr('"%s" %d\n'), e.cstr('xyz'), e.r.randrange(99)] + [0] * 6
def _mast(e):
    o = _found(e, 'FindEntityByString'); e.virtual(o, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 0x80, 0x82, 0x7F])); e.virtual(o, 'CBaseEntity', 'IsTriggered', e.r.choice([0, 1]))
    if e.r.random() < .1: e.wi(e.edict(o) + 0x7C, 0)
    return [e.r.choice([0, e.string('ms'), e.string('ms'), e.string('ms')]), e.ent()]
def blood(e): e.cvar(violence_hblood=e.r.choice([0.0, 1.0, 1.0]), violence_ablood=e.r.choice([0.0, 1.0, 1.0])); e.wi(0x5425C8, e.r.choice([0, 1, 2])); return e.r.choice([-1, 247, 247, 195])
def _bs(e): c = blood(e); return [pvec(e), pvec(e, 1), c, e.r.choice([10, 254, 255, 256, 900])]
def _bd(e):
    c = blood(e); pred(e, .1); g = e.gamerules(); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', e.r.choice([0, 1])); e.h(0x5283E4, e.r.randrange(-9, 400)); e.h(0x5283D4, 77)
    return [pvec(e), c, e.r.choice([0, 1, 14, 15, 16, 80, 100, 127, 128, 900])]
def _rbv(e): return [e.alloc(12)]
def trace(e, hit=None):
    t = e.alloc(0x40); e.f(t + 0x10, e.r.choice([1.0, 0.5, 0.3])); e.f(t + 0x14, *vec(e)); e.f(t + 0x20, 5.0, 0.0, 0.0, 1.0)
    e.wi(t + 0x30, e.edict(e.ent()) if hit is None else hit); return t
def _bdt(e): c = blood(e); e.stub('UTIL_DecalTrace'); return [trace(e), c]
def _decals(e):
    for i in range(41): e.wi(0x37F9BC + 8 * i, e.r.choice([-1, 5, 99, 255, 256, 300]))
def _dt(e):
    pred(e, .1); _decals(e); o = e.ent(); e.virtual(o, 'CBaseEntity', 'IsBSPModel', e.r.choice([0, 1, 1])); w = e.ent()
    if e.r.random() < .2: e.wi(e.edict(o) + 0x7C, 0)
    e.engine('IndexOfEdict', e.r.choice([0, 3])); return [trace(e, e.r.choice([0, e.edict(o), e.edict(o)])), e.r.randrange(-1, 41)]
def _pdt(e): _decals(e); return [trace(e), e.r.randrange(1, 33), e.r.randrange(-1, 41), e.r.choice([0, 0, 1])]
def _pos(e): return [pvec(e)]
def _ric(e): return [pvec(e), e.r.uniform(0, 9)]
def _s2v(e):
    v = e.alloc(12); e.f(v, 9, 9, 9); return [v, e.cstr(e.r.choice(['', '5', '1 2', '1.5 -2 33.25', '1 2 3 4', ' 7 8', '1  2', '3 ']))]
def _cl(e):
    c = [e.r.uniform(1, 9) for _ in range(3)]; return [e.alloc(12), pvec(e, v=[x * e.r.choice([0, 1, -1, .5, 3, -3]) for x in c]), pvec(e, v=c)]
def _rem(e):
    e.stub('CBaseEntity_UpdateOnRemove'); o = e.ent(flags=e.r.choice([0, 8, 0x40000000]), targetname=5); return [e.r.choice([o, o, 0])]
def _po(e):
    o = _found(e, 'CreateNamedEntity')
    if e.r.random() < .2: e.wi(e.edict(o) + 0x7C, 0)
    if e.r.random() < .3: e.wi(e.pev(o) + 0x208, 0); e.engine('PEntityOfEntOffset', e.r.choice([0, e.edict(e.ent())]))
    return [e.cstr('weapon_ak47')]
def _st(e): return [e.cstr(e.r.choice(['', 'abc', 'abc#1', '#x', 'a#'])), e.alloc(16)]
def _kv(e):
    k = e.alloc(16); f = e.r.randrange(87); d = 0x37CE90 + 16 * f; nm = e.cs(e.ru(d + 4)).decode() if e.r.random() < .9 else 'nokey'
    if e.r.random() < .3: nm = nm.upper()
    e.wi(k, 0, e.cstr(nm), e.cstr(e.r.choice(['12', '3.5', '1 2 3', '-7 0 90'])), 0); return [e.pev(e.ent()), k]
def _hit(e):
    o = e.ent(); w = e.ent(); e.virtual(o, 'CBaseEntity', 'Classify', e.r.choice([0, 1, 2, 7])); k = e.r.random()
    if k < .2: e.wi(e.edict(o) + 0x7C, 0)
    e.engine('PEntityOfEntOffset', e.edict(w) if k < .8 else 0); e.stub('TEXTURETYPE_Find', e.r.choice([67, 77]))
    e.engine('TraceTexture', e.r.choice([0] + [e.cstr(s) for s in ('wall', '-0wall', '+0~light', '{grate', '!water', '~x', ' sp', 'averyverylongtexturename', '-', )]))
    return [trace(e, e.r.choice([0, e.edict(o), e.edict(o)]))] + vec(e) + vec(e)
CASES = [
    case('UTIL_SharedRandomLong', _srl), case('UTIL_SharedRandomFloat', _srf), case('UTIL_UnsetGroupTrace', _none, n=5), case('UTIL_VecToAngles', _v2a),
    case('UTIL_EntitiesInBox', _inbox), case('UTIL_FindEntityInSphere', _sphere), case('UTIL_FindEntityByClassname', _bycls), case('UTIL_PlayerByIndex', _pbi),
    case('UTIL_GetPlayerUserId', _pbi), case('UTIL_EmitAmbientSound', _amb), case('UTIL_ScreenShake', _shake), case('UTIL_ScreenFadeBuild', _fb),
    case('UTIL_ScreenFadeWrite', _fw), case('UTIL_ScreenFadeAll', _fa), case('UTIL_ScreenFade', _f1), case('UTIL_dtos1', _d, n=20), case('UTIL_dtos2', _d, n=20),
    case('UTIL_ShowMessage', _sm), case('UTIL_ShowMessageAll', _sma), case('UTIL_SetOrigin', _so), case('UTIL_Approach', _app), case('UTIL_VarArgs', _va, n=20),
    case('UTIL_LogPrintf', _log, n=20), case('UTIL_IsMasterTriggered', _mast), case('UTIL_BloodStream', _bs), case('UTIL_BloodDrips', _bd), case('UTIL_RandomBloodVector', _rbv),
    case('UTIL_BloodDecalTrace', _bdt), case('UTIL_DecalTrace', _dt), case('UTIL_PlayerDecalTrace', _pdt), case('UTIL_Sparks', _pos), case('UTIL_Ricochet', _ric),
    case('UTIL_StringToVector', _s2v), case('UTIL_ClampVectorToBox', _cl), case('UTIL_Remove', _rem), case('UTIL_PrecacheOther', _po), case('UTIL_StripToken', _st),
    case('EntvarsKeyvalue', _kv), case('UTIL_TextureHit', _hit),
]
