"""tests of training_gamerules.cpp, bot_manager.cpp and animating.cpp (agent 3)"""
from c23lib import *
from test_combat_c23 import angv, unit, _fac
size(a158490=9, a158E50=998, a158A50=9, a159DC0=18)
T = 'CHalfLifeTraining'
def _ctor(e): client(e); e.stub('CHalfLifeMultiplay_CHalfLifeMultiplay', lambda a: a[0]); return [e.gamerules(T)]
def _voice(e): return [e.alloc(64)]
def _hdied(e):
    players(e, slots=1)
    if B(e, .1): maxcl(e, 0)
    if B(e, .1): e.wi(G_GLOBALS, 0)
    return []
def _spot(e): f = e.ent(classname='info_player_start', origin=vec(e), angles=vec(e, 90)) if B(e, .8) else 0; p = e.player(velocity=vec(e), v_angle=vec(e), punchangle=vec(e)); find(e); return [rules(e), p]
def _think(e):
    p = e.player(radsuit_finished=e.r.choice([0.0, now(e), now(e) - 1, now(e) + 1]), scale=e.r.choice([0.0, 800.5]), ideal_yaw=e.r.choice([0.0, 1.0]), weapons=0x7FFFFFFF); c = e.r.choice; g = e.gamerules(T); w = e.ent('CBasePlayerItem', classname=c(['weapon_c4', 'weapon_ak47'])); e.set(w, 'CBasePlayerItem', m_iId=6)
    has = B(e); e.stub('CBasePlayer_HasNamedPlayerItem', has); e.stub('CBasePlayer_GetAmmoIndex', 5); e.stub('CBasePlayer_SetProgressBarTime'); e.stub('CBasePlayer_AddAccount'); e.wi(p + 0x620 + 20, B(e))
    e.set(p, 'CBasePlayer', m_iAccount=c([0, 0, 800, 16000]), m_iTeam=c([0, 2]), m_bHasDefuser=B(e), m_bHasC4=B(e), m_iHideHUD=c([0, 1, 0x38]), m_pActiveItem=w if has else c([0, w]), m_bVGUIMenus=B(e), m_signals=[0, c([0, 1, 1, 3])])
    for i in range(3): b = e.ent('CGrenade', classname=c(['grenade', 'grenade', 'x'])); e.set(b, 'CGrenade', m_pentCurBombTarget=c([0, 0, 77]), m_bStartDefuse=0)
    find(e); e.set(g, T, FillAccountTime=c([0.0, now(e), now(e) - 1, now(e) + 1]), fInBuyArea=B(e), fVisitedBuyArea=B(e), fVGUIMenus=B(e)); return [g, p]
def _pspawn(e): client(e); g = e.gamerules(T); p = e.player(body=3); e.set(p, 'CBasePlayer', m_bNotKilled=B(e, .3), m_bVGUIMenus=B(e), m_iHideHUD=2); [e.ent(classname=e.r.choice(['game_player_equip', 'x'])) for _ in range(3)]; find(e); e.stub('CBasePlayer_SetPlayerModel'); return [g, p]
def _item(e): return [e.gamerules(T), e.ent()]
def _pk(e): e.stub('FireTargets'); p = e.player(); return [e.gamerules(T), p, e.pev(p), e.pev(p)]
def _win(e):
    c = e.r.choice; w = e.ent(); g = e.gamerules(T); e.set(g, T, m_bTargetBombed=B(e), m_bBombDefused=B(e)); e.stub('FireTargets'); o = e.ent(); e.engine('PEntityOfEntOffset', c([0, e.edict(w)])); e.wi(e.edict(w) + 0x7C, 0) if B(e, .9) else None
    for i in range(3): b = e.ent('CGrenade', classname=c(['grenade', 'grenade', 'x']), owner=c([0, e.edict(o)]), target=e.string('t'), noise1=c([0, e.string('n'), e.string('n')])); e.set(b, 'CGrenade', m_bIsC4=B(e, .7), m_bJustBlew=B(e, .7))
    for i in range(3): e.ent(classname=c(['hostage_entity', 'func_hostage_rescue', 'x']), deadflag=c([0, 3, 3]), noise1=c([0, 0, 1]), target=e.string('r'))
    find(e); return [g]
