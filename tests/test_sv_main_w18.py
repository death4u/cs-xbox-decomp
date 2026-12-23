import struct
from difftest import SCRATCH
from w18util import stub, stubc, clear_trace, TRACEOUT, fld1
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
    clear_trace(u)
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
    stub(u, 0x06C7C0, 1, ['s0'], [1] * k + [0]); stubc(u, 0x09C4D0, 'SV_FilterPacket', 2, [], [r.choice([0, 0, 0, 1]) for _ in range(k)] + [0])
    stubc(u, 0x09C590, 'SV_SendBan', 3); stub(u, 0x09BE50, 4)
    u.mem_write(0x6BA588, I(SCRATCH + 0x200)); u.mem_write(SCRATCH + 0x200, I(r.choice([-1, 0, 0])))
    u.mem_write(0x6BA5E0, adr(r))
    for i in range(n):
        c = CLIENTS + CSIZE * i
        u.mem_write(c, I(*[r.choice([0, 1, 1]) for _ in range(4)]))
        u.mem_write(c + 0x24, adr(r))
        u.mem_write(c + 0x1FFC, I(r.choice([0, 1]), r.choice([0, 1])))
    stub(u, 0x06A2C0, 5, ['s0', 'm:0x6CE0E0'], [r.randrange(2) for _ in range(20)])
    stubc(u, 0x06AD60, 'Netchan_CopyNormalFragments', 6, ['s0', 'm:0x748404'], [r.randrange(2) for _ in range(20)])
    stub(u, 0x06AE40, 7, ['s0'], [r.randrange(2) for _ in range(20)])
    stub(u, 0x0ABEC0, 8, ['esi', 'm:0x748404', 'm:0x748524', 'm:0x63B004'])
    stub(u, 0x09C280, 9, ['s0', 's1', 'm:0x6CDFEC'])
    u.mem_write(0x748404, I(5, 0)); u.mem_write(0x748524, I(3))
    u.mem_write(0x6CE0E0, D(r.uniform(0, 1)))
    return []
CASES += [
    dict(orig=0x09C680, new='SV_ReadPackets', args=readpackets, out=TRACEOUT + [(CLIENTS + CSIZE * i + 0x3590, 4, 'bytes') for i in range(5)] + [(0x63B004, 4, 'bytes'), (0x6CDFEC, 4, 'bytes')], n=1000),
]
def filterpacket(r, u):
    clear_trace(u)
    n = r.randrange(0, 8); u.mem_write(0x6391A0, I(n))
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt))
    u.mem_write(0x6BA5E0, adr(r))
    for i in range(n + 1):
        mask = r.choice([0xFFFFFFFF, 0x00FFFFFF, 0])
        cmp = r.choice([-1, struct.unpack('<I', bytes(r.choice([10, 20]) for _ in range(4)))[0] & mask])
        u.mem_write(0x6391C0 + 16 * i, struct.pack('<II', mask & 0xFFFFFFFF, cmp & 0xFFFFFFFF) + F(r.choice([0.0, rt - 1, rt, rt + 1]), r.uniform(0, 5)))
    cvar(u, 0x379664, r.choice([0.0, 1.0, 2.7]))
    return []
def sendban(r, u):
    clear_trace(u)
    u.mem_write(0x6BA5E0, adr(r))
    u.mem_write(0x6BA584, I(r.choice([0, 2, 3])))
    u.mem_write(0x6BA590, I(r.randrange(0, 20)))
    stub(u, 0x06CC70, 1, ['ebx', 's0', 'ecx', 's1', 's2', 's3', 's4', 's5'])
    return []
CASES += [
    dict(orig=0x09C4D0, new='SV_FilterPacket', args=filterpacket, ret='eax', out=[(0x6391A0, 4, 'bytes'), (0x6391C0, 0x90, 'bytes')], n=1000),
    dict(orig=0x09C590, new='SV_SendBan', args=sendban, out=TRACEOUT + [(0x6BA580, 0x20, 'bytes'), (0x6BA600, 0x60, 'bytes')], n=100),
]
def timeouts(r, u):
    clear_trace(u)
    n = r.randrange(0, 6); clients(r, u, n)
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt)); cvar(u, 0x379768, r.choice([60.0, 1.5]))
    for i in range(n):
        c = CLIENTS + CSIZE * i
        u.mem_write(c, I(*[r.choice([0, 1, 1]) for _ in range(4)]))
        u.mem_write(c + 0x2548, I(r.choice([0, 0, 1]))); u.mem_write(c + 0x4D10, b'pl%d\0' % i)
        u.mem_write(c + 0x3C, F(rt - r.choice([0, 1, 1.5, 59, 61, 100])))
    stub(u, 0x0EFD80, 1, ['s0'], [r.choice([0, 0, 1]) for _ in range(n)] + [0])
    stub(u, 0x05C460, 2, ['z0', 's1']); stub(u, 0x05C600, 3, ['s0', 's1', 'z2'])
    return []
CASES += [dict(orig=0x09C860, new='SV_CheckTimeouts', args=timeouts, out=TRACEOUT, n=500)]
