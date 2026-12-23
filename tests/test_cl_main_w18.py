import struct
from difftest import SCRATCH
from w18util import stub, stubc, clear_trace, TRACEOUT
from w5util import patch_printf, PRINTOUT
I = lambda *v: struct.pack('<%di' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
D = lambda *v: struct.pack('<%dd' % len(v), *v)
def cvar(u, addr, v): u.mem_write(addr + 12, F(v))
def adr(r):
    return I(r.choice([1, 3, 3])) + bytes(r.choice([10, 20]) for _ in range(4)) + bytes(10) + struct.pack('<H', 27015)
def readpackets(r, u):
    clear_trace(u); patch_printf(u)
    u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 3, 4, 5, 5])))
    demo = r.choice([0, 0, 1]); u.mem_write(0x785458, I(demo)); u.mem_write(0x785788, I(r.choice([0, 0, 1])))
    u.mem_write(0x74A290, D(r.uniform(0, 100))); u.mem_write(0x6CE0E0, D(r.uniform(0, 0.1)))
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt)); u.mem_write(0x781304, F(rt - r.choice([0, 1, 30, 70])))
    cvar(u, 0x371A3C, 60.0); cvar(u, 0x371A50, r.choice([0.0, 1.0]))
    k = r.choice([0, 1, 3, 5, 260])
    u.mem_write(0x6BA588, I(SCRATCH + 0x200)); u.mem_write(SCRATCH + 0x200, I(r.choice([-1, 0, 0])))
    u.mem_write(0x6BA590, I(r.choice([4, 8, 100])))
    u.mem_write(0x6BA5E0, adr(r)); u.mem_write(0x7812EC, adr(r))
    u.mem_write(SCRATCH + 0x300, b'1.2.3.4:5\0')
    stub(u, 0x022940, 1, [], [1] * k + [0]); stub(u, 0x06C7C0, 2, ['s0'], [1] * k + [0])
    stub(u, 0x027CE0, 3); stub(u, 0x06B3C0, 4, ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8', 's9'], [r.randrange(2) for _ in range(30)])
    stub(u, 0x06B520, 5, ['s0', 's1', 's4'], [SCRATCH + 0x300])
    stub(u, 0x06A2C0, 6, ['s0'], [r.randrange(2) for _ in range(30)])
    stub(u, 0x030260, 7, ['s0', 'm:0x748404', 'm:0x7812E0'])
    stub(u, 0x025BF0, 8); stub(u, 0x06B190, 9, ['ecx'], [r.randrange(2)])
    stub(u, 0x06AD60, 10, ['s0'], [r.randrange(2)]); stub(u, 0x06AE40, 11, ['s0'], [r.randrange(2)])
    stub(u, 0x0285F0, 12, ['s0', 's1']); stub(u, 0x028F20, 13); stub(u, 0x06B1B0, 14, ['edi']); stub(u, 0x067E60, 15)
    u.mem_write(0x748404, I(7)); u.mem_write(0x748524, I(1))
    return []
CASES = [
    dict(orig=0x028A40, new='CL_ReadPackets', args=readpackets, out=TRACEOUT + PRINTOUT + [(0x7812E0, 4, 'bytes'), (0x74A290, 16, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes')], n=1000),
]