def _saves(e): e.stub('CSave_WriteFields', [e.r.choice([0, 1, 1, 1, 1]) for _ in range(6)]); return [e.ent(), e.alloc(64)]
def _rest(e): e.stub('CRestore_ReadFields', [B(e, .8), B(e, .8)]); e.stub('CBaseEntity_Restore', B(e, .8)); return [e.ent(), e.alloc(64)]
def _brush(e): client(e); return [e.ent('CFuncWeaponCheck', model=e.string('*5'), flags=1, dmgtime=9.0)]
def _gtouch(e): return [e.ent('CBaseGrenCatch'), e.r.choice([0, e.ent(model=e.string('models/w_flashbang.mdl')), e.ent(model=e.string('models/w_smoke.mdl'))])]
def _gthink(e):
    client(e); c = e.r.choice; g = e.ent('CBaseGrenCatch'); e.set(g, 'CBaseGrenCatch', m_NeedGrenadeType=c([0, 1, 1, 2]), sTriggerOnGrenade=e.string('trig'), sDisableOnGrenade=e.string('dis'), m_fSmokeTouching=B(e), m_fFlashTouched=B(e)); hit = B(e)
    for i in range(3): e.ent(classname=c(['grenade', 'x']), model=c([e.string('w_smoke'), e.string('w_smoke'), e.string('w_flash')]), velocity=c([[0.0] * 3, [0.0] * 3, vec(e)]), mins=vec(e, 9), maxs=vec(e, 9))
    for i in range(3): e.ent(targetname=c([0, e.string('dis')]), solid=4, team=3)
    find(e); e.stub('CBaseEntity_Intersects', hit); e.stub('FireTargets'); return [g]
def kvd(e, keys, vals): k = e.alloc(16); e.wi(k, 0, e.cstr(e.r.choice(keys + ['zzz'])), e.cstr(e.r.choice(vals)), 5); return k
def _gkv(e): return [e.ent('CBaseGrenCatch'), kvd(e, ['triggerongrenade', 'disableongrenade', 'grenadetype', 'grenadetype'], ['smoke', 'flash', 'x'])]
def _wtouch(e):
    c = e.r.choice; w = e.ent('CFuncWeaponCheck', dmgtime=c([0.0, now(e), now(e) + 1]), speed=c([-1.0, 0.0, 3.0, -.5])); n = e.r.randrange(4); e.set(w, 'CFuncWeaponCheck', sTriggerWithItems=e.string('w'), sTriggerNoItems=e.string('n'), sMaster=e.string('m'), iItemCount=n, iAnyWeapon=B(e)); e.wi(w + 0xA0, *[e.string('i%d' % i) for i in range(4)])
    p = e.player(); e.virtual(p, 'CBaseEntity', 'IsPlayer', B(e, .9)); e.stub('UTIL_IsMasterTriggered', B(e, .9)); e.stub('CBasePlayer_HasNamedPlayerItem', [B(e, .6) for _ in range(4)]); e.stub('FireTargets'); e.stub('CBaseEntity_SUB_Remove'); return [w, c([0] + [p] * 9)]
def _wkv(e): w = e.ent('CFuncWeaponCheck'); e.set(w, 'CFuncWeaponCheck', iItemCount=e.r.choice([0, 5, 31, 32])); return [w, kvd(e, ['trigger_items', 'trigger_noitems', 'trigger_noitems_delay', 'item3', 'an_item', 'master', 'any_weapon'], ['5', 'x', '2.5'])]
# --- bot manager: the grenade list
def mgr(e, n=4, near=None):
    m = e.alloc(0x300); e.wi(m + 0x10, 0); nodes = [e.alloc(12) for _ in range(e.r.randrange(n + 1) + 1)]; ents = [e.ent(origin=vec(e)) for _ in range(3)]
    for i, k in enumerate(nodes):
        a = e.alloc(0x18); e.wi(a, e.r.choice([9, 9, 9, 4]), e.r.choice([0, *ents])); e.f(a + 8, *(vec(e) if near is None else near(e))); e.f(a + 20, now(e) + e.r.choice([-1, 0, 1, 1, 1])); e.wi(k, nodes[(i + 1) % len(nodes)], nodes[i - 1], a if i else 0)
    e.wi(m + 0x14, nodes[0], len(nodes) - 1); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')]); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: 0); e.gren = ents; return m
