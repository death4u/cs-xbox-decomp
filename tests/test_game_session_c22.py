"""the network session itself (src/ui/game_session_c2.c)"""
from net22lib import *
from test_net_messages_c22 import local
sizes({0x0E9C00: 0x2E5, 0x0E96C0: 0x381, 0x0EA380: 0x155, 0x0F0640: 0x18C})
FR = dict(E=0)
def quiet(e, *names):
    for n in names: e.stub(n)
def _construct(e):
    a = e.alloc(0x3000); e.w(a, b'\xAA' * 0x2C0C); e.stub('Cmd_AddCommand') if 'Cmd_AddCommand' in SIGS else e.stub_addr(0x3C760, 'Cmd_AddCommand', 'v', 'c', [('s', 's'), ('s', 'p')]); clock(e); freq(e); e.b(0x552490, 1); return [a]
def freq(e): e.stub_addr(0x200E3D, 'QueryPerformanceFrequency', 'i', 'r', [('s', 'o')], 1, lambda e, a: e.wu(a[0], 1000000, 0))
def wakeup(e, on=None):
    """command handlers are compared as functions"""
def _destruct(e): s = session(e); libc(e); e.stub('closesocket_xb'); st(e, s, bcast=e.r.choice([-1, 5]), direct=e.r.choice([-1, 5])); return [s]
def launch(e, modes=(2, 3, 4, 5, 6)):
    e.wu(0x552084, B(e, .15)); e.wu(0x552080, B(e, .15)); e.w(0x5259E0, bytes(e.r.randrange(256) for _ in range(0x340))); e.wi(0x5259E0, e.r.choice(modes), e.r.choice([4, 5, 6])); e.wi(0x525BE4, B(e, .8)); e.b(0x525D1D, B(e))
def _init(e):
    s = session(e); launch(e); e.b(0x5BD9C4, B(e, .1)); e.stub('XNetGetEthernetLinkStatus', e.r.choice([0, 0, 1, 3])); quiet(e, 'XUI_SystemLinkEndSession', 'ClientUI_Command', 'GameSession_Close', 'XHVEngine_EnableProcessingMode', 'XHVEngine_SetCallbackInterface'); e.wu(0x553F04, 0x1234)
    e.stub('XNetRandom', 0, lambda e, a: e.wu(a[0], 9, 8)); e.stub('XHVEngineCreate', 0, lambda e, a: (e.log.append(('params', [('s', e.rd(a[0], 36).hex())])), e.wu(a[1], 0x7788))); return [s]
def _frame(e):
    s = session(e); st(e, s, state=e.r.randrange(13), joinState=e.r.randrange(11), chatMode=B(e), talker=B(e), muteTask=B(e) * 0x91, muteGet=B(e) * 0x92, recvCount=2, interTime=e.r.choice([99000, 99500, 99499, 100001]), pubOpen=1, isHost=B(e, .7)); e.b(0x55230D, B(e)); e.wu(0x74A27C, B(e, .7)); e.b(0x552488, B(e, .8))
    e.wu(s + O['recv'], *range(1, 9)); t = clock(e); e.stub('XOnlineTaskContinue', e.r.choice([0x1500F0, 0x1500F0, 0])); quiet(e, 'XOnlineTaskClose', 'XHVEngine_SetProcessingMode', 'GameSession_ApplyMuteList', 'GameSession_UpdateVoices', 'NetCable_Check', 'XHVEngine_DoWork', 'Live_UpdateSlots', 'GameSession_RunGame', 'GameSession_RunBrowse', 'GameSession_RunConnect', 'CL_OnDisconnect', 'SessionScreen_HostFull', 'SessionScreen_LiveConnectionLost'); sent(e)
    for a in vec(e, s + 0x6B8, 0x10, e.r.randrange(4)): e.wu(a, 1, 2, 100000 - e.r.choice([0, 30000, 30001, 50000])); e.b(a + 12, B(e))
    d = e.alloc(0x398); tb = e.alloc(0x158); rows(e, tb, 5); e.wu(d, e.cstr(e.r.choice(['SuperLauncher_MainScreen', 'SuperLauncher_MainScreen', 'SuperLauncher_MainScreenX', 'x']))); e.wu(d + 0x380, tb); e.wu(0x5523D4, d * B(e, .8)); return [s]
