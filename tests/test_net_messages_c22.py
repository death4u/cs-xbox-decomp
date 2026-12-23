"""messages of the network session (src/ui/net_messages_c2.c)"""
from net22lib import *
# jump tables follow the code; the default case formats a debug text
sizes({0x0E88B0: 0x124, 0x0E8A20: 0x54, 0x0ECBA0: 0x135, 0x0E9FA0: 0x3C})
def msg(e, t=None): m = e.alloc(0x560); e.w(m, bytes(e.r.randrange(256) for _ in range(0x20))); e.b(m + 2, e.r.randrange(18) if t is None else t); return m
def _size(e): return [msg(e, e.r.randrange(20))]
def _cons(e): a = e.alloc(0x580); e.wu(a + 0x554, 7); e.wu(a + 0x570, 7); return [a]
def dest(e, conn=True): a = e.alloc(16); e.h(a, 2, 0x4F04); e.wu(a + 4, 0x0A000001 + e.r.randrange(2)); return a
def _send(e):
    s = session(e, conns=e.r.choice([2, 3])); m = msg(e); wire(e); e.stub('XHVEngine_RegisterRemoteTalker', lambda a: e.rs.choice([0, 1, 0x80004005])); e.b(m + 3, 2)
    return [dest(e) if B(e) else 0, m, s, B(e), B(e)]
def _find(e): wire(e); return [session(e)]
CV = dict(ded=0x377720, voting=0x377734, maxp=0x3786E8, quota=0x37BF90, quotam=0x37BFA4, rounds=0x37D6DC, preset=0x37D768, ff=0x37D498, pref=0x371BA4)
def cvars(e): [cvarf(e, a, e.r.choice([0, 0, 1, 1.75, -1, 5])) for a in CV.values()]; cvarf(e, CV['maxp'], e.r.randint(1, 16))
def _found(e):
    s = session(e); wire(e); clock(e); names(e, user=False); cvars(e); st(e, s, haveAddr=1); e.wu(0x5523B8, B(e), B(e)); e.b(0x552ACC, 2); e.wi(0x37CA88, 77); n = e.alloc(8); e.wu(n, 0x1234 + e.r.randrange(3), 0x5678); return [n, s]
def _join(e): s = session(e); names(e); wire(e); sent(e); e.wi(0x55249C, e.r.randint(1, 3)); e.wi(0x3852F8, e.r.randrange(4)); return [s, dest(e)]
def _reserve(e): r = _join(e); e.b(0x552491, B(e, .1)); U[:] = []; wire(e, [(31, 2)]); sent(e, [(31, 2)]); return [r[0], r[1]]
U = []
def _approved(e):
    s = session(e); names(e); sent(e, None); match(e); cvars(e); e.wi(0x3852F8, e.r.randrange(4)); e.wi(0x74A27C, e.r.randrange(3)); g = e.alloc(0x400); e.wu(0x552ADC, g * B(e)); [e.wu(g + 0xD0 + 4 * i, 3 * i) for i in range(21)]
    n = (e.ru(s + 0x40) - e.ru(s + 0x3C)) // 0x60; live = e.rd(s + O['live'], 1)[0]
    hostless = [(0x527, 16)] if live == 0 and False else []
    u = [(8 if False else 0x49, 3), (0x4C + 0x4C * n, 0x4C * (16 - n))] + hostless
    def f(e, a):
        b = bytearray(e.rd(a[1] + 3, 0x551)); d = b'?'
        for o, k in u: b[o:o + k] = d * k
        for o, k in ((0, 16), (0x50F, 24), (0x527, 16)):      # texts: up to their ends
            t = bytes(b[o:o + k]); z = t.find(b'\0\0' if k == 24 else b'\0'); b[o + z:o + k] = d * (k - z)
        if b[0x527:0x527 + 8] != b'Gamertag': b[0x527:0x537] = d * 16
        e.log.append(('message', [('s', e.rd(a[1], 3).hex() + ':' + bytes(b).hex())]))
    e.stub('GameSession_Send', 0, f); return [s, dest(e), 12, 101]
def _denied(e): sent(e); return [session(e), dest(e), B(e)]
def _joined(e): s = session(e); sent(e, [(0x4C, 1)]); p = e.alloc(0x60); player(e, p, 3); return [s, p]
def _start(e): sent(e); return [session(e)]
def _state(e): s = session(e); sent(e, [(4, 4), (8, 1, 0xF0)]); e.stub('GameSession_UpdateVoices'); return [s]
def _spawned(e):
    s = session(e); u = 100 + e.r.randrange(5); hit = any(e.ru(p + 0x44) == u for p in range(e.ru(s + 0x3C), e.ru(s + 0x40), 0x60)); sent(e, [(8, 1, 0xF0)] + ([] if hit else [(0, 8)])); return [s, u]
