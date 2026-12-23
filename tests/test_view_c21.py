from clc23 import *
import re as _re
G = {m[1]: int(m[2], 16) for n in ('', 1, 3) for m in _re.finditer(r'PROVIDE\((\w+) = 0x(\w+)\)', open(ROOT + '/src/test/globals_c2%s.ld' % n).read())}
P = dict(vieworg=0, viewangles=0xC, forward=0x18, frametime=0x3C, time=0x40, onground=0x50, waterlevel=0x54, simvel=0x58, simorg=0x64, viewheight=0x70, cl_viewangles=0x80, health=0x8C, crosshairangle=0x90, viewsize=0x9C, punchangle=0xA0, maxclients=0xAC, viewentity=0xB0, max_entities=0xB8, hardware=0xC0, smoothing=0xC4, movevars=0xCC)
HUD, SPEC = 0x5623D0, 0x562670
def params(e, **kw):
    p = e.alloc(0xF0); c = e.r.choice; e.randomize(p, 0xF0 // 4); mv = e.alloc(0x80); e.f(mv + 0x64, c([0.0, 2.0]), c([200.0, 50.0]))
    d = dict(frametime=c([.016, .1]), time=e.r.uniform(1, 500), onground=c([-1, 0, 1, 1, 1]), waterlevel=c([0, 0, 1, 2, 2, 3]), simvel=vec(e, 300), simorg=vec(e), viewheight=[0.0, 0.0, c([28.0, 12.0, 0.0])], cl_viewangles=vec(e, 180), health=c([100, 50, 0, -5]), crosshairangle=vec(e, 5),
             viewsize=c([110.0, 100.0, 90.0, 80.0, 40.0]), punchangle=vec(e, 5), maxclients=c([1, 8, 8, 32]), viewentity=c([1, 1, 2, 9, 40]), max_entities=c([4, 900]), hardware=c([0, 1, 1]), smoothing=B(e), movevars=mv, vieworg=vec(e), viewangles=vec(e, 90)); d.update(kw)
    for k, v in d.items(): (e.f if isinstance(v, (float, list)) else e.wi)(p + P[k], *(v if isinstance(v, list) else [v]))
    return p
def cvars(e, **kw): [e.wi(G[k], cvarp(e, e.r.choice(v))) for k, v in kw.items()]
def bobvars(e, p):
    cvars(e, cl_bobcycle=[.8, .5], cl_bob=[.01, .1, 0.0, -.1], cl_bobup=[.5, .3]); e.w(G['s_bobtime'], struct.pack('<d', e.r.uniform(0, 100))); e.f(G['s_bob'], 1.5); e.f(G['s_bob_lasttime'], e.r.choice([0.0, 0.0, 0.0, e.rf(p + P['time'])]))
def idle(e): e.f(G['v_idlescale'], e.r.choice([0.0, 1.0, 5.0]))
def ents(e):
    """players, monsters and the view model"""
    d = {}
    def get(a):
        i = c2lib._s(a[0]); return d.get(i, 0)
    for i in (0, 1, 2, 3, 9, 40):
        a = cent(e, i); e.f(a + 0x6C0, *vec(e), *vec(e, 180)); e.wi(a + 4, B(e, .7)); e.b(a + 0x204, e.r.choice([0, 3, 4])); e.f(a + 0x222, e.r.choice([0.0, .5, 1.3])); e.wi(a + 0x70C, B(e, .8)); d[i] = a * (i < 2 or B(e, .85))
    vm = cent(e, 0); e.f(vm + 0x6C0, *vec(e), *vec(e, 90)); clset(e, 'GetEntityByIndex', get); clset(e, 'GetLocalPlayer', d[1]); clset(e, 'GetViewModel', vm); clset(e, 'IsSpectateOnly', B(e, .3)); return d, vm
def angv(e):
    def f(e, a):
        for i, x in enumerate(a[1:]):
            if x: e.u.mem_write(x, struct.pack('<3f', *[e.rs.uniform(-1, 1) for _ in range(3)]))
    clset(e, 'AngleVectors', fn=f)
def _bob(e): p = params(e); bobvars(e, p); return [p]
def _roll(e):
    cl(e); angv(e); z = B(e, .1); return vec(e, 180) + ([0.0] * 3 if z else vec(e, 300)) + [e.r.choice([2.0, 0.0, 5.0]), e.r.choice([200.0, 50.0, 400.0])]
def _gun(e): cl(e); idle(e); d, vm = ents(e); clset(e, 'GetViewModel', vm * B(e, .9)); return [params(e)]
def _idle(e): idle(e); return [params(e)]
def _vroll(e): cl(e); angv(e); ents(e); return [params(e)]
def spec(e): e.wi(SPEC + 0xEE8, e.r.getrandbits(11)); e.f(SPEC + 0xF18, *vec(e), *vec(e, 180))
def _inter(e): cl(e); idle(e); ents(e); spec(e); return [params(e)]
def _normal(e):
    cl(e); idle(e); d, vm = ents(e); angv(e); so = e.r.choice; p = params(e); bobvars(e, p); org = e.rv(p + P['simorg']); t = e.rf(p + P['time'])
    cvars(e, cl_waterdist=[4.0, 0.0, 6.7], scr_ofsx=[0.0, 5.0], scr_ofsy=[0.0, -3.0], scr_ofsz=[0.0, 2.0], cl_vsmoothing=[0.0, .05, .05, .1, .1, -1.0])
    if B(e, .1): e.wi(G['cl_vsmoothing'], 0)
    e.wi(G['cam_thirdperson'], B(e, .3)); e.f(G['cam_ofs'], *vec(e, 180)[:2], 64.0); e.wi(G['g_iUser1'], so([0, 0, 1, 2])); e.wi(G['g_iUser2'], so([1, 1, 2, 3]))
    clset(e, 'V_ApplyShake', fn=lambda e, a: e.w(a[0], struct.pack('<3f', *[x + 1 for x in e.rv(a[0])]))); clset(e, 'PM_WaterEntity', so([-1, 0, 2, 3, 9, 500]))
    c = [so([-1, -3, -2, -3, -5]) for _ in range(12)] + [so([-1, -3])]; clset(e, 'PM_PointContents', c)
    if B(e, .5): e.wi(p + P['smoothing'], 0); e.wi(p + P['onground'], 1)
    e.f(G['s_oldz'], org[2] + so([0.0, 5.0, -1.0, -10.0, -30.0])); e.f(G['s_view_lasttime'], t + so([-.016, -.1, .5]))
    V = G['ViewInterp']; cur = so([0, 5, 64, 70, 130]); e.wi(V + 0x800, cur); step = so([.016, .016, .04]); far = so([3, 3, 3, 40, 300])
    ts = so([0, 1, 1, 1, 2])                 # history: none, good, all the same time
    for k in range(64):                      # k steps ago
        i = (cur - 1 - k) & 63; e.f(V + 12 * i, *[org[j] + e.r.uniform(-far, far) for j in range(3)]); e.f(V + 0x300 + 4 * i, 0.0 if ts == 0 or (ts == 1 and k > so([2, 8, 60, 60, 60, 60])) else t - .3 if ts == 2 else t - step * k)
    if B(e, .2): i = (cur - 1 - e.r.randrange(2, 8)) & 63; e.f(V + 0x300 + 4 * i, e.rf(V + 0x300 + 4 * ((i + 1) & 63)))
    e.f(G['s_lastorg'], *(org if B(e, .3) else vec(e))); return [p]
def _smooth(e):
    e.f(G['v_frametime'], e.r.choice([.016, .1, .5])); a, b, c = e.alloc(12), e.alloc(12), e.alloc(12); v = vec(e, 200); e.f(a, *v); e.f(b, *[x + e.r.choice([0.0, .005, 5.0, -5.0, 1.0, -1.0, 40.0, -40.0, 100.0, 300.0, -300.0]) for x in v]); return [a, b, e.r.choice([a, c, c]), e.r.choice([120.0, 180.0, 20.0])]
def trace(e, d):
    pm = e.alloc(0x240 + 4 + 0xD4 * 12); e.wi(0x552C34, pm); n = e.r.choice([2, 6, 11]); e.wi(pm + 0x240, n)
    for i in range(12): e.wi(pm + 0x244 + 0xD4 * i + 0x50, e.r.choice([1, 2, 3, 9, 40, 77]))
    L = []
    for i in range(10):
        t = e.alloc(0x44); e.wi(t + 0x30, e.r.choice([-1, 0, 1, 2, 3, 4, 5, 6, 7, 2, 3, 4, 5])); e.f(t + 0x14, *vec(e, 500)); e.f(t + 0x20, *vec(e, 1)); L.append(t)
    def end(e, a):                           # sometimes the trace gets (almost) to the end
        if e.rs.random() < .15: x = e.rv(a[1]); [e.w(t + 0x14, struct.pack('<3f', x[0] + e.rs.choice([0.0, .5, 1.0]), x[1], x[2])) for t in L]
    clset(e, 'PM_TraceLine', L, end)
def clearents(e, d): [e.b(a + 0x204, e.r.choice([0, 3, 3, 4])) for a in d.values() if a]
def _chase(e): cl(e); angv(e); d, vm = ents(e); clearents(e, d); trace(e, d); a, o, r = pvec(e, 180), pvec(e, 500), e.alloc(12); return [a, o, e.r.choice([64.0, 112.0]), r]
def cam(e): cl(e); angv(e); d, vm = ents(e); clearents(e, d); trace(e, d); spec(e); e.f(G['v_frametime'], e.r.choice([.016, .1])); e.f(G['v_lastDistance'], e.r.choice([0.0, 60.0, 100.0, 166.4, 200.0, 500.0])); e.f(G['v_lastAngles'], *vec(e, 180)); return d
def _death(e): d = cam(e); e.wi(G['v_resetCamera'], B(e, .3)); return [d[1], d[2], e.alloc(12), e.alloc(12)]
def _single(e): d = cam(e); return [d[1], e.alloc(12), e.alloc(12)]
CASES = [case('V_CalcBob', _bob, n=300), case('V_CalcRoll', _roll, n=200), case('V_CalcGunAngle', _gun, n=60), case('V_AddIdle', _idle, n=40), case('V_CalcViewRoll', _vroll, n=100), case('V_CalcIntermissionRefdef', _inter, n=40), case('V_CalcNormalRefdef', _normal, n=2000),
         case('V_SmoothInterpolateAngles', _smooth, n=300), case('V_GetChaseOrigin', _chase, n=300), case('V_GetDeathCam', _death, n=150), case('V_GetSingleTargetCam', _single, n=300)]
