"""the list of the places that allocate memory (src/engine/alloc_places_c2.c)"""
from eng24lib import *
import mesh23lib as M
sizes({0xC8C70: 0x30})
def cstr28(e, a): cstring(e, a, e.r.choice(['gl_draw.c(120)', 'a.c(1)', 'c:\\goldsrc-xbox\\engine\\model.c(1031)', '']))
def tree(e, k=None, a=None, same=False):
    M.Tree.redfull = e.r.random() < .5
    def fill(e, p): cstr28(e, p - 4); e.wi(p + 24, e.r.choice([4, 16, 100]) if same else e.ri(p - 4))
    return M.Tree(e, M.keys(e) if k is None else k, 0x30, 0x2D, a, fill)
def val(e, k): v = e.alloc(0x20); cstr28(e, v); e.wi(v + 0x1C, k); return v
def _con(e): libc(e); return [e.alloc(12)]
def _des(e): libc(e); return [tree(e).a]
def _ins(e): libc(e); t = tree(e); return [t.a, e.alloc(8), val(e, M.pick(e, t.keys))]
def _at(e):
    libc(e); t = tree(e); k = M.pick(e, [])
    while k in t.keys: k = e.r.randrange(-90, 90)
    w, l = t.leaf(k); return [t.a, e.alloc(4), l, w, val(e, k)]
def _range(e): libc(e); t = tree(e); k = t.keys; i = e.r.choice([0, e.r.randrange(len(k) + 1)]); j = e.r.choice([len(k), e.r.randrange(i, len(k) + 1)]); n = [t.nodes[x] for x in k] + [t.head]; return [t.a, e.alloc(4), n[i], n[j]]
def _erase(e):
    libc(e); t = tree(e)
    while not t.keys: t = tree(e)
    return [t.a, e.alloc(4), t.nodes[e.r.choice(t.keys)]]
def _sub(e): libc(e); t = tree(e); return [t.a, e.ru(t.head + 4)]
def glob(e, null=.2): libc(e); printf(e); e.wu(0x552340, 0 if B(e, null) else tree(e, same=B(e, .3)).a)
def _new(e): glob(e); return []
def _print(e): glob(e, 0); return []
CASES = [case('AllocPlaces_Construct', _con, n=5), case('AllocPlaces_Destruct', _des), case('AllocPlaces_Insert', _ins, n=300), case('AllocPlaces_InsertAt', _at, n=500), case('AllocPlaces_EraseRange', _range),
    case('AllocPlaces_Erase', _erase, n=800, mincov=60), case('AllocPlaces_EraseSubtree', _sub), case('AllocPlaces_New', _new, n=40), case('AllocPlaces_Print', _print), case('X_AllocLocations_f', _new, n=60)]
