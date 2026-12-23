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
MDLX, WHDR, CLENTS, LDIFF = SCRATCH + 0x5F000, SCRATCH + 0x5E000, SCRATCH + 0x100000, SCRATCH + 0x5DFF0
MODELS = [b'gign', b'', b'leet', b'x' * 300, b'arctic']
def _dplayer(r, u):
    entity(r, u); u.mem_write(PSTATE, rnd(r, 0xFB))
    nmax = r.choice([1, 2, 16]); wr(u, 0x778A5C, 'i', nmax)
    idx = r.choice([0, 1, nmax - 1, nmax, -1, 5]); wr(u, PSTATE + 0xA, 'h', idx + 1)
    wr(u, 0x377DCC, 'f', r.choice([0.0, 1.0])); wr(u, 0x5EF7C0, 'i', r.choice([0, 1])); wr(u, 0x636CE8, 'i', r.choice([1, 8]))
    wr(u, PSTATE + 0x99, 'B', r.choice([0, 0, 3])); wr(u, PSTATE + 0x9D, 'h', r.choice([0, 0, 7]))
    if 0 <= idx < 17:
        pi = 0x7791F0 + 0x24C * idx; u.mem_write(pi, rnd(r, 0x24C))
        u.mem_write(pi + 0x130, r.choice(MODELS)[:63] + b'\0')
        wr(u, pi + 0x170, 'ii', r.choice([-5, 0, 100, 360, 400]), r.choice([-5, 0, 100, 360, 400]))
        st = 0x6A38A0 + 0x20C * idx; u.mem_write(st, rnd(r, 0x20C))
        u.mem_write(st, r.choice([bytes(u.mem_read(pi + 0x130, 64)).split(b'\0')[0], b'', b'gign'])[:200] + b'\0')
        wr(u, st + 0x208, 'I', r.choice([0, MDLX, SCRATCH + 0x5F800]))
    wr(u, ENT + 0x70C, 'I', r.choice([MDLX, SCRATCH + 0x5F800, 0]))
    wr(u, ENT, 'i', r.choice([0, 3]))
    wr(u, 0x551890, 'I', CLENTS); u.mem_write(CLENTS + 3 * 0x74C, rnd(r, 0x74C))
    wr(u, 0x371A20, 'f', r.choice([0.0, 1.0]))
    u.mem_write(HDR, rnd(r, 0xF4)); wr(u, HDR + 0xCC, 'i', r.choice([0, 1, 2])); wr(u, HDR + 0xD4, 'i', r.choice([0, 1, 4]))
    wr(u, 0x4C2F30, 'I', 0); u.mem_write(0x6A6180, rnd(r, 4)); u.mem_write(0x6A79E0, rnd(r, 4))
    s = Stubs(u)
    s.add(0x048E40, ['eax$', 's0'], eax=MDLX); s.add(0x048F30, ['eax', 's0', 's1'], eax=r.choice([MDLX, 0]))
    s.add(0x048D60, ['s0'], eax=HDR); s.add(0x02C200, ['edi'], eax=SCRATCH + 0x5F800)
    s.add(0x08F570, ['s0']); s.add(0x08C590, []); s.add(0x08BF60, [], eax=r.choice([0, 1, 1]))
    s.add(0x08CB50, []); s.add(0x08D1A0, []); s.add(0x090B10, []); s.add(0x090BE0, [])
    def ldiff(uc, regs, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]
        uc.mem_write(LDIFF, struct.pack('<i', struct.unpack('<I', uc.mem_read(p + 0x14, 4))[0] - p))
    s.add(0x08FDA0, ['s0'], fn=ldiff); s.add(0x0907C0, []); s.add(0x08EED0, []); s.add(0x090D50, [])
    s.add(0x08D310, ['s0']); s.add(0x05D790, [], eax=r.choice([0, 1]))
    return [r.choice([0, 1, 2, 3, 3]), PSTATE]
CASES += [dict(orig=0x08F830, new='R_StudioDrawPlayerEngine', args=_dplayer, ret='eax',
               out=[(ENT, 0x74C, 'bytes'), (0x4C7144, 4, 'bytes'), (0x4D2F64, 4, 'bytes'), (0x4C12D8, 4, 'bytes'),
                    (0x6A38A0, 0x20C * 17, 'bytes'), (0x7791F0, 0x24C * 17, 'bytes'), (0x4C2F30, 4, 'bytes'),
                    (0x6A6180, 4, 'bytes'), (0x6A79E0, 4, 'bytes'), (0x4CCF5C, 4, 'bytes'), (0x4C7548, 4, 'bytes'),
                    (CLENTS + 3 * 0x74C, 0x74C, 'bytes'), (LDIFF, 4, 'bytes'), logout(0x20)], n=N)]
