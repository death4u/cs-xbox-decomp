"""the list of players over Live and the recent players (src/ui/live_players_c2.c)"""
from net22lib import *
from test_live_engine_c22 import online, wide, hidden, ON
from test_live_browser_c22 import loctext, quiet
sizes({0x0FE050: 65, 0x0FE0A0: 92, 0x0FE100: 80, 0x0FE150: 81, 0x0FE1B0: 154, 0x0FE250: 114, 0x0FE2D0: 40, 0x0FE300: 113, 0x0FFD10: 270, 0x0FFE20: 32, 0x0FFE50: 370, 0x0FFFD0: 0x1001B5 - 0xFFFD0, 0x0FEDB0: 3344})
LP, RP = 0x561AA8, 0x561B88; R = lambda e, *l: e.r.choice(l); XID = [(0x100 + i, 5) for i in range(30)]
def recent(e, a=None, n=None, cap=26, used=None):
    """the object with n players; the list goes through them in random order"""
    a = a or RP; r = e.r; n = r.choice([0, 1, 2, 5, 26]) if n is None else n; e.wu(a, 1); lk = [[0xFFFF, 0xFFFF] for _ in range(26)]; o = list(range(n)); r.shuffle(o)
    for i in range(n - 1): lk[o[i]][1] = o[i + 1]; lk[o[i + 1]][0] = o[i]
    e.h(a + 4, o[0] if n else 0xFFFF, o[-1] if n else 0xFFFF); e.wu(a + 8, n); e.h(a + 12, *[x for l in lk for x in l])
    for i in range(n): e.wu(a + 0x74 + 36 * i, *[0] * 9); e.w(a + 0x74 + 36 * i, b'Mitspieler%02d\0' % i if i % 3 else b'Kurz%d\0' % i); e.wu(a + 0x84 + 36 * i, *XID[i], 0)
    e.wi(a + 0x41C, r.choice([0x55, 0x55, 0x55, -1])); e.wu(a + 0x420, 1, 2, 3, 4, 0x56); e.b(a + 0x434, B(e)); e.wu(a + 0x438, a + 4, a + 12); e.h(a + 0x440, cap); return a, n, o
def queue(e): a, n, o = recent(e, e.alloc(0x444)); return a + 0x438, n, o
def _push(e): q, n, o = queue(e); return [q, min(R(e, n, n, 0), 25)]
def _pop(e): return [queue(e)[0]]
def _remove(e): q, n, o = queue(e); return [R(e, 0xFFFF, *(o or [3]), 25), q]
def _raw(e): a = e.alloc(0x448); e.w(a, bytes(e.r.randrange(256) for _ in range(0x448))); e.stub('CreateEvent_xb', 0x56); return [a]
def _close(e): e.stub('CloseHandle_xb'); return [recent(e, e.alloc(0x444))[0]]
def _open(e):
    a, n, o = recent(e, e.alloc(0x444)); quiet(e, 'CloseHandle_xb'); e.stub('CreateFileA', R(e, 0x57, 0x57, 0x57, 0x57, -1)); e.stub('GetFileSize', R(e, 0x41C, 0x41C, 0x41C, 0)); ver, cnt, ok, full = R(e, 1, 1, 1, 2), R(e, 3, 26, 27), B(e, .6), R(e, 0x41C, 0x41C, 0x41C, 7)
    def load(e): e.wu(a, ver); e.wu(a + 8, cnt)
    e.stub('ReadFile', ok, lambda e, x: (load(e), e.wu(x[3], full))); e.stub('GetLastError', R(e, 997, 997, 5)); e.stub('GetOverlappedResult', 1, lambda e, x: e.wu(x[2], full)); return [a, e.cstr('Tag') * B(e, .9), B(e)]
def _add(e):
    a, n, o = recent(e, cap=R(e, 26, 26, 3)); p = e.alloc(0x60); player(e, p, 7); e.wu(p + 0x34, *XID[R(e, *range(0, 28))]); e.stub('GetOverlappedResult', 1); e.stub('LivePlayersList_Update'); e.stub('WriteFile_xb', B(e)); e.stub('GetLastError', R(e, 997, 5))
    if n > 3 and B(e, .1): e.wu(a + 8, 2)
    return [a, p]
def _muted(e): s = session(e); e.wu(s + O['muteCount'], e.r.randrange(4)); [e.wu(s + O['mutes'] + 16 * i, *R(e, *XU), 0) for i in range(3)]; x = e.alloc(12); e.wu(x, *R(e, *XU), 0); return [s, x]
def _destruct(e): a = e.alloc(0xE0); libc(e); quiet(e, 'XOnlineTaskClose'); [wstr(e, 'Team%d' % (10 ** i), a + 0x2C + 28 * i) for i in range(6)]; e.wu(a + 0xDC, B(e) * 5); return [a]
def _construct(e): a = e.alloc(0xE0); e.w(a, b'\xAA' * 0xE0); e.stub_addr(0x3C760, 'Cmd_AddCommand', 'v', 'c', [('s', 's'), ('s', 'p')]); return [a]
def _column(e): e.b(0x5619C8, B(e)); return [e.r.randrange(4)]
def cellrow(e, a, name, n=4):
    """a row whose cells have one label each"""
    c = e.alloc(0x78 * n); e.wu(a, 0, e.r.randrange(8), 0, c, c + 0x78 * n, c + 0x78 * n, 0, 0)
    for k in range(n): l = wstr(e, name if k == 0 else 'Zelle%d' % k if k % 2 else 'x'); e.wu(c + 0x78 * k + 8, 0, l, l + 28, l + 28)
