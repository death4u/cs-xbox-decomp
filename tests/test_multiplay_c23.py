from c23lib import *
def _r(e): return [rules(e)]
def _rs(e): return [rules(e), e.cstr('x')]
def _rp(e): return [rules(e), e.player()]
def _hostrestart(e): client(e); rules(e); return []
def _hear(e):
    a, b = e.player(iuser1=e.r.choice([0, 0, 3])), e.player(); t = e.r.choice([1, 2]); e.set(a, 'CBasePlayer', m_iTeam=t); e.set(b, 'CBasePlayer', m_iTeam=e.r.choice([t, t, t, 3 - t]))
    e.virtual(b, 'CBaseEntity', 'IsPlayer', B(e, .9)); e.virtual(a, 'CBaseEntity', 'IsAlive', B(e)); e.virtual(b, 'CBaseEntity', 'IsAlive', B(e)); return [0, a, b]
def _bc(e): return [e.r.choice([0, e.cstr('ctwin'), e.cstr('rounddraw')])]
def _gt(e): return [e.r.randrange(0, 5)]
def _erm(e): client(e); rules(e); bots(e); e.wi(G_GAMERULES, e.ru(G_GAMERULES) * B(e, .9)); return [e.cstr('#Foo_Bar'), e.r.randrange(0, 18)]
def cvars(e):
    c = e.r.choice; e.cvar(mp_roundtime=c([0.5, 1.0, 1.75, 5.0, 9.0, 9.5]), mp_c4timer=c([9.0, 10.0, 35.0, 90.0, 91.0]), mp_freezetime=c([-1.0, 0.0, 6.0, 60.0, 61.0]), mp_limitteams=c([-1.0, 0.0, 1.0, 2.0, 20.0, 21.0]),
           mp_bombsexplode=1.0, mp_numberofbombers=c([1.0, 2.0, 0.0]), mp_bombmagnitude=3.0, mp_autobalance=c([0.0, 1.0]), mp_maxrounds=c([-1.0, 0.0, 15.0]), mp_winlimit=c([-1.0, 0.0, 9.0]), mp_autoteambalance=c([0.0, 1.0, 1.0]))
def _rmc(e): cvars(e); return [rules(e)]
def _ctor(e):
    cvars(e); g = e.alloc(0x400); e.randomize(g, 0x100 - 60); e.stub('CVoiceGameMgr_Init'); e.stub('InstallBotControl'); e.stub('CGameRules_RefreshSkillData'); singleplayer(e); e.engine('IsDedicatedServer', B(e, .3))
    for k in ('servercfgfile', 'spservercfgfile', 'lservercfgfile'): e.cvars[k] = e.r.choice(['server.cfg', 'x.cfg', ''])
    if B(e, .1): e.engine('CVarGetString', 0)
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], e.r.choice([0, e.alloc(0x54), e.alloc(0x54)])); e.wi(0x552B08, e.r.choice([0, 0, 5])); e.f(0x37D738, e.r.choice([0.0, 1.0])); return [g]
def _guns(e):
    find(e); e.stub('CWeaponBox_Kill')
    for i in range(e.r.randrange(4)): e.ent(classname=e.r.choice(['weaponbox', 'weaponbox', 'light']))
    return [rules(e)]
def _bal(e): return [rules(e), e.r.choice([0, 1, 1, 0, 2])]
MAPCLS = 'light func_breakable func_door func_water func_door_rotating func_tracktrain func_vehicle func_train armoury_entity ambient_generic env_sprite item_thighpack grenade'.split()
def _clean(e):
    find(e); client(e); e.stub('CBaseEntity_UpdateOnRemove'); e.stub('CLIENT_PlaybackEvent'); vt = e.vtable('CBaseEntity', 64)
    for c in MAPCLS:
        for i in range(e.r.choice([0, 1, 2]) if c != 'grenade' else e.r.choice([0, 1, 2, 19, 20, 21, 22])): e.ent(classname=c, vt=vt)
    e.r.shuffle(e.ents); e.h(0x5283E8, e.r.randrange(65536)); return [rules(e)]
