"""the launcher's engine, game and video mode objects (src/engine/sys_engine_c2.c, sys_mainwind_c2.c, sys_getmodes_c2.c, vid_d3d_c2.c, language_map_c2.c)"""
from eng22lib import *
from meshlib_c24 import Tree, mal
import meshlib_c24 as ML
sizes(F0AEF60=16)
ENG, GAME, VID = 0x379FA4, 0x379FAC, 0x551FE8
def obj(e, n=0x240): o = e.alloc(n); e.randomize(o, n // 4); return o
def _o(e): libc(e); return [obj(e)]
def _dt(e): libc(e); return [obj(e), e.r.randrange(4)]
def _none(e): return []
def cls(e, c, g, **ov):
    o = obj(e); e.wu(o, e.vtable(c, 24)); e.wu(g, o); [e.virtual(o, c, k, v) for k, v in ov.items()]; return o
def _run(e): e.stub('RunEngine', 7); return [obj(e), 1, e.cstr('dir'), e.cstr('cmd'), e.cstr('post'), 9]
def _hints(e):
    libc(e); pr(e); e.w(0x7481E0, b'd:\\games\\cstrike\0'); w = e.r.randrange(8)
    txt = e.r.choice(['x', 'x', '', 'de_dust\nde_aztec "\\mp_x 1"\ncs_office', 'de_dust', 'm' * 200 + '\ncs_italy', ' '])
    fs(e, {} if w == 0 else {'cstrike\\mapcycle.txt': txt.encode()})
    if w > 3 and txt: e.wu(e.fst + 84, e.fn('Read', 'i', 'pip', 't', 1, lambda e, a: e.w(a[1], txt.encode()[:a[2]])))
    if w == 1: e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0)
    n = [e.r.randrange(1, 9)]
    def re_(a):
        n[0] -= 1
        if n[0] == 0 and w == 5: return 0
        p = e.alloc(a[1]); e.w(p, e.cs(a[0]) + b'\0'); return p
    e.stub_addr(0x22E1E7, 'realloc', 'p', 'c', [('s', 'p'), ('s', 'i')], re_); e.stub_addr(0x22C802, 'isspace', 'i', 'c', [('s', 'i')], lambda a: a[0] in (9, 10, 13, 32)); e.stub_addr(0x22C82B, 'isalnum', 'i', 'c', [('s', 'i')], lambda a: chr(a[0] & 255).isalnum()); return [e.alloc(4)]
def _dinit(e):
    libc(e); argv(e, *e.r.choice([['x'], ['x', '-steam'], ['x', '-steam']])); fs(e, {}); e.wu(e.fst + 41 * 4, e.fn('HintResourceNeed', 'i', 'pi', 't')); cls(e, 'CEngine', ENG, Load=B(e, .8)); cls(e, 'CGame', GAME, Init=B(e, .8)); [e.stub(n) for n in ('CInitTracker_Init', 'Sys_InitArgv')]
    e.stub('BuildMapCycleListHints', B(e), lambda e, a: e.wu(a[0], 0xC000 * B(e))); return [obj(e, 0x404), e.cstr('dir'), e.cstr('-game cstrike'), e.fn('factory', 'p', 'sp', val=e.r.choice([0, 5, 5, 5]))]
