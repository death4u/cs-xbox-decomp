from botlib_c24 import *
from test_cs_bot_state_c24 import one, S
def crowd(e, n=5):
    b = csbot(e); r = []
    for i in range(e.r.randint(1, n)):
        p = player(e, name='' if flip(e, 0.1) else None); r.append(p); e.wi(e.edict(p) + 4, 3)
        if flip(e, 0.1): e.virtual(p, 'CBaseEntity', 'IsPlayer', 0)
        if flip(e, 0.2): e.set(e.pev(p), 'entvars_t', flags=0x4000)
    e.wi(e.globals + 0x90, len(e.ents)); return b, r
def _setlook(e):
    b = csbot(e); v = e.rv(fld(e, b, 'm_lookAtSpot')); p = V3(e, v=[x + 3 for x in v]) if flip(e) else V3(e)
    return [b, e.cstr('Panic'), p if flip(e, 0.95) else 0, e.r.randrange(4), uni(e, -1, 3), flip(e) * 1, uni(e, 1, 9)]
def _vis(e): return [csbot(e), V3(e), flip(e, 0.7) * 1]
def _pvis(e):
    b, r = crowd(e, 1); p = r[0]
    if flip(e, 0.1): e.set(e.pev(p), 'entvars_t', origin=list(e.rv(e.pev(b) + 8)))
    return [b, p, flip(e) * 1, e.alloc(4) if flip(e) else 0]
def _threat(e): b, r = crowd(e); e.stub('CCSBot_IsPlayerVisible', lambda a: int(e.rs.random() < 0.7)); return [b]
def _recog(e):
    b, r = crowd(e, 3); e.stub('CCSBot_FindMostDangerousThreat', r[0] if flip(e, 0.8) else 0); e.b(b + 0x2748, e.r.choice([0, 1, 5, 18, 19])); e.b(b + 0x2749, e.r.choice([0, 1, 18, 19, 20]))
    for i in range(20): handle(e, b + 0x26A8 + 8 * i, e.r.choice(r + [0]))
    return [b]
def ladder(e, b):
    l = e.alloc(0x44); o = e.rv(e.pev(b) + 8); d = e.r.randrange(4); v = [(0., -1.), (1., 0.), (0., 1.), (-1., 0.)][d]
    e.set(l, 'CNavLadder', m_top=[o[0] + uni(e, -50, 50), o[1] + uni(e, -50, 50), o[2] + 100], m_bottom=[o[0], o[1], o[2] - 100], m_length=200.0, m_dir=d, m_dirVector=list(v)); return l
def _stay(e): b = csbot(e); e.set(e.pev(b), 'entvars_t', v_angle=[0.0, uni(e, -10, 370), 0.0]); return [b, ladder(e, b)]
def _angles(e):
    b = csbot(e, m_pathLadderState=e.r.randrange(0, 11), m_pathLadderFaceIn=flip(e) * 1); o = e.rv(e.pev(b) + 8); y = uni(e, -200, 600); p = uni(e, -89, 89)
    e.set(e.pev(b), 'entvars_t', v_angle=[p, y, 3.0]); e.set(b, 'CCSBot', m_lookYaw=y + e.r.choice([0.0, 0.5, 1.0, -1.0, 30.0, 400.0]), m_lookPitch=e.r.choice([p, uni(e, -120, 120)]), m_goalPosition=[x + uni(e, -70, 70) for x in o])
    if flip(e): e.set(b, 'CCSBot', m_pathLadder=ladder(e, b))
    if flip(e, 0.2): e.f(0x380550, 0.3)
    return [b]
def encounter(e, b, n=None):
    s = e.alloc(0x40); n = e.r.randrange(0, 5) if n is None else n; o = e.alloc(8 * 6)
    for i in range(n): e.f(o + 8 * i, i / 5.0); e.wu(o + 8 * i + 4, V3(e))
    e.wu(s + 0x28, o, o + 8 * n); e.set(b, 'CCSBot', m_spotEncounter=s if flip(e, 0.9) else 0); return s
def _periph(e): b = csbot(e, m_peripheralTimestamp=now(e) - e.r.choice([0.1, 0.5])); encounter(e, b); e.stub('CCSBot_SetHidingSpotCheckTimestamp'); return [b]
def _lookpos(e):
    b = csbot(e); o = e.rv(e.pev(b) + 8); a = e.rv(e.pev(b) + 0x74); y, p = math.radians(a[1] + e.r.choice([0, 2, -4, 9])), math.radians(a[0] + e.r.choice([0, 2, 9])); d = 200
    return [b, V3(e, v=[o[0] + d * math.cos(y) * math.cos(p), o[1] + d * math.sin(y) * math.cos(p), o[2] - d * math.sin(p)]), 5.0]
