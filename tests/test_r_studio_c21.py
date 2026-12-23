"""r_studio_c2.c: drawing studio models with OpenGL"""
from d3dc22 import *
from stud21lib import *
import stud21lib as sl
HDR, SUB, NL = 0x4C12D8, 0x4A0298, 0x6A3844
def cur(e): a = sl.ent(e); e.wu(ENT, a); return a
def _dyn(e):
    a = cur(e); t = e.r.uniform(1, 90); D(e, 0x74A290, t); o = e.rv(a + 0x6C0, 3); near = e.r.choice([5, 60, 400])
    for i in range(1024): e.wi(0x5E5340 + 4 * i, i * 3 + 1)
    for i in range(64):
        if e.r.random() < e.r.choice([.05, .2]): p = 0x7874E0 + 0x28 * i; e.f(p, *[x + e.r.uniform(-near, near) for x in o], e.r.choice([0.0, 16.0, 100.0, 1.0, -4.0])); e.b(p + 0x10, *[e.r.randrange(256) for _ in range(3)]); e.f(p + 0x14, e.r.choice([t + 1, t + 1, t + 1, t - 1])); e.wi(p + 0x20, e.r.choice([0, 1, 2, 0x1001, 0x4001, 0x3002]))
    return [a, 0]
def _look(e):
    variadic(e, 'Con_Printf'); e.stub('S_Play2D'); e.stub('S_FindName', 0x7890); e.wi(0x5526B4, B(e, .8)); cvarf(e, 0x37B0F4, e.r.choice([0.0, 0.0, 1.0])); W = ['a.wav', 'weapons/clipout1.wav', 'weapons/clipin1.wav']
    for i in e.r.sample(range(512), 5): e.wu(0x772A2C + 4 * i, e.cstr(e.r.choice(W + ['a.wa', 'b.wav'])))
    return [e.cstr(e.r.choice(W))]
def rf(e, a, n, k): e.f(a, *[e.r.uniform(-k, k) for _ in range(n)])
def mats(e, a): rf(e, a, 12 * 32, 3)
def _att(e):
    cur(e); variadic(e, 'Sys_Error'); n = e.r.choice([0, 1, 2, 4, 4, 5]); h = e.alloc(0x100 + 0x58 * 6); e.wi(h + 0xD4, n, 0x100); e.wu(HDR, h); mats(e, 0x6A0820)
    for i in range(n): e.wi(h + 0x100 + 0x58 * i + 0x24, e.r.randrange(32)); e.f(h + 0x100 + 0x58 * i + 0x28, *org(e, 20))
    return []
def _ev(e):
    a = cur(e); t = e.r.uniform(1, 90); D(e, 0x74A290, t, t - e.r.choice([0, .01, .1])); D(e, 0x6CE0E0, e.r.choice([.016, .1, .5])); ns = 4; h = e.alloc(0x100 + 0xB0 * ns + 0x4C * 8); e.wu(HDR, h); e.wi(h + 0xA8, 0x100); fr = e.r.uniform(0, 30); e.stub('R_StudioEstimateFrame', fr)
    for i in range(ns): q = h + 0x100 + 0xB0 * i; e.f(q + 0x20, e.r.choice([10.0, 30.0])); e.wi(q + 0x24, B(e)); e.wi(q + 0x30, e.r.choice([0, 1, 5, 8]), 0x100 + 0xB0 * ns)
    for i in range(8): e.wi(h + 0x100 + 0xB0 * ns + 0x4C * i, max(0, int(fr) - e.r.choice([-1, 0, 0, 1, 1, 3, int(fr)])), e.r.choice([5001, 5004, 5000, 4999, 1004]))
    if B(e): e.f(a + 0x68C, *e.rv(a + CUR + 0x30, 1))
    e.stub('CL_AllocElight', e.alloc(0x28)); e.wu(0x7D6D00, e.fn('HUD_StudioEvent', 'v', 'pp', cb=lambda e, a: e.log.append(('cs', [('i', e.ru(0x7D6D4C))]))) * B(e, .9)); return []
def _rm(e):
    a = cur(e); view(e); e.stub('R_StudioRenderFinal', 0, lambda e, a: e.log.append(('st', [('i', e.ru(0x69DFC4)), ('i', e.ru(e.ru(ENT) + CUR + 0x2C))]))); e.stub('tri_SpriteTexture', 1); e.wu(0x748704, 0x7770); return []
