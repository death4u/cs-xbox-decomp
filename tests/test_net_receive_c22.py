"""what the network session does with the messages of others (src/ui/net_receive_c2.c)"""
from net22lib import *
from test_session_voice_c22 import voice, presence, accounts
from test_net_messages_c22 import local
sizes({0x0ED9D0: 0x255, 0x0EDFC0: 0x2F7, 0x0EE820: 0x320, 0x0EEC50: 0x1E3, 0x0EEE40: 0x2C4})
CODES = {0: 13, 1: 0x82, 2: 0x2A, 3: 0x552, 4: 2, 5: 0x4F, 6: 10, 7: 2, 8: 10, 9: 11, 10: 4, 11: 3, 12: 2, 13: 2, 14: 3, 15: 0x11, 16: 2, 17: 2}
def wmsg(t, payload=b''): p = payload.ljust(CODES[t] - 1, b'\0'); return struct.pack('<HB', CODES[t], t) + p
def _bc(e):
    s = session(e); st(e, s, bcast=e.r.choice([0x51, 0x51, -1])); t = e.r.randrange(3); m = wmsg(t); n = e.r.choice([len(m), len(m), len(m) - 1, 0, -1])
    e.stub('recv_xb', n, lambda e, a: e.w(a[1], m)); e.stub('GameSession_HandleBroadcast', 0, lambda e, a: e.log.append(('m', [('s', content(e, a[1]))]))); return [s]
def frm(e, a): e.log.append(('from', [('s', e.rd(a[1], 16).hex())])); e.log.append(('m', [('s', content(e, a[0]))]))
def _direct(e):
    s = session(e); st(e, s, direct=e.r.choice([0x51, 0x51, -1])); n = [e.r.randrange(4)]; last = e.r.choice([0, -1])
    def got(e, a): e.w(a[1], wmsg(e.r.randrange(18))); e.h(a[4], 2, 0x4F04 + n[0]); e.wu(a[4] + 4, 77 + n[0])
    def ret(a): n[0] -= 1; return last if n[0] < 0 else 20
    e.stub('recvfrom_xb', ret, got); e.stub('GameSession_HandleMessage', 0, frm); return [s]
def stream(e, parts=None):
    """recv_xb delivers a message in pieces, or errors"""
    t = e.r.choice([2, 6, 7, 9, 13]); m = wmsg(t, bytes([1] * 60)); e.stub('WSAGetLastError_xb', 10035); return m
def _receive(e):
    m = stream(e); a = e.alloc(0x560); k = e.r.choice([0, 0, 1, 2, 3, 5, len(m) - 1, len(m)]); e.w(a, m[:k]); e.wu(a + 0x554, k)
    def rd(e, x): i = x[1] - a; e.w(x[1], m[i:i + x[2]].ljust(x[2], b'\0') if x[2] < 0x600 else b'')
    e.stub('recv_xb', lambda x: e.rs.choice([x[2], x[2], x[2], 1, -1]), rd); return [a, 0x60]
def _streams(e):
    s = session(e, conns=e.r.choice([0, 1, 3])); mal(e); st(e, s, isHost=B(e, .6)); n = [e.r.randrange(3)]
    def acc(a): n[0] -= 1; return -1 if n[0] < 0 else 0x70 + n[0]
    e.stub('accept_xb', acc, lambda e, a: (e.h(a[1], 2, 0x1234), e.wu(a[1] + 4, 0x0B000001 + n[0], 0, 0))); e.stub('NetReceiver_Receive', lambda a: e.rs.randrange(2)); wire(e); e.stub('GameSession_HandleMessage', 0, lambda e, a: e.log.append(('from', [('s', e.rd(a[1], 16).hex())])))
    return [s]
def _jstream(e): return _streams(e)
def _hbc(e): m = e.alloc(0x560); e.b(m + 2, e.r.randrange(4)); e.stub('GameSession_OnFindGame'); e.stub('GameSession_OnFoundGame'); return [SES, m]
def _hm(e):
    m = e.alloc(0x560); e.b(m + 2, e.r.randrange(20)); e.b(m + 3, 5)
    for n in ('Join', 'JoinApproved', 'JoinDenied', 'PlayerJoined', 'VoiceState', 'Voice', 'PlayerLeft', 'ReserveAnswer', 'ChangeMap', 'HostQuit', 'Leaving', 'MapVote', 'PlayerName', 'PlayerState'): e.stub('GameSession_On' + n)
    e.stub('VoiceManager_Update'); e.stub('Xbox_GetMapPath', e.cstr('maps')); e.stub('Xbox_PlayMapAmbience'); return [m, e.alloc(16), SES]