def _ddown(e): fs(e, {}); cls(e, 'CEngine', ENG); cls(e, 'CGame', GAME); e.stub('CInitTracker_Shutdown'); e.wu(0x55194C, B(e)); e.wu(0x5EF7A0, 3); return [obj(e)]
def _drun(e): cls(e, 'CEngine', ENG, GetQuitting=B(e)); return [obj(e)]
def _text(e): e.stub('Cbuf_AddText'); return [obj(e), e.cstr('say')]
def _stat(e): e.stub('Host_UpdateStatus'); return [obj(e), 1, 2, 3, 4]
def _kb(e): k = e.alloc(12); e.wu(k + 8, e.r.randrange(8)); e.wu(0x7D6CE4, e.fn('KB_Find', 'p', 's', val=e.r.choice([0, k, k])) * B(e, .8)); return [obj(e), e.cstr('in_graph'), e.alloc(4)]
def _name(e): e.stub('Key_KeynumToString', e.cstr('F1')); return [obj(e), e.r.randrange(256)]
def _bind(e): e.wu(0x6CABE0, *[7 * i for i in range(256)]); return [obj(e), e.r.choice([-1, 0, 5, 255, 256, 99])]
def vid(e, **kw): return cls(e, 'CVideoMode', VID, **kw)
def _modes(e): vid(e, GetModeCount=3, GetMode=0x77); return [obj(e), e.alloc(4), e.alloc(4)]
def _cur(e): m = e.alloc(12); e.wu(m, 640, 480, 16); vid(e, GetCurrentMode=m * B(e, .8)); return [obj(e)] + [e.alloc(4) * B(e, .7) for _ in range(3)]
def _rend(e): vid(e, GetName=e.cstr('d3d renderer'), IsWindowedMode=e.r.choice([0, 1, 128])); return [obj(e), e.alloc(32), e.r.choice([4, 13, 20]), e.alloc(4) * B(e, .7)]
def _unload(e): e.stub('Sys_ShutdownGame'); return [obj(e)]
def _i(e): return [obj(e), e.r.choice([-1, 0, 1, 2, 3, 4, 7, e.r.randrange(100)])]
def en(e): o = obj(e); e.f(o + 0x10, 0, 2.5, 0, 3.5, 0, 1.25); e.b(o + 0x28, B(e), B(e)); return o
def _en(e): return [en(e)]
def _key(e): e.stub('Key_Event'); return [en(e), e.r.randrange(256), e.r.choice([0, 1, 5])]
def _mouse(e): e.wu(0x55184C, B(e, .8)); e.wu(0x7D6CCC, e.fn('mouse', 'v', 'i') * B(e, .8)); return [en(e), e.r.choice([0, 1, 4]), e.r.choice([0, 0, 1, 5])]
def _done(e): return [en(e), e.alloc(4), e.alloc(4)]
def _win(e): e.stub('XGetVideoFlags', e.r.randrange(128)); e.wu(0x379FA8, e.r.choice([30, 60])); return [obj(e)]
def _close(e): e.stub_addr(0x1FF2F2, 'CloseHandle', 'i', 'r', [('s', 'p')]); return [obj(e)]
def _xy(e): return [obj(e), e.r.randrange(999), e.r.randrange(999)]
def _rect(e): return [obj(e)] + [e.alloc(4) * B(e, .8) for _ in range(4)]
def vmode(e, **kw):
    o = vid(e, **kw); n = e.r.choice([0, 1, 3, 5, 31, 32]); [e.wu(o + 4 + 12 * i, e.r.choice([320, 640, 640, 800]), e.r.choice([240, 480, 600]), 16) for i in range(32)]; e.wu(o + 0x190, n, e.r.randrange(n + 1)); return o
def _vm(e): return [vmode(e)]
def _get(e): return [vmode(e), e.r.randrange(-2, 34)]
def _set(e): return [vmode(e), B(e)]
def _init(e): m = e.alloc(12); e.wu(m, 640, 480, 16); o = vmode(e, GetCurrentMode=m); cls(e, 'CGame', GAME, CreateGameWindow=B(e, .8)); e.stub('VID_InitD3D'); return [o, 5]
def _d3dinit(e): e.stub('CVideoMode_Common_Init', e.r.choice([0, 1, 1])); return [vmode(e), 5]
def _upd(e):
    g = cls(e, 'CGame', GAME); v = [e.r.randrange(-9, 999) for _ in range(4)]; e.virtual(g, 'CGame', 'GetWindowRect', 0, lambda e, a: [e.u.mem_write(p, struct.pack('<i', x)) for p, x in zip(a[1:], v)]); return [vmode(e)]
def _shut(e): return [vmode(e, GetInitialized=B(e, .7))]
def _rest(e): return [vmode(e, GetInitialized=B(e))]
# --- the language map
ML.SIZES['LanguageMap'] = 0x30
from test_joystick_c23 import mstr
class LT(Tree):
    def value(self, a, key): e = self.e; key += 25; e.wi(a, key); mstr(e, a + 4, 'n' * abs(key % 30))
    def newkey(self): return self.e.r.randint(-24, self.key + 4)
