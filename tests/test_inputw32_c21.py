from clc23 import *
import re as _re
G = {m[1]: int(m[2], 16) for n in (1, 2, 3) for m in _re.finditer(r'PROVIDE\((\w+) = 0x(\w+)\)', open(ROOT + '/src/test/globals_c2%d.ld' % n).read())}
PAD = 0x384F78; ACTIVE = 0x3852F8
def _sens(e): e.wi(G['aim_rate'], cvarp(e, 1.0)); return [e.r.choice([0, 1, 2, 3, 4, 5, 255, 0x80])]
def _center(e): cl(e); e.wi(G['iMouseInUse'], B(e, .3)); clset(e, 'GetViewAngles', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', 10, 20, 30))); return []
def _joy(e): cl(e); [e.wi(G[n], 0x77) for n in ('joy_numbuttons', 'joy_haspov', 'joy_oldpovstate', 'joy_oldbuttonstate', 'joy_avail', 'joy_advancedinit')]; return []
def _adv(e): [e.wi(G[n], 7, 7, 7, 7) for n in ('dwAxisMap', 'dwControlMap', 'pdwRawValue')]; return []
def screen(e, p=.6):
    s = e.alloc(0x400); e.b(s + 0xC0, B(e)); e.wi(G['g_pActiveScreen'], s * B(e, p)); return s
def pads(e):
    e.wi(ACTIVE, e.r.randrange(4))
    for i in range(4):
        a = PAD + 0xE0 * i; ax = lambda: e.r.choice([0.0, 1.0, -1.0, .5, -.5, .7, .97, e.r.uniform(-1, 1), e.r.uniform(-1, 1)])
        e.f(a + 0x14, ax(), ax(), ax(), ax()); e.h(a + 0x24, e.r.choice([0, 0x40, 0x41, 0xFF, e.r.randrange(0x400)])); e.wi(a + 0x28, *[e.r.choice([0, 0, 1, 200]) for _ in range(8)])
def _cmd(e):
    cl(e); pads(e); s = screen(e); e.b(G['g_bInputBlocked'], B(e, .15)); e.wi(G['g_isCareerMode'], B(e, .2)); e.wi(G['joy_oldbuttonstate'], e.r.getrandbits(16)); e.b(G['g_bUIButtonUpArmed'], 0)
    def down(e, a):                          # a button may close or change the menu
        k = e.rs.random()
        if k < .1: e.wi(G['g_pActiveScreen'], 0)
        elif k < .3: e.b(s + 0xC0, 1)
        elif k < .33: e.b(G['g_bInputBlocked'], 1)
    e.stub('UI_ButtonsDown', fn=down); e.stub('UI_ButtonsUp', fn=lambda e, a: e.wi(G['g_pActiveScreen'], 0) if e.rs.random() < .1 else None); return [B(e, .85)]
CV = dict(aim_pitch_ratio=[.6, 1.0], aim_rate=[50.0, 100.0, 150.0], aim_edge=[.975, .5, 1.0], aim_edge_settle_time=[0.0, .2], aim_edge_accel_delay=[.25, .5], aim_edge_accel_time=[1.0, .3], aim_edge_x_min=[1.5, 1.0], aim_edge_x_max=[3.5, 2.0], aim_use_snap=[1.0, 1.0, 0.0, -1.0], aim_snap_rate=[17.5, 5.0],
          joypitchinvert=[0.0, 1.0], cl_pitchdown=[89.0, 40.0], cl_pitchup=[89.0, 30.0], cl_forwardspeed=[400.0, 200.0], cl_sidespeed=[400.0, 250.0], joy_forwardsensitivity=[-1.0, 1.0], joy_sidesensitivity=[-1.0, -.5])
def _move(e):
    cl(e); pads(e); [e.wi(G[n], cvarp(e, e.r.choice(v))) for n, v in CV.items()]; screen(e, .3); e.b(G['g_bInputBlocked'], B(e, .1)); e.wi(G['g_isCareerMode'], B(e, .1)); e.wi(G['g_iUIButtons'], 0x1234, 0x99); e.wi(G['joy_oldbuttonstate'], e.r.choice([0, 0x101, 0x400]))
    clset(e, 'GetViewAngles', fn=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', 10, 20, 30))); e.wi(G['gHUD'] + 0x98, e.r.choice([90, 90, 40, 15, 8]))
    j = e.alloc(0x20); x = [1, 2, 3, 4]; e.r.shuffle(x); e.wi(j + 4, e.r.choice([0, 0x40, 0x80])); e.wi(j + 0x10, *[e.r.choice([v, v, v, 0]) for v in x]); e.wi(G['g_pJoystickConfig'], j * B(e))
    now_ = e.r.getrandbits(40) + (1 << 41); back = e.r.choice([0, 1, .1, .3, .6, 2.0]); hz = 733333333
    e.stub('QueryPerformanceCounter', 1, lambda e, a: e.u.mem_write(a[0], struct.pack('<Q', now_)))
    e.f(G['s_AimEdgeTime'], 1 / hz); e.w(G['s_AimEdgeTime'] + 8, struct.pack('<QQi', now_ - int(back * hz), int(e.r.choice([0, 0, .2]) * hz), B(e, .85))); e.wi(G['s_AimEdgeTimeInit'], e.r.choice([0, 1, 1, 1]))
    e.b(G['s_bAimEdge'], B(e, .7)); e.b(G['s_bAimEdgeSettled'], B(e)); e.b(G['s_bAimSnap'], B(e)); e.f(G['s_flOldAimMagnitude'], e.r.choice([0.0, .5, .97, 1.0])); e.f(G['s_flOldAimSpeed'], e.r.choice([0.0, 5.0, -5.0, .01]))
    e.b(G['g_bFastLookEnabled'], B(e)); e.wi(G['in_fastlook'] + 8, e.r.randrange(4)); e.f(G['g_flAimYaw'], e.r.uniform(-180, 180), e.r.choice([88.9, -88.9, 0.0, 25.0, -25.0]))
    c = e.alloc(0x34); e.f(c + 0x10, *vec(e, 400)); return [e.r.choice([.016, .1, .033]), c]
def _init(e): cl(e); clset(e, 'RegisterVariable', lambda a: sum(e.cs(a[0])) + 4096 * len(e.cs(a[0]))); [e.wi(G[n], 0x99) for n in 'mouse_oldbuttonstate s_flOldAimMagnitude s_flOldAimSpeed g_flAimYaw g_flAimPitch'.split()]; [e.b(G[n], 9) for n in ('s_bAimEdge', 's_bAimEdgeSettled')]; return []
CASES = [case('IN_SetSensitivityLevel', _sens, n=40), case('Force_CenterView_f', _center, n=20), case('IN_StartupJoystick', _joy, n=2), case('Joy_AdvancedUpdate_f', _adv, n=2), case('IN_Commands', _cmd, n=300), case('IN_Move', _move, n=1500), case('IN_Init', _init, n=2)]
size(a19DEF0=0x30, a19DF70=0x53)
