from c23lib import *
from test_multiplay_c23 import _r, cvars, _stubsend, _ix, uid, _rp
G = 0x527CE8
def fcv(e, a, v): e.f(a + 12, v)
def _plrs(e): find(e); team(e); return []
def _resetall(e): find(e); team(e); [e.stub(n) for n in ('CBasePlayer_Reset', 'CBasePlayer_GiveDefaultItems', 'NetGame_SendRoundEnd')]; return []
def hmgr(e): o = e.alloc(16); e.wi(o, e.vtable('CHostageManager', 8)); e.wi(0x552B08, o)
def cvp(e, a, v): p = e.alloc(20); e.f(p + 12, v); e.wi(a, p)
def slots(e, P): e.engine('PEntityOfEntIndex', lambda a: e.edict(P[_ix(a[0]) - 1]) if 0 < _ix(a[0]) <= len(P) else 0)
def _think(e):
    find(e); bots(e); client(e, .1); cvars(e); _stubsend(e); singleplayer(e); hmgr(e); c = e.r.choice; t = now(e); P = team(e, 5, dormant=.2, m_iJoiningState=c([0, 0, 0, 3])); slots(e, P); maxcl(e, 6)
    for n, r in (('CVoiceGameMgr_UpdateMasks', 0), ('Xbox_StatsAvailable', B(e)), ('Xbox_StatsStart', 0), ('UTIL_HumansInGame', B(e, .7)), ('Xbox_GetConfigString', 0), ('Xbox_LoadMap', 0), ('NetGame_ChangeMap', 0), ('CHalfLifeMultiplay_ResetAllPlayers', 0),
                 ('CBasePlayer_Radio', 0), ('CBasePlayer_SyncRoundTimer', 0), ('Training_OnTargetSaved', 0), ('Training_OnHostagesNotRescuedInTime', 0)): e.stub(n, r, (lambda e, a, m=c([b'random', b'de_dust', b'random_x']): e.u.mem_write(a[0], m + b'\0')) if n == 'Xbox_GetConfigString' else None)
    e.stub('CHalfLifeMultiplay_GetRoundRemainingTime', float(c([-3, 0, 0, 0, 7.5]))); e.cvars['sv_clienttrace'] = c([1.0, 0.0]); e.cvars['mp_chattime'] = c([0.0, 1.0, 10.0, 120.0, 121.0])
    e.b(0x552AC8, B(e)); e.b(0x561690, B(e)); e.b(0x552AC0, B(e)); e.f(0x552AC4, c([0.0, t, t - 1, t + 1])); e.wi(0x5425D4, B(e, .15)); e.f(0x552A98, c([0.0, t - 600.0]))
    fcv(e, 0x37D484, c([-1.0, 0.0, 0.0, 10.0, 5000.0])); fcv(e, 0x37D740, c([0.0, 10.0])); fcv(e, 0x37D72C, c([0.0, 1.0])); fcv(e, 0x37D560, c([0.0, 0.0, 1.0, 5.0, 10.0, 11.0, -2.0])); fcv(e, 0x37D574, c([0.0, 1.0, 3.0])); fcv(e, 0x37D6DC, c([-2.0, 15.0])); fcv(e, 0x37D6F0, c([-2.0, 9.0]))
    cvp(e, 0x552AEC, c([5.0, 6.0])); cvp(e, 0x552AF0, c([4.0, 5.0])); cvp(e, 0x552AF4, c([75.0, 80.0]))
    for k in ('info_player_start', 'info_player_deathmatch', 'info_player_start', 'hostage_entity', 'grenade'):
        if B(e): e.ent(classname=k)
    g = rules(e, m_fRoundStartTime=c([0.0, t - 22, t - 30, t - 5]), m_flIntermissionStartTime=c([t - 10, t - 5, t - 121, t - 120]), m_iEndIntermissionButtonHit=B(e), m_iRoundTime=c([0, 300]), m_flMatchOverTime=c([-1.0, -1.0, -1.0, -1.0, t - 5, t - 6, t - 1, 0.0]),
              m_iMaxRounds=c([0, 0, 5]), m_iTotalRoundsPlayed=e.r.randrange(4, 7), m_iMaxRoundsWon=c([0, 0, 0, 8]), m_iStoredSpectValue=B(e), m_bMapHasBombTarget=B(e, .3), m_bMapHasEscapeZone=B(e, .3), m_iMapHasVIPSafetyZone=c([1, 2]), m_iRoundWinStatus=c([0, 0, 0, 1]), m_bGameStarted=B(e, .8),
              m_flRestartRoundTime=c([0.0, t, t - 1, t + 1]), m_bLevelInitialized=B(e), m_tmNextPeriodicThink=c([t, t - 1, t + 1]))
    e.w(g + 0x20, struct.pack('<d', c([0.0, .28, .29, .3]))); e.virtual(g, RULES, 'IsFreezePeriod', B(e)); return [g]
