"""w50: DetailTexture.cpp (detail texture stage 2) and the game-mode helpers"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
S = SCRATCH
DEV = S + 0x20000; PB = S + 0x30000; PB2 = S + 0x31000
NODES = S + 0x34000; INFO = S + 0x36000; RES = S + 0x38000; OUTP = S + 0x39000
TEXS = 0x452DFC
MAP = 0x552F50
CASES = []
def stubs(u):
    s = Stubs(u)
    s.add(0x304310, ['esi', 's0'], retn=4); s.add(0x306460, ['eax', 's0'], retn=4)
    s.add(0x307F90, ['s0'], retn=4, eax=7); s.add(0x307FD0, ['s0'], retn=4, eax=3)
    s.add(0x30A170, ['eax', 's0'], retn=4, eax=PB2)
    wr(u, 0x316FE8, 'I', DEV); wr(u, 0x3181A4, 'I', 0x4000)
    return s
def rnd_state(r, u):
    u.mem_write(0x314930, bytes(r.getrandbits(8) for _ in range(0x200)))
    wr(u, 0x316FF0, 'I', r.getrandbits(32))
    u.mem_write(DEV + 0xC60, bytes(r.getrandbits(8) for _ in range(0x400)))
    wr(u, 0x551810, 'B', r.choice([0, 1, 1, 2]))
    wr(u, 0x371174, 'i', r.choice([-1, 0, 5, r.randrange(20)]))
    wr(u, 0x3A97D0, 'I', r.getrandbits(32))
    wr(u, 0x37741C, 'f', r.choice([0.0, 1.0, 0.0, -0.0, 2.0]))
STATE = [(0x314930, 0x200, 'bytes'), (0x316FF0, 4, 'bytes'), (DEV + 0xC60, 0x400, 'bytes'), (0x551810, 1, 'bytes'), (0x371174, 4, 'bytes'),
         (DEV, 8, 'bytes'), (PB, 0x20, 'bytes'), (PB2, 0x20, 'bytes'), logout(8)]
def rmap(r, u):
    """map<int, detailtex_t *> at 552F50 with random keys; returns the keys"""
    k = r.choice([0, 1, 2, 3, 7, r.randrange(20)])
    keys = sorted(r.sample(range(-5, 40), k))
    head = NODES; nodes = [NODES + 0x18 * (i + 1) for i in range(k)]
    for a in [head] + nodes: u.mem_write(a, bytes(r.getrandbits(8) for _ in range(0x18))); u.mem_write(a + 0x15, b'\0')
    u.mem_write(head + 0x15, b'\1')
    def build(lo, hi, parent):
        if lo >= hi: return head
        i = r.randrange(lo, hi); n = nodes[i]
        wr(u, n + 4, 'I', parent); wr(u, n + 0xC, 'i', keys[i])
        info = INFO + 0x48 * i
        u.mem_write(info, bytes(r.getrandbits(8) for _ in range(0x48)))
        wr(u, info + 0x38, 'ff', r.uniform(0.5, 16), r.uniform(0.5, 16))
        wr(u, info + 0x40, 'ii', r.choice([0, 3, 9]), r.choice([0, 1, 2, 77]))
        wr(u, n + 0x10, 'I', info)
        wr(u, n, 'I', build(lo, i, n)); wr(u, n + 8, 'I', build(i + 1, hi, n))
        return n
    root = build(0, k, head)
    wr(u, head, 'III', nodes[0] if nodes else head, root, nodes[-1] if nodes else head)
    wr(u, MAP, 'III', r.getrandbits(32), head, k)
    for i in range(80): wr(u, TEXS + 0x2C * i + 0x28, 'I', 0x1000 + i)
    return keys
def key(r, keys): return r.choice(keys + [-7, 3, 41, 100]) if keys else r.choice([-7, 3, 41])
def _coord(r, u):
    stubs(u); wr(u, DEV, 'II', PB, r.choice([PB, PB + 0x800]))
    return [f2i(r.uniform(-100, 100)), f2i(r.choice([0.0, 1.5, -3.25]))]
CASES.append(dict(orig=0x014340, new='DT_SetTextureCoordinates', args=_coord, out=STATE, n=100))
def _en(r, u): stubs(u); rnd_state(r, u); return []
CASES.append(dict(orig=0x014380, new='DT_EnableTextureStage', args=_en, out=STATE, n=100))
CASES.append(dict(orig=0x014430, new='DT_ClearRenderState', args=_en, out=STATE, n=100))
def _bind(r, u):
    stubs(u); rnd_state(r, u); keys = rmap(r, u); k = key(r, keys)
    if r.random() < 0.4: wr(u, 0x371174, 'i', k)
    tex = r.choice([0, RES, RES])
    wr(u, DEV + 0xF90, 'I', tex)
    wr(u, RES, 'I', r.choice([0x50000, 0x50001, 0x40000, 0x50000 | (r.getrandbits(16) << 16)]))
    wr(u, RES + 0x14, 'I', r.choice([0, 0x1234]))
    return [k]
OUTB = STATE + [(RES, 0x18, 'bytes'), (MAP, 12, 'bytes')]
CASES.append(dict(orig=0x014530, new='DT_BindDetailTexture', args=_bind, ret='eax', out=OUTB, n=500))
CASES.append(dict(orig=0x014750, new='DT_SetRenderState', args=_bind, ret='eax', out=OUTB, n=500))
def _find(r, u):
    stubs(u); rnd_state(r, u); keys = rmap(r, u); u.mem_write(OUTP, bytes(r.getrandbits(8) for _ in range(8)))
    return [key(r, keys), OUTP, OUTP + 4]
OUTF = STATE + [(OUTP, 8, 'bytes')]
CASES.append(dict(orig=0x0146C0, new='DetailTexture_Find', args=_find, ret='eax', out=OUTF, n=400))
CASES.append(dict(orig=0x014780, new='DT_GetDetailTexture', args=_find, orig_regs={'edx': 0, 'ecx': 1}, ret='eax', out=OUTF, n=400))
def _mfind(r, u):
    keys = rmap(r, u); wr(u, OUTP, 'i', key(r, keys)); return [MAP, OUTP + 4, OUTP]
CASES.append(dict(orig=0x0147F0, new='DTMap_Find', args=_mfind, orig_regs={'ecx': 0, 'eax': 1, 'ebx': 2}, ret='eax', out=[(OUTP, 8, 'bytes')], n=400))
def _mode(r, u):
    wr(u, 0x552084, 'I', r.choice([0, 0, 1])); wr(u, 0x552080, 'I', r.choice([0, 0, 1])); wr(u, 0x5259E0, 'I', r.choice([0, 1, 2, 3, 4]))
    return []
CASES.append(dict(orig=0x014EA0, new='Xbox_IsSinglePlayer', args=_mode, ret='eax', n=100))
CASES.append(dict(orig=0x014ED0, new='Xbox_IsTraining', args=_mode, ret='eax', n=100))
