"""finding and hosting games over Live (src/ui/live_browser_c2.c)"""
from net22lib import *
from test_live_engine_c22 import online, wide
from test_session_voice_c22 import presence
from test_game_session_c22 import launch, F
from test_xlive_c22 import vtab
sizes({0x0F4CD0: 0xBC5, 0x0F48E0: 0x2AE, 0x0F47F0: 0x3E, 0x0F4B90: 0xF, 0x0F4BA0: 0x2B, 0x0F4BD0: 0xF4, 0x0F71A0: 5, 0x0F71B0: 0x1EA, 0x0F73A0: 0x10, 0x0F73B0: 0x14, 0x0F73D0: 0x17, 0x0F73F0: 0x41, 0x0F7440: 0xB, 0x0F7480: 0x26, 0x0F6E90: 0x1D, 0x0F6EB0: 0xD, 0x0F5890: 0x30F})
LM = 0x556E18; R = lambda e, *l: e.r.choice(l)
def quiet(e, *names):
    for n in names: e.stub(n)
def loctext(e): e.stub('UI_Localize', lambda a: wide(e, e.cs(a[0]).decode('latin1')))
def live(e, n=None):
    """the global XLiveMatch with n found sessions"""
    s = online(e); r = e.r; n = r.randrange(4) if n is None else n; e.wu(LM, vtab(e)); e.wu(LM + 0x1FDC, n); e.wu(LM + 0x290, r.choice([0, 1, 2, 3, 3, 3]), r.choice([1, 2, 3, 3, 4])); e.wu(LM + 0x2E4, r.randrange(2)); e.wu(LM + 0x2120, r.choice([1, 2, 3, 3, 3])); e.wu(0x558F98, r.randrange(3)); e.b(0x552493, B(e))
    e.w(LM + 0x298, bytes(r.randrange(256) for _ in range(0x4C))); e.w(LM + 0x2124, bytes(r.randrange(256) for _ in range(0x54)))
    for i in range(3):
        a = LM + 0x2F4 + 0x128 * i; [e.wu(a + 8 * k, r.choice([0, 1, 1, 2]), 0) for k in range(27)]; e.wu(a + 0x38, r.choice([0, 12, 30]), 0); e.wu(a + 0x68, r.choice([0, 5, 120, -3]), 0, r.choice([0, 59, 95, 700, 6000]), 0); e.h(a + 0x88, 72, 105, 0); e.wu(a + 0xA8, r.choice([0, 1, 3, 20, 21]), 0); e.wu(a + 0xB0, r.randrange(4), 0); e.wu(a + 0xD0, r.randrange(5), 0); e.w(a + 0xD8, bytes(r.randrange(256) for _ in range(60))); e.wu(a + 0x114, r.randrange(9))
        q = e.alloc(0x18); st_ = e.alloc(32); e.wu(st_, r.choice([0x54, 0x54, 0x54, 0x43C, 7]), 0, r.choice([-5, 0, 75, 1200]), r.choice([-1, 4, 200]), 0x10 + i, 0, 0); e.wu(a + 0x124, q * B(e, .9)); e.b(q, r.randrange(16)); e.h(q + 6, 32); e.wu(q + 8, st_ * B(e, .8), 0, r.randrange(300000), r.choice([0, 95999, 96000, 127999, 128000, 255999, 256000])); 
    e.wu(0x552070, 7, 0); e.b(0x559030, R(e, 0, 1, 2, 255)); e.wu(0x559008, B(e, .4)); return s
def row(e): t, r = table(e, e.r.randrange(4)); return t, r
def _clear(e): libc(e); n = e.r.randrange(4); e.wu(0x552498, n); [e.wu(0x559040 + 4 * i, (e.alloc(32)) * B(e, .8)) for i in range(n)]; e.stub('UIRow_Destroy'); t = e.alloc(0x158); e.wu(t + 0x9C, 5); e.wu(t + 0x120, 5); return [t * B(e)]
def _add(e): e.stub('UIRowVector_PushBack'); e.wu(0x552498, 2); return [e.alloc(0x158), 0x1234]
def _quick(e): live(e); e.stub('XLiveMatch_QueryStandard'); quiet(e, 'StandardQuery_Clear'); return []
def browse(e): live(e); libc(e); clock(e); cells(e); e.stub('UIRow_AddLabel', lambda a: 0, lambda e, a: e.log.append(('cell', [('s', wread(e, a[2]))]))); unstub(e, 'UITable_Clear'); loctext(e); e.stub('UIRow_Destroy')
def newrow(e):
    """a malloc whose first block, the row, has cells already"""
    k = [0]; c = e.alloc(0x78 * 4)
    def m(a): k[0] += 1; x = e.alloc(max(a[0], 4)); return x
    e.stub('UIRow_Construct', lambda a: a[0], lambda e, a: e.wu(a[0], 0, 0, 0, c, c + 0x1E0, c + 0x1E0, 0, 0)); return m
