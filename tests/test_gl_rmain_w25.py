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
