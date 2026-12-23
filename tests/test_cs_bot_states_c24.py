from botlib_c24 import *
from test_nav_area_c24 import mesh, on
from test_cs_bot_think_c24 import hostages
from test_cs_bot_vision_c24 import ladder
C = 'CCSBot_'; M = 'CCSBotManager_'
def st(name): return next(k for k in STATES if k == name)
def rogue(e, b, p=0.15): e.set(b, 'CCSBot', m_isRogue=flip(e, p) * 1)
def stubs(e, *names):
    for n in names: e.stub(n)
def world(e, state, enemy=None, scenario=None, **kw):
    """a bot in the state, with everything the states call replaced by random answers; returns bot, state object, manager"""
    b = csbot(e, **kw); m = e.ru(0x552A8C); t = now(e); debug(e); R = lambda p: flip(e, p) * 1
    if scenario is not None: e.wi(m + 0x1C, scenario)
    if flip(e, 0.8): e.wu(b + 0xA44, b + STATES[state])
    if flip(e, 0.35): e.wu(b + 0x614, gun(e, b, e.r.choice([29, 29, 3, 18, 5, 21, 6, 4, 9, 25])))
    e.wu(b + 0xA74, navarea(e) if flip(e, 0.93) else 0); rogue(e, b)
    e.set(b, 'CCSBot', m_stateTimestamp=t - e.r.choice([0.1, 0.3, 0.9, 1.1, 4, 6, 25, 40]), m_morale=e.r.randrange(-3, 4), m_attackedTimestamp=t - e.r.choice([0.5, 2, 9]), m_hostageEscortCount=e.r.choice([0, 0, 0, 2]), m_noiseTimestamp=e.r.choice([0.0, t, t - 1, t - 1]), m_noisePosition=[x + uni(e, -900, 900) for x in e.rv(e.pev(b) + 8)], m_noiseArea=navarea(e),
        m_nearbyEnemyCount=e.r.choice([0, 1, 2, 4]), m_nearbyFriendCount=e.r.choice([0, 0, 1, 3]), m_plantedBomb=e.ent(origin=[x + uni(e, -90, 90) for x in e.rv(e.pev(b) + 8)]) if flip(e, 0.6) else 0, m_signalState=e.r.randrange(4), m_bResumeZoom=R(0.1), m_pathLength=e.r.choice([0, 1, 5]), m_pathLadder=e.r.choice([0, 0, 0, 1]), m_id=e.r.randrange(9), m_lastRadioSentTimestamp=t - e.r.choice([1, 9, 9, 9]))
    e.set(b, 'CBasePlayer', m_bHasC4=R(0.4), m_bIsVIP=R(0.5), m_bShieldDrawn=R(0.5)); e.wu(m + 0xC, navarea(e)); e.b(m + 0x2CC, R(0.15)); e.f(m + 0x1FC, t + e.r.choice([-1, -1, 0, 1]))
    if flip(e, 0.3): e.set(e.pev(b), 'entvars_t', weapons=4)
    if flip(e, 0.15): e.wi(0x7D6D4C, 1); e.b(0x552BA8, R(0.7))
    for i in range(24):
        for k in range(2): e.f(m + 0x204 + 8 * i + 4 * k, t - e.r.choice([5, 25, 50]))
    for i in range(4): e.f(b + 0x22D4 + 4 * i, e.r.choice([0.0, t])); e.wu(m + 0x20 + 0x74 * i, e.ent(absmin=[x - uni(e, -30, 300) for x in e.rv(e.pev(b) + 8)], absmax=[x + uni(e, -30, 300) for x in e.rv(e.pev(b) + 8)]))
    p = player(e, origin=[x + uni(e, -1, 1) * e.r.choice([30, 200, 900, 2500]) for x in e.rv(e.pev(b) + 8)]); e.p2 = p
    if enemy is None: enemy = 0.5
    if flip(e, enemy): handle(e, fld(e, b, 'm_enemy'), p, 0.05); e.virtual(p, 'CBaseEntity', 'IsAlive', 1)
    e.wu(m + 0x200, e.r.choice([0, 0, p, b])); e.wu(p + 0x614, gun(e, p) if flip(e, 0.7) else 0)
    stubs(e, *[C + n for n in 'ResetStuckMonitor SetState HideNearArea MoveTo EquipPistol EquipBestWeapon FireWeaponAtEnemy SetLookAt UpdateLookAround HideAtSpot Attack UseEntity ComputeApproachPoints StopAttacking'.split()]); e.stub('CBasePlayer_SelectItem'); e.stub(C + 'EquipKnife') if state != 'escape' else 0; e.stub('CBot_ClientCommand') if state != 'buy' else 0
    for n, p_ in (('StayOnNavMesh', .5), ('EquipGrenade', .5), ('IsHurrying', .3), ('NoticeLooseBomb', .3), ('CanSeeLooseBomb', .3), ('CanSeePlantedBomb', .5), ('GuardRandomZone', .6), ('ShouldInvestigateNoise', .3), ('TryToRetreat', .5), ('IsAwareOfEnemyDeath', .1), ('CanHearNearbyEnemyGunfire', .2), ('IsPlayerVisible', .5), ('IsLookingAtPosition', .5), ('IsVisible', .5), ('ComputePath', .7), ('AdjustZoom', .5)): e.stub(C + n, R(p_))
    e.stub(C + 'UpdatePathMovement', e.r.choice([0, 0, 1, 2])); e.stub(C + 'GetPathDistanceRemaining', e.r.choice([-1.0, 500.0, 900.0]))
    for n in ('GetFriendsRemaining',): e.stub('CBot_' + n, e.r.choice([0, 1, 2, 3]))
    for n in ('IsPlayerFacingMe', 'IsPlayerLookingAtMe'): e.stub('CBot_' + n, R(.5))
    a = navarea(e); e.stub('CNavAreaGrid_GetNearestNavArea', a); e.stub('CNavAreaGrid_GetNavArea', e.r.choice([a, 0])); e.stub('NavAreaTravelDistance', lambda a: e.rs.choice([-1.0, 100.0, 200.0, 300.0])); sp = V3(e)
    e.stub('FindNearbyRetreatSpot', e.r.choice([0, sp])); e.stub('FindNearbyHidingSpot', e.r.choice([0, sp])); e.stub('CCSBotManager_GetLooseBomb', e.ent() if flip(e) else 0)
    e.stub(C + 'GetZoomLevel', e.r.choice([0, 0, 1])); return b, b + STATES[state], m
