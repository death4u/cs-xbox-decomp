from botlib_c24 import *
from test_cs_bot_state_c24 import one, S
from test_cs_bot_vision_c24 import crowd, encounter
import ctypes
def spot(e, v=None): s = e.alloc(0x18); e.f(s, *(v or vec(e, 900))); e.wi(s + 12, e.r.randrange(1, 40)); return s
def hostages(e, b, n=None):
    H = []
    for i in range(e.r.randrange(0, 7) if n is None else n):
        h = e.ent('CHostage', size=0x7C0, classname='hostage_entity', origin=[x + uni(e, -900, 900) for x in e.rv(e.pev(b) + 8)], deadflag=e.r.choice([0, 0, 0, 0, 1, 2, 3])); H.append(h); e.set(h, 'CHostage', m_State=e.r.choice([0, 0, 1])); handle(e, h + 0x164, e.r.choice([b, b, 0, 0, e.ents[0]]))
    def find(a):
        L = [e.edict(h) for h in H]; k = L.index(a[0]) + 1 if a[0] in L else 0
        return L[k] if k < len(L) else world
    w = e.ent(); world = e.r.choice([0, 0, e.edict(w)])
    off = e._engdef('EntOffsetOfPEntity', 'i'); e.engine('FindEntityByString', find); e.engine('EntOffsetOfPEntity', lambda a: 0 if a[0] == e.edict(w) else off(a)); return H
def _look(e):
    b = csbot(e, m_inhibitLookAroundTimestamp=now(e) + e.r.choice([-1, -1, -1, -1, 0, 1]), m_lookAroundStateTimestamp=now(e) + e.r.choice([-1, -1, 0, 1]), m_spotCheckTimestamp=now(e) + e.r.choice([-1, -1, 0, 1]), m_lastSawEnemyTimestamp=now(e) - e.r.choice([0.1, 1, 9]), m_blindTimestamp=0.0, m_approachPointCount=e.r.choice([0, 1, 5, 16]), m_lookAtSpotState=e.r.choice([0, 0, 1, 2]), m_noisePosition=vec(e))
    if flip(e, 0.6): e.set(b, 'CCSBot', m_isEnemyVisible=1)
    e.set(e.pev(b), 'entvars_t', velocity=e.r.choice([[0.0] * 3, vec(e, 100)])); e.wu(b + 0xA74, navarea(e) if flip(e, 0.9) else 0)
    if flip(e): e.set(b, 'CCSBot', m_lookYawVel=0.0, m_lookPitchVel=0.0)
    if flip(e, 0.4): e.wu(b + 0x614, gun(e, b, e.r.choice([3, 13, 18, 24])))
    for i in range(16): e.f(b + 0x2344 + 12 * i, *vec(e))
    s = e.alloc(0x40); n = e.r.choice([0, 1, 4, 8, 10, 14]); o = e.alloc(8 * 16); A = vec(e, 300); D = vec(e, 200); L = [spot(e) for _ in range(12)]
    for i in range(n): e.f(o + 8 * i, i / n); e.wu(o + 8 * i + 4, e.r.choice(L))
    e.f(s + 0xC, *A, *[x + y for x, y in zip(A, D)]); e.wu(s + 0x28, o, o + 8 * n); t = uni(e, -0.3, 1.2); e.set(e.pev(b), 'entvars_t', origin=[x + t * y for x, y in zip(A, D)]); e.set(b, 'CCSBot', m_spotEncounter=s if flip(e, 0.9) else 0)
    k = e.r.randrange(0, 5)
    for i in range(k): e.wu(b + 0x241C + 8 * i, L[i]); e.f(b + 0x2420 + 8 * i, now(e) - e.r.choice([1, 10, 20]))
    e.wi(b + 0x261C, k); e.f(0x37BF60, e.r.choice([0.0, 1.0, 3.0]))
    e.stub('CCSBot_CanHearNearbyEnemyGunfire', flip(e, 0.2) * 1); e.stub('CCSBot_UpdateLookAtNoise', flip(e, 0.15) * 1); e.stub('GetSimpleGroundHeight', flip(e, 0.8) * 1, lambda e, a: e.u.mem_write(a[1], struct.pack('<f', 33.0))); e.stub('CCSBot_ComputeWeaponSightRange', uni(e, 0, 3000)); e.stub('CCSBot_AdjustZoom', 1); return [b]