def _answer(e):
    s = session(e); e.b(0x552490, B(e, .1)); a = e.alloc(4); e.b(a, B(e), 1, 2); e.stub('ClientUI_Command'); [e.stub('GameSession_' + n) for n in ('CancelConnect', 'CancelJoin', 'ConnectSelected')]; clock(e); e.wu(s + O['connect'] + 24, B(e))
    st(e, s, joining=B(e), acceptOnly=B(e)); e.wu(0x558F90, *e.r.choice([(2, 6), (2, 5), (5, 1), (5, 2), (1, 1)])); return [s, a]
def room(e): cvarf(e, 0x377720, e.r.choice([0, 1])); cvarf(e, 0x3786E8, e.r.randint(1, 8))
def _find(e): s = session(e); st(e, s, isHost=B(e, .9)); room(e); f = e.alloc(12); e.wu(f, 0x1234 + e.r.randrange(4), 0x5678, 0x54 if B(e) else 0x43C); e.stub('GameSession_SendFoundGame'); return [s, f]
def _found(e):
    s = session(e, found=e.r.choice([0, 1, 2, 49, 50])); mal(e); st(e, s, isHost=B(e, .1)); names(e); f = e.alloc(0x90); e.w(f, bytes(e.r.randrange(1, 256) for _ in range(0x81))); e.wu(f, 0x1234 + B(e, .1), 0x5678); e.w(f + 0x64, b'Box\0'); return [s, f]
def pad(e):
    """the padding of the new HostInfo is stack garbage"""
    n = e.ru(SES + 0x20)
    if n: [e.b(n - 0x7C + o, 0) for o in (0x73, 0x7A, 0x7B)]
def join(e, reserve=0): j = e.alloc(0x40); e.w(j, b'Gast\0'); e.wu(j + 0x10, 0x21, 0x22, 0); e.b(j + 0x1C, e.r.randrange(4), e.r.randrange(5), reserve, B(e), e.r.randrange(2)); e.wu(j + 0x21, 0x1234 + e.r.randrange(3), 0x5678); return j
def frm2(e): f = e.alloc(16); e.h(f, 2, 0x4E04); e.wu(f + 4, 0x0A000001 + e.r.randrange(4)); return f
def _reserve(e): s = session(e); mal(e); room(e); clock(e); sent(e, None, by_type={10: ()}); e.stub('closesocket_xb'); e.stub('Live_UpdateSlots'); e.wu(0x5523B8, B(e), B(e)); return [s, join(e), frm2(e)]
def ans(e, a):
    ok = e.rd(a[1] + 3, 1)[0]; e.log.append(('answer', [('i', ok), ('s', e.rd(a[1] + 4, 2).hex() if ok else '')]))
def _reserve2(e): r = _reserve(e); e.stub('GameSession_Send', lambda a: e.rs.choice([-1, 0, 6]), ans); return r
def _slot(e): s = session(e); room(e); return [s, e.alloc(4), e.r.randrange(5)]
def info(e, off): 
    def f(e, a): b = bytearray(e.rd(a[off], 0x4C)); b[0x49] &= 15; b[0x4A:0x4C] = b'??'; e.log.append(('player', [('s', bytes(b[b.index(0):]).hex())]))
    return f
def common(e):
    e.stub('GameSession_RegisterTalker', 0, info(e, 1)); e.stub('GameSession_ApplyMuteList'); e.stub('GameSession_UpdateVoices'); e.stub('GameSession_LogError'); e.stub('XHVEngine_GetLocalTalkerStatus'); e.stub('GameSession_StartVoice'); e.stub('Live_SetPresence', 0, lambda e, a: e.log.append(('p', [('i', e.rd(a[0], 1)[0]), ('i', e.rd(a[1], 1)[0])]))); accounts(e)
