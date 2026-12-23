"""w40: crc.c CRC32_ProcessBuffer, COM_BlockSequenceCRCByte; md5.c MD5Update/Final/Transform, MD5_Hash_File"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake
from w8util import W8Stubs
from w14util import Strs
from w34util import FakeFS
CASES = []
O = SCRATCH + 0x5000; B = SCRATCH + 0x6000
def rb(r, n): return bytes(r.randrange(256) for _ in range(n))
def _pb(r, u):
    u.mem_write(B, rb(r, 0x400)); wr(u, O, 'I', r.randrange(1 << 32))
    return [O, B + r.randrange(8), r.choice([0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 100, 513])]
CASES.append(dict(orig=0x040F20, new='CRC32_ProcessBuffer', args=_pb, out=[(O, 4, 'bytes')], n=300))
def _seq(r, u):
    st = W8Stubs(u); st.add(0x0AC090, ['s0$']); u.mem_write(B, rb(r, 0x100))
    return [B + r.randrange(4), r.choice([0, 1, 3, 4, 59, 60, 61, 64, 200]), r.choice([0, 1, 254, 255, 1019, 1020, r.randrange(1 << 31)])]
CASES.append(dict(orig=0x041120, new='COM_BlockSequenceCRCByte', args=_seq, orig_regs={'edx': 1, 'ecx': 2}, ret='eax_lo8', out=[logout(2)], n=300))
def _ctx(r, u):
    u.mem_write(O, rb(r, 0x58)); wr(u, O + 0x10, 'II', r.choice([0, r.randrange(1 << 32), 0xFFFFFF00 + r.randrange(256)]), r.randrange(1 << 32))
def _upd(r, u):
    _ctx(r, u); u.mem_write(B, rb(r, 0x400))
    return [O, B + r.randrange(4), r.choice([0, 1, 5, 63, 64, 65, 100, 128, 200, 700])]
CASES.append(dict(orig=0x041220, new='MD5Update', args=_upd, orig_regs={'eax': 1}, out=[(O, 0x58, 'bytes')], n=300))
def _fin(r, u): _ctx(r, u); u.mem_write(B, rb(r, 16)); return [B + r.randrange(2), O]
CASES.append(dict(orig=0x041320, new='MD5Final', args=_fin, orig_regs={'eax': 0, 'ebx': 1}, out=[(O, 0x58, 'bytes'), (B, 20, 'bytes')], n=300))
def _tr(r, u): u.mem_write(O, rb(r, 16)); u.mem_write(B, rb(r, 64)); return [O, B]
CASES.append(dict(orig=0x041400, new='MD5Transform', args=_tr, orig_regs={'eax': 1}, out=[(O, 16, 'bytes')], n=100))
CACHE = SCRATCH + 0x2E00
def _hash(r, u):
    s = Strs(u); st = W8Stubs(u)
    files = {'a.wav': rb(r, r.choice([0, 1, 100, 1024, 1025, 3000])), 'b.bsp': rb(r, 2049)}
    fs = FakeFS(st, u, files=files)
    eof = r.choice([0, 0, 1]); ok = r.choice([1, 1, 0])
    st.add(fake(40 + 0x48 // 4), ['ecx', 's0'], retn=4, eax=ok)
    st.add(fake(40 + 0x50 // 4), ['ecx', 's0'], retn=4, eax=eof)
    wr(u, 0x438C2C, 'I', CACHE); wr(u, CACHE, 'I', CACHE + 8)
    for k in range(16): wr(u, CACHE + 8 + 4 * k, 'I', fake(100 + k))
    st.add(fake(100 + 9), ['ecx', 's0'], retn=4)
    u.mem_write(O, rb(r, 16)); u.mem_write(B, rb(r, 16))
    return [O, s.add(r.choice(['a.wav', 'b.bsp', 'missing'])), r.randrange(2), B]
CASES.append(dict(orig=0x041C70, new='MD5_Hash_File', args=_hash, orig_regs={'edx': 1}, ret='eax', out=[(O, 16, 'bytes'), logout(40)], n=120))
