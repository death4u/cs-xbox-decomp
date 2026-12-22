from botlib_c24 import *
def _b(e):
    p = bot(e); e.set(p, 'CBot', m_isRunning=flip(e), m_isCrouching=flip(e), m_buttonFlags=e.r.getrandbits(16), m_forwardSpeed=uni(e, -9, 9), m_strafeSpeed=uni(e, -9, 9), m_verticalSpeed=uni(e, -9, 9), m_jumpTimestamp=uni(e, 0, 9),
        m_postureStackIndex=e.r.randrange(0, 9), m_flPreviousCommandTime=now(e) - uni(e, 0, 0.4)); return p
def _one(e): return [_b(e)]
def _damage(e):
    e.stub('CBasePlayer_TakeDamage', 1); return [_b(e), e.alloc(16), e.alloc(16), uni(e, 0, 100), 3]
def _killed(e): e.stub('CBasePlayer_Killed'); return [_b(e), e.alloc(16), 2]
def _spawn(e): e.stub('CBasePlayer_Spawn'); return _one(e)
def _ctor(e): e.wi(0x3A4CA4, e.r.choice([0, 1, 5])); a = e.alloc(0x2800); e.randomize(a, 0xA00); return [a]
def _auto(e):
    p = _b(e); anglevectors(e); e.set(e.pev(p), 'entvars_t', punchangle=vec(e, 5))
    if flip(e): e.wi(0x7D6D4C, 1); e.wu(0x552B94, e.alloc(0x100))
    return [p, e.alloc(12), 0.5]
def _think(e):
    p = _b(e); t = now(e); e.f(0x380550, uni(e, 0.01, 0.1)); e.f(0x380554, uni(e, 0.05, 0.3))
    e.set(p, 'CBot', m_flNextBotThink=t + e.r.choice([-1, 0, 1]), m_flNextFullBotThink=t + e.r.choice([-1, 0, 1])); return [p]
def _jump(e):
    p = _b(e); t = now(e)
    e.set(p, 'CBot', m_isCrouching=flip(e, 0.2), m_jumpTimestamp=t - e.r.choice([0, 0.2, 0.31, 0.5, 0.95, 1.0, 1.5, 2.9, 3.0, 3.1, uni(e, 0, 4)]))
    e.set(e.pev(p), 'entvars_t', flags=e.r.choice([8, 0x208])); return p
def _wpn(e):
    p = _b(e)
    if flip(e, 0.85):
        w = e.ent('CBasePlayerWeapon'); i = e.r.randrange(1, 31); e.wi(0x527D40 + 0x2C * i + 0x1C, e.r.randrange(1, 100))
        e.set(w, 'CBasePlayerWeapon', m_iClip=e.r.choice([-1, 0, 0, 0, 5, 30]), m_iId=i, m_iPrimaryAmmoType=e.r.randrange(0, 32)); e.wu(p + e.off('CBasePlayer', 'm_pActiveItem')[0], w)
        for k in range(32): e.wi(p + 0x620 + 4 * k, e.r.choice([0, 0, 30, -1]))
    e.set(p, 'CBasePlayer', m_iFOV=e.r.choice([90, 89, 91, 40, 15])); return [p]
def _pt(e): p = _b(e); q = e.alloc(12); e.f(q, *vec(e)); return [p, q]
def _cc(e):
    e.stub('ClientCommand', fn=lambda e, a: e.log.append(('args', [('s', _cstr2(e, 0x552B1C + 4 * i)) for i in range(4)] + [('i', e.ru(0x552B2C) & 255)])))
    return [_b(e)] + [e.cstr(x) if flip(e, 0.8) or not i else 0 for i, x in enumerate(('buy', 'a', 'b', 'c'))]
def _cstr2(e, a): x = e.ru(a); return e.cs(x) if x else None
def _enemy(e):
    b, r = players(e); return [b, e.r.choice(r)]
def _count(e): return [players(e)[0]]
def _watch(e):
    b, r = players(e)
    if flip(e, 0.05): e.wu(b + 4, 0)
    if flip(e, 0.05): e.wi(e.globals + 0x90, 0)
    return [b]
def _print(e): b = _watch(e)[0]; return [b, e.cstr('hello %s'[:5 + e.r.randrange(0, 1)])]
V = 'Run Walk Crouch StandUp MoveForward MoveBackward StrafeLeft StrafeRight UseEnvironment PrimaryAttack ClearPrimaryAttack TogglePrimaryAttack SecondaryAttack Reload ExecuteCommand'.split()
CASES = [case('CBot_' + v, _one, n=60) for v in V] + [
    case('CBot_TakeDamage', _damage, n=5), case('CBot_Killed', _killed, n=5), case('CBot_CBot', _ctor, n=20), case('CBot_Spawn', _spawn, n=50), case('CBot_GetAutoaimVector', _auto, n=50),
    case('CBot_SetModel', lambda e: [_b(e), e.cstr('gign')], n=10), case('CBot_BotThink', _think), case('CBot_Jump', lambda e: [_jump(e), flip(e) * 1]), case('CBot_IsJumping', lambda e: [_jump(e)]),
    case('CBot_GetActiveWeaponAmmoRatio', _wpn), case('CBot_IsActiveWeaponClipEmpty', _wpn), case('CBot_IsActiveWeaponOutOfAmmo', _wpn), case('CBot_IsUsingScope', _wpn),
    case('CBot_TurnTowardPoint', _pt, n=60), case('CBot_AimAtPoint', _pt, n=60), case('CBot_ClientCommand', _cc, n=40), case('CBot_IsEnemy', _enemy), case('CBot_GetEnemiesRemaining', _count), case('CBot_GetFriendsRemaining', _count),
    case('CBot_IsLocalPlayerWatchingMe', _watch), case('CBot_PrintIfWatched', _print)]
