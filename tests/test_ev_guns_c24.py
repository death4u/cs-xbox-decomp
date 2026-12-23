"""the events of guns, explosions, smoke (ev_guns_c2.c, ev_effects_c2.c)"""
from test_effects_c24 import *
gaps(a1F4480=0x80, a1F5CA0=0x7B, a1F5D20=0x5F4, a1F6470=0x3AC, a1F3BD0=0x884)
def smokes(e): n = c_(e, 0, 0, 1, 5, 4); e.wi(0x3A3E9C, n, 5); e.stub('TimedList_Add', 1, lambda e, a: e.wi(a[0], e.ru(a[0]) + 1))
def te(e): l = [tent(e) for _ in range(5)]; n = [0]; return lambda a: (n.__setitem__(0, n[0] + 1), l[n[0] % 5] if e.rs.random() < .92 else 0)[1]
def basic(e):
    t = te(e); ev(e, 100.0); view(e); smokes(e); clset(e, 'R_DefaultSprite', t); clset(e, 'GetMaxClients', 32); q = [e.r.uniform(0, 1) for _ in range(97)]; k = [0]
    def rf(a): k[0] += 1; lo, hi = c2lib.i2f(a[0]), c2lib.i2f(a[1]); return struct.unpack('<f', struct.pack('<f', lo + (hi - lo) * q[k[0] % 97]))[0]
    clset(e, 'RandomFloat', rf); traces(e)
def _smoke(e): basic(e); clset(e, 'GetCvarFloat', c_(e, 0.0, 1.0, 2.0)); clset(e, 'EV_FindModelIndex', c_(e, 0, 31)); a = evargs(e); e.f(a + 8, *v3(e)); e.wi(a + 0x3C, c_(e, 0, 0, 0, 0, 0, 0, 1)); e.stub('CreateSmokeGrenadePuff'); return [a]
def _sgren(e): basic(e); e.stub('CreateSmokeGrenadePuff'); return [evargs(e)]
def _dreset(e): ev(e); clset(e, 'GetCvarFloat', c_(e, 0.0, 3.7, 5.0)); e.wi(0x552B8C, 0) if B(e, .3) else 0; l = [tent(e) if B(e, .5) else 0 for _ in range(6)]; last = tent(e); ev(e); clset(e, 'GetCvarFloat', c_(e, 0.0, 3.7, 5.0)); e.wi(0x549670, *l, *([0] * 57), last); return [0]
def _glass(e): ev(e); e.stub('CreateGlass'); e.stub('BreakGlass'); a = evargs(e); return [a]
def _expl(e): basic(e); [e.stub(n) for n in ('CreateExploSmoke', 'CreateFlare', 'CreateExploSpark', 'CreateDebris')]; clset(e, 'CL_AllocDlight', e.alloc(0x28)); e.stub('Material_FromTrace', c_(e, 0, 1, 2, 7)); mats(e); clset(e, 'RandomLong', lambda a: e.rs.randint(0, 2) if a[1] == 2 else 30 + e.rs.randrange(9)); return [evargs(e)]
def _c4(e): basic(e); [e.stub(n) for n in ('CreateExploSmoke', 'CreateGasSmoke', 'CreateExploSpark')]; e.mc.act[e.clf['AngleVectors'][0]] = e._mk('cl.AngleVectors', 'v', [('s', 'p')] * 4, 'c', lambda e, a: e.w(a[3], struct.pack('<3f', .1, .2, .9)), 0); clset(e, 'EV_PlayerTrace', fn=lambda e, a: (e.wi(a[4], 0, 0, 1, 0), e.f(a[4] + 0x10, e.rs.choice([1.0, .5]), 1.0, 2.0, 3.0))); return [evargs(e)]
def gun(e):
    """an event of a gun: view model, smoke, shells"""
    basic(e); vm = cent(e); clset(e, 'GetViewModel', vm); e.b(GH + 0x1BD4, B(e, .75)); a = evargs(e); e.f(vm + 0x6D8, *v3(e)); e.stub('EV_HLDM_FireBullets'); e.stub('EV_GetGunPosition', fn=lambda e, a: e.f(a[1], 1.0, 2.0, 3.0)); return [a]
CASES = [case('EV_ExplodeSmokeGrenade', _sgren, n=100), case('EV_CreateSmoke', _smoke, n=300), case('EV_DecalReset', _dreset, n=20), case('EV_CreateGlass', _glass, n=10), case('EV_Explosion', _expl, n=100), case('EV_C4Explosion', _c4, n=20), case('EV_FireM3', gun, n=300)]
