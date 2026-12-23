"""agent w42: Draw_StringLen, Draw_UpdateConColor"""
from difftest import SCRATCH
from w3lib import Stubs, wr
S = SCRATCH + 0x100
def _len(r, u):
    f = SCRATCH + 0x1000; u.mem_write(f, bytes(r.randrange(256) for _ in range(0x410)))
    wr(u, 0x551960, 'i', r.randrange(3)); wr(u, 0x741EE0, '3I', f, f + 0x10, f + 4)
    u.mem_write(S, bytes(r.randrange(1, 256) for _ in range(r.randrange(0, 40))) + b'\0')
    return [r.choice([S, S, S, 0])]
CASES = [dict(orig=0x0469C0, new='Draw_StringLen', args=_len, orig_regs={'edx': 0}, ret='eax', n=200)]
STR = [b'255 155 50\0', b'0 0 0\0', b'-5 300 128\0', b'1 2\0', b'abc\0', b'1000 -1000 77 4\0', b'\0']
def _col(r, u):
    u.mem_write(S, r.choice(STR)); wr(u, 0x372158, 'I', S)
    t = r.uniform(0, 1000); wr(u, 0x6CE040, 'd', t); wr(u, 0x438C30, 'd', t - r.choice([0.0, 0.5, 1.0, 2.0]))
    wr(u, 0x372A14, '3f', 9.0, 9.0, 9.0)
    return []
CASES += [dict(orig=0x046F40, new='Draw_UpdateConColor', args=_col, out=[(0x372A14, 12, 'bytes'), (0x438C30, 8, 'bytes')], n=100)]
from w22env import qgl
from w3lib import logout
def _fill(r, u):
    s = Stubs(u); qgl(s, u, ['glDisable', 'glEnable', 'glTexEnvf', 'glBlendFunc', 'glColor4f', 'glBegin', 'glVertex2f', 'glEnd', 'glColor3f'])
    return [r.randrange(-100, 700) for _ in range(4)] + [r.choice([0, 255, r.randrange(-10, 300)]) for _ in range(4)]
CASES += [dict(orig=0x0476C0, new='Draw_FillRGBA', args=_fill, out=[logout(0x10)], n=200)]
def _fillb(r, u):
    s = Stubs(u); qgl(s, u, ['glDisable', 'glEnable', 'glTexEnvf', 'glBlendFunc', 'glColor4f', 'glBegin', 'glVertex2f', 'glEnd', 'glColor3f'])
    wr(u, 0x45281C, 'i', r.randrange(4)); wr(u, 0x45280C, '4I', 1, 2, 3, 4); wr(u, 0x4527E4, 'i', 1)
    return [r.randrange(1 << 32)] + [r.randrange(-100, 700) for _ in range(4)] + [r.choice([0, 255, r.randrange(-10, 300)]) for _ in range(4)]
CASES += [dict(orig=0x0477F0, new='Draw_FillRGBABlend', args=_fillb, orig_regs={'ecx': 0}, out=[logout(0x10), (0x45280C, 0x10, 'bytes'), (0x4527E4, 4, 'bytes')], n=200)]