def _loose(e):
    b = csbot(e); m = e.ru(0x552A8C); e.wi(m + 0x1C, e.r.choice([1, 1, 1, 0, 2])); o = e.rv(e.pev(b) + 8); x = e.ent(origin=[v + uni(e, -1500, 1500) for v in o]); e.stub('CCSBotManager_GetLooseBomb', x if flip(e, 0.85) else 0)
    e.wu(b + 0x22CC, x if flip(e, 0.85) else 0); return [b]
def _blind(e): return [csbot(e, m_safeTime=e.r.choice([5.0, 100.0])), uni(e, 1, 5)]
def _bias(e): return [csbot(e, m_safeTime=e.r.choice([5.0, 10.0, 27.0, 100.0]))]
def _stuck(e):
    b = csbot(e, m_stuckSpot=vec(e), m_avgVelIndex=e.r.randrange(5), m_avgVelCount=e.r.choice([0, 3, 5, 5, 5]), m_isStuck=flip(e, 0.3) * 1); o = e.rv(e.pev(b) + 8)
    for i in range(5): e.f(b + 0x2788 + 4 * i, e.r.choice([5.0, 12.0, 15.0, 30.0]))
    e.set(b, 'CCSBot', m_lastOrigin=[x + uni(e, -1, 1) for x in o]); e.set(b, 'CBot', m_jumpTimestamp=now(e) - uni(e, 0, 4))
    if flip(e): e.set(b, 'CCSBot', m_stuckSpot=[x + uni(e, -60, 60) for x in o])
    if flip(e): e.wu(b + 0x22B8, 1)
    e.wi(e.globals + 0x90, 1); w = e.pev(b)
    if flip(e): e.set(w, 'entvars_t', flags=0x4000000, iuser1=1, iuser2=1)
    e.stub('EMIT_SOUND_DYN'); return [b]
def _jump(e): b = csbot(e, m_jumpTimestamp=now(e) - uni(e, 0, 5)); e.wu(b + 0xA74, navarea(e) if flip(e, 0.8) else 0); return [b, flip(e) * 1]
def _dmg(e):
    b = csbot(e, m_safeTime=e.r.choice([5.0, 100.0]), m_attackedTimestamp=now(e) - e.r.choice([0, 1])); p = player(e); e.virtual(p, 'CBaseEntity', 'IsPlayer', flip(e, 0.85) * 1)
    if flip(e): e.set(b, 'CCSBot', m_attacker=p)
    e.stub('CCSBot_IsPlayerVisible', flip(e, 0.3) * 1); e.stub('CCSBot_Panic'); e.stub('CBasePlayer_TakeDamage', 1); return [b, e.pev(p), e.pev(p), 30.0, 2]
def _kill(e): b = csbot(e); p = player(e); e.stub('IncreaseDangerNearby'); e.stub('CBasePlayer_Killed'); e.wu(b + 0xA74, navarea(e)); return [b, e.pev(p), 1]
def _touch(e):
    b = csbot(e); p = player(e, absmin=vec(e), absmax=vec(e), takedamage=e.r.choice([1.0, 1.0, 1.0, 2.0])) if flip(e) else e.ent(classname=e.r.choice(['func_breakable', 'func_breakable', 'func_door']), absmin=vec(e), absmax=vec(e), takedamage=e.r.choice([1.0, 1.0, 1.0, 2.0]))
    q = player(e); handle(e, b + 0xA78, q if flip(e, 0.8) else 0); m = e.ru(0x552A8C); e.wi(e.edict(p) + 4, 6); pr = {x: e.r.randrange(4) for x in (b, p, q)}; e.virtual(m, 'CCSBotManager', 'GetPlayerPriority', lambda a: pr.get(a[1], 0)); return [b, p]
def _setenemy(e): b = csbot(e); p = player(e); q = player(e); e.wi(e.edict(p) + 4, 6); handle(e, fld(e, b, 'm_enemy'), e.r.choice([p, q, 0])); return [b, p if flip(e, 0.8) else 0]
def _panic(e):
    b = csbot(e, m_skill=e.r.choice([0.2, 0.7]), m_surpriseTimestamp=now(e) - e.r.choice([1, 9, 9, 9, 9, 9])); o = e.rv(e.pev(b) + 8); return [b, player(e, origin=[x + uni(e, -300, 300) for x in o])]
