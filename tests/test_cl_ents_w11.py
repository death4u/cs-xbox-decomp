import struct
from difftest import SCRATCH
from w11util import *
from w4util import sym
I = lambda *v: struct.pack('<%di' % len(v), *v)
V = SCRATCH + 0x2000          # int slots for pointer arguments
def rbytes(r, n): return r.getrandbits(8 * n).to_bytes(n, 'little') if n else b''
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
D = lambda *v: struct.pack('<%dd' % len(v), *v)
def clientdata(r, u):
    clear_log(u)
    data = bytearray(rbytes(r, 40))
    if r.random() < 0.5: data[r.randrange(1, 40)] = 0
    set_msg(u, bytes(data), bitreading=False)
    u.mem_write(0x748404, I(0))
    inc = r.randrange(20, 1000); ack = inc - r.randrange(3)
    u.mem_write(0x781320, I(inc, ack))
    u.mem_write(0x3AE3CC, I(inc - r.randrange(0, 12))); u.mem_write(0x3AE3C8, I(r.choice([-1, ack - r.randrange(4)])))
    rt = r.uniform(10, 1000); u.mem_write(0x6CE040, D(rt))
    fr = bytearray(rbytes(r, 0x1B60 * 16))
    for k in range(16): fr[0x1B60 * k:0x1B60 * k + 16] = D(r.choice([-1.0, r.uniform(-5, 1000)]), r.uniform(0, 1))
    u.mem_write(0x74A2A0, bytes(fr))
    cm = bytearray(rbytes(r, 0x4C * 16))
    for k in range(16): cm[0x4C * k + 0x44:0x4C * k + 0x48] = F(rt - r.choice([r.uniform(0, 0.3), r.uniform(-0.1, 3)]))
    u.mem_write(0x765890, bytes(cm))
    u.mem_write(0x785614, F(r.uniform(0, 0.4))); u.mem_write(0x78578C, I(r.random() < 0.2))
    u.mem_write(0x771224, I(r.randrange(16))); u.mem_write(0x74A280, D(r.uniform(0, 1000)))
    u.mem_write(0x7D6D14, I(r.choice([0, sym('w11_hook6')])))
    ret_ecx(u, 0x046070); stub(u, 0x0448F0, 'w11_ParseDelta'); stub(u, 0x0E9660, 'w11_hook1')
    u.mem_write(0x785650, rbytes(r, 256))
    return []
CASES += [
    dict(orig=0x023D10, new='CL_ParseClientdata', args=clientdata, out=[(0x74A2A0, 0x1B60 * 16, 'bytes'), (0x765890, 0x4C * 16, 'bytes'),
         (0x781320, 8, 'bytes'), (0x3AE3C8, 8, 'bytes'), (0x7492C0, 8, 'bytes'), (0x3719BC, 4, 'bytes'), (0x785614, 4, 'bytes'),
         (0x74A060, 8, 'bytes'), (0x74A068, 4, 'bytes'), (0x74A0E8, 4, 'bytes'), (0x74A270, 8, 'bytes'), (0x785650, 256, 'bytes'),
         (0x7D6D4C, 4, 'bytes')] + MSGOUT + LOGOUT, n=300),
]
OLDES = SCRATCH + 0x8000
def packetents(r, u):
    clear_log(u); patch_heap(u)
    delta = r.random() < 0.7
    inc = r.randrange(100, 1000); u.mem_write(0x781320, I(inc))
    mod = inc % 16; u.mem_write(0x74A064, I(mod))
    old = (inc - r.choice([1, 2, 3, 15, 16, 20])) & 0xFF
    # the old packet: sorted entity numbers
    oldnums = sorted(r.sample(range(1, 60), r.randrange(0, 16)))
    es = bytearray(rbytes(r, 0xFB * 16))
    for i, n in enumerate(oldnums): es[0xFB * i + 0xA:0xFB * i + 0xC] = struct.pack('<h', n)
    u.mem_write(OLDES, bytes(es))
    fr = bytearray(rbytes(r, 0x1B60 * 16))
    for k in range(16):
        fr[0x1B60 * k + 0x1B20:0x1B60 * k + 0x1B24] = I(r.randrange(20)); fr[0x1B60 * k + 0x1B44:0x1B60 * k + 0x1B48] = I(SCRATCH + 0xB800)
    o = 0x1B60 * (old % 16)
    if delta: fr[o + 0x1B20:o + 0x1B24] = I(len(oldnums)); fr[o + 0x1B44:o + 0x1B48] = I(OLDES)
    u.mem_write(0x74A2A0, bytes(fr))
    full = not delta
    inst = r.randrange(2); u.mem_write(0x77F7BC, I(inst))
    b = Bits(); base = 0; nents = 0
    cands = sorted(set(oldnums + r.sample(range(1, 70), r.randrange(0, 12))))
    for n in cands:
        if r.random() < 0.3: continue
        rem = r.random() < 0.15
        if full:
            if n == base + 1 and r.random() < 0.7: b.put(1, 1)
            else:
                b.put(0, 1)
                if n - base < 64 and r.random() < 0.6: b.put(0, 1).put(n - base, 6)
                else: b.put(1, 1).put(n, 11)
            rem = False
        else:
            b.put(rem, 1)
            if n - base < 64 and r.random() < 0.6: b.put(0, 1).put(n - base, 6)
            else: b.put(1, 1).put(n, 11)
        base = n
        if not rem:
            b.put(r.random() < 0.15, 1)
            nb = 0
            if inst:
                nb = r.random() < 0.2; b.put(nb, 1)
                if nb: b.put(r.randrange(64), 6)
            if full and not nb:
                if r.random() < 0.2 and nents: b.put(1, 1).put(r.randrange(1, nents + 1), 6)
                else: b.put(0, 1)
        nents += 1
    b.put(0, 16)
    head = struct.pack('<h', r.choice([40, 38])) + (bytes([old]) if delta else b'')
    data = head + b.bytes()
    set_msg(u, data, bitreading=False)
    u.mem_write(0x784800, I(r.choice([1, 2]))); u.mem_write(0x785474, I(r.randrange(2)))
    u.mem_write(0x749D40, I(r.choice([0, 900, 900, 900]))); u.mem_write(0x785788, I(r.randrange(2)))
    u.mem_write(0x778A5C, I(r.choice([16, 32]))); u.mem_write(0x551884, I(r.randrange(100))); u.mem_write(0x551888, I(r.randrange(200)))
    u.mem_write(0x77B8FC, rbytes(r, 0xFB * 64))
    u.mem_write(0x551890, I(ENTS)); e = bytearray(rbytes(r, 0x74C * 72))
    for k in range(72): e[0x74C * k + 0x2FC:0x74C * k + 0x300] = I(r.randrange(32))
    u.mem_write(ENTS, bytes(e))
    for a in (0x7D6D0C, 0x7D6D10): u.mem_write(a, I(0))
    reglog(u, 0x023260, 0, 'esi'); reglog(u, 0x092430, 0, 'ebx,eax'); reglog(u, 0x0323B0, 0)
    reglog(u, 0x029F20, 0); reglog(u, 0x02C270, 0, 'esi'); reglog(u, 0x087970, 1); reglog(u, 0x03E030, 0, 'ecx')
    ret_imm(u, 0x03ECE0, SCRATCH + 0x2800)
    ret_ecx(u, 0x046070); stub(u, 0x0448F0, 'w11_ParseDelta'); stub(u, 0x040790, 'w11_printf'); stub(u, 0x05BC40, 'w11_printf')
    u.mem_write(V, I(r.randrange(100)))
    return [delta, r.choice([0, V])]
