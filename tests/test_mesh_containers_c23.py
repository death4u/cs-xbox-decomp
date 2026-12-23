"""the std::vector, map and set instances of the mesh builders"""
from mesh23lib import *
def val(e, n): a = e.alloc(n); rbytes(e, a, n); keypad(e, a, 1, n); return a
def _resize(e): libc(e); return [vec(e, 4), e.r.randrange(0, 12), e.r.randrange(-1, 5)]
def _size(sz):
    return lambda e: [vec(e, sz)]
def _push(sz):
    def f(e): libc(e); return [vec(e, sz), val(e, sz)]
    return f
def _reserve(sz):
    def f(e): libc(e); return [vec(e, sz), e.r.randrange(0, 20)]
    return f
def _pos(e, v, sz): n = (e.ru(v + 8) - e.ru(v + 4)) // sz; return e.ru(v + 4) + sz * e.r.randint(0, n)
def _val(e, v, sz): return e.ru(v + 4) if e.r.random() < .3 and e.ru(v + 8) > e.ru(v + 4) else val(e, sz)
def _ins(sz):
    def f(e): libc(e); v = vec(e, sz); return [v, e.alloc(4), _pos(e, v, sz), _val(e, v, sz)]
    return f
def _insn(sz):
    def f(e): libc(e); v = vec(e, sz); return [v, _pos(e, v, sz), e.r.choice([0, 1, 1, 2, 3, 7]), _val(e, v, sz)]
    return f
def _filln(e): return [e.alloc(64), e.r.randrange(0, 20), val(e, 2)]
def _copy(sz):
    def f(e): libc(e); d = e.alloc(16); return [d, vec(e, sz)]
    return f
def _pcopy(e): libc(e); d = e.alloc(32); s = e.alloc(32); polys(e, s); return [d, s]
def _lpd(e): libc(e); s = e.alloc(0x24); polys(e, s + 4); return [s]
def _tpd(e): libc(e); s = e.alloc(0x10); lmtree(e, s + 4); return [s]
def _ctor(e): libc(e); return [val(e, 12)]
def _texidx(e): libc(e); k = keys(e); t = textree(e, k=k); a = e.alloc(4); e.wu(a, pick(e, k)); return [t.a, a]
def _lmidx(e): libc(e); k = keys(e); t = lmtree(e, k=k); a = e.alloc(4); e.wu(a, pick(e, k)); return [t.a, a]
def _hint(e, k, t):
    key = pick(e, k); w = t.head
    if e.r.random() < .15: return key, w         # end()
    if e.r.random() < .6:                       # a good hint: the element before or behind
        up = [x for x in k if x >= key]; lo = [x for x in k if x < key]; c = [t.nodes[x] for x in up[:1] + lo[-1:]]
        if c: w = e.r.choice(c)
    elif k: w = t.nodes[e.r.choice(k)]
    return key, w
def _lmhint(e):
    libc(e); k = keys(e); t = lmtree(e, k=k); key, w = _hint(e, k, t); v = e.alloc(0x24); e.wu(v, key); polys(e, v + 4); return [t.a, e.alloc(4), w, v]
def _texhint(e):
    libc(e); k = keys(e); t = textree(e, k=k); key, w = _hint(e, k, t); v = e.alloc(0x10); e.wu(v, key); lmtree(e, v + 4); return [t.a, e.alloc(4), w, v]
def _texerase(e): libc(e); t = textree(e); return [t.a, e.ru(t.head + 4)]
def _surferase(e): libc(e); t = surfset(e); return [t.a, e.ru(t.head + 4)]
def _skey(e, k): a = e.alloc(4); e.wu(a, pick(e, k, 0x7FFFFFDE, 0x80000022)); return a
def _surfins(e): libc(e); k = keys(e, 0x7FFFFFE0, 0x80000020); t = surfset(e, k=k); return [t.a, e.alloc(8), _skey(e, k)]
def _surffind(e): k = keys(e, 0x7FFFFFE0, 0x80000020); t = surfset(e, k=k); return [t.a, e.alloc(4), _skey(e, k)]
def _surfnode(e):
    libc(e); k = keys(e, 0x7FFFFFE0, 0x80000020); t = surfset(e, k=k); a = _skey(e, k); w, l = t.leaf(e.ru(a), False); return [t.a, e.alloc(4), l, w, a]
THROW = 'the length_error exception is not translated'
CATCH = 'the catch block (free, throw again) inside the function and the length_error exception are not translated'
CASES = [case('IntVector_Resize', _resize)]
CASES += [case(n + '_Size', _size(s)) for n, s in (('StudioBatchVector', 24), ('StudioVertexKeyVector', 20), ('StudioVertexVector', 12), ('StudioMeshVector', 0x44), ('BrushMeshVector', 0x50))]
CASES += [case(n + '_PushBack', _push(s)) for n, s in (('StudioBatchVector', 24), ('StudioVertexKeyVector', 20), ('StudioVertexVector', 12), ('IndexVector', 2), ('BrushVertexVector', 16))]
CASES += [case(n + '_Reserve', _reserve(s), note=THROW) for n, s in (('StudioBatchVector', 24), ('StudioVertexVector', 12), ('IndexVector', 2), ('BrushVertexVector', 16))]
CASES += [case(n + '_Insert', _ins(s)) for n, s in (('StudioBatchVector', 24), ('StudioVertexKeyVector', 20), ('StudioVertexVector', 12), ('BrushMeshVector', 0x50))]
CASES += [case(n + '_InsertN', _insn(s), note=CATCH) for n, s in (('StudioVertexKeyVector', 20), ('StudioMeshVector', 0x44), ('BrushMeshVector', 0x50))]
CASES += [case('IndexVector_FillN', _filln), case('IndexVector_CopyConstruct', _copy(2), note=CATCH), case('worldmesh_CopyConstruct', _pcopy), case('LightmapPair_Destruct', _lpd), case('TexturePair_Destruct', _tpd),
  case('WorldMeshMap_ctor', _ctor), case('SurfaceSet_ctor', _ctor), case('WorldMeshMap_At', _texidx), case('LightmapMap_At', _lmidx), case('LightmapMap_InsertHint', _lmhint), case('WorldMeshMap_InsertHint', _texhint),
  case('WorldMeshMap_EraseSubtree', _texerase), case('SurfaceSet_EraseSubtree', _surferase), case('SurfaceSet_Insert', _surfins), case('SurfaceSet_Find', _surffind), case('SurfaceSet_InsertAt', _surfnode, note=THROW)]
