import struct
from difftest import SCRATCH
from w11util import *
from w4util import sym
I = lambda *v: struct.pack('<%di' % len(v), *v)
V = SCRATCH + 0x2000          # int slots for pointer arguments
def rbytes(r, n): return bytes(r.randrange(256) for _ in range(n))
def deltaheader(r, u):
    set_msg(u, rbytes(r, 16))
    u.mem_write(V, rbytes(r, 32)); u.mem_write(V, I(r.randrange(600)))
    u.mem_write(0x77F7BC, I(r.randrange(2)))
    return [V, V + 4, V + 8, V + 12, V + 16, r.randrange(2), V + 20]
def flush(r, u):
    # a stream of entity headers ending in a 0 word (random bits otherwise)
    data = bytearray(rbytes(r, r.randrange(4, 60)))
    if r.random() < 0.8: data += b'\0\0'
    set_msg(u, bytes(data), bitreading=r.random() < 0.5)
    u.mem_write(0x77F7BC, I(r.randrange(2))); u.mem_write(0x778A5C, I(r.randrange(1, 33)))
    u.mem_write(0x74A064, I(r.randrange(16)))
    clear_log(u)
    ret_ecx(u, 0x046070); stub(u, 0x0448F0, 'w11_ParseDelta'); stub(u, 0x040CE0, 'w11_nxprintf'); stub(u, 0x05BC40, 'w11_printf')
    return [r.randrange(2)]
CASES = [
    dict(orig=0x023400, new='CL_ParseDeltaHeader', args=deltaheader, orig_regs={'eax': 0, 'ebx': 1}, ret='eax',
         out=[(V, 24, 'bytes')] + MSGOUT, n=500),
    dict(orig=0x023510, new='CL_FlushEntityPacket', args=flush, ret=None,
         out=[(0x74A2A0, 0x1B60 * 16, 'bytes'), (0x74A05C, 4, 'bytes')] + MSGOUT + LOGOUT, n=300),
]
from w4util import patch_heap
from w5util import patch_reglog, PRINTOUT
F = lambda *v: struct.pack('<%df' % len(v), *v)
PK = SCRATCH + 0x2100
def clearpacket(r, u):
    patch_heap(u)
    u.mem_write(PK, I(r.randrange(100)) + bytes(32) + I(r.choice([0, SCRATCH + 0x4000])))
    u.mem_write(0x551884, I(r.randrange(1000)))
    return [PK]
ENT = SCRATCH + 0x3000
def ent_ph(r, u):
    b = bytearray(r.randrange(256) for _ in range(0x720))
    cur = r.randrange(64); b[0x2FC:0x300] = I(cur)
    t = r.uniform(5, 20); n = r.randrange(1, 32)
    for k in range(32):
        i = (cur - k) & 31
        if k >= n: tt = 0.0
        else: tt = t; t -= r.choice([0.0, r.uniform(0, 0.3)])
        o = [r.choice([0.0, r.uniform(-500, 500)]) for _ in range(3)] if r.random() < 0.3 else [r.uniform(-500, 500) for _ in range(3)]
        b[0x300 + 0x1C * i:0x300 + 0x1C * i + 0x1C] = F(tt, *o, *[r.uniform(-360, 360) for _ in range(3)])
    b[0x1FE + 0x44:0x1FE + 0x5C] = F(*[r.uniform(-500, 500) for _ in range(6)])
    b[0x70C:0x710] = I(r.choice([0, SCRATCH + 0x3800, SCRATCH + 0x3900]))
    u.mem_write(SCRATCH + 0x3800, b'*3\0'); u.mem_write(SCRATCH + 0x3900, b'models/x.mdl\0')
    b[0:4] = I(r.randrange(4))
    u.mem_write(ENT, bytes(b))
    return t
def findinterp(r, u):
    t = ent_ph(r, u)
    tt = r.uniform(t - 1, 22)
    return [ENT, struct.unpack('<I', F(tt))[0], V, V + 4, r.choice([0, V + 8])]
