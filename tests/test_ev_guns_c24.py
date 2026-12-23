"""the events of guns, explosions, smoke (ev_guns_c2.c, ev_effects_c2.c)"""
from test_effects_c24 import *
gaps(a1E0610=0x585, a1E0BD0=0x575, a1E1180=0x2F5, a1E1480=0x2D5, a1E1760=0x990, a1E2160=0x539, a1E26D0=0x54, a1E2730=0xAB1, a1E31F0=0x24F, a1E3460=0x22E, a1E36B0=0xE15, a1E4520=0x8A5, a1E4E00=0x8C5, a1E5700=0x915, a1E6050=0xCFC, a1E6DA0=0xD14, a1E7B10=0xAE5, a1E8640=0x915, a1E8F90=0xA0F, a1E99D0=0xAF5, a1EA500=0x8F5, a1EAE30=0xCFC, a1EBB80=0x925, a1EC4E0=0x817, a1ECD10=0xB06, a1ED870=0xB06, a1EE3D0=0x915, a1EED20=0x8F5, a1EF650=0xD5E, a1F0410=0xD5E, a1F11D0=0x64, a1F1240=0xCFC, a1F1F90=0x8AD, a1F2880=0xD14, a1F46A0=0x6F6, a1F4DD0=0x746, a1F5550=0x712)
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
    """an event of a gun: view model, smoke, shells; the bullets themselves run down to the trace and the effects"""
    basic(e); vm = cent(e); clset(e, 'GetViewModel', vm); e.b(GH + 0x1BD4, B(e, .75)); e.wi(RIGHT, cvarp(e, c_(e, 0.0, 1.0))); a = evargs(e); [e.f(vm + 0x6D8 + 12 * i, *v3(e)) for i in range(4)]; e.f(a + 0x30, c_(e, .02, .25, .35, .45, .6, 0.0)); e.wi(a + 0x3C, c_(e, 0, 1, 2, 30))
    e.stub('EV_GetGunPosition', fn=lambda e, a: e.f(a[1], 1.0, 2.0, 3.0)); sv, so = v3(e), v3(e); e.stub('EV_GetDefaultShellInfo', fn=lambda e, a: (e.f(a[3], *sv), e.f(a[4], *so))); e.stub('EV_EjectBrass'); e.stub('Material_FromTrace', c_(e, 0, 5)); e.stub('EV_HLDM_DecalGunshot')
    ty = [ord(c_(e, *'CMGVTPWF')) for _ in range(30)]; j = [0]
    def pts(a): j[0] += 1; return ty[j[0] % 30]
    e.stub('EV_HLDM_PlayTextureSound', pts); e.wi(0x549624, 0, 1, 2, 3, 4, 5, 6); return [a]
RIGHT = 0x552CB0
def hl(e):
    a = gun(e); clset(e, 'GetMaxClients', c_(e, 1, 32)); return a
def _gauss(e):
    a = gun(e); x = a[0]; e.f(x + 0x30, c_(e, 5.0, 40.0, 200.0, 90.0)); n = [pent(e) for _ in range(4)]; k = [0]; clset(e, 'EV_GetPhysent', lambda a: (k.__setitem__(0, k[0] + 1), n[k[0] % 4] if e.rs.random() < .95 else 0)[1])
    q = [nrm(e) for _ in range(9)]; o = v3(e); ps = [[y + e.r.uniform(-60, 60) for y in o] for _ in range(9)]; so = [B(e, .07) for _ in range(9)]; j = [0]
    def tr_(e, a): j[0] = (j[0] + 1) % 9; e.wi(a[4], so[j[0]], 0, 1, 0); e.f(a[4] + 0x10, .5, *ps[j[0]], *q[j[0]], 1.0); e.wi(a[4] + 0x30, 0)
    clset(e, 'EV_PlayerTrace', fn=tr_); return a
def _train(e): basic(e); a = evargs(e); e.wi(a + 0x38, e.r.getrandbits(16)); return [a]
CASES = [*[case('EV_Fire' + n, hl, n=200) for n in 'Glock1 Glock2 ShotGunDouble ShotGunSingle MP5 Python'.split()], case('EV_FireGauss', _gauss, n=400), case('EV_VehiclePitchAdjust', _train, n=60), case('EV_TrainPitchAdjust', _train, n=60), case('EV_ExplodeSmokeGrenade', _sgren, n=100), case('EV_CreateSmoke', _smoke, n=300), case('EV_DecalReset', _dreset, n=20), case('EV_CreateGlass', _glass, n=10), case('EV_Explosion', _expl, n=100), case('EV_C4Explosion', _c4, n=20), *[case('EV_Fire' + n, gun, n=200) for n in 'M3 MP5N AK47 AUG DEAGLE G3SG1 Glock18 M249 M4A1 MAC10 P228 P90 XM1014 Scout AWP SG552 TMP FiveSeven UMP45 SG550 Galil Famas ShieldGun USP EliteLeft EliteRight'.split()], case('EV_Knife', gun, n=20)]