def _coop(e): e.f(e.globals + 0x18, e.r.choice([0.0, 1.0])); return [rules(e)]
def item(e, id=None, w=None):
    o = e.ent('CBasePlayerWeapon'); i = e.r.randrange(1, 31) if id is None else id; e.set(o, 'CBasePlayerWeapon', m_iId=i); e.wi(0x527D40 + 44 * i + 0x28, e.r.randrange(-3, 6) if w is None else w); e.wi(0x527D40 + 44 * i + 0x24, e.r.choice([0, 8, 0x18])); e.wi(0x527D40 + 44 * i + 0x18, e.cstr('weapon_x%d' % i))
    for v in ('CanDeploy', 'CanHolster', 'IsWeapon'): e.virtual(o, 'CBasePlayerItem', v, B(e, .75))
    return o
def _sw(e): p = e.player(); a, b = item(e, 3), item(e, 4); e.set(p, 'CBasePlayer', m_pActiveItem=a * B(e, .85), m_iAutoWepSwitch=B(e, .85)); return [rules(e), p, b]
def _best(e):
    p = e.player(); W = [item(e, i + 1) for i in range(6)]; cur = item(e, 9)
    for w in W + [cur]:
        if B(e, .8): i = e.r.randrange(6); a = p + 0x5FC + 4 * i; e.wi(w + 0xB4, e.ru(a)); e.wi(a, w)
    e.stub('CBasePlayer_SwitchWeapon', 1); return [rules(e), p, cur]
def _dead(e): e.stub('CVoiceGameMgr_ClientCommand', B(e)); return [rules(e), e.player(), e.cstr('vban')]
def _conn(e): e.stub('CVoiceGameMgr_ClientConnected'); return [rules(e), e.edict(e.player()), e.cstr('A'), e.cstr('B'), e.alloc(128)]
def _hud(e):
    P = team(e, 5, dormant=0); [e.set(e.pev(p), 'entvars_t', frags=float(e.r.randrange(-3, 9))) or e.set(p, 'CBasePlayer', m_iDeaths=e.r.randrange(9)) for p in P]; p = e.player(netname=e.string('Joe')); P.append(p); slots(e, P); maxcl(e, 6); e.stub('CBasePlayer_SetScoreboardAttributes'); e.stub('CHalfLifeMultiplay_SendMOTDToClient')
    for q in P[:-1]:
        if B(e, .1): e.wi(e.edict(q), 1)
    e.f(0x5425DC, float(B(e))); e.wi(0x5425D4, B(e)); fcv(e, 0x37D72C, 1.0); return [rules(e), p]
