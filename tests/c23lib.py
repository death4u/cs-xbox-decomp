"""c23lib: helpers of agent 3's tests"""
from c2lib import *
import c2lib
def size(**kw):
    """sizes of functions Ghidra's list lacks: size(a14AA60=25)"""
    fsize(0)
    for k, v in kw.items(): c2lib._fsize[int(k[1:], 16)] = v
def vec(e, r=4000.0): return [e.r.uniform(-r, r) for _ in range(3)]
def pvec(e, r=4000.0, v=None): a = e.alloc(12); e.f(a, *(v or vec(e, r))); return a
def maxcl(e, n): e.wi(e.globals + 0x90, n)
def now(e): return e.rf(e.globals)
def near(e, x, d=1.0): return x + e.r.choice([-d, -d / 2, 0.0, d / 2, d])   # float compares: below, equal, above
def players(e, n=4, slots=5, kinds=None, cls='CBasePlayer'):
    """client slots 1..slots: players, free edicts, edicts without private data.  Returns the player objects (the present ones)"""
    r = []
    for i in range(slots):
        k = e.r.choice(['ok', 'ok', 'ok', 'free', 'nopriv']) if kinds is None else e.r.choice(kinds); o = e.player(cls)
        if k == 'free': e.wi(e.edict(o), 1)
        elif k == 'nopriv': e.wi(e.edict(o) + 0x7C, 0)
        else: r.append(o)
        e.virtual(o, 'CBaseEntity', 'IsNetClient', e.r.choice([0, 1, 1])); e.virtual(o, 'CBaseEntity', 'IsPlayer', 1)
    maxcl(e, e.r.randrange(max(1, slots - 1), slots + 1)); return r
