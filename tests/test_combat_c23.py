"""tests of combat.cpp and explode.cpp (agent 3)"""
from c23lib import *
import c2lib
ATK, G_CL = 0x562304, 0x552B94
size(a154890=78, a156E30=9, a157170=78, a1571C0=9)
def unit(e): v = vec(e, 1); return v
def angv(e, view=None):
    e.wi(G_CL, e.globals if B(e) else e.alloc(0x100)); f = [unit(e) for _ in range(3)]
    def cb(e, a):
        for p, v in zip(a[1:], f): e.f(p, *v)
    e.wi(0x543148, e.fn('AngleVectors', 'v', 'pppp', cb=cb)); e.set(e.globals, 'globalvars_t', v_forward=unit(e), v_right=unit(e), v_up=unit(e)); return f
def world(e): w = e.ent(); e.engine('PEntityOfEntOffset', e.edict(w)); e.engine('EntOffsetOfPEntity', lambda a: 0 if a[0] == e.edict(w) else 0x318); e.world = w; return w
def mon(e, cls='CBaseMonster', real=False, **kw):
    k = dict(origin=vec(e), view_ofs=vec(e, 40), health=e.r.choice([100.0, 30.0, -10.0, -31.0, -60.0, -150.0, -300.0]), takedamage=e.r.choice([0.0, 2.0, 2.0, 2.0, 2.0, 2.0]), deadflag=e.r.choice([0, 0, 0, 2]), flags=e.r.choice([0x20, 0x20, 8, 0x28, 0, 0x80]), waterlevel=e.r.choice([0, 1, 3]),
             angles=vec(e, 90), v_angle=vec(e, 90), punchangle=vec(e, 5), velocity=vec(e, 300), avelocity=vec(e, 90), max_health=120.0, absmin=vec(e), dmg_take=5.0, targetname=e.string('n')); k.update(kw); m = e.ent(cls, **k); e.set(e.pev(m), 'entvars_t', size=vec(e, 60)); c = e.r.choice
    for n, v in dict(Classify=c(range(15)), IsPlayer=B(e, .4), IsAlive=B(e, .85), BloodColor=c([-1, 247, 195]), IsInWorld=B(e, .9)).items(): e.virtual(m, 'CBaseEntity', n, v)
    h, a = c([(1, 0), (0, 1), (0, 0)]); e.virtual(m, 'CBaseMonster', 'HasHumanGibs', h); e.virtual(m, 'CBaseMonster', 'HasAlienGibs', a); e.virtual(m, 'CBaseMonster', 'ShouldFadeOnDeath', B(e)); e.virtual(m, 'CBasePlayer', 'IsBot', B(e))
    for n in ('Center', 'EyePosition', 'BodyTarget'):
        v = vec(e); e.virtual(m, 'CBaseEntity', n, lambda a, v=v: a[1], lambda e, a, v=v: e.f(a[1], *v))
    e.f(ATK, *unit(e)); e.wi(0x5425C8, c([0, 0, 1])); return m
def _lim(e): return [e.ent('CGib', velocity=vec(e, e.r.choice([100, 900, 2000])))]
def gib(e, **kw): g = e.ent('CGib', origin=vec(e), velocity=vec(e, 100), **kw); e.stub('GetClassPtr_CGib', g); e.stub('CGib_Spawn'); return g
def _head(e): gib(e); v = mon(e); p = mon(e); world(e); e.engine('FindClientInPVS', e.r.choice([0, e.edict(p), e.edict(p)])); e.engine('RandomLong', e.r.choice([0, 5, 6, 50])); return [e.r.choice([0] + [e.pev(v)] * 9)]
def _rgib(e): gib(e); v = mon(e); return [e.r.choice([0] + [e.pev(v)] * 9), e.r.choice([-1, 0, 1, 4]), B(e)]
def _m(e): return [mon(e)]
def cv(e): e.engine('CVarGetFloat', e.r.choice([0.0, 1.0]))
def _gibm(e): m = mon(e); cv(e); e.stub('EMIT_SOUND_DYN'); e.stub('CGib_SpawnHeadGib'); e.stub('CGib_SpawnRandomGibs'); return [m]
def _dact(e):
    f = angv(e); m = mon(e, deadflag=e.r.choice([0] * 9 + [1])); e.set(m, 'CBaseMonster', m_LastHitGroup=e.r.choice([0, 1, 2, 3, 3, 1, 5]), m_IdealActivity=17); e.wi(0x552B94, e.globals)
    e.engine('GetModelPtr', 0x5000); bad = e.r.choice([[], [], [36], [66, 68], [66, 68], [37, 38], [66, 68, 37, 38]]); e.stub('LookupActivity', lambda a: -1 if a[1] in bad else 5); fr = e.r.choice([1.0, 1.0, .5]); e.engine('TraceHull', fn=lambda e, a: e.f(a[5] + 16, fr)); return [m]