def _disc(e):
    find(e); P = team(e, 5); p = e.player(netname=e.string('Joe')); g = rules(e, m_pVIP=p, m_iMapVotes=[e.r.randrange(2) for i in range(5)]); e.set(p, 'CBasePlayer', m_iTeam=e.r.randrange(4), m_bHasC4=B(e), m_bHasDefuser=B(e), m_bIsVIP=B(e), m_iMapVote=e.r.choice([0, 1, 3, 5]), m_iCurrentKickVote=3, m_pObserverCorpse=e.ent() * B(e)); e.wi(e.edict(p) + 4, 9)
    for q in P: e.set(q, 'CBasePlayer', m_hObserverTarget=e.r.choice([0, e.edict(p), e.edict(p)])); e.wi(q + 0x1A4, e.r.choice([9, 9, 8])); e.set(e.pev(q), 'entvars_t', iuser1=e.r.randrange(4))
    for n in ('CBasePlayer_SetScoreboardAttributes', 'CBasePlayer_DropPlayerItem', 'NetGame_SendMapVote', 'FireTargets', 'CBasePlayer_RemoveAllItems', 'CBaseEntity_SUB_Remove', 'CBasePlayer_Observer_SetMode'): e.stub(n)
    if B(e, .1): e.wi(e.edict(p) + 0x7C, 0)
    return [g, e.edict(p) * B(e, .9)]
def _fall(e): p = e.player(); e.set(p, 'CBasePlayer', m_flFallVelocity=e.r.uniform(500, 1500)); return [rules(e), p]
def _cantake(e): g = rules(e); e.virtual(g, RULES, 'PlayerRelationship', B(e, .8)); a = e.player(); e.cvar(mp_friendlyfire=float(B(e))); return [g, a, e.r.choice([0, a, e.ent()])]
def _pthink(e):
    g = rules(e); e.wi(0x5425D4, B(e)); p = e.player(button=5); w = item(e, 3); e.virtual(w, 'CBasePlayerItem', 'GetWeaponPtr', w); e.set(w, 'CBasePlayerWeapon', m_iWeaponState=e.r.choice([0, 0x20, 0x21, 0xDF])); e.virtual(g, RULES, 'IsFreezePeriod', B(e)); e.stub('ShowVGUIMenu'); fcv(e, 0x37D72C, float(B(e)))
    e.set(p, 'CBasePlayer', m_afButtonPressed=e.r.choice([0, 1, 2, 4, 0x20, 0x800, 0x10, 0x400]), m_afButtonReleased=9, m_bCanShoot=B(e), m_pActiveItem=w * B(e, .8), m_iMenu=e.r.randrange(4), m_iJoiningState=e.r.choice([0, 3, 3])); return [g, p]
def _pspawn(e):
    find(e); p = e.player(weapons=5); e.set(p, 'CBasePlayer', m_bJustConnected=B(e, .1), m_bNotKilled=B(e), m_bIsVIP=B(e))
    for i in range(e.r.choice([0, 0, 1, 2])): e.ent(classname='game_player_equip')
    e.stub('CBasePlayer_GiveDefaultItems'); e.stub('CBasePlayer_SetPlayerModel'); return [rules(e), p]
def _canre(e):
    p = e.player(); e.set(p, 'CBasePlayer', m_iNumSpawns=e.r.choice([-1, 0, 0, 0, 1]), m_iMenu=e.r.choice([0, 3])); t = now(e); e.stub('CountTeamPlayers', lambda a: [0, e.nt, e.nc][a[0]]); e.nt, e.nc = e.r.choice([0, 1, 3]), e.r.choice([0, 1, 3]); e.stub('UTIL_ScreenFade'); fcv(e, 0x37D704, float(B(e)))
    return [rules(e, m_bGameStarted=B(e, .85), m_fRoundStartTime=t - e.r.choice([5, 20, 21])), p]
