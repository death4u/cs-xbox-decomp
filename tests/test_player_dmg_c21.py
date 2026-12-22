from c21lib import *
def _msgs(e): e.wi(0x552998, e.r.choice([0, 0, 0, 5])); return []
def _csmodel(e): return [e.r.randrange(-1, 34)]
def _model(e):
    p = e.player(); e.set(p, 'CBasePlayer', m_iTeam=e.r.randrange(0, 4), m_iModelName=e.r.randrange(0, 11))
    e.engine('InfoKeyValue', ret=lambda a: e.late('mdl', e.rs.choice(['urban', 'gsg9', 'gign', 'sas', 'vip', 'leet', 'arctic', 'guerilla', 'terror', '']))); return [p]
def _players(e, n):
    l = []
    for i in range(n):
        p = e.player(deadflag=e.r.choice([0, 0, 0, 2]), flags=e.r.choice([8, 8, 1 << 31]), netname=e.string(e.r.choice(['Joe', 'Bob']))); l.append(p)
        e.virtual(p, 'CBaseEntity', 'IsPlayer', B(e, 0.9)); e.virtual(p, 'CBasePlayer', 'IsBot', B(e))
        e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 2, 2]), m_bIgnoreRadio=B(e, 0.2))
    return l
def _radio(e):
    world(e); find_by_class(e); clientside(e); l = _players(e, e.r.randrange(1, 5)); p = l[0]; t = e.rf(e.globals); e.h(0x527D30, 123)
    e.set(p, 'CBasePlayer', m_flRadioFloodTime=e.r.choice([0.0, t - 5.0, t - 3.0, t - 8.0]))
    if B(e, 0.1): e.wu(e.pev(l[-1]) + 0x208, e.r.choice([0, e.edict(e.ents[0])]))
    return [p, e.cstr('%!MRAD_a'), e.r.choice([0, e.cstr('#Roger')]), B(e)]
def _pain(e):
    p = e.player(); e.set(p, 'CBasePlayer', m_iKevlar=e.r.randrange(0, 3)); e.stub('EMIT_SOUND_DYN'); return [p, e.r.randrange(0, 9), B(e)]
def _dsnd(e): p = e.player(); clientside(e); e.stub('EMIT_SOUND_DYN'); return [p]
def _train(e): m = e.r.randrange(1, 300); return [e.r.choice([0, -3, m * 33 // 100, m, e.r.randrange(0, m + 1)]), m]
def _th(e): p = e.player(); clientside(e, 0.3); e.stub('CBaseMonster_TakeHealth', 1); return [p, 5.5, 64]
def _gun(e):
    p = e.player(origin=vec(e), view_ofs=vec(e, 50)); clientside(e, 0.3); e.stub('ClientSide_GetGunPosition', lambda a: a[0]); return [p, e.alloc(12)]
def _trace(e):
    world(e); clientside(e, 0.05); p, q = _players(e, 2); e.cvar(mp_friendlyfire=float(B(e))); e.set(e.pev(p), 'entvars_t', takedamage=e.r.choice([0.0, 2.0, 2.0, 2.0, 2.0]))
    e.set(p, 'CBasePlayer', m_iKevlar=e.r.randrange(0, 3)); e.virtual(p, 'CBaseEntity', 'BloodColor', 247)
    for n in ('CBaseMonster_BloodSplat', 'UTIL_BloodDrips', 'AddMultiDamage', 'EMIT_SOUND_DYN'): e.stub(n)
    tr = e.alloc(0x40); e.f(tr + 0x14, *vec(e)); e.f(tr + 0x24, *vec(e, 1)); e.wi(tr + 0x34, e.r.randrange(0, 10))
    return [p, e.pev(q), e.r.uniform(0, e.r.choice([10, 60, 100]))] + vec(e, 1) + [tr, 2]
def _kwn(e):
    world(e); find_by_class(e); q = e.player(flags=e.r.choice([8, 8, 8, 0]))
    w = e.ent(classname=e.r.choice(['weapon_ak47', 'monster_x', 'func_tank', 'grenade'])); it = e.ent(); e.wi(it + 0xB8, 28)
    e.wu(0x527D40 + 28 * 0x2C + 0x18, e.cstr(e.r.choice(['weapon_ak47', 'knife']))); e.wu(q + 0x614, e.r.choice([0, it, it]))
    k = e.r.randrange(4); fl = e.ru(e.pev(q) + 0x1A4) & 8
    if B(e, 0.1): e.wu(e.pev(q) + 0x208, 0); e.engine('PEntityOfEntOffset', e.r.choice([0, e.edict(q)]))
    return [e.pev(q) if k < 2 else 0 if k == 2 and fl else e.pev(w), e.pev(q)]
def _log(e):
    p, q = _players(e, 2); cvarval(e, 0x37D63C, float(e.r.randrange(0, 4))); e.set(p, 'CBasePlayer', m_iTeam=e.r.randrange(0, 5))
    e.engine('GetPlayerAuthId', ret=lambda a: e.late(str(a[0]), 'id%d' % (a[0] & 0xFFFF)))
    return [e.r.choice([0, p, p, p, p, p]), e.r.choice([0, q, q, q, q, q]), B(e)] + [e.r.randrange(0, 101) for _ in range(4)] + [e.cstr('ak47')]
CASES = [case('LinkUserMessages', _msgs, n=20), case('GetCSModelName', _csmodel), case('CBasePlayer_SetPlayerModel', _model), case('CBasePlayer_Radio', _radio),
    case('CBasePlayer_Pain', _pain), case('CBasePlayer_DeathSound', _dsnd), case('TrainSpeed', _train), case('CBasePlayer_TakeHealth', _th),
    case('CBasePlayer_GetGunPosition', _gun), case('CBasePlayer_TraceAttack', _trace), case('GetKillerWeaponName', _kwn), case('LogAttack', _log)]