def _callg(e): cv(e); return [mon(e)]
def _kill(e):
    m = mon(e); o = mon(e); world(e); e.set(e.pev(m), 'entvars_t', owner=e.r.choice([0, e.edict(o)])); e.set(m, 'CBaseMonster', m_afMemory=e.r.choice([0, 0, 1, 0x80, 0x81]), m_afConditions=3); e.stub('EMIT_SOUND_DYN'); e.stub('CBaseMonster_CallGibMonster'); return [m, e.pev(o), e.r.choice([0, 0, 1, 2])]
def _fade(e): return [mon(e, rendermode=e.r.choice([0, 2]), renderamt=e.r.choice([255.0, 7.0, 7.5, 0.0]))]
def _land(e):
    g = mon(e, 'CGib', velocity=e.r.choice([[0.0] * 3, [0.0] * 3, [1.0, 0.0, 0.0], [0.0, 0.0, 2.0], [0.0, 3.0, 0.0]])); e.f(0x552EC8, 0, 0, 0); e.set(g, 'CGib', m_bloodColor=e.r.choice([-1, 247]), m_lifeTime=25.0); e.stub('CSoundEnt_InsertSound'); return [g]
def tr(e, ents, client=False):
    """trace results; the same for every call"""
    n = e.r.choice([[0, 0], [0, 0], [0, 1]]); fr = e.r.choice([1.0, .5, .25]); v = vec(e); pn = unit(e); hit = e.r.choice(ents); hg = e.r.randrange(9)
    def t(e, p): e.wi(p, n[0], n[1], 0, 0); e.f(p + 16, fr, *v, 0.0, *pn); e.wi(p + 48, e.edict(hit), hg)
    e.engine('TraceLine', fn=lambda e, a: t(e, a[4])); e.stub('ClientSide_TraceLine', fn=lambda e, a: t(e, a[2])); return t
def _bounce(e):
    client(e); g = mon(e, 'CGib', flags=e.r.choice([0, 0, 0, 0x200]), velocity=vec(e, 600)); e.set(g, 'CGib', m_bloodColor=e.r.choice([-1, 247]), m_cBloodDecals=e.r.choice([0, 1, 5]), m_material=e.r.choice([9, 3])); tr(e, [g]); e.stub('UTIL_BloodDecalTrace'); e.stub('CBreakable_MaterialSoundRandom'); return [g, e.ent()]
def _gspawn(e): client(e); return [e.ent('CGib'), e.cstr('models/hgibs.mdl')]
def _heal(e): m = mon(e); e.set(m, 'CBaseMonster', m_bitsDamageType=e.r.getrandbits(32)); e.stub('CBaseEntity_TakeHealth', 1); return [m, 10.0, e.r.getrandbits(32)]
def _dmg(dead):
    def f(e):
        w = world(e); m = mon(e, takedamage=e.r.choice([0.0] + [2.0] * 9)); i = mon(e); a = mon(e); en = e.r.choice([i, a]); e.set(m, 'CBaseMonster', m_MonsterState=e.r.choice([6, 1, 1, 1, 1]), m_afConditions=e.r.choice([0, 0x10]), m_bitsDamageType=e.r.randrange(64)); x = e.edict(en)
        e.wi(m + 0x15C, *e.r.choice([[0, 0], [x, e.ru(x + 4)], [x, e.ru(x + 4)], [x, e.ru(x + 4) + 1]])); e.stub('CBaseMonster_DeadTakeDamage')if not dead else None
        if B(e, .1): e.wi(e.edict(i) + 0x7C, 0)
        return [m, e.r.choice([0, e.pev(w)] + [e.pev(i)] * 6), e.pev(e.r.choice([w, a, a, a, a])), e.r.choice([0.0, 5.0, 19.9, 20.0, 60.0, 130.0]), e.r.choice([0, 0x1002, 0x2000, 0x40, 0x3000])]
    return f
