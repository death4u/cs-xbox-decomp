"""w20: common.c bit reader (common_w20.c)"""
from difftest import SCRATCH
from w3lib import wr, logout, f2i
CASES = []
BUF = SCRATCH + 0x20000
SB = SCRATCH + 0x1F000
STATE = [(0x42FFF8, 0x18, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes')]
def msg(r, u, start=False):
    n = r.randrange(0, 40)
    u.mem_write(BUF, bytes(r.randrange(256) for _ in range(0x60)))
    wr(u, SB, 'IHHIii', 0, 0, 0, BUF, 0x60, n)
    rc = r.randrange(0, n + 2)
    wr(u, 0x748404, 'i', rc); wr(u, 0x748524, 'i', 1 if r.random() < 0.1 else 0)
    if not start:   # a reader in progress
        b = r.randrange(0, max(1, n)); cb = r.randrange(0, 9)
        wr(u, 0x42FFF8, 'iIiiiI', b + 1, SB, 0, r.randrange(0, 8), cb, BUF + b)
    return n
def _start(r, u):
    msg(r, u, True); return [SB]
CASES.append(dict(orig=0x03E480, new='MSG_StartBitReading', args=_start, orig_regs={'eax': 0}, out=STATE, n=200))
def _one(r, u):
    msg(r, u); return []
CASES.append(dict(orig=0x03E4D0, new='MSG_ReadOneBit', args=_one, ret='eax', out=STATE, n=500))
def _bits(r, u):
    msg(r, u); return [r.choice([1, 2, 3, 5, 7, 8, 9, 11, 13, 16, 17, 24, 25, 31, 32, r.randrange(1, 33)])]
CASES.append(dict(orig=0x03E560, new='MSG_ReadBits', args=_bits, orig_regs={'eax': 0}, ret='eax', out=STATE, n=1000))
def _peek(r, u):
    return _bits(r, u)
CASES.append(dict(orig=0x03E670, new='MSG_PeekBits', args=_peek, ret='eax', out=STATE, n=500))
# ---- byte readers (net_message)
from w14util import dtramp, DT_O, DT_OUT, Strs
NB = SCRATCH + 0x21000
RSTATE = [(0x748404, 4, 'bytes'), (0x748524, 4, 'bytes')]
def netmsg(r, u, txt=False):
    if txt: data = b''.join(r.choice([b'abc', b'\0', b'\n', b'\xff', b'x' * 9, b' q', b'\x80']) for _ in range(r.randrange(0, 8)))
    else: data = bytes(r.randrange(256) for _ in range(r.randrange(0, 12)))
    u.mem_write(NB, data + bytes(r.randrange(256) for _ in range(16)))
    wr(u, 0x6BA580, 'IHHIii', 0, 0, 0, NB, 0x100, len(data))
    wr(u, 0x748404, 'i', r.randrange(0, len(data) + 2)); wr(u, 0x748524, 'i', r.choice([0, 0, 1]))
for a, n in [(0x03E920, 'MSG_ReadByte'), (0x03E960, 'MSG_ReadShort'), (0x03E9B0, 'MSG_ReadWord'), (0x03E9F0, 'MSG_ReadLong')]:
    CASES.append(dict(orig=a, new=n, args=lambda r, u: (netmsg(r, u), [])[1], ret='eax', out=RSTATE, n=300))
def _ft(a, n):
    def f(r, u):
        dtramp(u, a, n); netmsg(r, u); return []
    return f
for a, n in [(0x03E8C0, 'MSG_ReadCoord'), (0x03EB80, 'MSG_ReadAngle'), (0x03EBD0, 'MSG_ReadHiresAngle')]:
    CASES.append(dict(orig=DT_O, new='w14_dtramp', args=_ft(a, n), out=[DT_OUT] + RSTATE, n=300))
def _rbuf(r, u):
    netmsg(r, u); u.mem_write(SCRATCH + 0x22000, b'\x55' * 32); return [r.randrange(0, 10), SCRATCH + 0x22000]
CASES.append(dict(orig=0x03EA50, new='MSG_ReadBuf', args=_rbuf, orig_regs={'edx': 0}, ret='eax', out=RSTATE + [(SCRATCH + 0x22000, 32, 'bytes')], n=300))
def _rstr(buf):
    def f(r, u):
        netmsg(r, u, True); u.mem_write(buf, b'\x66' * 0x40); return []
    return f
CASES.append(dict(orig=0x03EA90, new='MSG_ReadString', args=_rstr(0x4319D0), ret='eax', out=RSTATE + [(0x4319D0, 0x40, 'bytes')], n=300))
CASES.append(dict(orig=0x03EB10, new='MSG_ReadStringLine', args=_rstr(0x430010), ret='eax', out=RSTATE + [(0x430010, 0x40, 'bytes')], n=300))
# ---- size buffers / writers
from w8util import W8Stubs
SBW = SCRATCH + 0x23000; SBD = SCRATCH + 0x23100
def sizebuf(r, u):
    s = Strs(u); mx = r.choice([0, 8, 16, 32, 64])
    u.mem_write(SBD, bytes(r.choice([0, 0x41, 0x42]) for _ in range(0x80)))
    wr(u, SBW, 'IHHIii', r.choice([0, s.add('net_message')]), r.choice([0, 1, 2, 3]), 0, SBD, mx, r.randrange(0, mx + 1) if mx else 0)
    st = W8Stubs(u); st.add(0x0AC090, ['s0$']).add(0x040790, ['s0$', 's1$'])
    return s
SBOUT = [(SBW, 0x14, 'bytes'), (SBD, 0x80, 'bytes'), logout(4)]
from w3lib import logout
def _getspace(r, u):
    sizebuf(r, u); return [SBW, r.choice([0, 1, 4, 9, 40, 100])]
CASES.append(dict(orig=0x03ECE0, new='SZ_GetSpace', args=_getspace, ret='eax', out=SBOUT, n=300))
TXT = ['', 'a', 'hello', 'x' * 20, 'say hi\n']
def _szprint(r, u):
    s = sizebuf(r, u); wr(u, SBW + 0x10, 'i', r.randrange(1, 9)); wr(u, SBW + 0xC, 'i', 64); return [SBW, s.add(r.choice(TXT))]
CASES.append(dict(orig=0x03ED90, new='SZ_Print', args=_szprint, orig_regs={'ecx': 0, 'edi': 1}, out=SBOUT, n=300))
def _wlong(r, u):
    sizebuf(r, u); return [SBW, r.randrange(1 << 32)]
CASES.append(dict(orig=0x03E000, new='MSG_WriteLong', args=_wlong, orig_regs={'eax': 0, 'ecx': 1}, out=SBOUT, n=300))
def _wstr(r, u):
    s = sizebuf(r, u); return [SBW, r.choice([0, s.add(r.choice(TXT))])]
CASES.append(dict(orig=0x03E030, new='MSG_WriteString', args=_wstr, orig_regs={'ecx': 0, 'esi': 1}, out=SBOUT, n=300))
# ---- bit writer (bfwrite 4319C0 over the sizebuf SBW)
WSTATE = [(0x4319C0, 12, 'bytes'), (SBW, 0x14, 'bytes'), (SBD, 0x80, 'bytes')]
def bitw(r, u):
    s = Strs(u)
    u.mem_write(SBD, bytes(r.randrange(256) for _ in range(0x80)))
    cur = r.randrange(0, 40)
    wr(u, SBW, 'IHHIii', s.add('msg'), r.choice([0, 0, 1, 2]), 0, SBD, 0x60, cur + 1)
    wr(u, 0x4319C0, 'iII', r.randrange(0, 9), SBD + cur, SBW)
    st = W8Stubs(u); st.add(0x0AC090, ['s0$']).add(0x040790, ['s0$', 's1$'])
CASES.append(dict(orig=0x03E160, new='MSG_WriteOneBit', args=lambda r, u: (bitw(r, u), [r.choice([0, 1, 5])])[1], out=WSTATE + [logout(4)], n=300))
CASES.append(dict(orig=0x03E1D0, new='MSG_EndBitWriting', args=lambda r, u: (bitw(r, u), [SBW])[1], out=WSTATE + [logout(4)], n=300))
def _wbits(r, u):
    bitw(r, u); n = r.choice([1, 2, 3, 7, 8, 9, 15, 16, 17, 24, 25, 31, 32, r.randrange(1, 33)])
    return [r.choice([r.randrange(1 << n), r.randrange(1 << 32), 0, (1 << n) - 1]), n]
CASES.append(dict(orig=0x03E220, new='MSG_WriteBits', args=_wbits, orig_regs={'eax': 0, 'ecx': 1}, out=WSTATE + [logout(4)], n=1000))
def _wsbits(r, u):
    bitw(r, u); n = r.choice([2, 3, 8, 9, 16, 17, 31, 32, r.randrange(2, 33)])
    return [r.choice([r.randrange(-(1 << (n - 1)), 1 << (n - 1)), r.randrange(-(1 << 31), 1 << 31), 0, -1]), n]
CASES.append(dict(orig=0x03E350, new='MSG_WriteSBits', args=_wsbits, orig_regs={'eax': 0, 'edi': 1}, out=WSTATE + [logout(4)], n=1000))
def _wangle(r, u):
    bitw(r, u)
    return [f2i(r.choice([0.0, 90.0, 359.9, -45.5, 720.25, r.uniform(-400, 400)])), r.choice([4, 8, 12, 16, 20, 31, 32])]
CASES.append(dict(orig=0x03E420, new='MSG_WriteBitAngle', args=_wangle, orig_regs={'edi': 1}, out=WSTATE + [logout(4)], n=500))
# ---- tokenizers
PTXT = ['', '   ', 'abc def', '  "quoted string" x', '// comment\nnext', '/notcomment', 'a:b', 'a,b', '{ "classname" "worldspawn" }',
        "x'y", '(1 2 3)', '"unterminated', '\t\n\r word', 'w' * 1100, '"' + 'q' * 1100 + '"', 'a//b', '//only', 'line one\nline two',
        '\x01\x02 z', '\x80\xff high', 'ab\x7f']
def parse_args(r, u):
    s = Strs(u); t = ''.join(r.choice(PTXT) for _ in range(r.randrange(1, 3)))
    u.mem_write(0x747DC0, b'\x99' * 0x404)
    wr(u, 0x5518F4, 'i', 1 if r.random() < 0.05 else 0); wr(u, 0x5518F0, 'i', r.choice([0, 1]))
    return [r.choice([s.add(t)] * 19 + [0])]
TOK = [(0x747DC0, 0x404, 'bytes'), (0x5518F4, 4, 'bytes')]
from w3lib import post, sym
def relret(args):
    """eax as an offset into the input (both sides get the same string address anyway)"""
    return args
CASES.append(dict(orig=0x03EF80, new='eng_COM_Parse', args=parse_args, orig_regs={'eax': 0}, ret='eax', out=TOK, n=1500))
CASES.append(dict(orig=0x03F0A0, new='COM_ParseLine', args=parse_args, orig_regs={'eax': 0}, ret='eax', out=TOK, n=800))
def _waiting(r, u):
    s = Strs(u); return [s.add(r.choice(['', '  \n x', ' \t y', 'a', '   ', '\x01\x02', ' \x7f ', '\n']))]
CASES.append(dict(orig=0x03F110, new='COM_TokenWaiting', args=_waiting, orig_regs={'eax': 0}, ret='eax', n=200))
# ---- COM_InitArgv
ARGS = ['cs', '-safe', '-game', 'cstrike', '', '+map', 'de_dust', 'x' * 120, '-safer', '-saf']
def _initargv(r, u):
    s = Strs(u); n = r.choice([0, 1, 2, 3, 5, 8, 99, 100, 102])
    av = SCRATCH + 0x24000
    for i in range(n): wr(u, av + 4 * i, 'I', s.add(r.choice(ARGS) if n < 20 else r.choice(['a', '-safe', 'bb'])))
    u.mem_write(0x748540, b'\x77' * 0x100); u.mem_write(0x431810, b'\x77' * 0x1B0)
    return [av, n]
CASES.append(dict(orig=0x03F1B0, new='COM_InitArgv', args=_initargv, orig_regs={'eax': 0}, out=[(0x748540, 0x100, 'bytes'), (0x431810, 0x1B0, 'bytes'), (0x748528, 4, 'bytes'), (0x7482E4, 4, 'bytes')], n=300))
# ---- Q_ helpers
MB = SCRATCH + 0x25000
QOUT = [(MB, 0x100, 'bytes')]
QS = ['', 'a', 'abc', 'abd', 'ABC', 'hello world', 'x' * 30, 'ab']
def mem(r, u): u.mem_write(MB, bytes(r.randrange(256) for _ in range(0x100)))
def _qmemset(r, u):
    mem(r, u); return [MB + r.choice([0, 1, 4, 8, 3]), r.randrange(256), r.choice([0, 1, 4, 7, 16, 33, 64])]
CASES.append(dict(orig=0x03DA50, new='Q_memset', args=_qmemset, orig_regs={'edx': 0, 'eax': 1, 'ecx': 2}, out=QOUT, n=300))
def _qmemcpy(r, u):
    mem(r, u); return [MB + r.choice([0, 1, 4, 0x40, 0x41]), MB + r.choice([0x80, 0x81, 0x84, 2, 4]), r.choice([0, 1, 4, 7, 16, 33, 64])]
CASES.append(dict(orig=0x03DAA0, new='Q_memcpy', args=_qmemcpy, orig_regs={'eax': 0, 'ecx': 1, 'edx': 2}, out=QOUT, n=300))
def _qmemcmp(r, u):
    mem(r, u)
    if r.random() < 0.5: u.mem_write(MB + 0x80, bytes(u.mem_read(MB, 0x40)))
    if r.random() < 0.3: u.mem_write(MB + 0x80 + r.randrange(0x40), b'\x00')
    return [MB, MB + 0x80, r.choice([0, 1, 4, 16, 64])]
CASES.append(dict(orig=0x03DAF0, new='Q_memcmp', args=_qmemcmp, orig_regs={'edx': 0, 'ecx': 2}, ret='eax', n=300))
def _qcpy(r, u):
    s = Strs(u); mem(r, u); return [MB, s.add(r.choice(QS))]
CASES.append(dict(orig=0x03DB20, new='Q_strcpy', args=_qcpy, orig_regs={'ecx': 0, 'edx': 1}, out=QOUT, n=100))
def _qncpy(r, u):
    s = Strs(u); mem(r, u); return [MB, s.add(r.choice(QS)), r.choice([-1, 0, 1, 2, 3, 5, 31, 100])]
CASES.append(dict(orig=0x03DB40, new='Q_strncpy', args=_qncpy, orig_regs={'edx': 0, 'ecx': 1, 'eax': 2}, out=QOUT, n=300))
def _qlen(r, u):
    s = Strs(u); return [s.add(r.choice(QS))]
CASES.append(dict(orig=0x03DB70, new='Q_strlen', args=_qlen, orig_regs={'ecx': 0}, ret='eax', n=50))
def _qcat(r, u):
    s = Strs(u); mem(r, u); u.mem_write(MB, r.choice(QS).encode() + b'\0'); return [MB, s.add(r.choice(QS))]
CASES.append(dict(orig=0x03DB90, new='Q_strcat', args=_qcat, orig_regs={'ecx': 0, 'edx': 1}, out=QOUT, n=200))
def _qcmp(r, u):
    s = Strs(u); return [s.add(r.choice(QS)), s.add(r.choice(QS))]
CASES.append(dict(orig=0x03DBD0, new='Q_strcmp', args=_qcmp, orig_regs={'ecx': 0, 'edx': 1}, ret='eax', n=300))
def _qncmp(r, u):
    s = Strs(u); return [s.add(r.choice(QS)), s.add(r.choice(QS)), r.choice([0, 1, 2, 3, 99])]
CASES.append(dict(orig=0x03DC00, new='Q_strncmp', args=_qncmp, orig_regs={'eax': 0, 'edx': 1, 'ecx': 2}, ret='eax', n=300))
