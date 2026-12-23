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
