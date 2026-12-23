"""w9: the SXWad directory: map<string, entry> (MSVC 7.1 _Tree, 0x1FCC80-0x1FD9E0) and vector<string> helpers"""
import struct
from difftest import SCRATCH
from w9util import *
from w3lib import wr
S = SCRATCH
MAP = OBJ + 0x10
def rdi(u, a): return struct.unpack('<I', u.mem_read(a, 4))[0]
def nil(u, n): return u.mem_read(n + 0x35, 1)[0]
def inorder(u):
    head = rdi(u, MAP + 4); out = []
    def walk(n):
        if nil(u, n): return
        walk(rdi(u, n)); out.append(n); walk(rdi(u, n + 8))
    walk(rdi(u, head + 4)); return head, out
def tree(r, u, nmin=0):
    ents = opened(r, u, n=r.choice([nmin, 1, 2, 3, 8, 30, 60]) if nmin == 0 else r.randrange(nmin, 60))
    return ents
def mstr(u, a, s, heapbuf):
    """a basic_string at a holding s (long strings in heapbuf)"""
    b = s.encode()
    if len(b) < 16: u.mem_write(a, struct.pack('<I', 0) + b.ljust(16, b'\0') + struct.pack('<II', len(b), 15))
    else: u.mem_write(heapbuf, b + b'\0'); u.mem_write(a, struct.pack('<II', 0, heapbuf) + bytes(12) + struct.pack('<II', len(b), len(b) | 15))
KEY = S + 0x30000; KEYBUF = S + 0x30100; OUT = S + 0x30400
def key(r, u, ents):
    if ents and r.random() < 0.6: k = r.choice(ents)[0].lower()
    else: k = ''.join(r.choice('abcxyz019_.\\') for _ in range(r.randrange(0, 30)))
    mstr(u, KEY, k, KEYBUF); wr(u, KEY + 0x1C, 'III', r.randrange(1 << 32), r.randrange(1 << 32), r.randrange(1 << 32))
    return k
MAPOUT = [(OBJ, 0x2C4, 'bytes')] + HEAPOUT + [(OUT, 8, 'bytes')]
def _lb(r, u): ents = tree(r, u); key(r, u, ents); return [MAP, KEY]
def _find(r, u): ents = tree(r, u); key(r, u, ents); return [MAP, KEY, OUT]
def _index(r, u): ents = tree(r, u); key(r, u, ents); return [MAP, KEY]
def _insert(r, u): ents = tree(r, u); key(r, u, ents); return [MAP, OUT, KEY]
def _hint(r, u):
    ents = tree(r, u); key(r, u, ents); head, ns = inorder(u)
    return [MAP, OUT, r.choice(ns + [head, head]), KEY]
def _node(r, u, need=None):
    tree(r, u, 1); head, ns = inorder(u)
    if need: ns = [n for n in ns if not nil(u, rdi(u, n + need))] or ns
    return head, ns
def _incdec(r, u):
    head, ns = _node(r, u); wr(u, OUT, 'I', r.choice(ns + [head])); return [OUT]
def _minmax(r, u): head, ns = _node(r, u); return [r.choice(ns)]
def _lrot(r, u):
    head, ns = _node(r, u, 8); return [r.choice(ns), MAP]
def _rrot(r, u):
    head, ns = _node(r, u, 0); return [r.choice(ns), MAP]
def _erase(r, u): head, ns = _node(r, u); return [MAP, OUT, r.choice(ns)]
def _erange(r, u):
    head, ns = _node(r, u); ns = ns + [head]
    if r.random() < 0.3: return [MAP, OUT, ns[0], head]
    i = r.randrange(len(ns)); j = r.randrange(i, len(ns)); return [MAP, OUT, ns[i], ns[j]]
def _etree(r, u): head, ns = _node(r, u); return [MAP, r.choice(ns + [rdi(u, head + 4)])]
def _buyhead(r, u): heap(u); return []
PAIR = S + 0x30800
def _buynode(r, u):
    heap(u); key(r, u, []); return [S + 0x100, S + 0x200, S + 0x300, KEY, r.choice([0, 1])]
def _cnode(r, u):
    heap(u); key(r, u, []); u.mem_write(S + 0x1000, bytes(r.randrange(256) for _ in range(0x38)))
    return [S + 0x1000, S + 0x100, S + 0x200, S + 0x300, KEY, r.choice([0, 1])]
def _tidy(r, u):
    heap(u); key(r, u, []); return [KEY]