def _cached(e, a): p = e.alloc(20); e.f(p + 12, float(B(e))); e.wi(a, e.r.choice([0, p])); e.engine('CVarGetPointer', e.r.choice([0, p])); return [rules(e)]
def _killed(e):
    c = e.r.choice; client(e, .1); v = e.player(netname=e.string('Vic'), frags=3.0); k = e.player(netname=e.string('Kil'), frags=5.0); w = e.ent(classname='func_vehicle'); inf = e.ent(classname='grenade'); e.set(w, 'CFuncVehicle', m_pDriver=k * B(e, .7))
    for p in (v, k):
        e.set(p, 'CBasePlayer', m_iTeam=c([1, 2]), m_bIsVIP=B(e, .4), m_iTeamKills=c([0, 1, 2, 2, 3]), m_flDisplayHistory=c([0, 0x400, 0x800, 0]), m_bShowHints=B(e, .8), m_iHintCount=c([0, 7, 8]), m_iHintTail=e.r.randrange(8), m_afPhysicsFlags=7, m_iDeaths=2, m_bEscaped=1); e.virtual(p, 'CBaseEntity', 'IsPlayer', B(e, .95)); e.virtual(p, 'CBaseEntity', 'Classify', 2 if B(e, .95) else 0)
        e.virtual(p, 'CBasePlayer', 'IsBot', B(e, .3)); e.virtual(p, 'CBaseEntity', 'IsAlive', B(e, .8))
    e.virtual(w, 'CBaseEntity', 'Classify', c([14, 14, 0])); g = rules(e); e.virtual(g, RULES, 'IPointsForKill', c([1, 0, 2])); [e.stub(n) for n in ('GameSession_SetPlayer', 'GameSession_SendPlayerState', 'CBasePlayer_AddAccount', 'FireTargets')]; e.cvar(mp_tkpunish=float(B(e, .8)))
    if B(e, .2): e.engine('GetPlayerUserId', 0xFFFFFFFF)
    K = c([k, k, k, k, v, w, w]); e.engine('PEntityOfEntOffset', 0)
    if B(e, .1): K = e.ent(); e.wi(e.edict(K) + 0x7C, 0)
    return [g, v, e.pev(K), e.pev(c([K, inf]))]
def _notice(e):
    c = e.r.choice; g = rules(e); v = e.player(netname=e.string('Vic')); k = e.player(netname=e.string('Kil')); w = item(e, 5); e.wi(0x527D40 + 44 * 5 + 0x18, e.cstr(c(['weapon_ak47', 'egon', 'gauss', 'knife']))); inf = e.ent(classname=c(['weapon_c4', 'monster_x', 'func_door', 'grenade', 'worldspawn', 'egon'])); e.engine('PEntityOfEntOffset', 0)
    for p in (v, k): e.set(p, 'CBasePlayer', m_iTeam=e.r.randrange(4), m_bHeadshotKilled=B(e), m_pActiveItem=w * B(e, .85))
    e.b(0x552A9C, B(e)); K = c([k, k, v, inf]); I = c([K, inf, inf])
    return [g, v, e.pev(K), e.pev(I) * (B(e, .85) if K != inf else 1)]
def _w(e, *f): return lambda e: [rules(e), e.ent('CBasePlayerItem', spawnflags=e.r.choice([0, 1, 1 << 30, 5 | 1 << 30]), origin=vec(e))]
def _spot(e): return [rules(e), e.alloc(12), e.ent(origin=vec(e))]
def _try(e): w = item(e, e.r.choice([0, 4, 5])); e.wi(e.globals + 0x94, 900); e.engine('NumberOfEntities', e.r.choice([799, 800, 801])); return [rules(e), w * B(e, .9)]
def _hpi(e): e.stub('CGameRules_CanHavePlayerItem', B(e)); return [rules(e), e.player(), e.ent()]
def _pss(e): s = e.ent(target=e.r.choice([0, e.string('t1')])); e.stub('CGameRules_GetPlayerSpawnSpot', e.edict(s)); e.stub('FireTargets'); g = rules(e); e.virtual(g, RULES, 'IsMultiplayer', B(e)); return [g, e.player()]
def _rel(e):
    a, b = e.player(), e.player(); [e.set(x, 'CBasePlayer', m_iTeam=e.r.choice([1, 2])) for x in (a, b)]; e.virtual(b, 'CBaseEntity', 'IsPlayer', B(e, .8)); return [rules(e), a * B(e, .9), b * B(e, .9)]
