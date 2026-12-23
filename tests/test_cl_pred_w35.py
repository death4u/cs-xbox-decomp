"""w35: client prediction (cl_pred.c) continued"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT, patch_reglog
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
from w11util import stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
D = lambda v: struct.pack('<d', v)
PMA = 0x78A6E0
SAMPLES = [b'player/pl_step1.wav', b'!3', b'!0', b'*weapons/ak47-1.wav', b'x' * 70, b'']
def sound(r, u, regs=False):
    patch_printf(u); stub(u, 0x100F10, 'w21_dynsound'); stub(u, 0x1011C0, 'w21_statsound'); patch_reglog(u, 0x0205F0, 5, 'esi')
    u.mem_write(0x552C34, I(PMA)); u.mem_write(PMA, I(r.randrange(-1, 32))); u.mem_write(PMA + 0x38, F(*[r.uniform(-4000, 4000) for _ in range(3)]))
    u.mem_write(PMA + 0x4BA64, I(r.choice([0, 1, 1, 1])))
    u.mem_write(0x74A290, D(r.uniform(0, 1000))); u.mem_write(0x3AEEE4, F(r.uniform(0, 1000))); u.mem_write(0x785454, I(r.choice([0, 1])))
    for k in range(8):
        u.mem_write(SCRATCH + 0x600 + 0x20 * k, b'SENT%d_%s\0' % (k, b'abc' * k)); u.mem_write(0x5DF780 + 4 * k, I(SCRATCH + 0x600 + 0x20 * k))
    s = r.choice(SAMPLES); u.mem_write(SCRATCH + 0x400, s + b'\0')
    u.mem_write(SCRATCH + 0x500, rnd(r, 0x48))
    flags = r.choice([0, 0x10, 0x10, 0x20, 0x11]) if s[:1] == b'!' else r.choice([0, 0, 2, 0x20])
    a = [r.choice([0, 1, 2, 4, 6, 6, 7]), SCRATCH + 0x400, struct.unpack('<I', F(r.uniform(0, 1)))[0], struct.unpack('<I', F(r.uniform(0, 4)))[0], flags, r.randrange(50, 200)]
    if regs: return [SCRATCH + 0x400, SCRATCH + 0x500] + [a[0]] + a[2:]
    return a
SNDOUT = PRINTOUT + [(0x3AEEE4, 4, 'bytes'), (0x5518C4, 4, 'bytes')]
CASES = [
    dict(orig=0x0321C0, new='CL_PM_PrepSound', args=_fresh(lambda r, u: sound(r, u, True)), orig_regs={'eax': 0, 'edi': 1}, out=SNDOUT + [(SCRATCH + 0x500, 0x48, 'bytes')], n=200),
    dict(orig=0x032270, new='CL_PM_PlaySound', args=_fresh(sound), out=SNDOUT, n=200),
    dict(orig=0x032310, new='CL_PM_PlaySoundNoPos', args=_fresh(sound), out=SNDOUT, n=200),
]
def runcmd(r, u):
    u.mem_write(0x552C34, I(PMA))
    u.mem_write(PMA, rnd(r, 0x240)); u.mem_write(PMA + 0x4190C, rnd(r, 0x34)); u.mem_write(PMA + 0x4B8A4, rnd(r, 0x100)); u.mem_write(PMA + 0x4BA64, rnd(r, 0x14))
    for k in range(12): u.mem_write(PMA + 0x244 + 0xD4 * k + 0x50, I(r.randrange(-5, 1000)))
    u.mem_write(0x778A5C, I(r.choice([1, 2, 16]))); u.mem_write(0x74A068, I(r.choice([-5, 0, 1, 100]))); u.mem_write(0x78578C, I(r.choice([0, 0, 3])))
    ph = r.choice([b'', b'slj\\1', b'abc' * 100]); u.mem_write(0x785650, ph[:255] + b'\0')
    u.mem_write(0x6A9508, I(r.randrange(-1 << 31, 1 << 31)))
    u.mem_write(0x7D6CB8, I(r.choice([sym('w35_clientmove')] * 4 + [0]))); u.mem_write(0x7D6D04, I(sym('w35_postruncmd')))
    u.mem_write(0x7D6D4C, I(5))
    mv = bytearray(rnd(r, 0x240 * 8))
    for k in range(8): mv[0x240 * k + 0xE0:0x240 * k + 0xE4] = I(r.choice([-1, 0, 1, 2, 5, 11]))
    u.mem_write(SCRATCH + 0x18000, bytes(mv)); u.mem_write(SCRATCH + 0x20000, bytes(0x2000)); u.mem_write(SCRATCH + 0x30000, bytes(0xB800))
    fr = bytearray(rnd(r, 0xB4C)); fr[0xA:0xC] = struct.pack('<h', r.randrange(-2, 33))
    for o in (0x14C, 0x150, 0x154): fr[o:o + 4] = I(r.randrange(-100000, 100000))
    u.mem_write(SCRATCH + 0x1000, bytes(fr)); u.mem_write(SCRATCH + 0x2000, rnd(r, 0xB4C))
    cmd = bytearray(rnd(r, 0x34)); cmd[2] = r.choice([0, 1, 10, 50, 51, 100, 101, 200, 255, r.randrange(256)])
    u.mem_write(SCRATCH + 0x3000, bytes(cmd)); u.mem_write(SCRATCH + 0x3100, D(r.uniform(0, 5000)))
    return [SCRATCH + 0x1000, SCRATCH + 0x2000, SCRATCH + 0x3000, r.choice([0, 1]), SCRATCH + 0x3100, r.randrange(1 << 32)]
RUNOUT = [(SCRATCH + 0x2000, 0xB4C, 'bytes'), (SCRATCH + 0x3100, 8, 'bytes'), (SCRATCH + 0x7F00, 8, 'bytes'), (SCRATCH + 0x20000, 0x2000, 'bytes'),
          (SCRATCH + 0x30000, 0xB800, 'bytes'), (0x371FEC, 4, 'bytes'), (0x7D6D4C, 4, 'bytes'), (PMA, 0x240, 'bytes'), (PMA + 0x4190C, 0x34, 'bytes'),
          (PMA + 0x4B8A4, 0x100, 'bytes'), (PMA + 0x4BA64, 0x14, 'bytes')]
CASES += [
    dict(orig=0x032560, new='CL_RunUsercmd', args=_fresh(runcmd), out=RUNOUT, n=300),
]