def ltree(e, bh=None, at=None): mal(e); return LT(e, 'LanguageMap', bh, at)
def _lget(e): t = ltree(e); a = e.alloc(4); e.wi(a, t.newkey() + 25); return [t.at, a]
def _lhint(e): t = ltree(e); return [t.at, e.alloc(4), e.r.choice(t.nodes[:1] + t.nodes[-1:] + [t.head, t.head, t.pick(), t.pick()]), t.newvalue()]
def _lins(e): t = ltree(e); return [t.at, e.alloc(8), t.newvalue()]
def _lat(e): t = ltree(e); n, left = e.r.choice(t.slots()); return [t.at, e.alloc(4), left, n, t.newvalue()]
# --- Direct3D
LANG = 0x553850
def d3d(e):
    for n in ('Clear', 'Swap', 'SetTexture', 'SetStreamSource', 'SetVertexShader', 'DrawVertices'): e.stub('D3DDevice_' + n)
    e.stub('D3DResource_Release'); dev = e.alloc(0x100); push = e.alloc(0x100); return dev, push
def ptrw(e, a, *v): e.u.mem_write(a, struct.pack('<%dI' % len(v), *[x & 0xFFFFFFFF for x in v]))
def _vid(e):
    dev, push = d3d(e); full = B(e, .3); ptrw(e, 0x316FE8, dev); e.wu(dev, push + 0xF0 * full, push + 0xF0); e.wu(dev + 0x2C, 77); ptrw(e, 0x3181A4, 0x10000, 0x20000); ptrw(e, 0x316FF0, e.r.choice([0, 0x801])); ptrw(e, 0x31495C, *[9] * 6)
    e.stub('D3D_MakeRequestedSpace', e.alloc(64)); e.stub('D3D_BlockOnTime'); e.stub('D3D_CreateDevice', e.r.choice([0, 0, 0, -5])); e.wu(0x553614, B(e)); e.wu(0x551854, B(e, .75)); e.wu(0x371608, B(e)); e.b(0x552088, B(e))
    vb = e.alloc(0x100); e.wu(vb, 0x1000001 | e.r.choice([0, 0x80000]), 0x100000, e.r.choice([0, 5])); map_once(e.u, 0x80100000, 0x1000); e.u.mem_write(0x80100000, bytes(0x100)); e.stub('D3DDevice_DrawVertices', 0, lambda e, a: e.log.append(('quad', [('f', x) for x in struct.unpack('<24f', e.rd(0x80100000, 96))]))); e.stub('D3DDevice_CreateVertexBuffer2', vb * B(e, .9)); e.stub('ExportPrecacheList_Load', 0x9000); e.stub('XPR_GetTexture', 0x9100); e.stub('ExportPrecacheList_Free'); e.stub('XPR_LoadByName'); e.stub('XGL_Init'); e.stub('GL_LoadPicture', [11, 12]); e.stub('LoadFonts'); e.stub('LoadScreen_Progress')
    mal(e); lang = e.r.randrange(1, 9); ltree(e, e.r.choice([1, 2]), LANG); e.stub('GetLanguage_xb', lang); e.wu(0x5520B4, B(e, .3)); e.wi(0x37A5B8, e.r.randrange(-2, 9)); e.wi(0x5520A8, e.r.randrange(9)); return []
def _flip(e):
    d3d(e); dev = e.alloc(0x100); t = e.alloc(4); ptrw(e, 0x316FE8, dev); cpu = e.r.randrange(1 << 32); e.wu(dev + 0x2C, cpu, t); gpu = cpu - e.r.randrange(6); e.wu(t, gpu); cvarv(e, 0x37775C, float(B(e))); e.wu(0x379F90, B(e)); e.wu(0x3A3FEC, e.r.choice([0, 0, 1, 2]))
    e.wu(0x5BD978, *[cpu - e.r.randrange(6) for _ in range(3)]); e.stub('D3DDevice_InsertFence', cpu); go = B(e)
    def step(e, a): e.wu(t, e.ru(t) + 1)
    e.stub('Sleep_xb', 0, step); e.stub('SoundMgr_Frame', 0, step if go else None); return []
