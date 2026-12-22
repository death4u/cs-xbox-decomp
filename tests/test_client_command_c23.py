from c23lib import *
from test_multiplay2_c23 import fcv, slots
from test_client_c23 import args, buyer, gun, st, PRICES
ALIAS = 'coverme takepoint holdpos regroup followme takingfire go fallback sticktog getinpos stormfront report roger enemyspot needbackup sectorclear inposition reportingin getout negative enemydown needhelp needhelp foo cover'.split()
def _alias(e): bots(e); p = e.player(); e.set(p, 'CBasePlayer', m_flRadioTime=now(e) + e.r.choice([-2.0, -2.0, -2.0, 0.0, 1.0]), m_iRadioMessages=e.r.choice([0, 1, 60, 60])); e.stub('CBasePlayer_Radio'); r = e.r.randrange(4); e.stub_addr(0x22D58D, 'rand', 'i', 'c', [], r); return [p, e.cstr(e.r.choice(ALIAS))]
def ammo(e, w, i):
    e.wi(0x527D40 + 44 * i + 12, 90); e.virtual(w, 'CBasePlayerItem', 'PrimaryAmmoIndex', e.r.choice([5, 5, 5, 5, -1 & 0xFFFFFFFF]))
def _gammo(e): p = buyer(e); i = e.r.randrange(1, 33); w = gun(e, i); ammo(e, w, i); e.wi(p + 0x620 + 20, e.r.choice([0, 89, 90, 91, 60])); e.set(p, 'CBasePlayer', m_iAccount=e.r.choice([0, 19, 20, 25, 40, 50, 60, 65, 80, 125, 500])); e.stub('CBasePlayer_GiveNamedItem', 0, lambda e, a: e.wi(p + 0x620 + 20, 95) if e.rs.random() < .5 else None); return [p, w, B(e)]
def _bammo(e):
    p = buyer(e); w = gun(e, 3); w2 = gun(e, 5); e.wi(w + 0xB4, w2 * B(e)); e.wi(p + 0x600, w * B(e, .8)); e.stub('BuyGunAmmo', [B(e, .8), B(e, .8)]); return [p, e.r.randrange(0, 4), B(e)]
