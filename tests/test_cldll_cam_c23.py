from clc23 import *
def _k(e): cl(e); e.stub('KeyDown'); e.stub('KeyUp'); return []
def _v(e): e.f(0x5623E8, e.r.choice([0.0, 1.0, 3.0, e.r.uniform(.1, 10)])); e.wi(0x5432C8, B(e, .75)); e.wi(0x543330, B(e, .3)); e.wi(0x543310, B(e, .3)); e.wi(0x552B90, 7); return []
def _to3(e): cl(e); clset(e, 'GetMaxClients', e.r.choice([0, 1, 1, 2])); clset(e, 'GetViewAngles', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', *vec(e, 180)))); e.wi(0x5432C8, B(e)); return []
def _to1(e): cl(e); e.wi(0x5432C8, 1); return []
def _snap(e): e.wi(0x54332C, cvarp(e, e.r.choice([0.0, 1.0, -.5]))); return []
def _init(e): cl(e); clset(e, 'RegisterVariable', lambda a: sum(e.cs(a[0]))); return []
def _third(e): cl(e); clset(e, 'GetLocalPlayer', cent(e, 3)); e.wi(0x5432C8, B(e, .3)); e.wi(0x548748, e.r.choice([0, 1, 4])); e.wi(0x548744, e.r.choice([3, 2])); return []
def _ofs(e): e.f(0x563FB8, *vec(e)); return [e.alloc(12)]
def _add(e): cl(e); e.stub('CHudSpectator_AddOverviewEntity'); e.wi(0x548748, e.r.choice([0, 1, 4, 4])); e.wi(0x548744, e.r.choice([3, 2])); e.wi(0x563580, cvarp(e, e.r.choice([0.0, 1.0, 2.0]))); return [0, cent(e, 3), e.cstr('models/x.mdl')]
def _rb(*n):
    def f(e): r = [e.alloc(k) for k in n]; [rbytes(e, a, k) for a, k in zip(r, n)]; return r
    return f
def _pps(e):
    cl(e); a, b = _rb(0xFB, 0xFB)(e); i = e.r.randrange(1, 9); e.h(a + 10, i); clset(e, 'GetLocalPlayer', cent(e, e.r.choice([i, i, 2]))); [e.h(0x57E9A2 + 0x4C * k, e.r.randrange(-1, 4)) for k in range(9)]; return [a, b]
def _tpd(e): cl(e); clset(e, 'IsSpectateOnly', B(e)); [e.wi(a, e.r.randrange(9)) for a in (0x548748, 0x548744, 0x548738)]; return _rb(0xFB, 0xFB, 0x1D0, 0x1D0, 0x880, 0x880)(e)
def _cre(e): e.stub('CVoiceStatus_CreateEntities'); return []
def _sev(e): cl(e); v = e.alloc(80); e.wi(v, 1, e.r.choice([5001, 5011, 5021, 5031, 5002, 5004, 5000, 5003, 5012, 5032])); e.w(v + 12, b'%d x\0' % e.r.randrange(-5, 50)); return [v, cent(e)]
def _tent(e):
    c = e.r.choice; cl(e); t = e.r.uniform(1, 500); ft = c([0.0, -.01, .05, .1, .016, .02]); L = [e.alloc(0x780) for i in range(e.r.randrange(5))]
    pm = e.alloc(0x20); e.wi(pm, e.vtable('ParticleManApi', 8)); e.wi(0x552B8C, pm * B(e)); e.f(0x562454, *vec(e, 180)); e.wi(0x5BDA5C, e.r.randrange(32)); fr = e.alloc(8); e.wi(fr, e.r.choice([0, L[0] if 0 else 0x1234]), L[0] if L else 0); g0 = e.ru(0x5BDA5C); hit = e.fn('hit', 'v', 'pp'); cb = e.fn('tecb', 'v', 'pff')
    clset(e, 'GetEntityByIndex', cent(e, 3)); phys = e.alloc(0x100); e.wi(phys + 0x50, c([1, 2])); clset(e, 'EV_GetPhysent', phys); clset(e, 'CL_AllocDlight', e.alloc(0x40))
    for i, x in enumerate(L):
        E = x + 0x44; e.randomize(E, 0x730 // 4, -50, 50); fl = c([1, 0x400, 0x20000, 0x8000, 0, 0, 2]) | c([0, 0x100, 0x800, 0x100 | 0x10000]) | c([0, 4]) | c([0, 0x20, 0x20, 0x1000]) | c([0, 2, 8]) | c([0, 0x10]) | c([0, 0x40]) | c([0, 0x80]) | c([0, 0x2000]) | c([0, 0, 0x4000]) | c([0, 0, 0x40000]) | c([0, 0, 0x80000]) | c([0, 0, 0x100000]) | c([0, 0, 0, 0x200000])
        e.wi(x, fl); e.f(x + 4, t + c([-1, -.05, 0, 1, 1, 2, 2]), c([0.0, 1.0, 4.0, 9.0]), *vec(e, 100), c([1.0, .5, 5.0]), c([1.0, 0.0, 2.0, .7])); e.wi(x + 0x20, B(e), hit * B(e), cb * B(e, .8), L[i + 1] if i + 1 < len(L) else 0, 0); e.h(x + 0x34, c([1, 2])); e.f(x + 0x38, *vec(e, 30))
        e.b(E + BAS + 7, e.r.randrange(256)); e.f(E + BAS + 0x24, t + c([-1, 1, 0])); e.f(E + BAS + 0x34, c([.05, .1, .5])); e.wi(E + CUR + 0x28, c([0, 2, 5])); e.f(E + CUR + 0x20, e.r.uniform(0, 5)); e.f(E + CUR + 0x34, e.r.uniform(0, 20)); e.f(E + PRV + 0x20, e.r.uniform(0, 9)); e.h(E + CUR + 0x14, c([(g0 + 1) & 31, 5]))
        v = vec(e, c([6, 60, 400])); v[2] = c([v[2], 0.0, -1.0, -20 * abs(ft)]); e.f(E + BAS + 0x44, *v)
    def tr(e, a):
        f = e.rs.choice([1.0, .5, 0.0, .25]); n = e.rs.choice([[0, 0, 1.0], [.6, 0, .8], [.1, .1, .95]]); e.u.mem_write(a[4], struct.pack('<4i8fi4f', 0, 0, 0, 0, f, 1, 2, 3, *n, 5, e.rs.choice([0, 1, 2]), 0, 0, 0, 0))
    clset(e, 'EV_PlayerTrace', fn=tr); return ft, t, c([800.0, 100.0]), fr, fr + 4, e.fn('addvis', 'i', 'p', val=lambda a: e.rs.randrange(3)), e.fn('tesound', 'v', 'pf')
C = 'CAM_'
CASES = [case(C + n, _k, n=3) for n in 'PitchDownDown PitchDownUp YawLeftDown YawLeftUp YawRightDown YawRightUp InDown InUp OutDown OutUp'.split()] + [case(C + 'ToThirdPerson', _to3), case(C + 'ToFirstPerson', _to1, n=3), case(C + 'ToggleSnapto', _snap, n=20), case(C + 'Init', _init, n=3), case(C + 'StartMouseMove', _v), case(C + 'EndMouseMove', _v, n=5), case(C + 'StartDistance', _v), case(C + 'EndDistance', _v, n=5),
    case('CL_IsThirdPerson', _third, n=60), case('CL_CameraOffset', _ofs, n=5), case('HUD_AddEntity', _add), case('HUD_TxferLocalOverrides', _rb(0xFB, 0x1D0), n=20), case('HUD_ProcessPlayerState', _pps, n=60), case('HUD_TxferPredictionData', _tpd, n=60), case('HUD_CreateEntities', _cre, n=2), case('HUD_StudioEvent', _sev), case('HUD_TempEntUpdate', _tent, n=1500)]
size(a18C000=12, a18C010=12, a18C020=12, a18C030=12, a18C040=12, a18C050=12, a18C060=12, a18C070=12, a18C080=12, a18C090=12, a18C100=27, a18C120=47, a18C3B0=0x8E, a18C440=13, a18C450=0x79, a18C4D0=18, a18C4F0=43, a18C520=31, a18C540=81, a18C5A0=62, a18C780=0x167, a18C8F0=11, a18C900=0x105, a18CA50=0xA00)
