"""w49: the net graph helpers and SCR_DrawFPS"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
CASES = []
RECT = SCRATCH + 0x100; COL = SCRATCH + 0x120; OUT = SCRATCH + 0x200
def dstubs(u):
    s = Stubs(u); s.add(0x06F550, ['edx', 's0', 's1', 's2', 's3']); s.add(0x047060, ['s0', 's1', 's2$']); return s
def _rect(r, u):
    dstubs(u); wr(u, RECT, 'iiii', *[r.randrange(-50, 700) for _ in range(4)]); u.mem_write(COL, bytes(r.getrandbits(8) for _ in range(3)))
    return [RECT, COL, r.getrandbits(8)]
CASES.append(dict(orig=0x06D770, new='NetGraph_DrawRect', args=_rect, orig_regs={'eax': 0, 'ecx': 1}, out=[logout(2)], n=200))
def _str(r, u):
    dstubs(u); u.mem_write(SCRATCH + 0x300, b'%d x %s %i\0'); u.mem_write(SCRATCH + 0x340, b'hello\0')
    return [r.randrange(640), r.randrange(480), r.randrange(4), f2i(r.random()), f2i(r.random()), f2i(r.random()), SCRATCH + 0x300, r.randrange(-99, 99), SCRATCH + 0x340, 7]
CASES.append(dict(orig=0x06D7E0, new='NetGraph_DrawString', args=_str, out=[(0x372A08, 12, 'bytes'), (0x551960, 4, 'bytes'), (0x452340, 0x40, 'bytes'), logout(2)], n=100))
def _cfh(r, u):
    wr(u, SCRATCH + 0x100, 'ii', r.choice([9997, 9998, 9999, 9996, 10000, 0, 55]), r.choice([0, 1, 5]))
    u.mem_write(0x378858, bytes(r.getrandbits(8) for _ in range(20))); u.mem_write(OUT, b'\x55' * 16)
    return [SCRATCH + 0x100, OUT, OUT + 4, OUT + 8]
CASES.append(dict(orig=0x06D840, new='NetGraph_ColorForHeight', args=_cfh, orig_regs={'edi': 0, 'eax': 1, 'esi': 2, 'edx': 3}, out=[(OUT, 16, 'bytes')], n=200))
def _ci(r, u):
    wr(u, 0x781330, 'i', r.randrange(-5, 3000)); wr(u, 0x371CF0, 'i', r.choice([16, 64, 7]))
    u.mem_write(0x7658A0, bytes(r.choice([0, 1, r.getrandbits(8)]) for _ in range(0x4C * 64)))
    u.mem_write(SCRATCH + 0x1000, b'\0' * 12 * 1024)
    return [SCRATCH + 0x1000]
CASES.append(dict(orig=0x06DEE0, new='NetGraph_GetCmdInfo', args=_ci, out=[(SCRATCH + 0x1000, 12 * 1024, 'bytes')], n=100))
def _sf(r, u):
    n = r.randrange(0, 6); wr(u, 0x636CE8, 'i', n); wr(u, 0x636CE4, 'I', SCRATCH + 0x10000)
    for i in range(n):
        c = SCRATCH + 0x10000 + 0x5010 * i
        wr(u, c, 'i', r.choice([0, 1, 1])); wr(u, c + 0x24, 'i', r.choice([0, 1, 0])); wr(u, c + 0x253C, 'f', r.uniform(0, 1e4)); wr(u, c + 0x2324, 'f', r.uniform(0, 1e4))
    u.mem_write(OUT, b'\x55' * 16)
    return [OUT, OUT + 4, OUT + 8, OUT + 12]
CASES.append(dict(orig=0x06DF50, new='NetGraph_GetServerFlow', args=_sf, orig_regs={'esi': 0, 'edx': 1}, ret='eax', out=[(OUT, 16, 'bytes')], n=200))
def _sp(r, u):
    wr(u, 0x378820, 'f', r.choice([0.0, 1.0, 2.0, 1.7, 3.0])); wr(u, 0x3776C8, 'f', r.uniform(0, 300))
    wr(u, RECT, 'iiii', *[r.randrange(-50, 700) for _ in range(4)]); u.mem_write(OUT, b'\x55' * 8)
    return [RECT, r.randrange(0, 400), OUT, OUT + 4]
CASES.append(dict(orig=0x06E2D0, new='NetGraph_GetScreenPos', args=_sp, orig_regs={'esi': 0, 'ebx': 2, 'edi': 3}, out=[(OUT, 8, 'bytes')], n=300))
def _hat(r, u):
    dstubs(u); wr(u, 0x37880C, 'f', r.choice([0.5, 1.0, 5.0, 1.3, 20.0, 0.1]))
    return [r.randrange(0, 600), r.randrange(-5, 300), r.randrange(-60, 400)]
CASES.append(dict(orig=0x06E360, new='NetGraph_DrawHatches', args=_hat, out=[logout(0x60)], n=200))
def _seg(r, u):
    dstubs(u); wr(u, 0x37880C, 'f', r.choice([0.5, 1.0, 5.0, 1.3])); wr(u, RECT, 'iiii', *[r.randrange(-5, 300) for _ in range(4)])
    return [RECT, r.randrange(0, 500), r.getrandbits(8), r.getrandbits(8), r.getrandbits(8), r.getrandbits(8)]
CASES.append(dict(orig=0x06E450, new='NetGraph_DrawDataSegment', args=_seg, orig_regs={'esi': 0}, ret='eax', out=[(RECT, 16, 'bytes'), logout(2)], n=200))
def _fps(r, u):
    dstubs(u); wr(u, 0x3719D0, 'f', r.choice([0.0, 1.0])); wr(u, 0x6CE0E0, 'd', r.choice([0.0, -0.1, 0.016, 0.033, r.uniform(0, 0.2)]))
    return []
CASES.append(dict(orig=0x06EB60, new='SCR_DrawFPS', args=_fps, out=[(0x372A08, 12, 'bytes'), (0x551960, 4, 'bytes'), (0x452340, 0x20, 'bytes'), logout(2)], n=100))