def cost(e):
    e.f(0x542600, *[math.cos(i * 2 * math.pi / 255) for i in range(256)])
def _mg(e): return [mgr(e)]
def _frame(e): cost(e); e.f(0x37BF74, e.r.choice([5.0, 5.0, 5.0, 1.0])); e.stub('UTIL_DrawBeamPoints'); m = mgr(e); e.wi(m, e.vtable('CBotManager', 12)); return [m]
def _smoke(e):
    a = vec(e, 400); b = [x + e.r.uniform(-e.r.choice([90, 500]), 400) for x in a]; c = lambda e: [x + (y - x) * t + e.r.uniform(-110, 110) for t in [e.r.choice([-.2, 0, .5, 1, 1.2])] for x, y in zip(a, b)]; return [mgr(e, near=c), pvec(e, v=a), pvec(e, v=b)]
def _name(e): e.set(e.globals, 'globalvars_t', mapname=e.string('de_dust')); return []
def _norm(e): return [pvec(e, v=e.r.choice([[0.0] * 3, vec(e), vec(e, 1)]))]
def _event(e):
    l = players(e); [e.set(e.pev(p), 'entvars_t', classname=e.string('player'), flags=e.r.choice([8, DORMANT, DORMANT | 8])) for p in l]
    for p in l: e.virtual(p, 'CBasePlayer', 'IsBot', B(e, .7)); e.virtual(p, 'CBaseEntity', 'IsPlayer', B(e, .9)); e.virtual(p, 'CBot', 'OnEvent')
    find(e); return [e.alloc(64), 7, e.r.choice([0] + l), e.ent()]
def _loose(e): e.stub('CNavAreaGrid_GetNearestNavArea', 0x1234); b = e.ent(origin=vec(e)); return [e.alloc(0x300), e.r.choice([0, b, b, b])]
def _getl(e): m = e.alloc(0x300); b = e.ent(origin=[0.0, 0.0, e.r.choice([-900.0, -800.0, 0.0])]); d = e.edict(b); e.wi(m + 4, *e.r.choice([[0, 0], [d, e.ru(d + 4)], [d, e.ru(d + 4)], [d, 99]])); e.set(e.globals, 'globalvars_t', mapname=e.string(e.r.choice(['de_dust', 'de_prodigy']))); return [m]
def heap(e): m = [e.alloc(64) for _ in range(3)]; it = iter(m); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], m)
def _add(e): m = mgr(e); heap(e); return [m, 9, e.gren[0]]
def _remg(e): m = mgr(e); return [m, e.r.choice(e.gren)]
def _head(e): heap(e); return []
def _node(e): heap(e); v = e.alloc(4); e.wi(v, 55); return [e.alloc(12), e.alloc(12), v]
def _incr(e): l = e.alloc(12); e.wi(l + 8, 6); return [l, 3]
# --- animating
def anim(e, **kw):
    c = e.r.choice; a = e.ent('CBaseAnimating', animtime=c([0.0, now(e), now(e) - .05, now(e) - 3, now(e) - .001]), frame=c([0.0, 100.0, 255.0, -3.0, 250.0]), framerate=c([1.0, .5, -1.0]), sequence=e.r.randrange(5)); e.set(a, 'CBaseAnimating', m_flFrameRate=c([25.6, 100.0]), m_fSequenceLoops=B(e), m_flLastEventCheck=now(e) - .1, m_fSequenceFinished=B(e))
    h = e.alloc(0x800); e.wi(h + 0xA4, 3, 0x200); [e.wi(h + 0x200 + 0xB0 * i + 0x24, c([0, 1, 2, 3])) for i in range(3)]; e.engine('GetModelPtr', c([0] + [h] * 7)); return a
