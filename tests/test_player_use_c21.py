from test_player_round_c21 import *
def _find(e):
    cl = clientside(e); world(e); g2 = e.alloc(0x100); e.f(g2, 7.0); e.wu(0x552B94, g2)
    av = e.fn('AngleVectors', 'v', 'pooo', 'c', 0, lambda e, a: [e.f(x, *u) for x, u in zip(a[1:], [(lambda v: [c / math.sqrt(sum(d * d for d in v)) for c in v])([e.rs.uniform(-1, 1) for _ in range(3)]) for _ in range(3)])]); e.wu(0x543148, av)
    p = e.player(origin=vec(e, 50), view_ofs=vec(e, 20), v_angle=vec(e, 90)); l = []
    for i in range(e.r.randrange(0, 5)):
        o = e.ent(size_=0) if False else e.ent(vt=e.vtable('CBaseEntity', 70), origin=vec(e, 100), absmin=vec(e, 100), size=[e.r.choice([2.0, 100.0])] * 3) if False else e.ent('CBaseEntity', 0x1000, e.vtable('CBaseEntity', 70), '', origin=vec(e, 100), absmin=vec(e, 100), model=e.string(e.r.choice(['models/w_c4.mdl', 'models/x.mdl', 'models/x.mdl']))); l.append(o)
        e.f(e.pev(o) + 0xF4, *[e.r.choice([2.0, 100.0, 60.0])] * 3); d = e.r.choice([0.7, 0.7, 0.95, -0.5, -1.1]); m = e.r.choice([0.0, 0.0, 70.0, 100.0, 1.0])
        e.virtual(o, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 8, 0x10, 0x20, 0x38])); e.virtual(o, 'CBaseEntity', 'CanBeUsedBy', B(e, 0.9)); e.virtual(o, 'CBaseEntity', 'GetUseMinDot', d); e.virtual(o, 'CBaseEntity', 'GetUseMaxDistance', m)
    def nx(a):
        eds = [0] + [e.edict(o) for o in l]; i = eds.index(a[0]) + 1; return eds[i] if i < len(eds) else 0
    e.engine('FindEntityInSphere', ret=nx); return [p]
def _use(e):
    clientside(e, 0.03); world(e); p = e.player(button=e.r.choice([0, 0x20, 0x20, 0x20, 0x22]) | 0x2000, flags=e.r.choice([8, 0x208, 0x208, 0x208])); tank(e, p)
    if B(e, 0.7): e.wu(p + 0x5B4, 0)
    tr = e.ent('CFuncVehicle', speed=e.r.choice([0.0, 50.0]), impulse=200); e.wu(tr + 0x160, 5); e.virtual(tr, 'CBaseEntity', 'Classify', e.r.choice([14, 0])); e.virtual(tr, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 0x40, 0x40])); e.virtual(tr, 'CBaseEntity', 'OnControls', B(e, 0.8))
    e.set(e.pev(p), 'entvars_t', groundentity=e.r.choice([0, e.edict(tr), e.edict(tr)])); 
    if B(e, 0.2): e.engine('PEntityOfEntOffset', 0)
    e.set(p, 'CBasePlayer', m_afButtonPressed=e.r.choice([0, 0x20, 0x20]), m_afButtonReleased=e.r.choice([0, 0x20]), m_afPhysicsFlags=e.r.choice([0, 0, 2]))
    o = e.ent(); e.virtual(o, 'CBaseEntity', 'ObjectCaps', e.r.choice([0, 8, 0x10, 0x20, 0x38])); e.stub('CBasePlayer_FindUseEntity', e.r.choice([0, o, o, o])); e.stub('EMIT_SOUND_DYN'); return [p]
def _hused(e): p = _icon2(e); return [p, B(e)]
def _icon2(e):
    p = e.player(); e.set(p, 'CBasePlayer', m_iTeam=e.r.randrange(0, 4), m_flDisplayHistory=e.r.choice([0, 0, 0x10, 0x400000])); hints(e, p); e.virtual(p, 'CBaseEntity', 'IsAlive', B(e, 0.8)); e.wu(0x55209C, e.cstr(e.r.choice(['cs_training', 'de_dust']))); e.stub('ClientUI_Command'); return p
