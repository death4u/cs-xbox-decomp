"""w37: client temp entity effects (cl_tent.c)"""
import struct
from difftest import SCRATCH
from w5util import patch_printf, PRINTOUT
from w3lib import Stubs, logout, wr, f2i
from test_cl_parse_w21 import _fresh, I, F
from test_cl_tent_w35 import lists, TE, TS, N, TEOUT, rnd
D = lambda v: struct.pack('<d', v)
RNG = [(0x551EC0, 8, 'bytes'), (0x49EEB8, 0x80, 'bytes')]
ENT, MOD, TMOD = SCRATCH + 0x1000, SCRATCH + 0x400, SCRATCH + 0x600
def rng(r, u):
    wr(u, 0x551EC0, 'ii', r.randrange(-5, 1 << 30), r.choice([0, r.randrange(1, 1 << 30)]))
    u.mem_write(0x49EEB8, rnd(r, 0x80))
def base(r, u, nfree=None):
    """the pool, the random generator, cl.time, the models CL_GetModelByIndex (TMOD) and ModelFrameCount return"""
    patch_printf(u); lists(r, u, nfree); rng(r, u)
    s = Stubs(u); s.add(0x02C200, ['edi'], eax=r.choice([0, TMOD, TMOD, TMOD])); s.add(0x08BF20, ['ecx'], eax=r.choice([1, 2, 7]))
    u.mem_write(TMOD, rnd(r, 0x200))
    return s
OUT = TEOUT + RNG + [logout(8)]
def vec(r, a=4000): return [r.uniform(-a, a) for _ in range(3)]
def fizz(r, u):
    base(r, u, r.choice([2, 5, 12]))
    u.mem_write(MOD, rnd(r, 0x100)); mn = vec(r); sz = [r.uniform(1, 300) for _ in range(3)]
    u.mem_write(MOD + 0x54, F(*mn)); u.mem_write(MOD + 0x60, F(*[a + b for a, b in zip(mn, sz)]))
    u.mem_write(ENT, rnd(r, 0x74C)); u.mem_write(ENT + 0x70C, I(r.choice([0, MOD, MOD, MOD])))
    u.mem_write(ENT + 0x6D0, F(r.choice([0.0, 90.0, r.uniform(-360, 360)])))
    return [ENT, r.choice([0, 1, 5, 5]), r.choice([0, 1, 3, 6])]
CASES = [
    dict(orig=0x034920, new='R_FizzEffect', args=_fresh(fizz), out=OUT, n=200),
]
def models(r, u):
    """TMOD: a sprite (frames in its cache), a studio model (R_StudioBodyVariations stubbed) or another type"""
    wr(u, TMOD + 0x44, 'i', r.choice([0, 1, 1, 3, 3, 2])); wr(u, TMOD + 0x184, 'I', TMOD + 0x1C0); wr(u, TMOD + 0x1CC, 'i', r.choice([-1, 0, 1, 4]))
def bubbles(r, u):
    s = base(r, u, r.choice([2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    mn = vec(r); u.mem_write(SCRATCH + 0x100, F(*mn)); u.mem_write(SCRATCH + 0x10C, F(*[a + r.choice([0.0, r.uniform(0, 300)]) for a in mn]))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, f2i(r.uniform(-50, 500)), r.choice([0, 1, 5, 5]), r.choice([0, 1, 3, 6]), f2i(r.uniform(-100, 100))]
CASES += [
    dict(orig=0x034B20, new='R_Bubbles', args=_fresh(bubbles), out=OUT, n=200),
    dict(orig=0x034D40, new='R_BubbleTrail', args=_fresh(bubbles), out=OUT, n=200),
]
def proj(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12])); models(r, u)
    wr(u, 0x778A5C, 'i', r.choice([1, 16, 32]))
    u.mem_write(SCRATCH + 0x100, F(*vec(r))); u.mem_write(SCRATCH + 0x10C, F(*vec(r, 2000)))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, r.choice([0, 1, 5]), r.choice([1, 2, 3, 7]), r.choice([-1, 0, 1, 16, 17, 31, 33]), r.randrange(1 << 31)]
