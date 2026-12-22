"""botlib_c24: common setup of the bot tests"""
from c2lib import *
import c2lib
_env = c2lib.Env.__init__
def _init(e, *a):
    _env(e, *a); e.wu(0x370670, 0x23523C, 0x234EE9, 0x234F4E, 0x234E91, 0x234F34, 0x23523C)     # what the C runtime's _cfltcvt_init does: %f in sprintf
if c2lib.Env.__init__.__name__ != '_init': c2lib.Env.__init__ = _init
G_BOTDEBUG = 0x37BF74
def cv(e, name_addr, v): e.f(name_addr + 12, v)
def flip(e, p=0.5): return e.r.random() < p
def uni(e, a, b): return e.r.uniform(a, b)
def vec(e, r=2000.0): return [e.r.uniform(-r, r) for _ in range(3)]
def now(e): return e.rf(e.globals)
def anglevectors(e):
    """the client engine's AngleVectors behind UTIL_MakeVectors"""
    def cb(e, a):
        p, y, r = [math.radians(x) for x in struct.unpack('<3f', bytes(e.u.mem_read(a[0], 12)))]
        sp, cp, sy, cy, sr, cr = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
        F = (cp * cy, cp * sy, -sp); RR = (-sr * sp * cy + cr * sy, -sr * sp * sy - cr * cy, -sr * cp); U = (cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp)
        for x, v in zip(a[1:], (F, RR, U)):
            if x: e.w(x, struct.pack('<3f', *v)) if (DATA0 <= x < DATA1 or SCR <= x < SCR_END) else e.u.mem_write(x, struct.pack('<3f', *v))
    e.wu(0x543148, e.fn('AngleVectors', 'v', 'vooo', cb=cb))
def debug(e):
    """bot_debug: often on, so that the messages are compared"""
    e.f(G_BOTDEBUG, e.r.choice([0.0, 1.0, 2.0, 2.0, 3.0, 4.0]))
def player(e, team=None, cls='CBasePlayer', name=None, alive=None, **pev):
    p = e.player(cls, 0x3000, origin=pev.pop('origin', None) or vec(e), **pev)
    if team is None: team = e.r.choice([1, 2])
    e.set(p, 'CBasePlayer', m_iTeam=team, m_iFOV=e.r.choice([90, 40, 15, 55]))
    e.set(e.pev(p), 'entvars_t', netname=e.string(name if name is not None else 'p%d' % len(e.ents)))
    e.virtual(p, 'CBaseEntity', 'IsPlayer', 1)
    e.virtual(p, 'CBaseEntity', 'IsAlive', (flip(e, 0.75) if alive is None else alive) * 1)
    return p
def bot(e, team=None, **pev):
    b = player(e, team, 'CCSBot', alive=pev.pop('alive', None), v_angle=[uni(e, -80, 80), uni(e, 0, 360), 0.0], maxspeed=uni(e, 100, 260), **pev); debug(e)
    return b
def players(e, n=None):
    """a bot (entity 1..) among other players; fills the maxClients slots partly"""
    n = e.r.randint(1, 7) if n is None else n; k = e.r.randrange(n); r = []
    for i in range(n):
        if i == k: b = bot(e); r.append(b)
        else:
            p = player(e, name='' if flip(e, 0.1) else None); r.append(p)
            if flip(e, 0.1): e.virtual(p, 'CBaseEntity', 'IsPlayer', 0)
            if flip(e, 0.1): e.wi(e.edict(p), 1)
            elif flip(e, 0.05): e.wu(e.edict(p) + 0x7C, 0)
    e.wi(e.globals + 0x90, e.r.choice([n, n + 2, 32]))
    if flip(e):
        w = r[0]; e.set(e.pev(w), 'entvars_t', iuser1=e.r.randrange(0, 6), iuser2=k + 1 if flip(e, 0.8) else 0)
        if flip(e): e.set(w, 'CBasePlayer', m_iTeam=3)
        elif flip(e, 0.7): e.set(e.pev(w), 'entvars_t', flags=0x4000000)
    return b, r
def handle(e, a, obj, p_stale=0.1):
    """an EHANDLE at address a: obj (0 = NULL), sometimes stale"""
    if not obj: e.wu(a, 0, 0); return
    ed = e.edict(obj); s = e.ru(ed + 4)
    if not s: s = 5 + len(e.ents); e.wu(ed + 4, s)
    e.wu(a, ed, s + 1 if flip(e, p_stale) else s)
def fld(e, b, name): return b + e.off('CCSBot', name)[0]
def V3(e, r=2000.0, v=None): a = e.alloc(12); e.f(a, *(v or vec(e, r))); return a