def noisy(e, **kw):
    b = csbot(e, m_noiseTimestamp=e.r.choice([0.0, now(e), now(e) - 0.2, now(e) - 0.45, now(e) - 0.45, now(e) - 3]), m_reactionTime=e.r.choice([0.1, 0.3]), m_noisePriority=e.r.choice([0, 1, 2, 2]), **kw); o = e.rv(e.pev(b) + 8)
    e.set(b, 'CCSBot', m_noisePosition=[x + uni(e, -300, 300) for x in o], m_lastEnemyPosition=[x + uni(e, -700, 700) for x in o], m_approachPointCount=e.r.choice([0, 1, 5, 16]))
    if flip(e, 0.4): e.wu(b + 0xA44, b + 0x9EC); e.b(b + 0xA04, flip(e, 0.7) * 1)
    for i in range(16): e.f(b + 0x2344 + 12 * i, *[x + uni(e, -900, 900) for x in o])
    return b
def _lookn(e): b = noisy(e); e.stub('CCSBot_BendLineOfSight', flip(e, 0.8) * 1, lambda e, a: e.u.mem_write(a[3], struct.pack('<3f', 1, 2, 3))); e.stub('CBot_GetEnemiesRemaining', e.r.choice([1, 2])); return [b]
def _hear(e): b = noisy(e); p = player(e, origin=[x + uni(e, -500, 500) for x in e.rv(e.pev(b) + 8)]); handle(e, fld(e, b, 'm_enemy'), p); return [b, e.r.choice([-1.0, 200.0, 1000.0])]
def _shouldn(e):
    b = noisy(e, m_safeTime=e.r.choice([1.0, 20.0]), m_noiseCheckTimestamp=now(e) - e.r.choice([0.1, 0.25, 1, 1]), m_disposition=e.r.choice([0, 0, 0, 1])); e.wu(b + 0xA74, navarea(e), 0); e.wu(b + 0x22FC, navarea(e))
    if flip(e, 0.7): e.f(b + 0x2670, now(e) - 1); e.set(b, 'CCSBot', m_noiseTimestamp=now(e) - 0.4)
    e.stub('NavAreaTravelDistance', e.r.choice([-1.0, 100.0, 700.0, 1499.0, 1600.0])); e.stub('CBot_GetFriendsRemaining', e.r.choice([0, 2, 3, 8, 14])); return [b, e.alloc(4) if flip(e) else 0]
