"""agent w45: client studio rendering (r_studio.c)"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i
from test_r_tracer_w43 import view, unit
from test_r_beam_w42 import rnd, rv
N = int(os.environ.get('W45N', 500))
HDR, ENT = SCRATCH + 0x10000, SCRATCH + 0x20000
def studio(r, u, nseq=None):
    """a studio header with nseq sequences at HDR, the current entity at ENT, a rotation matrix"""
    u.mem_write(HDR, rnd(r, 0xF4)); nseq = nseq or r.randrange(1, 6)
    for o in (0x58, 0x70):
        wr(u, HDR + o, '6f', *r.choice([[0.0] * 6, [r.uniform(-40, 0)] * 3 + [r.uniform(0, 40)] * 3,
                                        [0.0, r.uniform(-1, 1), 0.0] + [r.uniform(0, 40) for _ in range(3)]]))
    wr(u, HDR + 0xA4, 'ii', nseq, 0x100)
    for i in range(nseq):
        a = HDR + 0x100 + 0xB0 * i; u.mem_write(a, rnd(r, 0xB0))
        wr(u, a + 0x60, '6f', *[r.uniform(-60, 0) for _ in range(3)] + [r.uniform(0, 60) for _ in range(3)])
    wr(u, 0x4C12D8, 'I', HDR)
    u.mem_write(ENT, rnd(r, 0x74C)); wr(u, 0x6E7FA4, 'I', ENT)
    org = view(r, u); wr(u, ENT + 0x6C0, '3f', *[o + r.uniform(-800, 800) for o in org])
    wr(u, ENT + 0x203, 'B', r.choice([0, 1, 2, nseq - 1, nseq, 200]))
    f, rt, up = unit(r), unit(r), unit(r)
    wr(u, 0x6A61A0, '12f', *(f + [r.uniform(-500, 500) + org[0]] + rt + [org[1] + r.uniform(-500, 500)] + up + [org[2] + r.uniform(-300, 300)]))
    return org
def frustum(r, u, org):
    for i in range(4):
        n = unit(r); d = sum(a * b for a, b in zip(n, org)) + r.uniform(-100, 100)
        wr(u, 0x6E8840 + 0x14 * i, '4fBB', *n, d, r.choice([0, 1, 2, 3, 5]), sum((n[k] < 0) << k for k in range(3)))
def _bbox(r, u):
    org = studio(r, u); frustum(r, u, org)
    wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x636CE8, 'i', r.choice([1, 8])); wr(u, 0x778A5C, 'i', r.choice([1, 8]))
    wr(u, 0x378AE8, 'f', r.choice([0.0, 1.0]))
    return []
CASES = [dict(orig=0x08BF60, new='R_StudioCheckBBox', args=_bbox, ret='eax', out=[(ENT + 0x1FE, 0x10, 'bytes')], n=N)]
SUB, TRI_, VERTS, OUT = SCRATCH + 0x30000, SCRATCH + 0x40000, SCRATCH + 0x50000, SCRATCH + 0x60000
def submodel(r, u, nverts):
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, 0x4C12D8, 'I', HDR); u.mem_write(SUB, rnd(r, 0x70)); wr(u, 0x4A0298, 'I', SUB)
    wr(u, SUB + 0x50, 'i', nverts)
def _normtab(r, u):
    nv = r.randrange(0, 60); submodel(r, u, nv); nm = r.randrange(0, 4)
    wr(u, SUB + 0x48, 'ii', nm, 0x1000); u.mem_write(0x4CAF58, rnd(r, 64 * 4))
    off = 0x2000
    for j in range(nm):
        wr(u, HDR + 0x1000 + 0x14 * j, '5i', r.randrange(10), off, 0, 0, 0)
        cmds = []
        for k in range(r.randrange(0, 4)):
            c = r.randrange(1, 6); cmds.append(c if r.random() < 0.5 else -c)
            for _ in range(c): cmds += [r.randrange(max(nv, 1)), r.randrange(100), r.randrange(100), r.randrange(100)]
        cmds.append(0); u.mem_write(HDR + off, struct.pack('<%dh' % len(cmds), *cmds)); off += 2 * len(cmds) + 2
    return []
CASES += [dict(orig=0x08C3A0, new='R_StudioBuildNormalTable', args=_normtab, out=[(0x4CAF58, 64 * 4, 'bytes')], n=N)]
def _glow(r, u):
    nv = r.randrange(0, 40); submodel(r, u, nv); nb = r.randrange(0, 20); wr(u, HDR + 0x8C, 'i', nb)
    s = Stubs(u); s.add(0x093C20, ['s0', 's1', 's2', 's3'])
    wr(u, SUB + 0x54, 'i', 0x1000); wr(u, SUB + 0x64, 'i', 0x2000)
    u.mem_write(HDR + 0x1000, bytes(r.randrange(nb or 1) for _ in range(nv)))
    wr(u, HDR + 0x2000, '%df' % (30 * 3), *[r.uniform(-1, 1) for _ in range(90)])
    wr(u, 0x4CAF58, '%di' % max(nv, 1), *[r.randrange(30) for _ in range(max(nv, 1))])
    wr(u, VERTS, '%df' % (3 * max(nv, 1)), *[r.uniform(-50, 50) for _ in range(3 * max(nv, 1))])
    wr(u, 0x6A61E0, '%df' % (12 * 20), *[r.uniform(-2, 2) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12 * 20)])
    u.mem_write(ENT, rnd(r, 0x74C)); wr(u, 0x6E7FA4, 'I', ENT); u.mem_write(0x4C7348, rnd(r, 0x80))
    wr(u, 0x3773CC, 'f', r.uniform(0, 5)); wr(u, 0x74A290, 'd', r.uniform(0, 3000)); u.mem_write(OUT, rnd(r, 40 * 12))
    return [VERTS, OUT]
CASES += [dict(orig=0x08C440, new='R_StudioGlowShell', args=_glow, orig_regs={'eax': 0},
               out=[(OUT, 40 * 12, 'bytes'), (0x4C7348, 0x80, 'bytes'), (0x4C7138, 12, 'bytes'), (0x4C12D8 + 0x10000 - 0x10000, 4, 'bytes'), (SCRATCH + 0xC000, 0x100, 'bytes')], n=N)]
def _tv(r, u):
    wr(u, 0x6A61E0, '%df' % (12 * 8), *[r.uniform(-2, 2) if k % 4 != 3 else r.uniform(-500, 500) for k in range(12 * 8)])
    wr(u, VERTS, '3f', *rv(r)); u.mem_write(OUT, rnd(r, 12))
    return [r.randrange(8), VERTS, OUT]
CASES += [dict(orig=0x08E720, new='R_StudioTransformVertex', args=_tv, orig_regs={'eax': 0, 'ecx': 1, 'edx': 2}, out=[(OUT, 12, 'bytes')], n=N)]
