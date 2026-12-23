from clc23 import *
import re as _re
SRC = open(ROOT + '/src/test/globals_c23.ld').read()
G = {m[1]: int(m[2], 16) for m in _re.finditer(r'PROVIDE\((\w+) = 0x(\w+)\)', SRC)}
KB = [a for n, a in G.items() if n.startswith('in_') and n not in ('in_joystick', 'in_impulse', 'in_cancel')]
c_ = lambda e, *x: e.r.choice(x)
def keys(e): [e.wi(a, c_(e, 0, 0, 5, 7, -1), c_(e, 0, 5, 9), e.r.randrange(8)) for a in KB]
def argv(e, n=None): clset(e, 'Cmd_Argv', e.late('argv', c_(e, '', '5', '7', '0', '9', '44') if n is None else n))
def view(e, p=.85):
    v = e.alloc(0xB00); s = e.alloc(8); e.wi(s, e.vtable('Panel', 20)); e.virtual(s, 'Panel', 'isVisible', B(e)); e.wi(v + 0xA5C, s * B(e, .9), s); e.wi(G['gViewPort'], v * B(e, p)); return v
def _k(e): cl(e); argv(e); keys(e); view(e); e.stub('CHudSpectator_HandleButtonsDown'); e.stub('BuyMenu_ButtonUp'); e.stub('ScorePanel_Open'); clset(e, 'GetMaxClients', c_(e, 1, 2, 8)); e.f(G['gHUD'] + 0x2A0 + 0x1038, 1.0, 2.0); e.wi(G['in_cancel'], 1); e.wi(G['g_bScoreboardOpen'], B(e, .3)); h = e.alloc(4); e.wi(h, e.vtable('IVoiceStatusHelper', 8)); e.wi(0x575328, h); e.b(0x575394, B(e)); e.stub('QueryPerformanceCounter', 1, lambda e, a: e.u.mem_write(a[0], b'\1\2\3\4\5\6\7\x08')); return []
def _kd(e): cl(e); argv(e); b = e.alloc(12); e.wi(b, c_(e, 0, 0, 5, 7, -1), c_(e, 0, 5, 9), e.r.randrange(8)); return [b]
def _rk(e): cl(e); clset(e, 'Key_LookupBinding', lambda a: e.late('A', 'BTN A') if e.rs.random() < .7 else 0); s = c_(e, '', 'Press +use to go', '+attack', 'a+b c', '+', '+ +', 'x ' + '+' + 'a' * 80 + ' y', '+jump+duck', 'plain text', '++'); return [e.cstr(s), e.alloc(4) * B(e, .95)] if libc(e) is None else []
def _kb(e):
    libc(e); L = []
    for i in range(e.r.randrange(4)): x = e.alloc(0x28); e.wi(x, L[-1] if L else 0, 0x1000 + i); e.w(x + 8, b'in_%d\0' % i); L.append(x)
    e.wi(G['g_kbkeys'], L[-1] if L else 0); return L
def _find(e): _kb(e); return [e.cstr(c_(e, 'in_0', 'IN_1', 'in_2', 'nope'))]
def _add(e): _kb(e); return [e.cstr(c_(e, 'in_0', 'in_9', 'in_graph')), 0x54367C]
def _shut(e): _kb(e); return []
def _ke(e): view(e); e.stub('CounterStrikeViewport_KeyInput', B(e)); return [1, 65, e.cstr('+use')]
def _imp(e): cl(e); argv(e, '101'); return []
def _axis(e): cl(e); clset(e, 'Cmd_Argc', c_(e, 1, 2, 2, 3)); argv(e, 'JOY1X'); e.wi(G['g_pJoystickConfig'], e.alloc(16) * B(e, .8)); [e.stub('JoystickConfig_Set%sAxis' % n) for n in ('Forward', 'Look', 'Side', 'Turn')]; return []
def _ks(e): b = e.alloc(12); e.wi(b + 8, e.r.randrange(8)); return [b]
CV = 'cl_anglespeedkey cl_yawspeed cl_pitchspeed cl_pitchdown cl_pitchup cl_sidespeed cl_upspeed cl_forwardspeed cl_backspeed cl_movespeedkey in_joystick'.split(); CVV = [[.67, .5], [210., 100.], [225., 90.], [89., 40.], [89., 30.], [400., 250.], [320.], [400., 200.], [400., 100.], [.52, .3], [0., 1.]]
def cvars(e): [e.wi(G[n], cvarp(e, e.r.choice(v))) for n, v in zip(CV, CVV)]
def _aa(e): keys(e); cvars(e); a = e.alloc(12); v = vec(e, 180); v[0] = e.r.uniform(-95, 95); v[2] = e.r.choice([0.0, 50.0, 51.0, -50.0, -60.0]); e.f(a, *v); return [e.r.choice([.016, .1, .5, 0.0]), a]
def use(e):
    t = e.rf(e.globals); g = cglob_(e); e.wi(G_GLOBALS, e.globals * B(e, .95)); e.b(0x563CBC, e.r.randrange(4)); e.wi(0x563D70, e.r.randrange(8)); e.wi(G['in_use'] + 8, c_(e, 0, 1, 2, 3, 3, 3)); e.wi(G['in_attack'], c_(e, -1, 0, 5)); e.f(G['s_flFireUntil'], t + c_(e, -1, 0, 1), t + c_(e, -1, 0, 1) if B(e, .8) else 0.0); e.stub('Cmd_ExecuteString')
