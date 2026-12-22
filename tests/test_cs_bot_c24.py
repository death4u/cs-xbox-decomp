from botlib_c24 import *
def B(e, **kw): b = bot(e); e.set(b, 'CCSBot', **kw); return b
def weapon(e, b, id=None, cls='CBasePlayerWeapon'):
    w = e.ent(cls, size=0x200); i = id or e.r.randrange(1, 31); e.wi(0x527D40 + 0x2C * i + 0x1C, e.r.randrange(1, 100))
    e.set(w, 'CBasePlayerWeapon', m_iId=i, m_iClip=e.r.choice([-1, 0, 5, 30]), m_fInReload=flip(e, 0.3) * 1, m_fInSpecialReload=flip(e, 0.3) * 1); e.set(b, 'CBasePlayer', m_pActiveItem=w); return w
def _len(e): a = V3(e, 5); return [a, e.r.choice([uni(e, 0, 9), uni(e, -9, 9)])]
def _len2(e):
    a = V3(e, 5, v=e.r.choice([[3.0, 4.0, 0.0], None])); return [a, e.r.choice([5.0, uni(e, 0, 9)])]
def _n2(e): return [V3(e, 5, v=e.r.choice([[0.0, 0.0, 1.0], None]))]
def _item(e): b = B(e); return [weapon(e, b)]
def _shield(e):
    b = B(e); e.wi(0x7D6D4C, flip(e) * 1); e.b(0x552BA8, flip(e) * 1); e.b(b + 0x8B2, flip(e) * 1); e.set(e.pev(b), 'entvars_t', weapons=e.r.getrandbits(5))
    if flip(e, 0.1): e.wu(b + 4, 0)
    return [b]
def _dead(e): return [e.ent(deadflag=e.r.randrange(0, 6))]
def _ang(e): return [e.r.choice([0.0, 45.0, 135.0, 225.0, 315.0, 360.0, 180.0, -180.0, uni(e, -900, 900), uni(e, 0, 360)])]
def _eq(e): a = V3(e); v = e.rv(a); return [a, V3(e, v=[x + e.r.choice([0.0, 0.0, 0.5, -0.5, 1.0, 3.0]) for x in v]), e.r.choice([1.0, 0.6, 2.0])]
def _name(e): return [e.cstr(e.r.choice(['Bot Albert', 'zed', 'Zed', 'A', 'Bot 12', '12', 'x y Mike33', 'Ben ', 'a b 9'])) if flip(e, 0.95) else 0]
def _rel(e):
    b = B(e)
    if flip(e, 0.9): weapon(e, b)
    return [b]
def _face(e):
    b = B(e); p = player(e, v_angle=[uni(e, -80, 80), uni(e, 0, 360), 0.0], punchangle=vec(e, 3)); anglevectors(e)
    if flip(e):
        d = [q - r for q, r in zip(e.rv(e.pev(b) + 8), e.rv(e.pev(p) + 8))]; e.set(e.pev(p), 'entvars_t', v_angle=[0.0, math.degrees(math.atan2(d[1], d[0])) + uni(e, -40, 40), 0.0])
    if flip(e): e.wi(0x7D6D4C, 1); e.wu(0x552B94, e.alloc(0x100))
    return [b, p]
def _sup(e): t = now(e); return [B(e, m_surpriseTimestamp=t - uni(e, 0, 10), m_surpriseDelay=uni(e, 0, 1))]
def _task(e): b = B(e); p = player(e); e.wi(e.edict(p) + 4, 9); return [b, e.r.randrange(20), p if flip(e) else 0]
def _noise(e): t = now(e); return [B(e, m_noiseTimestamp=e.r.choice([0.0, t, t - 0.2, t - 1]), m_reactionTime=uni(e, 0, 0.5))]
def _enemy(e):
    b = B(e, m_enemyDeathTimestamp=now(e) - uni(e, 0, 1.5), m_skill=uni(e, 0, 1)); handle(e, fld(e, b, 'm_enemy'), player(e, alive=flip(e, 0.3)) if flip(e, 0.9) else 0); return [b]
def _look(e): return [B(e, m_lookAtSpotState=e.r.randrange(3), m_lookAtSpotPriority=e.r.randrange(4)), e.r.randrange(4)]
def _vm(e): f = lambda: e.r.choice([0.0, 1.0, -1.0, 0.5, 3.0]); return [B(e, m_lookYawVel=f(), m_lookPitchVel=f()), 1.0]
def _part(e): return [B(e, m_isEnemyVisible=flip(e) * 1, m_visibleEnemyParts=e.r.getrandbits(5)), 1 << e.r.randrange(5)]
def _fov(e): return [B(e, m_iFOV=e.r.choice([90, 60, 61, 40, 25, 26, 15]))]
def _z(e): b = B(e, m_isCrouching=flip(e) * 1); e.set(e.pev(b), 'entvars_t', view_ofs=vec(e, 20), velocity=vec(e, e.r.choice([4, 9, 200]))); return [b]
CASES = [case('Vector2D_IsLengthLessThan', _len2), case('Vector2D_NormalizeInPlace', _n2), case('Vector_IsLengthLessThan', _len2), case('Vector_IsLengthGreaterThan', _len2), case('IsSecondaryWeaponItem', _item), case('CBasePlayer_IsProtectedByShield', _shield),
    case('IsNotDead', _dead, n=30), case('OppositeDirection', lambda e: [e.r.randrange(5)], n=30), case('DirectionToAngle', lambda e: [e.r.randrange(5)], n=30), case('AngleToDirection', _ang), case('NormalizeAngle', _ang), case('VectorsAreEqual', _eq), case('GetBotNameSkill', _name),
    case('CBot_IsActiveWeaponReloading', _rel), case('CBot_IsPlayerFacingMe', _face), case('CBot_IsPlayerLookingAtMe', _face), case('CCSBot_GetSurpriseDelay', _sup), case('CCSBot_SetTask', _task, n=20), case('CCSBot_IsNoiseHeard', _noise), case('CCSBot_GetEnemy', _enemy),
    case('CCSBot_IsLookingAtSpot', _look), case('CCSBot_IsViewMoving', _vm), case('CCSBot_IsEnemyPartVisible', _part), case('CCSBot_GetZoomLevel', _fov), case('CCSBot_GetFeetZ', _z, n=30), case('CCSBot_IsAwareOfEnemyDeath', _enemy), case('CCSBot_IsNotMoving', _z), case('CCSBot_GetEyePosition', _z, n=30)]