def S(state, **k):
    def g(e): b, s, m = world(e, state, **{a: (v(e) if callable(v) else v) for a, v in k.items()}); return [s, b]
    return g
def rnd(*v): return lambda e: e.r.choice(v)
def _idle(e):
    b, s, m = world(e, 'idle', scenario=e.r.choice([0, 1, 1, 1, 2, 2, 2, 3, 3])); H = hostages(e, b, e.r.choice([0, 1, 2])); e.f(0x37C0C8, 0.0 if flip(e, 0.95) else 1.0); e.stub(C + 'IsSniper', flip(e, 0.4) * 1); e.stub(C + 'GetClosestFreeHostage', e.r.choice(H + [0])); e.stub('GetRandomFreeHostage', e.r.choice(H + [0]))
    if e.ri(m + 0x1C) == 1 and e.ri(m + 0x1F0) and not e.ru(fld(e, b, 'm_plantedBomb')) and e.rd(m + 0x1F4, 1)[0]:
        for i in range(4): e.wi(m + 0x20 + 0x74 * i + 0x44, 3)                      # the search for the bomb never ends without an area
    elif e.ri(m + 0x1C) == 1 and not e.ri(m + 0x1F0): e.b(m + 0x1F4, 0)
    if flip(e): e.set(b, 'CCSBot', m_morale=-3)
    for i in range(4):
        for k in range(16):
            if not e.ru(m + 0x24 + 0x74 * i + 4 * k): e.wu(m + 0x24 + 0x74 * i + 4 * k, navarea(e))
    return [s, b]
def _hunt(e):
    b, s, m = world(e, 'hunt', scenario=e.r.choice([0, 1, 1, 1, 2, 2, 2, 3])); L = mesh(e); H = hostages(e, b, e.r.choice([0, 1, 2])); e.wu(b + 0xA74, e.r.choice(L)); e.wu(s + 4, e.r.choice(L)); e.stub(C + 'GetClosestFreeHostage', e.r.choice(H + [0])); e.stub('GetRandomFreeHostage', e.r.choice(H + [0])); e.f(b + 0xA48, now(e) - e.r.choice([1, 9, 31]))
    for a in L: v = e.rv(a + 4, 6); k = e.r.choice([1, 2, 3]); e.f(a + 4, v[0], v[1], v[2], v[0] + k * (v[3] - v[0]), v[1] + k * (v[4] - v[1]), v[5])
    return [s, b]