def cglob_(e): g = e.alloc(0x100); e.wi(0x552B94, g * B(e, .95)); return g
def _use(e): keys(e); use(e); return []
def _bits(e): keys(e); use(e); e.wi(G['in_cancel'], B(e)); e.wi(0x562544, c_(e, 0, 100, 50)); e.wi(G['g_bScoreboardOpen'], B(e, .3)); return [B(e, .7)]
def _cm(e):
    cl(e); _bits(e); cvars(e); clset(e, 'GetViewAngles', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', *[e.rs.uniform(-80, 80) for i in range(3)]))); clset(e, 'GetClientMaxspeed', c_(e, 0.0, 250.0, 100.0, 1000.0)); e.f(G['s_oldangles'], 1, 2, 3); e.wi(G['s_oldangles_init'], c_(e, 0, 1)); e.wi(G['in_impulse'], 100); e.wi(G['g_weaponselect'], 5); e.b(0x575394, B(e, .3))
    m = e.alloc(0x34); rbytes(e, m, 0x34); e.f(m + 0x10, e.r.choice([0.0, 5.0, -5.0]), 1.0, 2.0); e.stub('IN_Move'); return [e.r.choice([.016, .1]), m, B(e, .8)]
def _ii(e): cl(e); clset(e, 'RegisterVariable', lambda a: sum(e.cs(a[0]))); libc(e); [e.stub(n) for n in 'CAM_Init IN_Init V_InitView ForceFeedback_Init JoystickConfig_Init JoystickConfig_Load IN_SetSensitivityLevel'.split()]; e.wi(G['g_kbkeys'], 0x99); e.wi(G['joypitchinvert'], cvarp(e, .5)); rbytes(e, 0x552FA3, 0x26); e.b(0x552FA3, c_(e, 0, 1, 2)); return []
def _si(e):
    def d(): o = e.alloc(4); e.wi(o, e.vtable('Deletable', 4)); return o * B(e, .7)
    e.wi(G['g_pJoystickConfig'], d()); e.wi(G['g_pForceFeedback'], d()); e.wi(G['g_bShutdownHook'], B(e)); e.wi(G['g_pfnShutdownHook'], e.fn('hook') * B(e)); e.stub('KB_Shutdown'); return []
def _fog(e): cl(e); e.wi(G['g_iWaterLevel'], c_(e, 0, 1, 2, 3)); e.f(0x548E64, 1, c_(e, -1.0, 0.0, .002), 3, 0, 5, 6, 7); e.wi(0x548E70, 1); e.b(0x552CAC, B(e)); e.stub('CHudSpectator_DrawOverview'); e.stub('CEnvironment_Update'); e.stub('RenderFog') if e.tr else 0; pm = e.alloc(4); e.wi(pm, e.vtable('ParticleManApi', 8)); e.wi(0x552B8C, pm * B(e)); return []
def _tri(tr): return lambda e: setattr(e, 'tr', tr) or _fog(e)
names = [(l.split()[1], int(l.split()[0], 16)) for l in open(ROOT + '/src/test/sigs_c23.txt') if _re.match(r'18F[9A-F].. IN_\w+(Down|Up) v c', l)]
CASES = [case(n, _k, n=60 if n in ('IN_ScoreUp', 'IN_ScoreDown', 'IN_ForwardUp', 'IN_BackUp') else 30) for n, a in names] + [
    case('KeyDown', _kd), case('KeyUp', _kd), case('UTIL_ReplaceKeyBindings', _rk, n=100), case('KB_Find', _find, n=40), case('KB_Add', _add, n=40), case('KB_Shutdown', _shut, n=20), case('HUD_Key_Event', _ke, n=20), case('IN_Impulse', _imp, n=2),
    *[case('IN_Set%sAxis' % n, _axis, n=30) for n in ('Forward', 'Look', 'Side', 'Turn')], case('CL_KeyState', _ks, n=60), case('CL_AdjustAngles', _aa, n=400), case('CL_UseButtons', _use, n=400), case('CL_ButtonBits', _bits), case('CL_CreateMove', _cm, n=400), case('InitInput', _ii, n=9), case('ShutdownInput', _si, n=40),
    case('RenderFog', _tri(0), n=40), case('HUD_DrawNormalTriangles', _tri(1), n=2), case('HUD_DrawTransparentTriangles', _tri(1), n=10)]
size(a18F5D0=10, a18F5E0=30, a18F8F0=36, a18F600=0x14E, a190150=0x2AE, **{'a%X' % a: 62 if n == 'IN_ScoreUp' else 0x34 if n == 'IN_ScoreDown' else 0x48 if n == 'IN_BuyMenuDown' else 0x30 if _re.match('IN_(Forward|Back|Moveleft|Moveright)Up', n) else 0x18 if n == 'IN_AttackUp' else 0x12 if n == 'IN_BuyMenuUp' else 0x1F if _re.match('IN_(Forward|Back|Moveleft|Moveright|Attack2?|Jump|Duck|Use)Down', n) else 14 for n, a in names})