CASES += [
    dict(orig=0x034F80, new='R_Projectile', args=_fresh(proj), out=OUT + PRINTOUT + [(SCRATCH + 0x100, 0x18, 'bytes')], n=300),
]
def strail(r, u):
    s = base(r, u, r.choice([2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    a = vec(r); u.mem_write(SCRATCH + 0x100, F(*a)); u.mem_write(SCRATCH + 0x10C, F(*[x + r.choice([0.0, r.uniform(-300, 300)]) for x in a]))
    return [r.randrange(30), SCRATCH + 0x100, SCRATCH + 0x10C, r.choice([0, 1, 5]), r.choice([0, 1, 2, 5]), f2i(r.uniform(0, 5)), f2i(r.uniform(0, 2)),
            f2i(r.uniform(0, 300)), r.randrange(-50, 300), f2i(r.uniform(-500, 500))]
CASES += [
    dict(orig=0x035100, new='R_Sprite_Trail', args=_fresh(strail), out=OUT, n=300),
]
def sphere(r, u):
    s = base(r, u, r.choice([2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100, f2i(r.uniform(-500, 500)), f2i(r.uniform(0, 5)), r.choice([0, 1, 2, 5, 40]), r.choice([0, 1, 5])]
CASES += [
    dict(orig=0x0353D0, new='R_TempSphereModel', args=_fresh(sphere), out=OUT, n=300),
]
def brk(r, u):
    s = base(r, u, r.choice([2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    u.mem_write(TMOD, r.choice([b'models/gibs.mdl\0', b'models/gibs_x.spr\0', b'models/wood.mdl\0']))
    u.mem_write(SCRATCH + 0x100, F(*vec(r))); u.mem_write(SCRATCH + 0x10C, F(*[r.uniform(0, 100) for _ in range(3)])); u.mem_write(SCRATCH + 0x118, F(*vec(r, 300)))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, SCRATCH + 0x118, f2i(r.uniform(0, 300)), f2i(r.uniform(0, 5)), r.choice([0, 0, 1, 3, 12, 150]), r.choice([0, 1, 5]),
            r.choice([0, 1, 2, 4, 8, 0x10, 0x20, 0x31, 0x40, 0x80, 0xB1, r.randrange(256)])]
CASES += [
    dict(orig=0x035690, new='R_BreakModel', args=_fresh(brk), out=OUT, n=300),
]
def tmodel(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    for k in range(3): u.mem_write(SCRATCH + 0x100 + 12 * k, F(*vec(r)))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, SCRATCH + 0x118, f2i(r.uniform(0, 5)), r.choice([0, 1, 5]), r.choice([0, 1, 2, 3, -1])]
def sshower(r, u):
    base(r, u, r.choice([0, 2, 5, 12])); u.mem_write(SCRATCH + 0x100, F(*vec(r))); return [SCRATCH + 0x100]
def tsprite(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    for k in range(2): u.mem_write(SCRATCH + 0x100 + 12 * k, F(*vec(r)))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, f2i(r.uniform(0, 3)), r.choice([0, 1, 5]), r.randrange(6), r.randrange(20), f2i(r.choice([0.0, 1.0, 0.5, r.uniform(0, 1)])),
            f2i(r.choice([0.0, 0.0, -0.0, r.uniform(0, 5)])), r.choice([0, 0x8000, r.randrange(1 << 20)])]
TOUT = OUT + PRINTOUT
CASES += [
    dict(orig=0x035AC0, new='R_TempModel', args=_fresh(tmodel), out=TOUT, ret='eax', n=300),
    dict(orig=0x035CA0, new='R_SparkShower', args=_fresh(sshower), out=TOUT, n=60),
    dict(orig=0x035D60, new='R_TempSprite', args=_fresh(tsprite), out=TOUT, ret='eax', n=300),
]
def spray(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    for k in range(2): u.mem_write(SCRATCH + 0x100 + 12 * k, F(*vec(r)))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, r.choice([0, 1, 5]), r.choice([0, 1, 3, 8]), r.randrange(-50, 1000), r.choice([0, 50, 66, 67, 100, r.randrange(-100, 300)]), r.randrange(6)]
CASES += [
    dict(orig=0x035ED0, new='R_Sprite_Spray', args=_fresh(spray), out=TOUT, n=300),
    dict(orig=0x0361F0, new='R_Spray', args=_fresh(spray), out=TOUT, n=300),
]
ENTS = SCRATCH + 0x20000
def psprites(r, u):
    base(r, u, r.choice([0, 2, 5, 12])); wr(u, 0x778A5C, 'i', r.choice([1, 16, 32])); wr(u, 0x551890, 'I', ENTS)
    c = r.choice([-1, 0, 1, 2, 16, 17, 32, 33])
    if 0 <= c <= 33: u.mem_write(ENTS + 0x74C * c + 0x6C0, F(*vec(r)))
    return [c, r.choice([0, 1, 5]), r.choice([0, 1, 3, 8]), r.choice([0, 10, 50, 100, r.randrange(-50, 300)])]
CASES += [
    dict(orig=0x036530, new='R_PlayerSprites', args=_fresh(psprites), out=TOUT, n=300),
]
def firefield(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100, r.randrange(0, 300), r.choice([0, 1, 5]), r.choice([0, 1, 3, 8]), r.randrange(0x40), f2i(r.uniform(0, 5))]
CASES += [
    dict(orig=0x036880, new='R_FireField', args=_fresh(firefield), out=TOUT, n=400),
]
def attach2(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12])); models(r, u); wr(u, 0x778A5C, 'i', r.choice([1, 16, 32])); wr(u, 0x551890, 'I', ENTS)
    pc = r.randrange(1 << 20); wr(u, 0x74A060, 'i', pc)
    c = r.choice([-1, 0, 1, 2, 16, 17, 32, 33])
    if 0 <= c <= 33: u.mem_write(ENTS + 0x74C * c + 0x6C0, F(*vec(r))); wr(u, ENTS + 0x74C * c + 0x21A, 'i', r.choice([pc, pc, pc - 1]))
    return [c, r.choice([0, TMOD, TMOD]), f2i(r.uniform(-50, 50)), f2i(r.uniform(0, 5))]
def attach(r, u):
    a = attach2(r, u); a[1] = r.choice([0, 1, 5]); return a
def kill(r, u):
    base(r, u); wr(u, 0x778A5C, 'i', r.choice([1, 16, 32]))
    for k in range(N): wr(u, TE + TS * k + 0x34, 'h', r.choice([-1, 0, 1, 2, 3]))
    return [r.choice([-1, 0, 1, 2, 3, 33])]
def sparkfx(r, u):
    s = base(r, u); s.add(0x083FE0, ['s0*12', 's1', 's2', 's3']); s.add(0x0372F0, ['s0*12', 's1', 's2', 's3'])
    wr(u, 0x7486C0, 'I', TMOD); u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100, r.randrange(50), r.randrange(500), r.randrange(500)]
def ricspr(r, u):
    base(r, u, r.choice([0, 2, 5])); u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100, r.choice([0, TMOD, TMOD]), f2i(r.uniform(0, 1)), f2i(r.uniform(0, 3))]
CASES += [
    dict(orig=0x036C90, new='R_AttachTentToPlayer2', args=_fresh(attach2), orig_regs={'edi': 0}, out=TOUT, n=300),
    dict(orig=0x036DD0, new='R_AttachTentToPlayer', args=_fresh(attach), out=TOUT, n=200),
    dict(orig=0x036E10, new='R_KillAttachedTents', args=_fresh(kill), out=TOUT, n=100),
    dict(orig=0x036E60, new='R_SparkEffect', args=_fresh(sparkfx), out=TOUT, n=100),
    dict(orig=0x0372F0, new='R_RicochetSprite', args=_fresh(ricspr), out=TOUT, n=100),
]
def funnel(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12, 100])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100, r.choice([0, 1, 5, 5]), r.choice([0, 1, 1])]
def rflare(r, u):
    s = base(r, u, r.choice([0, 2])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3]))
    t = struct.unpack('<d', u.mem_read(0x74A290, 8))[0]; u.mem_write(0x74A298, D(r.choice([t, t - 0.01])))
    wr(u, 0x7486C8, 'I', r.choice([0, TMOD, TMOD])); u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100]
