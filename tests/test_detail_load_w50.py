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
from test_mstring_w12 import Ctx, mstr, LONG
TXT = S + 0x42000; PP = S + 0x43000; STAT = S + 0x43010; OUTS = S + 0x43020; VARR = S + 0x44000
WORDS = [b'tex1', b'{blue', b'detail/rock01', b'8.5', b'12', b'a_b.c-d~e!f+g', b'-3', b'X', b'longtexturename_1234567890']
def text(r, eof=True):
    parts = []
    for i in range(r.choice([0, 1, 2, 4, 8, 12])):
        parts.append(r.choice([b' ', b'\t', b'\r\n', b'\n', b'  ']))
        if r.random() < 0.15: parts.append(b'// comment ' + r.choice(WORDS) + r.choice([b'\r\n', b'\n', b'']))
        parts.append(r.choice(WORDS) if r.random() < 0.95 else r.choice([b'#', b'$x', b'"q"']))
    parts.append(r.choice([b'\n', b'']))
    return b''.join(parts) + (b'\xff' if eof or r.random() < 0.8 else b'\0') + b'\0'
def _tok(r, u):
    heap(u); c = Ctx(r, u); u.mem_write(TXT, text(r)); mstr(c, OUTS)
    wr(u, PP, 'I', TXT + r.randrange(4)); wr(u, STAT, 'i', r.choice([1, 2, 3, 6, 7])); return [PP, STAT, OUTS]
CASES.append(dict(orig=0x0137D0, new='DT_GetToken', args=_tok, ret='eax_lo8', out=[(PP, 0x40, 'bytes'), (LONG, 0x1000, 'bytes')] + HEAPOUT, n=600))
def _parse(r, u):
    heap(u); s = Stubs(u); s.add(0x040790, ['s0$']); u.mem_write(TXT, text(r, False))
    n = r.choice([0, 0, 1, 3, 8]); k = r.randrange(n + 1) if n else 0
    for i in range(8): wr(u, VARR + 4 * i, 'I', r.getrandbits(32))
    wr(u, 0x552F68, 'IIII', 0, VARR if n else 0, VARR + 4 * k if n else 0, VARR + 4 * n if n else 0)
    return [TXT]
CASES.append(dict(orig=0x0139A0, new='DT_ParseDetailList', args=_parse, out=[(0x552F68, 16, 'bytes'), (VARR, 0x20, 'bytes'), logout(4)] + HEAPOUT, n=400))
