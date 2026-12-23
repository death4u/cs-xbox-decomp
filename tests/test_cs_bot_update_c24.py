from botlib_c24 import *
from test_cs_bot_states_c24 import world
from test_cs_bot_think_c24 import spot
C = 'CCSBot_'
def _update(e):
    b, s, m = world(e, e.r.choice(['hunt', 'hunt', 'hide', 'escape', 'defuse', 'idle']), scenario=e.r.choice([0, 1, 1, 1, 2])); t = now(e); R = lambda p: flip(e, p) * 1; o = e.rv(e.pev(b) + 8)
    e.b(0x552B11, R(0.03)); e.set(b, 'CCSBot', m_processMode=e.r.choice([1, 2, 3, 4]) if flip(e, 0.05) else 0); e.virtual(b, 'CBaseEntity', 'IsAlive', R(0.95)); e.f(0x37BEE8, 1.0 if flip(e, 0.05) else 0.0); e.f(0x37BEFC, e.r.choice([0.0, 0.0, 1.0]))
    e.f(0x37BED4, e.r.choice([0.0] * 6 + [1.0, 1.0, 2.0, 3.0, 4.0, 4.0, 5.0, 6.0, 6.0, 7.0, 100.0, 101.0, 101.0]))
    if flip(e): e.wi(e.globals + 0x90, 1); e.set(e.pev(b), 'entvars_t', flags=0x4000000, iuser1=1, iuser2=1)
    e.set(e.globals, 'globalvars_t', v_forward=[0.6, 0.0, 0.8]) ; e.set(e.pev(b), 'entvars_t', punchangle=vec(e, 3))
    a = navarea(e); L = e.rv(e.pev(b) + 8); c = navarea(e); e.f(c + 4, L[0] - 50, L[1] - 50, L[2] - 40, L[0] + 50, L[1] + 50, L[2] - 40, *L)
    e.set(b, 'CCSBot', m_currentArea=e.r.choice([0, a, c, c]), m_lastKnownArea=e.r.choice([a, c, 0]), m_approachPointViewPosition=[x + uni(e, -1, 1) * e.r.choice([20, 60]) for x in o], m_noiseTimestamp=e.r.choice([0.0, t - 1, t - 25]), m_noisePosition=[x + uni(e, -500, 500) for x in o], m_reactionTime=0.2,
        m_blindTimestamp=t + 1 if flip(e, 0.1) else 0.0, m_blindMoveDir=e.r.randrange(5), m_blindFire=R(0.5), m_task=e.r.choice([0, 7, 7]), m_isAttacking=R(0.4), m_isEnemyVisible=R(0.6), m_lastSawEnemyTimestamp=t - e.r.choice([1, 4, 9]), m_enemyDeathTimestamp=e.r.choice([0.0, t - 1]), m_disposition=e.r.choice([0, 0, 1, 2, 2, 3]),
        m_isJumpCrouching=R(0.3), m_isJumpCrouched=R(0.5), m_jumpCrouchTimestamp=t - e.r.choice([0.1, 0.2, 0.6]), m_avoidTimestamp=t - e.r.choice([0.1, 0.5]), m_aggression=uni(e, 0, 1), m_lookAheadAngle=uni(e, 0, 360))
    e.b(b + 0xA04, R(0.5)); e.b(b + 0x31E, R(0.5)); handle(e, fld(e, b, 'm_avoid'), e.p2 if flip(e, 0.8) else 0)
    q = player(e, origin=[x + uni(e, -1, 1) * e.r.choice([100, 500, 900]) for x in o]); threat = e.r.choice([0, 0, q, q, e.p2]); e.stub(C + 'GetRecognizedEnemy', threat); e.virtual(e.p2, 'CBaseEntity', 'IsAlive', R(0.8)); e.stub(C + 'GetImportantEnemy', e.r.choice([0, q])); e.stub('IsBombCarrier', R(0.6))
    if flip(e, 0.5): e.f(m + 0x1F8, t - e.r.choice([30, 40, 44])); e.b(m + 0x1F4, 1)
    e.f(m + 0x2C4, t - e.r.choice([5, 31]))
    e.f(b + 0x2670, t + e.r.choice([-1, -1, -1, 1]))
    if flip(e, 0.3): e.set(b, 'CCSBot', m_morale=-3, m_isAttacking=0, m_safeTime=t - e.rf(m + 0x2C8) + e.r.choice([0.5, 1, 4])); e.wu(b + 0xA44, b + 0x968)
    if flip(e, 0.4): w = gun(e, b, e.r.choice([4, 9, 25, 1, 17, 26, 29, 18])); e.wu(b + 0x614, w); e.set(w, 'CBasePlayerWeapon', m_fInReload=0, m_fInSpecialReload=0)
    if flip(e, 0.7): e.wu(b + 0x600, gun(e, b, 28)); 
    g = e.alloc(0x100); e.wu(g, e.vtable('CHalfLifeMultiplay', 80)); e.wu(0x552ADC, g); e.wi(g + 0x84, 45)
    s = e.alloc(0x40); n = e.r.choice([0, 1, 3]); p = e.alloc(32)
    for i in range(n): e.f(p + 8 * i, i / 3.0); e.wu(p + 8 * i + 4, spot(e))
    e.f(s + 0xC, *vec(e), *vec(e)); e.wu(s + 0x28, p, p + 8 * n); e.set(b, 'CCSBot', m_spotEncounter=s if flip(e, 0.8) else 0)
    for n in 'StartAnalyzeAlphaProcess UpdateAnalyzeAlphaProcess UpdateAnalyzeBetaProcess UpdateSaveProcess DrawApproachPoints StuckCheck AdjustSafeTime ThrowGrenade ReloadCheck RespondToRadioCommands StrafeAwayFromPosition UpdatePeripheralVision UpdateHostageEscortCount EscapeFromBomb'.split(): e.stub(C + n)
    e.stub('CNavArea_DrawConnectedAreas'); e.stub('SV_SysError'); e.stub(C + 'IsFriendInLineOfFire', R(0.3)); P = vec(e, 1500); e.stub(C + 'FindApproachPointNearestPath', R(0.8), lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *P))); e.stub('UTIL_DrawBeamPoints'); return [b]
CASES = [case(C + 'Update', _update, n=800), case('CCSBotManager_IsOnOffense', lambda e: [(lambda w: [w[2], w[0]])(world(e, 'idle', scenario=e.r.randrange(5)))][0], n=40), case('CCSBotManager_GetBombTimeLeft', lambda e: (lambda b, g: [e.wi(g + 0x84, 45), e.wu(0x552ADC, g), [e.ru(0x552A8C)]][2])(csbot(e), e.alloc(0x100)), n=10)]
