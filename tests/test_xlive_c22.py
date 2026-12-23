"""XLiveMatch and XLiveStats (src/ui/xlive_match_c2.c, xlive_stats_c2.c)"""
from net22lib import *
from test_live_engine_c22 import online
def quiet(e, *names):
    for n in names: e.stub(n)
def text(e, a):
    if not a: return '-'
    b = b''
    while b[-2:] != b'\0\0' or len(b) & 1: b += e.rd(a + len(b), 2)
    return b.hex()
def vtab(e): t = e.alloc(16); e.wu(t, e.fn('Error', 'v', 'ii', 't', cb=lambda e, a: e.log.append(('text', [('s', text(e, a[2]))]))), e.fn('Log', 'v', 'iii', 't'), e.fn('OnSessionCreated', 'v', '', 't')); return t
def closing(e): quiet(e, 'XOnlineTaskClose', 'XNetQosRelease', 'StandardQuery_Clear', 'MatchSession_InitAttributes', 'MatchSession_Destruct', 'MatchSession_SetQosData')
ANY = [0xFFFFFFFF, 0x7FFFFFFF]
def match(e):
    s = e.alloc(0x2180); r = e.r; e.wu(s, vtab(e)); closing(e); e.wu(s + 0x288, 32, 0x5500 * B(e, .8)); e.wu(s + 0x290, r.randrange(5), r.randrange(4)); e.wu(s + 0x210, r.choice([0, 1, 1, 1, 2, 6, 6])); e.wu(s + 0x2E4, r.randrange(3), r.randrange(5), 0, B(e) * 0x33); e.wu(s + 0x1FDC, r.randrange(4)); e.wu(s + 0x2110, r.randrange(6)); e.wu(s + 0x211C, B(e, .7) * 0x44)
    e.wu(s + 0x40, 0x71, 0x72); e.b(0x552694, r.randrange(3)); q = e.alloc(0x20); e.wu(q, 1, B(e, .2)); e.b(q + 8, r.randrange(16)); e.h(q + 0x14, 20, 30); e.wu(q + 0x18, 128000, 256000); e.wu(0x552698, q * B(e, .8)); e.wu(0x552584, q * B(e)); e.wu(0x55269C, 9, 9, 9, 9); return s
def _construct(e): match(e); a = e.alloc(0x2180); e.w(a, b'\xAA' * 0x2164); return [a]
def _match(e): return [match(e)]
def _presence(e):
    online(e); s = match(e); us = e.alloc(0x70 * 4); [e.wu(us + 0x70 * i, 0x20 * B(e, .7), 0, e.r.choice([0, 0, 1, 0x10000])) for i in range(4)]; e.stub('XOnlineGetLogonUsers', us); e.stub('LiveEngine_SetPresence', lambda a: e.rs.choice([0, -1])); return [s, 0x13]
def _process(e):
    s = match(e); R = lambda *l: e.r.choice(l); e.stub('StandardQuery_Process', R(0, 0, -1)); e.stub('RebootQuery_Process', R(0, 0, -1)); e.stub('MatchSession_Process', R(0, 0x1500F0, 1, -1)); e.stub('StandardQuery_Probe'); e.stub('XOnlineTaskContinue', R(0, 1, 0x1500F0, 0x1500F0, -1)); n = R(0, 1, 1, 2); f = junk(e, 24); l = e.alloc(8); e.wu(l, f, f)
    e.stub('XOnlineMatchSearchGetResults', R(0, 0, -1), lambda e, a: (e.wu(a[1], l), e.wu(a[2], n))); return [e.alloc(4), s]
def _find(e): s = match(e); e.stub('XOnlineMatchSessionFindFromID', e.r.choice([0, -1]), lambda e, a: e.wu(a[3], 0x55)); return [s, 1, 2]
def _reboot(e): s = match(e); e.stub('RebootQuery_Start', e.r.choice([0, 1, -1])); return [s, 1, 2]
def _standard(e): s = match(e); e.stub('StandardQuery_Start', e.r.choice([0, 1, -1])); return [s] + list(range(20, 34))
def _probe(e):
    s = match(e); a = [e.alloc(4) * B(e, .85) for _ in range(4)]
    for i in range(4): q = e.alloc(0x18); e.wu(s + 0x418 + 0x128 * i, q * B(e, .9)); e.b(q, e.r.randrange(16)); e.h(q + 6, 32); e.wu(q + 8, 0x5555, 0, 111, 222)
    return a + [s, e.r.randrange(4)]