def _bend(e):
    b = csbot(e); tracer(e, [0], 0.15, e.r.choice([0.05, 0.3, 0.6]), 'TraceLine'); e.stub('GetGroundHeight', flip(e) * 1, lambda e, a: e.u.mem_write(a[1], struct.pack('<f', 9.0)))
    if flip(e, 0.3): e.wi(0x7D6D4C, 1); tl = e.mc.act; e.stub('ClientSide_TraceLine', fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<4i5f', 0, e.rs.random() < 0.2, 1, 0, e.rs.choice([1.0, 0.7, 0.4]), 0, 0, 0, 0)))
    o = e.rv(e.pev(b) + 8); return [b, V3(e, v=list(o)), V3(e, v=[x + uni(e, -400, 400) for x in o]), e.alloc(12)]
def _appr(e):
    b = csbot(e); a = navarea(e); e.wu(b + 0xA74, a if flip(e, 0.9) else 0); n = e.r.choice([0, 1, 5, 16]); e.b(a + 0x1AC, n)
    for i in range(n): e.wu(a + 0x6C + 20 * i, navarea(e) if flip(e, 0.85) else 0, navarea(e), e.r.randrange(0, 7))
    e.stub('CNavArea_ComputePortal', 0, lambda e, a: (e.u.mem_write(a[3], struct.pack('<3f', *vec2(e))), e.u.mem_write(a[4], struct.pack('<f', 5.0)))); e.stub('CNavArea_GetZ', 7.0); e.stub('CCSBot_BendLineOfSight', lambda a: int(e.rs.random() < 0.8), lambda e, a: e.u.mem_write(a[3], struct.pack('<3f', *vec2(e)))); return [b]
def vec2(e): return [e.rs.uniform(-99, 99) for _ in range(3)]
def _draw(e): b = csbot(e, m_approachPointCount=e.r.randrange(4)); e.stub('UTIL_DrawBeamPoints'); return [b]
def path(e, b, n=None):
    n = e.r.choice([0, 1, 2, 5, 9]) if n is None else n; o = e.rv(e.pev(b) + 8); p = list(o)
    for i in range(n + 1): e.wu(b + 0xA8C + 24 * i, navarea(e), e.r.randrange(0, 7)); e.f(b + 0xA8C + 24 * i + 8, *p); p = [p[0] + uni(e, -200, 200), p[1] + uni(e, -200, 200), p[2] + uni(e, -20, 20)]
    e.set(b, 'CCSBot', m_pathLength=n, m_pathIndex=e.r.randrange(0, max(n, 1))); return n
def _nearpath(e): b = csbot(e); path(e, b); p = e.r.choice([0.5, 0.95]); e.virtual(b, 'CBaseEntity', 'FVisibleVec', lambda a: int(e.rs.random() < p)); return [b, e.alloc(12)]
def _getts(e):
    b = csbot(e); L = [spot(e) for _ in range(66)]; k = e.r.choice([0, 1, 5, 63, 64])
    for i in range(66): e.wi(L[i] + 12, 100 + i)
    for i in range(k): e.wu(b + 0x241C + 8 * i, L[i]); e.f(b + 0x2420 + 8 * i, now(e) - uni(e, -2, 30))
    e.wi(b + 0x261C, k); return [b, L[e.r.choice([65, e.r.randrange(max(k, 1))])]]
def _radio(e):
    b = csbot(e, m_radioResponse=e.r.choice([0, 0, 0x2E]), m_radioResponseTimestamp=now(e) + e.r.choice([-1, 0, 1]), m_lastRadioCommand=e.r.choice([0] + list(range(0x1F, 0x35)) + [0x2E] * 12 + [0x30] * 8), m_lastRadioRecievedTimestamp=now(e) - e.r.choice([0.2, 9, 9, 9, 9, 9]), m_isRogue=flip(e, 0.15) * 1, m_task=e.r.choice([0, 2, 2, 5, 1, 14]), m_isAttacking=flip(e, 0.1) * 1, m_stateTimestamp=now(e) - e.r.choice([5, 25]))
    if flip(e, 0.4): e.wu(b + 0xA44, b + e.r.choice([0x968, 0x9EC]))
    if flip(e, 0.7): e.wu(b + 0x614, gun(e, b, e.r.choice([1, 4, 28, 28, 28])))
    m = e.ru(0x552A8C); e.wi(m + 0x1C, e.r.choice([1, 1, 1, 2])); P = vec(e); e.set(b, 'CCSBot', m_radioPosition=P); e.set(b, 'CBasePlayer', m_iTeam=e.r.choice([1, 2, 2]))
    if flip(e, 0.7): e.b(m + 0x1F4, 1)
    for i in range(4): z = e.ent(absmin=[x - uni(e, -30, 300) for x in P], absmax=[x + uni(e, -30, 300) for x in P]); e.wu(m + 0x20 + 0x74 * i, z); e.f(b + 0x22D4 + 4 * i, e.r.choice([0.0, now(e)]))
    p = player(e, origin=[x + uni(e, -1500, 1500) for x in e.rv(e.pev(b) + 8)]); handle(e, fld(e, b, 'm_radioSubject'), p if flip(e, 0.95) else 0, 0.05)
    for n in 'Follow HideNearArea MoveTo EscapeFromBomb SetState EquipBestWeapon Idle'.split(): e.stub('CCSBot_' + n)
    e.stub('ClientCommand'); e.stub('CNavAreaGrid_GetNearestNavArea', navarea(e) if flip(e, 0.9) else 0); e.stub('NavAreaTravelDistance', e.r.choice([100.0, 3000.0])); e.stub('CBot_GetEnemiesRemaining', e.r.choice([1, 2, 5])); e.stub('CBot_GetFriendsRemaining', e.r.choice([1, 2, 3, 5])); return [b]
def _event(e):
    b, r = crowd(e, 2); p = r[0]; ev = e.r.choice([0x11, 0x11, 0x1B, 0x1C, 1, 1, 1, 7, 7, 9, 9, 9, 9, 0x19, 0x19, 0x14, 0x2D, 0x23, e.r.randrange(1, 0x37), e.r.randrange(1, 0x37), e.r.randrange(1, 0x37)]); o = e.rv(e.pev(b) + 8); d = e.r.choice([100, 300, 900, 1500])
    e.set(b, 'CCSBot', m_noiseTimestamp=e.r.choice([0.0, now(e) - 1, now(e) - 5]), m_noisePriority=e.r.randrange(3), m_noisePosition=[x + uni(e, -1500, 1500) for x in o], m_morale=e.r.choice([-3, 0, 3]), m_plantedBomb=e.r.choice([0, 0, p]), m_isAttacking=flip(e, 0.6) * 1); e.set(e.pev(p), 'entvars_t', origin=[x + uni(e, -d, d) for x in o])
    if flip(e): e.wu(b + 0xA44, b + e.r.choice([0x968, 0x9C8, 0x964]))
    w = gun(e, p); e.wi(w + 0xB8, e.r.choice([2, 4, 6, 9, 18, 25, 28, 28, 29, 1])); e.wu(p + 0x614, w if flip(e, 0.95) else 0)
    if ev != 9 or 1: e.virtual(p, 'CBaseEntity', 'IsPlayer', 1 if ev == 9 or flip(e, 0.9) else 0)
    e.virtual(b, 'CBaseEntity', 'IsAlive', flip(e, 0.95) * 1); q = r[-1]; other = e.r.choice([q, q, b, 0]) if ev != 9 else e.r.choice([q, b, p])
    if ev == 9 and flip(e): e.set(b, 'CCSBot', m_isAttacking=0, m_disposition=e.r.choice([0, 1, 2]), m_blindTimestamp=0.0)
    if flip(e, 0.3): e.set(e.pev(e.ents[0]), 'entvars_t', flags=0x4000008, iuser1=1, iuser2=e.ents.index(b) + 1); e.f(0x37BF74, 3.0)
    if ev == 9 and flip(e, 0.7): e.set(p, 'CBasePlayer', m_iTeam=e.get(b, 'CBasePlayer', 'm_iTeam'))
    if ev in (0x19, 1, 7) and flip(e, 0.7): e.set(b, 'CBasePlayer', m_iTeam=1); e.set(p, 'CBasePlayer', m_iTeam=2); e.virtual(p, 'CBaseEntity', 'IsAlive', 1)
    if ev == 7 and flip(e): e.wu(b + 0x614, gun(e, b, 18))
    e.stub('CNavAreaGrid_GetNavArea', navarea(e) if flip(e, 0.8) else 0); e.stub('CNavAreaGrid_GetNearestNavArea', navarea(e) if flip(e, 0.8) else 0); e.stub('CNavArea_GetClosestPointOnArea', 0, lambda e, a: e.w(a[2], struct.pack('<3f', 1, 2, 3)))
    for n in 'Attack MoveTo Idle EquipPistol'.split(): e.stub('CCSBot_' + n)
    e.stub('CCSBot_GuardRandomZone', flip(e) * 1); e.stub('CCSBot_GetClosestFreeHostage', e.r.choice([0, 0, 0, 1])); return [b, ev, p if flip(e, 0.95) or ev in (9, 0x14) else 0, other]
def _free(e): b = csbot(e); hostages(e, b); return [b, flip(e) * 1]
def _rnd(e): b = csbot(e); hostages(e, b); return []
def _esc(e): b = csbot(e, m_hostageEscortCount=e.r.choice([0, 1, 3]), m_hostageEscortCountTimestamp=now(e) - e.r.choice([0.5, 1, 2])); hostages(e, b); return [b]
def _imp(e): b, r = crowd(e); e.virtual(e.ru(0x552A8C), 'CCSBotManager', 'IsImportantPlayer', lambda a: int(e.rs.random() < 0.6)); e.stub('CCSBot_IsPlayerVisible', lambda a: int(e.rs.random() < 0.6)); return [b, flip(e) * 1]
def _hurry(e): b = csbot(e); hostages(e, b, e.r.choice([0, 0, 2])); return [b]
def _spotf(e):
    b, r = crowd(e, 3); f = e.alloc(0x410); a = navarea(e); n = e.r.randrange(0, 9); L = e.alloc(64); o = e.rv(e.pev(b) + 8); near = [list(e.rv(e.pev(p) + 8)) for p in r] + [list(o)]
    for i in range(n): e.wu(L + 4 * i, spot(e, [x + uni(e, -20, 20) for x in e.r.choice(near)] if flip(e) else [x + uni(e, -900, 900) for x in o]))
    e.wu(a + 0x50, L, L + 4 * n); e.wu(f, b); e.f(f + 4, e.r.choice([-1.0, 1000.0, 1e5])); e.wi(f + 0x408, e.r.choice([0, 0, 3, 254, 255, 256])); e.stub('UTIL_IsVisibleToTeam', lambda a: int(e.rs.random() < 0.3)); return [f, a]
def _retreat(e):
    b = csbot(e); e.wu(b + 0xA74, navarea(e) if flip(e, 0.9) else 0); n = e.r.choice([0, 1, 5, 256])
    def fill(e, a):
        for i in range(n): e.u.mem_write(a[2] + 8 + 4 * i, struct.pack('<I', SCR + 16 * i))
        e.u.mem_write(a[2] + 0x408, struct.pack('<I', n)); e.log.append(('functor', [('p', e.ru(a[2])), ('f', e.rf(a[2] + 4))]))
    e.stub('SearchSurroundingAreas_Retreat', 0, fill); return [b, 1000.0]
def _ctor(e):
    a = e.alloc(0x2800, 16); e.randomize(a, 0xA00); e.wu(a + 4, 0 if flip(e) else e.pev(player(e))); e.stub('CBot_CBot'); e.stub('CCSBot_ResetValues'); e.f(0x37BF60, e.r.choice([0.0, 1.0, 2.0, 3.0])); e.f(0x380554, e.r.choice([0.1, 0.01]))
    for i, x in enumerate((0x37C0D0, 0x37C0E4, 0x37C0F8, 0x37C10C, 0x37C120, 0x37C134, 0x37C148, 0x37C15C)): e.f(x + 12, i / 4.0)
    return [a]
def _reset(e):
    b = csbot(e); vt = {o: e.ru(b + o) for o in STATES.values()}; p = e.ru(b + 4); v = e.ru(b); ag = uni(e, 0, 1); e.randomize(b + 0x8B4, (0x27EC - 0x8B4) // 4)
    for o, x in vt.items(): e.wu(b + o, x)
    e.set(b, 'CCSBot', m_aggression=ag, m_morale=e.r.choice([-3, -2, 0, 3]), m_diedLastRound=flip(e) * 1); e.wu(b + 0xA44, e.r.choice([0, b + 0x968])); e.f(0x37BFD8, e.r.choice([0.0, 1.0]))
    if flip(e, 0.1): e.wu(b + 4, 0)
    return [b]
def _spawn(e): b = csbot(e); e.stub('CCSBotManager_DetermineMapScenario'); e.stub('CCSBot_ResetValues'); e.stub('CCSBot_SetState'); e.set(e.pev(b), 'entvars_t', netname=e.string(e.r.choice(['Bot Albert', 'Zed']))); return [b]
def _up(e):
    b = csbot(e, m_isAimingAtEnemy=flip(e) * 1, m_isRapidFiring=flip(e, 0.3) * 1, m_visibleEnemyParts=e.r.choice([1, 2, 3, 4, 8, 16, 0, 12]), m_lookAtSpotDuration=e.r.choice([-1.0, 0.0, 1.0]), m_lookAtSpotTimestamp=now(e) - e.r.choice([0.5, 3]), m_lookAheadAngle=uni(e, 0, 360), m_lookAtSpotClearIfClose=flip(e) * 1)
    p = player(e, velocity=vec(e, 200)); handle(e, fld(e, b, 'm_enemy'), p); e.set(e.pev(b), 'entvars_t', velocity=vec(e, 100)); o = e.rv(e.pev(b) + 8); e.set(b, 'CCSBot', m_lookAtSpot=[x + uni(e, -90, 90) for x in o], m_lookAtSpotAngleTolerance=e.r.choice([5.0, 100.0]))
    e.b(0x552B10, flip(e, 0.05) * 1); e.stub('CCSBot_UpdateLookAngles'); 
    if flip(e, 0.4): e.wu(b + 0x614, gun(e, b, 18)); e.set(b, 'CBasePlayer', m_iFOV=e.r.choice([90, 40]))
    if flip(e, 0.9): e.virtual(b, 'CBaseEntity', 'IsAlive', 1)
    return [b]
C = 'CCSBot_'
CASES = [case(n + 'State_GetName', lambda e: [e.alloc(8)], n=2) for n in 'Idle Hunt Attack InvestigateNoise Buy MoveTo FetchBomb PlantBomb DefuseBomb Hide EscapeFromBomb Follow UseEntity'.split()] + [
    case(C + 'UpdateLookAround', _look, n=600), case(C + 'UpdateLookAtNoise', _lookn, n=400), case(C + 'CanHearNearbyEnemyGunfire', _hear, n=300), case(C + 'CanSeeNoisePosition', lambda e: [noisy(e)], n=50), case(C + 'ShouldInvestigateNoise', _shouldn, n=500), case(C + 'BendLineOfSight', _bend, n=200),
    case(C + 'ComputeApproachPoints', _appr), case(C + 'DrawApproachPoints', _draw, n=30), case(C + 'FindApproachPointNearestPath', _nearpath), case(C + 'GetHidingSpotCheckTimestamp', _getts), case(C + 'SetHidingSpotCheckTimestamp', _getts), case(C + 'RespondToRadioCommands', _radio, n=700), case(C + 'OnEvent', _event, n=900),
    case(C + 'GetClosestFreeHostage', _free), case('GetRandomFreeHostage', _rnd), case(C + 'UpdateHostageEscortCount', _esc), case(C + 'GetImportantEnemy', _imp), case(C + 'IsHurrying', _hurry), case('RetreatSpotFunctor_Call', _spotf), case('FindNearbyRetreatSpot', _retreat, n=60),
    case(C + 'CCSBot', _ctor, n=100), case(C + 'ResetValues', _reset, n=150), case(C + 'SpawnBot', _spawn, n=20), case(C + 'Upkeep', _up, n=400)]