AL, LVEC, SURF, WMDL, DL = SCRATCH + 0x82000, SCRATCH + 0x82040, SCRATCH + 0x82100, SCRATCH + 0x82200, 0x780DE0
def _dlight(r, u):
    entity(r, u); o = struct.unpack('<3f', u.mem_read(ENT + 0x6C0, 12))
    wr(u, 0x3772F0, 'f', r.choice([0.0, 0.0, 0.0, 1.0, 2.0]))
    wr(u, ENT + 0x212, 'h', r.choice([0, 0x10, 0x30]))
    wr(u, ENT + 4, 'i', r.choice([0, 1])); wr(u, ENT + 0x70C, 'I', MDLX); u.mem_write(MDLX, rnd(r, 0x190))
    wr(u, MDLX + 0x50, 'I', r.choice([0, 0x400, 0x100, 0x500, 0x1234]))
    wr(u, ENT + 0x22A, 'i', r.choice([0, 21, 21])); wr(u, ENT + 0x205, 'B', r.choice([10, 0, 5, 30, 255]))
    sky = r.random() < 0.5
    wr(u, 0x6A956C, '6f', *([r.uniform(0, 255) for _ in range(3)] if sky else [0.0, 0.0, 0.0]), *[r.uniform(-1, 1) for _ in range(3)])
    wr(u, 0x778A68, 'I', WMDL); wr(u, WMDL + 0xA4, 'I', SCRATCH + 0x83000)
    wr(u, SURF + 8, 'i', r.choice([0, 4, 0x14, 1]))
    s = Stubs(u); s.add(0x0770C0, ['s1', 's2*12', 's3*12'], eax=r.choice([0, SURF]))
    cols = [[r.choice([0, 0, r.randrange(256), r.randrange(1000), 0xFFFFFFF0]) for _ in range(4)] for _ in range(5)]
    def lv(uc, regs, esp):
        k = struct.unpack('<I', uc.mem_read(SCRATCH + 0x82F00, 4))[0]
        uc.mem_write(SCRATCH + 0x82F00, struct.pack('<I', k + 1))
        uc.mem_write(regs['edi'], struct.pack('<4I', *cols[k % 5])); return regs['edi']
    wr(u, SCRATCH + 0x82F00, 'I', 0)
    s.add(0x04BE50, ['s0*12', 's1*12'], fn=lv)
    t = struct.unpack('<d', u.mem_read(CLTIME, 8))[0]
    for i in range(32):
        a = DL + 0x28 * i
        wr(u, a, '3f', *[x + r.uniform(-300, 300) for x in o]); wr(u, a + 0xC, 'f', r.choice([0.0, r.uniform(0, 400)]))
        u.mem_write(a + 0x10, rnd(r, 4)); wr(u, a + 0x14, 'f', t + r.choice([-1.0, 1.0, 0.0]))
    if r.random() < 0.3: wr(u, DL, '3f', *o)
    wr(u, 0x37A1E0, 'f', r.choice([0.9, 0.5, 2.0, 0.8]))
    wr(u, 0x380AA4, 'f', r.choice([0.0, 1.0])); wr(u, 0x56D69C, '3f', *[x + r.uniform(-1500, 1500) for x in o])
    for cv, v in [(0x380A20, r.uniform(0, 500)), (0x380A34, r.uniform(500, 1200)), (0x380A48, r.uniform(0, 100)), (0x380A5C, r.uniform(0, 100)),
                  (0x380A70, r.uniform(0, 200)), (0x380A84, r.uniform(0, 200))]: wr(u, cv + 0xC, 'f', v)
    u.mem_write(AL, rnd(r, 0x18)); wr(u, AL + 0x14, 'I', LVEC); u.mem_write(LVEC, rnd(r, 12))
    return [ENT, AL]
