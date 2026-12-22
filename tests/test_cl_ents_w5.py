from difftest import SCRATCH
import struct
F = lambda *v: struct.pack('<%df' % len(v), *v)
ENT = SCRATCH + 0x1000
def ent(r, u):
    b = bytearray(r.randrange(256) for _ in range(0x720))
    for base in (0x103, 0x1FE):
        b[base + 0x44:base + 0x5C] = F(*[r.uniform(-500, 500) for _ in range(3)] + [r.uniform(-400, 400) for _ in range(3)])
        b[base + 0x30:base + 0x34] = F(r.uniform(0, 100)); b[base + 0x18:base + 0x1C] = F(r.uniform(0, 100))
    if r.random() < 0.5: b[0x103 + 0x44:0x103 + 0x50] = bytes(b[0x1FE + 0x44:0x1FE + 0x50])
    if r.random() < 0.5: b[0x103 + 0x30:0x103 + 0x34] = bytes(b[0x1FE + 0x30:0x1FE + 0x34])
    b[0x1FE + 8] = r.choice([0, 3, 4, 5, 6, 7]); b[4:8] = struct.pack('<I', r.randrange(2))
    b[0x2FC:0x300] = struct.pack('<I', r.randrange(40))
    b[0x1FE + 0xC:0x1FE + 0x10] = struct.pack('<i', r.randrange(4))
    u.mem_write(ENT, bytes(b))
    # model precache (cl.model_precache 772228): 0 none, 1 brush "*1", 2-3 studio
    for i in range(4): u.mem_write(0x772228 + 4 * i, struct.pack('<I', [0, SCRATCH + 0x3000, SCRATCH + 0x3100, SCRATCH + 0x3200][i]))
    u.mem_write(SCRATCH + 0x3000, b'*1\0'); u.mem_write(SCRATCH + 0x3100, b'models/a.mdl\0'); u.mem_write(SCRATCH + 0x3200, b'models/b.mdl\0')
    for m in (0x3000, 0x3100, 0x3200): u.mem_write(SCRATCH + m + 0x40, struct.pack('<I', 2))
    return [ENT]
OUT = [(ENT, 0x720, 'bytes')]
CASES = [
    dict(orig=0x023200, new='CL_EntityTeleported', args=ent, orig_regs={'eax': 0}, ret='eax', n=200),
    dict(orig=0x0266E0, new='CL_UpdatePositions', args=ent, orig_regs={'eax': 0}, out=OUT, n=100),
    dict(orig=0x023260, new='CL_ProcessEntityUpdate', args=ent, orig_regs={'esi': 0}, out=OUT, n=400),
]
