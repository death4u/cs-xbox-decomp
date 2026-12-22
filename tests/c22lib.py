"""c22lib: set-ups shared by the tests of agent 2 (0x126000-0x13A800)"""
from c2lib import *
import c2lib, os
KILLME, DORMANT = 0x40000000, 0x80000000
def vec(e, s=4000, z=0.2): return [0.0 if e.r.random() < z else e.r.uniform(-s, s) for _ in range(3)]
def chance(e, p=0.5): return e.r.random() < p
def client(e, p=0.3): e.wi(0x7D6D4C, chance(e, p))
def sizes(**kw):
    """sizes of functions that Ghidra did not list (reached only through pointers): F12ACC0=163"""
    c2lib.fsize(0)
    for k, v in kw.items(): c2lib._fsize[int(k[1:], 16)] = v
def class_ptr(e):
    """entvars_t argument of a GetClassPtr: new entity, entity that has its object, or NULL"""
    o = e.ent(); w = e.r.randrange(4); e.engine('PvAllocEntPrivateData', e.alloc(0x400))
    if w: e.wi(e.edict(o) + 0x7C, 0)
    if w == 1: e.engine('CreateEntity', e.edict(o)); return [0]
    return [e.pev(o)]
def class_cases(*names): return [case(n, class_ptr, n=40) for n in names]
def keyvalue(e, keys, values=('0', '1', '7', '-3', '2.5', 'abc', '')):
    """a KeyValueData with a random key of the list (or a prefix / unknown one)"""
    k = e.alloc(16); key = e.r.choice(list(keys)); w = e.r.random()
    if w < 0.1: key = key + 'x'
    elif w < 0.15: key = 'classname'
    e.wi(k, e.cstr('class'), e.cstr(key), e.cstr(e.r.choice(values)), 9); return k
def libc(e):
    """malloc / free of the C library as logged stubs with real memory"""
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(max(a[0], 4))); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