def blast(e, flash=False):
    client(e); angv(e); w = world(e); c = vec(e); l = []
    for _ in range(4): l.append(mon(e, 'CBasePlayer', origin=[x + e.r.uniform(-150, 150) for x in c], takedamage=e.r.choice([0.0, 2.0, 2.0, 2.0, 2.0])))
    if B(e, .1): e.wi(e.edict(l[-1]) + 0x7C, 0)
    e.engine('FindEntityInSphere', [e.edict(x) for x in l] + [e.edict(w) if B(e) else 0]); e.engine('PointContents', e.r.choice([-1, -3])); tr(e, l + [w])
    if B(e, .6): # everything visible
        def t(e, p, v=[x + 30 for x in c], s=B(e)): e.wi(p, 0, s, 0, 0); e.f(p + 16, 1.0, *v); e.wi(p + 48, 0, 0)
        e.engine('TraceLine', fn=lambda e, a: t(e, a[4])); e.stub('ClientSide_TraceLine', fn=lambda e, a: t(e, a[2]))
    e.wi(0x5283D8, 0, 0, 0)
    for x in l: e.virtual(x, 'CBaseEntity', 'TraceAttack', None, lambda e, a, x=x: e.wi(0x5283D8, x, f2i(12.5), 7) if x & 0x1000 or x == l[0] else None)
    return c, l
def _flash(e): c, l = blast(e); e.stub('UTIL_ScreenFadeBuild'); e.stub('UTIL_ScreenFadeWrite'); e.stub('CCSBot_Blind'); return [*c, e.pev(mon(e)), e.r.choice([100.0, 10.0, 0.0])]
def _rad(e): c, l = blast(e); i = mon(e); a = mon(e); return [*c, e.pev(i), e.r.choice([0, e.pev(a), e.pev(a)]), e.r.choice([100.0, 40.0, 500.0]), e.r.choice([200.0, 0.0, 350.0]), e.r.choice([0, 0, 2, 3]), 0x40]
def _mrad(e): e.stub('RadiusDamage'); e.stub('RadiusDamage2'); m = mon(e); a = mon(e); return [m, e.pev(m), e.pev(a), e.r.choice([80.0, 100.0, 50.0]), 3, 0x40]
def _cone(ent):
    def f(e):
        angv(e); client(e); m = mon(e); o = mon(e); e.set(m, 'CBaseMonster', m_flFieldOfView=e.r.choice([.5, -.5, 0.0, .1])); p = e.pev(o) + 8
        if B(e, .1): e.w(p, e.rd(e.pev(m) + 8, 12))
        return [m, o if ent else p]
    return f
def _vis(e): m = mon(e); o = mon(e); tr(e, [o]); return [m, o]
def _visv(e): m = mon(e); tr(e, [m]); return [m, pvec(e)]
def _ta(e): m = mon(e); t = e.alloc(64); tr(e, [m])(e, t); e.stub('AddMultiDamage'); e.stub('UTIL_BloodDrips'); return [m, e.pev(mon(e)), e.r.choice([5.0, 33.3]), *unit(e), t, 0x1002]
def _bleed(e): client(e); m = mon(e); t = e.alloc(64); tr(e, [m])(e, t); e.stub('UTIL_BloodDecalTrace'); return [m, e.r.choice([0.0, 5.0, 10.0, 24.0, 25.0, 60.0]), *unit(e), t, e.r.choice([2, 2, 2, 0x100])]
def _splat(e): return [pvec(e), pvec(e, 1), e.r.choice([0, 1, 1]), 80]
# shot statistics
def stats(e, n=6): s = e.alloc(0x54); e.randomize(s, 0x54); p = mon(e, 'CBasePlayer'); e.set(p, 'CBasePlayer', m_iTeam=e.r.choice([1, 2])); e.set(s, 'CShotStats', m_pShooter=p, m_iWeaponId=e.r.randrange(400)); e.wi(s + 0xC, *[e.r.choice([0, 0, 55, -30, 300]) for _ in range(18)]); return s, p
def _shot(e): s, p = stats(e); g = e.ent('CBasePlayerItem', classname=e.r.choice(['grenade', 'weapon_ak47'])); e.set(g, 'CBasePlayerItem', m_iId=28); e.wi(p + 0x614, g); return [s, p, g]
def _hit(e):
    s, p = stats(e); v = mon(e, 'CBasePlayer'); e.set(v, 'CBasePlayer', m_iTeam=e.r.choice([1, 2]))
    if B(e, .1): e.set(s, 'CShotStats', m_pShooter=0)
    return [s, e.r.choice([0] + [v] * 9), e.r.choice([-1, 0, 20, 77])]
