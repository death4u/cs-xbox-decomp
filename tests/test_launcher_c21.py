"""the menus in front of the game (src/ui/launcher_c2.c)"""
from xui21lib import *
from test_xboxui_client_c21 import screen, link, wname
import c2lib as _c
sizes({0xE1A70: 0x49, 0xE1BC0: 0x2D, 0xE1C70: 0x45, 0xE1CC0: 0x46, 0xE1D10: 0x76, 0xE1D90: 0x46, 0xE1FB0: 0x4C, 0xE2000: 0x4D, 0xE2050: 0x46, 0xE2620: 0x47, 0xE2670: 0x46, 0xE2900: 0x46, 0xE3930: 0x29, 0xE3A50: 0x47, 0xE3AA0: 0x58, 0xE3B00: 0x39F, 0xE3EA0: 0x14, 0xE3EC0: 0x46,
    0xE4340: 5, 0xE4350: 0x9B, 0xE4570: 5, 0xE45E0: 0x65, 0xE4650: 0x25C, 0xE48B0: 0x11, 0xE48D0: 0x11, 0xE48F0: 0x11, 0xE4910: 0x1A, 0xE4930: 0x14, 0xE4950: 0x14, 0xE4970: 5, 0xE60F0: 0x66, 0xE6170: 0x7C, 0xE61F0: 0x6F, 0xE26C0: 0x23D, 0xE3040: 0x8C8})
FRONT = 'SuperLauncher_'
def cr(e):
    e.stub_addr(0x3CA10, 'Cmd_ExecuteString', 'v', 'c', [('s', 's'), ('eax', 'i')]); e.stub('ClientUI_Command'); e.stub('S_Play2D')
def settings(e, *rows):
    """a table with a second cell of 20 choices in each row; rows: the possible values of each"""
    t = table(e, len(rows), cells=2, choices=2); r = e.ru(t + 0x60)
    for i, v in enumerate(rows):
        c = e.ru(r + 32 * i + 12) + 0x78; e.wi(c, e.r.choice(v), e.r.choice(v)); vector(e, c + 0x18, 28, 20, lambda e, p, k: cstring(e, p, '+opt%d %d' % (i, k)))
    return t
def menus(e, **t):
    cr(e); l = tuple(screen(e, FRONT + n if not n.startswith('InGame') else n, 'x', tab) for n, tab in t.items()); link(e, *l); return l
def U(name, f, **kw):
    def s(e): ui(e); r = f(e); return r or []
    return case(name, s, **kw)
R = range
def reset(n): return lambda e: menus(e, **{n: table(e, e.r.randrange(6), cells=2)}) and []
def launch(e):
    e.stub_addr(0x238F72, 'unlink', 'i', 'c', [('s', 's')]); e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], 0x77); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')])
    e.stub_addr(0x22D6C6, 'fwrite', 'i', 'c', [('s', 'o'), ('s', 'i'), ('s', 'i'), ('s', 'p')], fn=lambda e, a: e.log[-1][1].append(('s', e.rd(a[0], a[1]))))
    e.stub_addr(0xBF0E0, 'Sys_RelaunchGame', 'v', 'c', [('s', 'o')], fn=lambda e, a: e.log[-1][1].append(('s', e.rd(a[0], 0xC00))))
    def rnd(e, a): e.u.mem_write(a[1], b'de_dust\0')
    e.stub('MapCycle_PickRandom', fn=rnd)
