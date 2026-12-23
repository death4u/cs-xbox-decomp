"""the leaderboards of Xbox Live (src/ui/live_leaderboard_c2.c)"""
from net22lib import *
from test_live_engine_c22 import online, wide, ON
from test_xlive_c22 import vtab, closing
from test_live_browser_c22 import loctext, quiet
sizes({0x0F78B0: 95, 0x0F7910: 222, 0x0FB300: 0x79D, 0x0FBBC0: 0x37F, 0x0FBF40: 0x746, 0x0F79F0: 0x3602})
LB = 0x5590A8; R = lambda e, *l: e.r.choice(l)
def board(e, s=None, n=None, ranks=False, tasks=False):
    """the leaderboard object, with n friends / lines loaded"""
    s = s or LB; online(e); e.wu(ON + 0x268, 1, 0, 0); r = e.r; n = r.randrange(15) if n is None else n; e.wu(s, vtab(e)); closing(e); e.wu(s + 8, n); e.wu(s + 0x6E88, 2, 0); e.wu(s + 0x7D0C, n + r.choice([0, 0, 3, 60]) * (n > 0 or B(e)), n, 0); e.wu(s + 0x7CFC, 2, 0, 50, 7); e.wu(0x5616AC, 0x66)
    base = r.choice([1, 1, 5]); me = r.randrange(n + 2)
    for i in range(n):
        st_ = s + 0x988 + 0x100 * i; e.w(st_, bytes(r.randrange(100) for _ in range(0x100))); e.wu(st_ + 8, r.choice([1983] if ranks else [1983, 1983, 1983, 5])); e.wu(st_ + 0xF8, base + i if ranks else r.choice([0, r.randrange(1, 90), 7]))
        u = (0x70, 0, R(e, 0, 0, 1)) if i == me else (0x100 + i, 3, 0); e.wu(s + 0xC + 0x18 * i, *u, 10 + i, 16, st_); e.wu(s + 0x71F0 + 28 * i, *u); e.w(s + 0x71FC + 28 * i, b'Spieler%d\0' % i)
    e.wu(s + 0x7D44, 2); e.wu(s + 0x7D70, 2, r.choice([1, 1, 0xB, 0xB])); [e.wu(s + 0x71D8 + 4 * i, r.choice([0, 2, 2]), 0x34) for i in range(3)]; e.wu(s + 0x7D54, r.choice([0, 1, 2]), r.choice([0, 2]), r.choice([0, 2])); e.wi(s + 0x85EC, r.choice([-1, 1, 1, base]), r.choice([1, 1, 2, base + r.randrange(16)]), r.choice([9999, 1, 2, 100, 5]))
    for i in range(15):
        a = s + 0x7F10 + 0x70 * i; e.wu(a, 5, 0x70, 0, 0); e.wu(a + 0x20, i, *[r.randrange(300) for _ in range(9)]); e.wu(a + 0x50, r.randrange(3), r.randrange(5)); e.wi(a + 0x60, *r.choice([(0, 0), (900, 0), (900, 0), (5, 1), (-6, -1)])); e.wu(a + 0x6C, 0xABCD)
    e.wi(s + 0x8608, 0x358637BD); e.wu(s + 0x8610, 0, 0, 0, 0, 0); e.b(0x552FC4, B(e), r.randrange(5), r.randrange(3)); e.wi(0x37B018, r.choice([-1, n, n, 0])); e.wu(s + 0x7D78, 0); return s
def dialogs(e):
    """the three screens in the list of all screens"""
    out = []
    for i, name in enumerate(('SuperLauncher_LiveLeaderboardDisplay', 'SuperLauncher_LiveLeaderboardOptions', 'SuperLauncher_LiveLeaderboardDisplayDetails')):
        d = e.alloc(0x398); t = e.alloc(0x158); e.wu(d, e.cstr(name)); e.wu(d + 0x380, t); e.wu(t + 0x9C, e.r.randrange(8), 0); out.append(d)
        for k in range(33): x = e.alloc(0x44); e.f(x, 10 + k, 20.5 + k); e.f(x + 0x10, *[0.5] * 4); e.wu(d + 0x10C + 4 * k, x)
        rs = rows(e, t, 7)
        for r in rs: b = [wstr(e, 'Alt%d' % k) for k in range(3)]; c = e.ru(r + 0xC); e.wu(c + 0x78 + 8, 0, b[1], b[1] + 28, b[1] + 28)
        if i == 0: e.wu(t + 0x5C, 0, 0, 0, 0)
    for a, b in zip([0x5523D0 - 0x378] + out, out + [0]): e.wu(a + 0x378, b)
    return out
def frames(e, n=None, hit=lambda e: None):
    """a frame of Live as stubs; after n frames hit() is done"""
    n = [e.r.randrange(4) if n is None else n]; quiet(e, 'Scr_F4CD0', 'LiveEngine_Render', 'Sleep_xb'); e.stub('Session_F79F0'); dev = e.alloc(0x1A20); sf = e.alloc(0x20); put(e, 0x316FE8, struct.pack('<I', dev)); e.wu(dev + 0x1A14, sf); e.wu(sf, 0x50000 + B(e), 0, 0, 0, 0, 0); e.wu(0x561720, 0)
    def f(e, a):
        n[0] -= 1
        if n[0] < 0: hit(e)
    e.stub('Live_Frame', 0, f)
