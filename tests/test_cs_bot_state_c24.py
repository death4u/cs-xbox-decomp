from botlib_c24 import *
def S(f, *names):
    def g(e):
        r = f(e)
        for n in names: e.stub(n)
        return r
    return g
def one(e): return [csbot(e)]
def _set(e):
    b = csbot(e)
    if flip(e, 0.1): e.wu(b + 0xA44, 0)
    return [b, b + e.r.choice(list(STATES.values()))]
def _hent(e): b = csbot(e); p = player(e); e.wi(e.edict(p) + 4, 9); return [b, p if flip(e, 0.7) else 0]
def _hidea(e):
    b = csbot(e); a = navarea(e)
    if flip(e, 0.7): e.wu(b + 0xA74, navarea(e))
    e.stub('FindNearbyHidingSpot', V3(e) if flip(e, 0.7) else 0); e.stub('CNavAreaGrid_GetNavArea', navarea(e)); e.stub('CCSBot_ComputePath', flip(e, 0.7) * 1); return [b, a if flip(e, 0.6) else 0, uni(e, -1, 20), 750.0, flip(e) * 1]
def _hides(e): b = csbot(e); e.stub('CNavAreaGrid_GetNearestNavArea', navarea(e) if flip(e, 0.8) else 0); e.stub('CCSBot_ComputePath', flip(e, 0.7) * 1); return [b, V3(e), uni(e, -1, 20), flip(e) * 1]
def _retreat(e): b = csbot(e); e.stub('FindNearbyRetreatSpot', V3(e) if flip(e, 0.8) else 0); e.stub('CCSBot_HideAtSpot'); return [b]
def _attack(e):
    b = csbot(e); p = player(e); e.wi(e.edict(p) + 4, 9)
    if flip(e, 0.4): e.wu(b + 0xA44, b + 0x9EC); e.b(b + 0xA04, flip(e, 0.8) * 1)
    if flip(e, 0.6): e.b(b + 0xA4C, 0)
    if flip(e): e.set(b, 'CCSBot', m_lookYaw=uni(e, -700, 700))
    return [b, p if flip(e, 0.95) else 0]
def _athide(e):
    b = csbot(e); e.b(b + 0xA04, flip(e) * 1)
    if flip(e): e.wu(b + 0xA44, b + 0x9EC)
    return [b]
def _moveto(e): return [csbot(e), V3(e), e.r.randrange(2)]
def _guard(e):
    b = csbot(e); e.stub('CCSBot_HideNearArea'); return [b, 500.0]
# weapon
def _reload(e): b = csbot(e, m_skill=e.r.choice([0.2, 0.5, 0.9])); e.stub('CBot_GetEnemiesRemaining', e.r.choice([0, 1, 1, 1, 3])); e.stub('FindNearbyRetreatSpot', V3(e) if flip(e, 0.7) else 0); e.stub('CCSBot_HideAtSpot'); e.stub('CBasePlayer_SelectItem'); return [b]
def _friend(e):
    b = csbot(e); H = [0]
    for i in range(4):
        p = player(e); H.append(e.edict(p)); e.virtual(p, 'CBaseEntity', 'IsPlayer', flip(e, 0.8) * 1)
    x = e.ent(); e.wu(e.edict(x) + 0x7C, 0); H.append(e.edict(x)); tracer(e, H, 0, 0.1, 'TraceLine'); return [b]
def _aim(e): return [csbot(e), e.r.choice([1.0, 0.9, 0.5, 0.05, uni(e, 0, 1)])]
def _fire(e):
    b = csbot(e); p = player(e, v_angle=[0.0, uni(e, 0, 360), 0.0]); e.b(p + 0x8B2, flip(e, 0.3) * 1); e.set(e.pev(p), 'entvars_t', weapons=e.r.choice([0, 0, 4])); handle(e, fld(e, b, 'm_enemy'), p if flip(e, 0.95) else 0, 0.03); t = now(e)
    if flip(e, 0.3): e.wu(b + 0x614, gun(e, b, e.r.choice([29, 1, 17, 20, 18, 28])))
    w = e.ru(b + 0x614)
    if w and flip(e, 0.8): e.wi(w + 0xD8, 30)
    o = e.rv(e.pev(b) + 8); d = e.r.choice([50, 70, 80, 300, 600, 900, 2000]); y = uni(e, 0, 360); a = y + e.r.choice([0, 0.2, 1, 3, 30])
    e.set(e.pev(b), 'entvars_t', v_angle=[0.0, a, 0.0], velocity=e.r.choice([[0.0] * 3, vec(e, 100)])); e.f(fld(e, b, 'm_aimSpot'), o[0] + d * math.cos(math.radians(y)), o[1] + d * math.sin(math.radians(y)), o[2])
    e.set(b, 'CCSBot', m_attackDelay=e.r.choice([0.0, 0.3]), m_skill=e.r.choice([0.2, 0.5, 0.7, 0.8])); e.stub('CCSBot_IsFriendInLineOfFire', flip(e, 0.3) * 1); return [b]
