from c23lib import *
from test_multiplay2_c23 import fcv, slots, libc
from test_client_c23 import _gcp, st
def _sd(e): bots(e); e.wi(0x552ABC, e.r.choice([0, 1, 1])); [e.wi(a, 7) for a in range(0x552B34, 0x552B4C, 4)]; return []
def _sa(e):
    n = 6; a = e.alloc(0x318 * n); rules(e); e.wi(G_GAMERULES, e.ru(G_GAMERULES) * B(e, .8)); bots(e); e.stub('LinkUserMessages')
    for i in range(n): d = a + 0x318 * i; o = e.alloc(16); e.wi(o, e.vtable('CBaseEntity', 64), d + 0x80); e.wi(d, B(e, .2)); e.wi(d + 0x7C, o * B(e, .8)); e.wi(d + 0x288, d); e.wi(d + 0x80, e.string('cls%d' % i)); e.wi(d + 0x224, e.r.choice([0, 8, DORMANT]))
    return [a, e.r.randrange(n + 1), e.r.randrange(4)]
def _pt(e): p = e.player(); e.wi(e.edict(p) + 0x7C, p * B(e, .8)); return [e.edict(p) * B(e, .8)]
def _pcl(e): s = e.alloc(0x600); e.wi(e.globals + 0x9C, s * B(e)); e.stub('CChangeLevel_ChangeList', 3); return []
def _sf(e):
    rules(e); e.wi(G_GAMERULES, e.ru(G_GAMERULES) * B(e, .8)); bots(e); e.wi(0x5425D4, B(e, .3)); st(e, 'CLocalNav_Think', 'CBotManager_StartFrame'); c = e.alloc(20); e.f(c + 12, 2.0); e.wi(0x5BDA4C, c * B(e)); e.engine('CVarGetPointer', c * B(e)); return []
def _pc(e): e.wi(0x7D6D4C, B(e)); e.wi(0x552974, B(e)); e.wi(0x5430D8, e.cstr('m1'), e.cstr('m2'), e.cstr('m3')); e.stub('CLIENT_PrecacheEvent', 0x12345); e.stub('UTIL_PrecacheOther'); return []
def _gd(e): rules(e); g = e.ru(G_GAMERULES); e.virtual(g, RULES, 'GetGameDescription', e.cstr('CS')); e.wi(G_GAMERULES, g * B(e)); return []
def _cust(e): p = e.player(); e.wi(e.edict(p) + 0x7C, p * B(e, .9)); c = e.alloc(0xA0); e.wi(c + 0x44, e.r.randrange(-1, 5)); e.wi(c + 0x94, 5); e.stub('CBasePlayer_SetCustomDecalFrames'); return [e.edict(p) * B(e, .9), c * B(e, .9)]
def _spth(e): e.stub('CBaseSpectator_SpectatorThink'); return _pt(e)
def target(e, p, ok=.7):
    t = e.player(origin=vec(e), view_ofs=vec(e, 50), iuser1=e.r.choice([0, 0, 1])); e.wi(e.edict(t) + 4, 9)
    if B(e, .9): e.wi(p + 0x1A0, e.edict(t), 9 if B(e, ok) else 8)
    return t
def _vis(e):
    p = e.player(origin=vec(e), view_ofs=vec(e, 50), flags=e.r.choice([8, 0x4008, 0x100008]), iuser2=e.r.choice([0, 1, 1])); client(e); target(e, p); e.set(p, 'CBasePlayer', m_afPhysicsFlags=e.r.choice([0, 0x20, 0x20])); v = e.ent(origin=vec(e), view_ofs=vec(e, 9), flags=e.r.choice([0, 0x4000])); e.engine('SetFatPVS', 0x111); e.engine('SetFatPAS', 0x222)
    a = e.alloc(8); e.wi(a, 5, 5); return [e.edict(v) * B(e, .3), e.edict(p), a, a + 4]
PVS = 0x5283F0
def leafs(e, ed): e.wi(ed + 0x10, 7, e.r.choice([-1, 0, 2, 5])); e.h(ed + 0x18, *[e.r.randrange(9) for i in range(48)])
def _rpvs(e): p = e.edict(e.player()); leafs(e, p); return [p, e.r.randrange(32)]
def samepvs(e, ed, n): a = PVS + 0xE8C * n; e.w(a + 0xE24, e.rd(ed + 0x10, 8 + 96))
def _cpvs(e):
    p = e.edict(e.player()); leafs(e, p); n = e.r.randrange(32); samepvs(e, p, n); k = e.r.randrange(4)
    if k == 1: e.wi(PVS + 0xE8C * n + 0xE24, 8)
    if k == 2: e.wi(PVS + 0xE8C * n + 0xE28, 3)
    if k == 3: e.h(PVS + 0xE8C * n + 0xE2C + 2 * e.r.randrange(6), 99)
    return [p, n]