def _end(e): return [stats(e)[0]]
def _rem(e): return list(stats(e))
def _spread(e): angv(e); client(e); m = mon(e, 'CBasePlayer'); e.set(m, 'CBasePlayer', m_vecAutoAim=vec(e, 9)); return [m, e.alloc(12), e.alloc(12), *unit(e), e.r.choice([.01, .2])]
def _fire(e):
    client(e, .03); angv(e); w = world(e); p = mon(e, 'CBasePlayer'); e.virtual(p, 'CBaseEntity', 'IsPlayer', 1); e.wi(p + 0x614, e.ent()); s = e.alloc(0x54); e.wi(s, e.vtable('CShotStats', 8)); e.wi(0x552B08, s); e.b(0x3A487C, B(e, .2)); e.wi(0x55209C, e.cstr(e.r.choice(['xx/training1', 'xx/de_dust'])))
    hits = [mon(e, solid=e.r.choice([4, 4, 3])) for _ in range(3)] + [w]; seq = [(e.r.choice(hits), e.r.choice([1.0, .5, .1, .02, .02, .1]), vec(e)) for _ in range(12)]; k = [0]
    def t(e, a): h, fr, v = seq[k[0] % 12]; k[0] += 1; e.f(a[4] + 16, fr, *v); e.wi(a[4] + 48, e.r and e.edict(h), 2)
    e.engine('TraceLine', fn=t); e.stub('UTIL_TextureHit', [ord(e.r.choice('MCGVTPWXD')) for _ in range(8)])
    o = e.ent('CSoundEnt'); e.wi(0x53811C, e.r.choice([0, o, o, o])); e.wi(o + 0x94, e.r.choice([-1, 3, 3, 3]), 5)   # InsertSound is inlined
    for x in hits: e.virtual(x, 'CBaseEntity', 'TraceAttack', None, lambda e, a, x=x: e.wi(0x5283D8, x, a[2], a[7]))
    i = e.alloc(0x50); e.f(i, *vec(e), *unit(e)); e.wi(i + 0x18, e.r.choice([0, e.pev(p)])); e.f(i + 0x1C, .02, 8192.0, e.r.choice([.98, .7, .5])); e.wi(i + 0x28, e.r.choice([0, 1, 2, 3]), e.r.choice([1, 9, 10, 11, 12, 13, 14, 15, 0, 5]), e.r.choice([30, 54]), 9); return [e.r.choice([0, 1, 1, 6]), p, i]

# explosions
def _fac(sz):
    def f(e):
        s = e.ent(); m = e.alloc(sz + 16); e.randomize(m, sz); e.engine('PvAllocEntPrivateData', m); e.engine('CreateEntity', e.edict(s))
        if B(e): e.wi(e.edict(s) + 0x7C, 0)
        return [e.r.choice([0, e.pev(s)])]
    return f
def shower(e): return mon(e, speed=e.r.choice([.05, .1, .5, 1.2]), flags=e.r.choice([0, 0x200, 0x201]), velocity=vec(e, e.r.choice([3, 300])))
def _show(e): client(e); return [shower(e)]
def _showt(e): return [shower(e), e.ent()]
def expl(e): client(e); s = mon(e, 'CEnvExplosion', spawnflags=e.r.randrange(64), model=5); e.set(s, 'CEnvExplosion', m_iMagnitude=e.r.choice([0, 24, 100, 250, 67]), m_spriteScale=e.r.choice([0, 0, 25, 300]), m_iszFireSprite=e.r.choice([0, e.string('f.spr')]), m_iszSmokeSprite=e.r.choice([0, e.string('s.spr')]), m_iFireSprite=5, m_iSmokeSprite=6, m_iExplosionFlags=e.r.choice([0, 4])); e.h(0x5283D0, 77); e.h(0x5283C8, 78); return s
def _ex(e): return [expl(e)]
def _use(e): s = expl(e); tr(e, [s]); e.stub('UTIL_DecalTrace'); e.stub('CBaseMonster_RadiusDamage'); e.stub('CBaseEntity_Create'); return [s, 0, 0, 3, 1.0]
def _esave(e): e.stub('CSave_WriteFields', B(e)); e.stub('CBaseToggle_Save', B(e, .8)); return [expl(e), e.alloc(64)]
def _erest(e): e.stub('CRestore_ReadFields', [B(e, .8), B(e, .8)]); e.stub('CBaseAnimating_Restore', B(e, .8)); return [expl(e), e.alloc(64)]
def _ekv(e): k = e.alloc(16); e.wi(k, e.cstr('c'), e.cstr(e.r.choice(['iMagnitude', 'spritescale', 'firesprite', 'smokesprite', 'nosound', 'x'])), e.cstr(e.r.choice(['12', '-3', 'ab'])), 5); return [expl(e), k]
def spf(e):   # the CRT's floating point output does not work in the test image
    def f(e, a):
        sp = e.u.reg_read(UC_X86_REG_ESP); fmt = e.cs(e.ru(sp + 8)); v = struct.unpack('<d', e.rd(sp + 12, 8))[0] if b'f' in fmt else e.ri(sp + 12); e.u.mem_write(e.ru(sp + 4), fmt % v + b'\0')
    e.stub_addr(0x22C5B1, 'sprintf', 'i', 'c', [('s', 'o'), ('s', 's')], 0, f)
