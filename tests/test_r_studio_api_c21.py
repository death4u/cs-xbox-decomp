"""r_studio_api_c2.c: the studio interface of the engine, latched state, bounds"""
from stud21lib import *
def cur(e, z=0): a = ent(e); e.wu(ENT, a * (0 if z and B(e, .1) else 1)); return a
def _pts(e): cvars(e); a = cur(e, 1); e.wi(a + 4, B(e)); e.wi(0x551990, B(e, .8)); e.stub('R_StudioDrawPoints'); return []
def rent(e):
    a = ent(e); e.randomize(a + 0x103 + 0x40, 30, -9, 9); s = e.r.randrange(4); e.b(a + 0x103 + 5, s); e.b(a + CUR + 5, e.r.choice([s, s, 3])); e.w(a + 0x103 + 0x5C, bytes(e.r.randrange(256) for _ in range(12))); e.w(a + CUR + 0x5C, bytes(e.r.randrange(256) for _ in range(12)))
    D(e, 0x74A280, e.r.uniform(0, 1000)); return a
def _upd(e): return [rent(e)]
def _reset(e): e.stub('CL_StudioEstimateFrame', e.r.uniform(0, 30)); return [rent(e), B(e)]
def f3(e, k=9): a = e.alloc(12); e.f(a, *[e.r.choice([-1.0, 0.0, 2.0, e.r.uniform(-k, k)]) for _ in range(3)]); return a
def cnt(e, c=(0, 0, 1, 5)): a = e.alloc(4); e.wi(a, e.r.choice(c)); return a
def _bv(e): return [f3(e), f3(e), cnt(e), f3(e)]
def _acc(e): return [f3(e), f3(e), cnt(e), f3(e), f3(e), cnt(e, (0, -1, 1, 4))]
def smodel(e, buf=None):
    """a studio header with body parts, their models behind them, bones, sequences"""
    np, nb, ns = e.r.randrange(0, 4), e.r.randrange(0, 4), e.r.randrange(0, 4); h = buf or e.alloc(0x4000); p = 0x100; nm = [e.r.randrange(1, 4) for _ in range(np)]; m = p + 0x4C * np; v = m + 0x70 * sum(nm)
    e.wi(h, 0x54534449); e.wi(h + 0xCC, np, p)
    for i in range(np): e.wi(h + p + 0x4C * i + 0x40, nm[i])
    for i in range(sum(nm)): n = e.r.randrange(0, 6); e.wi(h + m + 0x70 * i + 0x50, n); e.wi(h + m + 0x70 * i + 0x58, v); e.randomize(h + v, 3 * n, -50, 50); v += 12 * n
    e.wi(h + 0x8C, nb, v); e.randomize(h + v, 0x1C * nb, -9, 9); v += 0x70 * nb; e.wi(h + 0xA4, ns, v); s = v; v += 0xB0 * ns
    for i in range(ns): e.wi(h + s + 0xB0 * i + 0x38, e.r.randrange(0, 5)); e.wi(h + s + 0xB0 * i + 0x7C, v)
    for i in range(nb): e.wi(h + e.ru(h + 0x90) + 0x70 * i + 0x24, *[-1] * 6)
    return h
def bonepos(e): e.stub('StudioCalcBonePosition', 0, lambda e, a: e.u.mem_write(a[5], struct.pack('<3f', *[e.rs.uniform(-90, 90) for _ in range(3)])))
def _cb(e): bonepos(e); return [smodel(e), f3(e), f3(e)]
def _gsb(e):
    bonepos(e); f = e.vtable('IFileSystem'); e.wu(0x438C28, f); x = e.alloc(4); xv = e.alloc(0x40); e.wu(x, xv); e.wu(0x438C2C, x); e.wu(xv + 0x24, e.fn('XboxFS_ReleaseFile', 'v', 'p', 'r')); vt = e.alloc(0x100); o = e.ru(f); e.w(vt, e.rd(o, 0x100 if False else 0xC0)); e.wu(f, vt)
    good = B(e, .8); h = smodel(e); e.wi(h, 0x54534449 if good else 7); size = 0x1000; data = e.rd(h, size); cached = B(e)
    for k, (n, r, t, val, cb) in {11: ('Open', 'p', 'pssp', [e.r.choice([0, 0x51, 0x51, 0x51, 0x51]), e.r.choice([0, 0x52, 0x52, 0x52])], None), 12: ('Close', 'v', 'pi', 0, None), 15: ('Size', 'i', 'pi', size, None),
        21: ('Read', 'i', 'pqii', size, lambda e, a: e.u.mem_write(a[1], data)), 25: ('GetReadBuffer', 'p', 'pioi', h * cached, None), 26: ('ReleaseReadBuffer', 'v', 'pip', 0, None)}.items(): e.wu(vt + 4 * k, e.fn(n, r, t.replace('q', 'p')[1:], 't', val, (lambda c: (lambda e, a: c(e, a)) if c else None)(cb)))
    hunk, ln = e.r.choice([5, 5, 0, 1, 2, 3, 4, 4, 6]), e.alloc(4) * B(e, .3)
    e.wu(0x3785FC, e.fn('LoadFileHook', 'v', 'ooo', cb=lambda e, a: (e.u.mem_write(a[1], struct.pack('<I', hunk)), e.u.mem_write(a[2], struct.pack('<I', ln))))); heap(e, 0.1)
    for n in ('Hunk_Alloc', 'Hunk_TempAlloc', 'Z_Malloc'): e.stub(n, lambda a: e.alloc(a[0]))
    e.stub('Cache_Alloc', lambda a: e.alloc(a[1])); e.wu(0x748520, e.alloc(size + 8)); e.wi(0x74852C, size + e.r.choice([0, 1, 2]))
    variadic(e, 'Sys_Error'); e.stub('COM_FreeFile'); return [e.cstr(e.r.choice(['models/player.mdl', 'models/a.mdl', 'models/w.mdl', 'sprites/x.spr', 'models/b.spr'])), e.alloc(12), e.alloc(12)]