CASES += [dict(orig=0x08FDA0, new='R_StudioDynamicLightEngine', args=_dlight,
               out=[(AL, 0x18, 'bytes'), (LVEC, 12, 'bytes'), (ENT + 0x720, 12, 'bytes'), logout(8)], n=N)]
import zlib
QRANGES = [(0x6A84C0, 0xB00, 'bytes'), (0x6CE200, 0x40, 'bytes'), (0x4E50A4, 4, 'bytes'), (0x5519AC, 4, 'bytes'), (0x6A8E20, 4, 'bytes')]
def qfill(r, u):
    for a, n, k in QRANGES: u.mem_write(a, rnd(r, n))
def _qinit(r, u):
    qfill(r, u); u.mem_write(0x6A8E10, rnd(r, 4))
    s = Stubs(u)
    def gd(uc, regs, esp):
        a = regs['eax']; b = bytes(uc.mem_read(a, 64)).split(b'\0')[0]; return zlib.crc32(b) if b[-1:] != b'z' else 0
    s.add(0x0BEF00, [], fn=gd)
    return [SCRATCH, SCRATCH + 4]
CASES += [dict(orig=0x07ED30, new='QGL_Init', args=_qinit, ret='eax', out=QRANGES, n=20)]
TMS, ASC = SCRATCH + 0x84000, SCRATCH + 0x84100
def _qlog(r, u):
    qfill(r, u); wr(u, 0x6A8E20, 'I', r.choice([0, 0x12345678]))
    u.mem_write(ASC, b'Wed Dec 23 08:14:00 2026\n\0')
    s = Stubs(u)
    s.add(0x22D890, []); s.add(0x22D9D3, [], eax=TMS); s.add(0x22D8C8, ['s0'], eax=ASC)
    s.add(0x046870, ['s0$', 'edx$'], eax=0x9ABC0000); s.add(0x046890, ['edx']); s.add(0x0468A0, ['s0', 's1$', 's2$'])
    return []
CASES += [dict(orig=0x081140, new='GLimp_EnableLogging', args=_qlog, out=QRANGES + [logout(8)], n=20)]
from w22env import qgl
FRM, PRC, FL = SCRATCH + 0x85000, SCRATCH + 0x85040, SCRATCH + 0x85080
def frame(r, u):
    wr(u, FRM, '2i4fi', r.choice([1, 16, 64, 100, 256]), r.choice([1, 8, 64, 100, 256]), 0, 0, 0, 0, r.randrange(1000))
    wr(u, PRC, '4i', *[r.choice([-5, 0, 3, 10, 50, 64, 200, 300]) for _ in range(4)])
def _adj(r, u):
    frame(r, u); u.mem_write(FL, rnd(r, 0x18)); wr(u, FL + 0x10, '2i', r.choice([0, 16, 64, 100]), r.choice([0, 8, 64, 100]))
    return [FRM, FL, FL + 4, FL + 8, FL + 12, FL + 0x10, FL + 0x14, r.choice([PRC, PRC, 0])]
CASES += [dict(orig=0x0473A0, new='AdjustSubRect', args=_adj, orig_regs={'edi': 0, 'ebx': 6, 'eax': 7}, out=[(FL, 0x18, 'bytes')], n=N)]
SQL = ['glEnable', 'glDisable', 'glScissor', 'glDepthMask', 'glTexEnvf', 'glBegin', 'glTexCoord2f', 'glVertex2f', 'glEnd', 'glBlendFunc']
def sprstubs(r, u):
    s = Stubs(u); qgl(s, u, SQL); s.add(0x046900, ['ecx'])
    wr(u, 0x551964, '5i', *[r.randrange(-10, 600) for _ in range(4)], r.choice([0, 1]))
    wr(u, 0x3774F8, 'f', r.choice([0.0, 1.0]))
    return s
def _spr(r, u):
    frame(r, u); sprstubs(r, u)
    return [FRM, r.choice([PRC, PRC, 0]), r.randrange(-50, 700), r.randrange(-50, 500)]
CASES += [dict(orig=0x047470, new='Draw_SpriteFrame', args=_spr, orig_regs={'ecx': 0, 'eax': 1}, out=[logout(0x20)], n=N)]
def _sprh(r, u):
    frame(r, u); sprstubs(r, u)
    return [FRM, r.randrange(-50, 700), r.randrange(-50, 500), r.choice([PRC, PRC, 0])]
