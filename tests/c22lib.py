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
def class_cases(*names):
    """GetClassPtr functions (the branch for a failed allocation would write to address 4) and the entity factories of 9 bytes"""
    a = [SIGS[n][0] for n in names]; sizes(**{"F%X" % x: 9 for n, x in zip(names, a) if not n.startswith("GetClassPtr")})
    return [case(n, class_ptr, n=40) for n in names]
def keyvalue(e, keys, values=('0', '1', '7', '-3', '2.5', 'abc', '')):
    """a KeyValueData with a random key of the list (or a prefix / unknown one)"""
    k = e.alloc(16); key = e.r.choice(list(keys)); w = e.r.random()
    if w < 0.1: key = key + 'x'
    elif w < 0.15: key = 'classname'
    e.wi(k, e.cstr('class'), e.cstr(key), e.cstr(e.r.choice(values)), 9); return k
def libc(e):
    """malloc / free of the C library as logged stubs with real memory"""
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(max(a[0], 4))); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def toggle(e, o, cls, **kw):
    """arguments of a Use function"""
    if kw: e.set(o, cls, **kw)
    return [o, 0, 0, e.r.randrange(0, 4), 0.0]
def trace(e, ents=(), frac=(0.0, 0.3, 0.7, 1.0), s=1000):
    """TraceLine / ClientSide_TraceLine / TraceHull with a random result"""
    def tr(e, a, k=-1):
        hit = e.edict(e.rs.choice(ents)) if ents and e.rs.random() < 0.85 else 0
        e.u.mem_write(a[k], struct.pack('<4i8fIi', 0, 0, 1, 0, e.rs.choice(frac), *[e.rs.uniform(-s, s) for _ in range(3)], e.rs.uniform(-9, 9), *[e.rs.uniform(-1, 1) for _ in range(3)], hit, e.rs.randrange(8)))
    e.engine('TraceLine', fn=tr); e.engine('TraceHull', fn=tr); e.stub('ClientSide_TraceLine', fn=tr)
def saverest(cls):
    """cases for the Save and Restore of a class"""
    def st(e):
        l = [min(1, e.r.randrange(4)) for _ in range(9)]
        for f in ('CSave_WriteFields', 'CRestore_ReadFields'): e.stub(f, lambda a: l.pop(0))      # one list for the original and the C entry
        return [e.ent(), e.alloc(16)]
    return [case(cls + k, st, n=60) for k in ('_Save', '_Restore') if cls + k in SIGS]
AMMO = ['9mm', 'buckshot', '556Nato', '556NatoBox', '762Nato', '45acp', '50AE', '338Magnum', '57mm', '357SIG', 'Flashbang', 'HEGrenade', 'SmokeGrenade', 'C4']
SEMI = [16, 17, 1, 26, 10, 11, 2]
def item_info(e, i, a1=None, a2=None, clip=None, flags=None):
    """g_ItemInfoArray[i]"""
    r = e.r; a = 0x527D40 + 44 * i
    a1 = e.cstr(r.choice(AMMO)) if a1 is None else a1; a2 = r.choice([0, 0, e.cstr(r.choice(AMMO))]) if a2 is None else a2
    e.wi(a, r.randrange(5), r.randrange(9), a1, r.choice([-1, 30, 90, 120]) if a1 else -1, a2, 40 if a2 else -1, e.cstr('weapon_x'), r.choice([-1, 7, 20, 30]) if clip is None else clip, i, r.choice([0, 1, 2, 3]) if flags is None else flags, 5)
def ammo_registry(e):
    for i, n in enumerate(AMMO): e.wi(0x5282C0 + 8 * (i + 1), e.cstr(n), i + 1)
    e.wi(0x552A90, len(AMMO))
def vectors(e):
    """orientation vectors in gpGlobals, the client's globals, the AngleVectors function pointer"""
    c = e.alloc(0x100); e.wu(0x552B94, c)
    for g in (e.globals, c): e.f(g + 0x28, *[e.r.uniform(-1, 1) for _ in range(9)])
    e.wu(0x543148, e.fn('AngleVectors', 'v', 'vppp'))
def weapon(e, cls='CBasePlayerWeapon', i=None, player=None, **kw):
    r = e.r; i = r.choice([1, 5, 10, 16, 17, 18, 28, 29, 6, 4, 2]) if i is None else i; t = e.rf(e.globals)
    p = player or e.player(origin=vec(e), view_ofs=[0.0, 0.0, 17.0], velocity=vec(e, 300), v_angle=vec(e, 180), punchangle=vec(e, 9), button=0, weapons=r.choice([0, 4, 0xF0]), viewmodel=5, weaponmodel=6)
    o = e.ent(cls, classname=r.choice(['weapon_m3', 'weapon_xm1014', 'weapon_ak47']), origin=vec(e), angles=vec(e, 90), body=r.randrange(4), effects=r.choice([0, 0x80, 0x82]))
    d = dict(m_pPlayer=p, m_iId=i, m_iPrimaryAmmoType=r.randrange(0, 6), m_iSecondaryAmmoType=r.randrange(-1, 3), m_iClip=r.choice([-1, 0, 1, 7, 30]), m_iDefaultAmmo=r.choice([0, 30]), m_iClientClip=r.choice([0, 1, 7]), m_iClientWeaponState=r.choice([0, 1, 0x40]), m_iPlayEmptySound=r.randrange(2))
    d.update(kw); e.set(o, 'CBasePlayerWeapon', **d); item_info(e, i); vectors(e); client(e, 0.15); e.pl = p; ammo_registry(e)
    e.set(p, 'CBasePlayer', m_rgAmmo=[r.choice([0, 0, 5, 100]) for _ in range(32)], m_iFOV=r.choice([90, 40]), m_iClientFOV=r.choice([90, 90, 40]), random_seed=r.randrange(999), ammo_9mm=50, ammo_556nato=60, m_iHideHUD=0xFF, m_bShieldDrawn=1, m_szAnimExtention=b'onehanded\0')
    return o
def rules(e, **kw):
    """game rules whose virtuals return the given values"""
    g = e.gamerules()
    for k, v in kw.items(): e.virtual(g, 'CHalfLifeMultiplay', k, v)
    return g
def ret_vec(e, obj, cls, name, v):
    e.virtual(obj, cls, name, lambda a: a[1], fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *v)))