def _jump(e):
    clientside(e, 0.05); makevec(e); g = e.ent(classname=e.r.choice(['func_tracktrain', 'func_train', 'func_vehicle', 'worldspawn', 'func_wall']), flags=e.r.choice([0, 4]), velocity=vec(e)); e.stub('CBasePlayer_SetAnimation')
    p = e.player(flags=e.r.choice([0x208, 0x208, 0x4208, 0x4208, 8, 0xA08]), waterlevel=e.r.choice([0, 1, 0, 2]), groundentity=e.r.choice([0] + [e.edict(g)] * 6), velocity=vec(e, e.r.choice([20, 300])), basevelocity=vec(e), button=e.r.choice([0, 4, 4]))
    e.set(p, 'CBasePlayer', m_afButtonPressed=e.r.choice([0, 2, 2, 2]), m_afPhysicsFlags=e.r.choice([0, 8]), m_fLongJump=B(e, 0.8), m_flDuckTime=T(e) - e.r.choice([0.5, 0.5, 1.0, 2.0])); return [p]
def _duck(e): clientside(e); e.stub('CBasePlayer_SetAnimation'); return [e.player(button=e.r.choice([0, 4]))]
def _pts(e): clientside(e); p = e.player(frags=float(e.r.randrange(-2, 5))); e.set(p, 'CBasePlayer', m_iDeaths=3, m_iTeam=2); return [p, e.r.randrange(-4, 4), B(e)]
def _weather(e):
    clientside(e); world(e); find_by_class(e); p = e.player()
    for n in ('env_rain', 'func_rain', 'env_snow', 'func_snow'):
        if B(e, 0.25): e.ent(classname=n)
    return [p]
def _ptteam(e):
    clientside(e); world(e); l = [e.player() for _ in range(5)]; e.wi(e.globals + 0x90, e.r.choice([0, 3, 7])); g = rules(e); r = e.r.randrange(0, 3); e.virtual(g, 'CHalfLifeMultiplay', 'PlayerRelationship', lambda a: e.rs.choice([0, 1, 1]))
    if B(e): e.wi(e.edict(l[3]), 1)
    return [e.r.choice(l), 1, B(e)]
def _buy(e):
    clientside(e); p = e.player(); g = rules(e); bt = e.r.choice([0.1, 0.25, 1.5]); e.cvar(mp_buytime=bt); e.set(g, 'CHalfLifeMultiplay', m_fRoundStartTime=T(e) - e.r.choice([1.0, 14.0, 15.0, 20.0, 89.0, 90.0, 95.0]), m_bCTCantBuy=B(e, 0.4), m_bTCantBuy=B(e, 0.4))
    e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e, 0.9)); e.set(p, 'CBasePlayer', m_bShowBuyMenu=B(e, 0.9), m_bIsVIP=B(e, 0.2), m_iTeam=e.r.randrange(0, 4)); e.wi(p + 0x3DC, e.r.randrange(0, 32)); return [p, B(e)]
CASES = [case('CBasePlayer_FindUseEntity', _find, n=400), case('CBasePlayer_PlayerUse', _use, n=400), case('CBasePlayer_HostageUsed', _hused), case('CBasePlayer_Jump', _jump, n=400), case('CBasePlayer_Duck', _duck), case('CBasePlayer_Classify', _duck), case('CBasePlayer_AddPoints', _pts),
    case('CBasePlayer_SendWeatherInfo', _weather), case('CBasePlayer_AddPointsToTeam', _ptteam), case('CBasePlayer_AutoShowBuyMenu', _buy), case('CBasePlayer_CanPlayerBuy', _buy), case('PrintHostKicked', lambda e: (clientside(e), [e.r.choice([0, e.cstr('Bob')])])[1])]