def _show(e): s = session(e); st(e, s, state=e.r.randrange(8, 13)); e.b(0x552488, B(e, .8)); quiet(e, 'CL_OnDisconnect', 'SessionScreen_HostFull', 'SessionScreen_LiveConnectionLost'); return [s]
def linked(e, s):
    """players of the game behind the players of the session"""
    out = []; e.engine('GetPlayerUserId', lambda a: 100 + (a[0] >> 4) % 3)
    for p in range(e.ru(s + 0x3C), e.ru(s + 0x40), 0x60):
        if B(e, .85): o = e.player(deadflag=e.r.randrange(4)); e.set(o, 'CBasePlayer', m_iTeam=e.r.choice([-1, 0, 1, 2, 3])); e.wu(p + 0x54, o); out.append(o)
    e.wi(0x771224, e.r.choice([0, 0, 1, 40])); return out
def _changed(e): s = session(e); o = linked(e, s); quiet(e, 'GameSession_SendPlayerState', 'GameSession_PlayerSpawned'); st(e, s, local=e.r.choice([0] + o)); return [s]
def _dead(e): s = session(e); linked(e, s); quiet(e, 'GameSession_SendPlayerState'); return [s]
def _run(e):
    s = session(e); linked(e, s); quiet(e, 'GameSession_SendChangedPlayers', 'GameSession_SendDeadPlayers', 'GameSession_SendPlayerState', 'XHVEngine_GetLocalTalkerStatus', 'GameSession_FlushVoice'); st(e, s, cable=B(e, .9), dead=B(e))
    for n in ('Broadcast', 'Direct', 'Streams', 'JoinStream'): e.stub('GameSession_Receive' + n, B(e, .05))
    timer(e, s, 'voiceTimer', [0, 0.05, 0.1, 0.11, 0.2]); e.wu(0x5D352C, B(e), B(e)); e.wu(0x5BD9C0, e.r.choice([0, 1, 29, 30])); return [s]
def timer(e, s, name, values): a = s + O[name]; t = int(e.r.choice(values) * 1000000); clock(e); e.wu(a, 0x358637BD); now = 5000 + (3 << 32) - (t if t else 0); r = B(e, .8); e.wu(a + 8, now & 0xFFFFFFFF, now >> 32) if r else e.wu(a + 8, 0, 0); e.wu(a + 16, 0 if r else t, 0, r)
def _browse(e):
    s = session(e, found=e.r.choice([0, 1, 2, 4, 52] if B(e, .1) else [0, 1, 2, 4])); libc(e); timer(e, s, 'browse', [0.5, 1, 1.5, 2, 2.5, 3, 3]); cells(e); unstub(e, 'UITable_Clear'); e.stub('GameSession_ReceiveBroadcast', B(e, .05)); quiet(e, 'GameSession_SendFindGame', 'GameSession_ConnectTo', 'ServerBrowser_Reset')
    e.wu(0x551854, B(e)); e.b(0x37AF7C, B(e, .3), B(e, .3)); st(e, s, secure=B(e), connectTo=B(e, .8)); e.stub('UI_Localize', lambda a: loc(e, a)); n = e.r.randrange(4); t, r = table(e, n); [e.wu(x, e.cstr('befehl') * B(e, .3)) for x in r]
    for i, h in enumerate(vec(e, s + 0x28, 0x7C, n, null=n == 0)): hostinfo(e, h, e.r.randrange(4))
    fs = list(range(e.ru(s + 0x1C), e.ru(s + 0x20), 0x7C)); [e.wu(f, 0x99, 0x98) for f in fs if B(e, .3)]
    ips = [e.rd(f + 0x20, 4) for f in fs]; e.wu(0x552068, e.cstr('+connect ' + e.r.choice(['%d.%d.%d.%d' % tuple(i) for i in ips] + ['9.9.9.9']))); e.wu(0x5BD9BC, e.r.choice([0, 6, 7])); return [s]
def loc(e, a): t = e.cs(a[0]); w = e.late('w' + t.decode(), ''); x = e.on.get('W' + t.decode()) or e.on.setdefault('W' + t.decode(), e.alloc(64)); e.h(x, *t, 0); return x
def net(e, s, bad=(0, 0, 0, 0x99)):
    quiet(e, 'closesocket_xb', 'listen_xb', 'XNetConnect', 'XNetUnregisterKey', 'WSAStartup_xb', 'setsockopt_xb'); e.stub('socket_xb', lambda a: e.rs.choice([0x90, 0x91, 0x92, -1 if min(bad) != max(bad) else 0x93])); e.stub('WSAGetLastError_xb', 10055)
    ad = lambda e, a: e.log.append(('address', [('i', a[0]), ('s', e.rd(a[1], 16).hex())])); e.stub('bind_xb', 0, ad); e.stub('connect_xb', 0, ad); e.stub('ioctlsocket_xb', 0, lambda e, a: e.log.append(('arg', [('i', e.ru(a[2]))])))
    e.stub('XNetXnAddrToInAddr', lambda a: e.rs.choice(bad), lambda e, a: e.wu(a[2], 0x0A000077)); e.stub('XNetInAddrToString', 0, lambda e, a: e.w(a[1], b'10.0.0.77\0')); e.stub('XNetRegisterKey', lambda a: e.rs.choice(bad)); e.stub('GameSession_LogError')
