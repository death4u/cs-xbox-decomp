from c22lib import *
from test_func_break_c22 import angle_vectors
from test_buttons_c22 import find_chain
sizes(F16F670=1417, F1709B0=352, F16FEC0=616, F16F080=73, F170130=77)
STUBS = ('CLocalNav_RequestNav', 'CBaseAnimating_ResetSequenceInfo', 'CBaseAnimating_DispatchAnimEvents', 'CBasePlayer_AddAccount', 'CareerTasks_OnHostageRescued', 'CHalfLifeTraining_HostageDied', 'Broadcast', 'CBasePlayer_HostageUsed')
def hostage(e, **kw):
    """a hostage, e.p: the player whom he (mostly) follows"""
    r = e.r; t = e.rf(e.globals); client(e, 0.12); vectors(e); e.engine('AngleVectors', fn=angle_vectors); e.f(e.globals + 4, 0.05); e.f(0x552B30, 18.0); e.wi(0x552B4C, 7); tm = lambda: t + r.choice([-3.0, -1.0, 0.0, 0.0, 1.0])
    p = e.p = e.player(origin=vec(e, 150), velocity=r.choice([[0.0, 0.0, 0.0], vec(e, 200)]), flags=r.choice([8, 0x208, 0x208]), mins=[-16.0, -16.0, -36.0], deadflag=r.choice([0, 0, 0, 0, 1]), netname=e.string('Bob')); e.wi(e.edict(p) + 4, 3); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.85)); e.virtual(p, 'CBaseEntity', 'IsAlive', chance(e, 0.8))
    e.set(p, 'CBasePlayer', m_iTeam=r.choice([1, 2, 2, 2, 3, 0]), m_bShowHints=r.randrange(2), m_flDisplayHistory=r.choice([0, 0, 0x200060, 0x1000]), m_iHostagesKilled=2); e.wi(p + 0x330, r.choice([0, 3, 7, 8]), 5, r.choice([0, 6, 7]))
    d = dict(classname='hostage_entity', origin=vec(e, 150), velocity=r.choice([vec(e, 300), vec(e, 12), [0.4, 0.5, 0.0], [0.0, 0.0, 0.0]]), angles=vec(e, 90), v_angle=vec(e, 90), max_health=100.0, health=r.choice([100.0, 30.0, 5.0]), takedamage=r.choice([1.0, 1.0, 1.0, 0.0]), flags=r.choice([0x20, 0x220, 0x220, 0x220]), deadflag=r.choice([0, 0, 0, 0, 0, 2, 1]), effects=r.choice([0, 0, 0, 0x80, 1]), sequence=r.choice([3, 4]), frame=7.0, movetype=r.choice([4, 4, 5]), skin=r.choice([-1, 0, 2]), spawnflags=r.choice([0, 4]), model=r.choice([0, e.string('models/h.mdl')]), gravity=0.5, max_health_=0)
    d.pop('max_health_'); d.update(kw); o = e.ent('CHostage', **d); e.wi(e.edict(o) + 4, 4); nav = e.alloc(0x40)
    e.set(o, 'CHostage', m_LastHitGroup=r.randrange(9), m_hTargetEnt=r.choice([[e.edict(p), 3]] * 5 + [[0, 0], [e.edict(p), 2]]), m_hostageActivity=r.choice([1, 3, 4, 26]), m_bTouched=r.randrange(2), m_bRescueMe=r.choice([0, 0, 1]), m_flFlinchTime=tm(), m_flNextChange=tm(), m_flNextRadarTime=tm(), m_State=r.randrange(2), m_vStart=vec(e), m_vStartAngles=vec(e, 90), m_LocalNav=nav, nTargetNode=r.choice([-1, 0, 2]), vecNodes=[x for i in range(6) for x in vec(e, 60, 0.4)],
          m_hStoppedTargetEnt=[5, 5], m_flNextFullThink=t + r.choice([-1, 0, 0, -1, 1]), m_flPathCheckInterval=r.choice([0.1, 0.35, 0.5]), m_flLastPathCheck=tm(), m_nPathNodes=5, m_fHasPath=r.randrange(2), m_flPathAcquired=r.choice([-1.0, tm(), t - 1]), m_vOldPos=r.choice([vec(e), list(d['origin'])]), m_iHostageIndex=6, m_bStuck=r.choice([0, 0, 1]), m_flStuckTime=t - r.choice([1, 5, 9]))
    m = e.alloc(0x40); e.wu(0x552A8C, m); e.wu(m, e.vtable('CBotManager')); e.gr = rules(e, IsMultiplayer=chance(e, 0.7)); e.set(e.gr, 'CHalfLifeMultiplay', m_bMapHasRescueZone=r.randrange(2), m_flRestartRoundTime=r.choice([0.0, 0.0, 9.0]), m_iAccountCT=500, m_iHostagesRescued=1); e.cvar(mp_hostagepenalty=float(r.choice([0, 0.5, 5])))
    for n in STUBS: e.stub(n)
    e.stub('LookupActivity', r.choice([-1, 3, 3, 4, 9])); e.stub('CBaseAnimating_StudioFrameAdvance', 0.1); e.stub('SetController', 1.0); e.stub('UTIL_GetLocalPlayer', r.choice([0, p, o])); e.stub('CHostage_IsFollowingSomeone', chance(e, 0.8))
    e.stub('CLocalNav_PathTraversable', lambda a: e.rs.choice([0, 1, 2, 3])); e.stub('CLocalNav_GetFurthestTraversableNode', r.choice([-1, 0, 0, 3])); e.stub('CLocalNav_FindPath', r.choice([-1, -1, 12]), fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<f', 5.0))); e.stub('CLocalNav_SetupPathNodes', 4); e.stub('CLocalNav_CLocalNav', lambda a: a[0]); libc(e); return o
def _h(e): return [hostage(e)]
def _spawn(e): o = hostage(e); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0 if chance(e, 0.1) else e.alloc(0x24)); return [o]
def _pre(e): o = hostage(e); e.wu(0x5520C4, e.r.choice([0, e.cstr('models/other.mdl')])); return [o]
def _act(e): return [hostage(e), e.r.choice([1, 3, 4, 26])]
def _dmgmod(e): return [e.r.randrange(-1, 9), 30.0]
def _ann(e): o = hostage(e); return [o, e.p]
def _dmg(e):
    o = hostage(e); car = e.ent('CFuncVehicle'); e.virtual(car, 'CBaseEntity', 'Classify', 14); e.set(car, 'CFuncVehicle', m_pDriver=e.r.choice([0, e.p, e.p])); e.virtual(car, 'CBaseEntity', 'IsPlayer', chance(e)); e.engine('PvEntPrivateData', None)
    if e.get(car, 'CFuncVehicle', 'm_pDriver') == 0: e.virtual(car, 'CBaseEntity', 'IsPlayer', 0)
    a = e.r.choice([0, e.p, e.p, e.p, car]); return [o, 0, e.pev(a) if a else 0, e.r.choice([5.0, 12.4, 60.0]), 2]
