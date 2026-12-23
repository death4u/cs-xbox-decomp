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
def logva(e, raw, fmtarg=-1):
    """append the variable arguments that the format string asks for to the last log entry"""
    sp = e.u.reg_read(UC_X86_REG_ESP); a = sp + 4 + 4 * len(raw); rec = e.log[-1][1]
    for m in re.finditer(rb'%[-+0 #]*\d*(?:\.\d+)?([a-zA-Z%])', e.cs(raw[fmtarg])):
        c = m.group(1)
        if c == b'%': continue
        if c in b'fgeE': rec.append(('f', struct.unpack('<d', e.u.mem_read(a, 8))[0])); a += 8
        else: x = e.ru(a); rec.append(('s', e.cs(x)) if c == b's' else ('i', x)); a += 4
def stdio(e, fail=False):
    e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], 0 if fail else 0x7770); e.stub_addr(0x22DF0D, 'fprintf', 'i', 'c', [('s', 'p'), ('s', 's')], 5, logva); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')])
def parser(e, files={}):
    """COM_ParseFile and COM_LoadFile over in-memory text"""
    def pf(a):
        s = e.cs(a[0]) if a[0] else b''; m = re.match(rb'\s*(?:"([^"]*)"|(\S+))', s)
        if not m: e.u.mem_write(a[1], b'\0'); return 0
        e.u.mem_write(a[1], (m.group(1) if m.group(1) is not None else m.group(2)) + b'\0'); return a[0] + m.end()
    clset(e, 'COM_ParseFile', pf); cache = {}
    def lf(a):
        n = e.cs(a[0]).decode('latin1'); t = files.get(n)
        if t is None: return 0
        if n not in cache: cache[n] = e.cstr(t) if isinstance(t, str) else t
        return cache[n]
    clset(e, 'COM_LoadFile', lf)
GH = 0x5623D0; HM, HH, HT, HU = GH + 0x138C, GH + 0x160, GH + 0x1330, GH + 0x18DC
def gaps(**kw):
    """sizes of functions that Ghidra's list lacks (up to the next function; padding is cut)"""
    c2lib.fsize(0)
    for k, v in kw.items(): c2lib._fsize[int(k[1:], 16)] = v
SPRN = ['number_0', 'cross', 'dmg_bio', 'dmg_poison', 'dmg_chem', 'dmg_cold', 'dmg_drown', 'dmg_heat', 'dmg_gas', 'dmg_rad', 'dmg_shock', 'dmg_caltrop', 'dmg_tranq', 'dmg_concuss', 'radar', 'radarback', 'title_half', 'title_life', 'stopwatch', 'suit_empty', 'suit_full', 'suithelmet_empty', 'suithelmet_full', 'd_skull', 'd_ak47', 'd_teammate', 'd_headshot', 'buyzone', 'defuser']
def hud(e, t=None, spr=True):
    """gHUD: time, sprites (names, rectangles), font height, weapon bits"""
    t = e.r.uniform(1, 500) if t is None else t; cl24(e, t); e.f(GH + 0x68, t, t - .02); e.w(GH + 0x70, struct.pack('<d', c_(e, .016, .1, 1.0))); e.f(GH + 0x78, *vec(e), *vec(e, 180)); e.wi(GH + 0x94, c_(e, 0, 0, 0, 1, 4, 8, 16)); e.wi(GH + 0x98, c_(e, 90, 90, 40)); e.wi(GH + 0xF0, 12)
    n = 40; a = e.alloc(4 * n); e.wi(a, *[1000 + i for i in range(n)]); r = e.alloc(16 * n)
    for i in range(n): x, y = e.r.randrange(200), e.r.randrange(200); e.wi(r + 16 * i, x, x + e.r.randrange(5, 60), y, y + e.r.randrange(5, 60))
    nm = e.alloc(24 * n); [e.w(nm + 24 * i, s.encode()) for i, s in enumerate(SPRN)]; e.wi(GH + 0xF4, a, r, nm); e.wi(GH + 0x10, len(SPRN)); e.stub('CHud_GetSpriteIndex', lambda a: SPRN.index(e.cs(a[1]).decode()) if e.cs(a[1]).decode() in SPRN and not e.nospr else -1); e.nospr = B(e, .1)
    e.wi(GH + 0x1BB8, c_(e, 0x80000000, 0x80000000, 0x80000005, 0)); e.wi(GH + 0x1BC8, c_(e, 0, 1)); e.wi(0x553620, 640, 480); return t
def msg(e, fmt, *v):
    """a message buffer; the size is sometimes one byte or a few too small.  Returns [name, size, buffer]"""
    b = b''.join(struct.pack('<' + f, x) if f != 'z' else x.encode() + b'\0' for f, x in zip(fmt, v)); a = e.alloc(len(b) + 8); e.w(a, b + b'\x7f'); n = len(b)
    if B(e, .15): n = e.r.randrange(len(b) + 1)
    return [e.cstr('Msg'), n, a]
def elem(e, a, cls, vt=8):
    """a HUD element inside gHUD at address a gets a fake vtable; returns it"""
    e.wi(a, e.vtable('CHudBase', vt)); return a
def hudlist(e):
    """gHUD.m_pHudList with 0-3 elements; malloc and free on both sides"""
    libc(e); l = [e.alloc(8) for _ in range(c_(e, 0, 1, 3))]
    for i, x in enumerate(l): e.wi(x, 0x1000 + i, l[i + 1] if i + 1 < len(l) else 0)
    e.wi(GH, l[0] if l else 0)
    if B(e, .1): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], 0)
def fonts(e):
    """the font of the menus: extents and drawing"""
    e.b(0x552049, B(e, .8)); m = e.alloc(4); e.wi(m, 0xF0); e.stub('LoadFonts'); e.stub('FontMap_Index', m, lambda e, a: e.log[-1][1].append(('i', e.ru(a[1])))); w, h = e.r.uniform(5, 500), e.r.uniform(5, 90)
    e.stub('Font_GetTextExtent', 1, lambda e, a: (e.u.mem_write(a[2], struct.pack('<f', w)), e.u.mem_write(a[3], struct.pack('<f', h)))); e.stub('XFont_DrawText', 7.0); e.stub('UI_LocalizeText', e.alloc(40))
