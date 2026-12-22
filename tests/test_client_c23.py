from c23lib import *
from test_multiplay_c23 import uid, _ix, cvars
from test_multiplay2_c23 import fcv, item, slots, hmgr
def _gcp(e):
    o = e.ent(); e.wi(e.edict(o) + 0x7C, e.r.choice([0, 0, o])); e.engine('PvAllocEntPrivateData', e.alloc(0x200)); e.engine('CreateEntity', e.edict(o)); return [e.r.choice([0, e.pev(o), e.pev(o)])]
def args(e, *a, p=.5):
    u = B(e, p); e.b(0x552B2C, u); a = list(a)[:4]
    if u: e.wi(0x552B1C, *([e.cstr(x) for x in a] + [0] * (4 - len(a))))
    e.engine('Cmd_Argc', len(a)); al = [e.cstr(x) for x in a]; e.engine('Cmd_Argv', lambda q: al[q[0]] if q[0] < len(al) else e.late('es', '')); e.engine('Cmd_Args', e.cstr(' '.join(a[1:])))
def _argc(e): args(e, *['a', 'b', 'c', 'd'][:e.r.randrange(5)]); return []
def _argv(e): args(e, 'a', 'b', 'c', 'd'); return [e.r.randrange(4)]
NET = ('GameSession_SetPlayer', 'GameSession_SendPlayerState', 'GameSession_PlayerSpawned')
def st(e, *n): [e.stub(x) for x in n]
def _tcu(e): st(e, 'CBasePlayer_SetScoreboardAttributes', *NET); p = e.player(deadflag=2); e.set(p, 'CBasePlayer', m_iTeam=e.r.randrange(4)); return [p, e.r.choice([-1, -1, 0, 1, 2, 3])]
def _blink(e): return [e.player(), 2]
def _cc(e): rules(e); return [e.edict(e.player()), e.cstr('n'), e.cstr('a'), e.alloc(128)]
def _cd(e):
    client(e); hmgr(e); bots(e); rules(e); e.wi(0x5425D4, B(e, .1)); s = e.alloc(0x20); e.randomize(s, 8); e.stub('CSoundEnt_SoundPointerForIndex', s * B(e, .8)); p = e.player(netname=e.string('Joe'), origin=vec(e), solid=3); e.wi(e.edict(p) + 0x7C, p * B(e, .8)); return [e.edict(p)]
def _resp(e):
    e.f(e.globals + 0x14, float(B(e)), float(B(e))); e.f(e.globals + 0x18, float(B(e))); p = e.player(deadflag=e.r.choice([-1, 0, 1])); e.stub('CopyToBodyQue'); return [e.pev(p), B(e)]
def _kill(e): p = e.player(iuser1=e.r.choice([0, 0, 0, 2])); t = now(e); e.set(p, 'CBasePlayer', m_iJoiningState=e.r.choice([0, 0, 0, 3]), m_fNextSuicideTime=t + e.r.choice([0, -1, -1, 1])); rules(e, m_pVIP=p * B(e)); return [e.edict(p)]
def _sm(e): return [e.player(), 0x3FF, -1, B(e), e.cstr('#Menu')]
def _vm(e): p = e.player(); e.b(p + 0x8B0, e.r.choice([0, 1, 1, 2])); return [p, 0x3FF, 26, e.cstr('#Buy')]
def _lp(e): find(e); client(e); p = e.player(netname=e.string('Me')); team(e, 5); return [p]
def _ctp(e): find(e); team(e, 6); return [e.r.randrange(4), e.r.choice([0, 1])]
def _kick(e):
    find(e); client(e, .1); fcv(e, 0x37D754, e.r.choice([-0.5, 0.0, .66, 1.0, 1.5])); v = e.player(netname=e.string('V')); e.set(v, 'CBasePlayer', m_iTeam=1, m_iCurrentKickVote=5); P = team(e, 7, teams=(1, 1, 1, 2, 0), dormant=.05)
    for p in P: e.set(p, 'CBasePlayer', m_iCurrentKickVote=e.r.choice([5, 5, 5, 6])); e.virtual(p, 'CBasePlayer', 'IsBot', B(e, .1))
    return [v * B(e, .95), e.player(netname=e.string('K')) * B(e, .95)]