CASES += [
    dict(orig=0x0242F0, new='CL_ParsePacketEntities', args=packetents, out=[(0x74A2A0, 0x1B60 * 16, 'bytes'), (0x0C00C000, 0x2000, 'bytes'),
         (0x0C00B000, 0x10, 'bytes'), (0x0C00BFFC, 4, 'bytes'), (V, 4, 'bytes'), (0x551884, 8, 'bytes'), (0x74A05C, 4, 'bytes'),
         (0x784800, 4, 'bytes'), (0x785474, 4, 'bytes'), (SCRATCH + 0x2800, 4, 'bytes'), (ENTS, 0x74C * 72, 'bytes')] + MSGOUT + LOGOUT + PRINTOUT, n=1000),
]
def clampfrac(r, u):
    u.mem_write(0x371958, F(r.choice([0.1, 0.5, 1.0])))
    u.mem_write(V, F(r.choice([r.uniform(-1, 2), 0.0, -0.0, float('nan')])))
    return [V]
def interppos(r, u):
    t = ent_ph(r, u); u.mem_write(0x371958, F(r.choice([0.1, 0.5, 1.2])))
    return [ENT, struct.unpack('<I', F(r.uniform(t - 1, 22)))[0], V, V + 12]
def playerorigin(r, u):
    interp(r, u); u.mem_write(0x371958, F(r.choice([0.1, 0.5, 1.2])))
    u.mem_write(ENT + 4, I(r.random() < 0.8)); u.mem_write(0x771224, I(r.randrange(-1, 3)))
    return [ENT]
CASES += [
    dict(orig=0x0266B0, new='CL_ClampInterpolationFraction', args=clampfrac, orig_regs={'ecx': 0}, out=[(V, 4, 'bytes')], n=100),
    dict(orig=0x0267C0, new='CL_GetInterpolatedPosition', args=interppos, orig_regs={'ebx': 0}, out=[(V, 24, 'bytes'), (ENT, 0x720, 'bytes')], n=500),
    dict(orig=0x026920, new='CL_ComputePlayerOrigin', args=playerorigin, orig_regs={'eax': 0}, out=[(ENT, 0x720, 'bytes')], n=500),
]
def signon(r, u):
    clear_log(u)
    u.mem_write(0x7812E0, I(r.randrange(2, 7))); u.mem_write(0x784800, I(r.randrange(1, 4)))
    u.mem_write(0x371CDC, F(r.choice([0.0, 1.0])))
    u.mem_write(0x0AC240, b'\xc7\x05\x00\x00\x0a\x0c\x01\x00\x00\x00\xd9\xee\xc3')   # mov [LOG], 1; fldz; ret
    return []
def fade(r, u):
    st = r.uniform(0, 100); u.mem_write(0x785638, D(st))
    u.mem_write(0x785640, I(r.choice([0, r.randrange(1, 4)]), r.randrange(0, 4), r.randrange(1, 4)))
    u.mem_write(0x785630, I(r.choice([255, 128])))
    u.mem_write(0x6CE040, D(st + r.uniform(-1, 12)))
    return []
CASES += [
    dict(orig=0x0269A0, new='CL_SignonComplete', args=signon, out=[(0x7812E0, 4, 'bytes'), (LOG, 4, 'bytes')], n=100),
    dict(orig=0x0269E0, new='CL_UpdateFade', args=fade, out=[(0x785634, 4, 'bytes')], n=500),
]
