"""Xbox Live: signing in, UIX, headsets (src/ui/live_engine_c2.c)"""
from net22lib import *
from test_session_voice_c22 import presence
from test_game_session_c22 import launch, F
sizes({0x0F36B0: 0x14C, 0x0F2AD0: 0x85, 0x0F2B60: 0x15, 0x0F2B80: 0x23, 0x0F2BB0: 0x14, 0x0F2BD0: 0xA, 0x0F2EA0: 0x31, 0x0F3000: 0x6F, 0x0F30B0: 0xE, 0x0F30C0: 0x2D, 0x0F3CE0: 0x489, 0x0F3B30: 0x19C, 0x0F4530: 0x238})
ON = 0x5616D0
def quiet(e, *names):
    for n in names: e.stub(n)
def online(e, at=None):
    s = ON if at is None else at; r = e.r; e.wu(s, 0x340E18); e.wu(s + 0x188, 0x9900 * B(e, .9)); e.wu(s + 0x248, r.randrange(32)); e.b(s + 0x2F8, B(e), B(e)); e.wu(s + 0x3C8, B(e, .7)); e.b(s + 0x314, B(e), B(e, .3)); e.b(s + 0x3D0, B(e)); e.b(s + 0x3C4, B(e)); e.wu(s + 0x304, B(e) * 0x44)
    for i in range(4): e.w(s + 0x24C + 40 * i, b'Tag%d' % i); e.wu(s + 0x25C + 40 * i, 0x70 + i, i, r.choice([0, 0, 0, 0x10000, 1])); e.wu(s + 0x268 + 40 * i, B(e, .7), B(e), B(e, .2))
    e.wu(s + 0x2EC, r.randrange(16), r.randrange(16)); e.wi(0x3852F8, r.randrange(4)); return s
def _online(e): return [online(e)]
def ui(e): quiet(e, 'UI_CloseAll', 'ClientUI_Command', 'S_Play2D', 'LiveMatch_ResetAll', 'LiveEngine_SetProperty', 'LiveEngine_Reboot', 'LiveEngineTask_Close', 'XOnlineTaskClose', 'LiveEngine_LogOff'); e.stub('UI_Localize', lambda a: wide(e, e.cs(a[0]).decode() if a[0] else '-')); e.stub('UI_LocalizeText', lambda a: wide(e, e.cs(a[0]).decode()))
def wide(e, t): k = 'W' + t; x = e.on.get(k) or e.on.setdefault(k, e.alloc(64)); e.h(x, *[ord(c) for c in t], 0); return x
def _tasks(e): ui(e); a = e.alloc(0x400); e.wu(a, B(e) * 5, B(e) * 6, 3); e.wu(a + 0x308, B(e) * 5, B(e) * 6, 3); e.stub('XBFont_Destroy'); return [a]
def _app(e): a = e.alloc(0x400); e.w(a, b'\xAA' * 0x3D8); return [a]
def _cmds(e): online(e); ui(e); quiet(e, 'Live_Init', 'GameSession_F1770', 'Live_StartLogon', 'Live_LaunchDownloader', 'Live_LogOff', 'Live_ManageFriends'); return []
def _launch(e): F(e); e.stub('Sys_RelaunchGame', fn=lambda e, a: e.log.append(('launch', [('s', e.rd(a[0], 0xC00).hex())]))); return []
def _start(e):
    online(e); ui(e); launch(e, (4, 5, 5, 5)); e.wu(0x525BE0, B(e, .8)); t = clock(e, step=3000); quiet(e, 'Live_Init', 'Live_StartLogon', 'Scr_F4CD0', 'Session_F79F0', 'Live_Render', 'BusyLoop_Tick', 'Sleep_xb'); n = [e.r.randrange(6)]; e.wu(ON + 0x3C8, B(e, .1)); e.b(ON + 0x3D0, B(e, .9)); hit = e.r.choice([0x3C8, 0x3C8, 0x3D0])
    def fr(e, a):
        n[0] -= 1
        if n[0] == 0: e.wu(ON + 0x3C8, hit == 0x3C8); e.b(ON + 0x3D0, 0)
    e.stub('Live_Frame', 0, fr); return []
