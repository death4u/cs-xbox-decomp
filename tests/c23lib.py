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
B = lambda e, p=.5: int(e.r.random() < p)
def find(e, garbage=0.0):
    """FindEntityByString over the entities made so far (in order), by class name or target name"""
    def f(a):
        eds = [e.edict(o) for o in e.ents]; k = eds.index(a[0]) + 1 if a[0] in eds else 0; key = {b'classname': 0, b'targetname': 0x1CC, b'target': 0x1C8}[e.cs(a[1])]; want = e.cs(a[2])
        for o in e.ents[k:]:
            if e.ru(e.pev(o) + key) and e.cs(e.strs + e.ru(e.pev(o) + key)) == want: return e.edict(o)
        return 0
    e.engine('FindEntityByString', ret=f)
RULES = 'CHalfLifeMultiplay'
def rules(e, rnd=True, **kw):
    """g_pGameRules with plausible contents"""
    g = e.gamerules(); c = e.r.choice
    if rnd:
        e.set(g, RULES, m_iNumCTWins=e.r.randrange(9), m_iNumTerroristWins=e.r.randrange(9), m_iAccountCT=e.r.randrange(5000), m_iAccountTerrorist=e.r.randrange(5000), m_iAutoBalance=c([0, 1, 1]),
              m_flTerroristScale=c([1.0, 1.1, 1.5, 0.9]), m_flCTScale=c([1.0, 1.1, 1.5, 0.9]), m_iNumCT=e.r.randrange(6), m_iNumTerrorist=e.r.randrange(6))
    e.set(g, RULES, **kw); return g
def client(e, p=.15): e.wi(0x7D6D4C, B(e, p))
def singleplayer(e): e.wi(0x552084, B(e, .2)); e.wi(0x552080, B(e, .2)); e.wi(0x5259E0, e.r.choice([0, 1, 2, 2, 3]))
def bots(e): o = e.alloc(64); e.wi(o, e.vtable('CBotManager', 40)); e.wi(0x552A8C, o); return o
DORMANT = 0x80000000
def team(e, n=5, teams=(1, 2, 1, 2, 0, 3), dormant=.1, **kw):
    r = []
    for i in range(e.r.randrange(n + 1)):
        p = e.player(flags=DORMANT if B(e, dormant) else 8, deadflag=e.r.choice([0, 0, 1, 2]), netname=e.string('P%d' % i)); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice(teams), m_iMenu=e.r.choice([0, 0, 0, 3]), m_bEscaped=B(e, .4), m_bHasC4=B(e, .2), **kw)
        e.virtual(p, 'CBaseEntity', 'IsPlayer', 1 if B(e, .9) else 0); e.virtual(p, 'CBaseEntity', 'IsAlive', B(e)); e.virtual(p, 'CBasePlayer', 'IsBot', B(e)); r.append(p)
    return r
