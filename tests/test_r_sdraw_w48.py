"""agent w48: R_StudioDrawModelEngine (engine r_studio.c entry point), every callee stubbed"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, logout
from w45util import big, bigout, bigreset
from test_r_studio_w48 import entity, rnd, HDR, ENT, N, PSTUDIOHDR, MDL
CLENTS = SCRATCH + 0x100000
def _drawmodel(r, u):
    entity(r, u); u.mem_write(HDR, rnd(r, 0xF4)); wr(u, HDR + 0xCC, 'i', r.choice([0, 1, 2]))
    wr(u, ENT + 0x70C, 'I', MDL)
    wr(u, ENT + 0x22A, 'i', r.choice([0, 17, 17, 19])); wr(u, ENT + 0x205, 'B', r.choice([0, 1, 5, 40]))
    wr(u, 0x778A5C, 'i', r.choice([1, 16, 32])); wr(u, 0x74A060, 'i', r.randrange(1000)); wr(u, 0x371CF0, 'i', r.choice([16, 64]))
    u.mem_write(0x74A2A0, rnd(r, 0x1B60 * 2))
    wr(u, ENT, 'i', r.choice([0, 3, -1])); wr(u, 0x551890, 'I', CLENTS); u.mem_write(CLENTS, rnd(r, 0x74C * 4))
    wr(u, ENT + 0x206, 'B', r.choice([0, 12, 4])); wr(u, ENT + 0x20E, 'h', r.randrange(-32768, 32767))
    wr(u, 0x378AC4, 'i', r.choice([0, 1]))
    s = Stubs(u); bigreset(u)
    s.add(0x048D60, ['s0'], eax=HDR); s.add(0x08C590, []); s.add(0x08BF60, [], eax=r.choice([0, 1, 1]))
    s.add(0x08D310, ['s0']); s.add(0x08CB50, []); s.add(0x08D1A0, []); s.add(0x090B10, []); s.add(0x090BE0, [])
    s.add(0x08FDA0, ['s0']); s.add(0x0907C0, []); s.add(0x08EED0, []); s.add(0x090D50, [])
    big(s, 0x08F830, ['s0', 's1*251', 0x378AC4 and 's0'], eax=r.randrange(3))
    return [r.choice([0, 1, 2, 3])]
CASES = [dict(orig=0x08F0A0, new='R_StudioDrawModelEngine', args=_drawmodel, ret='eax',
              out=[logout(16), bigout(0x400), (0x6A6180, 4, 'bytes'), (0x6A79E0, 4, 'bytes'), (0x4CCF5C, 4, 'bytes'), (0x4C7548, 4, 'bytes'),
                   (0x4D2F64, 4, 'bytes'), (PSTUDIOHDR, 4, 'bytes'), (0x378AC4, 4, 'bytes'), (CLENTS, 0x74C * 4, 'bytes')], n=N)]
