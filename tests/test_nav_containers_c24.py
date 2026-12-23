from botlib_c24 import *
from test_nav_area_c24 import mesh, mal
from test_nav_analysis_c24 import evec, enc
from test_nav_file_c24 import two, areas, blank, empty, full
def rng(e, v, size):
    """a range of the vector at v"""
    b, f = e.ru(v + 4), e.ru(v + 8); n = (f - b) // size if b else 0; i = e.r.randint(0, n); j = e.r.randint(i, n); return b + size * i, b + size * j, b, f
def vec4(e, k=1): return two(e, k)[0]
def buy(e): return [e.alloc(16), e.r.choice([0, 1, 5])]
def words(e, n): a = e.alloc(4 * n + 4); [e.wu(a + 4 * i, e.r.randrange(1, 1 << 30)) for i in range(n)]; return a
def copy(e, k=1): n = e.r.choice([0, 1, 4]); a = words(e, 2 * n); mal(e); return a, a + 4 * k * n, e.alloc(4 * k * n + 8)
def _insert(e): v = vec4(e); b, f = e.ru(v + 4), e.ru(v + 8); return [v, b + 4 * e.r.randint(0, (f - b) // 4), e.r.choice([0, 1, 1, 2, 5]), words(e, 1)]
def _erase(e): v = vec4(e); a, b, _, _ = rng(e, v, 4); return [v, e.alloc(4), a, b]
def encs(e):
    L = mesh(e, 1, 1); a = blank(e); evec(e, a, L); mal(e); x = e.alloc(0x34); enc(e, x, L); return a + 0x5C, L, x
def erange(e): v, L, x = encs(e); a, b, _, _ = rng(e, v, 0x34); return a, b, x, L
def dest(e, n, L, made): p = e.alloc(0x34 * n + 4); [enc(e, p + 0x34 * i, L) for i in range(n)] if made else None; return p
def _einsert(e): v, L, x = encs(e); b, f = e.ru(v + 4), e.ru(v + 8); return [v, b + 0x34 * e.r.randint(0, (f - b) // 0x34), e.r.choice([0, 1, 1, 2, 5]), x]
def _einsert1(e): v, L, x = encs(e); b, f = e.ru(v + 4), e.ru(v + 8); return [v, e.alloc(4), b + 0x34 * e.r.randint(0, (f - b) // 0x34), x]
def ecopy(e, made, back=False): a, b, x, L = erange(e); n = (b - a) // 0x34; d = dest(e, n, L, made); return a, b, d + 0x34 * n if back else d
def arange(e): v, L = areas(e, spare=e.r.choice([0, 3])); a, b, _, _ = rng(e, v, 0x238); return v, L, a, b
def other(e, n=1, made=True): L = mesh(e, 1, 1); p = e.alloc(0x238 * n + 4); [e.wu(p + 0x238 * i, *[0] * 0x8E) for i in range(n)]; [full(e, p + 0x238 * i, L) for i in range(n)] if made else 0; return p
def _ainsert(e):
    x = other(e)
    if flip(e, 0.2): empty(e); mal(e); e.b(0x552B54, 1); return [0x562378, 0, e.r.choice([1, 2]), x]
    v, L = areas(e, spare=e.r.choice([0, 1, 5])); return [v, L[0] + 0x238 * e.r.randint(0, len(L)), e.r.choice([0, 1, 1, 2, 5]), x]
def acopy(e, made, back=False): v, L, a, b = arange(e); n = (b - a) // 0x238; k = e.ru(0x56237C), e.ru(0x562380); d = other(e, n, made); return a, b, d + 0x238 * n if back else d
S = 'SpotEncounter_'; SV = 'SpotEncounterVector_'; A = 'CNavArea_'; N = 'NavAreaVector_'
CASES = [case('PtrVector_Buy', lambda e: (mal(e), buy(e))[1], n=20), case('SpotVector_Buy', lambda e: (mal(e), buy(e))[1], n=20), case(SV + 'Buy', lambda e: (mal(e), buy(e))[1], n=20), case('Ptr_FillN', lambda e: [e.alloc(40), e.r.choice([0, 1, 4]), words(e, 1)], n=20), case('Ptr_UninitFill', lambda e: [e.alloc(40), e.r.choice([0, 1, 4]), words(e, 1), 0], n=20),
    case('Ptr_UninitCopy', lambda e: [*copy(e), 0], n=20), case('Ptr_UninitCopy2', lambda e: list(copy(e)), n=20), case('PtrVector_EraseRange', _erase), case('CareerTaskVector_InsertN', _insert, n=250), case('SpotPair_UninitializedFill', lambda e: [e.alloc(64), e.r.choice([0, 1, 4]), words(e, 2), 0], n=20), case('SpotOrder_Copy', lambda e: list(copy(e, 2)), n=20), case('SpotOrder_UninitCopy', lambda e: [*copy(e, 2), 0], n=20),
    case(S + 'CopyConstruct', lambda e: [e.alloc(0x34), encs(e)[2]], n=30), case(SV + 'Size', lambda e: [encs(e)[0]], n=20), case(S + 'DestroyRange', lambda e: list(erange(e)[:2]), n=40), case(S + 'Fill', lambda e: list(erange(e)[:3]), n=60), case(S + 'UninitFill', lambda e: [e.alloc(0x34 * 4), e.r.randrange(5), 0, encs(e)[2]], n=30),
    case(S + 'UninitCopy', lambda e: [*ecopy(e, 0), 0], n=40), case(S + 'UninitCopy2', lambda e: list(ecopy(e, 0)), n=40), case(S + 'Copy', lambda e: list(ecopy(e, 1)), n=40), case(S + 'CopyBackward', lambda e: list(ecopy(e, 1, True)), n=40), case(SV + 'InsertN', _einsert, n=300), case(SV + 'Insert', _einsert1),
    case(N + 'Size', lambda e: [areas(e)[0]], n=10), case(A + 'DestroyRange', lambda e: list(arange(e)[2:]), n=30), case(N + 'Destroy', lambda e: [areas(e)[0]] if flip(e, 0.9) else (empty(e), [0x562378])[1], n=30), case(A + 'Fill', lambda e: (lambda x: [*arange(e)[2:], x])(other(e)), n=40), case(A + 'CopyBackward', lambda e: list(acopy(e, 1, True)), n=40),
    case(A + 'UninitFill', lambda e: (lambda x: (mal(e), [e.alloc(0x238 * 3), e.r.randrange(4), x, 0])[1])(other(e)), n=30), case(A + 'UninitCopy', lambda e: [*acopy(e, 0), 0], n=40), case(N + 'EraseRange', lambda e: (lambda r: [r[0], e.alloc(4), r[2], r[3]])(arange(e)), n=60), case(N + 'InsertN', _ainsert, n=150)]