def _amon(e): e.cvar(mp_allowmonsters=float(B(e))); return [rules(e)]
def _inter(e): e.wi(0x5425D4, B(e, .2)); g = rules(e); e.wi(G_GAMERULES, g * B(e, .9)); e.cvar(mp_chattime=e.r.choice([0.0, 1.0, 10.0, 120.0, 121.0])); fcv(e, 0x37D740, e.r.choice([10.0, 12.75])); return [g]
def libc(e): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(a[0])); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def ring(e, a, n, off=0):
    it = [e.alloc(0x42C) for i in range(n)]
    for i, x in enumerate(it): e.wi(x, it[(i + 1) % n]); e.w(x + 4, b'map%d\0' % i); e.wi(x + 0x24, e.r.choice([0, 0, 2, 5]), e.r.choice([0, 0, 2, 5])); e.w(x + 0x2C, e.r.choice([b'\0', b'\\mp_x\\1\\y\\\0', b'\\a\\1\\b\\two\0', b'zz\\3\0']))
    e.wi(a, it[0] if n else 0, it[off % n] if n else 0); return it
def _dmc(e): libc(e); a = e.alloc(8); ring(e, a, e.r.randrange(4)); return [a]
def _com(e): return [e.r.choice([0, 1, 1, 1, 1, 1, 1]) and e.cstr(e.r.choice(['', '  ', 'abc def', ' \t\nabc,def', '"quoted str" x', '"open', '// c\nfoo', '// c', '/x y', '{a}', ')', '(z', "'q'", ',', 'ab{c', '//\n//\n"q"', 'a\xe9b', '\xe9b', '/', '"\xe9"']))]
def _reload(e): libc(e); return [e.alloc(8)]
def _cnt(e): P = team(e, 5); slots(e, P); [e.wi(e.edict(q), B(e, .2)) or (B(e, .2) and e.wi(e.edict(q) + 0x7C, 0)) for q in P]; maxcl(e, e.r.randrange(7)); return []
def _ecs(e): b = e.alloc(200); e.w(b, e.r.choice([b'\0', b'old\n\0'])); return [e.cstr(e.r.choice(['\\k\\v\\k2\\v2', 'k\\v', '', '\\', 'abc', '\\k\\', '\\k\\\\j\\w', '\\k\\v\\tail'])), b]
def _count(e): libc(e); e.cvars['mapcyclefile'] = 'mapcycle.txt'; return []
def _disp(e): libc(e); client(e, .1); e.cvars['mapcyclefile'] = 'mapcycle.txt'; return [rules(e, m_iMapVotes=[e.r.randrange(3) for i in range(21)]), e.player() * B(e, .7), e.r.choice([0, 0, 1, 5, 21, 22])]
def _vote(e):
    find(e); client(e, .1); P = team(e, 6, m_iMapVote=e.r.choice([0, 2, 2, 3])); p = e.player(); e.set(p, 'CBasePlayer', m_iMapVote=e.r.choice([0, 1, 3]), m_iTeam=1); fcv(e, 0x37D628, e.r.choice([1.5, 1.0, .66, .35, .2])); e.stub('CHalfLifeMultiplay_DisplayMaps'); e.stub('NetGame_SendMapVote'); return [rules(e, m_iMapVotes=[e.r.randrange(2) for i in range(5)]), p, 2]
def _chg(e):
    libc(e); n = e.r.choice([1, 1, 2, 4, 4]); ring(e, 0x5CC438, n, e.r.randrange(4)); e.cvars['mapcyclefile'] = 'mapcycle.txt'; e.w(0x5CC440, b'mapcycle.txt\0' if B(e, .9) else b'other\0'); e.set(e.globals, 'globalvars_t', mapname=e.string('de_cur')); e.engine('IsMapValid', B(e, .8)); P = team(e, 5); slots(e, P); maxcl(e, 6); return [rules(e)]