def _adv(e): return [anim(e), e.r.choice([0.0, 0.0, .1, 1.0])]
def _acts(e): e.stub('LookupActivity', 5); return [anim(e), 33]
def _seqs(e): e.stub('LookupSequence', 5); return [anim(e), e.cstr('idle')]
def _rsi(e): a = anim(e); e.stub('GetSequenceInfo', fn=lambda e, a: (e.f(a[2], 30.0), e.f(a[3], 2.0))); return [a]
def _disp(e): a = anim(e); e.stub('GetAnimationEvent', [1, 2, 0][e.r.randrange(3):]); return [a]
def _bones(e): e.stub('SetController', 0.0); return [anim(e)]
def _tog(e): return [e.ent()]
G, W, M, A = 'CBaseGrenCatch_', 'CFuncWeaponCheck_', 'CBotManager_', 'CBaseAnimating_'
CASES = [case(T + '_' + T, _ctor, n=10), case('CHalfLifeMultiplay_DestroyVoiceGameMgr', _voice, n=3), case(T + '_HostageDied', _hdied, n=60), case(T + '_GetPlayerSpawnSpot', _spot, n=60), case(T + '_PlayerThink', _think, n=600), case(T + '_PlayerSpawn', _pspawn, n=60), case(T + '_ItemShouldRespawn', _item, n=3), case(T + '_PlayerKilled', _pk, n=5),
    case(T + '_CheckWinConditions', _win, n=500, mincov=60, note='the loop over the rescue areas never runs (it compares the first area with itself)'), case(G + 'Save', _saves, n=40), case(G + 'Restore', _rest, n=20), case('func_grencatch', _fac(0xA4), n=20), case(G + 'Spawn', _brush, n=10), case(G + 'Touch', _gtouch, n=20), case(G + 'Think', _gthink, n=400), case(G + 'KeyValue', _gkv, n=60),
    case(W + 'Spawn', _brush, n=10), case(W + 'Save', _saves, n=40), case(W + 'Restore', _rest, n=20), case('func_weaponcheck', _fac(0x128), n=20), case(W + 'Touch', _wtouch, n=400), case(W + 'KeyValue', _wkv, n=100), case('GetClassPtr_CBaseGrenCatch', _fac(0xA4), n=20), case('GetClassPtr_CFuncWeaponCheck', _fac(0x128), n=20),
    case('Vector_NormalizeInPlace', _norm, n=40), case(M + 'RestartRound', _mg, n=20), case(M + 'StartFrame', _frame, n=30), case(M + 'GetNavMapFilename', _name, n=3), case(M + 'OnEvent', _event), case('CCSBotManager_SetLooseBomb', _loose, n=20), case('CCSBotManager_GetLooseBomb', _getl, n=80), case(M + 'AddGrenade', _add, n=40), case(M + 'RemoveGrenade', _remg, n=60),
    case(M + 'DestroyAllGrenades', _mg, n=40), case(M + 'IsLineBlockedBySmoke', _smoke, n=2000), case('StdList_BuyHead', _head, n=5), case('StdList_BuyNode', _node, n=5), case('StdList_IncreaseSize', _incr, n=3, mincov=30, note='the rest throws length_error'),
    case(A + 'Restore', _rest, n=40), case(A + 'StudioFrameAdvance', _adv, n=600), case(A + 'LookupActivity', _acts, n=10), case(A + 'LookupSequence', _seqs, n=10), case(A + 'ResetSequenceInfo', _rsi, n=100), case(A + 'DispatchAnimEvents', _disp), case(A + 'InitBoneControllers', _bones, n=5), case('CBaseEntity_SUB_CallUseToggle', _tog, n=3)]
