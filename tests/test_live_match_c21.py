"""Xbox Live matchmaking and downloads (src/ui/live_match_c2.c, live_download_c2.c)"""
from xui21lib import *
FAIL = 0x80004005; OKS = 0x1500F0
def res(e, *more): return e.r.choice([0, 1, OKS, OKS, FAIL, *more])
def live(e):
    heap(e); e.stub('GetTickCount', 100000); e.stub('XOnlineTaskClose'); e.stub('XOnlineTaskContinue', res(e)); e.stub('XOnlineMatchSessionUpdate', res(e), fn=lambda e, a: e.wu(a[9], 0x4444)); e.stub('XNetUnregisterKey'); e.stub('XNetQosListen'); e.stub('XNetQosRelease')
    k = [0]
    def reg(a): k[0] += 1; return e._reg[k[0] % 2]
    e._reg = [e.r.choice([0, 10102, 5]), e.r.choice([0, 0, 10102, 5])]; e.stub('XNetRegisterKey', reg); e.stub('XOnlineMatchSessionGetInfo', fn=lambda e, a: (e.wu(a[1], 1, 2), e.wu(a[2], 5, 6, 7, 8)))
def olds(e, a, n):
    first = last = 0
    for i in range(n):
        p = e.alloc(16); e.wu(p, e.r.choice([1, 1, 3]), e.r.choice([2, 2, 4]), e.r.choice([100000 - 15000, 100000 - 14999, 1000, 99999]), 0)
        if last: e.wu(last + 12, p)
        else: first = p
        last = p
    e.wu(a, first, last)
def session(e, state=None):
    s = e.alloc(0x1FC); e.wi(s, 1, 2, 3, 4); e.wu(s + 0x20, 1, 2); olds(e, s + 0x1D8, e.r.randrange(4)); e.wi(s + 0x1E0, B(e)); e.h(s + 0x1E4, 77); e.wu(s + 0x1E8, 0x8888, B(e, .8) * 0x3333, e.r.randrange(6) if state is None else state, B(e), B(e)); return s
def S(name, *args, state=None, **kw):
    def f(e): live(e); return [session(e, state)] + [a(e) if callable(a) else a for a in args]
    return case(name, f, **kw)
def _ctor(e): s = session(e); e.w(s + 0x28, bytes(range(200)) * 2); return [s]
def _add(e): live(e); l = e.alloc(8); olds(e, l, e.r.randrange(3)); return [l, e.wu(e.alloc(8), 5, 6) or e.brk - 16, 1234]
def ident(e): p = e.alloc(8); e.wu(p, e.r.choice([1, 3]), e.r.choice([2, 4])); return p
def _add(e): live(e); l = e.alloc(8); olds(e, l, e.r.randrange(3)); return [l, ident(e), 1234]
def _rem(e): live(e); l = e.alloc(8); olds(e, l, e.r.randrange(5)); return [ident(e), l]
def qos(e, n, pending):
    q = e.alloc(8 + 24 * 25); e.wu(q, n, pending)
    for i in range(n): e.b(q + 8 + 24 * i, e.r.choice([0, 1, 2, 3, 3, 3, 5, 7, 6]))
    return q
def search(e, state=None, n=None):
    s = e.alloc(0x1E28); n = e.r.choice([0, 1, 3, 25]) if n is None else n
    e.w(s, bytes(e.r.randrange(256) for _ in range(0x1CE8)))
    for i in range(25): e.wu(s + 0x128 * i + 0x124, B(e) * 0x5555)
    st = e.r.randrange(6) if state is None else state; e.wu(s + 0x1CE8, n); e.wu(s + 0x1E18, qos(e, n, B(e, .2)) if st in (2, 3) or B(e) else 0, st, 0x99, 0x3333 if B(e, .8) or st == 1 else 0); return s
def _found(e, n):
    a = e.alloc(4 * n + 4)
    for i in range(n): p = e.alloc(0x50); e.wu(p, *[e.r.getrandbits(32) for _ in range(20)]); e.wu(a + 4 * i, p)
    def f(e, x): e.u.mem_write(x[1], struct.pack('<I', a)); e.u.mem_write(x[2], struct.pack('<I', n))
    e.stub('XOnlineMatchSearchGetResults', e.r.choice([0, 0, 0, OKS, FAIL]), fn=f); e.stub("XOnlineMatchSearchParse", res(e), fn=lambda e, x: e.wu(x[3], x[0], 0x1234))
