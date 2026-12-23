"""agent w52: the engine's client studio renderer, continued (r_studio.c)"""
import struct, os
from difftest import SCRATCH
from w3lib import Stubs, wr, f2i, logout
from test_r_beam_w42 import rnd, rv
from test_r_studio_w48 import HDR, ENT, PSTUDIOHDR, entity, tri_stubs, lighting, lxf
from w45util import bigout
N = int(os.environ.get('W52N', 300))
CASES = []
def _bones(r, u):
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR); nb = r.randrange(0, 8); wr(u, HDR + 0x8C, 'ii', nb, 0x1000)
    for i in range(nb):
        u.mem_write(HDR + 0x1000 + 0x70 * i, rnd(r, 0x70)); wr(u, HDR + 0x1000 + 0x70 * i + 0x20, 'i', r.choice([-1, r.randrange(max(i, 1)), r.randrange(nb)]))
    lxf(r, u)
    if r.random() < 0.2:   # coincident bones: zero-length vectors
        u.mem_write(0x6A0820 + 48 * 1, bytes(u.mem_read(0x6A0820, 48)))
    lighting(r, u); tri_stubs(u); return []
CASES += [dict(orig=0x08E060, new='R_StudioDrawBones', args=_bones, out=[bigout()], n=N)]
from test_r_studio_w48 import seqdesc, CLTIME
PINFO, PSTATE = SCRATCH + 0x58000, SCRATCH + 0x5A000
def gait_setup(r, u):
    entity(r, u)
    t = struct.unpack('<d', u.mem_read(CLTIME, 8))[0]
    wr(u, 0x74A298, 'd', t - r.choice([0.0, 0.01, 0.1, 0.3, 2.0, -0.1, r.uniform(-0.5, 1.5)]))
    u.mem_write(PINFO, rnd(r, 0x24C)); wr(u, 0x4C2F30, 'I', PINFO)
    wr(u, PINFO + 0x178, 'i', r.choice([5, 6])); wr(u, 0x6E7FA0, 'i', 5)
    wr(u, PINFO + 0x180, 'ff', r.uniform(-50, 300), r.uniform(-720, 720))
    o = struct.unpack('<3f', u.mem_read(ENT + 0x6C0, 12))
    d = r.choice([0.0, 0.0001, 0.5, 3.0, 40.0])
    wr(u, PINFO + 0x188, '3f', *[x + r.uniform(-d, d) for x in o])
    if r.random() < 0.2: wr(u, PINFO + 0x188, '3f', o[0], o[1], o[2] + r.uniform(-5, 5))
    wr(u, 0x371A34, 'f', r.choice([0.0, 1.0]))
    u.mem_write(PSTATE, rnd(r, 0xFB))
    v = [r.uniform(-300, 300) for _ in range(3)]
    if r.random() < 0.3: v[0] = v[1] = 0.0
    wr(u, PSTATE + 0x67, '3f', *v)
    wr(u, 0x4C2D28, 'f', r.uniform(-5, 5))
def _egait(r, u):
    gait_setup(r, u); return [PSTATE]
GOUT = [(0x4C2D28, 4, 'bytes'), (PINFO + 0x178, 0x1C, 'bytes'), (ENT + 0x6C0, 0x18, 'bytes')]
CASES += [dict(orig=0x08F310, new='R_StudioEstimateGait', args=_egait, orig_regs={'edx': 0}, out=GOUT, n=N)]
def _pgait(r, u):
    gait_setup(r, u)
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, PSTUDIOHDR, 'I', HDR)
    nseq = r.randrange(1, 5); wr(u, HDR + 0xA4, 'ii', nseq, 0x100)
    for i in range(6):
        a = HDR + 0x100 + 0xB0 * i; seqdesc(r, u, a)
        wr(u, a + 0x88, 'f', r.choice([-90.0, -45.0, 0.0]))         # blendstart[0]
        wr(u, a + 0x90, 'f', r.choice([90.0, 45.0, 0.0, 0.05]))     # blendend[0]
        wr(u, a + 0x4C, 'f', r.choice([0.0, -5.0, r.uniform(1, 300)]))
        wr(u, a + 0x38, 'i', r.choice([1, 2, 30, 100]))
    wr(u, ENT + 0x203, 'B', r.choice([0, nseq - 1, nseq, 200]))
    wr(u, PSTATE + 0x99, 'B', r.randrange(6))
    wr(u, ENT + 0x6CC, 'f', r.uniform(-30, 30))
    return [PSTATE]
CASES += [dict(orig=0x08F570, new='R_StudioProcessGait', args=_pgait, out=GOUT + [(ENT, 0x74C, 'bytes')], n=N)]
def _hasatt(r, u):
    u.mem_write(PSTATE, rnd(r, 0xFB)); wr(u, PSTATE + 0x9D, 'h', r.randrange(-3, 300))
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, HDR + 0xD4, 'i', r.choice([0, 0, 1, 4]))
    s = Stubs(u); s.add(0x02C200, ['edi'], eax=SCRATCH + 0x5F000); s.add(0x048D60, ['s0'], eax=HDR)
    return [r.choice([PSTATE, PSTATE, 0])]
CASES += [dict(orig=0x08F800, new='R_StudioWeaponHasAttachments', args=_hasatt, orig_regs={'eax': 0}, ret='eax', out=[logout(4)], n=N)]