CASES = [
    dict(orig=0x1FD3D0, new='SXDir_LowerBound', args=_lb, orig_regs={'eax': 0, 'edi': 1}, ret='eax', n=150),
    dict(orig=0x1FCD70, new='SXDir_Find', args=_find, orig_regs={'esi': 0, 'eax': 1, 'ebx': 2}, ret='eax', out=MAPOUT, n=150),
    dict(orig=0x1FCC80, new='SXDir_Index', args=_index, orig_regs={'ecx': 1}, ret='eax', out=MAPOUT, n=150),
    dict(orig=0x1FD0B0, new='SXDir_Insert', args=_insert, orig_regs={'ebx': 1}, ret='eax', out=MAPOUT, n=150),
    dict(orig=0x1FCEE0, new='SXDir_InsertHint', args=_hint, orig_regs={'ecx': 0, 'esi': 1, 'eax': 3}, ret='eax', out=MAPOUT, n=200),
    dict(orig=0x1FD920, new='SXDir_Dec', args=_incdec, orig_regs={'edx': 0}, out=MAPOUT, n=100),
    dict(orig=0x1FD980, new='SXDir_Inc', args=_incdec, orig_regs={'edx': 0}, out=MAPOUT, n=100),
    dict(orig=0x1FD8E0, new='SXDir_Max', args=_minmax, orig_regs={'eax': 0}, ret='eax', n=50),
    dict(orig=0x1FD900, new='SXDir_Min', args=_minmax, orig_regs={'eax': 0}, ret='eax', n=50),
    dict(orig=0x1FD710, new='SXDir_Lrotate', args=_lrot, orig_regs={'ecx': 0}, out=MAPOUT, n=60),
    dict(orig=0x1FD770, new='SXDir_Rrotate', args=_rrot, orig_regs={'ecx': 0}, out=MAPOUT, n=60),
    dict(orig=0x1FD420, new='SXDir_Erase', args=_erase, ret='eax', out=MAPOUT, n=200),
    dict(orig=0x1FD1B0, new='SXDir_EraseRange', args=_erange, orig_regs={'esi': 0}, ret='eax', out=MAPOUT, n=100),
    dict(orig=0x1FD8A0, new='SXDir_EraseTree', args=_etree, orig_regs={'ecx': 0}, out=MAPOUT, n=50),
    dict(orig=0x1FD7D0, new='SXDir_BuyHead', args=_buyhead, ret='eax', out=HEAPOUT, n=5),
    dict(orig=0x1FD810, new='SXDir_BuyNode', args=_buynode, ret='eax', out=HEAPOUT, n=50),
    dict(orig=0x1FD9E0, new='SXDir_ConstructNode', args=_cnode, orig_regs={'esi': 0, 'eax': 1, 'ecx': 2, 'edx': 3}, ret='eax', out=HEAPOUT + [(S + 0x1000, 0x38, 'bytes')], n=50),
    dict(orig=0x1FCDD0, new='MStr_Tidy', args=_tidy, orig_regs={'esi': 0}, out=HEAPOUT + [(KEY, 0x1C, 'bytes')], n=30),
]
# the name vector
VEC = OBJ
def _vec(r, u):
    ents = opened(r, u, n=r.choice([0, 1, 3, 10, 40])); return ents
def _resize(r, u):
    _vec(r, u); k = key(r, u, [])
    return [OBJ, r.choice([0, 1, 2, 5, 12, 40, 50])] + list(struct.unpack('<7I', u.mem_read(KEY, 0x1C)))
def _vrange(r, u):
    ents = _vec(r, u); f, l = rdi(u, OBJ + 4), rdi(u, OBJ + 8); n = (l - f) // 0x1C
    i = r.randrange(n + 1); j = r.randrange(i, n + 1); return [f + 0x1C * i, f + 0x1C * j]
def _verase(r, u):
    a, b = _vrange(r, u); return [OBJ, OUT, a, b]
def _destroy(r, u): return _vrange(r, u)
def _copy(r, u):
    a, b = _vrange(r, u); f = rdi(u, OBJ + 4); return [a, f, b]
CASES += [
    dict(orig=0x1FCE00, new='SXNames_Resize', args=_resize, orig_regs={'edi': 0, 'ecx': 1}, out=MAPOUT, n=60),
    dict(orig=0x1FD060, new='SXNames_EraseRange', args=_verase, ret='eax', out=MAPOUT, n=60),
    dict(orig=0x0DA140, new='MStr_DestroyRange', args=_destroy, orig_regs={'eax': 0, 'edi': 1}, out=MAPOUT, n=40),
    dict(orig=0x0DE740, new='MStr_CopyRange', args=_copy, orig_regs={'eax': 0, 'ecx': 1, 'ebx': 2}, ret='eax', out=MAPOUT, n=40),
]
