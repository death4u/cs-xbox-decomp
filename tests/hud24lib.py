"""hud24lib: helpers of the client tests of 0x1CC350-0x1FE7FF: particles, HUD messages"""
from clc23 import *
import clc23, c2lib
_d_reg = c2lib.R
TRI24 = {15: 'GetMatrix v io', 16: 'BoxInPVS i vv', 17: 'LightAtPoint v vo', 18: 'Color4fRendermode v ffffi'}
def c_(e, *x): return e.r.choice(x)
def anglevectors(e, ang, f=0, r=0, u=0):
    x, y, z = [math.radians(v) if abs(v) < 1e6 else 0.0 for v in e.rv(ang)]; sp, cp, sy, cy, sr, cr = math.sin(x), math.cos(x), math.sin(y), math.cos(y), math.sin(z), math.cos(z)
    for p, v in ((f, (cp * cy, cp * sy, -sp)), (r, (-sr * sp * cy + cr * sy, -sr * sp * sy - cr * cy, -sr * cp)), (u, (cr * sp * cy + sr * sy, cr * sp * sy - sr * cy, cr * cp))):
        if p: e.u.mem_write(p, struct.pack('<3f', *v))
def cl24(e, t=None):
    """client engine tables with the entries clc23 leaves out; GetClientTime returns t"""
    cl(e); clput(e, e.ru(G_TRI), TRI24, 0x180 + 110)
    clset(e, 'AngleVectors', fn=lambda e, a: anglevectors(e, *a))
    if t is not None: clset(e, 'GetClientTime', t)
    return e
def stk(e, i):
    """i-th dword on the stack above the return address, inside a stub's fn"""
    return e.ru(e.u.reg_read(UC_X86_REG_ESP) + 4 + 4 * i)
def pman(e, gravity=800.0):
    """g_pParticleMan with a fake vtable; RequestNewMemBlock returns a new block, mostly"""
    m = e.alloc(12); e.wi(m, e.vtable('IParticleMan', 25)); e.f(m + 4, 1.5, gravity); e.wi(0x552B8C, m); e.pm = m
    e.virtual(m, 'IParticleMan', 'GetGravity', gravity)
    e.nomem = B(e, .06); blk = e.alloc(0x140); e.randomize(blk, 0x50); e.virtual(m, 'IParticleMan', 'RequestNewMemBlock', 0 if e.nomem else blk); e.blk = blk
    return m
def particle(e, t=100.0, size=0x140):
    """a CBaseParticle with random plausible contents and a fake vtable"""
    p = e.alloc(size); e.randomize(p, size // 4); P = 'CBaseParticle'; e.wi(p, e.vtable(P, 15)); r = e.r.uniform
    e.set(p, P, m_iRenderFlags=c_(e, 0x12, 0x21, 0x44, 0x98, 0x118, 0x1F, 0x4A), m_flNextPVSCheck=t + c_(e, -1, 0, 1), m_bInPVS=B(e), m_iCollisionFlags=c_(e, 0, 0x20, 0x1000, 0x8020, 0x4020, 0x16020, 0x36020, 0x40),
          m_flSize=r(.5, 100), m_flScaleSpeed=c_(e, 0.0, r(-.1, 1)), m_flContractSpeed=c_(e, 0.0, r(-.1, 1)), m_flStretchX=r(.5, 2), m_flStretchY=r(.5, 2), m_flBrightness=c_(e, 255.0, 100.0, 0.0, 3.0), m_flFadeSpeed=c_(e, -1.0, 0.0, 1.0, 5.0, -.5),
          m_flTimeCreated=t - c_(e, 0.0, 1.0, r(0, 5)), m_flDieTime=t + c_(e, 1.0, 5.0, r(0, 5), 0.0, -1.0), m_flGravity=c_(e, 0.0, 1.0, .5), m_iFramerate=c_(e, 0, 5, 30), m_iNumFrames=c_(e, 0, 1, 6, 20), m_iFrame=e.r.randrange(5), m_iRendermode=e.r.randrange(6),
          m_vAVelocity=[c_(e, 0.0, 0.0, r(-9, 9)) for _ in range(3)], m_vVelocity=c_(e, [0.0] * 3, vec(e, 200), [0.0, 0.0, r(-9, 9)], [0.0, 5.0, 0.0]), m_vColor=[r(20, 255) for _ in range(3)], m_flMass=c_(e, 1.0, 2.5), m_flBounceFactor=c_(e, 0.0, 1.0, 2.0, .4), m_szClassname=b'particle\0', m_bInWater=B(e), m_bAffectedByForce=B(e, .8),
          m_flDrawFade=c_(e, 0.0, .05, .95, 1.0, .5), m_flOriginalSize=r(0, 9), m_flOriginalBrightness=c_(e, 255.0, 100.0)); return p
def xform(e):
    """the D3DX vector transforms, which take their arguments on the stack and pop them"""
    def tr(n):
        def f(e, a):
            v = list(e.rv(a[1], n)) + [1.0] * (4 - n); m = e.rv(a[2], 16); e.u.mem_write(a[0], struct.pack('<4f', *[sum(v[i] * m[4 * i + j] for i in range(4)) for j in range(4)]))
        return f
    e.stub('D3DXVec3Transform', lambda a: a[0], tr(3)); e.stub('D3DXVec4Transform', lambda a: a[0], tr(4))