def _recent(e): n, t = e.r.randrange(32), 100.0; k = e.r.randrange(900); e.f(PVS + 0xE8C * n + 4 * k, e.r.choice([0.0, 98.5, 99.0, 99.5, 100.0])); return [n, k, t]
def look(e, **kw):
    c = e.r.choice; f = lambda *a: c(a)
    d = dict(modelindex=c([5, 5, 5, 5, 0]), model=e.string('models/x.mdl'), effects=c([0, 0, 0, 8, 0x80]), flags=c([8, 0, 0x108, 0x4008, 1 << 29, 1 << 26]), animtime=c([0.0, 12.3456, 100.0]), velocity=c([[0, 0, 0], [0, 0, 0], [1.0, 0, 0], [0, 1.0, 0], [0, 0, 1.0]]), origin=vec(e), angles=vec(e, 90), mins=vec(e, 9), maxs=vec(e, 90), frame=1.5, skin=3, scale=2.0, solid=3, colormap=77, movetype=c([3, 12]), sequence=9, framerate=1.25, body=2, rendermode=4, renderamt=200.7, renderfx=5, rendercolor=[10.5, 20.0, 255.0],
             playerclass=2, basevelocity=vec(e, 9), weaponmodel=e.string('models/p_x.mdl'), gaitsequence=4, friction=.9, gravity=1.0, health=87.6, groupinfo=c([0, 1, 2]), vuser1=vec(e, 9)); d.update(kw); return d
def _pack(e):
    c = e.r.choice; h = e.player(**look(e, flags=8, groupinfo=c([0, 0, 1, 3]))); hd = e.edict(h); leafs(e, hd); o = c([h, None, None, None, None]) or e.ent(**look(e)); od = e.edict(o); w = e.ent(); e.ents.insert(0, w)
    if B(e, .8): samepvs(e, hd, e.ents.index(h))
    n = e.ents.index(h); k = e.r.randrange(1, 900); e.f(PVS + 0xE8C * n + 4 * k, c([0.0, now(e), now(e) - 2])); e.set(e.pev(o), 'entvars_t', aiment=c([0, e.edict(w), hd]), owner=c([0, hd, hd, e.edict(w)])); maxcl(e, c([1, 2, 32])); e.engine('CheckVisibility', B(e, .8)); s = e.alloc(256); e.randomize(s, 63)
    if B(e, .1): e.set(e.pev(o), 'entvars_t', model=-e.strs)
    return [s, k, od, hd, c([0, 1, 1]), int(o == h or B(e)), 0x5555]
def _base(e): s = e.alloc(256); p = e.ent(**look(e)); return [B(e), 7, s, e.edict(p), 33] + vec(e, 30) + vec(e, 30)
def _fi(e): e.engine('DeltaFindField', lambda a: sum(e.cs(a[1])) & 63); return [0x4444]
def _enc(a):
    def f(e):
        e.wi(a, B(e)); [e.wi(x + 0x20, i + 1) for i, x in enumerate(range(0x37C7F8, 0x37CA84 - 0x23, 0x24))]; e.engine('DeltaFindField', lambda a: sum(e.cs(a[1])) & 63); f1, t = e.alloc(256), e.alloc(256); e.h(t + 10, e.r.choice([3, 4])); e.engine('GetCurrentPlayer', 2); e.b(t + 8, e.r.choice([3, 12, 12])); e.h(t + 0x16, e.r.choice([0, 1])); e.h(f1 + 0x16, e.r.choice([0, 1])); e.wi(t + 0x28, e.r.choice([0, 1, 2, 3, 16, 17])); e.f(t + 0x30, 5.7); e.f(f1 + 0x30, e.r.choice([5.1, 6.0])); return [0x4444, f1, t]
    return f
def _reg(e): return []
def wpn(e, id):
    w = e.ent('CBasePlayerWeapon'); e.randomize(w + 0x78, 60, -1, 2); [e.f(w + k, e.r.choice([-1.0, -0.001, 0.0, .5])) for k in (0xC4, 0xC8, 0xCC, 0x150)]; e.virtual(w, 'CBasePlayerItem', 'GetWeaponPtr', w * B(e, .9)); e.virtual(w, 'CBasePlayerItem', 'UseDecrement', B(e, .9)); e.virtual(w, 'CBasePlayerItem', 'GetItemInfo', 1, lambda e, a, i=id: e.w(a[1] + 0x20, struct.pack('<i', i)) if a[1] < STK0 or a[1] >= STK1 else e.u.mem_write(a[1] + 0x20, struct.pack('<i', i))); return w
