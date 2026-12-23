"""agent w25: gl_rmain.c (R_SetupGL, R_RenderScene, R_RenderView, entities, view model)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import qgl, rf, vec
PLANE = SCRATCH + 0x200
SETUPGL_QGL = ['glMatrixMode', 'glLoadIdentity', 'glViewport', 'glFrustum', 'glOrtho', 'glScalef', 'glCullFace', 'glGetFloatv',
               'glRotatef', 'glTranslatef', 'glEnable', 'glDisable']
def _setupgl(r, u):
    s = Stubs(u); qgl(s, u, SETUPGL_QGL)
    s.add(0x066CB0, ['eax', 'ebx']); s.add(0x094020)
    gw, gh = r.choice([(640, 480), (960, 544), (r.randrange(100, 1000), r.randrange(100, 800))])
    wr(u, 0x6CE3C8, 'i', gw); wr(u, 0x6CE274, 'i', gh); wr(u, 0x6CE528, 'ii', r.randrange(-5, 50), 0); wr(u, 0x6CE27C, 'i', r.randrange(-5, 50))
    vw, vh = r.randrange(1, gw + 2), r.randrange(1, gh + 2)
    wr(u, 0x6E7A20, '4i', r.choice([0, 0, 1, r.randrange(-3, gw)]), r.choice([0, 0, 1, r.randrange(-3, gh)]), vw, vh)
    wr(u, 0x6E7ACC, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x37758C + 0xC, 'f', r.choice([256.0, 128.0, 255.7]))
    wr(u, 0x3773E8 + 0xC, 'f', r.choice([0.0, 1.0, 2.0])); wr(u, 0x377668, 'f', r.choice([90.0, 0.5, rf(r, 10, 170)]))
    wr(u, 0x6E7AAC, 'i', r.choice([0, 0, 1])); wr(u, 0x371FF4 + 0xC, 'f', r.choice([0.0, 1.0]))
    wr(u, 0x638198, 'i', r.choice([0, 1])); wr(u, 0x78578C, 'i', r.choice([0, 1]))
    wr(u, 0x7492A0, '6f', *[rf(r) for _ in range(3)], rf(r, -8000, 8000), rf(r, -8000, 8000), r.choice([1.0, 0.5, rf(r, 0.1, 10)]))
    wr(u, 0x6A9538, 'f', r.choice([4096.0, 16000.0, rf(r, 100, 20000)]))
    wr(u, 0x6E7FA8, 'i', r.choice([0, 0, 1])); wr(u, 0x6E7AB0, 'I', PLANE); vec(u, PLANE, 0.0, 0.0, r.choice([0.0, 1.0, -0.5]))
    vec(u, 0x6E7A90, *[rf(r) for _ in range(3)]); vec(u, 0x6E7A9C, *[rf(r, -360, 360) for _ in range(3)])
    wr(u, 0x377438 + 0xC, 'f', r.choice([0.0, 1.0])); wr(u, 0x3775A0 + 0xC, 'f', r.choice([0.0, 1.0]))
    for a in (0x6E87E0, 0x6E7B60): wr(u, a, '16f', *[r.choice([0.0, 1.0, rf(r, -2, 2), rf(r, -5000, 5000)]) for _ in range(16)])
    return []
CASES = [
    dict(orig=0x04E030, new='R_SetupGL', args=_setupgl, out=[(0x6E7B20, 64, 'bytes'), (0x6CE3C8, 4, 'bytes'), (0x6CE274, 4, 'bytes'), logout(0x20)], n=1500),
]
from w3lib import TRAMP
PFAKE = SCRATCH + 0xA7000   # stubs reached through function pointers
def _scene_common(r, u, s):
    wr(u, 0x371FF4 + 0xC, 'f', r.choice([0.0, 0.0, 1.0])); wr(u, 0x638198, 'i', r.choice([0, 1])); wr(u, 0x78578C, 'i', r.choice([0, 1]))
    wr(u, 0x6E7AAC, 'i', r.choice([0, 0, 1]))
def _scene(r, u):
    s = Stubs(u); qgl(s, u, ['glClearColor', 'glClear', 'glDisable', 'glEnable', 'glBlendFunc', 'glPolygonMode'])
    for a in (0x04DC00, 0x04DAB0, 0x04E030, 0x052380, 0x0521B0, 0x04D0D0, 0x093980, 0x04B790, 0x0865D0): s.add(a)
    s.add(0x033C10, ['ecx']); s.add(0x1045B0, ['s0'], retn=4); s.add(0x093600, ['s0'])
    s.add(0x303900, ['s0'], retn=4); s.add(0x3042E0, ['ecx', 'edx'])
    s.add(PFAKE, []); s.add(PFAKE + 0x10, ['s0']); s.add(PFAKE + 0x20, ['s0'], retn=4)
    wr(u, 0x7D6CF8, 'I', r.choice([0, PFAKE])); wr(u, 0x3713FC, 'I', PFAKE + 0x10); wr(u, 0x5519AC, 'I', PFAKE + 0x20)
    _scene_common(r, u, s)
    wr(u, 0x37A030, 'ii', r.choice([1, 1, 1, 0]), r.choice([1, 1, 1, 2])); wr(u, 0x37721C + 0xC, 'f', r.choice([0.0, 1.0, 1.0, 0.5, 2.0]))
    wr(u, 0x377230 + 0xC, 'f', r.choice([0.0, 1.0, 2.0, 3.0, 1.9])); wr(u, 0x69DF9C, 'i', r.choice([0, 1])); wr(u, 0x74A268, 'i', r.choice([0, 2, 3]))
    wr(u, 0x551998, 'i', 7); wr(u, 0x7D6D4C, 'i', 7); wr(u, 0x3170F8, 'i', 7)
    wr(u, 0x377630, 'i', r.choice([0, 1])); wr(u, 0x37778C, 'i', r.choice([0, 1])); wr(u, 0x377790, 'i', 0x835E)
    wr(u, 0x3729B8, 'i', r.choice([0x835E, 0x835F])); wr(u, 0x372A24, 'i', 11); wr(u, 0x372A28, 'ii', 22, 33)
    return []
SCENEOUT = [(0x551998, 4, 'bytes'), (0x7D6D4C, 4, 'bytes'), (0x3170F8, 4, 'bytes'), (0x377630, 4, 'bytes'), (0x3729B8, 4, 'bytes'),
            (0x372A24, 12, 'bytes'), logout(0x40)]
def _view(r, u):
    s = Stubs(u); qgl(s, u, ['glFinish'])
    for a in (0x04E4C0, 0x04D650, 0x04EC60, 0x04D300, 0x04D860): s.add(a)
    s.add(0x0AC090, ['s0$']); s.add(0x1045B0, ['s0'], retn=4)
    s.add(0x040790, ['s0$', 's1', 's2', 's3', 's4'])
    k = s.n; t = TRAMP + 0x20 * k; times = [rf(r, 0, 1000)]
    def ft(uc, regs, esp):
        uc.mem_write(t + 0x18, struct.pack('<f', times[0])); times[0] += r.choice([0.0, 0.001, 0.0333, rf(r, 0, 1)])
    s.add(0x0AC240, [], st0=0.0, fn=ft)
    s.add(0x0C82E0, ['esi'], st0=r.choice([0.0, rf(r, 0, 100), rf(r, 0, 1e6)]))
    wr(u, 0x371184, 'f', r.choice([0.0, 1.0, 10.0, rf(r, 0, 100)]))
    wr(u, 0x377294 + 0xC, 'f', r.choice([0.0, 0.0, 0.0, 1.0])); wr(u, 0x3772D0 + 0xC, 'f', r.choice([0.0, 1.0]))
    wr(u, 0x6E872C, 'I', r.choice([0, 1, 1, 1])); wr(u, 0x778A68, 'I', r.choice([0, 1, 1, 1]))
    wr(u, 0x6E7AAC, 'i', r.choice([0, 0, 1])); wr(u, 0x6E8824, 'i', r.randrange(10000)); wr(u, 0x6E7AD0, 'i', r.randrange(10000))
    wr(u, 0x6E7FA8, 'i', 5); t0 = rf(r, 0, 1000); wr(u, 0x74A290, 'dd', t0, t0 - r.choice([0.0, 0.01, 0.1, -0.1, rf(r, 0, 1)]))
    return []
CASES += [
    dict(orig=0x04EC60, new='R_RenderScene', args=_scene, out=SCENEOUT, n=1500),
    dict(orig=0x04EF00, new='R_RenderView', args=_view, out=[(0x6E7FA8, 4, 'bytes'), (0x55182C, 4, 'bytes'), (0x6E8824, 4, 'bytes'), (0x6E7AD0, 4, 'bytes'), logout(0x20)], n=1500),
]
ENTS = SCRATCH + 0x10000    # cl_entity_t 0x74C each
CLENTS = SCRATCH + 0x20000  # cl_entities[] (8 of them, for the sprite attachments)
MODELS = SCRATCH + 0x800    # model_t heads (type at +0x44), 0x50 apart
HIST = SCRATCH + 0x300      # r_currententity at each call (stub fn)
def histfn(uc, regs, esp):
    n = struct.unpack('<I', uc.mem_read(HIST, 4))[0]
    if n < 60: uc.mem_write(HIST + 4 + 4 * n, bytes(uc.mem_read(0x6E7FA4, 4)))
    uc.mem_write(HIST, struct.pack('<I', n + 1))
def visedicts(r, u, n):
    u.mem_write(HIST, b'\0' * 0x100)
    for k in range(4): wr(u, MODELS + 0x50 * k + 0x44, 'i', k)
    idx = r.sample(range(1, 40), n)
    for i in range(n):
        e = ENTS + 0x74C * i
        u.mem_write(e, bytes(r.randrange(256) for _ in range(0x74C)))
        wr(u, e, 'ii', idx[i], r.choice([0, 0, 1]))
        wr(u, e + 0x226, 'i', r.choice([0, 0, 0, 0, 2, 5]))
        wr(u, e + 0x70C, 'I', MODELS + 0x50 * r.choice([0, 1, 1, 2, 3, 3]))
        wr(u, e + 0x206, 'B', r.choice([0, 12, 12, 5]))
        wr(u, e + 0x214, 'h', r.choice(idx + [0, 99]))
        wr(u, e + 0x236, 'i', r.choice([0, 0, 1, 2, 3, 4])); wr(u, e + 0x210, 'h', r.randrange(8))
        wr(u, 0x785BC0 + 4 * i, 'I', e)
    wr(u, 0x749D20, 'i', n)
    u.mem_write(CLENTS, bytes(r.randrange(256) for _ in range(0x74C * 8))); wr(u, 0x551890, 'I', CLENTS)
def _entlist(r, u):
    s = Stubs(u)
    s.add(0x093340, ['edi'], fn=histfn); s.add(0x051900, ['s0'], fn=histfn); s.add(0x04C570, ['s0', 'f:'], fn=histfn)
    s.add(PFAKE, ['s0'], fn=histfn); s.add(PFAKE + 0x10, ['s0', 's1'], fn=histfn)
    wr(u, PFAKE + 0x100, 'III', 1, PFAKE, PFAKE + 0x10); wr(u, 0x378C90, 'I', PFAKE + 0x100)
    wr(u, 0x3772A8 + 0xC, 'f', r.choice([1.0, 1.0, 1.0, 0.0]))
    visedicts(r, u, r.randrange(0, 12))
    wr(u, 0x74A060, 'i', r.randrange(1000)); wr(u, 0x371CF0, 'i', r.choice([16, 64, 30]))
    wr(u, 0x69DFA0, 'f', 0.5)
    return []
CASES += [
    dict(orig=0x04D0D0, new='R_DrawEntitiesOnList', args=_entlist, out=[(HIST, 0x100, 'bytes'), (0x69DFA0, 4, 'bytes'), (0x6E8770, 12, 'bytes'), (0x6E7FA4, 4, 'bytes'), logout(0x40)], n=1500),
]
VIEWENT = 0x778A78
def lpfn(r):
    def f(uc, regs, esp):
        uc.mem_write(regs['esi'], struct.pack('<4I', *[r.choice([0, 10, 255, r.randrange(256)]) for _ in range(3)], 77))
        return regs['esi']
    return f
def _viewmodel(r, u):
    s = Stubs(u); qgl(s, u, ['glDepthRange', 'glTexEnvf'])
    s.add(0x04BF10, ['eax'], fn=lpfn(r)); s.add(0x04E4C0, fn=histfn); s.add(0x051900, ['s0'], fn=histfn); s.add(0x04CBD0, ['s0'], fn=histfn)
    s.add(PFAKE, ['s0'], fn=histfn); s.add(PFAKE + 0x10, [], eax=r.choice([0, 1]))
    wr(u, PFAKE + 0x100, 'III', 1, PFAKE, PFAKE); wr(u, 0x378C90, 'I', PFAKE + 0x100)
    u.mem_write(HIST, b'\0' * 0x100)
    for k in range(4): wr(u, MODELS + 0x50 * k + 0x44, 'i', k)
    wr(u, 0x7D6CDC, 'I', r.choice([0, 0, PFAKE + 0x10]))
    def cv(a, *v): wr(u, a + 0xC, 'f', r.choice(v))
    cv(0x3772BC, 1.0, 1.0, 1.0, 0.0); cv(0x3718D8, 0.0, 0.0, 0.0, 1.0); cv(0x3772A8, 1.0, 1.0, 1.0, 0.0)
    wr(u, 0x6E7ACC, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x74A068, 'i', r.choice([100, 100, 1, 0, -5]))
    wr(u, VIEWENT + 0x70C, 'I', r.choice([0] + [MODELS + 0x50 * k for k in (0, 1, 2, 2, 2, 3, 3)]))
    wr(u, 0x778A5C, 'i', r.choice([1, 16])); wr(u, 0x778A64, 'i', r.choice([1, 1, 2, 17]))
    wr(u, 0x6CE1F8, 'f', r.choice([0.0, 0.5, rf(r, 0, 1)])); wr(u, 0x6CE200, 'f', r.choice([1.0, 0.5, rf(r, 0, 1)]))
    vec(u, VIEWENT + 0x6C0, *[rf(r, -500, 500) for _ in range(3)])
    for i in range(32):
        a = 0x780DE0 + 0x28 * i
        vec(u, a, *[rf(r, -600, 600) for _ in range(3)]); wr(u, a + 12, 'f', r.choice([0.0, rf(r, 0, 400), rf(r, 0, 2000)]))
        wr(u, a + 0x14, 'f', r.choice([0.0, 100.0, 99.0, 101.0]))
    wr(u, 0x74A290, 'd', 100.0)
    wr(u, 0x7791E0, 'f', r.choice([0.0, 50.0])); wr(u, 0x7791E4, 'B', r.randrange(256)); wr(u, 0x771224, 'i', r.randrange(17))
    for i in range(17): wr(u, 0x7791F0 + 0x24C * i + 0x170, 'II', r.randrange(1 << 32), r.randrange(1 << 32))
    for o in (0x203, 0x20E, 0x21E, 0x22E, 0x232): wr(u, VIEWENT + o, 'I', 0x55555555)
    wr(u, 0x6E7B00, 'ii', 3, 4); wr(u, 0x74A278, 'i', 5); wr(u, 0x6E7B14, 'I', 0)
    return []
VMOUT = [(HIST, 0x100, 'bytes'), (0x6E7FA4, 4, 'bytes'), (0x74A278, 4, 'bytes'), (0x6E7B00, 8, 'bytes'), (0x7791E0, 4, 'bytes'),
         (VIEWENT + 0x1FE, 0x40, 'bytes'), logout(0x20)]
CASES += [dict(orig=0x04D300, new='R_DrawViewModel', args=_viewmodel, out=VMOUT, n=2000)]
def _predvm(r, u):
    _viewmodel(r, u)
    wr(u, VIEWENT, 'i', r.randrange(8))
    return []
CASES += [dict(orig=0x04D650, new='R_PreDrawViewModel', args=_predvm, out=VMOUT + [(VIEWENT + 0x6D8, 0x30, 'bytes')], n=1000)]
PB_QGL = ['glDisable', 'glEnable', 'glColor4f', 'glBlendFunc', 'glViewport', 'glMatrixMode', 'glPushMatrix', 'glLoadIdentity', 'glOrtho',
          'glColor4ubv', 'glBegin', 'glTexCoord2f', 'glVertex2f', 'glEnd', 'glPopMatrix']
def _polyblend(r, u):
    s = Stubs(u); qgl(s, u, PB_QGL)
    s.add(0x0B6630, eax=r.choice([0, 255, 1, r.randrange(256)])); s.add(0x046900, ['ecx'])
    wr(u, 0x37A5B4, 'i', r.randrange(100)); wr(u, 0x74A254, '4Bi', *[r.randrange(256) for _ in range(4)], r.choice([0, 1, 2, 3, 6]))
    wr(u, 0x6CE3C8, 'i', r.choice([640, 960])); wr(u, 0x6CE274, 'i', r.choice([480, 544])); wr(u, 0x6CE528, 'i', r.randrange(10)); wr(u, 0x6CE27C, 'i', r.randrange(10))
    return []
CASES += [dict(orig=0x04D860, new='R_PolyBlend', args=_polyblend, out=[logout(0x30)], n=500)]
import os
if os.environ.get('W25ONLY'): CASES = [c for c in CASES if c['new'] in os.environ['W25ONLY'].split(',')]
