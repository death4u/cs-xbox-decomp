"""w26: info.c (\\key\\value strings)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT, run_str
CASES = []
BUF = SCRATCH + 0x30000
KEYS = ['name', 'model', 'team', 'rate', 'topcolor', '*hltv', '*sid', 'cl_lw', 'x', 'longkey' * 5, '', 'Name', '_pw', 'mo']
VALS = ['Player', 'gign', '10000', 'CT', 'v' * 60, '1', '', 'Hello World', 'MiXeD\x01\x7fÿ']
def info(r, n=None):
    n = r.randrange(0, 12) if n is None else n
    s = ''.join('\\' + r.choice(KEYS) + '\\' + r.choice(VALS) for _ in range(n))
    if r.random() < 0.1: s = s[1:]
    if r.random() < 0.1: s += '\\' + r.choice(KEYS)
    if r.random() < 0.05: s += '\\'
    return s.encode('latin-1')
def setbuf(r, u, size=0x800):
    s = info(r); u.mem_write(BUF, (s + b'\0').ljust(size, b'\x5A')); return BUF
OUTB = [(BUF, 0x800, 'bytes')]
def _vfk(r, u):
    s = Strs(u); setbuf(r, u); wr(u, 0x43EA18, 'i', r.randrange(-2, 6))
    return [BUF, s.add(r.choice(KEYS))]
CASES.append(dict(run=run_str, orig=0x065290, new='Info_ValueForKey', args=_vfk, out=[(0x43E218, 0x804, 'bytes')], n=400))
def _rk(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); setbuf(r, u)
    return [BUF, s.add(r.choice(KEYS + ['a\\b']))]
CASES.append(dict(orig=0x065390, new='Info_RemoveKey', args=_rk, out=OUTB + [PBUF_OUT], n=400))
def _rpk(r, u):
    setbuf(r, u); return [BUF, ord(r.choice('*_nmxt'))]
CASES.append(dict(orig=0x0654B0, new='Info_RemovePrefixedKeys', args=_rpk, orig_regs={'esi': 0, 'ebx': 1}, out=OUTB, n=300))
def _imp(r, u):
    s = Strs(u); return [s.add(r.choice(KEYS + ['bottomcolor', 'cl_updaterate', 'cl_lc', '*tracker', 'cl_l']))]
CASES.append(dict(orig=0x065540, new='Info_IsKeyImportant', args=_imp, orig_regs={'edi': 0}, ret='eax', n=200))
def _large(r, u):
    setbuf(r, u); u.mem_write(0x43EA20, b'\x33' * 256); return [BUF]
CASES.append(dict(orig=0x065630, new='Info_FindLargestKey', args=_large, orig_regs={'ecx': 0}, ret='eax', out=[(0x43EA20, 256, 'bytes')], n=300))
def _set(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); setbuf(r, u)
    st.add(0x22CD95, ['s0'], fn=lambda uc, rg, esp: (lambda c: c + 32 if 65 <= c <= 90 else c)(struct.unpack('<i', uc.mem_read(esp + 4, 4))[0]))
    u.mem_write(0x43EA20, b'\0' * 256)
    return [BUF, s.add(r.choice(KEYS + ['a\\b', 'q"', 'k' * 130])), s.add(r.choice(VALS + ['a\\b', 'q"', 'k' * 130, 'TEAM'])),
            r.choice([32, 64, 100, 256, 512, 1024])]
CASES.append(dict(orig=0x065760, new='Info_SetValueForStarKey', args=_set, out=OUTB + [PBUF_OUT], n=600))
def _set2(r, u):
    a = _set(r, u); return a
CASES.append(dict(orig=0x0659B0, new='Info_SetValueForKey', args=_set2, orig_regs={'eax': 1}, out=OUTB + [PBUF_OUT], n=300))
def _print(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); setbuf(r, u); return [BUF]
CASES.append(dict(orig=0x0659E0, new='Info_Print', args=_print, orig_regs={'ecx': 0}, out=[PBUF_OUT], n=300))