def _sdt(e): find(e); team(e, 5); rules(e, m_iSpawnPointCount_Terrorist=e.r.randrange(5), m_iSpawnPointCount_CT=e.r.randrange(5), m_iNumCTWins=e.r.randrange(2), m_iNumTerroristWins=e.r.randrange(2)); return []
MONEY = (700.0, 799.5, 800.0, 5000.0, 16000.0, 16001.0)
def _csm(e): fcv(e, 0x37D650, e.r.choice(MONEY)); return []
def _put(e):
    find(e); client(e, .1); fcv(e, 0x37D650, e.r.choice(MONEY)); p = e.player(netname=e.r.choice([0, e.string('A%B%'), e.string('Joe')]), flags=8); e.randomize(p + 0x180, 0x1A0); g = rules(e, m_bMapHasCameras=e.r.randrange(3)); e.virtual(g, RULES, 'IsMultiplayer', B(e, .9)); e.stub('CBasePlayer_SetPrefsFromUserinfo'); e.f(0x552EC8, 0, 0, 0); e.f(e.globals + 0x28, *vec(e, 1))
    if B(e): e.ent(classname='trigger_camera', target=e.string('t') * B(e, .8), origin=vec(e))
    if B(e, .7): e.ent(targetname=e.string('t'), origin=vec(e))
    return [e.edict(p)]
def _say(e):
    find(e); client(e, 0); c = e.r.choice; w = c([['say', 'hello world'], ['say_team', '"go 100%"'], ['say', '"x"'], ['say'], ['foo'], ['foo', 'bar', 'baz'], ['say', '   '], ['say', 'q' * 200], ['say', '\x01\x02'], [], ['say', '""'], ['say', ' a']]); args(e, *w, p=.3)
    p = e.player(netname=e.string(c(['Joe', 'J' * 20])), deadflag=c([0, 1])); t = now(e); tm = c([1, 2, 3, 0]); ev = c([0, 1, 1]) if tm else 0; e.set(p, 'CBasePlayer', m_iTeam=tm, m_flLastTalk=c([0.0, t - .5, t - 1, t - 1])); P = team(e, 4)
    for q in P: e.virtual(q, 'CBaseEntity', 'IsNetClient', B(e, .8))
    e.f(e.globals + 0x14, float(B(e, .8))); rules(e); e.stub('CVoiceGameMgr_PlayerHasBlockedPlayer', B(e, .3)); e.cvar(mp_logmessages=float(B(e, .8))); e.r.shuffle(e.ents); return [e.edict(p), ev]
def gun(e, id): w = e.ent('CBasePlayerItem', classname='weapon_x%d' % id); e.set(w, 'CBasePlayerItem', m_iId=id); return w
def _drop(e): p = e.player(); e.wi(p + 0x600, gun(e, 3) * B(e), gun(e, 4) * B(e)); st(e, 'CBasePlayer_DropPlayerItem'); return [p]
def _cbm(e): client(e); e.stub('CBasePlayer_CanBuyMoreWeapons', B(e)); return [e.player()]
PRICES = (200, 300, 350, 400, 500, 600, 650, 750, 1000, 1250, 1400, 1500, 1700, 2000, 2200, 2250, 2350, 2500, 2750, 3000, 3100, 3500, 4200, 4750, 5000, 5750)
def buyer(e):
    client(e, .1); p = e.player(armorvalue=e.r.choice([0.0, 50.0, 99.0, 100.0]), weapons=e.r.choice([0, 0, 0, 4])); e.wi(p + 0x600, gun(e, 3) * B(e), gun(e, e.r.choice([4, 4, 4, 10])) * B(e)); rules(e, m_iMapHasVIPSafetyZone=e.r.choice([1, 2]), m_bMapHasBombTarget=B(e, .8)); e.stub('CBasePlayer_CanBuyMoreWeapons', B(e, .95)); e.stub('CBasePlayer_CanPlayerBuy', B(e, .95)); e.stub('CBasePlayer_HasShieldFn', B(e, .1))
    e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 2]), m_iAccount=e.r.choice(PRICES) - B(e, .3) if B(e) else e.r.choice([16000, 16000, 100]), m_signals=[0, e.r.choice([1, 1, 1, 1, 1, 3, 2])], m_iKevlar=e.r.randrange(3), m_bHasDefuser=B(e, .2), m_bHasNightVision=B(e, .2), m_flDisplayHistory=e.r.choice([0, 0x100000]), m_bShowHints=B(e, .8), m_iHintCount=e.r.choice([0, 7, 8]), m_iHintTail=e.r.randrange(8))
    e.b(0x552BA8, B(e)); e.virtual(p, 'CBaseEntity', 'IsAlive', 1); st(e, 'CBasePlayer_DropPlayerItem', 'CBasePlayer_GiveNamedItem', 'CBasePlayer_AddAccount', 'CBasePlayer_CountWeaponPurchase', 'EMIT_SOUND_DYN'); e.stub('CBasePlayer_GetAmmoIndex', 11); e.stub('CBasePlayer_AmmoInventory', e.r.randrange(-1, 4)); return p