def _connect(e):
    s = session(e); st(e, s, state=e.r.choice([3, 4, 5, 6, 7, 8, 9]), joinState=e.r.choice([3, 4, 5, 6, 7, 8, 9]), joining=B(e, .4)); timer(e, s, 'connect', [1, 20, 20.1, 25] if B(e, .4) else [1]); net(e, s); quiet(e, 'ClientUI_Command', 'GameSession_CancelConnect', 'GameSession_CancelJoin', 'GameSession_ReceiveStreams', 'GameSession_ReceiveJoinStream', 'GameSession_SendReserve', 'GameSession_SendJoin')
    e.stub('Socket_Select', 1, lambda e, a: (e.wu(a[2], B2(e, .7)), e.wu(a[3], B2(e, .2)))); e.stub('XNetGetConnectStatus', e.r.randrange(5)); e.wu(0x558F90, *e.r.choice([(2, 6), (2, 5), (5, 1), (5, 2), (1, 1)])); return [s]
def B2(e, p): return int(e.rs.random() < p)
def _connectto(e): s = session(e, hosts=3); mal(e); names(e); clock(e); net(e, s); h = e.alloc(0x7C); hostinfo(e, h, 9); return [s, h * B(e), e.r.randrange(3)]
def _join(e):
    s = session(e); names(e); clock(e); net(e, s); h = e.alloc(0x7C); hostinfo(e, h, 9); f = [e.r.randint(1, 3)]; st(e, s, live=B(e, .3))
    def fr(e, a):
        f[0] -= 1
        if not f[0]: st(e, s, state=e.r.choice([1, 9, 10, 11]))
    e.stub('GameSession_Frame', 0, fr); return [B(e), s] + list(struct.unpack('<31I', e.rd(h, 0x7C))) + [B(e)]
def _cancel(e): s = session(e); clock(e); net(e, s); st(e, s, joining=B(e)); [e.wu(s + O[n] + 8, 77, 1, 5, 0, B(e)) for n in ('browse', 'connect')]; return [s]
def _mutes(e): s = session(e); quiet(e, 'XOnlineMutelistStartup', 'XOnlineMutelistGet'); names(e); st(e, s, muteTask=B(e, .3)); return [s]
def _voice(e): s = session(e); clock(e); quiet(e, 'XHVEngine_RegisterLocalTalker', 'XHVEngine_SetProcessingMode', 'XHVEngine_GetLocalTalkerStatus', 'GameSession_StartMuteList', 'GameSession_SetVoiceOutput', 'GameSession_SetVoiceMask'); st(e, s, talker=B(e)); e.b(0x552F9F, 0xFF, e.r.randrange(3), 7, 90); return [s]
def _close(e): s = session(e); mal(e); clock(e); net(e, s); quiet(e, 'XHVEngine_UnregisterLocalTalker', 'XHVEngine_UnregisterRemoteTalker'); n = e.r.randrange(4); e.stub('XHVEngine_GetRemoteTalkers', 0, lambda e, a: (e.wu(a[1], n), e.wu(a[2], *range(12)))); st(e, s, talker=B(e), keyReg=B(e), bcast=e.r.choice([-1, 7]), direct=e.r.choice([-1, 7])); [e.wu(s + O[k] + 8, 77, 1, 5, 0, B(e)) for k in ('browse', 'connect')]; return [s]
def _open(e):
    s = session(e); st(e, s, cable=B(e, .9), netStarted=B(e), bcast=e.r.choice([-1, 7]), direct=e.r.choice([-1, 7])); launch(e); net(e, s, bad=(0,) if B(e, .7) else (0, 1)); e.stub('XNetStartup', 0, lambda e, a: e.log.append(('p', [('s', e.rd(a[0], 9).hex())]))); e.stub('XNetRandom', 0, lambda e, a: e.wu(a[0], 1234)); e.stub_addr(0x22D580, 'srand', 'v', 'c', [('s', 'i')]); return [s]
