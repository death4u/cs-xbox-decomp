"""std::vector instances of the menu tables (src/ui/xboxui_stl_c2.c)"""
from xui21lib import *
MK = {'W': (28, lambda e, p, k=0: wstring(e, p, rtext(e))), 'S': (28, lambda e, p, k=0: cstring(e, p, rtext(e))), 'C': (0x78, cell), 'R': (0x20, row)}
def one(e, k): a = e.alloc(MK[k][0]); MK[k][1](e, a); return a
def arr(e, k, n): 
    a = e.alloc(MK[k][0] * max(n, 1))
    for i in range(n): MK[k][1](e, a + i * MK[k][0], i)
    return a
def vec(e, k, n=None, spare=None):
    v = e.alloc(16); e.wi(v, 0x55); vector(e, v, MK[k][0], e.r.randrange(5) if n is None else n, MK[k][1], spare); return v
def C(name, k, f, **kw):
    def s(e): heap(e); return f(e, k, MK[k][0])
    return case(name, s, **kw)
def push(e, k, z): v = vec(e, k); return [v, one(e, k)]
def ins(e, k, z):
    v = vec(e, k); b = e.ru(v + 4); n = (e.ru(v + 8) - b) // z; return [v, e.alloc(4), b + z * e.r.randrange(n + 1), one(e, k)]
def insn(e, k, z):
    v = vec(e, k, spare=e.r.choice([0, 1, 3, 8])); b = e.ru(v + 4); n = (e.ru(v + 8) - b) // z; return [v, b + z * e.r.randrange(n + 1), e.r.choice([0, 1, 1, 2, 3]), one(e, k)]
def rng(e, k, z): n = e.r.randrange(4); a = arr(e, k, n); return [a, a + n * z]
def ucopy(e, k, z): a, b = rng(e, k, z); return [a, b, 0 if B(e, .05) and a == b else e.alloc(z * 4)]
def copy(e, k, z): a, b = rng(e, k, z); return [a, b, arr(e, k, (b - a) // z)]
def back(e, k, z): a, b = rng(e, k, z); n = (b - a) // z; return [a, b, arr(e, k, n) + n * z]
def ufill(e, k, z): return [e.alloc(z * 4), e.r.randrange(4), one(e, k)]
def fill(e, k, z): a, b = rng(e, k, z); return [a, b, one(e, k)]
def destroy(e, k, z): return [vec(e, k)]
def cctor(e, k, z): return [e.alloc(16), vec(e, k)]
def assign(e, k, z): v = vec(e, k); return [v, v if B(e, .05) else vec(e, k)]
def pair(e, k, z): return [one(e, k), one(e, k)]
def pairraw(e, k, z): return [e.alloc(z), one(e, k)]
def single(e, k, z): return [one(e, k)]
F = dict(PushBack=push, Insert=ins, InsertN=insn, DestroyRange=rng, UninitializedCopy=ucopy, UninitializedCopyConst=ucopy, CopyInto=ucopy, Copy=copy, CopyBackward=back, UninitializedFillN=ufill, Fill=fill,
    Destroy=destroy, CopyConstruct=cctor, Assign=assign, Size=destroy)
CASES = [C('WString_Free', 'W', single), C('UICell_Assign', 'C', pair), C('UICell_CopyConstruct', 'C', pairraw), C('UICell_Destroy', 'C', single), C('UIRow_Destroy', 'R', single)]
for v, k in (('WStringVector', 'W'), ('CStringVector', 'S'), ('UICellVector', 'C'), ('UIRowVector', 'R')):
    CASES += [C(v + '_' + n, k, f) for n, f in F.items() if v + '_' + n in SIGS]