def _friend(e): online(e); x = e.alloc(12); e.wu(x, 1, 2, 3); e.stub('XOnlineFriendsRequest'); return [x]
def _info(e): online(e); e.wu(ON + 0x268, 1, 0, 0); printf(e); return []
def _add(e):
    online(e); e.stub('Live_AddFriend', 0, lambda e, a: e.log.append(('x', [('s', e.rd(a[0], 12).hex())]))); e.wi(0x4253E8, e.r.choice([4, 4, 4, 3, 5])); e.wu(0x4251A8, *[e.cstr(x) for x in ('addFriend', '12', '-7', '99')]); e.wu(0x378558, e.fn('argc')); e.wu(0x37855C, e.fn('argv', 'v', 'p', cb=(lambda e, a: e.wu(a[0], 9)) if B(e, .1) else None)); return []
def font(e): f = e.alloc(0xC0); e.f(f + 12, 24.0); a = e.alloc(12); e.wu(a, 0x340E2C, f, 0x112233); return a
def _height(e): return [font(e), e.r.choice([0, 24, 36, 0x80000001])]
def _draw(e): e.stub('Font_DrawText'); sg = SIGS['Font_DrawText']; e.mc.hook(sg[0], e._mk('Font_DrawText', 'i', sg[3], 'r', None, 0)); return [font(e), wide(e, 'abc'), e.r.choice([0, 100, 0x90000000]), e.r.choice([50, 0xF0000000]), e.r.choice([0, 200, 0x80000000])]
def _extent(e): e.stub('Font_GetTextExtent', 0, lambda e, a: (e.f(a[2], 12.7), e.f(a[3], -3.5))); return [font(e), wide(e, 'abc'), e.alloc(4), e.alloc(4)]
def _construct(e): a = _app(e)[0]; quiet(e, 'CXBFont_Construct', 'Live_LogOff', 'LiveMatch_RegisterCommands'); e.stub_addr(0x3C760, 'Cmd_AddCommand', 'v', 'c', [('s', 's'), ('s', 'p')]); return [a]
def _init(e):
    s = online(e); mal(e); ui(e); e.wu(s + 0x4C, 5 * B(e, .1)); e.wu(0x553614, 6, 7); e.wu(0x551854, B(e)); f = junk(e, 0x2E); e.wu(0x5523E8, f); n = e.r.randrange(4); xs = [(0x10 + i, i, 0) for i in range(4)]
    e.stub('UI_GetLanguageName', lambda a: a[0], lambda e, a: (e.wu(a[0] + 4, 0x67), e.wu(a[0] + 20, 2, 15)) if B2(e, .7) else e.wu(a[0] + 4, e.alloc(8), 0, 0, 0, 20, 31)); e.stub('XGetDeviceEnumerationStatus_xb', [1] * e.r.randrange(3) + [0]); e.stub('XOnlineStartup'); e.stub('XOnlineGetUsers', 0, lambda e, a: (e.wu(a[1], n), [(e.wu(a[0] + 0x70 * i, *xs[i]), e.w(a[0] + 0x70 * i + 12, b'Freund%d\0' % i)) for i in range(n)]))
    e.stub('XOnlineFriendsGetAcceptedGameInvite', e.r.choice([0, 0, 1]), lambda e, a: [e.wu(a[0] + 0x6C + 12 * i, *e.r.choice(xs + [(0, 0, 0), (9, 9, 9)])) for i in range(4)]); e.stub('GetLanguage_xb', e.r.randrange(9)); e.stub('UIXCreateLiveEngine', e.r.choice([0, 1]), lambda e, a: e.wu(a[2], 0x9911)); e.stub('SoundEngine_CreateUIXPlugin', e.r.choice([0, 0, 0, -1]), lambda e, a: e.wu(a[1], 0x9922))
    quiet(e, 'LiveEngine_SetFontPlugin', 'LiveEngine_SetAudioPlugin', 'LiveEngine_EnableFeature'); return [s]
