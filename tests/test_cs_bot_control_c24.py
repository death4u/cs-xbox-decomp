from botlib_c24 import *
from test_nav_area_c24 import mesh
M = 'CCSBotManager_'
def rules(e, **kw):
    g = e.alloc(0x200); e.wu(g, e.vtable('CHalfLifeMultiplay', 80)); e.wu(0x552ADC, g); e.virtual(g, 'CHalfLifeMultiplay', 'IsMultiplayer', flip(e, 0.8) * 1)
    e.set(g, 'CHalfLifeMultiplay', m_iNumTerrorist=e.r.choice([1, 2, 3]), m_iNumCT=e.r.choice([1, 2, 3]), m_iSpawnPointCount_Terrorist=e.r.choice([2, 3, 20, 20]), m_iSpawnPointCount_CT=e.r.choice([2, 3, 20, 20]), m_iNumCTWins=e.r.randrange(2), m_iNumTerroristWins=e.r.randrange(2), m_iLimitTeams=e.r.choice([0, 1, 2])); return g
def mgr(e): csbot(e); return e.ru(0x552A8C)
def find(e, E):
    """FindEntityByString: the edicts of the list one after the other"""
    L = [e.edict(x) for x in E]; e.engine('FindEntityByString', lambda a: 0 if not L else L[0] if not a[0] else (L + [0])[L.index(a[0]) + 1] if a[0] in L else 0)