def trans(e): e.stub('XNetXnAddrToInAddr', lambda a: e.rs.choice([0, 0, 0, 0, -1]), lambda e, a: e.wu(a[2], 0x0A000005))
def _join(e):
    s = session(e, conns=4); mal(e); room(e); names(e); common(e); e.wi(0x37AF78, e.r.choice([5, 0, -1])); e.stub('GameSession_OnReserve'); e.stub('GameSession_SendJoinDenied'); e.stub('closesocket_xb'); e.stub('Live_UpdateSlots'); e.stub('GameSession_SendVoiceState', 0, info(e, 2)); local(e, 105); e.wi(0x3852F8, 2)
    ad = [e.r.randrange(2) + 1 for _ in range(9)] if B(e, .5) or not e.ru(s + 0x3C) else struct.unpack('<9I', e.rd(e.ru(s + 0x3C) + 0x10, 36)); e.stub('XNetInAddrToXnAddr', lambda a: e.rs.choice([0, 0, 0, 0, -1]), lambda e, a: e.wu(a[1], *ad))
    e.stub('GameSession_SendPlayerJoined', 0, info(e, 1)); e.stub('GameSession_SendJoinApproved'); st(e, s, headset=B(e)); return [s, join(e, B(e, .1)), frm2(e)]
def tail(e):
    """bytes that the original leaves from its stack in the last player: the two pads, the unused half of the talker byte"""
    n = e.ru(SES + 0x40)
    if n:
        a = n - 0x60; e.b(a + 0x4A, 0, 0); e.b(a + 0x49, e.rd(a + 0x49, 1)[0] & 15); z = e.rd(a, 16); i = z.find(b'\0'); e.w(a + i, bytes(16 - i)) if i >= 0 else 0; e.b(a + 0x5D, 0, 0, 0)
def allpads(e): [e.b(a + 0x5D, 0, 0, 0) for a in range(e.ru(SES + 0x3C), e.ru(SES + 0x40), 0x60)]
def _approved(e):
    s = session(e); mal(e); names(e); common(e); trans(e); st(e, s, isHost=B(e, .1), talker=B(e)); e.stub('XHVEngine_RegisterLocalTalker'); e.stub('XHVEngine_SetProcessingMode'); a = e.alloc(0x560); e.w(a, bytes(e.r.randrange(256) for _ in range(0x551)))
    for i in range(17): player(e, e.alloc(0x60), i)
    for i in range(17): b = e.alloc(0x60); player(e, b, i); e.w(a + 0x4C * i, e.rd(b, 0x4C))
    e.b(a + 0x50C, e.r.randrange(4)); e.h(a + 0x50F, 65, 66, 0); e.w(a + 0x527, b'Wirt\0'); e.b(a + 0x537, B(e), B(e), B(e), B(e), B(e)); return [s, a, frm2(e)]
def _joined(e):
    s = session(e); mal(e); common(e); trans(e); presence(e); j = e.alloc(0x50); b = e.alloc(0x60); player(e, b, 9); x = e.rd(b, 0x4C)
    if e.ru(s + 0x3C) and B(e): x = x[:16] + e.rd(e.ru(s + 0x3C) + 0x10, 36) + x[52:]
    e.w(j, x); e.b(j + 0x4D, B(e)); return [s, j]
def _vstate(e):
    s = session(e, players=e.r.choice([0, 3, 4])); st(e, s, isHost=B(e, .7), openAll=B(e)); sent(e); e.stub('GameSession_UpdateVoices'); wire(e); m = e.alloc(12); e.wu(m, 10 + e.r.randrange(4), e.r.choice([-1, 10, 11, 12, 13])); e.b(m + 8, e.r.randrange(10) << 4 | 3); return [s, m, frm2(e)]
def _voice(e):
    s = session(e, players=4); voice(e); e.stub('XHVEngine_SubmitIncomingVoice'); f = frm2(e); p = e.player(); e.stub('PF_GetPlayerEdictByUserID', e.r.choice([0, e.edict(p), e.edict(p)])); e.stub('GetClassPtr_CBasePlayer', p * B(e, .8)); e.engine('IndexOfEdict', e.r.choice([0, 1, 17, 18, -1]))
    e.stub('CL_PlayerIndexFromUserID', e.r.choice([0, 1, 17, 18, -1])); e.wu(0x5431C0, e.fn('GetClientTime', 'f', val=3.5)); v = e.alloc(64); e.b(v, e.r.randrange(4)); return [s, v, f]
