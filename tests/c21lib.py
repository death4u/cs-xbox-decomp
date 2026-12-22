"""helpers of the player.cpp tests"""
from c2lib import *
CLIENTSIDE = 0x7D6D4C
def find_by_class(e):
    """FindEntityByString("classname", x) over the entities made so far (edict order)"""
    def f(a):
        eds = [e.edict(o) for o in e.ents]; k = eds.index(a[0]) + 1 if a[0] in eds else 0
        if e.cs(a[1]) == b'classname':
            for o in e.ents[k:]:
                if e.cs(e.strs + e.ru(e.pev(o))) == e.cs(a[2]): return e.edict(o)
        elif e.cs(a[1]) == b'targetname':
            for o in e.ents[k:]:
                if e.cs(e.strs + e.ru(e.pev(o) + 0x1CC)) == e.cs(a[2]): return e.edict(o)
        return 0
    e.engine('FindEntityByString', ret=f)
def world(e):
    """entity 0: EntOffsetOfPEntity gives 0 for it"""
    w = e.ent(classname='worldspawn'); eds = lambda: [e.edict(o) for o in e.ents]
    e.engine('EntOffsetOfPEntity', ret=lambda a: eds().index(a[0]) << 4 if a[0] in eds() else 0)
    e.engine('PEntityOfEntOffset', ret=lambda a: eds()[a[0] >> 4] if a[0] >> 4 < len(eds()) else 0)
    e.engine('IndexOfEdict', ret=lambda a: eds().index(a[0]) if a[0] in eds() else 0)
    e.engine('PEntityOfEntIndex', ret=lambda a: eds()[a[0]] if a[0] < len(eds()) else 0)
    return w
def B(e, p=0.5): return int(e.r.random() < p)
def near(e, *v):
    """one of the values, or just beside it"""
    return e.r.choice(v) + e.r.choice([0.0, 0.0, 0.5, -0.5, 3.0, -3.0])
def vec(e, r=1000): return [e.r.uniform(-r, r) for _ in range(3)]
def clientside(e, p=0.1): e.wi(CLIENTSIDE, B(e, p))
def cvarval(e, addr, v): e.f(addr + 12, v)
# functions that Ghidra split (or missed): their real sizes, for the coverage
import c2lib as _c2; _c2.fsize(0); _c2._fsize.update({0x121DE0: 0x122836 + 6 - 0x121DE0, 0x1219E0: 0x121AAF - 0x1219E0, 0x120600: 0x12071E - 0x120600})