def _ctor(e): a = e.alloc(0x2D0); e.randomize(a, 0x2D0 // 4); e.stub('StdList_BuyHead', 0x1234); return [a]
def _restart(e): m = mgr(e); e.stub('CBotManager_DestroyAllGrenades'); e.engine('CVarGetFloat', 6.0); return [m]
def _activate(e): m = mgr(e); e.stub('DestroyNavigationMap'); e.virtual(m, 'CBotManager', 'RestartRound'); e.virtual(m, 'CBotManager', 'AddServerCommands'); return [m]
def _cmds(e): m = mgr(e); e.b(0x3A4CA0, flip(e) * 1); e.virtual(m, 'CBotManager', 'AddServerCommand'); return [m]
def crowd(e):
    n = e.r.randint(1, 5); L = []; mgr(e); L.append(e.ents[0])
    for i in range(n): L.append(player(e, name=e.r.choice(['', 'Bob', 'bob', 'Al', 'Zed'])))
    for p in L: e.set(e.pev(p), 'entvars_t', flags=e.r.choice([0x2008, 0x2008, 8, 0x80000000])); e.virtual(p, 'CBaseEntity', 'TakeDamage', 1); e.virtual(p, 'CBasePlayer', 'IsBot', flip(e, 0.7) * 1); e.virtual(p, 'CBaseEntity', 'IsPlayer', flip(e, 0.9) * 1)
    if flip(e, 0.2): e.wi(e.edict(e.r.choice(L)), 1)
    e.wi(e.globals + 0x90, e.r.choice([n + 1, n + 3])); return L
def _frame(e): crowd(e); e.stub('MonitorBotCVars'); e.stub('CBot_BotThink'); return [e.ru(0x552A8C)]
def _disc(e): crowd(e); e.engine('FreeEntPrivateData'); return [e.ru(0x552A8C), e.edict(e.r.choice(e.ents))]
def _dump(e):
    crowd(e); [e.set(e.pev(x), 'entvars_t', classname=e.string(e.r.choice(['player', 'func_x']))) for x in e.ents if flip(e, 0.9)]; e.wi(e.globals + 0x94, e.r.choice([1, 3, len(e.ents) + 3])); return []
COMMANDS = 'bot_about bot_add bot_add_t bot_add_ct bot_kill bot_kick bot_knives_only bot_pistols_only bot_snipers_only bot_all_weapons entity_dump bot_nav_delete bot_nav_split bot_nav_merge bot_nav_mark bot_nav_begin_area bot_nav_end_area bot_nav_connect bot_nav_disconnect bot_nav_splice bot_nav_crouch bot_nav_jump bot_nav_precise bot_nav_no_jump bot_nav_analyze bot_nav_save bot_nav_load bot_goto_mark nothing'.split()
def args(e, *names):
    a = [e.cstr('cmd')] + [e.cstr(x) for x in names]; e.engine('Cmd_Argc', len(a)); e.engine('Cmd_Argv', lambda x: a[x[0]] if 0 <= x[0] < len(a) else a[0])
def _command(e):
    L = crowd(e); args(e, *([e.r.choice(['Bob', 'BOB', 'all', 'All', 'x'])] if flip(e, 0.8) else [])); e.f(0x37BF9C, e.r.choice([3.0, -1.0])); e.engine('CVarSetFloat'); e.engine('ServerCommand'); find(e, e.r.sample(L, e.r.randrange(0, len(L) + 1)))
    e.stub('BotAddCommand', 1); e.stub('PrintAllEntities'); e.stub(M + 'DetermineMapScenario'); e.stub('CCSBot_MoveTo'); e.stub('CBotManager_GetNavMapFilename', e.cstr('maps\\x.nav')); e.wu(0x552B5C, navarea(e) if flip(e, 0.9) else 0); return [e.ru(0x552A8C), e.cstr(e.r.choice(COMMANDS + ['bot_kill'] * 6 + ['bot_kick'] * 6 + ['bot_goto_mark'] * 8))]
def _client(e): crowd(e); return [e.ru(0x552A8C), e.r.choice([0, e.ents[1]]), e.cstr('x')]
def _taken(e): L = crowd(e); find(e, L); return [e.cstr(e.r.choice(['Bob', 'Zed', 'x']))]
def _name(e): mgr(e); p = e.r.choice([0.0, 0.7, 1.0]); e.stub('UTIL_IsNameTaken', lambda a: int(e.rs.random() < p)); e.stub('GetDifficultyLevel', e.r.randrange(4)); e.wu(0x37BFBC, e.r.choice([0, e.cstr(''), e.cstr('Bot')])); return [e.r.randrange(4)]
def _add(e): mgr(e); e.b(0x552B10, flip(e, 0.1) * 1); args(e, *([e.r.choice(['Bob', 'zed', '!', '-', '?', '7', 'Z'])] if flip(e, 0.8) else [])); e.stub('GetRandomBotName', e.cstr('Joe')); e.stub('AddBot', flip(e) * 1); e.engine('CVarSetFloat'); return [e.r.randrange(3)]
def _quota(e):
    mgr(e); rules(e); e.b(0x552B10, flip(e, 0.05) * 1); [e.f(a, e.r.choice(v)) for a, v in ((0x37772C, [0.0, 1.0]), (0x37BF9C, [0.0, 2.0, 5.9, 40.0]), (0x37BFB0, [0.0, 0.0, 1.0]), (0x37C0A0, [0.0, 1.0]), (0x37C0B4, [0.0, 1.0]))]; e.wi(e.globals + 0x90, e.r.choice([4, 32]))
    h = e.r.choice([0, 1, 2]); e.stub('UTIL_HumansInGame', h); e.stub('UTIL_BotsInGame', e.r.choice([0, 1, 2, 3, 30])); e.stub('UTIL_KickBotFromTeam', lambda a: int(e.rs.random() < 0.3)); e.stub('AddBot', 1); e.stub('GetRandomBotName', e.cstr('Joe')); return []
def _monitor(e): e.stub('Xbox_Error'); e.stub('DrawDanger'); e.stub('MaintainBotQuota'); e.f(0x37BF24, e.r.choice([0.0, 1.0])); e.f(0x37BF10, e.r.choice([0.0, 1.0])); e.f(0x552B18, now(e) + e.r.choice([-1, 0, 1])); return []
def _scenario(e):
    L = mesh(e, 3, 3); m = mgr(e); e.wu(0x56237C, L[0], L[0] + 0x238 * len(L)); e.b(0x552B12, flip(e, 0.05) * 1); e.set(e.globals, 'globalvars_t', mapname=e.string('de_dust')); e.stub('LoadNavigationMap', flip(e, 0.05) * 2); e.stub('BuildLadders'); z = ['func_bomb_target', 'info_bomb_target', 'func_hostage_rescue', 'info_hostage_rescue', 'func_vip_safetyzone', 'x']
    for _ in range(e.r.choice([0, 1, 2, 5, 7])): p = vec(e, 300); e.ent(classname=e.r.choice(z), origin=p, absmin=[x - uni(e, 0, 200) for x in p], absmax=[x + uni(e, 0, 200) for x in p])
    w = e.ent(classname=e.r.choice(['worldspawn', 'info_bomb_target'])); e.engine('PEntityOfEntOffset', e.r.choice([0, e.edict(w)])); e.wi(e.globals + 0x94, e.r.choice([1, 5, len(e.ents) + 3])); return [m]
def _bot(e):
    mgr(e); rules(e); e.wu(0x37C084, e.cstr(e.r.choice(['any', 'T', 'CT', 'ct']))); b = e.ents[0]; e.set(e.pev(b), 'entvars_t', netname=e.string('Joe')); e.stub('SelectDefaultTeam', e.r.randrange(3)); e.stub('CreateBot', b if flip(e, 0.9) else 0); e.stub('ClientPutInServer'); e.engine('IndexOfEdict', 3); e.engine('GetInfoKeyBuffer', 0x4444); e.engine('SetClientKeyValue')
    e.stub('HandleMenu_ChooseTeam', flip(e, 0.8) * 1); e.stub('HandleMenu_ChooseAppearance'); e.engine('ServerCommand'); return [e.r.randrange(3), e.cstr('Joe')]
def _event(e): m = mgr(e); e.stub('CBotManager_OnEvent'); return [m, e.r.choice([17, 21, 22, 23, 46, e.r.randrange(56)]), e.ents[0], 0]
def _prio(e): b = csbot(e, m_id=e.r.randrange(9), m_hostageEscortCount=e.r.choice([0, 2])); rules(e); e.set(b, 'CBasePlayer', m_bHasC4=flip(e) * 1, m_bIsVIP=flip(e) * 1); e.virtual(b, 'CBasePlayer', 'IsBot', flip(e, 0.8) * 1); e.virtual(b, 'CBaseEntity', 'IsPlayer', flip(e, 0.9) * 1); return [e.ru(0x552A8C), b]
def _create(e): mgr(e); e.wi(e.globals + 0x90, 4); e.stub('UTIL_ClientsInGame', e.r.choice([2, 3, 4])); x = e.ent(); e.engine('CreateFakeClient', e.r.choice([0, e.edict(x), e.edict(x)])); e.engine('FreeEntPrivateData'); e.stub('GetClassPtr_CCSBot', e.ents[0]); return [e.cstr('Joe')]
def _class(e): mgr(e); x = e.ent(); (e.wu(e.edict(x) + 0x7C, 0) if flip(e, 0.7) else 0); n = e.alloc(0x2800); e.engine('PvAllocEntPrivateData', n); e.engine('CreateEntity', e.edict(x)); e.stub('CCSBot_CCSBot', lambda a: a[0]); return [e.pev(x) if flip(e, 0.7) else 0]
CASES = [case(M + 'CCSBotManager', _ctor, n=5), case(M + 'RestartRound', _restart, n=30), case(M + 'ServerActivate', _activate, n=10), case(M + 'AddServerCommand', lambda e: [mgr(e), e.cstr('bot_add')], n=3), case(M + 'AddServerCommands', _cmds, n=6), case(M + 'StartFrame', _frame, n=60), case(M + 'ClientDisconnect', _disc, n=30), case('PrintAllEntities', _dump, n=40),
    case(M + 'ServerCommand', _command, n=700), case(M + 'ClientCommand', _client, n=20), case('UTIL_IsNameTaken', _taken), case('GetRandomBotName', _name), case('BotAddCommand', _add), case('MaintainBotQuota', _quota, n=600), case('MonitorBotCVars', _monitor, n=40), case(M + 'DetermineMapScenario', _scenario, n=250), case('AddBot', _bot, n=300),
    case(M + 'OnEvent', _event), case(M + 'IsImportantPlayer', _prio), case(M + 'GetPlayerPriority', _prio, n=200), case(M + 'ResetRadioMessageTimestamps', lambda e: [mgr(e)], n=5), case('CreateBot', _create, n=40), case('GetClassPtr_CCSBot', _class, n=30)]