def _excr(e):
    spf(e)
    s = expl(e); out = e.alloc(128); e.w(out, b'?' * 128); n = [0]; e.stub('CBaseEntity_Create', s)
    def kv(e, a): # the key and the value are what counts, the structure is on the stack
        e.u.mem_write(out + 32 * n[0], (e.cs(e.ru(a[1] + 4)) + b'=' + e.cs(e.ru(a[1] + 8)))[:31] + b'\0'); n[0] += 1
    e.virtual(s, 'CBaseEntity', 'KeyValue', None, kv); return [pvec(e), pvec(e), e.edict(mon(e)), e.r.choice([5, 100, 1234]), B(e), e.r.choice([-1.0, 2.5, 10.0])]
M, X = 'CBaseMonster_', 'CEnvExplosion_'
CASES = [case('CShotStats_BeginShot', _shot, n=30), case('CShotStats_AddHit', _hit), case('CShotStats_EndShot', _end), case('CShotStats_RemovePlayer', _rem, n=5), case('CGib_LimitVelocity', _lim, n=60), case('CGib_SpawnHeadGib', _head, n=300), case('CGib_SpawnRandomGibs', _rgib, n=100),
    case(M + 'HasHumanGibs', _m, n=60), case(M + 'HasAlienGibs', _m, n=60), case(M + 'FadeMonster', _fade, n=20), case(M + 'GibMonster', _gibm), case(M + 'GetDeathActivity', _dact, n=600), case(M + 'BecomeDead', _m, n=5), case(M + 'CallGibMonster', _callg), case(M + 'Killed', _kill, n=300),
    case('CBaseEntity_SUB_StartFadeOut', _fade, n=20), case('CBaseEntity_SUB_FadeOut', _fade, n=30), case('CGib_WaitTillLand', _land), case('CGib_BounceGibTouch', _bounce, n=400), case('CGib_Spawn', _gspawn, n=20), case(M + 'TakeHealth', _heal, n=40), case(M + 'TakeDamage', _dmg(0), n=1000), case(M + 'DeadTakeDamage', _dmg(1), n=300),
    case('RadiusFlash', _flash, n=400), case('RadiusDamage', _rad, n=400), case('RadiusDamage2', _rad, n=400), case(M + 'RadiusDamage', _mrad, n=40), case(M + 'FInViewConeEntity', _cone(1)), case(M + 'FInViewCone', _cone(0)), case('CBaseEntity_FVisible', _vis), case('CBaseEntity_FVisibleVec', _visv, n=40),
    case('CBaseEntity_TraceAttack', _ta), case(M + 'TraceAttack', _ta), case('GetShotDirection', _spread, n=300), case('FireBullets', _fire, n=800), case('CBaseEntity_TraceBleed', _bleed, n=300), case(M + 'BloodSplat', _splat, n=20),
    case('spark_shower', _fac(0x94), n=20), case('CShower_Spawn', _show, n=60), case('CShower_Think', _show, n=60), case('CShower_Touch', _showt, n=60), case(X + 'Save', _esave, n=20), case(X + 'Restore', _erest, n=40), case('env_explosion', _fac(0x1AC), n=20), case(X + 'KeyValue', _ekv, n=80), case(X + 'Spawn', _ex, n=60), case(X + 'Precache', _ex, n=60),
    case(X + 'Use', _use, n=300), case(X + 'Smoke', _ex, n=60), case('ExplosionCreate', _excr, n=60), case('GetClassPtr_CShower', _fac(0x94), n=20), case('GetClassPtr_CEnvExplosion', _fac(0x1AC), n=20)]