def _c4(e):
    find(e); g = rules(e, m_iC4Guy=e.r.choice([-1, 0, 1, 2, 5, 9]), m_iNumTerrorist=e.r.choice([0, 1, 2, 5])); e.virtual(g, RULES, 'IsMultiplayer', 1); e.stub('CBasePlayer_GiveNamedItem'); e.stub('CBasePlayer_SetBombIcon')
    for p in team(e, 5, teams=(1, 1, 1, 2)): e.set(p, 'CBasePlayer', m_bShowHints=B(e, .8), m_iHintCount=e.r.choice([0, 3, 7, 8]), m_iHintTail=e.r.randrange(8), m_bHasC4=0)
    return [g]
def _stubsend(e):
    for n in ('Xbox_StartRoundEndFade', 'NetGame_SendRoundEnd', 'CCareerTaskManager_HandleEvent', 'NetGame_SendRoundStart', 'VoiceManager_Update', 'Xbox_PlayMapAmbience', 'Training_OnHostagesRescued', 'Training_OnTerroristsWin', 'Training_OnHostagesNotRescued', 'Training_OnTargetBombed', 'Training_OnCTsWin'): e.stub(n)
    e.wi(0x552A78, e.r.choice([0, 0x552A00])); e.b(0x552AC9, e.r.choice([0, 1, 2]))
def _term(e): _stubsend(e); rules(e); e.b(0x37CA84, B(e, .8)); return [e.r.randrange(0, 5), e.r.choice([0.0, 3.0, 5.0])]
def _win(e):
    find(e); _stubsend(e); bots(e); client(e); singleplayer(e); t = now(e); c = e.r.choice; sc = c(['plain', 'plain', 'plain', 'vip', 'escape', 'bombed', 'defused', 'hostage', 'hostage'])
    g = rules(e, m_iRoundWinStatus=c([0] * 12 + [2]), m_bGameStarted=B(e, .8), m_fRoundStartTime=t - c([4.0, 5.0, 30.0, 30.0, 30.0]), m_iMapHasVIPSafetyZone=c([1, 1, 2]) if sc == 'vip' else 2, m_bMapHasEscapeZone=sc == 'escape',
              m_flRequiredEscapeRatio=c([.5, .5, struct.unpack('<f', struct.pack('<f', 2 / 3))[0], 1.0]), m_iNumEscapers=c([0, 1, 2, 3, 3, 3]), m_bTargetBombed=sc == 'bombed', m_bBombDefused=sc == 'defused', m_bMapHasBombTarget=B(e, .7), m_iHostagesRescued=e.r.randrange(4))
    e.b(0x552A9C, B(e)); e.wi(0x548740, c([1, 2, 1, 2, 0]))
    if sc == 'hostage':
        d = c([1.0, 2.0, 0.0, 0.0, 0.0])
        for i in range(e.r.randrange(4)): e.ent(classname='hostage_entity', takedamage=c([d, 0.0]))
    if B(e, .3):
        for i in range(2): o = e.ent('CGrenade', classname='grenade'); e.set(o, 'CGrenade', m_bIsC4=B(e), m_bJustBlew=B(e))
    P = team(e, 6, teams=c([(1, 2), (1, 2, 0, 3), (1,), (2,), (3,)])); k = c(['mix', 'mix', 'tdead', 'ctdead', 'alldead'])
    for p in P:
        tm = e.get(p, 'CBasePlayer', 'm_iTeam'); x = {'mix': None, 'tdead': {1: 2, 2: 0}, 'ctdead': {1: 0, 2: 2}, 'alldead': {1: 2, 2: 1}}[k]
        if x and tm in x: e.set(e.pev(p), 'entvars_t', deadflag=x[tm])
        if sc in ('escape', 'hostage') and B(e, .8): e.set(p, 'CBasePlayer', m_iMenu=0)
    if P and B(e, .9): e.set(g, RULES, m_pVIP=c(P))
    return [g]