def B2(e, p): return int(e.rs.random() < p)
def flags4(e, a): e.log.append(('flags', [('i', e.rd(a[i], 1)[0] if a[i] else 7) for i in range(4)] + [('s', e.rd(a[6], 8).hex() if a[6] else '-')]))
def _logoff(e): s = online(e); ui(e); e.wu(0x5616AC, B(e) * 0x88); e.stub('Live_SetPresence', 0, flags4); return [s]
def _shutdown(e): s = online(e); ui(e); e.stub('LiveEngine_StartLogOffTask', e.r.choice([0, 0, -1]), lambda e, a: e.wu(a[2], 0x55)); e.stub('LiveEngineTask_Continue', [0] * e.r.choice([0, 1, 3, 120]) + [1]); quiet(e, 'Live_Frame', 'Live_Render', 'Sleep_xb', 'LiveEngine_Release'); return [s]
def _status(e):
    s = online(e); ui(e); e.wu(s + 0x3D4, e.r.randrange(8)); e.stub('Live_FindSignedInUser', e.cstr('Tag')); e.stub('WString_Assign', 5, lambda e, a: e.log.append(('t', [('s', e.rd(a[1], 2 * a[2]).hex())])))
    def ctor(e, a): t = b''; [t := t + e.rd(a[1] + 2 * i, 2) for i in range(40) if t[-2:] != b'\0\0']; e.log.append(('c', [('s', t.hex())]))
    e.stub('WString_ConstructText', lambda a: a[0], ctor); e.mc.act.pop(SIGS['UI_LocalizeWide'][0], None); w = wide(e, 'lokal'); hidden(e, w); return [e.alloc(28), e.alloc(28)]
def hidden(e, w): s = SIGS['UI_LocalizeWide']; e.stub_addr(s[0], 'UI_LocalizeWide', 'p', 'c', [], w); [e.mc.hook(e.mc.sym[n], e._mk('UI_LocalizeWide', 'p', [], 'c', None, w)) for n in ('UI_LocalizeWide', 'c2o_UI_LocalizeWide') if n in e.mc.sym]
def _open(e): s = online(e); ui(e); return [s]
def friends(e, cmds):
    n = e.r.randrange(5); t, r = table(e, n); [e.wu(x, e.cstr(e.r.choice(cmds))) for x in r]; return t
def _frame(e):
    s = online(e); ui(e); e.wu(0x551CBC, B(e, .3)); e.b(0x5BD9F8, B(e)); e.w(0x3852FC, bytes(range(1, 89))); [e.wu(0x38504C + 0xE0 * i, B(e, .7)) for i in range(4)]; quiet(e, 'LiveEngine_SetInput', 'Live_HandleExit', 'Live_SetFriendsLabel', 'Live_UpdateHeadsets', 'Live_UpdateFriends'); fl = e.r.randrange(32); e.stub('LiveEngine_DoWork', 0, lambda e, a: e.wu(a[1], fl))
    e.stub('LiveEngine_GetNotifications', 0, lambda e, a: e.wu(a[3], B2(e, .3) << 16 | B2(e, .3) << 17)); e.b(s + 0x301, B(e)); e.stub('UI_IsDialogOpen'); e.wu(s + 0x310, B(e, .6)); e.stub('LiveDownload_Continue', 0, lambda e, a: e.wu(a[0] + 8, 1 + int(e.rs.random() * 4))); libc(e); friends(e, ['!downloadContent', '!DownloadContent', 'x', 'y']); return [s]
def _label(e):
    s = online(e); libc(e); launch(e, (1, 2, 3, 4, 4, 4, 5, 5, 5)); cvarf(e, 0x377720, B(e)); e.b(0x554344, B(e), B(e, .7)); t = friends(e, ['!manageFriends', '!LiveAware', 'x', 'y', 'z']); a = [wide(e, x) for x in ('a', 'bb')]; e.wu(s + 0x2FC, a[0]); d = e.ru(0) if False else None
    if B(e, .1): e.stub('UI_FindDialog', e.alloc(0x398))
    e.b(s + 0x2F8, B(e, .2)); return [a[B(e, .9)], s]
def _exit(e):
    s = online(e); ui(e); names(e); launch(e, (1, 4, 5, 5, 3)); e.wu(0x551854, B(e)); us = e.alloc(0x70 * 4); [(e.wu(us + 0x70 * i, 0x20 * B(e, .7), 0, e.r.choice([0, 0, 0, 1, 0x10000])), e.w(us + 0x70 * i + 12, b'Neu%d\0' % i)) for i in range(4)]
    why = e.r.choice([1, 1, 1, 2, 2, 2, 3, 4, 5, 6, 7, 0, 8]); f = e.r.choice([0x3A5A30, 0x3A5A30, 0x3A5978]); hr = e.r.choice([0, 0x80151005, 0x80151080, 0x80151081, 0x80151082]); e.stub('LiveEngine_GetExitInfo', 0, lambda e, a: e.wu(a[1], f, why, hr, us)); e.b(0x552FA1, B(e)); e.b(0x385410, 5, 5)
    e.stub('XOnlineGetServiceInfo', e.r.choice([0, -1])); e.stub('XGetDevices_xb', lambda a: e.rs.randrange(16)); e.stub('Live_SetPresence', 0, flags4); quiet(e, 'GameSession_Init', 'LiveDownload_Start', 'RecentPlayers_Open', 'GameSession_StartMuteList', 'SessionScreen_LiveConnectionLost', 'SessionScreen_LiveConnectionLostSurvivable', 'Live_LogOff', 'Live_OpenMainScreen', 'Live_JoinFriend', 'GameSession_SendHostQuit'); e.stub('UI_IsDialogOpen', B(e)); e.wu(0x5619A0, 7); return [s]