def _final(e):
    a = cur(e); sl.gl(e); cvars(e); h = e.alloc(0x1000); np = e.r.randrange(4); e.wu(HDR, h); e.wi(h + 0xCC, np, 0x100); e.wi(0x69DFC4, e.r.choice([0, 0, 2])); e.f(0x69DFA0, e.r.random()); e.wi(0x551990, B(e, .3)); e.wi(0x378AC4, B(e)); e.wi(a + 4, B(e))
    for i in range(np): e.wi(h + 0x100 + 0x4C * i + 0x40, e.r.randrange(1, 4), e.r.randrange(1, 4), 0x400 + 0x200 * i)
    log = lambda e, a: e.log.append(('st', [('i', e.ru(SUB)), ('i', e.ru(0x4D2F60))]))
    for n in ('R_StudioDrawHulls', 'R_StudioDrawBones', 'R_StudioDrawPoints'): e.stub(n, 0, log)
    e.stub('tri_GL_RenderMode'); return []
def mdl(e, nv=None, nmesh=None):
    """header with textures and one submodel: vertices, normals, meshes with strips and fans"""
    h = e.alloc(0x8000); e.wu(HDR, h); nv = nv or e.r.randrange(1, 20); nn = e.r.randrange(1, 20); nm = nmesh or e.r.randrange(1, 4); nt = 4; e.wu(SUB, h + 0x100); e.wi(h + 0xB4, nt, 0x200); e.wi(h + 0xC0, 4, 2, 0x400); fl = e.r.choice([[0], [0, 1, 2, 0x40, 0x42, 3]])
    for i in range(nt): e.wi(h + 0x200 + 0x50 * i + 0x40, e.r.choice(fl), e.r.choice([64, 128, 100]), e.r.choice([64, 256, 33]), e.r.choice([5, 0x10007, 0x30009]))
    e.h(h + 0x400, *[e.r.randrange(nt) for _ in range(8)]); p = 0x500; e.wi(h + 0x100 + 0x50, nv, p); e.b(h + p, *[e.r.randrange(32) for _ in range(nv)]); p += 0x20; e.wi(h + 0x100 + 0x58, p); rf(e, h + p, 3 * nv, 40); p += 0x200
    e.wi(h + 0x100 + 0x5C, nn, p, p + 0x20); e.b(h + p, *[e.r.randrange(32) for _ in range(nn)]); p += 0x20
    for i in range(nn): v = [e.r.gauss(0, 1) for _ in range(3)]; k = sum(x * x for x in v) ** .5; e.f(h + p + 12 * i, *[x / k for x in v])
    p += 0x200; e.wi(h + 0x100 + 0x48, nm, p); c = p + 0x14 * nm; left = nn; e.nv, e.nn = nv, nn
    for i in range(nm):
        k = left if i == nm - 1 else e.r.randrange(left + 1); left -= k; e.wi(h + p + 0x14 * i, 10 + i, c, e.r.randrange(4), k, 0); c = cmds(e, h + c) - h
    mats(e, 0x6A61E0); mats(e, 0x6A0820); return h
def cmds(e, a):
    for _ in range(e.r.randrange(0, 4)):
        n = e.r.randrange(1, 7); e.h(a, n * e.r.choice([1, -1])); a += 2
        for i in range(n): e.h(a, e.r.randrange(e.nv), e.r.randrange(e.nn), e.r.randrange(-3, 256), e.r.randrange(256)); a += 8
    e.h(a, 0); return a + 4
def light(e):
    e.f(0x6A384C, e.r.uniform(0, 128)); e.f(0x69DFC0, e.r.uniform(0, 192)); rf(e, 0x6E7AE0, 3, 1); rf(e, 0x6A5B80, 96, 1); e.wi(0x6A3890, *[e.r.randrange(0xC080) for _ in range(3)]); e.f(0x37A11C, e.r.choice([1.5, 1.4953241, 1.0, .9, .5])); e.wi(0x49F690, B(e, .2)); e.wi(0x4C12DC, e.r.randrange(256))
    e.w(0x5E4340, struct.pack('<1024i', *[int(1023 * (i / 1023) ** .7) for i in range(1024)])); e.w(0x5E3320, struct.pack('<1024i', *[int(1023 * (i / 1023) ** .5) for i in range(1024)])); e.w(0x5E5340, struct.pack('<1024i', *[int(1023 * (i / 1023) ** 2) for i in range(1024)])); cvarf(e, 0x3772E4, e.r.choice([0, 0, 0, 1, 2]))