def _left(e): s = session(e); presence(e); accounts(e); e.stub('GameSession_RemovePlayer'); e.stub('SessionScreen_HostKicked'); e.stub('GameSession_UpdateVoices'); m = e.alloc(12); e.wu(m, 10 + e.r.randrange(4), e.r.randrange(3)); e.b(m + 9, B(e)); return [s, m]
def _map(e):
    s = session(e); [e.stub(n) for n in ('SessionScreen_HostChangeMap', 'Xbox_StatsFlush', 'Sleep_xb', 'Live_LeaveForNextMap', 'Map_NameFromIndex', 'SessionScreen_HostQuitting', 'XUI_SystemLinkEndSession')]; e.wu(0x552084, B(e, .3)); e.wu(0x552080, B(e, .3)); e.w(0x5259E0, bytes(range(1, 200)))
    e.stub('Sys_RelaunchGame', fn=lambda e, a: e.log.append(('launch', [('s', e.rd(a[0], 0xC00).hex())]))); c = e.alloc(4); e.b(c, 5, B(e)); return [c, s]
def _quit(e): _map(e); return []
def _leaving(e): s = session(e); e.stub('SV_KickUserID'); a = e.alloc(4); e.b(a, 10 + e.r.randrange(5)); return [s, a]
def _vote(e):
    n = e.r.choice([19, 20, 20, 21, 0]) ; d = e.alloc(0x398); t = e.alloc(0x158); e.wu(d + 0x380, t); rows = e.alloc(0x20 * 22); e.wu(t + 0x60, rows if n else 0, rows + 0x20 * n if n else 0)
    for i in range(22): c = e.alloc(0xF0); e.wu(rows + 0x20 * i + 0xC, c, c + 0xF0); e.wu(c + 0x78, e.r.choice([-1, 0, 1, 15, 16, 17]))
    v = e.alloc(4); k = lambda: e.r.randint(0, n) if n else 0; e.b(v, k(), k()); e.wu(0x5523B8, B(e), B(e)); e.stub('UI_FindDialog', d); return [v]
def _pname(e): e.wi(0x7D6D4C, B(e, .2)); e.wi(0x5529EC, 77); return [e.cstr('Name') * B(e)]
def _pstate(e): s = session(e); e.stub('GameSession_UpdateVoices'); m = e.alloc(12); e.wu(m, 10 + e.r.randrange(5), 107); e.b(m + 8, e.r.randrange(256)); return [s, m]
CASES = [case('GameSession_ReceiveBroadcast', _bc, n=80), case('GameSession_ReceiveDirect', _direct, n=60), case('NetReceiver_Receive', _receive), case('GameSession_ReceiveStreams', _streams, n=100), case('GameSession_ReceiveJoinStream', _jstream, n=60),
    case('GameSession_HandleBroadcast', _hbc, n=20), case('GameSession_HandleMessage', _hm, n=120), case('GameSession_OnReserveAnswer', _answer), case('GameSession_OnFindGame', _find), case('GameSession_OnFoundGame', _found, n=100, setup_after=pad), case('GameSession_OnReserve', _reserve2), case('GameSession_TakeSlot', _slot),
    case('GameSession_OnJoin', _join, setup_after=tail), case('GameSession_OnJoinApproved', _approved, setup_after=allpads), case('GameSession_OnJoinDenied', lambda e: [session(e)], n=10), case('GameSession_OnPlayerJoined', _joined, setup_after=allpads), case('GameSession_OnVoiceState', _vstate), case('GameSession_OnVoice', _voice), case('GameSession_OnPlayerLeft', _left),
    case('GameSession_OnChangeMap', _map, n=40), case('GameSession_OnHostQuit', _quit, n=3), case('GameSession_OnLeaving', _leaving, n=40), case('GameSession_OnMapVote', _vote), case('GameSession_OnPlayerName', _pname, n=20), case('GameSession_OnPlayerState', _pstate, n=80)]