CASES += [
    dict(orig=0x036F00, new='R_FunnelSprite', args=_fresh(funnel), out=TOUT, n=150),
    dict(orig=0x0373B0, new='R_RocketFlare', args=_fresh(rflare), out=TOUT, n=100),
]
PAL = SCRATCH + 0x3000
def blood(r, u):
    s = base(r, u, r.choice([0, 2, 5, 12, 100])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3, 12]))
    wr(u, 0x6CE0A0, 'I', PAL); u.mem_write(PAL, rnd(r, 0x800)); u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100, r.randrange(1, 200), r.choice([0, 1, 5]), r.choice([0, 1, 5]), f2i(r.choice([0.0, -20.0, r.uniform(0, 30)]))]
CASES += [
    dict(orig=0x0374A0, new='R_BloodSprite', args=_fresh(blood), out=TOUT, n=300),
]
def defspr(r, u):
    a = rflare(r, u); return a + [r.choice([0, 1, 5]), f2i(r.choice([0.0, -0.0, 10.0, r.uniform(-5, 30)]))]
def onetent(r, u):
    base(r, u); e = TE + TS * r.randrange(N); u.mem_write(e, rnd(r, TS)); u.mem_write(e + 0x704, F(*vec(r)))
    return [r.choice([0, e, e]), f2i(r.uniform(0, 3)), r.randrange(4)]