def _use(e): o = hostage(e, takedamage=e.r.choice([1.0, 1.0, 1.0, 1.0, 0.0])); return [o, e.p, 0, 3, 0.0]
def _touch(e):
    o = hostage(e); q = e.ent(classname=e.r.choice(['hostage_entity', 'x']), origin=vec(e, 200)); return [o, e.r.choice([e.p, e.p, q])]
def players(e):
    """the chain of the entities of class player"""
    l = []; vt = e.vtable('CBasePlayer'); e.vtp = vt
    for i in range(e.r.randrange(5)):
        p = e.player(flags=e.r.choice([8, 8, 8, DORMANT]), deadflag=e.r.choice([0, 0, 1])); e.virtual(p, 'CBaseEntity', 'IsPlayer', chance(e, 0.8)); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 2, 2])); l.append(p)
    eds = [e.edict(p) for p in l]
    if l and chance(e, 0.15): e.wi(e.edict(l[-1]) + 0x7C, 0)
    if l and chance(e, 0.15): e.wi(e.pev(l[-1]) + 0x208, 0)
    find_chain(e, eds)
def _msg(e): o = hostage(e); players(e); return [o]
def _think(e):
    o = hostage(e, deadflag=e.r.choice([0, 0, 0, 0, 0, 0, 2])); vt = 0
    def near(): return e.ent(origin=[x + e.r.choice([5.0, 100.0, 400.0]) for x in e.rv(e.pev(o) + 8)])
    l = {b'info_hostage_rescue': [near() for _ in range(e.r.choice([0, 0, 1, 2]))], b'info_player_start': [near() for _ in range(e.r.randrange(3))]}
    def find(a): m = [e.edict(x) for x in l[e.cs(a[2])]]; return (m + [0])[m.index(a[0]) + 1 if a[0] else 0]
    e.engine('FindEntityByString', find); e.engine('EntOffsetOfPEntity', 16)
    for n in ('CHostage_DoFollow', 'CHostage_SendHostagePositionMsg', 'CHostage_SendHostageEventMsg'): e.stub(n)
    return [o]
