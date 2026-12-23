"""w21: client entities (cl_ents.c)"""
import struct
from test_cl_parse_w21 import _fresh, I, F
CASES = []
from w5util import st0_thunk, THUNK, ST0OUT
D = lambda v: struct.pack('<d', v)
def lerp(r, u):
    t = r.uniform(0, 1000)
    m0 = t - r.choice([0.0, r.uniform(0, 0.2), 0.05])
    m1 = r.choice([m0, m0 - r.uniform(0, 0.2), float('nan')])
    u.mem_write(0x74A280, D(m0) + D(m1) + D(t) + D(t - r.uniform(0, 0.1)))
    u.mem_write(0x78545C, I(r.choice([0, 0, 1]))); u.mem_write(0x785458, I(r.choice([0, 1])))
    u.mem_write(0x371944, F(r.choice([0.1, 0.0, 0.001, 0.0011, -1.0, r.uniform(0, 0.3), float('nan')])))
    st0_thunk(u, 0x026450)
    return []
CASES += [dict(orig=THUNK, new='w21_st0_CL_LerpPoint', args=_fresh(lerp), out=ST0OUT + [(0x74A280, 32, 'bytes')], n=300)]
