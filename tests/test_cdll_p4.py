"""the client DLL's entry points (src/cl_dll/cdll_int_c2.c, agent p4) and VectorMA (src/engine/cl_demo_w5.c)"""
from botlib_c24 import *
def V3(e): a = e.alloc(12); e.f(a, *vec(e)); return a
def _pminit(e): e.wi(0x552C30, flip(e) * 1); e.stub('PM_CreateStuckTable'); e.stub('PM_InitTextureTypes'); return [e.alloc(0x100)]
def _tex(e): e.stub('PM_FindTextureType', lambda a: e.rs.choice([0x43, 0x4D, 0x57])); return [e.cstr('c1a0_floor')]
def _move(e): e.stub('PM_Move'); return [e.alloc(0x100), flip(e) * e.r.choice([1, 7])]
def _init(e):
    e.stub('Game_HookEvents'); e.stub('CL_LoadParticleMan'); e.wi(0x552B80, 5); e.wi(0x552B84, 6)
    s = e.alloc(0x1E0); e.randomize(s, 0x78); return [s, e.r.choice([6, 7])]
def _vid(e): e.stub('CHud_VidInit'); e.stub('CL_VGui_Startup'); return []
def _hinit(e): e.stub('InitInput'); e.stub('CHud_Init'); e.wu(0x543120, e.fn('RegisterVariable', 'p', 'ssi', val=0x7777)); return []
def _shut(e): e.stub('ShutdownInput'); e.wu(0x552B8C, 0x1234); e.wu(0x552B88, 0x5678); return []
def _redraw(e): e.stub('CHud_Redraw', lambda a: e.rs.randrange(2)); return [uni(e, 0, 1000), flip(e) * 1]
def _ucd(e): e.stub('IN_Commands'); e.stub('CHud_UpdateClientData', lambda a: e.rs.randrange(2)); return [e.alloc(0x100), uni(e, 0, 100)]
def _dir(e): e.stub('CHudSpectator_DirectorMessage'); return [e.r.randrange(64), e.alloc(64)]
def _key(name): return lambda e: (e.stub(name), [])[1]
def _ma(e): return [V3(e), uni(e, -10, 10), V3(e), e.alloc(12)]
CASES = [case('HUD_PlayerMoveInit', _pminit, n=20), case('HUD_PlayerMoveTexture', _tex, n=10), case('HUD_PlayerMove', _move, n=10),
    case('Initialize', _init, n=10), case('HUD_VidInit', _vid, n=5), case('HUD_Init', _hinit, n=5), case('HUD_Shutdown', _shut, n=5),
    case('HUD_Redraw', _redraw, n=10), case('HUD_UpdateClientData', _ucd, n=10), case('HUD_Reset', _vid, n=5), case('HUD_DirectorMessage', _dir, n=10),
    case('CAM_PitchUpDown', _key('KeyDown'), n=5), case('CAM_PitchUpUp', _key('KeyUp'), n=5), case('VectorMA', _ma, n=50)]
def _rcon(e): e.randomize(0x4DF588, 0x3A0); return []
CASES.append(case('SV_ResetRcon_f', _rcon, n=3))
def _idle(e): e.stub('CacheCopy_CheckDone'); e.stub('DirtyDisc_ShowScreen'); e.b(0x552D68, e.r.choice([0, 0, 1, 2])); e.wu(0x5522E8, e.r.choice([0, 0x1234])); return []
CASES.append(case('RunEngine_CacheIdle', _idle, n=20))
CAM = dict(cam_command=0x543328, cam_snapto=0x54332C, cam_idealyaw=0x54333C, cam_idealpitch=0x5432F0, cam_idealdist=0x54334C,
           c_maxpitch=0x5432D4, c_minpitch=0x5432E4, c_maxyaw=0x543320, c_minyaw=0x5432D0, c_maxdistance=0x5432E8, c_mindistance=0x543324)
def _cam(e):
    vals = dict(cam_command=e.r.choice([0, 0, 0, 1, 2, 1.7]), cam_snapto=e.r.choice([0, 0, 1]), cam_idealyaw=uni(e, -200, 200), cam_idealpitch=uni(e, -100, 100),
                cam_idealdist=uni(e, 0, 300), c_maxpitch=90.0, c_minpitch=0.0, c_maxyaw=135.0, c_minyaw=-135.0, c_maxdistance=e.r.choice([200.0, 140.0]), c_mindistance=e.r.choice([30.0, 160.0]))
    for k, a in CAM.items():
        cv = e.alloc(0x14); e.f(cv + 12, vals[k] if flip(e, 0.9) else uni(e, -150, 150)); e.wu(a, cv)
    e.wi(0x5432C8, e.r.choice([0, 1, 1, 1])); e.wi(0x543330, flip(e, 0.6) * 1); e.wi(0x543310, flip(e, 0.4) * 1)
    e.f(0x5623E8, e.r.choice([0.0, 1.0, 2.7, uni(e, 0, 10)])); e.f(0x563FB8, *vec(e, 200))
    cx, cy = e.r.choice([320, 300, 400, 320]), e.r.choice([240, 200, 300, 240])
    e.wu(0x543168, e.fn('GetWindowCenterX', 'i', '', val=cx)); e.wu(0x54316C, e.fn('GetWindowCenterY', 'i', '', val=cy))
    va = [uni(e, -90, 90), uni(e, -10, 370), 0.0]
    e.wu(0x543170, e.fn('GetViewAngles', 'v', 'o', cb=lambda e, a: e.u.mem_write(a[0], struct.pack('<3f', *va))))
    e.wu(0x54317C, e.fn('Cvar_SetValue', 'v', 'sf'))
    ks = {}
    e.stub('CL_KeyState', lambda a: ks.setdefault(a[0], e.rs.choice([0.0, 0.0, 1.0, 0.5])))
    e.stub('CAM_ToThirdPerson'); e.stub('SmoothYaw', lambda a: (a[0] + a[1]) * 0.25)
    return []
CASES.append(case('CAM_Think', _cam, n=600))
def _npn(e):
    big = flip(e); e.wu(0x5CFDC8 + 4, e.alloc(32) if big else 0x00410042); e.wu(0x5CFDC8 + 0x14, 5); e.wu(0x5CFDC8 + 0x18, e.r.choice([15, 31]) if big else 7)
    e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')]); return []
CASES.append(case('UINewPlayerName_Destroy', _npn, n=10))
