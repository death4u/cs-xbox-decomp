"""w50: DetailTexture.cpp loading"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w9util import heap, HEAPOUT
S = SCRATCH
PIX = S + 0x40000
CASES = []
def rd(u, a): return struct.unpack('<I', u.mem_read(a, 4))[0]
def _cd(r, u):
    heap(u); s = Stubs(u)
    fail = r.choice([0, 0, 0, 1, 2]); pitch = r.choice([128, 256]); bpp = r.choice([4, 4, 2])
    def enc(uc, regs, sp):
        fo, so = rd(uc, sp + 4 + 4 * 6), rd(uc, sp + 4 + 4 * 7)
        wr(uc, fo, 'I', 0x11223344); wr(uc, so, 'I', 0x55667788); return 0x1000
    s.add(0x30D310, ['eax', 'edx', 's0', 's1', 's2', 's3', 's4', 's5'], retn=32, fn=enc)
    st = {'k': 0}
    def xa(uc, regs, sp):
        k = st['k']; st['k'] += 1
        return 0 if (fail >> k) & 1 else (S + 0x30000 if k == 0 else 0x8C000000 | PIX)
    s.add(0x202E9A, ['s0', 's1'], retn=8, fn=xa); s.add(0x202F3A, ['s0', 's1'], retn=8)
    s.add(0x0AC090, ['s0$']); s.add(0x0B17C0, ['eax', 's0$', 's1']); s.add(0x30A3E0, ['eax'])
    def gld(uc, regs, sp):
        wr(uc, rd(uc, sp + 16), 'I', PIX); wr(uc, rd(uc, sp + 20), 'I', pitch)
    s.add(0x30D040, ['s0', 's1', 's2'], retn=32, fn=gld); s.add(0x2D0C85, ['s0'], retn=4, eax=bpp)
    wr(u, 0x5BD960, 'B', r.choice([0, 0, 0, 1])); u.mem_write(S + 0x30000, b'\0' * 0x20); u.mem_write(PIX, b'\0' * 0x2000)
    return []
CASES.append(dict(orig=0x0136A0, new='DetailTexture_CreateDefault', args=_cd, out=[(0x5BD960, 1, 'bytes'), (0x3A97D0, 4, 'bytes'), (S + 0x30000, 0x20, 'bytes'), (PIX, 0x2000, 'bytes'), logout(10)], n=100))
