"""Xbox Live player options (src/ui/live_player_options_c2.c)"""
from ui21lib import *
sizes({0x1001C0: 0x25, 0x1001F0: 0xD4, 0x100530: 0x8B, 0x1005C0: 0xB6, 0x100680: 0xB6, 0x100740: 0xE, 0x100750: 0xBB, 0x100810: 0xBB, 0x1008D0: 0xE, 0x1008E0: 0xBB, 0x1009A0: 0x10A})
def dialog(e):
    d = e.alloc(0x400); e.wu(d + 0x10C, e.alloc(0x40), e.alloc(0x40)); l = e.alloc(0x100); it = e.alloc(0x200); e.wu(l + 0x60, it); e.wi(l + 0x9C, 7)
    for i in range(16):
        lb = e.alloc(16); e.wu(lb + 12, e.alloc(0x20)); e.wu(it + 32 * i, 0, e.r.randrange(8), 0, lb)
    e.wu(d + 0x380, l if e.r.random() < 0.8 else 0); return d
def ui(e, names=None, listed=False):
    e.b(0x5619C8, B(e)); e.wi(0x5542DC, B(e)); e.w(0x561AA8, b'Some Player\0')
    pool = [dialog(e) for i in range(4)]
    if listed:
        for d in pool:
            if not e.ru(d + 0x380): e.wu(d + 0x380, e.ru(pool[0] + 0x380) or (lambda l: (e.wu(l + 0x60, e.alloc(0x200)), l)[1])(e.alloc(0x100)))
    miss = [e.r.random() < 0.12 for _ in range(4)]; k = {}
    def f(a):
        n = e.cs(a[0]); i = k.setdefault(n, len(k)); return 0 if miss[i & 3] else pool[i & 3]
    e.stub('UI_FindDialog', f); loc = e.alloc(0x40); h = [ord(c) for c in 'Wide name'] + [0]; e.h(loc, *h[e.r.randrange(len(h)):]); e.stub('UI_Localize', loc)
    e.stub('WString_Assign', 5); e.stub('WString_AssignSub', 6); e.stub('ClientUI_Command')
def xuid(e): e.wu(0x561AB8, 0x11, e.r.randrange(2), 3)
def live(e, r):
    ui(e, listed=True); xuid(e); e.wu(0x561ACC, e.r.choice([0, 0x77, 0x77, 0x77])); e.wu(0x561AC8, e.r.getrandbits(32))
    e.stub('XFriends_Request', r(e)); e.stub('XFriends_Find', r(e)); e.stub('XFriends_Remove', r(e))
def _mute(e): e.stub('GameSession_IsMuted', B(e)); e.stub('GameSession_SetMuted'); return []
def _req(e): live(e, lambda e: e.r.choice([0, 0, 1, 0x80152002, 0x80004005])); return []
def _cancel(e): live(e, lambda e: e.r.choice([0, 0, 0, 1, 0x80004005])); return []
def players(e):
    ui(e); xuid(e); n = e.r.randrange(5); a = e.alloc(0x60 * 5); e.wu(0x554244, a, a + 0x60 * n)
    for i in range(n): e.wu(a + 0x60 * i + 0x34, 0x10 + B(e, .7), e.r.randrange(2)); e.wi(a + 0x60 * i + 0x44, 100 + i)
    return []
def _close(e): t = e.alloc(8); e.wu(t, 1, B(e) * 0x99); e.stub('XOnlineTaskClose'); return [t]
def _nop(e): ui(e); return []
def _pick(e): ui(e); return [e.r.randrange(0, 8), e.r.choice([6, 7])]
def _send(e):
    ui(e); xuid(e); e.stub('XOnlineFeedbackSend', e.r.choice([0, 1, 0x80004005]))
    e.wi(0x561B80, e.r.randrange(0, 9)); e.stub('MultiByteToWideChar', 5)
    for i in range(4): e.wi(0x561938 + 40 * i, B(e), 5, B(e))
    return []
def _think(e): ui(e); t = _close(e)[0]; e.stub('XOnlineTaskContinue', e.r.choice([0, 1, 0x1500F0, 0x1500F0, 0x80004005, 0x80004005])); e.wi(0x561B80, e.r.randrange(0, 9)); return [t]
CASES = [case('PlayerOptions_ToggleMute', _mute, n=10), case('PlayerOptions_FriendRequest', _req), case('PlayerOptions_CancelRequest', _cancel), case('PlayerOptions_SwitchTeam', players), case('PlayerOptions_KickPlayer', players), case('LiveTask_Close', _close, n=10), case('Feedback_Startup', _nop, n=60)] + \
    [case('Feedback_' + n, _nop, n=60) for n in ('GreatSession', 'GoodAttitude', 'BadName', 'Cursing', 'Screaming', 'Cheating', 'Threats')] + [case('Feedback_Pick', _pick), case('Feedback_Send', _send, mincov=70), case('FeedbackTask_Think', _think)]
