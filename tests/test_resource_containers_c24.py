"""std::map and std::sort of the packed resources and the export table (src/engine/resource_containers_c2.c, export_table_c2.c)"""
from eng24lib import *
import mesh23lib as M
from test_career_manager_c22 import srt, med, rot, heap
THROW = 'the length_error / out_of_range exceptions are not translated'
def keys(e): return sorted(e.r.sample(range(0x7FFFFFE0, 0x80000020), e.r.choice([0, 1, 2, 3, 4, 5, 6, 7, 11, 15, 24])))
def tree(e, k=None, a=None): return M.Tree(e, keys(e) if k is None else k, 0x18, 0x15, a, lambda e, p: e.wu(p, e.r.randrange(99)))
def _sub(e): libc(e); t = tree(e); return [t.a, e.ru(t.head + 4)]
def _range(e):
    libc(e); t = tree(e); n = [t.nodes[k] for k in t.keys] + [t.head]; i = e.r.randrange(len(n)); j = e.r.randrange(i, len(n)); r = e.alloc(4)
    return [t.a, r, n[0] if B(e, .4) else n[i], t.head if B(e, .4) else n[j]]
def _destroy(e): libc(e); return [tree(e).a]
def node(e, t): return t.nodes[e.r.choice(t.keys)]
def some(e): t = tree(e); return t if t.keys else tree(e, [5, 9])
def _node(e): return [node(e, some(e))]
def _inc(e): t = tree(e); a = e.alloc(4); e.wu(a, e.r.choice(list(t.nodes.values()) + [t.head])); return [a]
def _rotr(e):
    t = some(e); c = [n for n in t.nodes.values() if e.ru(n) != t.head]
    return [t.a, e.r.choice(c)] if c else _rotr(e)
def _erase(e): libc(e); t = some(e); return [t.a, e.alloc(4), node(e, t)]
def pair(e, t): a = e.alloc(8); e.wu(a, M.pick(e, t.keys, 0x7FFFFFDE, 0x80000022), 77); return a
def _insat(e): libc(e); t = tree(e); a = pair(e, t); w, l = t.leaf(e.ru(a), False); return [t.a, e.alloc(4), l, w, a]
def _ins(e): libc(e); t = tree(e); return [t.a, pair(e, t), e.alloc(8)]
def _get(e): libc(e); e.stub('atexit'); e.wu(0x5CFDF4, e.r.choice([0, 0, 1, 2, 3])); return []
def _dispatch(e):
    n = ['light', 'player', 'func_door', 'func_door_rotating', 'x', '']; k = sorted(e.cstr(x) for x in e.r.sample(n, e.r.randrange(6)))
    if B(e, .1): k = [0] + k
    tree(e, k, 0x5CFDE8); e.wu(0x5CFDF4, 1); return [0 if B(e, .1) else e.cstr(e.r.choice(n + ['Light']))]
def tags(e, n):
    b = e.alloc(8 * n + 16); w = e.r.randrange(4); l = [e.r.choice(['Abc', 'aBC', 'x_%03d' % e.r.randrange(900), 'X_%03d' % e.r.randrange(900), 'tex%d' % e.r.randrange(9)]) for _ in range(n)]
    if w == 1: l = l[:1] * n
    if w == 2: l.sort(key=str.lower, reverse=B(e))
    for i in range(n): e.wu(b + 8 * i, e.cstr(l[i]), i)
    return b
def _part(e): n = e.r.randrange(33, 90); b = tags(e, n); return [e.alloc(8), b, b + n * 8]
def _sort(e): n = e.r.choice([0, 1, 2, 20, 32, 33, 60, 120]); b = tags(e, n); return [b, b + n * 8, e.r.choice([n, n, n, 0, 1, 3])]
def _lower(e): n = e.r.randrange(20); b = tags(e, n); l = sorted((e.cs(e.ru(b + 8 * i)).lower() for i in range(n))); [e.wu(b + 8 * i, e.cstr(x)) for i, x in enumerate(l)]; k = e.alloc(4); e.wu(k, e.cstr(e.r.choice(l + ['tex4', 'aaa', 'zzz']))); return [b, b + 8 * n, k]
R_ = 'ResourceTags_'
CASES = [case(n + '_EraseSubtree', _sub) for n in ('ExportTable', 'UnusedMap', 'NameMap')] + [case(n + '_EraseRange', _range) for n in ('ExportTable', 'UnusedMap', 'NameMap')]
CASES += [case('ExportTable_Destruct', _destroy), case('UnusedMap_Destruct', _destroy), case('NameMap_Min', _node), case('NameMap_Max', _node), case('NameMap_Increment', _inc), case('NameMap_RotateRight', _rotr),
    case('NameMap_Erase', _erase, n=400, note=THROW), case('NameMap_InsertAt', _insat, n=400, note=THROW), case('ExportTable_Insert', _ins), case('ExportTable_Get', _get), case('GetDispatch', _dispatch),
    case(R_ + 'Sort', _sort, n=150), case(R_ + 'Partition', _part), case(R_ + 'SortHeap', srt(tags, 8)), case(R_ + 'MakeHeap', srt(tags, 8)), case(R_ + 'InsertionSort', srt(tags, 8)), case(R_ + 'Median', med(tags, 8), n=80),
    case(R_ + 'Median3', lambda e: (lambda b: [b, b + 8, b + 16])(tags(e, 3))), case(R_ + 'Rotate', rot(tags, 8)), case(R_ + 'AdjustHeap', heap(tags, 2, 0)), case(R_ + 'PushHeap', heap(tags, 2, 1)), case(R_ + 'LowerBound', _lower)]
