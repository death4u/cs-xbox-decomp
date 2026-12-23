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