def _radio(e): b = csbot(e, m_lastRadioSentTimestamp=now(e) - e.r.choice([0.5, 3, 3, 3])); e.stub('ClientCommand', fn=lambda e, a: e.log.append(('args', [('s', (e.cs(e.ru(0x552B1C + 4 * i)) if e.ru(0x552B1C + 4 * i) else None)) for i in range(4)]))); return [b, e.r.randrange(0x1C, 0x39)]
def _att(e): b = csbot(e); e.set(b, 'CCSBot', m_attacker=player(e) if flip(e, 0.8) else 0); return [b]
# nav
def _mesh(e): b = csbot(e); a = lambda p: navarea(e) if flip(e, p) else 0; e.wu(b + 0xA70, a(0.2), a(0.6)); e.stub('CNavAreaGrid_GetNearestNavArea', a(0.7)); e.stub('CNavArea_GetClosestPointOnArea', 0, lambda e, a: e.u.mem_write(a[2], struct.pack('<3f', *[x + e.rs.uniform(-50, 50) for x in e.rv(e.pev(b) + 8)]))); e.stub('CCSBot_MoveTowardsPosition'); e.stub('CCSBot_Wiggle'); return [b]
def _disc(e):
    b = csbot(e, m_isJumpCrouching=flip(e, 0.1) * 1); e.wu(b + 0x22B8, 1 if flip(e, 0.2) else 0); z = e.rv(e.pev(b) + 8)[2]; return [b, z - 27 + e.r.choice([-100, -50, -30, 0, 20, 30, 50]), flip(e, 0.3) * 1, flip(e) * 1]
def _floor(e):
    b = csbot(e); a = navarea(e); e.wu(b + 0xA74, a if flip(e, 0.85) else 0); p = V3(e, v=[e.rf(a + 4) + uni(e, -30, 90), e.rf(a + 8) + uni(e, -30, 90), e.rf(a + 12) + uni(e, 0, 50)]); h = e.rf(a + 12)
    e.stub('GetSimpleGroundHeight', flip(e, 0.9) * 1, lambda e, a: e.w(a[1], struct.pack('<f', h + e.rs.uniform(-5, 5)))); return [b, p, e.alloc(4), e.alloc(12) if flip(e) else 0]
def _strafe(e): b = csbot(e); return [b, V3(e) if flip(e, 0.95) else V3(e, v=list(e.rv(e.pev(b) + 8)))]
def _wig(e): return [csbot(e, m_isCrouching=flip(e, 0.1) * 1, m_wiggleTimestamp=now(e) + e.r.choice([-1, 0, 1]), m_wiggleDirection=e.r.randrange(5), m_stuckJumpTimestamp=now(e) + e.r.choice([-1, 0, 1]))]
C = 'CCSBot_'
CASES = [case(C + 'UpdateLookAt', one, n=40), case(C + 'SetLookAt', _setlook), case(C + 'IsVisible', _vis), case(C + 'IsPlayerVisible', _pvis), case(C + 'FindMostDangerousThreat', _threat), case(C + 'GetRecognizedEnemy', _recog), case('StayOnLadderLine', _stay, n=60), case(C + 'UpdateLookAngles', _angles, n=400),
    case(C + 'UpdatePeripheralVision', _periph), case(C + 'IsLookingAtPosition', _lookpos), case(C + 'NoticeLooseBomb', _loose), case(C + 'CanSeeLooseBomb', _loose), case(C + 'CanSeePlantedBomb', _loose), case(C + 'GetDisposition', one, n=60), case(C + 'Blind', _blind, n=60),
    case(C + 'ResetStuckMonitor', _stuck), case(C + 'StuckCheck', _stuck, n=400), case(C + 'Jump', _jump), case(C + 'TakeDamage', _dmg, n=400), case(C + 'Killed', _kill, n=20), case(C + 'BotTouch', _touch, n=400), case('IsRadioCommand', lambda e: [e.r.randrange(0x37)]), case(C + 'SetEnemy', _setenemy),
    case(C + 'Panic', _panic), case(C + 'GetPlantedBombPosition', _loose, n=20), case(C + 'SendRadioMessage', _radio), case(C + 'IsSafe', _bias, n=60), case(C + 'IsWellPastSafe', _bias, n=60), case(C + 'AdjustSafeTime', _bias, n=60), case(C + 'HasNotSeenEnemyForLongTime', one, n=60), case(C + 'GetAttacker', _att, n=60),
    case(C + 'StayOnNavMesh', _mesh), case(C + 'DiscontinuityJump', _disc), case(C + 'GetSimpleGroundHeightWithFloor', _floor), case(C + 'StrafeAwayFromPosition', _strafe), case(C + 'Wiggle', _wig),
    case('CCSBotManager_GetRandomZone', lambda e: [(csbot(e), e.ru(0x552A8C))[1]], n=40), case('CCSBotManager_AllowFriendlyFireDamage', lambda e: [csbot(e), 0][2:], n=20)]