def _zoom(e): b = csbot(e, m_iFOV=e.r.choice([90, 60, 40, 25, 15])); 
def _zoom(e):
    b = csbot(e, m_iFOV=e.r.choice([90, 61, 60, 40, 25, 15]))
    if flip(e, 0.6): e.wu(b + 0x614, gun(e, b, e.r.choice([3, 13, 18, 24])))
    return [b, e.r.choice([100.0, 300.0, 301.0, 1499.0, 1500.0, 3000.0])]
def _item(e): b = csbot(e); return [gun(e, b) if flip(e, 0.95) else 0]
def _chain(e):
    b = csbot(e)
    for s in range(6):
        if flip(e, 0.6):
            w = gun(e, b, e.r.choice([1, 5, 6, 7, 29, 17, 24, 3]) if flip(e, 0.3) else 29, s)
            if flip(e, 0.3): e.set(w, 'CBasePlayerItem', m_pNext=gun(e, b, e.r.choice([1, 29, 18, 13])))
    return [b]
def _sel(e): b = _chain(e)[0]; e.stub('CBasePlayer_SelectItem'); return [b]
def _equip(e): b = csbot(e); e.stub('CBasePlayer_SelectItem'); return [b]
def _doeq(e): b = _equip(e)[0]; return [b, gun(e, b) if flip(e, 0.9) else 0]
def _gren(e):
    b = _equip(e)[0]
    for s in range(1, 5): e.wu(b + 0x5FC + 4 * s, gun(e, b, e.r.choice([1, 29, 28]) if s < 4 else e.r.choice([4, 9, 25])) if flip(e, 0.85) else 0)
    return [b, flip(e) * 1]
def _throw(e): return [csbot(e), V3(e)]
C = 'CCSBot_'
CASES = [case(C + 'SetState', _set), case(C + 'Idle', S(one, C + 'SetState'), n=10), case(C + 'EscapeFromBomb', S(one, C + 'SetState'), n=10), case(C + 'Follow', S(_hent, C + 'SetState'), n=30), case(C + 'UseEntity', S(_hent, C + 'SetState'), n=30),
    case(C + 'HideNearArea', _hidea), case(C + 'HideAtSpot', _hides), case(C + 'TryToRetreat', _retreat, n=50), case(C + 'Attack', _attack), case(C + 'IsAtHidingSpot', _athide, n=60), case(C + 'MoveTo', _moveto, n=30), case(C + 'GuardRandomZone', _guard),
    case(C + 'ReloadCheck', _reload, n=300), case(C + 'IsFriendInLineOfFire', _friend), case(C + 'ComputeWeaponSightRange', _friend, n=40), case(C + 'SetAimOffset', _aim), case(C + 'UpdateAimOffset', one), case(C + 'FireWeaponAtEnemy', _fire, n=500), case(C + 'AdjustZoom', _zoom),
    case('IsSniperRifle', _item), case(C + 'IsUsingSniperRifle', one), case(C + 'IsSniper', _chain), case(C + 'IsSniping', one), case(C + 'IsUsingMachinegun', one), case(C + 'IsPrimaryWeaponEmpty', one), case(C + 'IsPistolEmpty', one), case(C + 'DoEquip', _doeq), case(C + 'EquipBestWeapon', _equip),
    case(C + 'EquipPistol', _equip), case(C + 'EquipKnife', _equip), case(C + 'EquipGrenade', _gren), case(C + 'IsUsingKnife', one), case(C + 'IsUsingPistol', one), case(C + 'IsUsingGrenade', one), case(C + 'ThrowGrenade', _throw)]