def _browse(e):
    browse(e); e.stub('XLiveMatch_QueryStandard'); table(e, 0); c = e.alloc(0x78 * 4); e.stub('UIRow_AddLabel', 0, lambda e, a: (e.log.append(('cell', [('s', wread(e, a[2]))])), e.wu(a[0] + 0xC, c))); [e.wu(0x558FA0 + 4 * i, i) for i in range(14)]; return []
def _search(e): _browse(e); return [R(e, -1, 0, 5) for _ in range(7)]
def _frame(e):
    browse(e); names(e); t, r = row(e); e.wu(t + 0x9C, 1); e.wu(0x5BD9E8, 0x66 * B(e, .7)); e.wu(0x558F90, R(e, 0, 1, 1, 2, 2, 2, 3, 4, 4, 5, 5, 6), R(e, 0, 0, 1, 1, 2, 3, 5, 6)); e.b(0x552694, B(e)); e.b(0x5619E6, B(e, .3)); e.wu(0x558FE0, R(e, 0, 0, 0, 0, 0, 1, 2)); made = B(e)
    if B(e, .4): e.wu(0x558F90, 2, 1); e.wu(LM + 0x294, 3); e.wu(0x558FE0, 0)
    e.w(0x5D355C, bytes(R(e, 0, 1, 255, 255) for _ in range(25))); e.w(0x5D3578, bytes(R(e, 0, 0, 1) for _ in range(25))); e.stub('XLiveMatch_Process', 0, lambda e, a: e.wu(a[0], made)); e.stub('XFriends_IsReady', B(e, .8)); e.stub('XFriends_HasChanged', B(e)); e.stub('XFriends_Find', R(e, 0, -1)); launch(e)
    clock(e); e.wu(0x558FE8, 0x358637BD); e.wu(0x558FF0, 0, 0, R(e, 1000000, 120000000, 130000000), 0, 0); e.wu(0x559034, B(e), 5, 6); e.wu(LM + 0xB0, 30, 0); e.wi(0x37CA88, 44); e.b(0x552ACC, 3)
    quiet(e, 'XFriends_Close', 'XFriends_Refresh', 'LiveEngine_OpenFriends', 'Bandwidth_Start', 'Live_ShowAcceptedInvite', 'MatchSession_SetQosData', 'Qos_Listen', 'ClientUI_Command', 'LiveBrowse_Connect', 'LiveFriend_Connect', 'UITable_MoveSelection', 'XLiveMatch_QueryRebootSession'); return []
def relaunch(e): F(e); e.stub('Sys_RelaunchGame', fn=lambda e, a: e.log.append(('launch', [('s', e.rd(a[0], 0xC00).hex())])))
def _host(e):
    libc(e); relaunch(e); d = {}
    for n in ('SuperLauncher_LiveServerOptions', 'SuperLauncher_LiveServerCustomOptions', 'SuperLauncher_LiveServerMapList'):
        x = e.alloc(0x398); t = e.alloc(0x158); rs = rows(e, t, 7); e.wu(x + 0x380, t); d[n.encode()] = x
        for q in rs: e.wu(e.ru(q + 0xC) + 0x78, R(e, 0, 1, 2, 3, 4))
        e.wu(t + 0x9C, e.r.randrange(7))
        for q in rs: m = R(e, 'de_dust', 'random', 'de_corruption_very_long'); v = e.alloc(28); (e.w(v + 4, m.encode() + b'\0'), e.wu(v + 20, len(m), 15)) if len(m) < 16 else e.wu(v + 4, e.cstr(m), 0, 0, 0, len(m), 31); c = e.ru(q + 0xC); e.wu(c + 0x1C, v, v + 28, v + 28)
    e.stub('UI_FindDialog', lambda a: d[e.cs(a[0])]); e.stub('UITable_CollectValues', lambda a: e.late('cv%d' % a[2], '+a %d' % a[2])); e.stub('UI_AddMaxPlayers'); e.stub('MapCycle_PickRandom', 0, lambda e, a: e.w(a[1], b'cs_office\0'))
    e.stub('UICell_CopyConstruct', lambda a: a[0], lambda e, a: e.w(a[0], e.rd(a[1], 0x78))); e.stub('UICell_Destroy'); return []
