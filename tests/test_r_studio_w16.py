"""agent w16: server studio code (r_studio.c), 0x08A210-0x08C400"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, flush, LOG
from w10env import run
A = SCRATCH + 0x100             # arguments
MOD = SCRATCH + 0x400           # a model_t
API = SCRATCH + 0x800           # blending interface
HDR = SCRATCH + 0x20000         # studio header
G_HULL, G_PLANES, G_CLIP, G_HITGROUP = 0x4C9558, 0x4C3538, 0x4A48A0, 0x4C7148
G_CHULL, G_CPLANES, G_CHIT, G_CACHE = 0x4BCED8, 0x4DB568, 0x4D9D68, 0x4C18E8
G_CUR, G_NHULL, G_NPLANE, G_CACHEVAL, G_HDR, G_API, G_BONES = 0x4C12E0, 0x4A029C, 0x4CCF58, 0x378AD4, 0x4C12D8, 0x378CAC, 0x6A61E0
STATE = [(G_CACHE, 0x440, 'bytes'), (G_CUR, 4, 'bytes'), (G_NHULL, 4, 'bytes'), (G_NPLANE, 4, 'bytes'), (G_CHIT, 0x200, 'bytes'),
         (G_CHULL, 0x1400, 'bytes'), (G_CPLANES, 0x3C00 * 4, 'bytes')]
HULLS = [(G_HULL, 0x1400, 'bytes'), (G_PLANES, 0x3C00, 'bytes'), (G_CLIP, 0x30, 'bytes'), (G_HITGROUP, 0x200, 'bytes')]
def _init(r, u):
    wr(u, G_HULL + 4, 'I', r.choice([0, 0, 0x1234]))
    return []
def pose(r):
    return dict(frame=r.choice([0.0, 1.0, r.uniform(0, 255)]), seq=r.randrange(4), ang=[r.choice([0.0, r.uniform(-180, 180)]) for _ in range(3)],
                org=[r.uniform(-1000, 1000) for _ in range(3)], size=[r.choice([0.0, 16.0, r.uniform(0, 40)]) for _ in range(3)],
                ctl=bytes(r.randrange(256) for _ in range(4)), bl=bytes(r.randrange(256) for _ in range(2)), mod=r.choice([MOD, MOD + 0x188]))
def put_pose(u, a, p):
    wr(u, a, '3f', *p['ang']); wr(u, a + 12, '3f', *p['org']); wr(u, a + 24, '3f', *p['size']); u.mem_write(a + 36, p['ctl'] + p['bl'])
def cache(r, u, q=None):
    """16 random cache entries, some of them q with one field changed (or not)"""
    for i in range(16):
        p = pose(r)
        if q and r.random() < 0.5:
            p = dict(q); k = r.choice(['', '', 'frame', 'seq', 'ang', 'org', 'size', 'ctl', 'bl', 'mod'])
            if k == 'frame': p['frame'] = p['frame'] + 1
            elif k == 'seq': p['seq'] += 1
            elif k in ('ang', 'org', 'size'): v = list(p[k]); v[r.randrange(3)] += 1; p[k] = v
            elif k in ('ctl', 'bl'): v = bytearray(p[k]); v[r.randrange(len(v))] ^= 1; p[k] = bytes(v)
            elif k == 'mod': p['mod'] = MOD + 0x188 * 2
        e = G_CACHE + 0x44 * i
        wr(u, e, 'fi', p['frame'], p['seq']); put_pose(u, e + 8, p); wr(u, e + 0x34, 'Iiii', p['mod'], r.randrange(0, 100), r.randrange(0, 600), r.randrange(0, 28))
    wr(u, G_CUR, 'i', r.randrange(-100, 100))
def _check(r, u):
    q = pose(r); cache(r, u, q); put_pose(u, A, q)
    return [q['mod'], f2i(q['frame']), q['seq'], A, A + 12, A + 24, A + 36, A + 40]
def _add(r, u):
    q = pose(r); cache(r, u); put_pose(u, A, q); n = r.randrange(0, 40)
    wr(u, G_NHULL, 'i', r.choice([0, r.randrange(0, 128)])); wr(u, G_NPLANE, 'i', r.randrange(0, 128 * 6 - 6 * n) if n < 128 else 0)
    if r.random() < 0.3: wr(u, G_NHULL, 'i', r.randrange(0, 128 - n)); wr(u, G_NPLANE, 'i', 6 * r.randrange(0, 128 - n))
    hulls = SCRATCH + 0x30000; u.mem_write(hulls, bytes(r.randrange(256) for _ in range(0x28 * n)))
    u.mem_write(G_PLANES, bytes(r.randrange(256) for _ in range(0x78 * n))); u.mem_write(G_HITGROUP, bytes(r.randrange(256) for _ in range(4 * n)))
    a = A + 0x40; c = r.randrange(4)
    return [f2i(q['frame']), q['seq'], A, A + 12, A + 24, A + 36 + c % 2, A + 40 + c // 2, q['mod'], hulls, n]
def hdr(r, u, nbox):
    u.mem_write(HDR, b'\0' * 0xF4); wr(u, HDR + 0x9C, 'ii', nbox, 0x100)
    for i in range(nbox):
        mn = [r.uniform(-20, 0) for _ in range(3)]
        wr(u, HDR + 0x100 + 0x20 * i, 'ii6f', r.randrange(0, 8), r.randrange(0, 8), *mn, *[x + r.uniform(0, 30) for x in mn])
    for b in range(8): wr(u, G_BONES + 0x30 * b, '12f', *[r.uniform(-1, 1) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12)])
def _hull(r, u):
    s = Stubs(u); s.add(0x048D60, ['s0'], eax=HDR)
    fake = SCRATCH + 0xA0000; s.add(fake, ['s0', 's1', 's2', 's3*12', 's4', 's5', 's6', 's7', 's8'])
    wr(u, API, 'iI', 1, fake); wr(u, G_API, 'I', API)
    q = pose(r); cache(r, u, q if r.random() < 0.5 else None); put_pose(u, A, q)
    wr(u, G_NHULL, 'i', r.randrange(0, 128)); wr(u, G_NPLANE, 'i', r.randrange(0, 100))
    for e in range(16): wr(u, G_CACHE + 0x44 * e + 0x38, 'iii', r.randrange(0, 90), r.randrange(0, 600), r.randrange(0, 28))
    wr(u, G_CACHEVAL, 'f', r.choice([0.0, 1.0, 1.0]))
    wr(u, G_HULL + 4, 'I', r.choice([0, 0x1234]))
    hdr(r, u, r.choice([0, 1, 5, 21, 22, 23, 26]))
    return [q['mod'], f2i(q['frame']), q['seq'], A, A + 12, A + 24, A + 36, A + 40, A + 0x40, SCRATCH + 0x9000, r.choice([0, 1, 1, 2])]
CASES = [
    dict(orig=0x08A210, new='SV_InitStudioHull', args=_init, out=HULLS, n=10, run=run),
    dict(orig=0x08A2B0, new='R_CheckStudioCache', args=_check, ret='eax', n=400, run=run),
    dict(orig=0x08A390, new='R_AddToStudioCache', args=_add, orig_regs={'eax': 3, 'edx': 4}, out=STATE, n=300, run=run),
    dict(orig=0x08B310, new='Mod_HullForStudio', args=_hull, orig_regs={'esi': 5}, ret='eax', out=STATE + HULLS + [(A + 0x40, 4, 'bytes'), (G_HDR, 4, 'bytes'), logout(4)], n=300, run=run),
]
SEQ = SCRATCH + 0x28000
def seqdescs(r, u, n=4):
    wr(u, HDR + 0xA4, 'ii', n, SEQ - HDR)
    for i in range(n):
        s = r.choice([0.0, -45.0, r.uniform(-90, 0)]); e = r.choice([s + 90, s, s + 0.05, r.uniform(-90, 90)])
        wr(u, SEQ + 0xB0 * i + 0x88, 'ffff', s, 0.0, e, 0.0)
def _blend(r, u):
    seqdescs(r, u, 1); p = A + 0x80; wr(u, p, 'f', r.choice([0.0, r.uniform(-90, 90), r.uniform(-30, 30), 29.9, 30.0]))
    return [SEQ, A + 0x90, p]
E = SCRATCH + 0x40000
def _studiomodel(r, u):
    s = Stubs(u); s.add(0x048D60, ['s0'], eax=HDR); s.add(0x0B74B0, ['ecx', 'edi', 'eax', 's0'], eax=0x1234)
    fake = SCRATCH + 0xA0000; s.add(fake, ['s0', 's1', 's2', 's3*12', 's4*12', 's5*4', 's6*2', 's7', 's8'])
    wr(u, API, 'iI', 1, fake); wr(u, G_API, 'I', API); wr(u, G_CACHEVAL, 'f', 0.0)
    hdr(r, u, r.choice([1, 5, 22, 23])); seqdescs(r, u)
    u.mem_write(E, b'\0' * 0x318); mi = r.randrange(1, 4); wr(u, 0x620110 + 4 * mi, 'I', MOD); wr(u, E + 0x134, 'i', mi)
    wr(u, MOD + 0x50, 'i', r.choice([0, 0x200, 0x201]))
    wr(u, E + 0x224, 'i', r.choice([0, 8, 0x208])); wr(u, E + 0x2B8, 'i', r.choice([0, 1])); wr(u, 0x551F64, 'i', r.choice([0, 1]))
    wr(u, E + 0x1A8, 'i', r.randrange(4)); wr(u, E + 0x1B0, 'f', r.uniform(0, 255)); wr(u, E + 0xD0, '3f', *[r.uniform(-89, 89) for _ in range(3)])
    wr(u, E + 0x88, '3f', *[r.uniform(-1000, 1000) for _ in range(3)]); u.mem_write(E + 0x1BC, bytes(r.randrange(256) for _ in range(6)))
    wr(u, 0x63B084, 'i', r.choice([0, 0, 1])); wr(u, 0x379760, 'f', r.choice([0.0, 1.0, r.uniform(0, 3)]))
    mn = [r.uniform(-32, 0) for _ in range(3)]; mx = list(mn) if r.random() < 0.6 else [x + r.uniform(0, 32) for x in mn]
    if r.random() < 0.1: mx[r.randrange(3)] += 1
    wr(u, A + 0x100, '6f', *mn, *mx)
    return [E, A + 0x100, A + 0x10C, A + 0x120, A + 0x130]
CASES += [
    dict(orig=0x08BA20, new='R_StudioPlayerBlend', args=_blend, orig_regs={'esi': 0, 'ebx': 1, 'edi': 2}, out=[(A + 0x80, 4, 'bytes'), (A + 0x90, 4, 'bytes')], n=500, run=run),
    dict(orig=0x08BAE0, new='SV_HullForStudioModel', args=_studiomodel, orig_regs={'edx': 1, 'ecx': 2, 'eax': 3}, ret='eax',
         out=HULLS + [(A + 0x120, 20, 'bytes'), (G_HDR, 4, 'bytes'), logout(4)], n=400, run=run),
]
def _boneent(r, u):
    s = Stubs(u); s.add(0x0C9080, ['s0'], eax=HDR)
    fake = SCRATCH + 0xA0000; s.add(fake, ['s0', 's1', 's2', 's3*12', 's4*12', 's5*4', 's6*2', 's7', 's8'])
    wr(u, API, 'iI', 1, fake); wr(u, G_API, 'I', API)
    hdr(r, u, 1); wr(u, HDR + 0xD4, 'ii', 4, 0x800)
    for i in range(4): wr(u, HDR + 0x800 + 0x58 * i + 0x24, 'i3f', r.randrange(8), *[r.uniform(-20, 20) for _ in range(3)])
    u.mem_write(E, b'\0' * 0x318); mi = r.randrange(1, 4); wr(u, 0x620110 + 4 * mi, 'I', MOD); wr(u, E + 0x134, 'i', mi)
    wr(u, E + 0x1A8, 'i', r.randrange(4)); wr(u, E + 0x1B0, 'f', r.uniform(0, 255)); wr(u, E + 0xD0, '3f', *[r.uniform(-89, 89) for _ in range(3)])
    wr(u, E + 0x88, '3f', *[r.uniform(-1000, 1000) for _ in range(3)]); u.mem_write(E + 0x1BC, bytes(r.randrange(256) for _ in range(6)))
    return [E, r.randrange(4), r.choice([0, A + 0x100]), A + 0x110]
BOUT = [(A + 0x100, 12, 'bytes'), (G_HDR, 4, 'bytes'), logout(4)]
CASES += [
    dict(orig=0x08BD40, new='GetBonePosition', args=_boneent, out=BOUT, n=200, run=run),
    dict(orig=0x08BE20, new='GetAttachment', args=_boneent, out=BOUT, n=200, run=run),
]
# ---- the default bone set-up ----
import struct as _st
from w10env import heap
def quat(r, u, a):
    v = [r.gauss(0, 1) for _ in range(4)]; n = sum(x * x for x in v) ** 0.5; wr(u, a, '4f', *[x / n for x in v])
def _aq(r, u):
    wr(u, A, '3f', *[r.choice([0.0, 90.0, r.uniform(-360, 360)]) for _ in range(3)]); return [A, A + 0x10]
def _slerp(r, u):
    p, q = A, A + 0x10; quat(r, u, p); w = r.randrange(5)
    if w == 0: u.mem_write(q, bytes(u.mem_read(p, 16)))
    elif w == 1: wr(u, q, '4f', *[-x for x in _st.unpack('<4f', u.mem_read(p, 16))])
    elif w == 2: v = _st.unpack('<4f', u.mem_read(p, 16)); wr(u, q, '4f', v[0] + 1e-4, v[1], v[2], v[3])
    else: quat(r, u, q)
    if r.random() < 0.1: v = _st.unpack('<4f', u.mem_read(p, 16)); wr(u, q, '4f', -v[1], v[0], -v[3], v[2])
    return [p, q, _st.unpack('<I', _st.pack('<f', r.choice([0.0, 1.0, 0.5, r.random()])))[0], A + 0x20]
SLERPG = [(0x6A3848, 4, 'bytes'), (0x6A2020, 4, 'bytes'), (0x6A3850, 4, 'bytes'), (0x6A61D4, 4, 'bytes'), (0x6A3840, 4, 'bytes')]
def _qm(r, u): quat(r, u, A); return [A, A + 0x10]
NB = 6
def studio(r, u, nseq=3, valid=False):
    """header (HDR), bones, controllers, sequences (2 groups), compressed animations"""
    u.mem_write(HDR, b'\0' * 0x8000); nb = r.choice([1, 3, NB]); par = [-1] + [r.randrange(i) for i in range(1, nb)]
    bones, ctl, seqs, grp, data = 0x200, 0x900, 0xA00, 0x1000, 0x1200; nc = r.randrange(0, 7)
    wr(u, HDR + 0x8C, 'iiii', nb, bones, nc, ctl); wr(u, HDR + 0xA4, 'iiii', nseq, seqs, 2, grp)
    for i in range(nb):
        b = HDR + bones + 0x70 * i
        wr(u, b + 0x20, 'ii6i', par[i], 0, *[r.choice([-1, -1, r.randrange(nc) if nc else -1] if valid else [-1, -1, r.randrange(6)]) for _ in range(6)])
        wr(u, b + 0x40, '12f', *[r.uniform(-30, 30) for _ in range(3)], *[r.uniform(-3, 3) for _ in range(3)], *[r.uniform(0, 0.05) for _ in range(6)])
    for i in range(6):
        a = r.uniform(-180, 180)
        wr(u, HDR + ctl + 0x18 * i, 'ii2fii', 0, r.choice([1, 2, 4, 8, 16, 32, 0x8008, 0x8010, 0x8020] + ([] if valid else [0, 3])), a, r.choice([a + 60, a + 360, a - 40]), 0, r.randrange(6))
    wr(u, HDR + grp + 0x64, 'i', 0); u.mem_write(HDR + grp + 0x68 + 0x20, b'models/x01.mdl\0')
    pos = data
    for i in range(nseq):
        s = HDR + seqs + 0xB0 * i; nf = r.choice([1, 2, 10, 30]); bl = r.choice([1, 2, 2]); g = r.choice([0, 0, 1])
        an = pos; pos += 12 * nb * bl
        wr(u, s + 0x38, 'i', nf); wr(u, s + 0x78, 'ii', bl, an); wr(u, s + 0x9C, 'i', g)
        for k in range(nb * bl):
            for c in range(6):
                if r.random() < 0.3: continue
                v = pos; off = v - (an + 12 * k); wr(u, HDR + an + 12 * k + 2 * c, 'H', off); left = nf + 1
                while left > 0:
                    tot = min(left, r.randrange(1, 6)); val = r.randrange(1, tot + 1)
                    u.mem_write(HDR + pos, bytes([val, tot])); wr(u, HDR + pos + 2, '%dh' % val, *[r.randrange(-300, 300) for _ in range(val)]); pos += 2 + 2 * val; left -= tot
                u.mem_write(HDR + pos, bytes([1, 50])); wr(u, HDR + pos + 2, '3h', r.randrange(-300, 300), 7, 8); pos += 8
        pos = (pos + 3) & ~3
    assert pos < 0x8000
    wr(u, G_HDR, 'I', HDR)
    return nb
def _adj(r, u):
    studio(r, u); c = A + 0x40; u.mem_write(c, bytes(r.choice([0, 1, 127, 128, 254, 255, r.randrange(256)]) for _ in range(16)))
    return [_st.unpack('<I', _st.pack('<f', r.choice([0.0, 1.0, r.random()])))[0], A, c, c + 8 if r.random() < 0.8 else c, r.choice([0, 30, 64, 65, 255])]
def _bq(r, u):
    nb = studio(r, u); i = r.randrange(nb); s = r.randrange(3); an = _st.unpack('<i', u.mem_read(HDR + 0xA00 + 0xB0 * s + 0x7C, 4))[0]
    nf = _st.unpack('<i', u.mem_read(HDR + 0xA00 + 0xB0 * s + 0x38, 4))[0]
    wr(u, A, '8f', *[r.uniform(-1, 1) for _ in range(8)])
    return [r.randrange(nf), _st.unpack('<I', _st.pack('<f', r.choice([0.0, r.random()])))[0], HDR + 0x200 + 0x70 * i, HDR + an + 12 * i, A, A + 0x40]
def _bp(r, u):
    a = _bq(r, u)
    if r.random() < 0.2: a[4] = 0
    return a
def _sb(r, u):
    studio(r, u); b = SCRATCH + 0x30000
    for i in range(NB): quat(r, u, b + 16 * i); quat(r, u, b + 0x200 + 16 * i); wr(u, b + 0x400 + 12 * i, '3f', *[r.uniform(-20, 20) for _ in range(3)]); wr(u, b + 0x600 + 12 * i, '3f', *[r.uniform(-20, 20) for _ in range(3)])
    return [b, b + 0x400, b + 0x200, b + 0x600, _st.unpack('<I', _st.pack('<f', r.choice([-1.0, 0.0, 0.4, 1.0, 2.0, r.random()])))[0]]
def getanim_env(r, u, s):
    heap(u); s.add(0x0C9080, ['s0'], eax=r.choice([0, 1])); s.add(0x03F7B0, ['s0$', 's1'])
    cu = SCRATCH + 0x38000; wr(u, cu, '16I', *[HDR] * 16)
    u.mem_write(MOD, b'\0' * 0x188); wr(u, MOD + 0x7C, 'I', r.choice([0, cu]))
def _getanim(r, u):
    s = Stubs(u); studio(r, u); getanim_env(r, u, s)
    return [MOD, HDR + 0xA00 + 0xB0 * r.randrange(3)]
BONES = [(0x4C04D8, 16 * NB, 'bytes'), (0x4C12E8, 12 * NB, 'bytes'), (0x4BE2D8, 16 * NB, 'bytes'), (0x4A48D0, 12 * NB, 'bytes'), (0x6A61A0, 48 * (NB + 1), 'bytes')]
# adj[] entries of controllers that are not there, or of a type the switch skips, are stack garbage in the original:
# the set-up test uses only valid controllers
def _setup(r, u):
    s = Stubs(u); nb = studio(r, u, valid=True); getanim_env(r, u, s)
    wr(u, A, '6f', *[r.uniform(-180, 180) for _ in range(3)], *[r.uniform(-500, 500) for _ in range(3)]); c = A + 0x20; u.mem_write(c, bytes(r.randrange(256) for _ in range(8)))
    u.mem_write(0x4C04D8, b'\0' * 16 * NB); u.mem_write(0x4BE2D8, b'\0' * 16 * NB)
    return [MOD, _st.unpack('<I', _st.pack('<f', r.choice([0.0, r.uniform(0, 255)])))[0], r.choice([-1, 0, 1, 2, 3]), A, A + 12, c, c + 4, r.choice([-1, -1, -2, 0, 2, 5, 9]), 0]
CASES += [
    dict(orig=0x08A560, new='R_AngleQuaternion', args=_aq, orig_regs={'ecx': 0, 'eax': 1}, out=[(A + 0x10, 16, 'bytes')], n=300, run=run),
    dict(orig=0x08A610, new='R_QuaternionSlerp', args=_slerp, orig_regs={'edi': 0, 'esi': 1, 'ebx': 3}, out=[(A, 0x30, 'bytes')] + SLERPG, n=500, run=run),
    dict(orig=0x08A840, new='QuaternionMatrix', args=_qm, orig_regs={'eax': 0, 'ecx': 1}, out=[(A + 0x10, 48, 'bytes')], n=200, run=run),
    dict(orig=0x08A920, new='R_StudioCalcBoneAdj', args=_adj, orig_regs={'ebx': 2}, out=[(A, 32, 'bytes')], n=500, run=run),
    dict(orig=0x08AB30, new='R_StudioCalcBoneQuaterion', args=_bq, out=[(A, 0x50, 'bytes')] + SLERPG, n=500, run=run),
    dict(orig=0x08ACD0, new='R_StudioCalcBonePosition', args=_bp, orig_regs={'eax': 2}, out=[(A, 0x50, 'bytes')], n=500, run=run),
    dict(orig=0x08AE10, new='R_StudioSlerpBones', args=_sb, orig_regs={'edx': 1, 'ecx': 3}, out=[(SCRATCH + 0x30000, 0x800, 'bytes')] + SLERPG, n=300, run=run),
    dict(orig=0x08AF40, new='R_GetAnim', args=_getanim, orig_regs={'ebx': 1}, ret='eax', out=[(MOD + 0x7C, 4, 'bytes'), (0x0C400000, 0x100, 'bytes'), logout(4)], n=200, run=run),
    dict(orig=0x08AFE0, new='R_StudioSetupBones', args=_setup, out=BONES + SLERPG + [(0x6A61E0, 48 * NB, 'bytes'), logout(4)], n=300, run=run),
]
def _rot(r, u):
    wr(u, 0x6A61A0, '12f', *[r.uniform(-1, 1) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12)]); wr(u, A, '3f', *[r.uniform(-100, 100) for _ in range(3)])
    return [A, A + 0x10]
CASES += [dict(orig=0x08C320, new='R_StudioTransformByRotation', args=_rot, orig_regs={'eax': 0, 'ecx': 1}, out=[(A + 0x10, 12, 'bytes')], n=200, run=run)]