def uid(e): e.engine('GetPlayerUserId', lambda a: [e.edict(o) for o in e.ents].index(a[0]) + 1)
def _efu(e): find(e); team(e, 5); uid(e); return [e.r.randrange(7)]
def netplayers(e, n): a = e.alloc(0x60 * 6); [e.b(a + 0x60 * i + 0x48, e.r.randrange(256)) for i in range(6)]; e.wi(0x554244, a, a + 0x60 * n)
def _cps(e): netplayers(e, e.r.randrange(7)); return []
CMDS = 'say say_team fullupdate vote listmaps votemap changemap timeleft listplayers menuselect switch switch_to_counter_terrorist switch_to_terrorist switch_to_spectator switch_to_auto chooseteam showbriefing ignoremsg ignorerad become_vip spectate specmode follownext nightvision radio1 radio2 radio3 drop fov use weapon_ak47 lastinv buyammo1 buyammo2 buyequip buy foo regroup my_weapon_x'.split()
def _cmd(e):
    find(e); client(e, .1); singleplayer(e); c = e.r.choice; p = e.player(netname=e.string('Joe'), deadflag=c([0, 0, 0, 1]), flags=c([8, 0x100008]), iuser1=c([0, 1])); t = c([30.0, 59.0, 60.0, 179.0, 180.0, 500.0, 500.0]); e.f(e.globals, t); g = rules(e, m_iMapHasVIPSafetyZone=c([1, 2]), m_bMapHasBombTarget=B(e)); uid(e)
    e.set(p, 'CBasePlayer', m_iTeam=c([0, 1, 1, 2, 2, 3]), m_iJoiningState=c([0, 0, 2]), m_flNextVoteTime=t + c([-1, -1, 0, 1]), m_iTimeCheckAllowed=c([0, 0, int(t), int(t) + 1]), m_iMenu=c([0, 1, 2, 3, 4, 4, 4, 4, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14]), m_signals=c([1, 1, 0]), m_iIgnoreGlobalChat=e.r.randrange(4), m_bIgnoreRadio=B(e), m_bHasNightVision=B(e, .8), m_bNightVisionOn=B(e), m_bReceivesNoMoneyNextRound=B(e), m_afPhysicsFlags=c([0, 0x20]))
    k = c(CMDS + ['menuselect'] * 12 + ['vote'] * 4 + ['votemap'] * 4 + ['chooseteam'] * 3 + ['timeleft']); a = {'vote': c([[], ['2'], ['3'], ['3'], ['1'], ['1234567'], ['123456'], ['x'], ['0'], ['2', '3']]), 'menuselect': [str(e.r.randrange(0, 11))], 'votemap': c([[], ['5'], ['5'], ['5'], ['21'], ['22'], ['0'], ['100'], ['101'], ['123456']]), 'switch': [str(e.r.randrange(0, 6))]}.get(k, c([['1'], ['0'], ['weapon_c4']]))
    args(e, k, *a, p=.3); P = [p] + team(e, 4, teams=(1, 1, 2, 2, 0, 3)); slots(e, P); maxcl(e, 5); netplayers(e, c([0, 6, 6])); fcv(e, 0x37D484, c([0.0, 10.0])); e.f(0x552A94, t + c([-5.0, 0.0, 5.0, 59.0, 75.0, 600.0])); e.b(0x527890, 65 * B(e, .8))
    if k == 'vote' and B(e, .7) and e.get(p, 'CBasePlayer', 'm_iTeam') in (1, 2): [e.set(q, 'CBasePlayer', m_iTeam=e.get(p, 'CBasePlayer', 'm_iTeam')) or e.virtual(q, 'CBasePlayer', 'IsBot', 0) for q in P]; len(P) > 1 and B(e, .3) and e.set(P[1], 'CBasePlayer', m_iTeam=3)
    for n in ('Host_Say', 'CBasePlayer_ForceClientDllUpdate', 'ListPlayers', 'ProcessKickVote', 'CHalfLifeMultiplay_DisplayMaps', 'CHalfLifeMultiplay_ProcessMapVote', 'Xbox_LoadMap', 'HandleMenu_ChooseAppearance', 'BuyPistol', 'BuyShotgun', 'BuySubMachineGun', 'BuyRifle', 'BuyMachineGun', 'BuyItem', 'Radio1', 'Radio2', 'Radio3', 'HandleRadioAliasCommands', 'CBasePlayer_MenuPrint',
              'CHalfLifeMultiplay_AddToVIPQueue', 'CBasePlayer_Observer_SetMode', 'CBasePlayer_Observer_FindNextPlayer', 'EMIT_SOUND', 'CBasePlayer_DropPlayerItem', 'CBasePlayer_SelectItem', 'CBasePlayer_SelectLastItem'): e.stub(n)
    e.stub('HandleMenu_ChooseTeam', B(e)); e.stub('BuyAmmo', [B(e), 1, 1, 0]); e.stub('GetMapCount', 21); e.virtual(g, RULES, 'IsFreezePeriod', B(e)); e.virtual(g, RULES, 'ClientCommand', B(e, .3)); e.virtual(g, RULES, 'ClientCommand_DeadOrAlive', B(e, .1))
    if B(e, .03): e.wi(e.edict(p) + 0x7C, 0)
    return [e.edict(p)]
CASES = [case('HandleRadioAliasCommands', _alias, n=500), case('BuyGunAmmo', _gammo, n=800), case('BuyAmmo', _bammo), case('EntityFromUserID', _efu), case('CountPlayersInServer', _cps, n=60), case('ClientCommand', _cmd, n=4000)]
size(a13F2F0=0x140BE6 - 0x13F2F0)