def _loc(e): o = hostage(e, m_=0) if 0 else hostage(e); e.set(o, 'CHostage', m_hTargetEnt=[e.edict(e.p), 3]); return [o, e.pev(e.ent(origin=[x + e.r.choice([e.r.uniform(-5, 5), e.r.uniform(-90, 90)]) for x in e.rv(e.pev(o) + 8)])) + 8]
def _follow(e):
    o = hostage(e); e.stub('CHostage_Wiggle')
    if chance(e, 0.3): e.set(e.pev(e.p), 'entvars_t', origin=[x + e.r.uniform(-40, 40) for x in e.rv(e.pev(o) + 8)])
    if chance(e, 0.3): e.set(o, 'CHostage', vecNodes=[x + e.r.uniform(-16, 16) for x in e.rv(e.pev(o) + 8)])
    return [o]
def _nav(e): o = hostage(e); e.wi(0x7D6D4C, 0); trace(e, frac=(0.0, 0.5, 1.0)); return [o]
def _step(e):
    o = hostage(e, flags=e.r.choice([0x220] * 5 + [0x20]), velocity=e.r.choice([vec(e, 300, 0), vec(e, 300, 0), vec(e, 0.5)])); org = e.rv(e.pev(o) + 8); g = e.alloc(0x14); e.wu(0x552AE0, g); e.f(g + 12, 800.0); k = [0]
    def tr(e, a):
        k[0] += 1; n = e.rs.choice([0.0, 0.0, 0.0, 0.7, 1.0]) if k[0] == 1 else e.rs.choice([1.0, 1.0, 1.0, 0.8, 0.0]); z = e.rs.choice([1.0, 6.0]) * (k[0] ** 0.5)
        e.u.mem_write(a[5], struct.pack('<4i8fIi', 0, e.rs.random() < 0.08, 1, 0, e.rs.choice([0.1, 0.5, 0.5, 0.9, 1.0]), org[0] + z, org[1] - z, org[2] + 9, 1.0, 0.0, 0.5, n, 0, 0))
    e.engine('TraceMonsterHull', fn=tr); return [o]
def _spec(e):
    client(e, 0.15); o = e.ent(flags=e.r.choice([8, 0x4000000, 0x4000008]), impulse=e.r.choice([0, 1, 1, 1, 5]), fixangle=1); l = [e.ent(origin=vec(e), angles=vec(e, 90)) for _ in range(e.r.randrange(4))]; eds = [e.edict(x) for x in l]; w = e.r.choice([0, e.edict(e.ent())]); ring = eds + [w]
    e.wu(0x5BDA58, e.r.choice([0] + eds)); e.engine('EntOffsetOfPEntity', lambda a: 0 if a[0] == w else 16) if eds else ring.__setitem__(0, 0); e.engine('FindEntityByString', lambda a: ring[(ring.index(a[0]) + 1) % len(ring) if a[0] in ring else 0]); return [o]
N = 'atol: positions in the hundreds that cancel'
CASES = [case('CBaseSpectator_SpectatorImpulseCommand', _spec), case('CBaseSpectator_SpectatorThink', _spec, n=100), case('CHostage_Spawn', _spawn), case('CHostage_Precache', _pre, n=60), case('CHostage_SetActivity', _act), case('CHostage_IdleThink', _think, n=800), case('CHostage_Remove', _h, n=10), case('CHostage_RePosition', _h, n=60), case('CHostage_GetModifiedDamage', _dmgmod, n=60), case('CHostage_PlayPainSound', _h, n=100),
    case('CHostage_SetFlinchActivity', _h), case('CHostage_SetDeathActivity', _h), case('CHostage_AnnounceDeath', _ann), case('CHostage_TakeDamage', _dmg, n=600), case('CHostage_Use', _use, n=600), case('CHostage_PlayFollowRescueSound', _h, n=60), case('CHostage_GiveCTTouchBonus', _ann, n=60), case('CHostage_ObjectCaps', _h, n=2), case('CHostage_Touch', _touch, atol=1e-4, note=N), case('CHostage_PointAt', _loc, n=60, atol=1e-4, note=N),
    case('CHostage_MoveToward', _loc, n=400, atol=1e-4, note=N), case('CHostage_DoFollow', _follow, n=1000, atol=1e-4, note=N), case('CHostage_NavReady', _nav, n=400), case('CHostage_SendHostagePositionMsg', _msg), case('CHostage_SendHostageEventMsg', _msg), case('CHostage_Wiggle', _h, atol=1e-4, note=N), case('CHostage_PreThink', _step, n=600, atol=1e-4, note=N)] + class_cases('CHostage_GetClassPtr', 'hostage_entity')[1:]
