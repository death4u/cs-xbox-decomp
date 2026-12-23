import re as _re
from test_view_c21 import *
from test_view_c21 import _inter, _normal
import test_view_c21 as T
G.update({m[1]: int(m[2], 16) for n in ('', 1, 3) for m in _re.finditer(r'PROVIDE\((\w+) = 0x(\w+)\)', open(ROOT + '/src/test/globals_c2%s.ld' % n).read())})
G['vJumpOrigin'], G['vJumpAngles'] = 0x543AA0, 0x543A94
size(a1A0920=1474, a1A0F10=59)
def _max(e): a, b = pvec(e, 300), pvec(e, 300); return [a, b]
def _double(e): d = T.cam(e); a = e.r.choice; e.wi(G['v_resetCamera'], B(e, .3)); e.wi(G['v_cameraMode'], a([1, 2])); e.f(G['v_cameraFocusAngle'], a([20.0, 400.0])); e.f(G['v_cameraRelaxAngle'], a([5.0, 400.0])); d[1] or 0; return [d[1], d[0], e.alloc(12), e.alloc(12)]
def _directed(e): d = _double(e); return [d[0], e.r.choice([-1, 0, 0, d[1]]), pvec(e, 180), d[3]]
def dirc(e): e.wi(SPEC + 0xF0C, cvarp(e, float(B(e)))); cvars(e, cl_chasedist=[112.0, 50.0])
def jump(e): e.f(G['vJumpOrigin'], *vec(e)); e.f(G['vJumpAngles'], *vec(e, 180))
def _chasepos(e): _double(e); dirc(e); jump(e); e.wi(G['g_iUser3'], e.r.choice([0, 2])); return [e.r.choice([0, 1, 2, 3, 9]), pvec(e, 180) * B(e, .7), e.alloc(12), pvec(e, 90)]
def _ineye(e): d = T.cam(e); jump(e); [e.wi(a + 0x1FE + 0x8F, e.r.choice([0, 1])) for a in d.values() if a]; return [e.r.choice([0, 1, 2, 3, 9]), e.alloc(12), e.alloc(12)]
def mapv(e): spec(e); e.f(SPEC + 0xEF0, e.r.choice([.5, 1.0, 2.7]), *vec(e))
def _mapfree(e): cl(e); angv(e); mapv(e); return [pvec(e, 180), e.alloc(12), e.alloc(12)]
def _mapchase(e): _double(e); dirc(e); mapv(e); clent = e.r.choice([0, 1]); return [clent, pvec(e, 180), pvec(e), e.alloc(12)]
def models(e):
    M = {i: e.cstr(e.r.choice(['models/p_ak47.mdl', 'models/p_egon.mdl', 'models/p_gauss.mdl'])) if i % 7 else 0 for i in range(1, 40)}
    e.clg = e.fn('GetModelByIndex', 'p', 'i', val=lambda a: M.get(a[0], 0)); e.wi(0x548E94, e.clg)
def _find(e): cl(e); models(e); e.mc.act[e.ru(e.ru(0x543238) + 12)] = e._mk('EV_FindModelIndex', 'i', [('s', 's')], 'c', None, 77); return [e.r.randrange(1, 40)]
def _spec(e):
    p = _normal(e)[0]; d = {}; get = e.r.choice
    o, a, dist, r = [0] * 4
    cam_ = T.trace(e, {}); dirc(e); jump(e); mapv(e); e.f(G['v_lastDistance'], 100.0); e.f(G['v_lastAngles'], *vec(e, 180)); models(e)
    e.mc.act[e.ru(e.ru(0x543238) + 12)] = e._mk('EV_FindModelIndex', 'i', [('s', 's')], 'c', None, lambda a: 77)
    e.wi(G['g_iUser1'], get([1, 2, 3, 4, 4, 5, 6])); e.wi(G['g_iUser2'], get([0, 1, 2, 2, 3])); e.wi(G['g_iUser3'], get([0, 0, 3])); e.wi(SPEC + 0xF10, cvarp(e, get([0.0, 1.0, 2.0, 2.0, 3.0, 4.0]))); e.b(G['v_specVelocityInit'], B(e)); e.f(G['v_specVelocity'], *vec(e, 100))
    vm = cent(e, 0); clset(e, 'GetViewModel', vm); ents = {}
    for i in (1, 2, 3):
        x = cent(e, i); ents[i] = x * B(e, .9); e.f(x + 0x6C0, *vec(e), *vec(e, 180)); t = 5.0; e.f(x + 0x216, t); e.f(x + 0x103 + 0x18, get([t, t - .1, t - .5])); e.f(x + 0x1FE + 0x44, *vec(e)); e.f(x + 0x103 + 0x44, *vec(e)); e.f(x + 0x1FE + 0x30, 5.0); e.h(x + 0x1FE + 0x9D, get([3, 7, 9])); e.wi(x + 4, B(e)); e.f(x + 0x222, get([0.0, .5, 1.3]))
    ents[1] = ents[1] or cent(e, 1)
    clset(e, 'GetEntityByIndex', lambda a: ents.get(a[0], 0)); clset(e, 'GetLocalPlayer', ents[1]); e.wi(0x5BDA98, get([3, 7, 9])); e.wi(0x5BDA94, get([0, 77]))
    e.wi(G['g_iScreenWidth'], get([640, 640, 640, -5])); e.wi(G['g_iScreenHeight'], get([480, 480, 480, -5])); e.wi(SPEC + 0x6D8, *[e.r.randrange(0, 500) for _ in range(4)]); e.wi(p + 0xE0, B(e, .4)); return [p]
def _refdef(e): p = _spec(e)[0]; e.wi(p + 0x44, B(e, .2), B(e), B(e, .3)); e.wi(G['g_iUser1'], e.r.choice([0, 0, 3])); return [p]
def _init(e): cl(e); clset(e, 'RegisterVariable', lambda a: e.alloc(20)); return []
CASES = [case('MaxAngleBetweenAngles', _max), case('V_GetDoubleTargetsCam', _double), case('V_GetDirectedChasePosition', _directed), case('V_GetChasePos', _chasepos, n=400), case('V_GetInEyePos', _ineye, n=100), case('V_GetMapFreePosition', _mapfree, n=50),
         case('V_GetMapChasePosition', _mapchase, n=100), case('V_FindViewModelByWeaponModel', _find, n=60), case('V_CalcSpectatorRefdef', _spec, n=400), case('V_CalcRefdef', _refdef, n=60), case('V_InitView', _init, n=2)]
