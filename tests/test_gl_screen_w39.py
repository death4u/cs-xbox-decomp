"""agent w39: SCR_UpdateScreen, the connect message, GL_BeginRendering (gl_screen.c, gl_vidnt.c)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, fake
from w22env import rf, qgl
S1 = SCRATCH + 0x100

def _upd(r, u):
    s = Stubs(u)
    for a in (0x0B5960, 0x0B5A00, 0x055850, 0x0C21D0, 0x058F70, 0x059060, 0x055D40, 0x0C5E70, 0x055790, 0x040B20, 0x0CD7D0,
              0x06E4B0, 0x06EB60, 0x056180, 0x0C2210):
        s.add(a, [])
    s.add(0x0B55E0, ['s0']); s.add(0x056A10, ['esi', 'edx', 'ecx', 's0']); s.add(0x0F1270, ['eax']); s.add(0x0F4400, ['ecx'])
    s.add(0x046900, ['ecx']); s.add(0x040790, ['s0$']); s.add(0x0AC240, [], st0=rf(r, 0, 1000))
    s.add(0x1A7480, [], eax=r.choice([0, 1, 1]))
    s.add(fake(1), []); s.add(fake(2), []); s.add(fake(3), [])
    wr(u, 0x5EF674, 'I', fake(1))
    wr(u, 0x43EB54, 'II', r.choice([0, fake(2)]), r.choice([0, fake(3)]))
    wr(u, 0x551FC8, 'i', r.choice([0, 0, 0, 0, 1])); wr(u, 0x6CE234, 'i', r.choice([0, 0, 0, 0, 1]))
    wr(u, 0x551D58, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x6CE290, 'i', 7)
    wr(u, 0x6CE278, 'i', r.choice([0, 0, 1])); t = rf(r, 0, 1000); wr(u, 0x6CE2F0, 'f', t)
    wr(u, 0x6CE040, 'd', t + r.choice([0.0, 30.0, 60.0, 61.0, 1000.0]))
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 3, 5, 5])); wr(u, 0x6CE40C, 'i', r.choice([0, 1, 1, 1])); wr(u, 0x551904, 'i', r.choice([0, 1, 1, 1]))
    wr(u, 0x6CE2CC, 'i', r.choice([0, 1])); wr(u, 0x6CE288, 'i', r.choice([0, 0, 1])); wr(u, 0x74A27C, 'i', r.choice([0, 1, 2, 3, 4]))
    wr(u, 0x551DF0, 'i', r.choice([0, 1])); wr(u, 0x551CBC, 'i', r.choice([0, 1]))
    tex = SCRATCH + 0x200; wr(u, tex + 0x18, 'i', r.randrange(1000)); wr(u, 0x6E7FC0, 'I', tex)
    return [r.choice([0, 1])]
CASES = [dict(orig=0x055E10, new='SCR_UpdateScreen', args=_upd,
              out=[(0x551D58, 4, 'bytes'), (0x6CE290, 4, 'bytes'), (0x6CE278, 4, 'bytes'), (0x551CC0, 4, 'bytes'), logout(0x20)], n=1500)]

QB = ['glDisable', 'glEnable', 'glTexEnvf', 'glBlendFunc', 'glAlphaFunc', 'glColor4f', 'glBegin', 'glVertex2f', 'glEnd', 'glColor3f', 'glViewport']
def _box(r, u):
    s = Stubs(u); qgl(s, u, QB)
    wr(u, S1, '4i', r.randrange(-100, 700), r.randrange(-100, 500), r.randrange(0, 700), r.randrange(0, 500))
    u.mem_write(S1 + 0x20, bytes(r.randrange(256) for _ in range(4)))
    return [S1, S1 + 0x20]
CASES += [dict(orig=0x055FF0, new='Draw_FillBox', args=_box, orig_regs={'esi': 0, 'eax': 1}, out=[logout(0x18)], n=200)]

MSGS = [b'0\0', b'0\0', b'Connecting to server\0', b'\0', b'abc\0', b'Retrying 3 of 4\0']
def _conn(r, u):
    s = Stubs(u)
    L = [r.choice([-5, 0, 50, 300, 700]) for _ in range(256)]
    s.add(0x0469C0, ['edx$'], fn=lambda uc, regs, esp: L[uc.mem_read(regs['edx'], 1)[0]])
    s.add(0x055FF0, ['esi*16', 'eax*3'])
    s.add(0x047060, ['s0', 's1', 's2$'])
    for i, a in enumerate((0x3776E4, 0x3776F8, 0x37770C)):
        p = SCRATCH + 0x300 + 0x40 * i; u.mem_write(p, r.choice(MSGS)); wr(u, a + 4, 'I', p)
    wr(u, 0x6CE260, '4i', r.randrange(-10, 50), r.randrange(-10, 50), r.choice([640, 271, 270, 100, 1]), r.choice([480, 15, 14, 3]))
    wr(u, 0x551960, 'i', 3); wr(u, 0x372A08, '3f', 1.0, 2.0, 3.0)
    return []
CASES += [dict(orig=0x056180, new='SCR_DrawConnectMsg', args=_conn, out=[(0x551960, 4, 'bytes'), (0x372A08, 12, 'bytes'), logout(0x10)], n=1000)]

def _begin(r, u):
    s = Stubs(u); qgl(s, u, ['glViewport']); s.add(0x082E30, [])
    wr(u, 0x6CE210, '4i', *[r.randrange(-100, 1000) for _ in range(4)])
    for i in range(4): wr(u, S1 + 4 * i, 'i', 99)
    return [S1, S1 + 4, S1 + 8, S1 + 12]
CASES += [dict(orig=0x056A10, new='GL_BeginRendering', args=_begin, orig_regs={'esi': 0, 'edx': 1, 'ecx': 2},
               out=[(S1, 16, 'bytes'), (0x6CE2BC, 8, 'bytes'), (0x6CE2D8, 8, 'bytes'), logout(4)], n=100)]
def _log(r, u):
    s = Stubs(u); s.add(0x0468A0, ['s0', 's1$']); wr(u, 0x6A8E20, 'I', r.choice([0, 0x1234]))
    return []
CASES += [dict(orig=0x082E30, new='GLimp_LogNewFrame', args=_log, out=[logout(4)], n=20)]

import zlib
from w3lib import cstr
from w34util import FakeFS, Heap, WBUF_OUT
EXTS = [b'GL_ARB_multitexture GL_EXT_foo\0', b'GL_SGIS_multitexture GL_ATI_pn_triangles\0', b'GL_ARB_multitexture\0', b'none\0',
        b'GL_ATI_pn_triangles GL_SGIS_multitexture GL_ARB_multitexture \0', b'\0']
def procs(r, u, s):
    z = r.choice([0, 1])
    s.add(fake(5), ['s0$'], retn=4, fn=lambda uc, regs, esp: 0 if z else zlib.crc32(cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0])))
    wr(u, 0x6CE208, 'I', fake(5))
def _ext(r, u):
    s = Stubs(u); procs(r, u, s); s.add(0x046970, ['esi']); s.add(0x040790, ['s0$'])
    u.mem_write(S1, r.choice(EXTS)); wr(u, 0x6CE228, 'I', S1)
    for a in (0x6A8B30, 0x5519AC, 0x377790, 0x377794, 0x3729B8, 0x37778C, 0x551990, 0x551D68): wr(u, a, 'I', 0x77)
    return []
EOUT = [(0x6A8B30, 4, 'bytes'), (0x5519AC, 4, 'bytes'), (0x377790, 8, 'bytes'), (0x3729B8, 4, 'bytes'), (0x37778C, 4, 'bytes'),
        (0x551990, 4, 'bytes'), (0x551D68, 4, 'bytes'), logout(4)]
CASES += [dict(orig=0x056340, new='CheckMultiTextureExtensions', args=_ext, out=EOUT, n=100),
          dict(orig=0x056420, new='CheckATINPatchExtensions', args=_ext, out=EOUT, n=100)]
VEND = [b'3Dfx Interactive\0', b'NVIDIA Corporation\0', b'ATI Technologies\0', b'Matrox\0', b'PCX2 PowerVR\0', b'PowerVR\0', b'V2200\0',
        b'3Dlabs\0', b'Microsoft\0', b'\0']
REND = [b'Voodoo(tm) x\0', b'Voodoo^2\0', b'RIVA 128\0', b'RIVA TNT2\0', b'GeForce3\0', b'Quadro\0', b'Rage 128\0', b'RAGE 128 Pro\0',
        b'Rage Pro\0', b'Matrox G200\0', b'Matrox G400\0', b'ATI RAGE 128\0', b'ATI Rage 64\0', b'Velocity 4400\0', b'Riva TNT\0',
        b'GDI Generic\0', b'\0', b'x' * 300 + b'\0', b'y' * 255 + b'\0', b'z' * 254 + b'\0']
def _cfg(r, u):
    s = Stubs(u); s.add(0x03B9D0, ['eax$'])
    u.mem_write(S1, r.choice(VEND)); u.mem_write(S1 + 0x40, r.choice(REND)); wr(u, 0x6CE22C, 'I', S1); wr(u, 0x6CE224, 'I', S1 + 0x40)
    wr(u, 0x37777C, 'f', r.choice([0.0, 1.0])); wr(u, 0x551D5C, 'i', 77)
    return []
CASES += [dict(orig=0x056480, new='GL_Config', args=_cfg, out=[(0x551D5C, 4, 'bytes'), logout(4)], n=1500)]
QI = ['glGetString', 'glClearColor', 'glCullFace', 'glEnable', 'glAlphaFunc', 'glPolygonMode', 'glShadeModel', 'glTexParameterf',
      'glBlendFunc', 'glTexEnvf']
def _init(r, u):
    s = Stubs(u); qgl(s, u, QI, ret={'glGetString': 0x1234}); s.add(0x056340, []); s.add(0x056420, []); s.add(0x056480, [])
    return []
CASES += [dict(orig=0x0568E0, new='GL_Init', args=_init, out=[(0x6CE224, 8, 'bytes'), (0x6CE22C, 4, 'bytes'), (0x6CE238, 4, 'bytes'), logout(0x18)], n=5)]
def _mode(r, u):
    s = Stubs(u); s.add(0x093F70, []); s.add(0x07ED30, ['s0$', 's1$'], eax=r.choice([0, 1])); s.add(0x0AC090, ['s0$'])
    s.add(0x0720E0, ['eax'], eax=r.choice([0, 0x55])); s.add(fake(6), ['s0', 's1'], retn=8); s.add(fake(7), ['s0'], retn=4)
    wr(u, 0x6CE23C, 'I', fake(6)); wr(u, 0x6CE230, 'I', fake(7))
    u.mem_write(S1 + 0x40, r.choice([b'opengl32.dll\0', b'3dfxgl.dll\0'])); u.mem_write(S1 + 0x80, b'-game cstrike\0')
    for a in (S1, S1 + 4, 0x6CE1FC, 0x551D60, 0x37777C): wr(u, a, 'I', 0x99)
    return [r.choice([0, 1, 0x1000]), S1, S1 + 4, r.choice([0, S1 + 0x40]), S1 + 0x80]
CASES += [dict(orig=0x056A70, new='GL_SetMode', args=_mode, orig_regs={'eax': 0, 'ebx': 1, 'edi': 2, 'esi': 3}, ret='eax',
               out=[(S1, 8, 'bytes'), (0x6CE1FC, 4, 'bytes'), (0x551D60, 4, 'bytes'), (0x37777C, 4, 'bytes'), logout(8)], n=200)]
def _wb(r, u):
    s = Stubs(u); fs = FakeFS(s, u); fs.nowrite = r.random() < 0.1; Heap(s, u); s.add(0x0AC090, ['s0$'])
    w, h = r.choice([(4, 3), (10, 7), (1, 1), (0, 5), (33, 20)]); wr(u, 0x6CE2BC, 'ii', w, h)
    def rp(uc, regs, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 28, 4))[0]; uc.mem_write(p, bytes((i * 7 + 3) & 255 for i in range(w * h * 3)))
    s.add(fake(8), ['s%d' % i for i in range(6)], retn=28, fn=rp); wr(u, 0x6A89AC, 'I', fake(8))
    u.mem_write(S1, b'shots/cs0001.bmp\0')
    return [S1]
CASES += [dict(orig=0x056B30, new='VID_WriteBuffer', args=_wb, orig_regs={'edx': 0}, out=[WBUF_OUT, logout(0x10)], n=100)]
def _shot(r, u):
    s = Stubs(u); m = r.choice(['de_dust', 'cs_italy'])
    k = r.choice([0, 1, 5, 99, 100, 100])
    files = {'screens\\%s\\HalfLife%02d.tga' % (m, i): b'x' for i in range(k)}
    fs = FakeFS(s, u, files); Heap(s, u); s.add(0x03F450, ['edi$']); s.add(0x03F340, ['s0$', 's1*0x60', 's2']); s.add(0x040790, ['s0$'])
    w, h = r.choice([(4, 3), (10, 7), (1, 1), (0, 5), (20, 1)]); wr(u, 0x6CE3C8, 'i', w); wr(u, 0x6CE274, 'i', h)
    wr(u, 0x6CE528, 'i', r.randrange(10)); wr(u, 0x6CE27C, 'i', r.randrange(10))
    def rp(uc, regs, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 28, 4))[0]; uc.mem_write(p, bytes((i * 7 + 3) & 255 for i in range(w * h * 3)))
    s.add(fake(8), ['s%d' % i for i in range(6)], retn=28, fn=rp); wr(u, 0x6A89AC, 'I', fake(8))
    u.mem_write(S1, m.encode() + b'\0'); wr(u, 0x3791EC, 'I', S1 - 0x100); wr(u, 0x63B00C, 'I', 0x100)
    return []
CASES += [dict(orig=0x055A90, new='SCR_ScreenShot_f', args=_shot, out=[logout(0x60)], n=60)]
from test_gl_screen_w36 import fonts, WLOG
def _str(r, u):
    s = Stubs(u); fonts(r, u, s); s.add(0x0BB6A0, ['ebx$'], eax=SCRATCH + 0x800); s.add(0x046F40, [])
    u.mem_write(SCRATCH + 0x800, 'Hello'.encode('utf-16-le') + b'\0\0')
    u.mem_write(S1, b'#Cstrike_Connecting\0')
    wr(u, 0x372A08, '6f', *[r.choice([0.0, 0.5, 1.0, 192.0, 0.75]) for _ in range(6)]); wr(u, 0x551960, 'i', 2)
    return [r.randrange(-50, 700), r.randrange(-50, 500), r.choice([0, S1, S1])]
CASES += [dict(orig=0x047060, new='Draw_String', args=_str, ret='eax', out=[(0x372A08, 0x18, 'bytes'), (0x551960, 4, 'bytes'), logout(0x10), (WLOG, 0x100, 'bytes')], n=300)]