def look(e): e.stub('XNetQosLookup', e.r.choice([0, 0, 0, 5]), fn=lambda e, a: e.wu(a[11], 0x7777))
def query(e):
    e.stub('XOnlineMatchSearchResultsLen', 0x1230); e.stub('XOnlineMatchSearch', res(e), fn=lambda e, a: (e.log[-1][1].append(('s', e.rd(a[3], 16 * a[2]))), e.wu(a[6], 0x4444)))
def Q(name, state=None, extra=lambda e: [], **kw):
    def f(e): live(e); look(e); query(e); _found(e, e.r.choice([0, 1, 4, 25])); return [search(e, state)] + extra(e)
    return case(name, f, **kw)
def values(e): return [x for _ in range(8) for x in e.r.choice([(0xFFFFFFFF, 0x7FFFFFFF), (0xFFFFFFFF, 0x7FFFFFFF), (5, 0), (0xFFFFFFFF, 0), (3, 0x7FFFFFFF), (0, 0x80000000)])]
def L(name, extra=lambda e: [], **kw):
    def f(e): live(e); query(e); _found(e, e.r.randrange(2)); s = e.alloc(0x5C); e.wu(s + 0x4C, 1, e.r.randrange(4), 0x98, 0x3333); return [s] + extra(e)
    return case(name, f, **kw)
def _launch(e):
    e.b(0x5619E5, B(e)); e.stub('XOnlineGetLogonState', fn=lambda e, a: e.u.mem_write(a[0], b'state')); e.stub('Live_Shutdown'); e.stub('SetLastError'); e.stub_addr(0x201D12, 'XLaunchNewImageA', 'i', 'r', [('s', 's'), ('s', 'o')], 5, fn=lambda e, a: e.log[-1][1].append(('s', e.rd(a[1], 0xC00))))
    n = e.r.choice([0, 1, 17, 0x9FC, 0x9FD]); p = e.alloc(0xA00); e.w(p, bytes(e.r.randrange(256) for _ in range(0x9FC))); return [B(e, .8) * p, n, e.r.randrange(4)]
def down(e):
    live(e); e.stub('XOnlineOfferingIsNewContentAvailable', res(e), fn=lambda e, a: e.wu(a[2], 0x4444)); e.stub('XOnlineOfferingEnumerateGetResults', res(e)); e.stub('XOnlineTaskContinue', res(e, 0x153101, 0x153101))
    d = e.alloc(12); e.wu(d, B(e, .4) * 0x11, B(e, .8) * 0x22, e.r.choice([1, 1, 1, 1, 0, 2, 3])); return [d]
flag = lambda e: B(e)
CASES = [case('LiveSession_Construct', _ctor, n=3), S('LiveSession_CloseTask', n=20), S('LiveSession_ForgetOldestId'), S('LiveSession_Reset'), S('LiveSession_Update'), S('LiveSession_FinishCreate', state=1), S('LiveSession_FinishUpdate', state=2), S('LiveSession_FinishDelete', state=3),
    S('LiveSession_WatchTask', state=4), S('LiveSession_Process', n=500), S('LiveSession_Listen', flag, lambda e: e.r.choice([0, 1, 0x4000])), S('LiveSession_SetQosData', 99, 0x9999, n=10), case('LiveOldIdList_Add', _add, n=30), case('LiveOldIdList_Remove', _rem),
    Q('LiveSearch_RemoveResult', extra=lambda e: [e.r.choice([0, 1, 2, 3, 24, 25])]), Q('LiveSearch_Reset'), Q('LiveSearch_Start', extra=values), Q('LiveSearch_Measure'), Q('LiveSearch_Process', n=300), L('LiveLookup_Start', lambda e: [5, 6]), L('LiveLookup_Process'),
    case('Xbox_LaunchDownloader', _launch, n=40), case('LiveDownload_Start', down), case('LiveDownload_Continue', down)]
