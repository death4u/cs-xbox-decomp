"""w53: the net graph's frame data, text fields, lerp times and SCR_NetGraph"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, fake
from w26util import snprintf_stub
CASES = []
CMD = SCRATCH + 0x10000; GRAPH = SCRATCH + 0x20000; LAT = SCRATCH + 0x30000; OUT = SCRATCH + 0x200; KB = SCRATCH + 0x300
def dstubs(u):
    s = Stubs(u); s.add(0x06F550, ['edx', 's0', 's1', 's2', 's3']); s.add(0x047060, ['s0', 's1', 's2$']); snprintf_stub(s, u); return s
def frames(r, u):
    inc = r.randrange(-3, 3000); backup = r.choice([16, 64, 7])
    wr(u, 0x781320, 'i', inc); wr(u, 0x371CF0, 'i', backup)
    wr(u, 0x3776C8, 'f', r.choice([64.0, 100.0, 30.0, r.uniform(0, 200)]))
    for k in range(backup):
        f = 0x74A2A0 + 0x1B60 * k
        wr(u, f, 'd', r.choice([-1.0, -3.0, r.uniform(0, 100), -2.0]))
        wr(u, f + 8, 'd', r.choice([r.uniform(0, 1.5), 1.0, 0.0, r.uniform(-0.2, 0.3)]))
        wr(u, f + 0x10, 'ii', r.choice([0, 0, 0, 1]), r.choice([0, 0, 1]))
        u.mem_write(f + 0x1B48, struct.pack('<9H', *[r.choice([0, r.randrange(0, 1500), r.randrange(0, 60)]) for _ in range(9)]))
def _fd(r, u):
    frames(r, u)
    u.mem_write(LAT, b'\x55' * 0x2000); u.mem_write(GRAPH, b'\x55' * 18 * 1024); u.mem_write(OUT, b'\x55' * 20)
    return [LAT, GRAPH, OUT, OUT + 4, OUT + 8, OUT + 12, OUT + 16]
CASES.append(dict(orig=0x06DD00, new='NetGraph_GetFrameData', args=_fd, out=[(LAT, 0x2000, 'bytes'), (GRAPH, 18 * 1024, 'bytes'), (OUT, 20, 'bytes')], n=100))
def cmdinfo(r, u):
    wr(u, 0x781330, 'i', r.randrange(-3, 3000))
    for i in range(1024): wr(u, CMD + 12 * i, 'fii', r.choice([r.uniform(0, 4), 0.0, r.uniform(0, 0.5), 1.0, -0.1]), r.choice([0, r.randrange(0, 400)]), r.choice([0, 1, 1]))
def _dt(r, u):
    dstubs(u); cmdinfo(r, u)
    u.mem_write(0x440BB8, bytes(r.getrandbits(8) for _ in range(72))); u.mem_write(0x378870, bytes(r.getrandbits(8) for _ in range(8)))
    wr(u, 0x371B38, 'f', r.choice([30.0, 100.0, 101.7]))
    return [r.randrange(-20, 20), r.randrange(-20, 400), r.randrange(0, 640), r.randrange(-20, 480), 0, CMD, r.randrange(-60, 600), r.choice([0, 1, 5, 8, 20, 30, -2])]
CASES.append(dict(orig=0x06DA10, new='NetGraph_DrawTimes', args=_dt, out=[logout(0x60)], n=200))
def tf_state(r, u):
    wr(u, 0x6CE0E0, 'd', r.choice([0.0, 0.016, 0.033, r.uniform(0, 0.2), -0.05]))
    wr(u, 0x371C3C, 'f', r.choice([0.0, 20.0, 60.0, 101.0]))
    wr(u, 0x3776C8, 'f', r.choice([64.0, 100.0, r.uniform(0, 200)]))
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); n = r.randrange(0, 4); wr(u, 0x636CE8, 'i', n); wr(u, 0x636CE4, 'I', SCRATCH + 0x40000)
    for i in range(n):
        c = SCRATCH + 0x40000 + 0x5010 * i
        wr(u, c, 'i', r.choice([0, 1, 1])); wr(u, c + 0x24, 'i', r.choice([0, 1, 0])); wr(u, c + 0x253C, 'f', r.uniform(0, 1e4)); wr(u, c + 0x2324, 'f', r.uniform(0, 1e4))
    wr(u, 0x781320, 'i', r.randrange(-3, 3000)); wr(u, 0x440BB0, 'i', r.randrange(0, 500))
    wr(u, 0x7812E8 + 0x2304, 'f', r.uniform(0, 30)); wr(u, 0x7812E8 + 0x251C, 'f', r.uniform(0, 30))
    u.mem_write(GRAPH, bytes(r.getrandbits(8) for _ in range(18 * 1024)))
def _tf(r, u):
    dstubs(u); cmdinfo(r, u); tf_state(r, u)
    wr(u, OUT, 'f', r.choice([0.0, 0.016, r.uniform(0, 0.2), -0.1]))
    return [OUT, r.randrange(0, 600), r.choice([1, 2, 3, 4, 0]), r.randrange(0, 480), GRAPH, CMD, r.choice([0, 1, 5, 8, -1]),
            f2i(r.choice([0.0, r.uniform(0, 8000), r.uniform(0, 500), 100.0])), r.randrange(0, 100), r.randrange(0, 100)]
CASES.append(dict(orig=0x06DFE0, new='NetGraph_DrawTextFields', args=_tf, orig_regs={'ecx': 0, 'ebx': 1},
                  out=[(OUT, 4, 'bytes'), (0x440BB0, 4, 'bytes'), (0x372A08, 12, 'bytes'), (0x551960, 4, 'bytes'), logout(0x10)], n=300))
def _ng(r, u):
    s = dstubs(u); frames(r, u); cmdinfo(r, u); tf_state(r, u)
    inc = r.randrange(-3, 3000); wr(u, 0x781320, 'i', inc)
    wr(u, KB, 'iii', 0, 0, r.choice([0, 1, 2, 3]))
    wr(u, 0x7D6CE4, 'I', r.choice([0, fake(0), fake(0)])); s.add(fake(0), ['s0$'], eax=r.choice([0, KB, KB]))
    wr(u, 0x3787E4, 'f', r.choice([0.0, 1.0, 2.0, 3.0, 2.5, 4.0])); wr(u, 0x37880C, 'f', r.choice([0.0, -1.0, 1.0, 5.0, 0.5, 20.0]))
    wr(u, 0x3787F8, 'f', r.choice([0.0, 3.0, 10.0, 30.0, 2000.0])); wr(u, 0x378820, 'f', r.choice([0.0, 1.0, 2.0]))
    wr(u, 0x6CE2BC, 'ii', r.choice([640, 30, 15, 0]), r.choice([480, 100]))
    wr(u, 0x448A70, 'f', r.uniform(0, 50)); wr(u, 0x448AB8, 'f', r.uniform(0, 50)); wr(u, 0x448AC0, 'f', r.uniform(0, 0.1))
    u.mem_write(0x378858, bytes(r.getrandbits(8) for _ in range(0x20))); u.mem_write(0x440BB8, bytes(r.getrandbits(8) for _ in range(72)))
    wr(u, 0x371B38, 'f', r.choice([30.0, 100.0]))
    # the command ring and the latency/graph rings are filled by the function (from cl.commands and cl.frames)
    for k in range(64):
        wr(u, 0x7658A0 + 0x4C * k + 0x3C, 'fiii', r.choice([r.uniform(0, 4), 0.0, r.uniform(0, 0.5), -0.1]), 0, r.choice([0, 1, 0]), r.choice([0, r.randrange(0, 400)]))
    return []
NGOUT = [(0x448A70, 0x58, 'bytes'), (0x440BB0, 4, 'bytes'), (0x551E70, 4, 'bytes'), (0x37880C, 4, 'bytes'), (0x372A08, 12, 'bytes'),
         (0x448B40, 12 * 1024, 'bytes'), (0x44BB40, 18 * 1024, 'bytes'), (0x450340, 8 * 1024, 'bytes'), logout(0x60)]
CASES.append(dict(orig=0x06E4B0, new='SCR_NetGraph', args=_ng, out=NGOUT, n=300))