CASES += [
    dict(orig=0x037A50, new='R_DefaultSprite', args=_fresh(defspr), out=TOUT, ret='eax', n=200),
    dict(orig=0x037B30, new='R_Sprite_Smoke', args=_fresh(onetent), out=TOUT, n=50),
    dict(orig=0x037BA0, new='R_Sprite_Explode', args=_fresh(onetent), out=TOUT, n=50),
    dict(orig=0x037C10, new='R_Sprite_WallPuff', args=_fresh(onetent), out=TOUT, n=50),
]
from w4util import jmp, sym
PM = SCRATCH + 0x40000
def mgun(r, u):
    s = base(r, u); jmp(u, 0x0756D0, sym('w33_tracext')); u.mem_write(SCRATCH + 0x5FFC, I(0))
    s.add(0x034740, ['s0*12']); s.add(0x084150, ['s0*12']); s.add(0x043110, ['s0'], eax=r.randrange(100)); s.add(0x053D30, ['s0', 's1', 's2', 's3*12', 's4'])
    u.mem_write(0x552C34, I(PM)); u.mem_write(PM + 0x240, I(r.randrange(600)))
    for k in range(8): u.mem_write(PM + 0x244 + 0xD4 * k + 0x50, I(r.randrange(1000)))
    for k in range(8):
        tr = bytearray(rnd(r, 0x44)); tr[0x10:0x14] = F(r.choice([1.0, 1.0, 0.5, r.random()])); tr[0x30:0x34] = I(r.randrange(8)); u.mem_write(SCRATCH + 0x6000 + 0x44 * k, bytes(tr))
    wr(u, 0x377304, 'f', r.choice([0.0, 1.0]))
    for k in range(3): u.mem_write(SCRATCH + 0x100 + 12 * k, F(*vec(r, 1)))
    u.mem_write(SCRATCH + 0x200, rnd(r, 0x40))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, SCRATCH + 0x118, r.choice([0, 1, 3, 6]), r.choice([1, 2, 5]), SCRATCH + 0x200]
CASES += [
    dict(orig=0x037C90, new='R_MultiGunshot', args=_fresh(mgun), out=TOUT + [(PM + 0xBC, 4, 'bytes')], n=300),
]
def muzzle(r, u):
    s = base(r, u, r.choice([0, 2, 5])); models(r, u); s.add(0x08B9E0, ['eax'], eax=r.choice([0, 1, 3])); s.add(0x093520, ['esi'])
    for k in range(-3, 6): wr(u, 0x7486F0 + 4 * k, 'I', r.choice([0, TMOD, TMOD]))
    u.mem_write(SCRATCH + 0x100, F(*vec(r)))
    return [SCRATCH + 0x100, r.choice([0, 1, 2, 3, 10, 12, 21, 35, -1, -12, r.randrange(-100, 100)])]
CASES += [
    dict(orig=0x038090, new='R_MuzzleFlash', args=_fresh(muzzle), out=TOUT, n=300),
]
def pline(r, u):
    s = base(r, u); s.add(0x089E20, ['s0', 's1', 's2'], eax=r.randrange(1 << 32)); s.add(0x074A70, ['esi*12', 'eax*12', 's0', 's1', 's2'])
    s.add(0x074B30, ['edx*12', 'ecx*12', 'eax*12', 's0', 's1'])
    for k in range(2): u.mem_write(SCRATCH + 0x100 + 12 * k, F(*vec(r)))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, r.randrange(256), r.randrange(256), r.randrange(256), f2i(r.uniform(0, 5))]
CASES += [
    dict(orig=0x038220, new='R_ParticleLine', args=_fresh(pline), out=TOUT, n=50),
    dict(orig=0x038260, new='R_ParticleBox', args=_fresh(pline), out=TOUT, n=100),
]
from w11util import set_msg, MSGOUT
def fxblend(r, u):
    base(r, u); u.mem_write(ENT, rnd(r, 0x74C)); wr(u, ENT + 0x22A, 'i', r.choice(list(range(0, 18)) + [15, 16, 16, -1, 100]))
    wr(u, ENT + 0x205, 'B', r.choice([0, 1, 3, 4, 180, 251, 252, 254, 255, r.randrange(256)]))
    u.mem_write(0x6E7FD0, F(*vec(r))); v = vec(r, 1); u.mem_write(0x6E8890, F(*v))
    u.mem_write(ENT + 0x6C0, F(*[a + r.choice([0.0, r.uniform(-50, 50), r.uniform(-600, 600)]) for a in struct.unpack('<3f', u.mem_read(0x6E7FD0, 12))]))
    return [ENT]
CASES += [
    dict(orig=0x03AF80, new='CL_FxBlend', args=_fresh(fxblend), orig_regs={'eax': 0}, out=TOUT + [(ENT + 0x205, 1, 'bytes')], ret='eax', n=1500),
]
# --- end of cases ---
import os
if os.environ.get('W37ONLY'): CASES = [c for c in CASES if c['new'] in os.environ['W37ONLY'].split(',')]