def _setid(e): session(e, players=4); return [105, 1 + e.r.randrange(4) if B(e, .8) else 7, 0, 0, 10]
def _setid2(e): r = _setid(e); s = SES; [e.wu(p + 0x4C, 0x0A000001 + i // 2) for i, p in enumerate(range(e.ru(s + 0x3C), e.ru(s + 0x40), 0x60))]; return r
def _drop(e): session(e); quiet(e, 'GameSession_SendPlayerLeft', 'GameSession_UpdateVoices'); e.stub('GameSession_RemovePlayer', 1); return [100 + e.r.randrange(6), B(e)]
def _setplayer(e): s = session(e); u = 100 + e.r.randrange(5); local(e, u + B(e, .3)); return [s, u, 0x7777]
def _exempt(e): session(e); p = e.ru(SES + 0x3C); [e.wu(a + 0x40, e.r.randrange(2)) for a in range(p, e.ru(SES + 0x40), 0x60)]; return [e.cstr(e.r.choice(['Player0', 'Player1', 'Player2', 'HostName', 'HostNamf', 'P', ''])) if B(e, .95) else 0]
def _free(e): mal(e); return [session(e)]
def _log(e): s = session(e); e.wi(s + 4, e.r.choice([-1, 5])); e.stub('CreateFileA', e.r.choice([-1, 6, 6])); e.stub('WriteFile_xb', 1, lambda e, a: e.log.append(('t', [('s', e.rd(a[1], a[2]).hex())]))); e.stub('FlushFileBuffers_xb'); return [s, e.cstr('XNetFoo'), e.r.choice([-1, 10055])]
CMD = ['+map de_dust2 +maxhumanplayers 8 +mp_buytime 1.5\n', '+map random+mp_roundtime 3', '+mp_winlimit', 'mp_buytime 0.25 +mp_timelimit -5', '+map cs_italy\nx']
def cmd(e, c): e.wu(0x552068, e.cstr(c))
def _cfg(e): cmd(e, e.r.choice(CMD)); return [e.alloc(80), e.cstr(e.r.choice(['map', 'mp_buytime', 'mp_winlimit', 'mp_timelimit', 'mp_roundtime', 'nothing']))]
def _cfgv(e): a = _cfg(e); return [a[0], a[1], 1]
def _f0640(e):
    s = session(e); clock(e); launch(e); st(e, s, connectTo=B(e, .9), state=e.r.randrange(3)); quiet(e, 'BusyLoop_Tick', 'GameSession_SendFindGame'); f = [e.r.randint(1, 3)]; hd = not e.ru(0x552084) and not e.ru(0x552080)
    def fr(e, a):
        f[0] -= 1
        if not f[0]: st(e, s, state=e.r.choice([1, 9, 10, 11]))
    e.stub('GameSession_Frame', 0, fr); e.stub('GameSession_ConnectTo', 0, lambda e, a: e.log.append(('host', [('s', (e.rd(a[1] + 8, 0x3C) if hd else b'').hex()), ('i', e.ru(a[1] + 0x5C) & 0xFF), ('i', e.ru(a[1] + 0x44) & 0xFFFF)]))); return [s]
KEYS = ('mp_buytime mp_dedicated_server mp_freezetime mp_friendlyfire mp_gametype maxhumanplayers mp_player_voting mp_maxrounds mp_winlimit mp_roundtime mp_startmoney mp_timelimit mp_track_stats friendSlots bot_quota bot_difficulty mp_difficulty').split()
MAPS = 'de_airstrip de_aztec de_chateau de_cbble de_corruption de_dust de_dust2 de_fastline cs_havana de_inferno cs_italy cs_miami cs_militia cs_office de_piranesi de_prodigy de_stadium de_tides de_truth de_vostok random de_dustx cs_ownmap'.split()
def _cvars(e):
    s = session(e); st(e, s, keyReg=B(e, .05)); names(e); clock(e); opt = {'mp_track_stats', 'bot_quota', 'bot_difficulty'}; m = e.r.choice(MAPS)
    cmd(e, ('+map ' + m + ' ' if B(e, .95) or e.rd(s + O['live'], 1)[0] else '') + ' '.join('+%s %s' % (k, e.r.choice(['0', '1', '2', '12', '-1'])) for k in KEYS if k not in opt or B(e)))
    for n in ('XNetCreateKey', 'XNetRegisterKey'): e.stub(n, e.r.choice([0, 0, 0, 0x99]), (lambda e, a: e.wu(a[0], 1, 2)) if n[4] == 'C' else None)
    e.stub_addr(0x22D313, 'swprintf', 'i', 'c', [('s', 'o'), ('s', 'p'), ('s', 'p')], 4, lambda e, a: e.h(a[0], *[e.r.randrange(65, 80) for _ in range(16)])); e.stub('MapTitle_IndexFromName', 5)
    quiet(e, 'GameSession_LogError', 'lstrcpyW_xb', 'Live_Frame', 'Scr_F4CD0', 'Session_F79F0', 'Live_ProcessHost', 'BusyLoop_Tick'); f = [e.r.randrange(3)]; e.wu(0x559008, f[0] == 0)
    def sl(e, a):
        f[0] -= 1
        if f[0] == 0: e.wu(0x559008, 1)
    e.stub('Sleep_xb', 0, sl); e.stub('Live_HostMatch', 0, lambda e, a: e.log.append(('setup', [('s', e.rd(a[0], 0xD0).hex()), ('s', e.rd(a[0] + 0xD8, 8).hex())]))); e.stub('MultiByteToWideChar', 5, lambda e, a: e.h(a[4], *e.cs(a[2])[:a[3]], 0))
    e.stub('Live_SetPresence', 0, lambda e, a: e.log.append(('p', [('i', e.rd(a[i], 1)[0]) for i in range(3)]))); e.wu(0x556E38, *range(20, 26)); return [s]
def _poll(e): s = session(e); timer(e, s, 'addrTimer', [0.1, 0.25, 0.26, 1]); st(e, s, haveAddr=B(e, .1), waitAddr=B(e, .9)); quiet(e, 'GameSession_StartVoice', 'listen_xb'); e.stub('XNetGetTitleXnAddr', e.r.choice([0, 1, 2]), lambda e, a: e.wu(a[0], 9, 9)); return [s]
def _selected(e):
    n = e.r.choice([0, 1, 3]); s = session(e, hosts=n); libc(e); e.b(0x552490, B(e, .7)); t, r = table(e, max(n, 1)); e.wu(t + 0x9C, e.r.randrange(max(n, 1))); e.stub('GameSession_JoinHost')
    if B(e): [wstr(e, 'de_corruption_long', e.ru(e.ru(x + 12) + 0xFC)) for x in r]
    F(e); e.stub('Sys_RelaunchGame', fn=lambda e, a: e.log.append(('launch', [('s', e.rd(a[0], 0xC00).hex())]))); return [s]
def F(e):
    e.stub_addr(0x238F72, 'unlink', 'i', 'c', [('s', 's')]); e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], 0x88); e.stub_addr(0x22D6C6, 'fwrite', 'i', 'c', [('s', 's'), ('s', 'i'), ('s', 'i'), ('s', 'p')]); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')])
