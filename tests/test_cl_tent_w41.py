"""w41: CL_ParseTEnt - every TE_ type with a random payload: the efx_api_t entries and the direct callees logged"""
import struct, zlib
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, fake, cstr
from test_cl_parse_w21 import _fresh
from w11util import set_msg, MSGOUT
EFX = 0x371448
MYLOG = SCRATCH + 0x20000          # dword count, then 0x80-byte records
DLB, ELB = SCRATCH + 0x3000, SCRATCH + 0x3040
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
D, P, B = 'd', 'p', 'b'
SLOTS = {1: [P], 2: [P, P, D, D], 3: [P, D, D, D, D], 4: [P, P, D, D], 5: [P, P, P, D, D, D, D, B], 6: [P, P, D, D, D, D],
         7: [P, P, D, D, D, D], 8: [P], 11: [D, D, D], 12: [P] + [D] * 5, 13: [P], 14: [P, D, D], 15: [P, D, D, D], 16: [P, D],
         17: [P], 18: [P, P, P, D, D, 'p4'], 21: [P, D, D, D], 23: [P, D, D], 25: [D] * 4, 26: [P, P, D, D, D, D], 27: [P],
         28: [P, D, D, D], 31: [P, P, D, D], 32: [P, P], 33: [P, D, D, D], 36: [P, P] + [D] * 5, 37: [D, D, D], 38: [D, D],
         39: [P, P] + [D] * 4, 40: [D, P, P] + [D] * 7, 42: [P, P] + [D] * 5, 43: [P, P], 44: [P, P, D, D, D, B, D], 46: [P],
         47: [P] + [D] * 4, 48: [P, P, P, D, D, D], 50: [P, P] + [D] * 7, 51: [D], 53: [D, D, D, P, D], 54: [D] * 4, 55: [D],
         56: [D, P, P] + [D] * 11, 57: [D, P] + [D] * 11, 58: [D] * 13, 59: [D] * 8, 60: [D], 61: [P, P] + [D] * 6,
         62: [P, P] + [D] * 11, 63: [D] * 13, 64: [D], 65: [D]}
def logger(k, spec, ret=None):
    """fn for Stubs.add: one record (stub id, then each argument: dword, low byte, 12 bytes at a pointer, register)"""
    def fn(uc, regs, esp):
        rec = struct.pack('<I', k)
        st = 0
        for a in spec:
            if a in regs: v = regs[a]
            elif a.startswith('ecx*'): rec += bytes(uc.mem_read(regs['ecx'], 12)); continue
            else:
                v = struct.unpack('<I', uc.mem_read(esp + 4 + 4 * st, 4))[0]; st += 1
            if a == P: rec += bytes(uc.mem_read(v, 12))
            elif a == 'p4': rec += bytes(uc.mem_read(v, 4))
            elif a == B: rec += bytes([v & 0xFF])
            elif a == '$': rec += struct.pack('<I', zlib.crc32(cstr(uc, v)))
            else: rec += struct.pack('<I', v)
        n = struct.unpack('<I', uc.mem_read(MYLOG, 4))[0]
        if n < 0x20: uc.mem_write(MYLOG + 4 + 0x80 * n, rec[:0x80].ljust(0x80, b'\0'))
        uc.mem_write(MYLOG, struct.pack('<I', n + 1))
        return ret(uc) if callable(ret) else ret
    return fn