def _swap(e): find(e); team(e); e.stub('CBasePlayer_SwitchTeam'); return [rules(e)]
def uid(e): e.engine('GetPlayerUserId', lambda a: a[0] * 7919 % 97)
def _balteams(e):
    find(e); P = team(e, 7); e.stub('CBasePlayer_SwitchTeam'); g = rules(e, m_iMapHasVIPSafetyZone=e.r.choice([1, 2]), m_iNumCT=e.r.randrange(14), m_iNumTerrorist=e.r.randrange(14), m_bGameStarted=B(e)); uid(e)
    if P: e.set(g, RULES, m_pVIP=e.r.choice(P))
    return [g]
def mapents(e):
    for c in 'func_bomb_target info_bomb_target func_hostage_rescue func_buyzone func_escapezone func_vip_safetyzone'.split():
        if B(e): o = e.ent(classname=c); e.wi(e.edict(o) + 0x7C, o * B(e, .9))
def _cond(e): find(e); mapents(e); return [rules(e)]
def _restart(e):
    find(e); bots(e); client(e, .1); cvars(e); _stubsend(e); mapents(e); uid(e); c = e.r.choice; P = team(e, 6, dormant=.15)
    for n in ('CBasePlayer_Reset', 'ClearBodyQue', 'CHostage_RePosition', 'CBasePlayer_AddAccount', 'CBasePlayer_DropPlayerItem', 'CBasePlayer_RoundRespawn', 'CBasePlayer_SwitchTeam', 'CHalfLifeMultiplay_PickNextVIP'): e.stub(n)
    e.stub('Xbox_GetMapPath', e.cstr('de_dust'))
    for p in P: e.wi(p + 4, e.pev(p) * B(e, .97)) if 0 else None
    if B(e, .7): o = e.ent('CMapInfo', classname='info_map_parameters'); e.set(o, 'CMapInfo', m_iBuyingStatus=e.r.randrange(5), m_flBombRadius=e.r.uniform(100, 900))
    vt = e.vtable('CBaseEntity', 64)
    for i in range(c([0, 0, 1, 4, 16])): e.ent(vt=vt, classname='hostage_entity', solid=c([0, 3, 3]), deadflag=c([0, 2]))
    maxcl(e, 7); e.engine('PEntityOfEntIndex', lambda a: e.edict(P[_ix(a[0]) - 1]) if 0 < _ix(a[0]) <= len(P) else 0)
    if P and B(e, .2): e.wi(e.edict(P[0]), 1)
    if P and B(e, .1): e.engine('EntOffsetOfPEntity', lambda a: 0x10)
    e.f(0x37D490, c([-1.0, 0.0, 20.0])); e.set(g := rules(e), RULES, m_bCompleteReset=B(e, .4), m_iUnBalancedRounds=c([0, 0, 1, 2]), m_bMapHasBombTarget=B(e), m_iNumEscapeRounds=c([0, 2, 3]), m_iRoundWinStatus=c([0, 1, 1, 2, 2, 3]), m_iNumConsecutiveCTLoses=c([0, 1, 2]),
          m_iNumConsecutiveTerroristLoses=c([0, 1, 2]), m_iLoserBonus=c([1400, 2900, 3000]), m_iHostagesRescued=e.r.randrange(3), m_bGameStarted=B(e, .8), m_iMapHasVIPSafetyZone=2); return [g]
def _ix(x): return x - (1 << 32) if x >> 31 else x
def _bomber(e): find(e); team(e); g = rules(e); e.virtual(g, RULES, 'IsMultiplayer', B(e, .9)); return []
def _bomb(e):
    find(e)
    for i in range(e.r.randrange(4)): o = e.ent('CGrenade', classname=e.r.choice(['grenade', 'grenade', 'weapon_c4'])); e.set(o, 'CGrenade', m_bIsC4=B(e, .3)); e.wi(e.edict(o) + 0x7C, o)
    if B(e, .2): o = e.ent(classname='weapon_c4'); e.wi(e.edict(o) + 0x7C, 0)
    return []