def _gwd(e):
    p = e.player(); e.stub('Xbox_Error')
    for i in range(e.r.choice([0, 1, 3, 7])): w = wpn(e, e.r.choice([-1, 32] + list(range(32)) * 2)); s = p + 0x5FC + 4 * e.r.randrange(6); e.wi(w + 0xB4, e.ru(s)); e.wi(s, w)
    a = e.alloc(0x44 * 16); e.randomize(a, 100); e.wi(e.edict(p) + 0x7C, p * B(e, .95)); return [e.edict(p), a]
def ucd(e):
    c = e.r.choice; client(e, .2); e.b(0x552BA8, B(e)); g = rules(e); e.virtual(g, RULES, 'IsFreezePeriod', B(e)); p = e.player(**look(e, flags=8)); q = target(e, p)
    for x in (p, q): v = e.pev(x); e.randomize(v + 0x174, 3); e.randomize(v + 0x210, 24); e.set(v, 'entvars_t', viewmodel=e.string('v'), weapons=c([0, 4]), teleport_time=5.5, iuser1=c([0, 4, 4]), waterlevel=2); e.randomize(x + 0x2C, 19); e.b(x + 0x39C, B(e)); e.b(x + 0x3D1, B(e)); e.wi(x + 0x3DC, c([0, 2, 3])); w = wpn(e, 5); e.wi(w + 0xD0, 3); e.wi(x + 0x614, w * B(e, .9)); e.wi(x + 0x620 + 12, 55); e.f(x + 0x158, .5)
    e.engine('GetPhysicsInfoString', e.cstr('\\slj\\0')); s = e.alloc(0x200); return [e.edict(p), B(e, .85), s]
def _cs(e): p = e.player(groupinfo=e.r.choice([0, 3]), flags=e.r.choice([8, 0x4008])); e.wi(e.edict(p) + 0x7C, p * B(e, .9)); return [e.edict(p), 0, 77]
def _ce(e): return _cs(e)[:1]
def _inc(e): e.cvar(mp_consistency=float(B(e))); return [0, e.cstr('models/x.mdl'), e.alloc(128)]
def _del(e): libc(e); o = e.alloc(16); return [o, e.r.randrange(4)]
def _kv(e): k = e.alloc(16); e.wi(k, 0, e.cstr(e.r.choice(['buying', 'bombradius', 'foo'])), e.cstr(e.r.choice(['1', '500', '2048', '2049', '9000'])), 0); return [e.ent('CMapInfo'), k]
def _o(e): return [e.alloc(16)]
def _ms(e): return [e.ent('CMapInfo', solid=3, movetype=5, effects=8)]
CASES = [case('ServerDeactivate', _sd, n=20), case('ServerActivate', _sa), case('PlayerPreThink', _pt, n=30), case('PlayerPostThink', _pt, n=30), case('ParmsChangeLevel', _pcl, n=10), case('StartFrame', _sf), case('ClientPrecache', _pc, n=12), case('GetGameDescription', _gd, n=10), case('PlayerCustomization', _cust),
    case('SpectatorConnect', _pt, n=30), case('SpectatorThink', _spth, n=30), case('SetupVisibility', _vis, n=300), case('ResetPlayerPVS', _rpvs, n=20), case('CheckPlayerPVSLeafChanged', _cpvs), case('CheckEntityRecentlyInPVS', _recent), case('AddToFullPack', _pack, n=1500), case('CreateBaseline', _base), case('Entity_FieldInit', _fi, n=2),
    case('Entity_Encode', _enc(0x5BDA48)), case('Player_Encode', _enc(0x5BDA44)), case('Custom_Entity_FieldInit', _fi, n=2), case('Custom_Encode', _enc(0x5BDA40)), case('RegisterEncoders', _reg, n=2), case('GetWeaponData', _gwd), case('UpdateClientData', ucd, n=400), case('CmdStart', _cs, n=50), case('CmdEnd', _ce, n=60), case('InconsistentFile', _inc, n=10),
    case('CMultiplayGameMgrHelper_scalar_delete', _del, n=20), case('CMapInfo_KeyValue', _kv), case('IVoiceGameMgrHelper_ctor', _o, n=2), case('IVoiceGameMgrHelper_dtor', _o, n=2), case('IVoiceGameMgrHelper_scalar_delete', _del, n=20), case('GetClassPtr_CMapInfo', _gcp, n=60), case('CMapInfo_Spawn', _ms, n=3)]
size(a142B60=0x142C36 - 0x142B60, a142C40=0x142D47 - 0x142C40, a142DF0=0x142ECE - 0x142DF0)
