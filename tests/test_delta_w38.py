"""w38: delta.c leftovers"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout
from w8util import W8Stubs
CASES = []
N = SCRATCH + 0x20000
def lst(r, u, g, extra):
    st = W8Stubs(u); st.add(0x22C609, ['s0'])
    prev = 0
    for k in range(r.choice([0, 1, 3])):
        a = N + 0x100 * k; wr(u, a, 'III', prev, 0x1000 + k, 0); prev = a
        if extra:
            d = a + 0x40; wr(u, a + 8, 'I', r.choice([0, d, d])); wr(u, d, 'i', r.choice([0, 1])); wr(u, d + 0x2C, 'I', 0x2000 + k)
    wr(u, g, 'I', prev)
    return []
CASES.append(dict(orig=0x044F60, new='DELTA_ClearEncoders', args=lambda r, u: lst(r, u, 0x551940, 0), out=[(0x551940, 8, 'bytes'), logout(0x10)], n=50))
CASES.append(dict(orig=0x045770, new='DELTA_ClearDefinitions', args=lambda r, u: lst(r, u, 0x55193C, 0), out=[(0x55193C, 4, 'bytes'), logout(0x10)], n=50))
CASES.append(dict(orig=0x046000, new='DELTA_ClearRegistrations', args=lambda r, u: lst(r, u, 0x551944, 1), out=[(0x551944, 4, 'bytes'), (N, 0x400, 'bytes'), logout(0x10)], n=100))
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
D = SCRATCH + 0x30000; P = SCRATCH + 0x31000
NAMES = ['origin[0]', 'angles[1]', 'Health', 'modelindex', 'frame', '']
def mkdelta(r, u):
    n = r.choice([0, 1, 4, 6]); wr(u, D + 4, 'i', n); wr(u, D + 0x2C, 'I', P)
    for i in range(n):
        u.mem_write(P + 0x44 * i, bytes(r.randrange(256) for _ in range(0x44)))
        u.mem_write(P + 0x44 * i + 4, (r.choice(NAMES) + '\0').encode().ljust(32, b'\0'))
    return n
def _find(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); mkdelta(r, u)
    return [D, s.add(r.choice(NAMES + ['ORIGIN[0]', 'health', 'nope']))]
CASES.append(dict(orig=0x043DA0, new='DELTA_FindField', args=_find, orig_regs={'eax': 0}, ret='eax', out=[PBUF_OUT], n=200))
def _set(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); mkdelta(r, u)
    return [D, s.add(r.choice(NAMES + ['ORIGIN[0]', 'nope']))]
CASES.append(dict(orig=0x043F00, new='DELTA_SetField', args=_set, out=[(P, 0x44 * 6, 'bytes'), PBUF_OUT], n=100))
CASES.append(dict(orig=0x043F20, new='DELTA_UnsetField', args=_set, out=[(P, 0x44 * 6, 'bytes'), PBUF_OUT], n=100))
def _byidx(r, u):
    n = mkdelta(r, u); return [D, r.randrange(max(n, 1))]
CASES.append(dict(orig=0x043F40, new='DELTA_SetFieldByIndex', args=_byidx, out=[(P, 0x44 * 6, 'bytes')], n=50))
CASES.append(dict(orig=0x043F60, new='DELTA_UnsetFieldByIndex', args=_byidx, out=[(P, 0x44 * 6, 'bytes')], n=50))