def _init(e): s = e.alloc(0x8630); e.w(s, b'\xAA' * 0x8628); return [s]
def _destruct(e): board(e); dialogs(e); quiet(e, 'UIRow_Destroy'); libc(e); return [LB]
def _clear(e): s = board(e); libc(e); e.stub('UIRow_Destroy'); n = e.r.randrange(4); e.wu(s + 0x7D78, n, *[e.alloc(32) * B(e, .8) for _ in range(n)]); t = e.alloc(0x158); e.wu(t + 0x9C, 5); e.wu(t + 0x120, 5); return [t * B(e), s]
def _rank(e): return [board(e), e.r.randrange(8)]
def _me(e): return [board(e)]
def _start(e): s = board(e); clock(e); e.wu(s + 0x85A0, R(e, 0, 0, 1, 2)); e.stub('XLiveStats_ReadStart', 0, users); return [s, B(e)]
def users(e, a): e.log.append(('users', [('s', e.rd(a[2], 12 * a[0]).hex()), ('s', e.rd(a[3], 4 * a[0]).hex())]))
def screen(e):
    dialogs(e); libc(e); clock(e); loctext(e); c = e.alloc(0x78 * 4); quiet(e, 'UITable_MoveSelection', 'Leaderboard_Request', 'ClientUI_Command'); e.stub('UIRow_AddLabel', 0, lambda e, a: (e.log.append(('cell', [('s', wread(e, a[2]))])), e.wu(a[0] + 0xC, c, c, c)))
    e.stub('XFriends_Find', R(e, 0, 0, -1), lambda e, a: e.w(a[4], bytes(12) + b'Freund' + b'%x' % a[1] + b'\0'))
def write(e, a): e.log.append(('record', [('s', e.rd(a[0], 0x48).hex()), ('s', e.rd(a[0] + 0x50, 8).hex()), ('s', e.rd(a[0] + 0x60, 8).hex())]))
def _frame(e):
    board(e, ranks=B(e, .7)); s = LB; screen(e); e.stub('XLiveStats_Process'); e.stub('XLiveStats_ReadStart', 0, users); e.stub('XLiveStats_WriteStart', 0, write); e.stub('Leaderboard_ReportRound', 0, lambda e, a: e.log[-1][1].__setitem__(5, ('i', 0)))
    e.wu(s + 0x7D70, R(e, 2, 2, 2, 2, 1), R(e, 0, 0, 1, 1, 1, 5, 10, 10, 11, 11, 11, 11)); e.wu(s + 0x6E88, R(e, 1, 2, 2, 2, 3)); e.wu(s + 0x7CFC, R(e, 1, 2, 2, 3)); e.wu(s + 0x7D44, R(e, 1, 2, 2, 2, 3)); e.wu(s + 0x85E4, R(e, 0, 0, 1)); e.b(s + 0x85E9, B(e, .3)); [e.wu(s + 0x85A4 + 4 * i, R(e, 0, 0, 1, 2)) for i in range(15)]; e.wu(s + 0x85A0, R(e, 0, 1, 1, 2)); e.b(s + 0x85E0, B(e), B(e)); e.wu(s + 0x8618, R(e, 0, 1990000, 2010000), 0, 0); e.wi(0x37B01C, R(e, -1, 0, 2)); [e.wu(0x5270C8 + 4 * i, i) for i in range(20)]
    if e.ru(s + 0x7D74) == 1: e.wu(s + 0x6E88, 2)
    if e.ru(s + 0x7D0C) and B(e, .3): e.wu(s + 0x7D10, 0)
    return [s]
def _think(e): board(e); dialogs(e); e.wu(0x560E1C, R(e, 0, 1, 1, 11, 5)); e.stub('MultiByteToWideChar', 5, lambda e, a: e.h(a[4], *e.cs(a[2])[:a[3]], 0)); e.stub('UI_DrawText', 0, lambda e, a: e.log.append(('t', [('s', wread(e, a[0]))]))); return []
def _report(e):
    s = board(e); r = e.r; clock(e, step=R(e, 1, 1, 3000)); e.b(0x5BD9DC, B(e)); e.wu(0x5D35B8, B(e)); e.f(0x5D3598, 1e-6); e.wu(0x5D35B0, 0); e.f(0x37BF60, R(e, 0, 0.5, 0.9, 1, 1.9, 2, 3)); e.wu(0x527058, *[r.randrange(40) for _ in range(24)]); e.wu(0x5270B8, B(e, .2)); e.wu(0x554E80, r.randrange(4)); e.wu(s + 0x85A0, R(e, 0, 1, 1, 2, 2)); e.b(s + 0x85E0, B(e), B(e)); e.wu(s + 0x6E88, R(e, 1, 2))
    def hit(e):
        if e.ru(s + 0x6E88) == 1: e.wu(s + 0x6E88, 2)
        else: e.wu(s + 0x71D8, 2, 0, 0, 0, 0); e.wu(s + 0x7D54, 2, 2, 2)
    frames(e, hit=hit); k = [0]
    def wr(e, a): write(e, a); k[0] += 1; e.wu(s + 0x71D8 + 4 * a[1], 1)
    e.stub('UTIL_GetPlayerStats'); e.stub('GetSystemTimeAsFileTime', 0, lambda e, a: e.wu(a[0], 0x111, 0x222)); e.stub('XLiveStats_WriteStart', 0, wr); e.stub('XLiveStats_LeaderReset', 0, lambda e, a: (e.log.append(('u', [('s', e.rd(a[0], 12).hex())])), e.wu(s + 0x7D54 + 4 * a[2], 1)))
    return [s, B(e), R(e, 1, 2, 2), B(e), r.randrange(-3, 4), e.alloc(4)]