def _attack(e):
    b, s, m = world(e, 'attack', enemy=0.95); t = now(e); e.b(s + 0x18, flip(e, 0.7) * 1, flip(e, 0.3) * 1); e.wi(s + 4, e.r.randrange(4)); e.f(s + 8, t + e.r.choice([-1, 0, 1])); e.f(s + 0xC, 0.5, t + e.r.choice([-1, 1]), t - e.r.choice([0, 0.4, 0.9])); e.f(s + 0x1C, t + e.r.choice([-1, -1, 0, 1]), t + e.r.choice([-1, 1])); e.b(s + 0x24, flip(e, 0.2) * 1); e.f(s + 0x28, t + e.r.choice([-1, 1, 1, 1])); e.b(s + 0x2C, flip(e, 0.2) * 1, flip(e, 0.3) * 1, flip(e, 0.8) * 1, flip(e, 0.5) * 1, flip(e) * 1); e.f(s + 0x34, 3.0, t + e.r.choice([-1, 1]))
    e.set(b, 'CCSBot', m_lastSawEnemyTimestamp=t - e.r.choice([0.05, 0.15, 0.3, 0.6, 3, 9]), m_attacker=e.r.choice([0, e.p2, player(e, alive=1)]), m_disposition=e.r.choice([0, 0, 0, 1, 2]), m_isEnemyVisible=flip(e, 0.55) * 1, m_isRunning=1)
    if flip(e): e.set(b, 'CBasePlayer', m_bShieldDrawn=1)
    if flip(e, 0.4): e.set(e.pev(b), 'entvars_t', weapons=4)
    e.set(b, 'CCSBot', m_aimSpot=[x + uni(e, -900, 900) for x in e.rv(e.pev(b) + 8)]); n = e.r.choice([1, 1, 3]); e.set(b, 'CCSBot', m_pathLength=n if flip(e, 0.8) else 0); e.f(b + 0xA7C + 24 * n, *[x + uni(e, -80, 80) for x in e.rv(e.pev(e.p2) + 8)]); return [s, b]