def _mbi(e): e.stub('CL_GetModelByIndex', 0x1234560); return [e.r.randrange(500)]
def _cur(e): cur(e); return []
def _idx(e): e.wi(0x778A5C, 5); e.wi(0x74A064, e.r.randrange(8)); return [e.r.randrange(-2, 8)]
def _times(e): D(e, 0x74A290, e.r.random(), e.r.random()); e.wi(0x6E7FA0, 77); return [e.alloc(4), e.alloc(8), e.alloc(8)]
def _setup(e): e.stub('R_StudioSetupModel'); return [e.r.randrange(4), e.alloc(4), e.alloc(4)]
def _i(e): return [e.r.randrange(1, 1000)]
def _gl(e): gl(e); cvars(e); e.f(0x69DFA0, e.r.random()); e.wi(0x4C9550, e.r.randrange(3)); return []
def _rm(e): _gl(e); return [e.r.randrange(6)]
def _view(e): view(e); return []
def _vi(e): view(e); return [e.alloc(12) for _ in range(4)]
def _pm(e):
    cvars(e); cur(e); i = e.r.randrange(4); n = e.r.choice(['', 'gign', 'leet', 'x' * 63]); S(e, 0x7791F0 + 0x24C * i + 0x130, n, 64); S(e, 0x6A38A0 + 0x20C * i, e.r.choice([n, n, 'gign', 'le', ''])); e.wu(0x6A3AA8 + 0x20C * i, e.r.choice([0x5550, e.ru(e.ru(ENT) + 0x70C)]))
    e.wi(0x778A5C, e.r.choice([1, 8])); e.wi(0x5EF7C0, B(e)); e.wi(0x636CE8, e.r.choice([1, 8])); e.stub('Mod_FindName', 0x7770); e.stub('Mod_LoadModel', e.r.choice([0, 0x7780, 0x7780])); return [i]
def _0(e): e.wu(0x748704, 0x4440); e.wi(0x69DFC4, 6); return []
def _2(e): return [e.alloc(4), e.alloc(4)]
def _ii(e): return [5, 6]
def _amt(e): cur(e); e.stub('CL_FxBlend', e.r.randrange(256)); return [e.r.randrange(256)]
def _hw(e): e.wi(0x551D60, e.r.choice([0, 1, 5])); return []
def _cv(e): e.stub('Cvar_FindVar', 0x8880); return [e.cstr('cl_himodels')]
def _mfn(e): e.stub('Mod_FindName', 0x7770); e.stub('Mod_LoadModel', 0x7780); return [e.cstr('models/x.mdl'), B(e)]
A = 'studioapi_'
CASES = [case(A + 'StudioDrawPoints', _pts), case('R_UpdateLatchedVars', _upd), case('R_ResetLatched', _reset), case('R_StudioBoundVertex', _bv, n=300), case('R_StudioAccumulateBoundVerts', _acc, n=300), case('R_StudioComputeBounds', _cb, n=200),
    case('R_GetStudioBounds', _gsb, n=300), case(A + 'GetModelByIndex', _mbi, n=5), case(A + 'GetCurrentEntity', _cur, n=5), case(A + 'PlayerInfo', _idx, n=40), case(A + 'GetPlayerState', _idx, n=60), case(A + 'GetViewEntity', _0, n=2),
    case(A + 'GetTimes', _times, n=9), case(A + 'StudioSetupModel', _setup, n=9), case(A + 'StudioSetCullState', _i, n=4), case(A + 'SetupRenderer', _rm, n=40), case(A + 'RestoreRenderer', _gl, n=40), case(A + 'SetChromeOrigin', _view, n=9),
    case('R_SetupPlayerModel', _pm, n=400), case(A + 'StudioGetBoneTransform', _0, n=2), case(A + 'StudioGetLightTransform', _0, n=2), case(A + 'StudioGetRotationMatrix', _0, n=2), case(A + 'GetViewInfo', _vi, n=9), case(A + 'GetCvar', _cv, n=2),
    case(A + 'GetChromeSprite', _0, n=2), case(A + 'GetModelCounters', _2, n=2), case(A + 'GetAliasScale', _2, n=2), case(A + 'SetRemapColors', _ii, n=2), case(A + 'StudioSetRenderamt', _amt, n=100), case(A + 'GetForceFaceFlags', _0, n=2),
    case(A + 'SetForceFaceFlags', _i, n=4), case(A + 'StudioSetHeader', _i, n=4), case(A + 'SetRenderModel', _i, n=4), case(A + 'IsHardware', _hw, n=20), case('GL_StudioSetRenderMode', _rm, n=60), case('Mod_ForName', _mfn, n=6)]
