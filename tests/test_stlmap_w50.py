"""w50: map erase(range) / ~map()"""
from w3lib import wr
from test_stl_w12 import rtree, setup, TREE, TOUT, OBJ
def rng(r, head, ns):
    if r.random() < 0.4 or not ns: return head if not ns else ns[0], head
    i = r.randrange(len(ns)); j = r.randrange(i, len(ns) + 1)
    return ns[i], (ns + [head])[j]
def _ri(r, u):
    c = setup(r, u); head, ns = rtree(r, u, c, 0x18, 0x15, False); f, l = rng(r, head, ns); return [TREE, OBJ, f, l]
def _rs(r, u):
    c = setup(r, u); head, ns = rtree(r, u, c); f, l = rng(r, head, ns); return [TREE, OBJ, f, l]
def _di(r, u): c = setup(r, u); rtree(r, u, c, 0x18, 0x15, False); return [TREE]
def _ds(r, u): c = setup(r, u); rtree(r, u, c); return [TREE]
CASES = [
    dict(orig=0x014A20, new='TreeI_EraseRange', args=_ri, orig_regs={'esi': 0}, ret='eax', out=TOUT, n=400),
    dict(orig=0x014AA0, new='MapSI_EraseRange', args=_rs, orig_regs={'esi': 0}, ret='eax', out=TOUT, n=400),
    dict(orig=0x013620, new='TreeI_Destruct', args=_di, orig_regs={'eax': 0}, out=TOUT, n=200),
    dict(orig=0x013660, new='MapSI_Destruct', args=_ds, orig_regs={'eax': 0}, out=TOUT, n=200),
]
def _ce(r, u): setup(r, u); return [OBJ]
CASES.append(dict(orig=0x0147D0, new='MStr_ConstructEmpty', args=_ce, orig_regs={'ecx': 0}, ret='eax', out=TOUT, n=10))
