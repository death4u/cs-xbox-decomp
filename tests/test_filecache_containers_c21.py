from test_fs_containers_c21 import *
import c2lib; c2lib._fsize.update({0x114D70: 0x2B})
def ck(e, n=None):
    crt(e); t = itree(e, e.r.randrange(0, 9) if n is None else n, 0x28, 0x114880, 0x5C9634)
    for i in range(gi(e, t + 0x1C)): e.wi(gi(e, t + 4) + 0x28 * i + 0x14, e.r.choice([0, e.alloc(4)]))
    return t
def ck9(e): return ck(e, e.r.choice([3, 7, 8, 9, 9]))
def ck7(e): return ck(e, e.r.choice([3, 7, 9]))
def big(e): return ck(e, e.r.randrange(1, 15))
def fnode(e, t):
    n = gi(e, t + 0x1C)
    if n and B(e, 0.3): e.wi(t + 0x18, n); e.wi(gi(e, t + 4) + 0x28 * n, n, -1); e.wi(gi(e, t + 4) + 0x28 * n + 0x14, 77); e.wi(t + 0x1C, n + 1)
    return t
def _rem(e): t = fnode(e, big(e)); return [t, e.r.choice([-1] + list(range(gi(e, t + 0x14))) * 3)]
def _rr(e):
    """a black node whose sibling side has one black too many: what RemoveAt hands over"""
    t = ck(e, e.r.choice([1, 7, 10, 12, 14, 15])); els = gi(e, t + 4); n = gi(e, t + 0x1C); i = e.r.randrange(n)
    if B(e, 0.3): e.wi(els + 0x28 * e.r.randrange(n) + 12, 1)
    if B(e, 0.8): e.wi(els + 0x28 * i + 12, 1)
    return [t, i]
def lst(e, free=None):
    crt(e); l = e.alloc(0x24); n = e.r.randrange(0, 5); cap = n + e.r.choice([0, 0, 2]); m = e.alloc(12 * cap) if cap else 0; order = list(range(n)); e.r.shuffle(order); k = e.r.randrange(0, n + 1); used, fr = order[:k], order[k:]
    for j, i in enumerate(used): e.wi(m + 12 * i, 50 + i, used[j - 1] if j else -1, used[j + 1] if j + 1 < k else -1)
    for j, i in enumerate(fr): e.wi(m + 12 * i, 50 + i, e.r.choice([i, i, -1]) if False else i, fr[j + 1] if j + 1 < len(fr) else -1)
    e.wi(l, m, cap, e.r.choice([0, 0, 3, -1]) if free else e.r.choice([0, 0, 3]), used[0] if k else -1, used[-1] if k else -1, fr[0] if fr else -1, k, n, m); return l
CASES = [case('CCacheEntry_Construct', lambda e: [e.r.choice([0, e.alloc(24)])]), case('CCacheEntry_Destruct', withcrt(lambda e: [(lambda a: (e.wi(a + 4, e.r.choice([0, 9])), a)[1])(e.alloc(24))])), case('CacheTree_Links', lambda e: [ck(e, 5), e.r.choice([0, 1, 4, -1])]), case('CacheTree_NewNode', lambda e: [grow(e, ck(e), 0x28)]),
    case('CacheTree_RotateLeft', rots(0x28, 4, ck7)), case('CacheTree_RotateRight', rots(0x28, 0, ck7)), case('CacheTree_InsertRebalance', rebs(0x28, ck9), n=400), case('CacheTree_InsertAt', leafs(0x28, ck9), n=300), case('CacheTree_InsertNode', lambda e: [grow(e, ck(e), 0x28), ent(e)], n=300), case('CacheTree_Find', lambda e: [ck(e), ent(e)]),
    case('CacheTree_RemoveRebalance', _rr, n=600), case('CacheTree_RemoveAt', _rem, n=800), case('CacheTree_RemoveAll', lambda e: [fnode(e, ck(e))]), case('CacheTree_Purge', lambda e: (lambda t: (e.wi(t + 12, e.r.choice([0, -1])), [t])[1])(ck(e))),
    case('CUtlLinkedList_AllocInternal', lambda e: [lst(e), B(e)]), case('CUtlLinkedList_Unlink', lambda e: [lst(e), e.r.randrange(-1, 5)]), case('CUtlLinkedList_AddToHead', lambda e: [lst(e), ent(e)]), case('CUtlLinkedList_RemoveAll', lambda e: [lst(e)]), case('CUtlLinkedList_Destruct', lambda e: [lst(e, 1)])]
