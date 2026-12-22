from test_player_death_c21 import *
from test_player_items_c21 import item
def T(e): return e.rf(e.globals)
def rules(e): return e.gamerules()
def tank(e, p):
    k = e.ent(); e.wi(e.edict(k) + 4, 9); e.set(p, 'CBasePlayer', m_pTank=[e.r.choice([0, e.edict(k), e.edict(k)]), e.r.choice([9, 9, 8])])
def _water(e):
    clientside(e, 0.03); world(e); t = T(e); e.stub('EMIT_SOUND_DYN'); f = lambda: t + e.r.choice([-1.0, 0.0, 1.0, 8.5, 9.0, 20.0])
    p = e.player(movetype=e.r.choice([0, 8] + [3] * 12), health=e.r.choice([-1.0, 0.0, 50.0, 50.0, 50.0, 50.0]), waterlevel=e.r.choice([0, 1, 2, 3, 3, 3]), air_finished=f(), pain_finished=f(), dmg=e.r.choice([2.0, 3.5, 4.5]), flags=e.r.choice([8, 0x18]), watertype=e.r.choice([-3, -4, -5]), dmgtime=f())
    e.set(p, 'CBasePlayer', m_idrowndmg=e.r.choice([0, 5, 9]), m_idrownrestored=e.r.choice([0, 5]), m_bitsDamageType=e.r.choice([0, 0x4000, 0x80000, -1]), m_rgbTimeBasedDamage=[9] * 8)
    if B(e, 0.7): e.engine('RandomLong', ret=lambda a: 0 if a[1] == 31 else e.rs.randint(0, a[1]))
    return [p]
def _simple(e):
    clientside(e); p = e.player(movetype=e.r.choice([3, 5])); e.set(p, 'CBasePlayer', m_iAccount=e.r.choice([0, 800, 15900])); return p
def _sync(e):
    p = e.player(); g = rules(e); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e, 0.8)); e.set(g, 'CHalfLifeMultiplay', m_iRoundTimeSecs=e.r.randrange(0, 300), m_fRoundStartTime=T(e) - e.r.uniform(0, 300), m_bRoundTimerStopped=B(e, 0.3)); return [p, B(e)]
def _menu(e): return [e.player(), e.cstr('0123456789' * 20)[0:0] if False else e.cstr(('0123456789' * 20)[:e.r.choice([0, 5, 49, 50, 51, 100, 130])])]
def _vip(e):
    p = e.player(body=3, netname=e.string('Joe')); rules(e); e.engine('GetPlayerAuthId', ret=lambda a: e.late('id', 'STEAM_1')); return [p]
def _join(e):
    clientside(e, 0.05); w = world(e); find_by_class(e); t = T(e); p = e.player(origin=vec(e), frags=5.0, flags=0x102208, netname=e.string('Joe')); g = rules(e)
    cams = [e.ent(classname='trigger_camera', origin=vec(e), target=e.string(e.r.choice(['tg', 'tg', 'none']))) for _ in range(2)]; tg = e.ent(classname='info_target', targetname=e.string('tg'), origin=vec(e)); spot = e.ent(angles=vec(e, 90))
    if B(e, 0.1): e.wu(e.edict(tg) + 0x7C, 0)
    e.f(0x552EC8, 0.5, 1.5, 2.5)
    e.set(p, 'CBasePlayer', m_iJoiningState=e.r.choice([0, 1, 2, 2, 3, 4, 5, 5, 4, 5, 6]), m_afButtonPressed=e.r.choice([0, 1, 0x802, 0x10]), m_iTeam=e.r.choice([0, 1, 1, 2, 2, 3]), m_pIntroCamera=e.r.choice([0] + cams * 2), m_fIntroCamTime=t + e.r.choice([-1.0, 0.0, 1.0]), m_iDeaths=7, m_bHasDefuser=1, m_iAccount=5)
    e.set(g, 'CHalfLifeMultiplay', m_bMapHasEscapeZone=B(e), m_bMapHasBombTarget=B(e, 0.8), m_flRestartRoundTime=e.r.choice([0.0, 0.0, 5.0]), m_iNumEscapers=3); e.f(0x37D65C, 800.0)
    e.virtual(g, 'CHalfLifeMultiplay', 'FPlayerCanRespawn', B(e)); e.virtual(g, 'CHalfLifeMultiplay', 'GetPlayerSpawnSpot', e.edict(spot)); e.stub('CHalfLifeMultiplay_IsThereABomber', B(e, 0.3)); e.stub('CHalfLifeMultiplay_IsThereABomb', B(e, 0.3)); e.stub('CBasePlayer_StartObserver'); return [p]
def _dis(e):
    world(e); p = e.player(angles=vec(e, 90), flags=0x208); tank(e, p); g = rules(e); e.f(0x552EC8, 1, 2, 3); e.wu(0x53811C, e.r.choice([0, e.alloc(0x1000), e.alloc(0x1000)])); e.engine('IndexOfEdict', ret=lambda a: e.r.choice([0, 1, 1, 2, 65]))
    e.set(p, 'CBasePlayer', m_bHasC4=B(e, 0.4), m_bHasDefuser=B(e), m_iMenu=5, m_bNotKilled=1)
    for n in ('CBasePlayer_DropPlayerItem', 'CBasePlayer_SetProgressBarTime', 'CBasePlayer_GiveNamedItem'): e.stub(n)
    return [p]
