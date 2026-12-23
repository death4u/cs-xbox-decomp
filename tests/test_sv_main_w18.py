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