def _train(e): launch(e); t = table(e, 2); e.wi(t + 0x9C, B(e)); menus(e, Training=t)
def movie(e):
    cr(e); e.stub('SoundSystem_SetVolume'); e.stub('Movie_Play'); e.stub('IN_Commands'); e.stub('QueryPerformanceCounter', 1, fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<q', 123456789)))
    e.f(0x55235C, 1.3e-9); e.b(0x552358, B(e)); e.wi(0x552368, 16); e.wi(0x5BD9B4, e.r.choice([0, 500, 74999, 75000, 75001, 90000])); e.wi(0x384F74, B(e, .3)); e.b(0x552309, B(e)); e.b(0x552400, B(e))
    d = screen(e, 'Main', tab=0); e.wi(d + 0xBC, e.r.choice([0, 99, 100])); link(e, *((d,) if B(e, .8) else ()))
def _start(e): movie(e); [e.h(0x384F78 + 0xE0 * i, e.r.choice([0, 0, 0x10, 0x1F, 0x0F])) for i in range(4)]
def draw(e):
    f = e.alloc(0x40); e.wu(0x5523E8, f); e.f(f + 0x10, 1, 1)
    def txt(e, a): w = a[0]; n = e.ru(w + 0x14); p = e.ru(w + 4) if e.ru(w + 0x18) >= 8 else w + 4; e.log[-1][1][0] = ('s', e.rd(p, 2 * n))
    e.stub('UI_DrawText', fn=txt)
    def ext(e, a): e.u.mem_write(a[2], struct.pack('<f', 41.3)); e.u.mem_write(a[3], struct.pack('<f', 9.0)); e.log[-1][1][2:4] = [('v', e.rv(f + 0x10, 2))]
    e.stub('Font_GetTextExtent', 0, fn=ext)
def _name(e): draw(e); e.h(0x552F78, *[ord(c) for c in e.r.choice(['Me', 'A longer name'])], 0)
def texts(e, d, n):
    e.wi(d + 0x108, n)
    for i in range(n): t = e.alloc(0x44); e.f(t, e.r.uniform(0, 300), e.r.uniform(0, 300)); wstring(e, t + 0x20, rtext(e)); e.wu(d + 0x10C + 4 * i, t)
def images(e, d, n):
    e.wi(d + 0xE4, n)
    for i in range(n): b, m = e.alloc(0x14), e.alloc(0x18); e.wu(b, m); e.wu(m + 0x14, e.alloc(64)); e.f(m + 0x10, 0.5); e.wu(d + 0xE8 + 4 * i, b)
def _main(e): movie(e); d = screen(e, FRONT + 'MainScreen', tab=0); texts(e, d, 2); link(e, *((d,) if B(e, .7) else ())); e.stub('LiveAware_GetStatusText')
def _live(e): cr(e); d = screen(e, FRONT + 'Live', tab=0); texts(e, d, 2); link(e, *((d,) if B(e, .7) else ())); e.stub('LiveAware_GetStatusText')
P = [0, 1, 2, 3, 4, 4]
def _accept(n, k): return lambda e: menus(e, **{n: settings(e, *[P] * 10)}) and []
def _opts(e): menus(e, SinglePlayerMatchOptions=settings(e, R(12), P, [0, 0, 1, 2], P))
CUSTOM = [P, R(7), R(12), [0, 0, 1, 2], P, P, P, P, R(7)]
def _custom(o, c, k):
    def f(e): menus(e, **{o: settings(e, *[P] * 10), c: settings(e, *CUSTOM)})
    return f
def _bot(e): menus(e, SinglePlayerMatchBotOptions=settings(e, *[P] * e.r.randrange(6))); e.wi(0x526D70, *[e.r.randrange(9) for _ in range(6)])
def _setup(e): t = settings(e, [0, 1, 2, 3, 4], R(3)); e.wi(t + 0x9C, B(e)); l = menus(e, ControllerSetup=t); images(e, l[0], 1)
def _single(e):
    launch(e); m = table(e, 5); e.wi(m + 0x9C, e.r.choice([0, 1, 2, 3, 4, 4, 4, 5, 5])); k = e.r.randrange(1, 4); maps = table(e, k, cells=1, choices=1, values=[e.r.choice(['de_dust', 'cs_a_long_map_name'])]); e.wi(maps + 0x9C, e.r.randrange(k))
    menus(e, SinglePlayerMatch=m, SinglePlayerMatchOptions=settings(e, P, P, P, P), SinglePlayerMatchBotOptions=settings(e, P, P), SinglePlayerMatchCustomOptions=settings(e, P, P, P), SinglePlayerMatchMapList=maps)
def _lan(e): menus(e, LocalServerOptions=settings(e, [0, 1, 1], R(15), R(9), P, P, P, [0, 1, 1, 2], P, P)); e.wi(0x5BD9B0, e.r.randrange(2, 9))
def _livesrv(e):
    mx = e.r.choice([4, 6, 8, 16, 16])            # more bots than places: the original writes in front of the array
    menus(e, LiveServerOptions=settings(e, [0, 1, 1], R(min(15, mx - 1)), R(17), R(min(9, mx - 1)), P, P, P, P, [0, 1, 1, 2], P)); e.wi(0x5BD9A8, e.r.randrange(2, 9)); e.wi(0x37AF60, mx); e.b(0x552694, e.r.choice([2, 2, 2, 1])); e.b(0x552401, B(e), B(e))
def _liveinit(e):
    menus(e, LiveServerOptions=settings(e, P, R(15), P), LiveServerCustomOptions=table(e, 1), LiveServerMapList=table(e, 1)); e.b(0x552694, e.r.choice([2, 2, 2, 1])); e.wi(0x5526A4, e.r.choice([1000, 95999, 96000, 127999, 128000, 255999, 256000, 10**6])); e.b(0x552FB1, e.r.choice([0, 2, 5, 14, 255])); e.b(0x552402, B(e))
def _liver(e): _livesrv(e)
def _max(e):
    h = e.r.choice(['2', '8', '10', '16', '4']); s = '+map x ' + '+maxhumanplayers ' + h + ' +mp_timelimit 60 '
    if B(e, .85): s += e.r.choice(['+bot_quota 5 ', '+bot_quota 12 ', '+bot_quota_match 1 ', '+bot_quota 3 +bot_quota_match 1 '])
    if B(e, .3): s += '+mp_dedicated_server 1 +dedicated_server 1 '
    p = e.alloc(0x400); e.w(p, s.encode() + b'\0'); return [p]
def _link(e):
    launch(e); k = e.r.randrange(1, 4); maps = table(e, k, cells=1, choices=1, values=[e.r.choice(['de_dust', 'random', 'random_x'])]); e.wi(maps + 0x9C, e.r.randrange(k)); o = settings(e, *[P] * 6); r = e.ru(o + 0x60)
    c = e.ru(r + 12) + 0x78; vector(e, c + 0x18, 28, 20, lambda e, p, i: cstring(e, p, '+maxhumanplayers %d' % (i + 2))); e.wi(r + 4, 0)
    menus(e, LocalServerOptions=o, LocalServerCustomOptions=settings(e, P, P, P), LocalServerMapList=maps)
MAPS = ['Airstrip', 'Aztec', 'Chateau', 'Cobble', 'Corruption', 'Dust', 'Dust 2', 'Fastline', 'Havana', 'Inferno', 'Italy', 'Miami', 'Militia', 'Office', 'Piranesi', 'Prodigy', 'Stadium', 'Tides', 'Truth', 'Vostok', 'Random', 'Unknown']
def _browse(e):
    # the original forgets the end of the string (MultiByteToWideChar gets the length without it)
    e.stub('MultiByteToWideChar', 3, fn=lambda e, a: e.u.mem_write(a[4], b''.join(bytes([c, 0]) for c in e.rd(a[2], a[3])) + b'\0\0'))
    draw(e); n = e.r.randrange(4); t = table(e, n); e.wi(0x37A81C, e.r.choice([20, 100, 200])); l = menus(e, BrowseForLocalServers=t); images(e, l[0], 5); texts(e, l[0], 17); e.b(0x37AF7D, B(e)); g = e.alloc(0x7C * 4); k = max(n, 1) if B(e, .95) else 0
    for i in range(4):
        a = g + 0x7C * i; e.h(a + 0x44, *[ord(c) for c in e.r.choice(MAPS)], 0); e.b(a + 0x6C, 1, 2, 3, B(e), B(e), B(e), e.r.choice([255, 7, 30])); e.wi(a + 0x74, e.r.choice([-1, 0, 59, 60, 301])); e.b(a + 0x78, e.r.randrange(6), B(e))
    e.wu(0x554234, *((g, g + 0x7C * k) if B(e, .95) else (0, 0)))
def _lbrowse(e):
    n = e.r.randrange(5); t = table(e, n, cells=2, choices=1, text=lambda e: e.r.choice(['....', 'x', 'A long session name'])); e.wi(0x37A81C, e.r.choice([20, 100, 200])); l = menus(e, LiveBrowseSessions=t); images(e, l[0], 5); e.stub('LiveBrowse_Update')
def _players(n):
    def f(e): t = table(e, e.r.randrange(5)); e.wi(0x37A81C, e.r.choice([20, 100, 200])); l = menus(e, **{n: t}); images(e, l[0], 5)
    return f
def _opti(e): menus(e, LiveOptiMatchOptions=settings(e, R(16), R(16), R(4), R(3), R(6), R(3), R(3))); e.stub('LiveBrowse_Search'); e.stub('Profile_Save'); e.stub('LiveOptiMatch_LoadOptions')
def board(e): e.stub('Leaderboard_LoadOptions'); e.stub('Leaderboard_Request'); e.stub('Leaderboard_ShowDetails'); e.stub('Leaderboard_Think'); e.stub('Profile_Save'); e.stub('XOnlineTaskClose_2'); e.wu(0x5616AC, B(e) * 0x77)
def _bopt(e): board(e); menus(e, LiveLeaderboardOptions=settings(e, R(4), R(5), R(6)))
def _bdisp(e): board(e); e.b(0x552FC4, e.r.randrange(3)); e.b(0x56168A, B(e)); e.wi(0x5270C0, 3); e.stub('UITable_MoveSelection'); menus(e, LiveLeaderboardDisplay=table(e, e.r.randrange(4)))
def _vib(n):
    def f(e): menus(e, **{n: settings(e, P, P, P, P, [0, 0, 1, 2])}); e.wu(0x552C70, e.alloc(0x80)); e.b(0x3A4024, B(e), B(e)); e.stub('ForceFeedback_Start')
    return f
def _online(e): e.b(0x552F9F, *[e.r.choice([0, 1, 2, 3, 255]) for _ in range(4)]); e.b(0x556E10, B(e)); [e.stub(n) for n in ('GameSession_SetVoiceMask', 'GameSession_SetVoiceOutput', 'Live_SetOnlineStatus')]
def _ctrl(e): e.b(0x552FA3, *[e.r.choice([0, 1, 2, 200]) for _ in range(5)]); e.b(0x552FC7, 1, 2); a, b = e.alloc(32), e.alloc(32); e.wu(0x543A0C, a); e.wu(0x551ED8, b); e.wu(0x552C70, e.alloc(0x80)); e.stub('IN_SetSensitivityLevel'); e.stub('JoystickConfig_Load')
def _end(e): launch(e); e.wi(0x552084, B(e, .2)); e.wi(0x552080, B(e, .2)); e.wi(0x5259E0, e.r.randrange(1, 7)); e.wi(0x5259E4, e.r.choice([0, 0, 0, 7]))
def _tut(e): cr(e); e.wu(0x55209C, e.cstr(e.r.choice(['cs_training', 'de_training', 'de_dust', 'cs_trainin']))); e.stub('QueryPerformanceCounter', 1, fn=lambda e, a: (e.w if a[0] < 0xD000000 and a[0] < STK0 else e.u.mem_write)(a[0], struct.pack('<q', 987654321)))
def _size(e): v = e.alloc(16); e.wu(v + 4, *(e.r.choice([(0, 0), (0x1000, 0x1000 + 0x7C * e.r.randrange(9))]))); return [v]
def _back(e): cr(e); e.wi(0x74A27C, B(e))
def _pname(e):
    e.b(0x554EA8, B(e)); e.stub('GameSession_SendPlayerName'); e.stub_addr(0xACFA0, 'Live_FindSignedInUser', 's', 'c', [('edx', 'p')], e.r.choice([0, e.cstr('Gamer')])); e.h(0x552F78, 77, 101, 0)
    e.stub('WideCharToMultiByte', 3, fn=lambda e, a: e.u.mem_write(a[4], bytes(c for c in e.rd(a[2], 6)[::2])))
def _loadmap(e): launch(e); e.wu(0x552068, e.cstr('+x 1 +map de_aztec' + e.r.choice([' ', 'x ']) + '+mp_timelimit 60 +a 3')); e.stub('NetGame_ChangeMap'); m = e.alloc(64); e.w(m, e.r.choice([b'de_dust', b'random', b'random_', b'random_de_aztec']) + b'\0'); return [m]
O = 'XUI_SinglePlayerMatch'
CASES = [U('XUI_LaunchTrainingMap', _train, n=10), U('AttractMovie_Simulate', movie), U('XUI_StartScreenSimulate', _start), U('XUI_PrintProfileName', _name, n=10), U('XUI_MainMenuSimulate', _main, n=40), U('XUI_PlayCredits', movie, n=20),
    U(O + 'OptionsAccept', _accept('SinglePlayerMatchOptions', 3), n=30), U(O + 'OptionsReset', reset('SinglePlayerMatchOptions'), n=30), U(O + 'OptionsSimulate', _opts, n=100), U(O + 'CustomOptionsReset', reset('SinglePlayerMatchCustomOptions'), n=30),
    U(O + 'CustomOptionsSimulate', _custom('SinglePlayerMatchOptions', 'SinglePlayerMatchCustomOptions', 3), n=150), U(O + 'BotOptionsRecord', _bot, n=30), U(O + 'BotOptionsRestore', _bot, n=30), U(O + 'BotOptionsReset', reset('SinglePlayerMatchBotOptions'), n=30),
    U('XUI_ControllerSetupSimulate', _setup, n=60), U('XUI_SinglePlayerStartSession', _single, n=60), U('XUI_LocalServerOptionsAccept', _accept('LocalServerOptions', 5), n=30), U('XUI_LocalServerOptionsReset', reset('LocalServerOptions'), n=30),
    U('XUI_LocalServerOptionsSimulate', _lan), U('XUI_LocalServerCustomOptionsReset', reset('LocalServerCustomOptions'), n=30), U('XUI_LocalServerCustomOptionsSimulate', _custom('LocalServerOptions', 'LocalServerCustomOptions', 5), n=100), U('UI_AddMaxPlayers', _max, n=100),
    U('XUI_SystemLinkStartSession', _link, n=60), U('XUI_LocalServerBrowseServersSimulate', _browse), U('XUI_LiveMainScreenSimulate', _live, n=20), U('XUI_LiveServerOptionsInit', _liveinit, n=100), U('XUI_LiveServerOptionsAccept', _accept('LiveServerOptions', 6), n=30),
    U('XUI_LiveServerOptionsReset', _liver, n=30), U('XUI_LiveServerOptionsSimulate', _livesrv, n=400), U('XUI_LiveServerQOSSimulate', _livesrv, n=20), U('XUI_LiveServerCustomOptionsReset', reset('LiveServerCustomOptions'), n=30),
    U('XUI_LiveServerCustomOptionsSimulate', _custom('LiveServerOptions', 'LiveServerCustomOptions', 6), n=100), U('XUI_LiveBrowseServersSimulate', _lbrowse, n=100), U('XUI_LiveOptiMatchOptionsAccept', _opti, n=100), U('XUI_LiveOptiMatchOptionsInit', _opti, n=3),
    U('XUI_LiveOptiMatchOptionsReset', _opti, n=10), U('XUI_LiveOptiMatchOptionsSimulate', _opti), U('XUI_LivePlayersListSimulate', _players('LivePlayersList'), n=60), U('XUI_InGameLivePlayersListSimulate', _players('InGame_LivePlayersList'), n=60),
    U('XUI_LiveLeaderboardOptionsInit', _bopt, n=3), U('XUI_LiveLeaderboardOptionsAccept', _bopt, n=20), U('XUI_LiveLeaderboardDisplayInit', _bdisp, n=60)] + [U('XUI_LiveLeaderboardDisplay' + n, _bdisp, n=10) for n in ('Top', 'FindMe', 'Details', 'Stop', 'PageUp', 'PageDown', 'Simulate')] + \
    [U('XUI_ControllerOptionsSimulate', _vib('ControllerOptions'), n=40), U('XUI_InGameControllerOptionsSimulate', _vib('InGame_ControllerOptions'), n=40), U('XUI_SetCurrentOnlineOptions', _online, n=60), U('XUI_SetCurrentControllerOptions', _ctrl, n=60), U('XUI_SystemLinkEndSession', _end, n=60)] + \
    [U(n, _tut, n=20) for n in ('Tutorial_FoundHostage', 'Training_BombPlanted', 'Tutorial_HostageStay', 'Training_OnHostagesRescued', 'Training_OnHostagesNotRescuedInTime', 'Training_OnTerroristsWin', 'Training_OnHostagesNotRescued', 'Training_OnTargetBombed', 'Training_OnTargetSaved', 'Training_OnCTsWin')] + \
    [U('LanGameVector_Size', _size, n=20), U('UI_BackIfNotPaused', _back, n=10), U('UI_SendPlayerName', _pname, n=40), U('Xbox_LoadMap', _loadmap, n=60)]