CASES += [dict(orig=0x047600, new='Draw_SpriteFrameHoles', args=_sprh, out=[logout(0x20)], n=N)]
def _sprg(r, u):
    frame(r, u); sprstubs(r, u)
    return [FRM, r.choice([1, 16, 64]), r.choice([1, 16, 64]), r.randrange(-50, 700), r.randrange(-50, 500), r.choice([PRC, PRC, 0]), r.choice([1, 0x302]), r.choice([1, 0x303])]
CASES += [dict(orig=0x047670, new='Draw_SpriteFrameGeneric', args=_sprg, orig_regs={'esi': 0, 'eax': 1, 'ecx': 2}, out=[logout(0x20), (FRM, 8, 'bytes')], n=N)]
NOTEX = SCRATCH + 0x86000
def _empty(r, u):
    u.mem_write(NOTEX, rnd(r, 0x48 + 64)); wr(u, 0x6E7FC0, 'I', NOTEX); wr(u, 0x3729B4, 'i', r.randrange(5))
    s = Stubs(u); s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7*768', 's8'], eax=r.randrange(1000))
    return []
CASES += [dict(orig=0x04F1C0, new='R_InitEmptyTexture', args=_empty, out=[(NOTEX, 0x48, 'bytes'), logout(2)], n=20)]
def _ptex(r, u):
    wr(u, 0x377788, 'i', r.randrange(1000)); u.mem_write(0x3775F0, bytes(r.choice([0, 1, 0x80, 0xFF]) for _ in range(64)))
    s = Stubs(u); qgl(s, u, ['glTexImage2D', 'glTexEnvf', 'glTexParameterf'], args={'glTexImage2D': ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8*256']})
    s.add(0x046900, ['ecx'])
    return []
CASES += [dict(orig=0x04F250, new='R_InitParticleTexture', args=_ptex, out=[(0x377788, 4, 'bytes'), (0x6E88A4, 4, 'bytes'), logout(8)], n=50)]
from w3lib import TRAMP
VA = SCRATCH + 0x86F40
def _tref(r, u):
    s = Stubs(u); qgl(s, u, ['glDrawBuffer', 'glFinish'])
    t0 = float(r.randrange(0, 5000)); ts = [t0, t0 + r.choice([0.5, 3.0, 0.125, 77.75])]
    wr(u, VA, 'I', 0)
    k = s.n
    def ft(uc, regs, esp):
        c = struct.unpack('<I', uc.mem_read(VA, 4))[0]; uc.mem_write(VA, struct.pack('<I', c + 1))
        uc.mem_write(TRAMP + 0x20 * k + 0x18, struct.pack('<f', ts[c % 2]))
    s.add(0x0AC240, [], st0=0.0, fn=ft)
    def rv_(uc, regs, esp):
        c = struct.unpack('<I', uc.mem_read(VA + 4, 4))[0]; uc.mem_write(VA + 4, struct.pack('<I', c + 1))
        uc.mem_write(VA + 8 + 4 * (c % 128), bytes(uc.mem_read(0x6E7AA0, 4)))
    wr(u, VA + 4, 'I', 0)
    s.add(0x04EF00, [], fn=rv_)
    s.add(0x040790, ['s0$', 's1', 's2', 's3', 's4'])
    s.add(SCRATCH + 0x86F00, []); wr(u, 0x5EF674, 'I', SCRATCH + 0x86F00)
    return []
CASES += [dict(orig=0x04FA70, new='R_TimeRefresh_f', args=_tref, out=[(VA, 8 + 4 * 128, 'bytes'), logout(8)], n=20)]
DT, DP = SCRATCH + 0x87000, SCRATCH + 0x87100
def _cdecal(r, u):
    s = Stubs(u); s.add(0x053A70, ['s0', 's1', 'ebx', 'eax', 's2', 's3'])
    return [DT, r.randrange(-3, 40), r.randrange(0, 600), r.randrange(0, 600), DP, r.randrange(0, 4)]
CASES += [dict(orig=0x053FE0, new='R_CustomDecalShoot', args=_cdecal, orig_regs={'ebx': 2, 'ecx': 4, 'eax': 5}, out=[logout(2)], n=50)]
# ---- sky (gl_warp.c)
SKYQ = ['glDisable', 'glEnable', 'glIsEnabled', 'glColor3f', 'glBegin', 'glTexCoord2f', 'glVertex3fv', 'glEnd']
VB = SCRATCH + 0x88000
SKYOUT = [(0x6CE0FC, 4, 'bytes'), (0x6CE100, 0x60, 'bytes')]
def skyminmax(r, u):
    wr(u, 0x551DFC, '3f', 0, 0, 0); wr(u, 0x6CE0FC, 'i', r.randrange(100))
    for k in range(12): wr(u, 0x6CE100 + 4 * k, 'f', r.choice([9999.0, r.uniform(-1, 1)]))
    for k in range(12): wr(u, 0x6CE140 + 4 * k, 'f', r.choice([-9999.0, r.uniform(-1, 1)]))
def poly(r, u, n, at=VB):
    c = [r.uniform(-1, 1) for _ in range(3)]; sc = r.choice([1.0, 100.0, 4000.0])
    wr(u, at, '%df' % (3 * (n + 1)), *[(c[k % 3] + r.uniform(-0.6, 0.6)) * sc for k in range(3 * (n + 1))])
def _dsp(r, u):
    skyminmax(r, u); n = r.randrange(0, 13); poly(r, u, n); return [n, VB]
CASES += [dict(orig=0x058200, new='DrawSkyPolygon', args=_dsp, orig_regs={'edx': 0, 'eax': 1}, out=SKYOUT, n=N)]
def _csp(r, u):
    skyminmax(r, u); n = r.randrange(1, 12); poly(r, u, n); return [n, VB, r.choice([0, 0, 2, 5, 6])]
CASES += [dict(orig=0x0584A0, new='ClipSkyPolygon', args=_csp, out=SKYOUT + [(VB, 12 * 13, 'bytes')], n=N)]
def _clr(r, u):
    u.mem_write(0x6CE100, rnd(r, 0x60)); return []
CASES += [dict(orig=0x058A40, new='R_ClearSkyBox', args=_clr, out=SKYOUT, n=5)]
def skyenv(r, u):
    s = Stubs(u); qgl(s, u, SKYQ, ret={'glIsEnabled': r.choice([0, 1, 0x101])}); s.add(0x046900, ['ecx']); s.add(0x046970, ['esi'])
    wr(u, 0x6A9538, 'f', r.choice([4096.0, 16000.0, r.uniform(100, 9000)])); wr(u, 0x6E7FD0, '3f', *rv(r, 3000))
    wr(u, 0x6E8890, '3f', *[r.uniform(-1, 1) for _ in range(3)])
    wr(u, 0x551994, 'i', r.choice([0, 1])); wr(u, 0x3775E0, '4f', *[r.uniform(0, 2) for _ in range(4)])
    wr(u, 0x377630, 'i', r.choice([0, 1])); wr(u, 0x378CB0, 'i', r.choice([0, 1])); wr(u, 0x377790, 'i', 0x835E)
    return s
def _msv(r, u):
    skyenv(r, u); return [f2i(r.choice([r.uniform(-1.5, 1.5), -1.0, 1.0, 0.999])), f2i(r.choice([r.uniform(-1.5, 1.5), -1.0, 0.9999])), r.randrange(6)]
CASES += [dict(orig=0x058B40, new='MakeSkyVec', args=_msv, orig_regs={'ecx': 2}, out=[logout(4)], n=N)]
def _dsb(r, u):
    skyenv(r, u); skyminmax(r, u); return []
CASES += [dict(orig=0x058D10, new='R_DrawSkyBox', args=_dsb, out=[logout(0x60), (0x377630, 4, 'bytes')], n=N)]
SURFS, POLYS = SCRATCH + 0x89000, SCRATCH + 0x8A000
def _dsc(r, u):
    skyenv(r, u); skyminmax(r, u)
    wr(u, 0x372000, 'f', r.choice([0.0, 0.0, 1.0])); wr(u, 0x638198, 'i', r.choice([0, 1])); wr(u, 0x78578C, 'i', r.choice([0, 1]))
    ns = r.randrange(0, 3); vp = POLYS + 0x800; o = struct.unpack('<3f', u.mem_read(0x6E7FD0, 12))
    for i in range(ns):
        sa = SURFS + 0x60 * i; u.mem_write(sa, rnd(r, 0x5C)); wr(u, sa + 0x28, 'I', SURFS + 0x60 * (i + 1) if i + 1 < ns else 0)
        np_ = r.randrange(0, 3); wr(u, sa + 0x24, 'I', POLYS + 0x100 * (3 * i) if np_ else 0)
        for k in range(np_):
            pa = POLYS + 0x100 * (3 * i + k); n = r.randrange(3, 9)
            wr(u, pa, 'IIiiI', POLYS + 0x100 * (3 * i + k + 1) if k + 1 < np_ else 0, 0, n, 0, vp)
            c = [r.uniform(-1, 1) for _ in range(3)]
            for v in range(n): wr(u, vp + 0x1C * v, '3f', *[o[q] + (c[q] + r.uniform(-0.3, 0.3)) * 3000 for q in range(3)])
            vp += 0x1C * n
    return [SURFS if ns else 0]
CASES += [dict(orig=0x058970, new='R_DrawSkyChain', args=_dsc, orig_regs={'ecx': 0}, out=SKYOUT + [logout(0x60)], n=N)]
def _rinit(r, u):
    s = Stubs(u); s.add(0x03C760, ['s0$', 's1']); s.add(0x0422A0, ['s0']); s.add(0x0421F0, ['s0$', 's1'])
    s.add(0x082EB0, []); s.add(0x04F250, []); s.add(0x04F1C0, [])
    wr(u, 0x37778C, 'i', r.choice([0, 1])); wr(u, 0x3775DC, 'i', 7); wr(u, 0x377788, 'i', r.randrange(1000))
    return []
CASES += [dict(orig=0x04F640, new='R_Init', args=_rinit, out=[logout(0x60), (0x3775DC, 4, 'bytes'), (0x377788, 4, 'bytes'), (0x6E8780, 4, 'bytes')], n=10)]
WM, LEAFS, TEXP, TEXS = SCRATCH + 0x8B000, SCRATCH + 0x8B400, SCRATCH + 0x8C000, SCRATCH + 0x8C400
TNAMES = [b'sky', b'skybox', b'window02_1', b'window02_10', b'sk', b'{blue', b'SKY', b'window02_']
def _newmap(r, u):
    u.mem_write(0x6E7BA0, rnd(r, 1024)); u.mem_write(0x6E8020, rnd(r, 0x74C))
    u.mem_write(WM, rnd(r, 0x190)); wr(u, 0x778A68, 'I', WM)
    nl = r.randrange(0, 10); wr(u, WM + 0x88, 'iI', nl, LEAFS); u.mem_write(LEAFS, rnd(r, 0x3C * 10))
    nt = r.randrange(0, 8); wr(u, WM + 0x170, 'iI', nt, TEXP)
    for i in range(8):
        wr(u, TEXP + 4 * i, 'I', r.choice([TEXS + 0x50 * i, TEXS + 0x50 * i, 0])); u.mem_write(TEXS + 0x50 * i, rnd(r, 0x48)); u.mem_write(TEXS + 0x50 * i, r.choice(TNAMES) + b'\0')
    wr(u, 0x6E7FEC, 'I', 5); wr(u, 0x551890, 'I', CLENTS); u.mem_write(CLENTS, rnd(r, 0x74C)); wr(u, 0x3774D0, 'f', r.uniform(0, 5))
    s = Stubs(u)
    for a in (0x0830F0, 0x053020, 0x0B6770, 0x0529C0, 0x057E50, 0x0486F0): s.add(a, [])
    return []
CASES += [dict(orig=0x04F8D0, new='R_NewMap', args=_newmap, out=[(0x6E7BA0, 1024, 'bytes'), (0x6E8020, 0x74C, 'bytes'), (LEAFS, 0x3C * 10, 'bytes'), (TEXS, 0x50 * 8, 'bytes'), (0x6E77E4, 4, 'bytes'), (0x6E877C, 4, 'bytes'), (0x6E7FEC, 4, 'bytes'), (CLENTS, 0x74C, 'bytes'), logout(8)], n=N)]
from w4util import patch_heap
SMOD, HB = SCRATCH + 0x8D000, SCRATCH + 0x8D400
def _sprb(r, u):
    patch_heap(u); u.mem_write(SMOD, rnd(r, 0x190)); u.mem_write(SMOD, r.choice([b'sprites/fire.spr', b'x' * 63, b'a'])[:63] + b'\0')
    u.mem_write(HB, rnd(r, 0x200)); wr(u, 0x3729B4, 'i', r.randrange(4))
    s = Stubs(u); s.add(0x0C8EE0, ['eax'], eax=HB); s.add(0x0C86F0, ['esi', 'edi', 'esi*0x2C'])
    s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8'], eax=r.randrange(5000)); qgl(s, u, ['glTexParameterf'])
    return [SMOD, 0x12340000, r.randrange(0, 4), r.randrange(0, 4)]
CASES += [dict(orig=0x04E5D0, new='Mod_BuildSpriteFromFrames', args=_sprb, out=[(SMOD, 0x190, 'bytes'), (HB, 0x200, 'bytes'), logout(0x40)], n=N)]
MNAME, FFS, FVT, PALB, BITB, CRC = SCRATCH + 0x8E000, SCRATCH + 0x8E200, SCRATCH + 0x8E210, SCRATCH + 0x8E400, SCRATCH + 0x8E800, SCRATCH + 0x8E1F0
def _mapimg(r, u):
    patch_heap(u); wr(u, 0x0C00FFFC, 'I', 0x0C400000)   # the two 3 MB buffers above every other scratch area
    u.mem_write(MNAME, r.choice([b'overviews/de_dust.TGA', b'overviews/de_dust.bmp', b'Overviews/X.Bmp', b'a.pcx', b'tga', b'x' * 300]) + b'\0')
    w = r.choice([128, 256, 100, 0]); h = r.choice([128, 256, 128, 64]); ok = r.choice([1, 1, 1, 0])
    s = Stubs(u)
    s.add(0x048E40, ['eax$', 's0'], eax=SMOD); u.mem_write(SMOD, rnd(r, 0x190))
    px = bytes(r.choice([0, 0xFF, r.randrange(256)]) for _ in range(64))
    def tga(uc, regs, esp):
        buf, wp, hp = [struct.unpack('<I', uc.mem_read(esp + 4 + 4 * k, 4))[0] for k in (0, 2, 3)]
        uc.mem_write(wp, struct.pack('<i', w)); uc.mem_write(hp, struct.pack('<i', h))
        if w > 0 and h > 0: uc.mem_write(buf, (px * (w * h * 4 // 64 + 1))[:w * h * 4])
    s.add(0x057810, ['ecx$', 's1'], eax=ok, fn=tga)
    k = s.n; s.add(FFS + 0x100, ['s0$', 's1$', 's2'], retn=12, eax=r.choice([0, 0x77, 0x77]))
    wr(u, 0x438C28, 'I', FFS); wr(u, FFS, 'I', FVT); wr(u, FVT + 0x2C, 'I', FFS + 0x100)
    u.mem_write(PALB, bytes(r.choice([0, 0xFF]) for _ in range(768)))
    u.mem_write(BITB, bytes(r.randrange(256) for _ in range(256 * 256)))
    def bmp(uc, regs, esp):
        bp, wp, hp = [struct.unpack('<I', uc.mem_read(esp + 4 + 4 * k, 4))[0] for k in (1, 2, 3)]
        uc.mem_write(regs['eax'], struct.pack('<I', PALB)); uc.mem_write(bp, struct.pack('<I', BITB))
        uc.mem_write(wp, struct.pack('<i', w)); uc.mem_write(hp, struct.pack('<i', h))
    s.add(0x01BBC0, ['s0'], fn=bmp)
    s.add(0x0AC090, ['s0$']); s.add(0x040790, ['s0$', 's1$'])
    def spr(uc, regs, esp):
        t, nx, ny = [struct.unpack('<i', uc.mem_read(esp + 4 + 4 * k, 4))[0] for k in (1, 2, 3)]
        n = max(nx * ny, 0) * 0x10000
        uc.mem_write(CRC, struct.pack('<I', zlib.crc32(bytes(uc.mem_read(t, n))) if n else 0))
    s.add(0x04E5D0, ['s0', 's2', 's3'], fn=spr)
    return [MNAME]
CASES += [dict(orig=0x04E810, new='Mod_LoadMapImage', args=_mapimg, ret='eax', out=[(SMOD + 0x40, 4, 'bytes'), (CRC, 4, 'bytes'), logout(0x10)], n=200)]
AMDL, AHDR, VIEWENT = SCRATCH + 0x8F000, SCRATCH + 0x8F200, 0x778A78
def _alias(r, u):
    entity(r, u); o = struct.unpack('<3f', u.mem_read(ENT + 0x6C0, 12))
    u.mem_write(AMDL, rnd(r, 0x190)); u.mem_write(AMDL, r.choice([b'progs/flame2.mdl', b'progs/flame.mdl', b'progs/player.mdl', b'models/x.mdl', b'progs/flame']) + b'\0')
    wr(u, AMDL + 0x54, '6f', *[r.uniform(-40, 0) for _ in range(3)], *[r.uniform(0, 40) for _ in range(3)])
    wr(u, ENT + 0x70C, 'I', r.choice([AMDL, AMDL, AMDL, 0]))
    for i in range(4):   # frustum planes: mostly passing
        n = [r.uniform(-1, 1) for _ in range(3)]; d = sum(a * b for a, b in zip(n, o)) - r.choice([500.0, 500.0, 500.0, -500.0])
        wr(u, 0x6E8840 + 0x14 * i, '4fBBBB', *n, d, 3, (n[0] < 0) | (n[1] < 0) << 1 | (n[2] < 0) << 2, 0, 0)
    e = r.choice([ENT, VIEWENT]); u.mem_write(VIEWENT, bytes(u.mem_read(ENT, 0x74C)))
    wr(u, 0x6E889C, 'f', r.choice([0.0, 10.0, 50.0, 127.0, 200.0])); wr(u, 0x6E7FBC, 'f', r.uniform(0, 200))
    wr(u, 0x6E7FD0, '3f', *rv(r, 3000))
    t = struct.unpack('<d', u.mem_read(CLTIME, 8))[0]
    for i in range(32):
        a = 0x780DE0 + 0x28 * i
        wr(u, a, '3f', *[x + r.uniform(-300, 300) for x in o]); wr(u, a + 0xC, 'f', r.choice([0.0, r.uniform(0, 400)])); wr(u, a + 0x14, 'f', t + r.choice([-1.0, 1.0]))
    u.mem_write(AHDR, rnd(r, 0x200)); nf = r.randrange(1, 4); wr(u, AHDR + 0x44, 'i', nf)
    for k in range(nf): wr(u, AHDR + 0xE4 + 0x28 * k, 'iif', r.randrange(10), r.choice([1, 2, 5]), r.uniform(0.05, 1))
    for k in range(4): wr(u, AHDR + 0x64 + 4 * k, 'I', r.randrange(1 << 18))
    wr(u, ENT + 0x210, 'h', r.randrange(4)); wr(u, ENT + 0x21E, 'f', r.choice([0.0, 1.5, 2.0, 7.0, -1.0]))
    wr(u, 0x372954, 'f', r.choice([0.0, 1.0])); wr(u, 0x377458, 'f', r.choice([0.0, 1.0])); wr(u, 0x372A20, 'i', r.choice([0, 1, -1]))
    s = Stubs(u)
    qgl(s, u, ['glPushMatrix', 'glPopMatrix', 'glTranslatef', 'glScalef', 'glBindTexture', 'glShadeModel', 'glTexEnvf', 'glHint'])
    if r.random() < 0.7: k = s.n; s.add(SCRATCH + 0x8F800, ['s0', 's1', 's2', 's3', 's4', 's5'], retn=24); wr(u, 0x6A88D8, 'I', SCRATCH + 0x8F800)
    else: wr(u, 0x6A88D8, 'I', 0)
    s.add(0x04C350, ['eax', 'ecx']); s.add(0x04CB00, ['eax', 'ecx'])
    s.add(0x0C9080, ['s0'], eax=r.choice([AHDR, 0])); wr(u, AMDL + 0x184, 'I', r.choice([AHDR, 0]))
    s.add(0x048F30, ['eax', 's0', 's1']); s.add(0x0AC090, ['s0$'])
    return [e]
CASES += [dict(orig=0x04CBD0, new='R_DrawAliasModel', args=_alias,
               out=[(0x6E889C, 4, 'bytes'), (0x6E7FBC, 4, 'bytes'), (0x6E7FB0, 12, 'bytes'), (0x3771C8, 4, 'bytes'), (0x6E8770, 12, 'bytes'), (0x6E8000, 12, 'bytes'),
                    (0x6E7AD0, 4, 'bytes'), (0x372A24, 4, 'bytes'), (0x372A20, 4, 'bytes'), logout(0x20)], n=N)]