def _load(e): board(e); dialogs(e); e.wu(0x5616AC, B(e) * 5); e.stub('LiveEngine_OpenFriends', 0); return []
def _request(e):
    s = board(e, ranks=True); n = [e.r.randrange(4)]; frames(e)
    def ready(a): n[0] -= 1; return int(n[0] < 0)
    e.stub('XFriends_IsReady', ready); e.stub('XFriends_GetCount', e.r.randrange(5)); e.stub('XFriends_Get', 0, lambda e, a: e.wu(a[2], 0x100 + a[1], 3, 4)); e.stub('XLiveStats_ReadStart', 0, users); e.stub('XLiveStats_LeaderCountEnumerate'); e.stub('XLiveStats_LeaderBoardEnumerate', 0, lambda e, a: e.log.append(('pivot', [('s', e.rd(a[4], 12).hex() if a[4] else '-')])))
    return [B(e, .3), B(e, .4), B(e, .3), B(e, .3)]
def _details(e): e.wu(0x370670, 0x23523C, 0x234EE9, 0x234F4E, 0x234E91, 0x234F34, 0x23523C); s = board(e, n=R(e, 9, 12, 20), ranks=True); screen(e); e.stub('UI_LocalizeText', lambda a: wide(e, e.cs(a[0]).decode())); e.b(s + 0x85EA, B(e, .1)); e.wu(s + 0x7D74, R(e, 1, 1, 11)); e.wu(s + 0x85EC, 1, R(e, 1, 2, 4)); [e.wu(0x5270C8 + 4 * i, (i * 3) % 9) for i in range(20)]; [e.wu(s + 0x988 + 0x100 * i + 0x58, 0) for i in range(5) if B(e)]; return []
def _available(e): session(e, players=e.r.randrange(9)); e.wu(0x559008, B(e, .9)); e.wu(0x556E78, *R(e, (0, 0), (1, 0), (0, 1))); return []
def game(e): board(e); session(e); e.wu(0x561A98, B(e, .9)); e.b(0x5524A0, B(e), B(e), B(e)); e.wu(0x552084, B(e, .1)); e.wu(0x552080, B(e, .1)); e.wu(0x5259E0, R(e, 3, 5, 5, 4)); e.b(0x561690, B(e, .7)); e.b(0x56168B, 1); e.wu(0x554E80, e.r.randrange(4))
def _sstart(e): game(e); e.stub('Leaderboard_ReadStart'); return []
def _flush(e): game(e); [e.wu(LB + 0x71D8 + 4 * i, B(e)) for i in range(3)]; frames(e, hit=lambda e: e.wu(LB + 0x71D8, 2, 2, 0)); unlive(e); e.stub('Leaderboard_ReportRound', 0, lambda e, a: e.log[-1][1].__setitem__(5, ('i', 0))); e.stub('Leaderboard_ReadStart'); return [B(e)]
def unlive(e): e.stub('Live_Render')
def _fade(e): clock(e); e.wu(0x5C9660, B(e)); e.f(0x5C9640, 1e-6); e.wu(0x5C9648, 0, 0, R(e, 1500000, 6000000), 0, 0); e.f(0x5BD9D8, R(e, 0, 1, 3)); return [R(e, 9999, 1, 2), R(e, 0.0, 1.0, 5.0)]
CASES = [case('Leaderboard_Init', _init, n=2), case('Leaderboard_Construct', _init, n=2), case('Leaderboard_Destruct', _destruct, n=10), case('Leaderboard_ClearRows', _clear, n=30), case('Leaderboard_FindRank', _rank, n=40), case('Leaderboard_FindMe', _me, n=40), case('Leaderboard_ReadStart', _start, n=20), case('Session_F79F0', _frame, n=500),
    case('Leaderboard_Think', _think, n=30), case('Leaderboard_ReportRound', _report, n=400), case('Leaderboard_LoadOptions', _load, n=10), case('Leaderboard_Request', _request, n=300), case('Leaderboard_ShowDetails', _details, n=100), case('Xbox_StatsAvailable', _available, n=60), case('Xbox_StatsStart', _sstart, n=80), case('Xbox_StatsFlush', _flush, n=200), case('Xbox_StartRoundEndFade', _fade, n=60)]
