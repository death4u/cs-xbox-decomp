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
from test_hostage_localnav_c24 import tracer
STATES = dict(idle=0x964, hunt=0x968, attack=0x970, investigate=0x9AC, buy=0x9BC, move=0x9C8, fetch=0x9E0, plant=0x9E4, defuse=0x9E8, hide=0x9EC, escape=0xA20, follow=0xA24, use=0xA38)
def manager(e):
    m = e.alloc(0x2E0); e.wu(m, e.vtable('CCSBotManager', 16)); e.wu(0x552A8C, m); t = now(e)
    e.set(m, 'CCSBotManager', m_gameScenario=e.r.randrange(0, 5), m_zoneCount=e.r.randrange(0, 5), m_isBombPlanted=flip(e, 0.3) * 1, m_bombPlantTimestamp=t - uni(e, 0, 40), m_earliestBombPlantTimestamp=t + uni(e, -9, 9), m_roundStartTimestamp=t - e.r.choice([1.0, 10.0, 30.0, 60.0, 200.0]))
    for i in range(4):
        z = m + 0x20 + 0x74 * i; e.wi(z + 0x44, e.r.choice([0, 1, 5, 16])); e.f(z + 0x48, *vec(e)); e.wi(z + 0x58, i); lo = vec(e); e.f(z + 0x5C, *lo, *[x + 200 for x in lo])
        for k in range(16): e.wu(z + 4 + 4 * k, navarea(e) if flip(e, 0.9) else 0)
    return m
def navarea(e, size=100.0):
    a = e.alloc(0x240); x, y, z = vec(e, 1000); w, h = uni(e, 26, size), uni(e, 26, size)
    e.wi(a, e.r.randrange(1, 999)); e.f(a + 4, x, y, z, x + w, y + h, z + e.r.choice([0.0, 20.0]), x + w / 2, y + h / 2, z); e.b(a + 0x28, e.r.choice([0, 0, 1, 2, 4, 8])); return a
def gun(e, b, id=None, slot=None):
    w = e.ent('CBasePlayerWeapon', size=0x200, classname='weapon_x%d' % len(e.ents)); i = id or e.r.choice([1, 3, 4, 9, 25, 10, 11, 13, 16, 17, 18, 20, 24, 26, 28, 29, 29]); e.wi(0x527D40 + 0x2C * i + 0x1C, e.r.randrange(1, 100))
    e.set(w, 'CBasePlayerWeapon', m_iId=i, m_iClip=e.r.choice([-1, 0, 0, 5, 30, 90]), m_iPrimaryAmmoType=e.r.randrange(0, 32), m_fInReload=flip(e, 0.08) * 1, m_fInSpecialReload=flip(e, 0.08) * 1)
    if slot is not None: e.wu(b + 0x5FC + 4 * slot, w)
    return w
def csbot(e, **kw):
    """a CCSBot with weapons, states, a manager and plausible timers"""
    b = bot(e, **{k: kw.pop(k) for k in list(kw) if k in ('team', 'alive')}); m = manager(e); t = now(e); f = lambda lo, hi: uni(e, lo, hi)
    for i in range(32): e.wi(b + 0x620 + 4 * i, e.r.choice([0, 0, 30, -1]))
    ws = [gun(e, b, None if s != 3 else 29, s) for s in range(1, 5) if flip(e, 0.8)]
    if ws and flip(e, 0.95): e.wu(b + 0x614, e.r.choice(ws))
    for n, o in STATES.items(): e.wu(b + o, e.vtable('BotState', 4)); nm = e.cstr(n); e.mc.act[e.ru(e.ru(b + o) + 12)] = e._mk('v:GetName ' + n, 's', [('ecx', 'p')], 'r', None, nm)
    e.wu(b + 0xA44, b + e.r.choice(list(STATES.values())))
    e.set(b, 'CCSBot', m_skill=f(0, 1), m_aggression=f(0, 1), m_reactionTime=f(0, 0.5), m_combatRange=375.0, m_safeTime=f(0, 40), m_blindTimestamp=t + e.r.choice([-5, -5, -5, -5, -5, 1]), m_surpriseDelay=f(0, 0.2), m_surpriseTimestamp=t - f(0, 20), m_isAttacking=flip(e, 0.4) * 1, m_task=e.r.randrange(20),
        m_attackDelay=f(0, 0.5), m_lastSawEnemyTimestamp=t - e.r.choice([0.5, 2.9, 3.1, 4.9, 10, 40]), m_nearbyEnemyCount=e.r.choice([0, 1, 3]), m_fireWeaponTimestamp=t + e.r.choice([-1, -1, 0, 1]), m_currentEnemyAcquireTimestamp=t - f(0, 1.5), m_isEnemyVisible=flip(e, 0.8) * 1,
        m_aimSpreadTimestamp=t - f(0, 3), m_aimOffsetTimestamp=t + e.r.choice([-1, 0, 1]), m_aimOffset=vec(e, 9), m_aimOffsetGoal=vec(e, 9), m_lookYaw=f(0, 360), m_lookPitch=f(-80, 80), m_lookYawVel=e.r.choice([0.0, 50.0, -500.0, f(-2000, 2000)]), m_lookPitchVel=e.r.choice([0.0, f(-2000, 2000)]),
        m_isCrouching=flip(e, 0.3) * 1, m_isStuck=flip(e, 0.3) * 1, m_lookAtSpotState=e.r.randrange(3), m_lookAtSpotPriority=e.r.randrange(4), m_lookAtSpot=vec(e, 400), m_ignoreEnemiesTimer=0, m_lastEnemyPosition=vec(e, 900), m_disposition=e.r.randrange(4))
    e.set(b, 'CCSBot', **kw); e.f(fld(e, b, 'm_ignoreEnemiesTimer') + 4, t + e.r.choice([-1, 0, 1]))
    for i in range(9): e.f(0x37BF68 + 20 * i, 0.0) if 0 else None
    e.f(0x37BFEC, e.r.choice([0.0, 1.0, 1.0])); e.f(0x37C17C, e.r.choice([0.0, 1.0, 2.0])); e.f(0x37C0C8, e.r.choice([0.0, 0.0, 0.0, 1.0])); e.f(0x37D4A4, e.r.choice([0.0, 1.0])); e.f(0x380550, 0.0333); e.f(0x380554, 0.1)
    for i in range(256): e.f(0x542600 + 4 * i, math.cos(i * 2 * math.pi / 255))
    e.virtual(b, 'CBasePlayer', 'GetGunPosition', lambda a: a[1], fn=lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', *[x + e.rs.uniform(-5, 5) for x in e.rv(e.pev(b) + 8)])))
    e.virtual(b, 'CBaseMonster', 'FInViewCone', lambda a: int(e.rs.random() < 0.75)); e.virtual(b, 'CBot', 'Jump', lambda a: int(e.rs.random() < 0.6))
    e.stub('CBotManager_IsLineBlockedBySmoke', lambda a: int(e.rs.random() < 0.15)); anglevectors(e); tracer(e, [0], 0.0, 0.7, 'TraceLine'); return b