def table2(e, names):
    t = e.alloc(0x158); n = len(names); cap = n + e.r.randrange(2); a = e.alloc(0x20 * (cap + 1)); e.wu(t + 0x5C, 0, a if cap else 0, a + 0x20 * n if cap else 0, a + 0x20 * cap if cap else 0); [cellrow(e, a + 0x20 * i, x) for i, x in enumerate(names)]; e.wu(t + 0x9C, e.r.randrange(max(n, 1) + 1)); return t
def menu(e, n=None, table=True):
    """session, recent players, picked player, screens"""
    s = session(e, players=R(e, 0, 1, 3, 4)); online(e); a, n, o = recent(e, n=R(e, 0, 1, 2, 4, 6) if n is None else n); r = e.r; libc(e); loctext(e); front = B(e, .4); e.b(0x5619C8, front); e.wu(0x5542DC, B(e)); e.wu(ON + 0x268, 1, 0, 0)
    ps = e.ru(s + 0x38 + 4); cnt = (e.ru(s + 0x40) - ps) // 0x60 if ps else 0
    for i in range(cnt): e.wu(ps + 0x60 * i + 0x34, *R(e, *XID[:7])); e.b(ps + 0x60 * i + 0x48, r.randrange(6) << 2)
    k = R(e, *range(7)); e.wu(LP, *[0] * 9); e.w(LP, (b'Mitspieler%02d\0' % k if k % 3 else b'Kurz%d\0' % k) if B(e, .8) else b'\0'); e.wu(LP + 0x10, *XID[k], 0); e.b(LP + 0x1C, B(e, .3)); e.wu(LP + 0x20, R(e, 0, 0x40000000, 0x80000000)); e.wu(LP + 0x24, B(e, .8) * 0x66); e.b(LP + 0x28, B(e, .95), B(e, .3)); [wstr(e, ('Mannschaft%d' if i % 2 else 'T%d') % i, LP + 0x2C + 28 * i) for i in range(6)]; e.wu(LP + 0xD8, 6, 0)
    names_ = [e.cs(RP + 0x74 + 36 * i).decode() for i in range(n)]; r.shuffle(names_); names_ = names_[:r.choice([n, n, 2])] + ['Fremder'] * B(e, .5); d = {}
    def find(a):
        x = e.cs(a[0])
        return d.get(x, 0)
    for base in (0x37B040, 0x37B088):
        for i in (0, 1, 2, 3, 4, 5):
            x = e.alloc(0x398); t = e.alloc(0x44); wstr(e, 'Titel', t + 0x20); e.wu(x + 0x10C, t, t); e.wu(x + 0x380, table2(e, names_ if i == 0 else ['a', 'b', 'c', 'd', 'e', 'f', 'g'])); d[e.cs(e.ru(base + 4 * i))] = x if i in (0, 1, 2) or B(e, .8) else 0
    if not table and B(e, .1): [e.wu(d[e.cs(e.ru(b))] + 0x380, 0) for b in (0x37B040, 0x37B088)]
    e.stub('UI_FindDialog', find); e.stub('UI_LocalizeText', lambda a: wide(e, e.cs(a[0]).decode())); e.stub('XFriends_IsReady', B(e, .8)); e.stub('XFriends_HasChanged', B(e, .4)); quiet(e, 'XFriends_Refresh', 'XFriends_Close', 'ClientUI_Command'); st_ = R(e, 0, 0x40000000, 0x80000000, 0xC0000000, 5); e.stub('XFriends_Find', R(e, 0, 0, 0, -1), lambda e, a: e.wu(a[4] + 0x1C, st_))
    return s
def _show(e): menu(e); e.stub('GameSession_IsMuted', B(e)); return []
def _pick(e):
    menu(e, table=False); e.stub('PlayerOptions_Show'); return [LP]
def _start(e): menu(e, table=False); e.wu(0x561A98, B(e, .7)); quiet(e, 'LivePlayersList_Update', 'LiveEngine_OpenFriends', 'Live_StartLogon'); return []
def _shutdown(e): menu(e); return []
def _select(e): menu(e); e.stub('LivePlayersList_PickSelected', B(e, .9)); e.f(0x371BB0, R(e, 0.0, 0.0, 1.0, 2.0)); return []
def _friends(e): menu(e, table=False); e.stub('GameSession_IsMuted', R(e, 0, 0, 1)); v = R(e, 0, 1, 16, 16, 17); e.stub('GameSession_GetVoiceFlags', v); e.stub('XHVEngine_IsTalking', B(e)); e.stub('PlayerOptions_Show'); quiet(e, 'FeedbackTask_Think'); return [LP, B(e, .7)]
def _update(e): menu(e, table=False); hidden(e, wide(e, 'lokal')); quiet(e, 'LivePlayersList_PickSelected', 'Live_UpdateFriends'); return [LP]
CASES = [case('GameSession_IsMuted', _muted, n=40), case('RecentQueue_PushFront', _push, n=60), case('RecentQueue_PopFront', _pop, n=30), case('RecentQueue_PopBack', _pop, n=30), case('RecentQueue_Remove', _remove, n=100), case('RecentPlayers_Construct', _raw, n=2), case('RecentPlayers_Destruct', _close, n=10), case('RecentPlayers_Reset', _raw, n=2),
    case('RecentPlayers_Open', _open, n=100), case('RecentPlayers_Add', _add, n=120), case('LivePlayersList_Destruct', _destruct, n=10), case('LivePlayersList_Construct', _construct, n=2), case('LivePlayers_Column', _column, n=20), case('Live_UpdateFriends', _friends, n=250), dict(case('LivePlayersList_Update', _update, n=150), count=8_000_000), case('LivePlayersList_PickSelected', _pick, n=150),
    case('PlayersList_Startup', _start, n=80), case('PlayersList_Shutdown', _shutdown, n=10), case('PlayersList_Select', _select, n=300), case('PlayerOptions_Show', _show, n=120)]
