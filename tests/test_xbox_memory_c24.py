"""the engine's memory (src/engine/xbox_memory_c2.c)"""
from eng24lib import *
sizes({0xC8CA0: 0x9D, 0xC8D40: 0x7F, 0xC8DC0: 0x96, 0xC8FF0: 0x25})
def dprintf(e): e.stub('Mem_DPrintf'); e.wi(0x552314, 0)
def mem(e): libc(e); syserr(e); printf(e); dprintf(e); e.wi(0x552310, B(e))
def lst(e, l): return LISTS + 8 * l
def _name(e): return [e.r.choice([lst(e, i) for i in range(4)] + [0, LISTS + 4])]
def broken(e, b, l):
    """now and then a list or block that the checks complain about"""
    w = e.r.randrange(8); p = e.r.choice(b)
    if w == 0:   # a list of its own, not one of the four
        q = e.alloc(8); e.w(q, e.rd(lst(e, l), 8)); return p, q
    if w == 1: return p, lst(e, (l + 1) % 4)
    if w == 2: e.wu(p + 4, 0)
    if w == 3 and l != 2: u = e.alloc(4); e.wu(u, e.r.choice([p + 16, 5])); e.wu(p + 4, u)
    if w == 4 and l == 2: e.wu(e.ru(p + 4), 7)
    return p, lst(e, l)
def _rem(e):
    mem(e); l = e.r.randrange(4); b = blocks(e, l, e.r.randrange(1, 5)); p, q = broken(e, b, l)
    if B(e, .1): e.wi(0x552310, 0); q = lst(e, (l + 2) % 4)
    return [p, q]
def _val(e): mem(e); l = e.r.choice([0, 1, 2, 2, 2, 3]); return list(broken(e, blocks(e, l, e.r.randrange(1, 5)), l))
def _list(e):
    mem(e); l = e.r.randrange(4); blocks(e, l, e.r.randrange(5)); q = lst(e, l)
    if B(e, .1): q = e.alloc(8); e.w(q, e.rd(lst(e, l), 8))
    return [q]
def cache(e, lo=0): b = blocks(e, 2, e.r.randrange(lo, 6)); return b
def _room(e): mem(e); cache(e); e.wi(0x37A7F8, e.r.choice([0, 100, 1500, 3000, 9000])); e.wi(0x37A7FC, e.r.choice([-1, 0, 1, 3, 40])); return [e.r.choice([0, 100, 1500, 4000])]
def _flush(e): mem(e); cache(e); return []
def _mark(e):
    mem(e); l = e.r.randrange(4); b = blocks(e, l, e.r.randrange(6)); sz = [e.ru(p) for p in b]; m = sum(sz[:e.r.randrange(len(b) + 1)])
    if B(e, .4): m += e.r.choice([-1, 1, 7, 90000])
    q = lst(e, l)
    if B(e, .1): q = e.alloc(8); e.w(q, e.rd(lst(e, l), 8))
    return [q, m]
def _stats(e): mem(e); [blocks(e, l, e.r.randrange(4)) for l in range(4)]; return []
def _cmd(e): mem(e); cmd(e, 'x_cache', *[e.r.choice(['1', '0', '', '4096', '-3000', '12']) for _ in range(e.r.randrange(3))]); e.wi(0x37A7F8, e.r.randrange(-5000, 90000)); e.wi(0x37A7FC, e.r.randrange(99)); return []
def _zf(e): mem(e); e.wi(0x552318, e.r.randrange(-1, 9)); return [e.alloc(4)]
def hunk(e):
    mem(e); b = blocks(e, 0, e.r.randrange(4)); sz = [e.ru(p) for p in b]; e.wi(0x5DF760, B(e)); e.wi(0x5DF764, sum(sz[:e.r.randrange(len(b) + 1)]))
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: dirty(e, a[0])); return [e.r.choice([0, 1, 3, 4, 100, 4097])]
def dirty(e, n): p = e.alloc(n + 4); e.w(p, b'\x5a' * n); return p
def _cff(e): mem(e); cache(e); e.wi(0x778A5C, e.r.choice([0, 1, 2, 4])); e.f(0x638198, e.r.choice([0.0, 1.0])); return []
def _cf(e): mem(e); b = cache(e, 1); return [e.ru(e.r.choice(b) + 4)]
def _cc(e):
    mem(e); e.stub('Con_Printf'); b = cache(e, 1); e.wi(0x37A800, B(e, .8)); u = e.ru(e.r.choice(b) + 4)
    if B(e, .2): u = e.alloc(4); e.wu(u, e.r.choice([0, 0x10]));
    if e.ru(u) == 0x10: e.wi(0x552310, 1); e.wi(0x37A800, 0)
    return [u]
def _ca(e): mem(e); cache(e); e.wi(0x37A7F8, e.r.choice([0, 3000, 9000])); e.wi(0x37A7FC, e.r.choice([0, 2, 9])); return [e.alloc(4), e.r.choice([0, 1, 100, 4000])]
def _zm(e): hunk(e); return [e.r.choice([0, 1, 3, 4, 100])]
def _cl(e): hunk(e); return [e.r.randrange(5), e.r.choice([0, 1, 5, 8])]
def _cs(e):
    fail = B(e, .2); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: 0 if fail else dirty(e, a[0]))
    return [e.r.choice([0, e.cstr(''), e.cstr('x'), e.cstr('models/player.mdl')])]
CASES = [case('X_GetListName', _name), case('X_RemoveBlockFromList', _rem, n=300), case('X_ValidateBlock', _val, n=300), case('X_GetListItemCount', _list), case('X_GetListByteSize', _list),
    case('X_PrintListStats', _list), case('Cache_MakeRoom', _room), case('Cache_Flush', _flush), case('X_FreeListToMark', _mark, n=400), case('X_MemPrintStats_f', _stats),
    case('X_CacheByteSize_f', _cmd), case('X_CacheItemCount_f', _cmd), case('X_ExpensiveChecks_f', _cmd), case('Z_Free', _zf), case('Hunk_HighAlloc', hunk), case('Hunk_TempAlloc', hunk),
    case('Cache_Flush_f', _cff), case('Cache_Free', _cf), case('Cache_Check', _cc), case('Cache_Alloc', _ca), case('Mem_ZeroMalloc', _zm), case('Mem_Calloc', _cl), case('UI_CopyString', _cs)]