def _reg(e): live(e); launch(e); quiet(e, 'XLiveMatch_SessionCreate', 'GameSession_OpenSockets'); s = e.alloc(0xE0); [e.wu(s + 8 * i, R(e, 0, 1, 1, 7), 0) for i in range(28)]; e.wu(s + 0x18, 16); e.h(s + 0x90, 65, 66, 0); return [s]
def _details(e):
    live(e); libc(e); d = e.alloc(0x398); t = e.alloc(0x158); e.wu(d + 0x380, t); e.wu(t + 0x9C, e.r.randrange(4)); e.wu(0x558F94, B(e, .95))
    for i in range(24): x = e.alloc(0x44); e.f(x, 10.6 + i, 20.3 * i); e.f(x + 0x1C, 0.5); wstr(e, 'Text%d' % i, x + 0x20, big=B(e)); e.wu(d + 0x10C + 4 * i, x)
    f = e.alloc(0x40); e.f(f + 16, 1, 1); e.wu(0x5523E8, f); e.stub('UI_FindDialog', d); e.stub('Font_GetTextExtent', 0, lambda e, a: (e.log.append(('scale', [('f', x) for x in e.rv(f + 16, 2)])), e.f(a[2], 33.4), e.f(a[3], 12.0))); e.stub('UI_DrawText', 0, lambda e, a: e.log.append(('t', [('s', wread(e, a[0]))]))); e.stub('MultiByteToWideChar', 5, lambda e, a: e.h(a[4], *e.cs(a[2])[:a[3]], 0)); return []
def conn(e): s = live(e); session(e); t, r = row(e); e.wu(t + 0x9C, R(e, -1, 0, 0, 1, 2)); quiet(e, 'GameSession_Close', 'GameSession_CancelJoin', 'GameSession_OpenSockets', 'ClientUI_Command'); e.wu(0x558F90, R(e, 1, 2, 2), R(e, 0, 1, 1, 1)); return s
def _join(e): conn(e); return [B(e)]
def hosts(e): e.stub('GameSession_JoinHost', 0, lambda e, a: e.log[-1][1].__setitem__(slice(None), [e.log[-1][1][0], e.log[-1][1][1]] + e.log[-1][1][4:19] + [('i', a[19] & 0xFFFF), ('i', a[25] & 0xFF), ('i', a[33] & 0xFF)]))
def _connect(e): conn(e); e.wu(LM + 0x2E4, 1); launch(e); e.wu(0x552084, 0); e.wu(0x552080, 0); relaunch(e); hosts(e); e.wu(0x5523B8, B(e), B(e)); return [B(e, .4), B(e, .4)]
def _friend(e): conn(e); e.wu(LM + 0x2120, 3); relaunch(e); hosts(e); e.wu(0x5523B8, B(e), B(e)); e.wu(0x55900C, 2); return []
def _joinfriend(e): conn(e); f = e.alloc(0x40); e.wu(f + 0x28, 0x31, R(e, 0x32, 0x33)); quiet(e, 'XLiveMatch_FindSession'); return [f, 2]
def _nextmap(e): live(e); e.wu(0x552084, 0); e.wu(0x552080, 0); launch(e, (5,)); e.wu(0x552084, 0); e.wu(0x552080, 0); clock(e); quiet(e, 'XLiveMatch_QueryRebootSession'); return []
def _invite(e): s = live(e); e.wu(s + 0x268, 1, 0, 0); e.wu(s + 0x370, R(e, 0x70, 0x70, 0x71), 0, R(e, 0, 0, 1)); e.wu(s + 0x264, R(e, 0, 0x10000)); e.b(s + 0x317, B(e, .3)); e.w(s + 0x3B4, b'Freund\0'); d = e.alloc(0x398); e.wu(d + 0x110, e.alloc(0x44)); e.stub('UI_FindDialog', d); loctext(e); quiet(e, 'ClientUI_Command'); e.stub('WString_Assign', 5); return []
def _slots(e): live(e); libc(e); clock(e); presence(e); e.b(0x552694, R(e, 1, 2, 2, 2)); e.wu(0x5526A4, R(e, 127999, 128000, 256000, 511999, 512000, 1023999, 1024000)); e.wu(0x557008, B(e)); e.stub('MatchSession_Update', R(e, 0, -1)); quiet(e, 'MatchSession_Listen', 'MatchSession_ForgetId', 'XNetQosListen'); return [1, 2, R(e, 0, 0, 3), R(e, 0, 0, 4)]
def _slots2(e):
    r = _slots(e); s = 'MatchSession_Listen'                      # one of the two calls was inlined: compare what both do
    a = SIGS[s][0]; [e.mc.act.pop(x, None) for x in (a, e.mc.sym.get(s), e.mc.sym.get('c2o_' + s))]; return r