VALID = list(range(0, 16)) + list(range(17, 26)) + list(range(27, 32)) + list(range(98, 128))
RNG = [(0x551EC0, 8, 'bytes'), (0x49EEB8, 0x80, 'bytes')]
PLAYERS = 0x779384
def tent(r, u, types=None):
    u.mem_write(MYLOG, b'\0' * (4 + 0x80 * 0x20))
    s = Stubs(u)
    for k, spec in SLOTS.items():
        a = fake(k); wr(u, EFX + 4 * k, 'I', a)
        ret = {64: DLB, 65: ELB, 51: r.randrange(300), 48: 0, 50: 0}.get(k, r.randrange(1 << 32))
        s.add(a, [], fn=logger(k, spec, ret))
    s.add(0x037A50, [], fn=logger(100, [P, D, D], r.choice([0, 0x1234])))
    s.add(0x038220, [], fn=logger(101, [P, P, B, B, B, D]))
    s.add(0x038260, [], fn=logger(102, [P, P, B, B, B, D]))
    s.add(0x038310, [], fn=logger(103, []))
    s.add(0x033DA0, [], fn=logger(104, [], r.choice([0, 1])))
    s.add(0x0AC090, [], fn=logger(105, ['$', D]))
    s.add(0x100F10, [], fn=logger(106, [D, D, D, 'ecx*12', D, D, D, D]))
    s.add(0x0438C0, [], fn=logger(107, [D, D, D, 'ecx'], r.choice([0, 0x5678])))
    s.add(0x053FE0, [], fn=logger(108, [D, D, D, 'ebx', 'ecx*12', 'eax']))
    # the random generator, cl.time, the sounds and sprites of the temp entities, r_decals, cl.max_edicts, the entities
    wr(u, 0x551EC0, 'ii', r.randrange(-5, 1 << 30), r.choice([0, r.randrange(1, 1 << 30)])); u.mem_write(0x49EEB8, rnd(r, 0x80))
    wr(u, 0x74A290, 'd', r.uniform(0, 3000)); u.mem_write(0x748674, rnd(r, 49 * 4))
    wr(u, 0x377304, 'f', r.choice([0.0, 1.0, 1.0])); wr(u, 0x749D40, 'i', r.choice([0, 100, 900, 1 << 15]))
    wr(u, 0x551890, 'I', r.randrange(1 << 31)); wr(u, 0x771224, 'i', r.randrange(-1, 3))
    wr(u, 0x551ED8, 'I', SCRATCH + 0x3100); wr(u, SCRATCH + 0x310C, 'f', r.choice([0.0, 1.0]))
    u.mem_write(DLB, rnd(r, 0x40)); u.mem_write(ELB, rnd(r, 0x40))
    t = r.choice(types or VALID + [16, 26, 50, 97, 128, 200, 255])
    data = bytearray(rnd(r, r.choice([90, 90, 90, 90, 0, 3, 7, 12, 20, 30])))
    if t == 98 and len(data) > 16: data[16] = r.choice([0, 1, 2, 3, 4])
    if t == 112 and len(data) > 0:
        data[0] = r.choice([0, 1, 2, 3, 17, 18, 255])
        for i in range(17): wr(u, PLAYERS + 0x24C * i + 0xA0, 'I', 0)
        c, w = SCRATCH + 0x4000, SCRATCH + 0x4200
        if data[0] in (1, 2, 3): wr(u, PLAYERS + 0x24C * (data[0] - 1) + 0xA0, 'I', r.choice([0, c, c, c]))
        u.mem_write(c, rnd(r, 0xA4))
        wr(u, c + 0x9C, 'I', r.choice([0, 0x9999, 0x9999, 0x9999])); wr(u, c + 0x98, 'I', r.choice([0, w, w, w]))
        u.mem_write(c + 0x50, bytes([r.choice([0, 4, 0xFF, 0xFB])])); wr(u, c + 0x44, 'i', r.choice([3, 3, 3, 1]))
        wr(u, c + 0x8C, 'i', r.choice([0, 1, 1, 1])); wr(u, w + 0x14, 'i', r.choice([0, 1, 5, 300]))
    if len(data) >= 9 and t in (109, 13, 104, 118): data[r.choice([6, 7, 8])] &= 0x03
    set_msg(u, (bytes([t]) if r.random() > 0.02 else b'') + bytes(data), bitreading=False)
    return []
OUT = [(MYLOG, 4 + 0x80 * 0x20, 'bytes'), (DLB, 0x40, 'bytes'), (ELB, 0x40, 'bytes'), (SCRATCH + 0x4090, 4, 'bytes')] + RNG + MSGOUT
CASES = [dict(orig=0x0386A0, new='CL_ParseTEnt', args=_fresh(tent), out=OUT, n=6000)]
import os
if os.environ.get('W41TYPES'):
    TY = [int(x) for x in os.environ['W41TYPES'].split(',')]
    CASES = [dict(orig=0x0386A0, new='CL_ParseTEnt', args=_fresh(lambda r, u: tent(r, u, TY)), out=OUT, n=400)]
from w3lib import f2i
ENT, XF = SCRATCH + 0x1000, SCRATCH + 0x2000
def fxt(r, u):
    wr(u, 0x551EC0, 'ii', r.randrange(-5, 1 << 30), r.choice([0, r.randrange(1, 1 << 30)])); u.mem_write(0x49EEB8, rnd(r, 0x80))
    u.mem_write(ENT, rnd(r, 0x74C)); wr(u, ENT + 0x22A, 'i', r.choice([0, 14, 15, 16, 16, 15, 17, 18, 18, 19, -1]))
    t = r.uniform(0, 3000); wr(u, 0x74A290, 'd', t); wr(u, ENT + 0x22E, 'f', t - r.choice([0.0, 0.01, 0.05, 0.1, 0.3, -0.1]))
    u.mem_write(XF, struct.pack('<12f', *[r.uniform(-100, 100) for _ in range(12)]))
    return [ENT, XF]
CASES += [dict(orig=0x03B2A0, new='R_StudioFxTransform', args=fxt, orig_regs={'ecx': 0, 'eax': 1}, out=[(XF, 48, 'bytes')] + RNG, n=3000)]