def _dthink(e):
    clientside(e, 0.03); t = T(e); g = rules(e); e.f(0x552EC8, 1, 2, 3); m = e.r.choice([0.0, 11.0, 30.0]); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', B(e, 0.8)); e.virtual(g, 'CHalfLifeMultiplay', 'FPlayerCanRespawn', B(e))
    p = e.player(flags=e.r.choice([8, 0x208, 0x208]), velocity=[m, m, m] if B(e) else [20.0, 0.0, 0.0], modelindex=B(e, 0.8), deadflag=e.r.choice([1, 1, 2, 2, 2, 3]), movetype=e.r.choice([0, 6]), button=e.r.choice([0, 0, 0x8000, 1]))
    e.set(p, 'CBasePlayer', m_iJoiningState=e.r.choice([0] * 9 + [3]), m_fSequenceFinished=B(e, 0.8), m_fDeadTime=t - e.r.choice([1.0, 3.0, 5.0]), m_afPhysicsFlags=e.r.choice([0, 0, 0x20]), m_iTeam=e.r.choice([0, 1, 1, 1, 2, 2, 3]))
    e.stub('CBasePlayer_HasWeapons', B(e))
    for n in ('CBasePlayer_PackDeadPlayerItems', 'CBaseAnimating_StudioFrameAdvance', 'CopyToBodyQue', 'CBasePlayer_StartDeathCam', 'respawn'): e.stub(n)
    return [p]
def _respawn(e):
    clientside(e); p = e.player(deadflag=B(e), weapons=e.r.choice([0, 4]), button=5); e.b(0x552BA8, B(e)); e.f(e.globals + 0x14, float(B(e)), float(B(e, 0.3))); e.cvar(mp_tkpunish=float(B(e)))
    e.set(p, 'CBasePlayer', m_bJustKilledTeammate=B(e), m_iMenu=e.r.choice([0, 3, 5])); e.f(0x37D6C0, 5.0); e.f(0x37D6D4, 7.0); act = 0
    for i in range(6):
        nxt = 0
        for k in range(e.r.choice([0, 0, 1, 2])):
            it = item(e, p, cls='CBasePlayerWeapon'); e.set(e.pev(it), 'entvars_t', classname=e.string(e.r.choice(['weapon_shieldgun', 'weapon_ak47']))); e.wi(it + 0x14C, e.r.choice([0, 0x20])); e.wu(it + 0xB4, nxt); nxt = it; act = it
            e.virtual(it, 'CBasePlayerItem', 'CanDeploy', B(e, 0.8))
            if B(e, 0.1): e.wu(it + 0xB0, 0)
        e.wu(p + 0x5FC + 4 * i, nxt)
    e.wu(p + 0x614, e.r.choice([0, act])); return [p]
def _canbuy(e):
    p = e.player(); e.f(0x37D6C0, float(B(e))); e.f(0x37D6D4, float(B(e))); e.set(p, 'CBasePlayer', m_iWeaponsLeft=e.r.choice([-1, 0, 1, 2]), m_iTeam=e.r.randrange(0, 4)); e.wi(0x55296C, e.r.choice([0, 1, 5]), e.r.choice([0, 1, 5])); return [p]
def _dcam(e): clientside(e); e.f(0x552EC8, 1, 2, 3); p = e.player(origin=vec(e), angles=vec(e, 90), view_ofs=e.r.choice([[1.0, 2.0, 3.0], [1.0, 2.0, 3.5], [1.0, 0.0, 3.0], [0.0, 2.0, 3.0]])); e.stub('CBasePlayer_StartObserver'); return [p]
def _obs(e):
    clientside(e); world(e); p = e.player(origin=vec(e), flags=0x4008); tank(e, p); it = item(e, p); e.f(0x552EC8, 1, 2, 3); e.set(p, 'CBasePlayer', m_pActiveItem=e.r.choice([0, it]), m_afPhysicsFlags=0x1F, m_iObserverWeapon=1, m_iObserverC4State=1, m_bObserverHasDefuser=1, m_iObserverLastMode=e.r.randrange(0, 5)); e.stub('CBasePlayer_Observer_SetMode')
    return [p] + vec(e) + vec(e, 90)
CASES = [case('CBasePlayer_WaterMove', _water, n=400), case('CBasePlayer_IsOnLadder', lambda e: [_simple(e)]), case('CBasePlayer_AddAccount', lambda e: [_simple(e), e.r.choice([-900, 100, 300]), B(e)]), case('CBasePlayer_SyncRoundTimer', _sync),
    case('ResetMenu', lambda e: [e.player()], n=20), case('MenuPrint', _menu), case('CBasePlayer_MakeVIP', _vip, n=20), case('CBasePlayer_JoiningThink', _join, n=400), case('CBasePlayer_Disappear', _dis), case('CBasePlayer_PlayerDeathThink', _dthink, n=300),
    case('CBasePlayer_RoundRespawn', _respawn), case('CBasePlayer_CanBuyMoreWeapons', _canbuy), case('CBasePlayer_CountWeaponPurchase', _canbuy), case('CBasePlayer_StartDeathCam', _dcam), case('CBasePlayer_StartObserver', _obs)]
