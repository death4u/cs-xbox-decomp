"""w44: the Xbox GL layer (XGL_*, gl* implementations over D3D8)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
CASES = []
DEV = SCRATCH + 0x20000
RS1 = [0x304260, 0x303980, 0x304190, 0x3041E0, 0x304200, 0x303AB0, 0x303B00, 0x303BA0, 0x303C30, 0x303A60, 0x3039E0, 0x303CB0, 0x303FA0,
       0x304130, 0x303900, 0x3040B0, 0x3040F0, 0x304050, 0x304080, 0x303940, 0x303D20, 0x304110, 0x303D90, 0x303E20, 0x303E60, 0x303ED0,
       0x303F40, 0x303F60, 0x303F80]
def d3d_stubs(u):
    s = Stubs(u)
    s.add(0x3042E0, ['ecx', 'edx'])
    for a in RS1: s.add(a, ['s0'], retn=4)
    s.add(0x304310, ['esi', 's0'], retn=4); s.add(0x304490, ['eax', 'ebx']); s.add(0x3044E0, ['eax', 'ebx'])
    s.add(0x304420, ['eax', 's0', 's1'], retn=8); s.add(0x306460, ['eax', 's0'], retn=4)
    wr(u, 0x316FE8, 'I', DEV)
    return s
def rnd_cache(r, u):
    for i in range(8): wr(u, 0x551E78 + 4 * i, 'I', r.getrandbits(32))
    for i in range(5): wr(u, 0x551E98 + 4 * i, 'I', r.getrandbits(32))
    for i in range(256): wr(u, 0x45286C + 4 * i, 'I', r.choice([0, 1, 2]))
    for i in range(96): wr(u, 0x452C6C + 4 * i, 'I', r.choice([0, 1, 2]))
    for i in range(4): wr(u, 0x452DEC + 4 * i, 'I', r.choice([0, 0x1000]))
STATE = [(0x551E78, 0x34, 'bytes'), (0x45286C, 0x400, 'bytes'), (0x452C6C, 0x1A0, 'bytes'), (0x316FF0, 0x2A0, 'bytes'), (0x314930, 0x200, 'bytes'), (DEV + 0x790, 4, 'bytes')]
def _rs(r, u):
    d3d_stubs(u); rnd_cache(r, u); wr(u, 0x316FF0, 'I', r.getrandbits(32))
    return [r.choice([r.randrange(0, 0x5C), r.randrange(0x5C, 0x88), r.randrange(0x88, 0xA8), 0x3B, 0x88]), r.choice([0, 1, 2, 0x12345])]
CASES.append(dict(orig=0x06ECA0, new='XGL_SetRenderState', args=_rs, orig_regs={'esi': 0, 'edi': 1}, out=STATE + [logout(2)], n=600))
def _tss(r, u):
    d3d_stubs(u); rnd_cache(r, u); wr(u, 0x316FF0, 'I', r.getrandbits(32))
    return [r.randrange(4), r.randrange(0, 24), r.choice([0, 1, 2, 0x12345])]
CASES.append(dict(orig=0x06EF60, new='XGL_SetTextureStageState', args=_tss, orig_regs={'ecx': 0, 'edi': 1, 'eax': 2}, out=STATE + [logout(2)], n=600))
def _tex(r, u):
    d3d_stubs(u); rnd_cache(r, u); return [r.randrange(4), r.choice([0, 0x1000, 0x2000])]
CASES.append(dict(orig=0x06F040, new='XGL_SetTexture', args=_tex, orig_regs={'esi': 0, 'eax': 1}, out=STATE + [logout(2)], n=200))
def _inv(r, u):
    rnd_cache(r, u); return []
CASES.append(dict(orig=0x06EC50, new='XGL_InvalidateState', args=_inv, out=STATE, n=5))
CASES.append(dict(orig=0x06EBC0, new='glAreTexturesResident', args=lambda r, u: [1, 2, 3], ret='eax_lo8', n=2))
CASES.append(dict(orig=0x06EC40, new='XGL_Unsupported1', args=lambda r, u: [1], ret='eax', n=2))
for a, n, k in ((0x06EBE0, 'XGL_Unsupported4', 4), (0x06EBF0, 'XGL_Unsupported8', 8), (0x06EC00, 'XGL_Unsupported5', 5)):
    CASES.append(dict(orig=a, new=n, args=lambda r, u, k=k: list(range(k)), n=2))
import random as _r
from w3lib import f2i
PB = SCRATCH + 0x30000; PB2 = SCRATCH + 0x31000
def pb(r, u, s):
    """device push buffer at PB (full when the threshold is reached: D3D_MakeRequestedSpace returns PB2)"""
    wr(u, DEV, 'II', PB, r.choice([PB, PB + 0x800]))
    s.add(0x30A170, ['eax', 's0'], retn=4, eax=PB2)
    wr(u, 0x3181A4, 'I', 0x4000)
PBOUT = [(DEV, 4, 'bytes'), (PB, 0x40, 'bytes'), (PB2, 0x40, 'bytes'), (0x452830, 0x14, 'bytes')]
def _flt(r): return r.choice([0.0, 1.0, 0.5, r.uniform(-1, 2), 300.0, -2.0])
def _cc(r, u):
    return [f2i(_flt(r)) for _ in range(4)]
CASES.append(dict(orig=0x0701D0, new='glClearColor', args=_cc, out=[(0x452840, 4, 'bytes')], n=300))
def _col(k, kind):
    def g(r, u):
        s = d3d_stubs(u); pb(r, u, s); s.add(0x308760, ['s0', 's1', 's2', 's3', 's4'], retn=20)
        if kind == 'f': return [f2i(_flt(r)) for _ in range(k)]
        if kind == 'b': return [r.randrange(256) for _ in range(k)]   # (the original passes glColor4ub's whole argument dwords on)
        if kind == 'fv': u.mem_write(SCRATCH + 0x100, struct.pack('<4f', *[_flt(r) for _ in range(4)])); return [SCRATCH + 0x100]
        u.mem_write(SCRATCH + 0x100, bytes(r.randrange(256) for _ in range(4))); return [SCRATCH + 0x100]
    return g
for a, n, k, kind in ((0x070260, 'glColor3f', 3, 'f'), (0x0702D0, 'glColor3ub', 3, 'b'), (0x070370, 'glColor3ubv', 3, 'bv'),
                      (0x070430, 'glColor4ub', 4, 'b'), (0x0704C0, 'glColor4ubv', 4, 'bv'), (0x070550, 'glColor4f', 4, 'f'), (0x0705C0, 'glColor4fv', 4, 'fv')):
    CASES.append(dict(orig=a, new=n, args=_col(k, kind), out=PBOUT + [logout(2)], n=100))
from w3lib import i2f
def _d(x): return list(struct.unpack('<II', struct.pack('<d', x)))
def mstubs(r, u):
    s = Stubs(u); s.add(0x3061F0, ['ebx', 'eax*64']); s.add(0x306240, ['s0*24'], retn=4)
    wr(u, 0x316FE8, 'I', DEV); u.mem_write(DEV + 0xC60, struct.pack('<160f', *[r.uniform(-5, 5) for _ in range(160)]))
    wr(u, DEV + 0xEE0, 'IIIIff', 1, 2, 640, 480, 0.0, 1.0); wr(u, 0x4527D4, 'i', r.choice([1, 6]))
    return s
def _dv(r): return r.choice([0.0, 1.0, -1.0, r.uniform(-1000, 1000), 4.0, 8192.0])
def _dr(r, u):
    mstubs(r, u); return _d(_dv(r)) + _d(_dv(r))
CASES.append(dict(orig=0x0707F0, new='glDepthRange', args=_dr, out=[logout(2)], n=200))
def _six(r, u):
    mstubs(r, u); a = []
    for _ in range(6): a += _d(_dv(r))
    return a
FR = [(0x49EE00, 0x18, 'bytes'), (0x45278C, 4, 'bytes')]
CASES.append(dict(orig=0x0710D0, new='glFrustum', args=_six, out=[logout(2)] + FR, n=300))
CASES.append(dict(orig=0x0712D0, new='glOrtho', args=_six, out=[logout(2)], n=300))
def _three(r, u):
    mstubs(r, u); return [f2i(r.uniform(-100, 100)) for _ in range(3)]
CASES.append(dict(orig=0x0717A0, new='glScalef', args=_three, out=[logout(2)], n=50))
CASES.append(dict(orig=0x071C30, new='glTranslatef', args=_three, out=[logout(2)], n=50))
def _vp(r, u):
    mstubs(r, u); return [r.randrange(-10, 1000) for _ in range(4)]
CASES.append(dict(orig=0x072070, new='glViewport', args=_vp, out=[logout(2)], n=50))
def _gf(r, u):
    mstubs(r, u); u.mem_write(SCRATCH + 0x100, b'\x77' * 64); return [r.choice([0xBA6, 0xBA7, 0xBA8, 0]), SCRATCH + 0x100]
CASES.append(dict(orig=0x0711E0, new='glGetFloatv', args=_gf, out=[(SCRATCH + 0x100, 64, 'bytes')], n=50))
def _vtx(kind):
    def g(r, u):
        s = d3d_stubs(u); pb(r, u, s)
        wr(u, 0x45281C, 'i', r.choice([0, 0, 1, 2])); wr(u, 0x4527E8, 'i', r.choice([0, 1])); wr(u, 0x49EDFC, 'i', r.choice([0, 0x42, 0x144, 0x242]))
        v = [f2i(r.uniform(-4000, 4000)) for _ in range(3)]
        if kind == 2: return v[:2]
        if kind == 3: return v
        wr(u, SCRATCH + 0x100, 'III', *v); return [SCRATCH + 0x100]
    return g
VOUT = PBOUT + [(0x49EDFC, 4, 'bytes'), logout(2)]
for a, n, k in ((0x071890, 'glTexCoord2f', 2), (0x071CD0, 'glNormal3fv', 1), (0x071D40, 'glVertex2f', 2), (0x071D90, 'glVertex3f', 3), (0x071E00, 'glVertex3fv', 1)):
    CASES.append(dict(orig=a, new=n, args=_vtx(k), out=VOUT, n=100))