def _created(e): s = match(e); e.stub('XLiveMatch_SetUsersPresence'); return [s]
def _create(e): s = match(e); e.stub('XOnlineMatchSessionCreate', e.r.choice([0, 0, 1, -1])); return [s, e.r.choice([0, 0x1234]), 32]
def _listen(e): e.stub('XNetQosListen', 0, lambda e, a: e.log.append(('id', [('s', e.rd(a[0], 8).hex())]))); e.wu(0x552688, B(e), 5, 6); return [B(e), 7, 8, 4000]
def _band(e): match(e); e.stub('XNetQosServiceLookup', e.r.choice([0, 0, 5]), lambda e, a: e.wu(a[2], 0x77)); return []
def stats(e):
    s = e.alloc(0x7D70); r = e.r; e.wu(s, vtab(e)); closing(e); e.wu(s + 8, r.randrange(5)); e.wu(s + 0x6E88, r.choice([2, 2, 2, 1, 3]), B(e) * 0x31); [e.wu(s + 0x71E4 + 4 * i, B(e) * (0x32 + i)) for i in range(3)]; e.wu(s + 0x7D00, B(e) * 0x35, 5, 9, 100, r.randrange(1, 6), 3); e.wu(s + 0x7D48, B(e) * 0x36); [e.wu(s + 0x7D60 + 4 * i, B(e) * (0x37 + i)) for i in range(3)]
    for i in range(6): st_ = s + 0x988 + 0x100 * i; e.w(st_, bytes(r.randrange(256) for _ in range(0x100))); e.wu(st_ + 8, r.choice([1983, 5])); e.wu(s + 0xC + 0x18 * i, 60 + i, 1, 2, 10 + i, 16, st_); e.wu(s + 0x71F0 + 28 * i, 80 + i, 3, 4); e.w(s + 0x71FC + 28 * i, b'Spieler%d\0' % i)
    return s
def _stats(e): return [stats(e)]
def _sproc(e): s = stats(e); e.stub('XOnlineTaskContinue', lambda a: e.rs.choice([0, 0x1500F0, 0x1500F0, 0x159203, 0x80159001, 0x80159003, 0x80159004, 0x80159005, 0x80159200, 0x80004005])); g = lambda a: e.rs.choice([0, 0, 0, -1]); e.stub('XOnlineStatReadGetResult', g); e.stub('XOnlineStatLeaderEnumerateGetResults', g); return [s]
HR = lambda e: e.r.choice([0, 0, 0x1500F0, 0x80159001, 0x80004005])
def _read(e): s = stats(e); e.stub('XOnlineStatRead', HR(e), lambda e, a: e.wu(a[3], 0x99)); return [e.r.randrange(4), s, junk(e, 12), junk(e, 4)]
def _get(e): s = stats(e); return [s, e.r.randrange(6), junk(e, 0x1B) * B(e, .9)]
def _cmp(e): e.wu(0x5526AC, e.r.randrange(4)); s = stats(e); return [s + 0xC + 0x18 * e.r.randrange(5), s + 0xC + 0x18 * e.r.randrange(5)]
def _write(e): s = stats(e); e.stub('XOnlineStatWrite', HR(e), lambda e, a: e.wu(a[3], 0x99)); return [junk(e, 0x1B), e.r.randrange(3), s, B(e)]
def _enum(e): s = stats(e); e.stub('XOnlineStatLeaderEnumerate', HR(e), lambda e, a: (e.log.append(('ids', [('s', e.rd(a[5], 2 * a[4]).hex())])), e.wu(a[7], 0x99))); return [s, 9, 5, 100, 0x1234]
def _enumget(e): s = stats(e); return [s, e.r.randrange(6), junk(e, 0x1B)]
def _count(e): return _enum(e)[:1] + [7]
def _reset(e): s = stats(e); us = e.alloc(0x70 * 4); [e.wu(us + 0x70 * i, 0x20 + i, 5) for i in range(4)]; e.stub('XOnlineGetLogonUsers', us); e.stub('XOnlineStatReset', HR(e), lambda e, a: (e.wu(a[5], 0x99), e.log[-1][1].__setitem__(2, ('i', 0)) if not (a[0] | a[1]) else 0)); x = e.alloc(12); e.wu(x, e.r.randrange(0x20, 0x25), 5, 6) if B(e, .8) else 0; return [x * B(e, .8), s, e.r.randrange(3), 9]
CASES = [case('XLiveMatch_Construct', _construct, n=3), case('XLiveMatch_Destruct', _match, n=40), case('XLiveMatch_SetUsersPresence', _presence, n=60), case('XLiveMatch_Process', _process, n=400), case('XLiveMatch_FindSession', _find, n=20), case('XLiveMatch_QueryRebootSession', _reboot, n=40), case('XLiveMatch_QueryRebootGetResult', _match, n=20), case('XLiveMatch_QueryStandard', _standard, n=40),
    case('XLiveMatch_GetProbe', _probe), case('XLiveMatch_OnSessionCreated', _created, n=10), case('XLiveMatch_SessionCreate', _create, n=30), case('Qos_Listen', _listen, n=30), case('Bandwidth_Start', _band, n=20), case('XLiveStats_Init', _stats, n=2), case('XLiveStats_CloseTasks', _stats, n=40), case('XLiveStats_Destruct', _stats, n=5), case('XLiveStats_Process', _sproc, n=300),
    case('XLiveStats_ReadStart', _read, n=60), case('XLiveStats_GetRecord', _get, n=60), case('LiveStatSpec_CompareSorted', _cmp, n=20), case('XLiveStats_WriteStart', _write, n=60), case('XLiveStats_LeaderBoardEnumerate', _enum, n=40), case('XLiveStats_GetEnumeratedRecord', _enumget, n=60), case('XLiveStats_LeaderCountEnumerate', _count, n=30), case('XLiveStats_LeaderReset', _reset, n=100)]
