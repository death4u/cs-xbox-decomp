import struct
from difftest import SCRATCH
from w18util import stub, clear_trace, TRACEOUT, fld1
I = lambda *v: struct.pack('<%di' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
D = lambda *v: struct.pack('<%dd' % len(v), *v)
CLIENTS = 0x0C100000      # client_t array (0x5010 each), outside the area difftest clears: written whole per case
CSIZE = 0x5010
def cvar(u, addr, v): u.mem_write(addr + 12, F(v))
def clients(r, u, n):
    u.mem_write(0x636CE4, I(CLIENTS)); u.mem_write(0x636CE8, I(n))
    u.mem_write(CLIENTS, b'\0' * CSIZE * n)
def cmdtimes(r, u):
    n = r.randrange(0, 6); clients(r, u, n)
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt))
    u.mem_write(0x551F68, D(rt - r.choice([0.0, 0.5, 1.0, 2.0])))
    cvar(u, 0x378788, r.choice([0.5, r.uniform(0, 2)]))
    for i in range(n):
        c = CLIENTS + CSIZE * i
        u.mem_write(c, I(r.choice([0, 1, 1]))); u.mem_write(c + 0xC, I(r.choice([0, 1, 1])))
        ct = r.choice([0.0, rt - r.uniform(0, 100)])
        u.mem_write(c + 0x2588, D(ct, r.uniform(-5, 105), r.uniform(0, 10)))
    return []
OUTC = [(CLIENTS + CSIZE * i + 0x2588, 24, 'bytes') for i in range(6)]
CASES = [
    dict(orig=0x0A1BD0, new='SV_CheckCmdTimes', args=cmdtimes, out=OUTC + [(0x551F68, 8, 'bytes')], n=500),
]
def adr(r):
    return I(r.choice([1, 3, 3, 3, 2])) + bytes(r.choice([10, 20]) for _ in range(4)) + bytes(10) + struct.pack('<H', r.choice([27015, 27016]))
def readpackets(r, u):
    clear_trace(u)
    n = r.randrange(0, 5); clients(r, u, n)
    k = r.randrange(0, 5)
    stub(u, 0x06C7C0, 1, ['s0'], [1] * k + [0]); stub(u, 0x09C4D0, 2, [], [r.choice([0, 0, 0, 1]) for _ in range(k)] + [0])
    stub(u, 0x09C590, 3); stub(u, 0x09BE50, 4)
    u.mem_write(0x6BA588, I(SCRATCH + 0x200)); u.mem_write(SCRATCH + 0x200, I(r.choice([-1, 0, 0])))
    u.mem_write(0x6BA5E0, adr(r))
    for i in range(n):
        c = CLIENTS + CSIZE * i
        u.mem_write(c, I(*[r.choice([0, 1, 1]) for _ in range(4)]))
        u.mem_write(c + 0x24, adr(r))
        u.mem_write(c + 0x1FFC, I(r.choice([0, 1]), r.choice([0, 1])))
    stub(u, 0x06A2C0, 5, ['s0', 'm:0x6CE0E0'], [r.randrange(2) for _ in range(20)])
    stub(u, 0x06AD60, 6, ['s0', 'm:0x748404'], [r.randrange(2) for _ in range(20)])
    stub(u, 0x06AE40, 7, ['s0'], [r.randrange(2) for _ in range(20)])
    stub(u, 0x0ABEC0, 8, ['esi', 'm:0x748404', 'm:0x748524', 'm:0x63B004'])
    stub(u, 0x09C280, 9, ['s0', 's1', 'm:0x6CDFEC'])
    u.mem_write(0x748404, I(5, 0)); u.mem_write(0x748524, I(3))
    u.mem_write(0x6CE0E0, D(r.uniform(0, 1)))
    return []
CASES += [
    dict(orig=0x09C680, new='SV_ReadPackets', args=readpackets, out=TRACEOUT + [(CLIENTS + CSIZE * i + 0x3590, 4, 'bytes') for i in range(5)] + [(0x63B004, 4, 'bytes'), (0x6CDFEC, 4, 'bytes')], n=1000),
]
