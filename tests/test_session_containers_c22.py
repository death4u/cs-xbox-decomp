"""std::vector instances of the network session (src/ui/session_containers_c2.c)"""
from ui21lib import *
from test_studio_mesh_vectors_c24 import insertn, ucopy, ufill, fill, back
from meshlib_c24 import mal, vector, junk
H, P, G, R = 0x7C, 0x60, 0x57C, 0x10
def slack(e, size, n=None):
    """a vector with or without room for more"""
    v = e.alloc(16)
    if e.r.random() < 0.15: return v
    n = e.r.randrange(5) if n is None else n; cap = n + e.r.choice([0, 0, 1, 3]); b = junk(e, size * (cap + 1) // 4); e.wu(v, 0, b, b + size * n, b + size * cap); return v
def _insert(size):
    def f(e): mal(e); v = slack(e, size); b, l = e.ru(v + 4), e.ru(v + 8); return [v, e.alloc(4), b + size * e.r.randint(0, (l - b) // size), junk(e, size // 4)]
    return f
def _push(size):
    def f(e): mal(e); return [slack(e, size), junk(e, size // 4)]
    return f
def _one(size):
    def f(e): return [slack(e, size)]
    return f
def _erase(size):
    def g(e):
        n = e.r.randint(1, 5); v = e.alloc(16); b = junk(e, size * n // 4); e.wu(v, 0, b, b + size * n, b + size * n); return [v, e.alloc(4), b + size * e.r.randrange(n)]
    return g
def _find(e): n = e.r.randrange(5); a = e.alloc(G * 5); [e.wu(a + G * i + 8, 10 + e.r.randrange(4)) for i in range(n)]; return [e.alloc(4), a, a + G * n, 10 + e.r.randrange(4)]
CASES = [case(v + '_InsertN', insertn(s), n=60) for v, s in (('HostVector', H), ('NetPlayerVector', P), ('ConnectionVector', G), ('ReservationVector', R))] + \
    [case(v + '_UninitializedCopy', ucopy(s), n=30) for v, s in (('HostVector', H), ('NetPlayerVector', P), ('ConnectionVector', G), ('ReservationVector', R))] + \
    [case(v + '_' + f, g(s), n=30) for v, s in (('HostVector', H), ('NetPlayerVector', P), ('ConnectionVector', G)) for f, g in (('UninitializedFillN', ufill), ('Fill', fill), ('CopyBackward', back), ('Insert', _insert), ('PushBack', _push))] + \
    [case('HostVector_IsEmpty', _one(H), n=30), case('NetPlayerVector_Count', _one(P), n=30), case('ConnectionVector_Count', _one(G), n=30), case('ConnectionVector_Erase', _erase(G), n=30), case('ReservationVector_Erase', _erase(R), n=30), case('ConnectionRange_FindAddress', _find, n=60)]