def aux(e): a = e.alloc(0x400); e.wu(0x6A3884, a); rf(e, a, 96, 99)
def _tv(e): mdl(e); aux(e); return []
def _ls(e): mdl(e); e.stub('R_LightStrength'); return []
def norms(e): e.stub('R_StudioChrome'); h = mdl(e); light(e); return h, e.alloc(0x100), e.alloc(0x200), h + e.ru(h + 0x164), h + e.ru(h + 0x160)
def _cn(e): h, lv, ch, n, b = norms(e); return [lv, e.r.randrange(4), e.r.choice([0, e.nn, e.nn]), ch, n, b]
def _ln(e): h, lv, ch, n, b = norms(e); return [e.r.randrange(4), lv, e.r.choice([0, e.nn, e.nn, e.nn]), ch, n, b]
def _lm(e): h, lv, ch, n, b = norms(e); cur(e); e.wi(0x69DFC4, e.r.choice([0, 0, 0, 2])); e.stub('R_StudioLightNormals'); e.stub('R_StudioChromeNormals'); return [h, lv, h + 0x400, n, b]
def chr_(e): e.wi(0x4A02A0, *[e.r.randrange(1024) for _ in range(64)])
def _sh(e): sl.gl(e); h = mdl(e); aux(e); chr_(e); e.wi(0x4CAF58, *[e.r.randrange(e.nn) for _ in range(e.nv)]); return [h + e.ru(h + e.ru(h + 0x14C) + 4), 1 / 65536., 1 / 131072.]
def lp(e):
    n = e.r.choice([0, 0, 1, 2, 3, 3]); e.wi(NL, n); k = e.r.choice([10, 50, 300]); e.f(0x6A0800, *[e.r.uniform(1, 40) ** 2 for _ in range(3)]); e.wi(0x6A3860, *[e.r.randrange(1024) for _ in range(9)])
    for i in range(e.nv):
        for j in range(3): e.f(0x4A4ED0 + 0x30 * i + 16 * j, *([0.0] * 3 if e.r.random() < .05 else org(e, k)), e.r.choice([0.0, 0.0, 0.0, .5]))
    a = e.alloc(4 * e.nn); e.wu(0x4BCED0, a); e.wu(a, *[e.r.randrange(1 << 24) for _ in range(e.nn)])
def push(e):
    d3d(e); sl.gl(e); put = e.alloc(0x2000); room = e.r.choice([0x2000, 0x2000, 0, 100, 0x300, -0x200]); e.wi(DEV, put, put + room); e.wi(SEG, e.r.choice([0x8000, 0x40])); e.stub('D3D_MakeRequestedSpace', lambda a: e.alloc(0x2000)); e.stub('D3D_SetStateVB')
def _dm(e): push(e); h = mdl(e); light(e); lp(e); return [h + e.ru(h + e.ru(h + 0x14C) + 4), 1 / 64., 1 / 128., B(e, .4), h + e.ru(h + 0x164)]
def _dc(e): r = _dm(e); aux(e); chr_(e); return [r[0], r[1] / 1024, r[2] / 1024, r[4]]
def _dms(e):
    sl.gl(e); h = mdl(e); light(e); a = cur(e); cvarf(e, 0x372948, e.r.choice([0, 0, 1])); e.wi(0x741F30, 77); e.wi(0x778A78, e.r.choice([1, 1, 2])); r = e.alloc(20); e.f(r + 12, e.r.choice([0.0, 0.0, 1.0])); e.wu(0x551ED8, r * B(e, .9)); e.wi(0x69DFC4, e.r.choice([0, 0, 0, 2])); e.wu(0x748728, 0x7771)
    for n in ('R_StudioDrawShell', 'R_StudioDrawChromeMesh', 'R_StudioDrawMesh', 'GL_SelectPalette', 'tri_SpriteTexture'): e.stub(n)
    return [h, h + 0x400]
def _dp(e):
    h = mdl(e); a = cur(e); e.f(0x69DFA0, e.r.choice([0.0, 1.0, e.r.random()])); e.wu(0x6A3884, 0x7760); e.wu(0x4BCED0, 0x7780); e.wu(0x4D2F64, 0x7790); e.stub('R_LoadTextures', h)
    for n in ('BuildNormalIndexTable', 'BuildGlowShellVerts', 'R_StudioTransformVerts', 'R_StudioLightStrengths', 'R_StudioLightMeshes', 'R_StudioDrawMeshes'): e.stub(n)
    return []
CASES = [case('R_StudioDynamicLight', _dyn, n=600), case('CL_LookupSound', _look), case('R_StudioCalcAttachments', _att), case('R_StudioClientEvents', _ev, n=500), case('R_StudioRenderModel', _rm, n=40), case('R_StudioRenderFinal', _final, n=300),
    case('R_StudioTransformVerts', _tv, n=100), case('R_StudioLightStrengths', _ls, n=40), case('R_StudioChromeNormals', _cn, n=100), case('R_StudioLightNormals', _ln, n=400), case('R_StudioLightMeshes', _lm), case('R_StudioDrawShell', _sh, n=100),
    case('R_StudioDrawChromeMesh', _dc, n=300), case('R_StudioDrawMesh', _dm, n=300), case('R_StudioDrawMeshes', _dms, n=300), case('R_StudioDrawPoints', _dp, n=100)]
