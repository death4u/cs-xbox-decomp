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