def _full(e): return [rules(e, m_iSpawnPointCount_Terrorist=e.r.randrange(6), m_iSpawnPointCount_CT=e.r.randrange(6)), e.r.randrange(4)]
def _stack(e): return [rules(e, m_iLimitTeams=e.r.choice([1, 2, 20])), e.r.randrange(4), e.r.randrange(4)]
def queue(e, g, keep=.8):
    P = [e.player() for i in range(5)]
    for p in P: e.set(p, 'CBasePlayer', m_iTeam=2 if B(e, keep) else e.r.choice([0, 1, 3]))
    e.set(g, RULES, m_pVIPQueue=[p * B(e) for p in P]); return P
def _q(e): g = rules(e); queue(e, g, e.r.choice([.2, .8])); return [g]
def _addq(e):
    client(e); g = rules(e); P = queue(e, g)
    if B(e, .3): e.set(g, RULES, m_pVIPQueue=P); [e.set(p, 'CBasePlayer', m_iTeam=2) for p in P]
    p = e.player(); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([2, 2, 2, 1])); return [g, e.r.choice([p, p, P[2], P[0]])]
def _rvip(e): p = e.player(); g = rules(e, m_pVIP=p); e.set(p, 'CBasePlayer', m_bIsVIP=1, m_bNotKilled=1); e.engine('RandomLong', e.r.randrange(5)); return [g]
def _pick(e):
    find(e); g = rules(e, m_iConsecutiveVIP=e.r.choice([0, 2, 3, 4]), m_iLastPick=e.r.randrange(4), m_iNumCT=e.r.randrange(4)); P = team(e, 5, teams=(2, 2, 2, 1, 3)); e.stub('CBasePlayer_MakeVIP')
    if P and B(e, .7): e.set(g, RULES, m_pVIP=e.r.choice(P))
    if P and B(e, .4): e.set(g, RULES, m_pVIPQueue=[e.r.choice(P + [0]) for i in range(5)])
    return [g]
CASES = [case('CGameRules_GetTeamIndex', _rs, n=3), case('CGameRules_GetTeamID', _rp, n=3), case('CHalfLifeMultiplay_EndMultiplayerGame', _r, n=3), case('HostRestartMap', _hostrestart), case('CMultiplayGameMgrHelper_CanPlayerHearPlayer', _hear),
    case('Broadcast', _bc), case('GetTeam', _gt), case('EndRoundMessage', _erm), case('CHalfLifeMultiplay_ReadMultiplayCvars', _rmc), case('CHalfLifeMultiplay_CHalfLifeMultiplay', _ctor), case('CHalfLifeMultiplay_RefreshSkillData', _r, n=10),
    case('CHalfLifeMultiplay_RemoveGuns', _guns), case('CHalfLifeMultiplay_UpdateAutoBalance', _bal), case('CHalfLifeMultiplay_UpdateTeamScores', _r, n=20), case('CHalfLifeMultiplay_CleanUpMap', _clean, n=60), case('CHalfLifeMultiplay_GiveC4', _c4),
    case('TerminateRound', _term), case('CHalfLifeMultiplay_CheckWinConditions', _win, n=1200), case('CHalfLifeMultiplay_SwapAllPlayers', _swap), case('CHalfLifeMultiplay_BalanceTeams', _balteams), case('CHalfLifeMultiplay_CheckMapConditions', _cond),
    case('CHalfLifeMultiplay_RestartRound', _restart, n=400), case('IsThereABomber', _bomber), case('IsThereABomb', _bomb), case('CHalfLifeMultiplay_TeamFull', _full), case('CHalfLifeMultiplay_TeamStacked', _stack),
    case('CHalfLifeMultiplay_StackVIPQueue', _q), case('CHalfLifeMultiplay_IsVIPQueueEmpty', _q), case('CHalfLifeMultiplay_AddToVIPQueue', _addq), case('CHalfLifeMultiplay_ResetCurrentVIP', _rvip), case('CHalfLifeMultiplay_PickNextVIP', _pick)]
size(a1442A0=1715)
