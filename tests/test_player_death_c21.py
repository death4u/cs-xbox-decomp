from c21lib import *
from test_player_items_c21 import hints
def bots(e, p=1.0):
    b = e.alloc(0x200); e.wu(b, e.vtable('CBotManager', 40)); e.wu(0x552A8C, b if e.r.random() < p else 0); return b
def makevec(e):
    e.stub('UTIL_MakeVectors', 0, lambda e, a: e.f(e.globals + 0x28, *[e.rs.uniform(-1, 1) for _ in range(9)]))
def _anim(e):
    clientside(e, 0.02); bots(e); makevec(e); t = e.rf(e.globals); sp = e.r.choice([[0.0, 0.0, 0.0], [0.0, 0.0, 200.0], [135.0, 0.0, 0.0], [100.0, 20.0, 0.0], [200.0, 90.0, 0.0], [140.0, 0.0, -10.0]])
    p = e.player(modelindex=B(e, 0.97), velocity=sp, flags=e.r.choice([0, 0x200, 0x200, 0x200, 0x4200, 0x4200, 0x1200]), waterlevel=e.r.choice([0, 1, 1, 1, 2, 3]), weapons=e.r.choice([0, 0, 0, 4]), health=e.r.choice([100.0, 0.0]), gaitsequence=e.r.choice([5, 1, 9]), sequence=e.r.choice([0, 3, 7, 11]))
    e.set(p, 'CBasePlayer', m_szAnimExtention=e.r.choice([b'ak47\0', b'c4\0', b'\0']), m_Activity=e.r.choice([3, 4, 6, 7, 7, 8, 8, 28, 29, 32, 36, 50, 77, 78]), m_IdealActivity=5, m_flFlinchTime=t + e.r.choice([-1.0, -1.0, -1.0, 0.0, 1.0]), m_fSequenceFinished=B(e), m_fSequenceLoops=B(e),
        m_flLastFired=t - e.r.choice([1.0, 4.0, 5.0, 6.0]), m_bShieldDrawn=B(e), m_LastHitGroup=e.r.choice([0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9]), m_bKilledByBomb=B(e, 0.2), m_bKilledByGrenade=B(e, 0.2), m_bHighDamage=B(e), m_vBlastVector=vec(e))
    e.stub('LookupActivity', lambda a: {7: 5, 8: 9}.get(a[1], a[1]) if a[1] != 5 else 3); r = e.r.choice([-1, 3, 7, None, None])
    e.stub('CBaseAnimating_LookupSequence', lambda a: r if r is not None else e.rs.choice([-1, 0, 3, 7, 11])); e.stub('CBaseAnimating_ResetSequenceInfo'); e.stub('EMIT_SOUND_DYN')
    return [e.r.choice([0, 1, 2, 3, 4, 4, 4, 5, 6, 7, 8, 9, 10, 11]), p]
def _killed(e):
    clientside(e, 0.02); w = world(e); bots(e); makevec(e); g = e.gamerules(); l = [e.player(origin=vec(e), view_ofs=vec(e, 50), angles=vec(e, 90), button=e.r.choice([0, 1, 1]), health=e.r.choice([-5.0, -9000.0, -9999.0]), flags=0x208, body=1) for _ in range(3)]
    k = e.r.randrange(3); p = l[k]; q = l[e.r.randrange(3)]; e.wu(0x552A78, e.r.choice([0, e.alloc(0x20)])); e.engine('PEntityOfEntIndex', ret=lambda a: e.edict(e.ents[a[0]]) if a[0] < len(e.ents) else 0)
    if B(e, 0.2): e.wi(e.edict(l[0]), 1)
    if B(e, 0.05): e.engine('PEntityOfEntIndex', 0)
    e.virtual(p, 'CBasePlayer', 'IsBot', B(e)); hints(e, p); e.wu(0x527A94, e.pev(q)); e.f(0x37D710, float(B(e, 0.3))); e.wi(0x5425CC, 44); e.f(0x552EC8, 1, 2, 3); e.virtual(p, 'CBaseEntity', 'IsNetClient', 1)
    for i, x in enumerate(l): e.wi(e.edict(x) + 4, 70 + i)
    gun = e.ent('CBasePlayerWeapon'); e.set(gun, 'CBasePlayerWeapon', m_pPlayer=e.r.choice([p, p, p, p, 0]), m_iId=e.r.choice([4, 9, 25, 25, 9, 4, 28]), m_iPrimaryAmmoType=e.r.randrange(1, 4)); e.wu(gun + 0x160, 0x54321)
    tank = e.ent(); e.wi(e.edict(tank) + 4, 9)
    e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 1, 2]), m_bKilledByBomb=B(e, 0.2), m_LastHitGroup=e.r.choice([1, 2]), m_bNightVisionOn=1, m_pTank=[e.r.choice([0, e.edict(tank), e.edict(tank)]), e.r.choice([9, 9, 8])], m_pActiveItem=e.r.choice([0, gun, gun, gun, gun]),
        m_rgAmmo=[0, 0, 5, 5], m_bShieldDrawn=1, m_iThrowDirection=e.r.randrange(0, 8), m_vBlastVector=vec(e), m_bNotKilled=1, m_bHasC4=B(e, 0.4), m_bHasDefuser=B(e), m_bIsDefusing=1, m_iMenu=e.r.choice([0, 5]), m_bPunishedForTK=B(e))
    e.set(q, 'CCSBot', m_blindUntilTime=5000.0) if False else e.f(p + 0x950, e.r.choice([0.0, 5000.0]))
    e.set(g, 'CHalfLifeMultiplay', m_iBombsExplode=B(e), m_iBombMagnitude=50); s = e.alloc(0x40)
    e.stub('CSoundEnt_SoundPointerForIndex', e.r.choice([0, s, s]))
    for n in ('CCareerTaskManager_HandleEvent', 'CareerTasks_HandleEnemyKill', 'CBasePlayer_SetAnimation', 'CGrenade_ShootTimed', 'CGrenade_ShootTimed2', 'CGrenade_ShootSmokeGrenade', 'CBasePlayer_SetScoreboardAttributes', 'CBasePlayer_DropPlayerItem', 'CBasePlayer_SetProgressBarTime', 'ExplosionCreate', 'CBasePlayer_GiveNamedItem', 'EMIT_SOUND_DYN'): e.stub(n)
    if B(e, 0.1): e.set(e.pev(q), 'entvars_t', classname=e.string('func_x'))
    att = e.r.choice([e.pev(q), e.pev(q), e.pev(q), e.pev(q), e.pev(w)])
    return [p, att, e.r.choice([0, 0, 1, 2])]
def _bc(e): p = e.player(); g = e.gamerules(); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e)); e.set(p, 'CBasePlayer', m_bHasC4=B(e)); return [p]
CASES = [case('CBasePlayer_SetAnimation', _anim, n=1200), case('CBasePlayer_Killed', _killed, n=300), case('IsBombCarrier', _bc)]
