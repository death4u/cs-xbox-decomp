"""agent w48: the engine's client studio renderer (r_studio.c)"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i, ftramp, FT_O, OUTF, logout
from test_r_beam_w42 import rnd, rv
N = int(os.environ.get('W48N', 300))
HDR, ENT = SCRATCH + 0x10000, SCRATCH + 0x20000
CURENT, PSTUDIOHDR, ROTMAT, BONEXF = 0x6E7FA4, 0x4C12D8, 0x6A61A0, 0x6A61E0
CLTIME, DOINTERP = 0x74A290, 0x378AC4
def entity(r, u, at=ENT, cur=True):
    """a client entity with sane floats in the fields the studio code reads"""
    u.mem_write(at, rnd(r, 0x74C))
    t = r.uniform(10, 1000); wr(u, CLTIME, 'd', t + r.choice([0.0, r.uniform(-2, 2), r.uniform(-0.05, 0.05)]))
    wr(u, at + 0x22E, 'ff', t, r.choice([1.0, 0.0, r.uniform(-2, 4)]))       # animtime, framerate
    wr(u, at + 0x688, 'f', t - r.choice([0.0, 0.1, r.uniform(0, 1.5), 0.005]))  # prevanimtime
    wr(u, at + 0x21E, 'ff', r.uniform(0, 255), 1.0)                            # frame, scale
    wr(u, at + 0x242, '6f', *rv(r), *[r.uniform(-360, 360) for _ in range(3)])  # curstate origin, angles
    wr(u, at + 0x694, '6f', *rv(r), *[r.uniform(-360, 360) for _ in range(3)])  # prevorigin, prevangles
    wr(u, at + 0x6C0, '6f', *rv(r), *[r.uniform(-360, 360) for _ in range(3)])  # origin, angles
    wr(u, at + 0x206, 'B', r.choice([0, 4, 4, 5, 8]))
    wr(u, DOINTERP, 'i', r.choice([0, 1, 1]))
    if cur: wr(u, CURENT, 'I', at)
def _setup(r, u):
    entity(r, u); u.mem_write(ROTMAT, rnd(r, 48)); return []
CASES = [dict(orig=0x08C590, new='R_StudioSetUpTransform', args=_setup, out=[(ROTMAT, 48, 'bytes')], n=N)]
def _interp(r, u):
    entity(r, u); ftramp(u, 0x08C7A0, 'R_StudioEstimateInterpolant'); return []
CASES += [dict(orig=FT_O, new='w3_ftramp', args=_interp, out=[(OUTF, 4, 'bytes')], n=N)]
SEQ = SCRATCH + 0x30000
def seqdesc(r, u, at=SEQ):
    u.mem_write(at, rnd(r, 0xB0))
    wr(u, at + 0x20, 'fi', r.choice([30.0, 10.0, r.uniform(0, 60)]), r.choice([0, 1, 3, 0x40]))
    wr(u, at + 0x38, 'i', r.choice([0, 1, 2, 10, r.randrange(1, 200)]))
    wr(u, at + 0x44, 'ii', r.randrange(0x200), r.randrange(4))   # motiontype, motionbone
    wr(u, at + 0x4C, '3f', *rv(r, 100))
def _frame(r, u):
    entity(r, u); seqdesc(r, u); ftramp(u, 0x08C9F0, 'R_StudioEstimateFrame'); return [SEQ]
CASES += [dict(orig=FT_O, new='w3_ftramp', args=_frame, orig_regs={'ecx': 0}, out=[(OUTF, 4, 'bytes')], n=N)]
MDL = SCRATCH + 0x40000
def _clframe(r, u):
    entity(r, u, SCRATCH + 0x50000); entity(r, u); wr(u, CURENT, 'I', SCRATCH + 0x50000)
    u.mem_write(MDL, rnd(r, 0x190)); wr(u, MDL + 0x44, 'i', r.choice([3, 3, 3, 1]))
    wr(u, MDL + 0x40, 'i', 0); wr(u, MDL + 0x184, 'I', HDR)   # loaded: cache.data
    wr(u, ENT + 0x70C, 'I', r.choice([MDL, MDL, MDL, 0]))
    nseq = r.randrange(1, 5); wr(u, HDR + 0xA4, 'ii', nseq, 0x100); wr(u, ENT + 0x203, 'B', r.randrange(nseq))
    for i in range(nseq): seqdesc(r, u, HDR + 0x100 + 0xB0 * i)
    ftramp(u, 0x08CAF0, 'CL_StudioEstimateFrame'); return [ENT]
CASES += [dict(orig=FT_O, new='w3_ftramp', args=_clframe, orig_regs={'eax': 0}, out=[(OUTF, 4, 'bytes'), (CURENT, 4, 'bytes')], n=N)]
ANIM, POS, Q = SCRATCH + 0x60000, SCRATCH + 0x70000, SCRATCH + 0x78000
def studiohdr(r, u, nbones):
    """bones with controllers and one animation set whose channels are either constant or 255-frame value streams"""
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR)
    wr(u, HDR + 0x4, 'i', 10)
    wr(u, HDR + 0x8C, 'ii', nbones, 0x1000)
    nctl = r.randrange(0, 5); wr(u, HDR + 0x94, 'ii', nctl, 0x3000)
    for i in range(nctl):
        wr(u, HDR + 0x3000 + 0x18 * i, 'iiffii', r.randrange(max(nbones, 1)), r.choice([1, 2, 4, 8, 0x10, 0x20, 0x8008, 0x8020]),
           r.uniform(-90, 0), r.uniform(0, 90), 0, r.choice([0, 1, 2, 3, 4]))
    for i in range(nbones):
        b = HDR + 0x1000 + 0x70 * i; u.mem_write(b, rnd(r, 32))
        wr(u, b + 0x20, '8i', r.randrange(-1, i) if i else -1, 0, *[r.choice([-1, -1, r.randrange(nctl)]) if nctl else -1 for _ in range(6)])
        wr(u, b + 0x28 + 0x18, '12f', *[r.uniform(-3, 3) for _ in range(6)], *[r.choice([0.0, r.uniform(0, 0.01)]) for _ in range(6)])
    off = 0x8000
    for i in range(nbones):
        a = ANIM + 12 * i; offs = []
        for k in range(6):
            if r.random() < 0.5: offs.append(0); continue
            offs.append(off - 12 * i)
            u.mem_write(ANIM + off, bytes([255, 255]) + struct.pack('<255h', *[r.randrange(-3000, 3000) for _ in range(255)]))
            off += 2 + 510
        wr(u, a, '6H', *offs)
def _rot(r, u):
    entity(r, u); seqdesc(r, u); nb = r.randrange(0, 6); studiohdr(r, u, nb)
    wr(u, ENT + 0x680, 'B', r.randrange(256)); wr(u, ENT + 0x25D, '4B', *rnd(r, 4)); wr(u, ENT + 0x6B4, '4B', *rnd(r, 4))
    wr(u, SEQ + 0x48, 'i', r.randrange(max(nb, 1)))
    u.mem_write(POS, rnd(r, 12 * 8)); u.mem_write(Q, rnd(r, 16 * 8))
    nf = struct.unpack('<i', u.mem_read(SEQ + 0x38, 4))[0]
    f = r.choice([r.uniform(-1, max(nf, 1)), -0.005, 0.0, r.uniform(0, 250)])
    return [POS, Q, SEQ, ANIM, f2i(f)]
CASES += [dict(orig=0x08C800, new='R_StudioCalcRotations', args=_rot, orig_regs={'eax': 3},
               out=[(POS, 12 * 8, 'bytes'), (Q, 16 * 8, 'bytes')], n=N)]
PINFO = SCRATCH + 0x58000
def studioseqs(r, u, nb):
    """sequences 0..nseq-1 at HDR + 0x100 with 1, 2 or 4 blends; their animations at ANIM (seqgroup 0, data 0)"""
    nseq = r.randrange(1, 4); wr(u, HDR + 0xA4, 'ii', nseq, 0x100)
    wr(u, HDR + 0xAC, 'ii', 1, 0x900); u.mem_write(HDR + 0x900, rnd(r, 0x68)); wr(u, HDR + 0x900 + 0x64, 'i', ANIM - HDR)
    for i in range(nseq):
        a = HDR + 0x100 + 0xB0 * i; seqdesc(r, u, a)
        wr(u, a + 0x48, 'i', r.randrange(max(nb, 1)))
        wr(u, a + 0x78, 'ii', r.choice([1, 2, 4, 4]), 0)
        wr(u, a + 0x9C, 'i', 0)
    return nseq
def _bones(r, u):
    entity(r, u); nb = r.randrange(0, 6); studiohdr(r, u, nb)
    # 4 blends x nb bones of animations: copy the first set
    u.mem_write(ANIM + 12 * nb, bytes(u.mem_read(ANIM, 12 * nb)) * 3)
    for k in range(1, 4):
        for i in range(nb):
            offs = struct.unpack('<6H', u.mem_read(ANIM + 12 * i, 12))
            wr(u, ANIM + 12 * (k * nb + i), '6H', *[o - 12 * k * nb if o else 0 for o in offs])
    for i in range(nb):
        if r.random() < 0.3: u.mem_write(HDR + 0x1000 + 0x70 * i, b'Bip01 Spine\0')
    nseq = studioseqs(r, u, nb)
    wr(u, ENT + 0x203, 'B', r.choice([0, nseq - 1, nseq, 77]))
    wr(u, ENT + 0x680, 'B', r.randrange(256)); wr(u, ENT + 0x25D, '4B', *rnd(r, 4)); wr(u, ENT + 0x6B4, '4B', *rnd(r, 4))
    wr(u, ENT + 0x68C, 'f', r.choice([0.0, struct.unpack('<d', u.mem_read(CLTIME, 8))[0] - r.uniform(0, 0.3)]))
    wr(u, ENT + 0x6AC, 'if', r.choice([0, nseq - 1, nseq, 0]), r.uniform(-1, 40))
    wr(u, 0x4D2F64, 'I', SCRATCH + 0x5F000)
    if r.random() < 0.5:
        wr(u, 0x4C2F30, 'I', PINFO); u.mem_write(PINFO, rnd(r, 0x24C))
        wr(u, PINFO + 0x17C, 'if', r.choice([0, 1, nseq - 1, nseq, 9]), r.uniform(0, 40))
    else: wr(u, 0x4C2F30, 'I', 0)
    u.mem_write(ROTMAT, struct.pack('<12f', *[r.uniform(-1, 1) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12)]))
    s = Stubs(u); s.add(0x03B2A0, ['ecx', 'eax'])
    return []
CASES += [dict(orig=0x08CB50, new='R_StudioSetupBonesClient', args=_bones,
               out=[(BONEXF, 48 * 6, 'bytes'), (0x6A0820, 48 * 6, 'bytes'), (ENT + 0x1FE, 0x74C - 0x1FE, 'bytes'), (PINFO, 0x200, 'bytes'), logout(8)], n=N)]
NAMES = [b'Bip01', b'Bip01 Spine', b'bip01 spine', b'Bip01 R Hand', b'BIP01 R HAND', b'Gun', b'x' * 40, b'', b'Bip01 L Foot']
def _save(r, u):
    nb = r.randrange(0, 8); u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); wr(u, HDR + 0x8C, 'ii', nb, 0x1000)
    for i in range(nb): u.mem_write(HDR + 0x1000 + 0x70 * i, rnd(r, 0x70)); u.mem_write(HDR + 0x1000 + 0x70 * i, r.choice(NAMES)[:31] + b'\0' if r.random() < 0.8 else rnd(r, 32))
    u.mem_write(BONEXF, rnd(r, 48 * 8)); u.mem_write(0x6A0820, rnd(r, 48 * 8)); u.mem_write(0x69F800, rnd(r, 32 * 8))
    return []
CASES += [dict(orig=0x08D1A0, new='R_StudioSaveBones', args=_save,
               out=[(0x6A61D0, 4, 'bytes'), (0x69F800, 32 * 8, 'bytes'), (0x6A2040, 48 * 8, 'bytes'), (0x69E000, 48 * 8, 'bytes')], n=N)]
def _merge(r, u):
    entity(r, u); nb = r.randrange(0, 6); studiohdr(r, u, nb); studioseqs(r, u, nb)
    wr(u, ENT + 0x203, 'B', r.choice([0, 1, 5]))
    for i in range(nb): u.mem_write(HDR + 0x1000 + 0x70 * i, r.choice(NAMES)[:31] + b'\0')
    nc = r.randrange(0, 6); wr(u, 0x6A61D0, 'i', nc)
    for j in range(nc): u.mem_write(0x69F800 + 32 * j, r.choice(NAMES)[:31].ljust(32, b'\0'))
    u.mem_write(0x6A2040, rnd(r, 48 * 6)); u.mem_write(0x69E000, rnd(r, 48 * 6))
    u.mem_write(ROTMAT, struct.pack('<12f', *[r.uniform(-1, 1) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12)]))
    s = Stubs(u); s.add(0x03B2A0, ['ecx', 'eax'])
    return [SCRATCH + 0x5F000]
CASES += [dict(orig=0x08D310, new='R_StudioMergeBones', args=_merge,
               out=[(BONEXF, 48 * 6, 'bytes'), (0x6A0820, 48 * 6, 'bytes'), (ENT + 0x203, 1, 'bytes'), logout(8)], n=N)]
from w45util import big, bigout, bigreset
def tri_stubs(u):
    s = Stubs(u); bigreset(u)
    big(s, 0x093E30, ['s0', 's1'], eax=1); big(s, 0x093A80, ['s0']); big(s, 0x093AA0, [])
    big(s, 0x093B00, ['s0', 's1', 's2', 's3']); big(s, 0x093C20, ['s0', 's1', 's2', 's3']); big(s, 0x093AB0, ['s0', 's1'])
    big(s, 0x093AD0, ['s0*12']); big(s, 0x093AE0, ['s0', 's1', 's2']); big(s, 0x093CB0, ['s0']); big(s, 0x093D00, ['s0'])
    big(s, 0x093E00, ['s0'])
    return s
def lighting(r, u):
    wr(u, 0x6A384C, 'f', r.uniform(-50, 200)); wr(u, 0x69DFC0, 'f', r.uniform(0, 200))
    wr(u, 0x6E7AE0, '3f', *[r.uniform(-1, 1) for _ in range(3)])
    wr(u, 0x6A5B80, '%df' % (3 * 16), *[r.uniform(-1.2, 1.2) for _ in range(48)])
    wr(u, 0x37A11C, 'f', r.choice([1.0, 1.5, 0.5, r.uniform(0, 3)]))
    wr(u, 0x5E4340, '1024i', *[r.randrange(-50, 1100) for _ in range(1024)])
def _hulls(r, u):
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); nh = r.randrange(0, 5); wr(u, HDR + 0x9C, 'ii', nh, 0x400)
    for i in range(nh): wr(u, HDR + 0x400 + 0x20 * i, 'ii6f', r.choice([-1, 0, 3, 7]), r.choice([0, 1, 5, 9, -3]), *[r.uniform(-20, 0) for _ in range(3)], *[r.uniform(0, 20) for _ in range(3)])
    wr(u, 0x6A0820, '%df' % (12 * 8), *[r.uniform(-1, 1) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12 * 8)])
    wr(u, 0x6A0820 - 48, '12f', *[r.uniform(-1, 1) for k in range(12)])
    lighting(r, u); tri_stubs(u); return []
CASES += [dict(orig=0x08D600, new='R_StudioDrawHulls', args=_hulls, out=[bigout()], n=N)]
def _hbounds(r, u):
    _hulls(r, u); entity(r, u); return []
CASES += [dict(orig=0x08D920, new='R_StudioCalcHitboxBounds', args=_hbounds, out=[(ENT + 0x730, 0x1C, 'bytes')], n=N)]
CASES += [dict(orig=0x08D600, new='R_StudioDrawHulls', args=_hulls, out=[bigout()], n=50)]
def _absbox(r, u):
    entity(r, u); u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); wr(u, HDR + 0xA8, 'i', 0x100)
    wr(u, ENT + 0x203, 'B', r.randrange(3))
    for i in range(3): seqdesc(r, u, HDR + 0x100 + 0xB0 * i); wr(u, HDR + 0x100 + 0xB0 * i + 0x60, '6f', *[r.uniform(-60, 60) for _ in range(6)])
    lighting(r, u); tri_stubs(u); return []
CASES += [dict(orig=0x08DDD0, new='R_StudioDrawAbsBBox', args=_absbox, out=[bigout()], n=N)]
LIGHTS, VERT, OUTL = SCRATCH + 0x7F000, SCRATCH + 0x7F100, SCRATCH + 0x7F200
def lxf(r, u):
    wr(u, 0x6A0820, '%df' % (12 * 8), *[r.uniform(-1, 1) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12 * 8)])
def _lstr(r, u):
    lxf(r, u); nl = r.randrange(0, 4); wr(u, 0x6A3844, 'i', nl)
    for i in range(3): wr(u, LIGHTS + 0x40 * i, '3f', *rv(r, 600)); wr(u, 0x69DFD0 + 4 * i, 'I', LIGHTS + 0x40 * i)
    bone = r.randrange(8); age = r.randrange(5); wr(u, 0x6A79E0, 'i', age)
    u.mem_write(0x4C2D30, rnd(r, 32)); wr(u, 0x4C2D30 + 4 * bone, 'i', r.choice([age, age + 1]))
    u.mem_write(0x4BF2D8, rnd(r, 0x24 * 8)); wr(u, VERT, '3f', *rv(r, 50)); u.mem_write(OUTL, rnd(r, 48))
    return [bone, VERT, OUTL]
CASES += [dict(orig=0x08E7A0, new='R_LightStrength', args=_lstr, orig_regs={'edi': 0},
               out=[(OUTL, 48, 'bytes'), (0x4BF2D8, 0x24 * 8, 'bytes'), (0x4C2D30, 32, 'bytes')], n=N)]
def _chrome(r, u):
    lxf(r, u); bone = r.randrange(8); age = r.randrange(5); wr(u, 0x6A79E0, 'i', age)
    u.mem_write(0x4C7348, rnd(r, 32)); wr(u, 0x4C7348 + 4 * bone, 'i', r.choice([age, age + 1, age + 1]))
    wr(u, 0x4C7138, '3f', *rv(r, 4000)); wr(u, 0x6E7AC0, '3f', *[r.uniform(-1, 1) for _ in range(3)])
    wr(u, 0x49FC98, '24f', *[r.uniform(-1, 1) for _ in range(24)]); wr(u, 0x4DA768, '24f', *[r.uniform(-1, 1) for _ in range(24)])
    wr(u, VERT, '3f', *[r.uniform(-1, 1) for _ in range(3)]); u.mem_write(OUTL, rnd(r, 8))
    return [OUTL, bone, VERT]
CASES += [dict(orig=0x08EAE0, new='R_StudioSetupChrome', args=_chrome, orig_regs={'eax': 1, 'edi': 2},
               out=[(OUTL, 8, 'bytes'), (0x49FC98, 96, 'bytes'), (0x4DA768, 96, 'bytes'), (0x4C7348, 32, 'bytes')], n=N)]
TMDL, THDR = SCRATCH + 0x80000, SCRATCH + 0x81000
def _loadtex(r, u):
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); wr(u, HDR + 0xB8, 'i', r.choice([0, 0, 0, 0x100]))
    u.mem_write(MDL, rnd(r, 0x190)); u.mem_write(MDL, r.choice([b'models/player/gign/gign.mdl', b'models/v_ak47.mdl', b'x' * 300, b'ab'])[:0x100] + b'\0')
    u.mem_write(TMDL, rnd(r, 0x190)); wr(u, TMDL + 0x184, 'I', THDR); u.mem_write(THDR, rnd(r, 0x100))
    wr(u, MDL + 0xAC, 'I', r.choice([0, TMDL]))
    s = Stubs(u); s.add(0x0C9080, ['s0'], eax=r.choice([0, 1])); s.add(0x048E40, ['eax$', 's0'], eax=TMDL); s.add(0x048F30, ['eax', 's0', 's1'], eax=TMDL)
    return [MDL]
CASES += [dict(orig=0x08ED70, new='R_LoadTextures', args=_loadtex, orig_regs={'ecx': 0}, ret='eax',
               out=[(MDL, 0x190, 'bytes'), (THDR, 0x100, 'bytes'), logout(4)], n=N)]
def _skin(r, u):
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, HDR + 0xB8, 'i', 0x200); u.mem_write(HDR + 0x200, rnd(r, 0x50 * 4))
    wr(u, 0x69DFC4, 'i', r.choice([0, 2, 3, 1])); s = Stubs(u); s.add(0x046900, ['ecx'])
    return [HDR, r.randrange(4)]
CASES += [dict(orig=0x08EEA0, new='R_StudioSetupSkin', args=_skin, out=[logout(2)], n=N)]
AL = SCRATCH + 0x82000
def _slight(r, u):
    lxf(r, u); u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); wr(u, HDR + 0x8C, 'i', r.randrange(0, 9))
    wr(u, AL, 'ii3fI', r.randrange(0, 256), r.randrange(0, 256), *[r.uniform(0, 1.2) for _ in range(3)], AL + 0x40)
    wr(u, AL + 0x40, '3f', *[r.uniform(-1, 1) for _ in range(3)])
    return [AL]
CASES += [dict(orig=0x08EED0, new='R_StudioSetupLighting', args=_slight,
               out=[(0x6A384C, 4, 'bytes'), (0x69DFC0, 4, 'bytes'), (0x6E7AE0, 12, 'bytes'), (0x6A5B80, 12 * 9, 'bytes'), (0x69DFB0, 12, 'bytes'), (0x6A3890, 12, 'bytes'), (0x69DFE0, 12, 'bytes')], n=N)]
def _smodel(r, u):
    entity(r, u); u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); nb = r.randrange(1, 4); wr(u, HDR + 0xCC, 'ii', nb, 0x300)
    for i in range(nb): wr(u, HDR + 0x300 + 0x4C * i + 0x40, 'iii', r.randrange(1, 5), r.choice([1, 2, 3, 6]), 0x800)
    wr(u, ENT + 0x236, 'i', r.randrange(-50, 100))
    return [r.randrange(5)]
CASES += [dict(orig=0x08F050, new='R_StudioSetupModel', args=_smodel, orig_regs={'eax': 0}, out=[(0x4D2F60, 4, 'bytes'), (0x4A0298, 4, 'bytes')], n=N)]
