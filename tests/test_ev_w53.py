"""w53: EV_PlayReliableEvent, EV_Playback, EV_SV_Playback"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
CASES = []
CL = SCRATCH + 0x20000; ED = SCRATCH + 0x10000; ARGS = SCRATCH + 0x100; MSGD = SCRATCH + 0x4000; V = SCRATCH + 0x200
def evargs(r): return struct.pack('<ii9fiffiiii', r.randrange(4), r.randrange(30), *[r.uniform(-500, 500) for _ in range(9)], r.randrange(2), r.uniform(-1, 1), r.uniform(-1, 1), r.randrange(-9, 9), r.randrange(9), r.randrange(2), r.randrange(2))
def _rel(r, u):
    s = Stubs(u); s.add(0x044840, ['s0*72', 's1*72', 's2', 'esi', 'eax']); s.add(0x06A910, ['s0', 's1+0x10*4'])
    wr(u, 0x551F1C, 'I', 0x12345678)
    u.mem_write(CL, bytes(0x5010)); wr(u, CL + 0x2548, 'i', r.choice([0, 0, 0, 1]))
    wr(u, CL + 0x7C, 'IiIii', 0, 1, MSGD, r.choice([100, 4000]), r.choice([0, 0, 50, 99, 3990])); u.mem_write(MSGD, bytes(r.getrandbits(8) for _ in range(256)))
    u.mem_write(ARGS, evargs(r))
    return [CL, r.randrange(0, 600), r.randrange(0, 1100), f2i(r.choice([0.0, 0.0, 0.5, 1.237, -0.01, 3.0])), ARGS]
CASES.append(dict(orig=0x0787B0, new='EV_PlayReliableEvent', args=_rel, orig_regs={'ecx': 0}, out=[(CL + 0x7C, 20, 'bytes'), (MSGD, 256, 'bytes'), (CL + 0x8C, 4, 'bytes'), logout(8)], n=300))
EDS = [ED + 0x400 * i for i in range(6)]
def world(r, u):
    s = Stubs(u)
    s.add(0x1A74B0, ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8', 's9', 's10', 's11'])
    s.add(0x09D170, ['esi*12'], eax=r.randrange(100))
    mc = r.choice([0, 1, 2])
    s.add(0x096280, ['s0', 'eax', 'edx'], fn=lambda uc, rg, esp: (struct.unpack('<I', uc.mem_read(esp + 4, 4))[0] >> 4) & 1 if mc == 2 else mc)
    s.add(0x07BA60, ['ecx'], eax=r.choice([0, 1, 2, 5, 40]))
    s.add(0x0787B0, ['ecx', 's0', 's1', 's2', 's3*72'])
    s.add(0x05BD30, ['s0$', 's1'])
    wr(u, 0x7D6D4C, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x551ECC, 'i', r.choice([0, 1, 2]))
    n = r.randrange(0, 5); wr(u, 0x636CE4, 'Ii', CL, n)
    for e in EDS:
        u.mem_write(e, bytes(0x400)); wr(u, e + 0x88, 'fff', *[r.uniform(-99, 99) for _ in range(3)]); wr(u, e + 0xD0, 'fff', *[r.uniform(-99, 99) for _ in range(3)])
        wr(u, e + 0x224, 'i', r.choice([0, 0x4000, 0x4001])); wr(u, e + 0x2C0, 'i', r.choice([0, 0, 1, 2, 3]))
    for i in range(4):
        c = CL + 0x5010 * i; u.mem_write(c, bytes(0x5010))
        wr(u, c, 'iiii', *[r.choice([1, 1, 1, 0]) for _ in range(4)]); wr(u, c + 0x2548, 'i', r.choice([0, 0, 0, 1]))
        wr(u, c + 0x4B9C, 'I', r.choice(EDS)); wr(u, c + 0x4EFC, 'i', r.randrange(2))
        for j in range(64):
            if r.random() < 0.5: wr(u, c + 0x359C + 0x58 * j, 'Hhh', r.choice([0, 3, 7, 7]), 5, r.choice([0, 1, 2, 5, -1]))
    wr(u, 0x6CDFEC, 'I', r.choice([CL, CL + 0x5010, 0]))
    for i in range(256): wr(u, 0x620B1C + 16 * i, 'I', r.choice([0, 1, 1]))
    wr(u, V, 'fff', *r.choice([[0.0] * 3, [1.0, 2.0, 3.0], [0.0, 0.0, -0.0]])); wr(u, V + 0x10, 'fff', *r.choice([[0.0] * 3, [4.0, 5.0, 6.0]]))
def playargs(r):
    return [r.choice([0, 0, 1, 2, 4, 8, 8, 0x10, 0x40, 0xD, 0x1A, 0xF]), r.choice([0, 0, 0, 1, 2, 3, 4])] + [r.choice([0, 3, 7, 7, 255, 256, 1000]), f2i(r.uniform(0, 2)), V, V + 0x10, f2i(1.5), f2i(-2.5), 7, 8, 1, 0]
CLOUT = [(CL, 0x5010 * 4, 'bytes'), logout(0x40)]
def _play(r, u):
    world(r, u); a = playargs(r); a[1] = [0, EDS[0], EDS[1], EDS[2], EDS[3]][a[1] % 5] if a[1] < 5 else 0; return a
CASES.append(dict(orig=0x0789D0, new='EV_Playback', args=_play, out=CLOUT, n=600))
def _svplay(r, u):
    world(r, u); a = playargs(r); a[1] = r.choice([-1, 0, 1, 3, 5]); return a
CASES.append(dict(orig=0x078E00, new='EV_SV_Playback', args=_svplay, orig_regs={'ecx': 0, 'eax': 1}, out=CLOUT, n=400))