def _setup(e):
    s = session(e); launch(e); st(e, s, keyReg=B(e, .05)); names(e); quiet(e, 'GameSession_Init', 'GameSession_OpenSockets'); e.wu(0x552068, e.cstr(e.r.choice(['+map x', '+connect 1.2.3.4', '+connect 0.0.0.0'])) * B(e, .9)); return [B(e), s, B(e)]
CASES = [case('GameSession_Construct', _construct, n=3), case('GameSession_Destruct', _destruct, n=30), case('GameSession_Init', _init), case('GameSession_Frame', _frame), case('GameSession_F04C0', _show, n=30), case('GameSession_SendChangedPlayers', _changed), case('GameSession_SendDeadPlayers', _dead, n=60), case('GameSession_RunGame', _run),
    case('GameSession_RunBrowse', _browse), case('GameSession_RunConnect', _connect, n=500), case('GameSession_ConnectTo', _connectto, n=60), case('GameSession_JoinHost', _join, n=100), case('GameSession_CancelConnect', _cancel, n=30), case('GameSession_CancelJoin', _cancel, n=30), case('GameSession_StartMuteList', _mutes, n=40), case('GameSession_StartVoice', _voice, n=60), case('GameSession_Close', _close, n=60),
    case('GameSession_OpenSockets', _open), case('GameSession_SetUserIdByAddress', _setid2, n=40), case('GameSession_DropPlayer', _drop, n=60), case('GameSession_SetPlayer', _setplayer), case('IsIdleKickExempt', _exempt), case('GameSession_FreeHosts', _free, n=30), case('GameSession_FreePlayers', _free, n=30), case('GameSession_LogError', _log, n=30),
    case('Xbox_GetConfigString', _cfg, n=80), case('Config_GetInt', _cfgv, n=80), case('Config_GetFloat', _cfgv, n=80), case('GameSession_F0640', _f0640, n=100), case('GameSession_ReadCvars', _cvars), case('GameSession_PollAddress', _poll, n=80), case('GameSession_ConnectSelected', _selected, n=60), case('GameSession_F1770', _setup)]
