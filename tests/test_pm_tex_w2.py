from pm_w2_env import *
import struct
NAMES, TYPES, COUNT = 0x543AD0, 0x5454D0, 0x552C38
def rname(r): return ''.join(r.choice('abcdeABCDE_{-0123') for _ in range(r.randrange(1, 13)))
def _table(r, u, sort=False, n=None):
    n = n or r.randrange(1, 40)
    names = [rname(r) for _ in range(n)]
    if sort: names = sorted(set(names), key=lambda s: s.lower()); n = len(names)
    for i, s in enumerate(names): u.mem_write(NAMES + 13 * i, s.encode().ljust(13, b'\0'))
    u.mem_write(TYPES, bytes(r.choice(b'CMDVGTSWPYNX') for _ in range(n)))
    u.mem_write(COUNT, struct.pack('<i', n)); return names
OUTS = [(NAMES, 13 * 40, 'bytes'), (TYPES, 40, 'bytes')]
def _swap(r, u): n = len(_table(r, u)); return [r.randrange(n), r.randrange(n)]
def _sort(r, u): _table(r, u); return []
def _find(r, u):
    names = _table(r, u, True)
    s = r.choice(names) if r.random() < 0.6 else rname(r)
    if r.random() < 0.3: s = s.upper() + r.choice(['', 'xyz', 'abcdefghijklmnop'])
    u.mem_write(VEC, s.encode() + b'\0'); return [VEC]
def _init(r, u):
    e = Env(r, u)
    lines = []
    for k in range(r.randrange(0, 30)):
        t = r.choice([' ', '\t', '', '  '])
        lines.append(t + r.choice(['C', 'm', '/', '1', 'G', '']) + r.choice([' ', '\t', '', '   ']) + (rname(r) + r.choice(['', 'longer_texturename'])) + r.choice(['', ' ', ' x']))
    txt = ('\n'.join(lines) + '\n').encode()
    BUF = SCRATCH + 0xA000
    u.mem_write(BUF, txt + b'\0')
    u.mem_write(SCRATCH + 0xFF00, b'\xb8' + struct.pack('<I', len(txt)) + b'\xc3' + b'\xb8' + struct.pack('<I', BUF if r.random() < 0.95 else 0) + b'\xc3')
    e.w(0x4BA54, 'III', SCRATCH + 0xFF00, SCRATCH + 0xFF06, STUB); e.w(0x4BA60, 'I', 0xB0630)
    u.mem_write(NAMES, b'\x11' * 13 * 512); u.mem_write(0x552C40, struct.pack('<i', 0 if r.random() < 0.9 else 1))
    return []
CASES = [
    dict(orig=0x1A1040, new='PM_SwapTextures', args=_swap, orig_regs={'edi': 1}, out=OUTS, n=100),
    dict(orig=0x1A10D0, new='PM_SortTextures', args=_sort, out=OUTS, n=100),
    dict(orig=0x1A1380, new='PM_FindTextureType', args=_find, ret='eax_lo8', n=300),
    dict(orig=0x1A1140, new='PM_InitTextureTypes', args=_init, out=OUTS + [(COUNT, 4, 'bytes'), (0x552C40, 4, 'bytes')], n=200),
]