def _title(e): return [R(e, -1, 0, 3, 5, 8, 19, 20, 21), e.alloc(32)]
def _index(e): return [e.cstr(R(e, 'de_airstrip', 'de_vostok', 'random', 'random_de_dust', 'cs_italy', 'de_dus', 'x'))]
def _cmd(e):
    conn(e); quiet(e, 'LiveQuickMatch_Start', 'LiveBrowse_Start', 'StandardQuery_Clear', 'LiveBrowse_Join', 'LiveBrowse_Connect', 'XNetQosRelease', 'GameSession_SendHostQuit', 'XOnlineTaskClose', 'Live_JoinFriend', 'LiveHost_Start', 'Profile_Save'); e.wu(0x552584, B(e) * 5); e.wu(0x558F34, B(e) * 6); return []
def options(e, n): t, r = table(e, n); [e.wu(e.ru(x + 0xC) + 0x78, e.r.randrange(40)) for x in r]; e.wu(t + 0x9C, 3)
def _hostcmd(e): _cmd(e); options(e, 10); return []
def _load(e): options(e, 7); e.w(0x552FA9, bytes([1, 2, 3, 0xFF, 5, 6, 7])); e.b(0x552493, 1); return []
def _reset(e): live(e); e.wu(0x552498, 0); e.w(0x558FA0, b'\1' * 56); return []
def _register(e): e.stub_addr(0x3C760, 'Cmd_AddCommand', 'v', 'c', [('s', 's'), ('s', 'p')]); return []
def _construct(e): a = e.alloc(0x2200); e.w(a, b'\xAA' * 0x21F0); quiet(e, 'MatchSession_InitAttributes'); return [a]
CASES = [case('LiveBrowse_ClearRows', _clear, n=30), case('LiveBrowse_AddRow', _add, n=2), case('LiveQuickMatch_Start', _quick, n=2), case('LiveBrowse_Start', _browse, n=10), case('LiveBrowse_Search', _search, n=30), case('Scr_F4CD0', _frame, n=1200), case('LiveHost_Start', _host, n=60), case('Live_HostMatch', _reg, n=40), case('LiveBrowse_ShowDetails', _details, n=250),
    case('LiveBrowse_Join', _join), case('LiveBrowse_Connect', _connect, n=250), case('LiveFriend_Connect', _friend, n=60), case('Live_JoinFriend', _joinfriend, n=40), case('Live_LeaveForNextMap', _nextmap, n=10), case('Live_ShowAcceptedInvite', _invite, n=60), case('Live_UpdateSlots', _slots2), case('Map_TitleFromIndex', _title, n=40), case('MapTitle_IndexFromName', _index, n=30)] + \
    [case('Cmd_' + n, _cmd, n=20) for n in ('LiveQuickMatch', 'LiveQuickMatchCancel', 'LiveOptiMatch', 'LiveOptiMatchPingSession', 'LiveOptiMatchJoinSession', 'LiveOptiMatchBrowseStop', 'LiveOptiMatchJoinCancel', 'LiveOptiMatchJoinFailed', 'LiveJoinFriendVerify', 'LiveJoinFriendCancel', 'LiveAcceptedGameInviteJoin', 'LiveAcceptedGameInviteDecline')] + \
    [case('Cmd_LiveOptiMatchHostSession', _hostcmd, n=5), case('LiveOptiMatch_LoadOptions', _load, n=5), case('LiveMatch_ResetAll', _reset, n=5), case('LiveMatch_RegisterCommands', _register, n=1)] + \
    [case('XboxUI_InitGame', _register, n=1), case('LiveBrowser_Construct', _construct, n=3)]