def interp(r, u):
    t = ent_ph(r, u)
    u.mem_write(0x74A290, struct.pack('<d', r.uniform(t - 1, 22)))
    u.mem_write(0x371944, F(r.choice([0.1, 0.0, r.uniform(0, 0.5)])))
    u.mem_write(0x377278, F(r.choice([0.0, 1.0])))
    u.mem_write(0x78545C, I(r.random() < 0.1)); u.mem_write(0x778A5C, I(r.choice([1, 16, 32, 32])))
    u.mem_write(0x74A264, I(r.randrange(2))); u.mem_write(0x74A260, I(r.randrange(4)))
    return [ENT]
def resetlatched(r, u):
    ent_ph(r, u); u.mem_write(PK, rbytes(r, 0x28))
    reglog(u, 0x092430, 0, 'ebx,eax')
    return [r.randrange(256), PK, ENT]
def resetpos(r, u):
    ent_ph(r, u); u.mem_write(ENT + 0x2FC, I(r.randrange(32)))
    return [r.choice([ENT, ENT, 0])]
CASES += [
    dict(orig=0x023740, new='CL_ClearPacket', args=clearpacket, orig_regs={'esi': 0}, out=[(PK, 0x28, 'bytes'), (0x551884, 4, 'bytes')], n=50),
    dict(orig=0x0265D0, new='CL_FindInterpolationUpdates', args=findinterp, orig_regs={'ebx': 0}, ret='eax', out=[(V, 12, 'bytes')], n=500),
    dict(orig=0x023770, new='CL_InterpolateModel', args=interp, orig_regs={'eax': 0}, ret='eax', out=[(ENT, 0x720, 'bytes')], n=1000),
    dict(orig=0x023AF0, new='CL_ResetLatchedState', args=resetlatched, orig_regs={'ecx': 0, 'eax': 2}, out=[(ENT, 0x720, 'bytes')] + PRINTOUT, n=200),
    dict(orig=0x026740, new='CL_ResetPositions', args=resetpos, out=[(ENT, 0x720, 'bytes')], n=100),
]
FR = SCRATCH + 0x6000; ES = SCRATCH + 0xA000; ENTS = SCRATCH + 0x20000
def processpacket(r, u):
    clear_log(u)
    n = r.randrange(9)
    fr = bytearray(rbytes(r, 0x1B60)); fr[0x1B20:0x1B24] = I(n); fr[0x1B44:0x1B48] = I(ES)
    u.mem_write(FR, bytes(fr))
    es = bytearray(rbytes(r, 0xFB * n))
    for i in range(n): es[0xFB * i + 0xA:0xFB * i + 0xC] = struct.pack('<h', r.randrange(-1, 40))
    u.mem_write(ES, bytes(es))
    u.mem_write(0x551890, I(ENTS)); e = bytearray(rbytes(r, 0x74C * 42))
    for k in range(42): e[0x74C * k + 0x2FC:0x74C * k + 0x300] = I(r.randrange(32))
    u.mem_write(ENTS - 0x74C, bytes(e))
    u.mem_write(0x778A5C, I(r.choice([1, 16, 32]))); u.mem_write(0x771224, I(r.randrange(-1, 20)))
    u.mem_write(0x74A060, I(r.randrange(1 << 30))); u.mem_write(0x74A064, I(r.randrange(16)))
    u.mem_write(0x74A280, struct.pack('<d', r.uniform(0, 1000)))
    for a in (0x7D6D0C, 0x7D6D10): u.mem_write(a, I(r.choice([0, sym('w11_hook2')])))
    reglog(u, 0x023260, 0, 'esi'); reglog(u, 0x092430, 0, 'ebx,eax'); reglog(u, 0x0323B0, 0)
    return [FR]
CASES += [
    dict(orig=0x023B70, new='CL_ProcessPacket', args=processpacket, out=[(ES, 0xFB * 8, 'bytes'), (ENTS - 0x74C, 0x74C * 42, 'bytes'),
         (0x74A2A0, 0x1B60 * 16, 'bytes'), (0x7D6D4C, 4, 'bytes')] + LOGOUT + PRINTOUT, n=300),
]