def _motd(e):
    n = e.r.choice([0, 10, 59, 60, 61, 130, 1535, 1536, 1537, 2000]); e.cvars.update(motdfile='motd.txt', hostname='box'); f = e.alloc(2100); e.w(f, bytes(65 + i % 26 for i in range(n)) + b'\0'); e.engine('LoadFileForMe', f * B(e, .9)); return [e.edict(e.player())]
def _uic(e): e.stub('CBasePlayer_SetPlayerModel'); e.stub('CBasePlayer_SetPrefsFromUserinfo'); return [rules(e), e.player(), e.cstr('\\name\\x')]
M = 'CHalfLifeMultiplay_'
CASES = [case(M + 'ResetAllMapVotes', _plrs, n=50), case(M + 'ResetAllPlayers', _resetall), case(M + 'Think', _think, n=1500), case(M + 'IsCoOp', _coop, n=5), case(M + 'FShouldSwitchWeapon', _sw), case(M + 'GetNextBestWeapon', _best), case(M + 'ClientCommand_DeadOrAlive', _dead, n=20),
    case(M + 'ClientConnected', _conn, n=5), case(M + 'UpdateGameMode', _rp, n=5), case(M + 'InitHUD', _hud), case(M + 'ClientDisconnected', _disc), case(M + 'FlPlayerFallDamage', _fall), case(M + 'FPlayerCanTakeDamage', _cantake), case(M + 'PlayerThink', _pthink), case(M + 'PlayerSpawn', _pspawn),
    case(M + 'FPlayerCanRespawn', _canre), case(M + 'FlPlayerSpawnTime', _rp, n=3), case(M + 'AllowAutoTargetCrosshair', lambda e: _cached(e, 0x5BDA54), n=40), case(M + 'PlayerKilled', _killed, n=600), case(M + 'DeathNotice', _notice, n=400),
    case(M + 'FlWeaponRespawnTime', _w(0), n=5), case(M + 'FlWeaponTryRespawn', _try), case(M + 'VecWeaponRespawnSpot', _spot, n=5), case(M + 'WeaponShouldRespawn', _w(0), n=20), case(M + 'CanHavePlayerItem', _hpi, n=9), case(M + 'CanHaveItem', _hpi, n=3), case(M + 'ItemShouldRespawn', _w(0), n=20), case(M + 'FlItemRespawnTime', _w(0), n=5),
    case(M + 'IsAllowedToSpawn', _w(0), n=3), case(M + 'AmmoShouldRespawn', _w(0), n=20), case(M + 'FlHealthChargerRechargeTime', _r, n=2), case(M + 'FlHEVChargerRechargeTime', _r, n=2), case(M + 'DeadPlayerWeapons', _rp, n=2), case(M + 'DeadPlayerAmmo', _rp, n=2), case(M + 'GetPlayerSpawnSpot', _pss), case(M + 'PlayerRelationship', _rel),
    case(M + 'FAllowFlashlight', lambda e: _cached(e, 0x5BDA50), n=40), case(M + 'FAllowMonsters', _amon, n=10), case(M + 'GoToIntermission', _inter), case('DestroyMapCycle', _dmc, n=30), case('COM_Parse', _com, n=300), case('ReloadMapCycleFile', _reload, n=2), case('CountPlayers', _cnt), case('ExtractCommandString', _ecs, n=60),
    case('GetMapCount', _count, n=2), case(M + 'DisplayMaps', _disp, n=60), case(M + 'ProcessMapVote', _vote), case(M + 'ChangeLevel', _chg, n=300), case(M + 'SendMOTDToClient', _motd, n=60), case(M + 'ClientUserInfoChanged', _uic, n=5)]
size(a148780=25, a148F50=174, a149C50=8, a149130=0x149740 - 0x149130 - 14)