def _aenter(e): b, s, m = world(e, 'attack', enemy=0.9); e.wu(b + 0xA44, b + e.r.choice([0xA20, 0x968])); e.b(s + 0x2C, flip(e, 0.3) * 1); e.wi(fld(e, b, 'm_postureStackIndex'), e.r.randrange(9)); e.virtual(e.p2, 'CBaseEntity', 'EyePosition', lambda a: a[1], fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', 7, 8, 9))); return [s, b]
def posture(e): b = csbot(e); e.wi(fld(e, b, 'm_postureStackIndex'), e.r.choice([0, 0, 1, 4, 7, 8, 8])); [e.b(b + 0x8DC + i, flip(e) * 1) for i in range(16)]; e.set(b, 'CCSBot', m_isRunning=flip(e) * 1, m_isCrouching=flip(e) * 1); return b
def _aexit(e): b, s, m = world(e, 'attack'); e.wi(fld(e, b, 'm_postureStackIndex'), e.r.randrange(9)); return [s, b]
def _stop(e): b = csbot(e, m_task=e.r.choice([0, 0x13])); e.stub(C + 'HideNearArea'); return [b]
def _buy(e):
    b, s, m = world(e, 'buy'); g = e.alloc(0x100); e.wu(g, e.vtable('CHalfLifeMultiplay', 80)); e.wu(0x552ADC, g); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', flip(e, 0.7) * 1); e.virtual(g, 'CHalfLifeMultiplay', 'IsFreezePeriod', flip(e) * 1)
    if flip(e, 0.9): mesh(e, 1, 1)
    elif flip(e): e.wu(0x56237C, 0, 0)
    e.wi(s + 4, e.r.choice([0, 0, 1, 5, 6, 7])); e.b(s + 8, flip(e, 0.1) * 1, flip(e, 0.2) * 1, flip(e) * 1, flip(e, 0.3) * 1); e.set(b, 'CBasePlayer', m_bHasPrimary=flip(e, 0.4) * 1, m_iAccount=e.r.choice([800, 2500, 3000, 4000, 9000]))
    for a in (0x37BFEC, 0x37C000, 0x37C014, 0x37C028, 0x37C03C, 0x37C050, 0x37C064, 0x37C078): e.f(a, e.r.choice([0.0, 1.0, 1.0]))
    e.f(0x37BF60, e.r.choice([0.0, 1.0, 2.0, 3.0])); e.stub('ClientCommand', fn=lambda e, a: e.log.append(('args', [('i', e.ru(0x552B1C + 4 * i)) for i in range(4)] + [('i', e.rd(0x552B2C, 1)[0])])) if 0 else None); e.stub('UTIL_IsTeamAllBots', flip(e) * 1)
    if flip(e, 0.2): [e.wu(0x37C000 + 20 * i, 0) for i in range(6)]
    return [s, b]
def _noise(e):
    b, s, m = world(e, 'investigate'); o = e.rv(e.pev(b) + 8); e.set(s, 'CCSBot', **{}) if 0 else e.f(s + 4, *[x + uni(e, -1, 1) * e.r.choice([100, 900, 2000]) for x in o]); r = flip(e, 0.4) * 1; d = e.r.choice([10.0, 500.0, 1200.0]); e.stub(C + 'ShouldInvestigateNoise', r, lambda e, a: e.u.mem_write(a[1], struct.pack('<f', d)) if a[1] else None); return [s, b]
def _moveto(e):
    b, s, m = world(e, 'move', scenario=e.r.choice([0, 1, 1, 1, 2, 2])); o = e.rv(e.pev(b) + 8); e.f(s + 4, *vec(e)); T = e.get(b, 'CBasePlayer', 'm_iTeam'); e.b(s + 0x14, flip(e, 0.3) * 1); e.set(b, 'CCSBot', m_task=e.r.choice([1, 1, 2, 2, 2, 3, 3, 0x11, 0xD, 0xD, 0xD, 0xE, 0, 5])); H = hostages(e, b, 1)[0]; w = e.r.choice([20, 40, 90, 400]); e.set(e.pev(H), 'entvars_t', origin=[x + uni(e, -w, w) - 40 * (i == 2) for i, x in enumerate(o)], deadflag=e.r.choice([0, 0, 0, 0, 2])); handle(e, fld(e, b, 'm_goalEntity'), H if flip(e, 0.95) else 0, 0.05); handle(e, fld(e, b, 'm_taskEntity'), e.p2 if flip(e, 0.9) else 0, 0.05)
    if flip(e): e.b(m + 0x1F4, 1)
    if flip(e): e.set(b, 'CCSBot', m_pathLadder=0)
    if flip(e, 0.3): e.set(b, 'CCSBot', m_plantedBomb=0)
    return [s, b]
def _plant(e):
    b, s, m = world(e, 'plant'); w = gun(e, b, 6); e.set(e.pev(w), 'entvars_t', classname=e.string('weapon_c4')); e.wu(b + 0x614, w if flip(e) else gun(e, b) if flip(e, 0.7) else 0); return [s, b]
def _hide(e):
    b, s, m = world(e, 'hide', scenario=e.r.choice([0, 1, 1, 1])); t = now(e); o = e.rv(e.pev(b) + 8); e.set(b, 'CCSBot', m_task=e.r.choice([0, 5, 6, 6, 7, 7, 9, 9, 0x12]), m_disposition=e.r.choice([0, 0, 0, 1]), m_isEnemyVisible=flip(e, 0.3) * 1); w = e.r.choice([4, 15, 60, 300]); f = 18 if e.get(b, 'CCSBot', 'm_isCrouching') else 36
    e.wu(s + 4, navarea(e)); e.f(s + 8, 750.0, o[0] + uni(e, -w, w), o[1] + uni(e, -w, w), o[2] - f + uni(e, -9, 9)); e.b(s + 0x18, flip(e, 0.4) * 1); e.f(s + 0x1C, e.r.choice([2.0, 30.0, 60.0])); e.b(s + 0x20, flip(e) * 1); e.f(s + 0x24, 3.0); e.b(s + 0x28, flip(e) * 1); e.f(s + 0x2C, t - e.r.choice([1, 5])); e.wi(s + 0x30, e.r.randrange(5)); e.stub(C + 'IsSniper', flip(e, 0.3) * 1)
    if e.ri(m + 0x1C) == 1 and flip(e, 0.6): e.wu(m + 0x200, e.p2)
    r = e.r.choice([20.0, 49.0, 60.0]); c = e.r.choice([0, b, e.p2, e.p2]); e.stub('UTIL_GetClosestPlayer', c, lambda e, a: e.u.mem_write(a[1], struct.pack('<f', r))); return [s, b]
def _escape(e): b, s, m = world(e, 'escape'); mesh(e, 1, 2); (e.set(b, 'CCSBot', m_plantedBomb=0) if flip(e, 0.2) else 0); e.stub('FindMinimumCostArea_FarAway', navarea(e), lambda e, a: e.log.append(('functor', [('p', e.ru(a[0]))]))); return [s, b]
def _follow(e):
    b, s, m = world(e, 'follow', scenario=e.r.choice([1, 1, 1, 0])); t = now(e); w = e.r.choice([40, 80, 300]); o = e.rv(e.pev(b) + 8); e.virtual(e.p2, 'CBaseEntity', 'IsAlive', flip(e, 0.95) * 1); e.set(e.pev(e.p2), 'entvars_t', origin=[x + uni(e, -w, w) for x in o]); handle(e, s + 4, e.p2 if flip(e, 0.95) else 0, 0.05); e.b(s + 0xC, flip(e, 0.7) * 1); e.f(s + 0x10, t - e.r.choice([1, 4, 9])); n = e.r.choice([0, 1, 4]); e.set(b, 'CCSBot', m_pathLength=n, m_aggression=uni(e, 0, 1)); e.f(b + 0xA7C + 24 * n, *[x + uni(e, -1, 1) * e.r.choice([50, 200]) for x in e.rv(e.pev(e.p2) + 8)]) if n else 0
    if flip(e, 0.6): e.b(m + 0x1F4, 1); e.set(b, 'CBasePlayer', m_iTeam=1)
    return [s, b]
def _use(e): b, s, m = world(e, 'use', scenario=2); handle(e, s + 4, e.p2, 0); e.set(b, 'CCSBot', m_task=e.r.choice([0xD, 0xD, 0]), m_stateTimestamp=now(e) + e.r.choice([0, -9, -9, -9, 6])); return [s, b]
def _zone(e): b = csbot(e); return e.ru(0x552A8C) + 0x20 + 0x74 * e.r.randrange(4)
def _zpos(e):
    z = _zone(e); e.b(z + 0x54, flip(e, 0.3) * 1); e.wi(0x5CBBD8, e.r.choice([0, 1])); a = navarea(e); [e.wu(z + 4 + 4 * i, navarea(e)) for i in range(16)]; e.f(z + 0x5C, *[x + uni(e, -60, 60) for x in e.rv(e.ru(z + 4) + 4, 6)]); return [z if flip(e, 0.95) else 0]
def _near(e): m = e.ru(0x552A8C) if csbot(e) else 0; return [m, V3(e)]
def _travel(e): b = csbot(e); e.stub('NavAreaTravelDistance', lambda a: e.rs.choice([-1.0, uni2(e), uni2(e)])); return [e.ru(0x552A8C), navarea(e) if flip(e, 0.9) else 0, b, e.r.randrange(2)]
def uni2(e): return e.rs.uniform(0, 5000)
def _cheap(e):
    L = mesh(e, *e.r.choice([(1, 1), (3, 3), (4, 4), (7, 7), (8, 6)]), ladders=False); k = e.r.choice([1, 4, 8])
    for a in L: v = e.rv(a + 4, 6); e.f(a + 4, v[0], v[1], v[2], v[0] + k * (v[3] - v[0]), v[1] + k * (v[4] - v[1]), v[5])
    f = e.alloc(4); e.wu(f, V3(e)); return [f]
def _meter(e): e.wi(0x3A4CA8, e.r.choice([0, 5, 19])); return [e.cstr('Analyzing...') if flip(e, 0.9) else 0, e.r.choice([0.0, 0.5, 1.0, uni(e, 0, 1)])]
def analyze(e, n=None):
    b = csbot(e); L = mesh(e, ladders=False); i = e.r.choice([0, 0, len(L) - 1, len(L)]) ; e.wu(b + 0x27E4, L[0] + 0x238 * i); e.wi(0x552B70, len(L)); e.wi(0x552B74, i); T = [100.0]; s = e.r.choice([0.02, 0.2, 0.6]); e.wi(0x3A4CA8, 77)
    def tick(a): T[0] += s; return T[0]
    e.engine('Time', tick); mal2(e); p = e.alloc(16); e.wu(0x562360, e.r.choice([0, p]), p + 8, p + 16); stubs(e, 'DestroyHidingSpots', 'ApproachAreaAnalysisPrep', 'CNavArea_ComputeHidingSpots', 'CNavArea_ComputeApproachAreas', 'CNavArea_ComputeSpotEncounters', 'HidingSpot_ClassifySniperSpot'); e.f(0x37BF88, e.r.choice([0.0, 0.0, 1.0])); return [b]
def mal2(e): e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def _save(e): b = csbot(e, m_processMode=4); e.set(e.globals, 'globalvars_t', mapname=e.string('de_dust')); e.engine('ServerCommand'); return [b]
def noargs(f): return lambda e: (f(e), [])[1]
def goal(e): b = csbot(e); p = player(e); handle(e, fld(e, b, 'm_goalEntity'), p if flip(e, 0.8) else 0, 0.3); return b
O = 'State_OnUpdate'; N = 'State_OnEnter'; X = 'State_OnExit'
CASES = [case('Idle' + N, S('idle'), n=200), case('Idle' + O, _idle, n=700), case('Hunt' + N, S('hunt')), case('Hunt' + O, _hunt, n=400), case('CBasePlayer_IsReloading', lambda e: [csbot(e)]), case('CBot_PushPostureContext', lambda e: [posture(e)]), case('CBot_PopPostureContext', lambda e: [posture(e)]),
    case(M + 'IsBombPlantTime', lambda e: [world(e, 'idle')[2]], n=30), case(C + 'SetGoalEntity', lambda e: [csbot(e), e.r.choice([0, player(e)])], n=30), case(C + 'GetGoalEntity', lambda e: [goal(e)], n=60), case(C + 'GetNoisePosition', lambda e: [world(e, 'idle')[0]], n=30),
    case('Attack' + N, _aenter, n=250), case(C + 'StopAttacking', _stop, n=30), case('Attack' + O, _attack, n=700), case('Attack' + X, _aexit), case('Buy' + N, _buy, n=200), case('Buy' + O, _buy, n=250), case('Buy' + X, S('buy'), n=10),
    case('InvestigateNoiseState_AttendCurrentNoise', _noise), case('InvestigateNoise' + N, _noise, n=50), case('InvestigateNoise' + O, _noise, n=400), case('InvestigateNoise' + X, _noise, n=10), case('MoveTo' + N, _moveto, n=200), case('MoveTo' + O, _moveto, n=600), case('MoveTo' + X, _moveto, n=10),
    case('FetchBomb' + N, S('fetch'), n=10), case('FetchBomb' + O, S('fetch')), case('PlantBomb' + N, _plant), case('PlantBomb' + O, _plant, n=150), case('PlantBomb' + X, _plant, n=20), case('DefuseBomb' + N, S('defuse'), n=10), case('DefuseBomb' + O, S('defuse'), n=200), case('DefuseBomb' + X, S('defuse'), n=10),
    case('Hide' + N, _hide), case('Hide' + O, _hide, n=600), case('Hide' + X, _hide), case('EscapeFromBomb' + N, _escape), case('EscapeFromBomb' + O, _escape), case('EscapeFromBomb' + X, _escape, n=5), case('Follow' + N, _follow, n=10), case('Follow' + O, _follow, n=250), case('UseEntity' + O, _use, n=100), case('UseEntity' + X, _use, n=10),
    case(M + 'GetClosestZoneByTravel', _travel), case(M + 'GetClosestZone', _near), case('BotZone_GetRandomPosition', _zpos), case('BotZone_GetRandomArea', lambda e: [_zone(e)], n=40), case('CHostage_IsFollowingSomeone', lambda e: [hostages(e, csbot(e), 1)[0]], n=60),
    case('FindMinimumCostArea_FarAway', _cheap), case('drawProgressMeter', _meter), case(C + 'StartAnalyzeAlphaProcess', analyze, n=20), case(C + 'UpdateAnalyzeAlphaProcess', analyze), case(C + 'StartAnalyzeBetaProcess', analyze, n=20), case(C + 'UpdateAnalyzeBetaProcess', analyze), case(C + 'UpdateSaveProcess', _save, n=10)]
