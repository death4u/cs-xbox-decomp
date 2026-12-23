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