def _left(e): sent(e, [(8, 1)]); return [session(e), 11, e.r.choice([0, 1, 5])]
def _map(e):
    sent(e); match(e); s = session(e); e.stub('Sleep_xb'); e.stub('Xbox_StatsFlush'); e.wu(0x552084, B(e, .3)); e.wu(0x552080, B(e, .3)); e.w(0x5259E0, bytes(range(1, 200)))
    e.stub('Sys_RelaunchGame', fn=lambda e, a: e.log.append(('launch', [('s', e.rd(a[0], 0xC00).hex())]))); return [s, B(e), e.cstr('cs_italy')]
def _quit(e): r = _map(e); e.stub('XUI_SystemLinkEndSession'); return [r[0], B(e)]
def _leaving(e): libc(e); wire(e); sent(e); e.stub('Sleep_xb'); e.stub('XUI_SystemLinkEndSession'); return [session(e)]
def _vote(e): sent(e); return [session(e), e.r.randrange(22), e.r.randrange(22)]
def _name(e): sent(e); return [session(e), e.cstr('Somebody')]
def local(e, uid):
    """the player on this console: number uid in the game, or none"""
    p = e.player(); e.wi(0x771224, e.r.choice([0, 0, 0, 0, -1, 40])); e.engine('GetPlayerUserId', uid)
    if B(e, .1): e.wu(0x527CE8, 0)
    if B(e, .1): e.wu(e.edict(p), 1)
    if B(e, .1): e.wu(e.edict(p) + 0x7C, 0)
def _pstate(e): s = session(e); u = 100 + e.r.randrange(5); sent(e); e.stub('GameSession_UpdateVoices'); local(e, u + B(e, .3)); return [s, u, e.r.randrange(5), e.r.randrange(4)]
def _voice(e): s = session(e); k = e.r.randrange(9); wire(e); sent(e, [] if k in (2, 3) else [(8, 1, 0xF3)]); p = e.alloc(0x60); player(e, p, 1); return [s, k, p * B(e), e.r.randrange(4), 0xFFFFFF00 | e.r.randrange(256)]
def _flush(e): s = session(e); clock(e); sent(e); e.b(s + 0x70A, 7, e.r.choice([0, 0, 1, 5, 200])); return [s]
def _chat(e): r = _flush(e); e.b(r[0] + 0x70B, e.r.choice([0, 1, 3, 4, 4, 5])); e.wi(0x3A4028, B(e)); return [r[0], 0, 10, junk(e, 3)]
def _comm(e): s = session(e); e.stub('GameSession_SendVoiceState'); e.stub('GameSession_SetVoiceOutput'); st(e, s, state=e.r.choice([1, 1, 1, 0, 2])); return [s, 1, e.r.randrange(3)]
CASES = [case('NetMessage_BaseSize', _size), case('NetMessage_VoiceSize', _size), case('NetReceiver_Construct', _cons, n=5), case('GameConnection_Construct', _cons, n=5), case('GameSession_Send', _send),
    case('GameSession_SendFindGame', _find, n=30), case('GameSession_SendFoundGame', _found), case('GameSession_SendJoin', _join, n=80), case('GameSession_SendReserve', _reserve, n=80), case('GameSession_SendJoinApproved', _approved),
    case('GameSession_SendJoinDenied', _denied, n=10), case('GameSession_SendPlayerJoined', _joined, n=20), case('NetGame_SendRoundStart', _start, n=5), case('NetGame_SendRoundEnd', _state, n=30), case('GameSession_SendDeadTeamOnly', _state, n=30),
    case('GameSession_PlayerSpawned', _spawned, n=60), case('GameSession_SendPlayerLeft', _left, n=30), case('NetGame_ChangeMap', _map, n=40), case('GameSession_SendHostQuit', _quit, n=40), case('GameSession_SendLeaving', _leaving, n=20),
    case('NetGame_SendMapVote', _vote, n=20), case('GameSession_SendPlayerName', _name, n=20), case('GameSession_SendPlayerState', _pstate), case('GameSession_SendVoiceState', _voice), case('GameSession_FlushVoice', _flush, n=30),
    case('GameSession_LocalChatDataReady', _chat, n=60), case('GameSession_CommunicatorStatusUpdate', _comm, n=80), case('GameSession_VoiceMailDataReady', lambda e: [1, 2, 3, 4], n=2), case('GameSession_VoiceMailStopped', lambda e: [1, 2, 3, 4, 5], n=2)]
