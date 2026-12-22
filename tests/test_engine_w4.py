from difftest import SCRATCH
import struct
F = lambda x: struct.unpack('<I', struct.pack('<f', x))[0]
MODELS = [b'models/hostage.mdl', b'models/hostage2.mdl', b'models/w_c4.mdl', b'models/w_ak47.mdl', b'models/w_shield.mdl',
          b'models/w_ak47.mdlx', b'models/player.mdl', b'sprites/x.spr', b'models/w_scout.mdl']
IDX, PT, OUT = SCRATCH, SCRATCH + 0x10, SCRATCH + 0x100
def _find(r, u):
    n = r.randrange(0, 12)
    u.mem_write(0x749D20, struct.pack('<i', n))
    for i in range(n):
        if r.random() < 0.15: u.mem_write(0x785BC0 + 4 * i, b'\0' * 4); continue
        e = SCRATCH + 0x1000 + i * 0x800
        u.mem_write(0x785BC0 + 4 * i, struct.pack('<I', e))
        m = SCRATCH + 0x8000 + i * 0x40
        u.mem_write(m, r.choice(MODELS) + b'\0')
        u.mem_write(e + 0x70C, struct.pack('<I', 0 if r.random() < 0.1 else m))
        u.mem_write(e + 0x6C0, struct.pack('<3f', *[r.uniform(-200, 200) for _ in range(3)]))
        z = r.choice([0.0, 0.0, 36.0]); u.mem_write(e + 0x279, struct.pack('<f', z)); u.mem_write(e + 0x285, struct.pack('<f', z + r.choice([0.0, 72.0])))
    u.mem_write(IDX, struct.pack('<i', r.randrange(-2, 4)))
    u.mem_write(PT, struct.pack('<3f', *[r.uniform(-200, 200) for _ in range(3)]))
    return [IDX, PT, F(r.uniform(0, 300)), OUT, OUT + 12, OUT + 24, OUT + 36, OUT + 40, OUT + 0x80]
CASES = [dict(orig=0x012000, new='FindModelEntityInSphere', args=_find, out=[(IDX, 4, 'bytes'), (OUT, 0x84, 'f32')], ret='eax_lo8', n=500)]