def dd(*n): return [case(x, _dt, n=12) for x in n]
def cc(f, *n, k=6): return [case(x, f, n=k) for x in n]
CASES = dd('IBaseInterface_ScalarDeletingDestructor', 'CEngineAPI_ScalarDeletingDestructor', 'IEngine_ScalarDeletingDestructor', 'CEngine_ScalarDeletingDestructor', 'IGame_ScalarDeletingDestructor', 'CGame_ScalarDeletingDestructor', 'CVideoMode_Common_ScalarDeletingDestructor', 'CVideoMode_D3D_ScalarDeletingDestructor') + \
    cc(_o, 'IBaseInterface_Destruct', 'IEngineAPI_Construct', 'CEngineAPI_Construct', 'IDedicatedServerAPI_Construct', 'CDedicatedServerAPI_Construct', 'IGameUIFuncs_Construct', 'CGameUIFuncs_Construct', 'CEngine_Construct', 'CEngine_Destruct', 'CGame_Construct', 'CGame_Destruct', 'CVideoMode_D3D_Destruct') + cc(_none, 'CreateCEngineAPI', 'CreateCDedicatedServerAPI', 'CreateCGameUIFuncs', k=1) + [
    case('CEngineAPI_Run', _run, n=3), case('BuildMapCycleListHints', _hints, n=300), case('CDedicatedServerAPI_Init', _dinit, n=100), case('CDedicatedServerAPI_Shutdown', _ddown, n=10), case('CDedicatedServerAPI_RunFrame', _drun, n=10), case('CDedicatedServerAPI_AddConsoleText', _text, n=3), case('CDedicatedServerAPI_UpdateStatus', _stat, n=3), case('CGameUIFuncs_IsKeyDown', _kb, n=60), case('CGameUIFuncs_Key_NameForKey', _name, n=5), case('CGameUIFuncs_Key_BindingForKey', _bind, n=40),
    case('CGameUIFuncs_GetVideoModes', _modes, n=3), case('CGameUIFuncs_GetCurrentVideoMode', _cur, n=60), case('CGameUIFuncs_GetCurrentRenderer', _rend, n=40), case('CEngine_Unload', _unload, n=3)] + cc(_i, 'CEngine_SetSubState', 'CEngine_SetState', 'CEngine_SetQuitting', k=40) + cc(_en, 'CEngine_GetState', 'CEngine_GetFrameTime', 'CEngine_GetCurTime', 'CEngine_StartTrapMode', 'CEngine_IsTrapping', 'CEngine_GetQuitting', 'CEngine_GetSubState', k=20) + [
    case('CEngine_TrapKey_Event', _key, n=60), case('CEngine_TrapMouse_Event', _mouse, n=100), case('CEngine_CheckDoneTrapping', _done, n=30), case('CGame_CreateGameWindow', _win, n=60), case('CGame_Shutdown', _close, n=3), case('CGame_SetWindowXY', _xy, n=5), case('CGame_SetWindowSize', _xy, n=5), case('CGame_GetWindowRect', _rect, n=40)] + cc(_o, 'CGame_GetMainWindowAddress', 'CGame_IsActiveApp', 'CGame_IsMultiplayer', k=20) + \
    cc(_vm, 'CVideoMode_GetInitialized', 'CVideoMode_IsWindowedMode', 'CVideoMode_AddMode', 'CVideoMode_GetModeCount', 'CVideoMode_MaxModesAllowed', 'CVideoMode_GetCurrentMode', 'CVideoMode_D3D_GetName', k=30) + [case('CVideoMode_SetInitialized', _set, n=5), case('CVideoMode_GetMode', _get, n=100), case('CVideoMode_Common_Init', _init), case('CVideoMode_UpdateWindowPosition', _upd, n=40), case('CVideoMode_D3D_Init', _d3dinit, n=20), case('CVideoMode_D3D_RestoreVideo', _rest, n=5), case('CVideoMode_Common_Shutdown', _shut, n=20),
    case('LanguageMap_Get', _lget), case('LanguageMap_InsertHint', _lhint, n=300), case('LanguageMap_Insert', _lins), case('LanguageMap_InsertAt', _lat, n=300), case('VID_InitD3D', _vid, n=200), case('Sys_VID_FlipScreen', _flip, n=300)]
