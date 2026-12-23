"""agent w22: gl_rmain.c (PerpendicularVector, RotatePointAroundVector, R_CullBox, R_RotateForEntity ...)"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w22env import qgl, rf, vec
V1, V2, OUTV = SCRATCH + 0x100, SCRATCH + 0x110, SCRATCH + 0x120
G_FRUSTUM, G_TIME = 0x6E8840, 0x74A290
def rvec(r):
    k = r.random()
    if k < 0.2: v = [0.0, 0.0, 0.0]; v[r.randrange(3)] = r.choice([1.0, -1.0]); return v
    if k < 0.25: return [0.0, 0.0, 0.0]
    if k < 0.35: return [r.choice([0.0, 0.5, -0.5, 1.0, 2.0]) for _ in range(3)]
    return [rf(r, -2, 2) for _ in range(3)]
def _perp(r, u):
    vec(u, V1, *rvec(r)); u.mem_write(OUTV, b'\0' * 12); return [OUTV, V1]
def _rot(r, u):
    vec(u, V1, *rvec(r)); vec(u, V2, *[rf(r, -500, 500) for _ in range(3)]); u.mem_write(OUTV, b'\0' * 12)
    return [OUTV, V1, V2, f2i(r.choice([0.0, 90.0, -45.0, rf(r, -360, 360)]))]
def _cull(r, u):
    for i in range(4):
        n = rvec(r); wr(u, G_FRUSTUM + 0x14 * i, '4fBBBB', *n, rf(r, -300, 300), r.choice([0, 1, 2, 3]), sum((1 << k) for k in range(3) if n[k] < 0), 0, 0)
    a = [rf(r, -400, 400) for _ in range(3)]; vec(u, V1, *a); vec(u, V2, *[x + rf(r, 0, 300) for x in a])
    return [V1, V2]
ENT = SCRATCH + 0x1000
def _rfe(r, u):
    s = Stubs(u); qgl(s, u, ['glTranslatef', 'glRotatef'])
    u.mem_write(ENT, bytes(r.randrange(256) for _ in range(0x74C)))
    t = 100.0; wr(u, G_TIME, 'd', t)
    wr(u, ENT + 0x206, 'B', r.choice([0, 0, 4, 5]))
    at = r.choice([t - 0.3, t - 0.2, t - 0.1, t, t + 0.1, rf(r, 99, 101)]); pat = r.choice([at, at - 0.1, at - 0.05, at + 0.1, at - 1, rf(r, 99, 101)])
    wr(u, ENT + 0x22E, 'f', at); wr(u, ENT + 0x688, 'f', pat)
    for o in (0x694, 0x6C0): vec(u, ENT + o, *[rf(r, -1000, 1000) for _ in range(3)])
    for o in (0x6A0, 0x6CC): vec(u, ENT + o, *[r.choice([rf(r, -360, 360), 180.0, -180.0, 0.0]) for _ in range(3)])
    vec(u, V1, *[rf(r, -1000, 1000) for _ in range(3)])
    return [V1, ENT]
CASES = [
    dict(orig=0x04BF60, new='PerpendicularVector', args=_perp, orig_regs={'esi': 0, 'ecx': 1}, out=[(OUTV, 12, 'bytes')], n=1000),
    dict(orig=0x04C0B0, new='RotatePointAroundVector', args=_rot, orig_regs={'ecx': 1, 'ebx': 2}, out=[(OUTV, 12, 'bytes')], n=1000),
    dict(orig=0x04C320, new='R_CullBox', args=_cull, orig_regs={'edi': 0, 'ebx': 1}, ret='eax', n=1000),
    dict(orig=0x04C350, new='R_RotateForEntity', args=_rfe, orig_regs={'eax': 0, 'ecx': 1}, out=[logout(8)], n=1500),
]
from w3lib import ftramp, FT_O, OUTF
G_FOV, G_W, G_H = 0x377668, 0x6CE3C8, 0x6CE274
G_ORIGIN, G_VPN, G_VRIGHT, G_VUP = 0x6E7FD0, 0x6E8890, 0x6E7AC0, 0x6E7FE0
def _persp(r, u):
    s = Stubs(u); qgl(s, u, ['glFrustum'])
    a = [rf(r, 10, 120), rf(r, 0.5, 2), r.choice([4.0, 1.0, rf(r, 0.1, 8)]), r.choice([4096.0, 16000.0])]
    return [x for v in a for x in struct.unpack('<II', struct.pack('<d', v))]
def _fov(r, u):
    ftramp(u, 0x04DFD0, 'CalcFov')
    return [f2i(r.choice([0.5, 1.0, 179.0, 179.5, 90.0, rf(r, 1, 179)])), f2i(r.choice([640.0, 960.0, rf(r, 100, 1000)])), f2i(r.choice([480.0, 544.0, rf(r, 100, 1000)]))]
def _frus(r, u):
    wr(u, G_FOV, 'f', r.choice([90.0, 0.5, rf(r, 10, 170)])); wr(u, G_W, 'ii', r.choice([640, 960]), 0); wr(u, G_H, 'i', r.choice([480, 544]))
    for a in (G_ORIGIN, G_VPN, G_VRIGHT, G_VUP): vec(u, a, *rvec(r))
    vec(u, G_ORIGIN, *[rf(r, -3000, 3000) for _ in range(3)])
    return []
CASES += [
    dict(orig=0x04DF80, new='MYgluPerspective', args=_persp, out=[logout(4)], n=500),
    dict(orig=FT_O, new='w3_ftramp', args=_fov, out=[(OUTF, 4, 'f32')], n=500),
    dict(orig=0x04DAB0, new='R_SetFrustum', args=_frus, out=[(G_FRUSTUM, 0x50, 'bytes')], n=800),
]