def _logon(e): s = online(e); ui(e); e.stub('LiveEngine_StartFeature', e.r.choice([0, 1, -1]), lambda e, a: e.log.append(('p', [('s', e.rd(a[2], e.ru(a[2])).hex())]))); return [s, e.r.randrange(4), 0x1234]
def _dash(e): s = online(e); e.stub('D3DDevice_PersistDisplay'); e.stub('XOnlineGetLogonState', 0, lambda e, a: e.wu(a[0], 1, 2)); e.stub('Xbox_LaunchDownloader', 0, lambda e, a: e.log.append(('l', [('s', e.rd(a[0], 0xC00).hex())]))); return [s]
def _manage(e): s = online(e); r = _logon(e); e.stub('Live_StartLogon'); return [s]
def _render(e):
    s = online(e); e.wu(s + 0x50, B(e, .3) * 0x99); d = e.alloc(0x1A18); f = e.alloc(0x20); e.u.mem_write(0x316FE8, struct.pack('<I', d)); e.wu(d + 0x1A14, f); e.wu(f, e.r.choice([0x50000, 0x50001, 0x40000]), 0, 0, 0, 0, B(e, .7) * e.alloc(0x20)); quiet(e, 'LiveEngine_Render'); return [s]
def _presence(e): online(e); presence(e); p = lambda: (lambda a: (e.b(a, B(e)), a)[1])(e.alloc(4)) if B(e, .8) else 0; x = e.alloc(8); e.wu(x, 5, 6); return [p(), p(), p(), p(), ON, e.r.randrange(4), x * B(e)]
def _headsets(e): s = online(e); presence(e); e.stub('XGetDeviceChanges_xb', lambda a: e.rs.randrange(2), lambda e, a: (e.wu(a[1], e.rs.randrange(16)), e.wu(a[2], e.rs.randrange(16)))); return [s]
CASES = [case('Live_SignedInXuid', _online, n=40), case('Live_SignedInUserIndex', _online, n=40), case('LiveDownload_Stop', _tasks, n=10), case('XOnline_Destruct', _tasks, n=10), case('XBApplication_Construct', _app, n=2)] + [case(n, _cmds, n=20) for n in ('Cmd_EnterLive', 'Cmd_SilentLogon', 'Cmd_DownloadContent', 'Cmd_LogoffLive', 'Cmd_ManageFriends', 'Cmd_LiveUIXReboot', 'Cmd_LiveUIXRebootCancel')] + \
    [case('Cmd_LaunchCSWithLive', _launch, n=2), case('Cmd_LaunchLauncherWithLive', _launch, n=2), case('GameSession_F2CF0', _start), case('Live_AddFriend', _friend, n=20), case('Cmd_PrintUserInfo', _info, n=5), case('Cmd_AddFriend', _add, n=40), case('LiveFont_SetHeight', _height, n=20), case('LiveFont_SetColor', lambda e: [font(e), 5], n=2), case('LiveFont_DrawText', _draw, n=40), case('LiveFont_GetTextExtent', _extent, n=3),
    case('XOnline_Construct', _construct, n=2), case('Live_Init', _init, n=100), case('Live_LogOff', _logoff, n=60), case('Live_Shutdown', _shutdown, n=40), case('Live_GetStatusText', _status, n=60), case('Live_OpenMainScreen', _open, n=8), case('Live_Frame', _frame), case('Live_SetFriendsLabel', _label), case('Live_HandleExit', _exit, n=300), case('Live_StartLogon', _logon, n=30), case('Live_LaunchDownloader', _dash, n=10),
    case('Live_ManageFriends', _manage, n=40), case('Live_Render', _render, n=60), case('Live_SetPresence', _presence, n=100), case('Live_UpdateHeadsets', _headsets)]
