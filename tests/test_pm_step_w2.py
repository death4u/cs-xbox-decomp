from pm_w2_env import *
import struct
def _setup(r, u):
    e = Env(r, u); env_sounds(e); e.world(r.randrange(1, 4))
    e.w(0xBC, 'i', r.randrange(4)); e.w(0x8, 'i', r.choice([0, 1])); e.w(0x4BA64, 'i', r.choice([1, 1, 1, 0]))
    e.w(0x98, 'i', r.choice([0, 1])); e.w(0x4B9A4, 'I', 0x6A9500)
    u.mem_write(0x6A9500 + 0x40, struct.pack('<i', r.choice([0, 1, 1])))
    u.mem_write(0x552C44, struct.pack('<i', r.randrange(4)))
    return e
def _seed_rand(r, u):
    pass
def _name(r, u):
    e = _setup(r, u); u.mem_write(OUT, b'\0' * 32)
    return [r.randrange(-1, 12), OUT, r.choice([32, 8, 20])]
NAME_OUT = [(OUT, 32, 'bytes'), (0x552C44, 4, 'bytes'), (PM + 0x98, 4, 'bytes')]
def _play(r, u):
    e = _setup(r, u); u.mem_write(VEC, b'player/pl_x.wav\0'); return [f2i(r.uniform(0, 1)), VEC]
def _map(r, u): return [r.randrange(256)]
TEXSTR = SCRATCH + 0xD000
def _cat(r, u):
    e = _setup(r, u)
    names = sorted(set(''.join(r.choice('abcXYZ') for _ in range(r.randrange(1, 6))) for _ in range(10)))
    for i, s in enumerate(names): u.mem_write(0x543AD0 + 13 * i, s.encode().ljust(13, b'\0'))
    u.mem_write(0x5454D0, bytes(r.choice(b'CMDVGTSWN') for _ in names)); u.mem_write(0x552C38, struct.pack('<i', len(names)))
    t = r.choice(['', '-', '+', '{', '!', '~', ' ']) + r.choice(['0', '']) + r.choice(names + ['zzz', 'averyveryverylongname'])
    u.mem_write(TEXSTR, t.encode() + b'\0')
    ret_stub(u, SCRATCH + 0xFD00, TEXSTR if r.random() < 0.9 else 0); e.w(0x4BA70, 'I', SCRATCH + 0xFD00)
    e.vec(PM + 0x38); e.w(0xE0, 'i', r.choice([-1, 0, 2]))
    return e
CAT_OUT = [(PM + 0xF0, 0x104, 'bytes')]
def _catx(r, u): _cat(r, u); return []
def _update(r, u):
    e = _cat(r, u)
    e.w(0x94, 'i', r.choice([0, 0, -5, 30]))
    e.w(0xB8, 'i', r.choice([0, 0, 0x4000, 0x1000, 0x4200]))
    sp = r.choice([100, 149.9, 150, 160, 300]); a = r.uniform(0, 6.28)
    e.w(0x5C, '3f', sp * math.cos(a) * 0.9, sp * math.sin(a) * 0.9, sp * 0.43589 * r.choice([1, -1]))
    e.w(0xDC, 'i', r.choice([2, 2, 5])); e.w(0x4BA28, 'I', 0x0750B0)
    org = struct.unpack('<3f', u.mem_read(PM + 0x38, 12))
    u.mem_write(0x56D69C, struct.pack('<3f', *[o + r.choice([0, 10, -49.5, 60, 200]) for o in org]))
    return []
CASES = [
    dict(orig=0x1A13E0, new='PM_GetStepSoundName', args=_name, orig_regs={'edi': 1, 'esi': 2}, out=NAME_OUT, n=400),
    dict(orig=0x1A1880, new='PM_PlayStepSound', args=_play, out=REC_OUT + [(PM + 0x98, 4, 'bytes')], n=100),
    dict(orig=0x1A1A30, new='PM_PlayStepSoundAlt', args=_play, out=REC_OUT + [(PM + 0x98, 4, 'bytes')], n=100),
    dict(orig=0x1A18E0, new='PM_MapTextureTypeStepType', args=_map, orig_regs={'eax': 0}, ret='eax', n=400),
    dict(orig=0x1A1960, new='PM_CatagorizeTextureType', args=_catx, out=CAT_OUT, n=300),
    dict(orig=0x1A1A90, new='PM_UpdateStepSound', args=_update, out=CAT_OUT + REC_OUT + [(PM + 0x94, 8, 'bytes'), (0x552C44, 4, 'bytes')], n=600),
]