def buy(n): return lambda e: [buyer(e), e.r.randrange(0, n + 2)]
def chooser(e):
    find(e); client(e, .1); c = e.r.choice; p = e.player(netname=e.r.choice([0, e.string('Joe'), e.string('Joe')]), body=1, deadflag=c([0, 0, 2]), flags=c([8, 0x100008])); g = rules(e, m_iMapHasVIPSafetyZone=c([0, 1, 1, 2]), m_pVIP=p * B(e, .3), m_iSpawnPointCount_Terrorist=c([5, 5, 1]), m_iSpawnPointCount_CT=c([5, 5, 1]), m_iLimitTeams=c([2, 20]), m_iTotalRoundsPlayed=3)
    e.set(p, 'CBasePlayer', m_iTeam=c([0, 1, 2, 2, 3]), m_iJoiningState=c([0, 0, 1, 4]), m_bIsVIP=B(e, .2), m_iLastTeamChangeRound=c([-1, -1, 2, 3]), m_iAccount=700); e.virtual(p, 'CBasePlayer', 'IsBot', B(e, .2))
    if B(e): e.ent(classname='func_vip_safetyzone')
    st(e, 'CBasePlayer_MakeVIP', 'CBasePlayer_SetScoreboardAttributes', 'CBasePlayer_RemoveAllItems', 'CBasePlayer_StartObserver', 'ClientKill', *NET); e.f(0x552EC8, 0, 0, 0); return p, g
def _app(e): p, g = chooser(e); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 2])); return [p, e.r.randrange(0, 8)]
def _team(e):
    from test_multiplay_c23 import queue
    p, g = chooser(e); fcv(e, 0x37D650, e.r.choice(MONEY)); fcv(e, 0x37D72C, float(B(e, .8))); fcv(e, 0x37C0A8, float(B(e))); e.stub('UTIL_KickBotFromTeam', B(e)); e.virtual(g, RULES, 'IsFreezePeriod', B(e)); e.virtual(g, RULES, 'GetPlayerSpawnSpot', e.edict(e.ent(origin=vec(e), angles=vec(e, 90))))
    if B(e, .6): e.set(g, RULES, m_iNumCT=2, m_iNumTerrorist=2)
    if B(e, .4): queue(e, g)
    team(e, 3); return [p, e.r.choice([1, 1, 2, 2, 3, 5, 5, 6, 6, 6, 4, 0])]
def radio(n):
    def f(e): bots(e); p = e.player(); e.set(p, 'CBasePlayer', m_flRadioTime=now(e) + e.r.choice([-2.0, -2.0, -1.0, 0.0, 1.0]), m_iRadioMessages=e.r.choice([0, 1, 60])); e.stub('CBasePlayer_Radio'); return [p, e.r.randrange(0, n + 2)]
    return f
CASES = [case('GetClassPtr_CWeaponBox', _gcp, n=60), case('GetClassPtr_CArmoury', _gcp, n=60), case('CMD_ARGC_', _argc, n=60), case('CMD_ARGV_', _argv, n=30), case('TeamChangeUpdate', _tcu), case('BlinkAccount', _blink, n=3), case('ClientConnect', _cc, n=5), case('ClientDisconnect', _cd), case('respawn', _resp),
    case('ClientKill', _kill), case('ShowMenu', _sm, n=5), case('ShowVGUIMenu', _vm, n=40), case('ListPlayers', _lp), case('CountTeamPlayers', _ctp), case('ProcessKickVote', _kick, n=300), case('SelectDefaultTeam', _sdt, n=300), case('CheckStartMoney', _csm, n=40), case('ClientPutInServer', _put), case('Host_Say', _say, n=600),
    case('DropSecondary', _drop, n=20), case('DropPrimary', _drop, n=20), case('CanBuyMoreWeapons', _cbm, n=30), case('BuyPistol', buy(6), n=600), case('BuyShotgun', buy(2), n=300), case('BuySubMachineGun', buy(5), n=600), case('BuyRifle', buy(6), n=900), case('BuyMachineGun', buy(1), n=200), case('BuyItem', buy(8), n=900),
    case('HandleMenu_ChooseAppearance', _app, n=300), case('HandleMenu_ChooseTeam', _team, n=1500), case('Radio1', radio(6)), case('Radio2', radio(6)), case('Radio3', radio(9), n=300)]
