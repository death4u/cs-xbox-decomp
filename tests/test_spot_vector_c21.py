from test_utlsymbol_c21 import *
def arr(e, n, k=None):
    a = e.alloc(8 * max(n, 1)); k = k or e.r.choice([3, 10, 1000]); m = e.r.random()
    v = [float(e.r.randrange(k)) for _ in range(n)]
    if m < 0.15: v.sort()
    elif m < 0.3: v.sort(reverse=True)
    for i, x in enumerate(v): e.f(a + 8 * i, x); e.wi(a + 8 * i + 4, 1000 + i)
    return a
def vec_(e, full=False):
    crt(e); v = e.alloc(16); n = e.r.randrange(0, 9); cap = n + e.r.choice([0, 0, 1, 3, 5]); a = arr(e, cap) if cap else 0; e.wi(v, 7, a, a + 8 * n, a + 8 * cap); return v, a, n
def _ins(e): v, a, n = vec_(e); w = a + 8 * e.r.randrange(0, n + 1) if a else 0; x = arr(e, 1) if not n or B(e) else a + 8 * e.r.randrange(n); return [v, e.r.choice([0, 1, 1, 2, 3, 5]), w, x]
def _push(e): v, a, n = vec_(e); return [v, arr(e, 1)]
def _rng(e, lo, hi): n = e.r.randrange(lo, hi); a = arr(e, n); return [a, a + 8 * n]
CASES = [case('SpotPair_Fill', lambda e: _rng(e, 0, 5) + [arr(e, 1)], n=30), case('SpotPair_CopyBackward', lambda e: (lambda r: r + [r[1] + 8 * e.r.randrange(0, 4)])(_rng(e, 0, 6)), n=30), case('SpotVector_InsertN', _ins, n=300), case('SpotVector_PushBack', _push), case('SpotPair_Partition', lambda e: [e.alloc(8)] + _rng(e, 33, 90), n=300),
    case('SpotPair_SortRange', lambda e: _rng(e, 0, 120) + [e.r.choice([0, 1, 5, 100])], n=200), case('SpotPair_Sort', lambda e: _rng(e, 0, 120), n=100)]
