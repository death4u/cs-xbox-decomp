"""agent w16: gl_draw texture loading (GL_Bind 046900, GL_LoadTexture 048880)"""
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w10env import run
G_GLT, G_NUMGL, G_XPRNUM, G_CUR, G_DEF, G_NOBIND, G_SC = 0x723280, 0x723268, 0x377788, 0x372A24, 0x741F30, 0x372954, 0x551D98
G_BIND, G_CTAB, G_CURPAL, G_HOOK, G_LSOFF, G_LSCNT, G_LSMAX, G_LAST = 0x6A8AA0, 0x6A88D8, 0x372A20, 0x43EB48, 0x5520B4, 0x37A5B8, 0x5520A8, 0x526BE8
FAKE = SCRATCH + 0xA0000
NAME = SCRATCH + 0x100
def gl(r, u, s):
    s.add(FAKE, ['s0', 's1'], retn=8); wr(u, G_BIND, 'I', FAKE)
    s.add(FAKE + 0x10, ['s0', 's1', 's2', 's3', 's4', 's5'], retn=24); wr(u, G_CTAB, 'I', r.choice([0, FAKE + 0x10]))
    wr(u, G_NOBIND, 'f', r.choice([0.0, 0.0, 1.0])); wr(u, G_DEF, 'i', 77); wr(u, G_CURPAL, 'i', r.choice([-1, 2, 3]))
def _bind(r, u):
    s = Stubs(u); gl(r, u, s)
    return [r.choice([0, 5, 0x10005, 0x30010, 0xFFFF, -1, r.randrange(1 << 20)])]
NAMES = [b'abcd', b'abce', b'abcf', b'wall', b'', b'x' * 70, b'sky', b'abd']
def _load(r, u):
    s = Stubs(u); gl(r, u, s)
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], eax=r.choice([-1, -1, -1, 40]))
    s.add(0x047990, ['eax', 'ebx']); s.add(FAKE + 0x20, ['s0$', 's1', 's2', 's3']); wr(u, G_HOOK, 'I', r.choice([0, FAKE + 0x20]))
    s.add(0x0480F0, ['s0', 's1', 's2', 's3', 's4', 's5']); s.add(0x048420, ['s0', 's1', 's2', 's3', 's4', 's5', 'esi'])
    s.add(0x0C2FE0, ['s0$', 's1', 's2']); s.add(0x0AC090, ['s0$'])
    n = r.choice([0, 3, 20, 1499]); wr(u, G_NUMGL, 'i', n); wr(u, G_XPRNUM, 'i', r.randrange(0, 2000)); wr(u, G_SC, 'i', r.randrange(1, 9))
    for i in range(min(n, 24)):
        g = G_GLT + 0x54 * i; u.mem_write(g, b'\0' * 0x54)
        wr(u, g, 'ihhiii', r.randrange(1, 3000), r.choice([-1, 0, 3, 5]), r.choice([-1, -1, 2]), r.choice([16, 32]), r.choice([16, 64]), 0)
        u.mem_write(g + 0x14, r.choice(NAMES)[:63])
    u.mem_write(NAME, r.choice(NAMES) + b'\0' * 8)
    wr(u, G_LSOFF, 'i', r.choice([0, 1])); wr(u, G_LSCNT, 'i', r.choice([-3, 0, 10])); wr(u, G_LSMAX, 'i', r.choice([0, 5, 50]))
    return [NAME, r.choice([0, 4, 5]), r.choice([16, 32]), r.choice([16, 64]), SCRATCH + 0x8000, r.randrange(2), r.choice([1, 2, 3, 4]), SCRATCH + 0x9000, r.randrange(3)]
ST = [(G_CUR, 4, 'bytes'), (G_CURPAL, 4, 'bytes'), logout(12)]
CASES = [
    dict(orig=0x046900, new='GL_Bind', args=_bind, orig_regs={'ecx': 0}, out=ST, n=200, run=run),
    dict(orig=0x048880, new='GL_LoadTexture', args=_load, ret='eax', out=ST + [(G_GLT, 0x54 * 26, 'bytes'), (G_NUMGL, 4, 'bytes'), (G_XPRNUM, 4, 'bytes'),
         (NAME, 80, 'bytes'), (G_LAST, 80, 'bytes'), (G_LSCNT, 4, 'bytes'), (G_LSMAX, 4, 'bytes')], n=600, run=run),
]
