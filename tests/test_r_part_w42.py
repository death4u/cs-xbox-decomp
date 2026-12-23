"""agent w42: particles (r_part.c): allocation, effects, tracers"""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i
from w34util import Heap
POOL = SCRATCH + 0x100000       # particle_t 0x38 each
PSZ = 0x38
RNG = [(0x551EC0, 8, 'bytes'), (0x49EEB8, 0x80, 'bytes')]
PGLOB = (0x6A8198, 0x14, 'bytes')       # active, tracers, num, particles, free
def rnd(r, n): return bytes(r.randrange(256) for _ in range(n))
def rng(r, u):
    wr(u, 0x551EC0, 'ii', r.randrange(-5, 1 << 30), r.choice([0, r.randrange(1, 1 << 30)]))
    u.mem_write(0x49EEB8, rnd(r, 0x80))
def pool(r, u, nfree, nact=None, ntr=None):
    """nfree free particles, nact active, ntr tracers (random contents), chained in a shuffled order"""
    nact = r.randrange(0, 5) if nact is None else nact; ntr = r.randrange(0, 5) if ntr is None else ntr
    n = nfree + nact + ntr
    u.mem_write(POOL, rnd(r, n * PSZ + PSZ))
    idx = list(range(n)); r.shuffle(idx)
    def chain(ix):
        for k, i in enumerate(ix): wr(u, POOL + PSZ * i + 0x10, 'I', POOL + PSZ * ix[k + 1] if k + 1 < len(ix) else 0)
        return POOL + PSZ * ix[0] if ix else 0
    fr = chain(idx[:nfree]); ac = chain(idx[nfree:nfree + nact]); tr = chain(idx[nfree + nact:])
    wr(u, 0x6A8198, 'IIiII', ac, tr, n, POOL, fr)
    return n
def pout(n): return (POOL, n * PSZ + PSZ, 'bytes')
def base(r, u, nfree, nact=None, ntr=None):
    s = Stubs(u); rng(r, u); wr(u, 0x74A290, 'd', r.uniform(0, 3000))
    n = pool(r, u, nfree, nact, ntr)
    return s, n
def vec(u, a, v): wr(u, a, '3f', *v)
def rv(r, a=4000): return [r.uniform(-a, a) for _ in range(3)]
ORG, DIR = SCRATCH + 0x100, SCRATCH + 0x110
NMAX = 1100
OUT = [pout(NMAX), PGLOB] + RNG

def _effect(nmax):
    def f(r, u):
        s, n = base(r, u, r.choice([0, 1, 5, 40, nmax]))
        vec(u, ORG, rv(r)); vec(u, DIR, rv(r, 100))
        return [ORG]
    return f
def _run(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 1100]))
    vec(u, ORG, rv(r)); vec(u, DIR, rv(r, 100))
    return [ORG, DIR, r.randrange(256), r.choice([0, 1, 3, 17, 1024, 1024, 1100])]
def _exp2(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 600]))
    vec(u, ORG, rv(r))
    return [ORG, r.randrange(256), r.choice([1, 2, 7, 64])]
CASES = [
    dict(orig=0x0833D0, new='R_RunParticleEffect', args=_run, out=OUT, n=300),
    dict(orig=0x083920, new='R_ParticleExplosion', args=_effect(1100), out=OUT, n=60),
    dict(orig=0x083A90, new='R_ParticleExplosion2', args=_exp2, out=OUT, n=60),
    dict(orig=0x083BF0, new='R_BlobExplosion', args=_effect(1100), out=OUT, n=60),
]
def _ent(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 162, 200]))
    if r.random() < 0.5: wr(u, 0x6A7A00, 'f', 0.0)
    else: u.mem_write(0x6A7A00, struct.pack('<486f', *[r.uniform(0, 2.55) for _ in range(486)]))
    wr(u, 0x378A70, 'f', r.choice([16.0, r.uniform(1, 50)]))
    e = SCRATCH + 0x2000; vec(u, e + 0x6C0, rv(r))
    return [e]
CASES += [dict(orig=0x082F40, new='R_EntityParticles', args=_ent, out=OUT + [(0x6A7A00, 0x798, 'bytes')], n=100)]
def _tr(r, u):
    s, n = base(r, u, r.choice([0, 1, 3]))
    vec(u, ORG, rv(r)); vec(u, DIR, rv(r)); wr(u, 0x37203C, 'f', r.uniform(0, 2))
    return [ORG, DIR, f2i(r.uniform(-1, 5))]
CASES += [dict(orig=0x083EB0, new='R_TracerParticles', args=_tr, out=OUT, ret='eax', n=50)]
def _utr(r, u):
    s, n = base(r, u, r.choice([0, 1, 3])); s.add(0x040790, ['s0$'])
    vec(u, ORG, rv(r)); vec(u, DIR, rv(r))
    return [ORG, DIR, f2i(r.uniform(-1, 5)), r.choice([-1, 0, 5, 12, 13, 1 << 31]), f2i(r.uniform(0, 3)), r.randrange(256), r.randrange(1 << 32)]
CASES += [dict(orig=0x083F30, new='R_UserTracerParticle', args=_utr, out=OUT + [logout(2)], n=100)]
def _parse(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40]))
    s.add(0x0833D0, ['s0*12', 's1*12', 's2', 's3'])
    m = SCRATCH + 0x3000; u.mem_write(m, rnd(r, 16))
    if r.random() < 0.3: u.mem_write(m + 9, b'\xff')
    wr(u, 0x6BA588, 'I', m); wr(u, 0x6BA590, 'i', r.choice([11, 11, 10, 3, 0, 20])); wr(u, 0x748404, 'i', 0); wr(u, 0x748524, 'i', 0)
    return []
CASES += [dict(orig=0x083750, new='R_ParseParticleEffect', args=_parse, out=[(0x748404, 4, 'bytes'), (0x748524, 4, 'bytes'), logout(2)], n=200)]
def _clear(r, u):
    s, n = base(r, u, r.choice([1, 5, 40]))
    b = SCRATCH + 0x4000; u.mem_write(b, rnd(r, 0x3E00)); wr(u, 0x49F680, 'I', b)
    return []
CASES += [dict(orig=0x0830F0, new='R_ClearParticles', args=_clear, out=OUT + [(SCRATCH + 0x4000, 0x3E00, 'bytes'), (0x49F67C, 0x10, 'bytes')], n=30)]
DEATH = SCRATCH + 0xA0000 + 0x10 * 9
def _dead(r, u):
    s, n = base(r, u, r.choice([0, 3]), r.randrange(0, 20), r.randrange(0, 5))
    t = struct.unpack('<d', u.mem_read(0x74A290, 8))[0]
    for i in range(n):
        a = POOL + PSZ * i; wr(u, a + 0x24, 'f', t + r.choice([-1.0, 1.0, 0.0]))
        wr(u, a + 0x2C, 'I', r.choice([0, 0, DEATH]))
    s.add(DEATH, ['s0'])
    return [r.choice([0x6A8198, 0x6A819C])]
CASES += [dict(orig=0x083170, new='R_FreeDeadParticles', args=_dead, orig_regs={'eax': 0}, out=OUT + [logout(0x20)], n=200)]
def _init(r, u):
    s = Stubs(u); Heap(s, u)
    k = r.choice([0, 0, 2]); argv = SCRATCH + 0x5000
    strs = [b'cs\0', b'-particles\0', r.choice([b'100\0', b'4000\0', b'512\0'])]
    for i, x in enumerate(strs): u.mem_write(argv + 0x40 + 0x20 * i, x); wr(u, argv + 4 * i, 'I', argv + 0x40 + 0x20 * i)
    wr(u, 0x7482E4, 'I', argv); wr(u, 0x748528, 'i', 3 if k else 1)
    wr(u, 0x552324, 'II', 0, 0)
    return []
from w34util import HEAP
CASES += [dict(orig=0x082EB0, new='R_InitParticles', args=_init, out=[(0x6A81A0, 8, 'bytes'), (0x49F680, 4, 'bytes'), (0x552324, 8, 'bytes'), (HEAP, 0x40, 'bytes')], n=10)]

def _spark(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40]))
    vec(u, ORG, rv(r))
    return [ORG, r.choice([0, 1, 2, 7, 30]), r.randrange(-300, 0), r.randrange(0, 300)]
CASES += [dict(orig=0x083FE0, new='R_SparkStreaks', args=_spark, out=OUT, n=100)]
def _bullet(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 60]))
    vec(u, ORG, rv(r)); o = rv(r) if r.random() < 0.5 else [x + r.uniform(-600, 600) for x in struct.unpack('<3f', u.mem_read(ORG, 12))]
    vec(u, 0x6E7FD0, o)
    s.add(0x083FE0, ['s0*12', 's1', 's2', 's3'])
    return [ORG]
CASES += [dict(orig=0x084150, new='R_BulletImpactParticles', args=_bullet, out=OUT + [logout(2)], n=200)]
CASES += [dict(orig=0x084420, new='R_FlickerParticles', args=_effect(20), out=OUT, n=60)]
def _streak(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40]))
    vec(u, ORG, rv(r)); vec(u, DIR, [r.uniform(-1, 1) for _ in range(3)])
    return [ORG, DIR, r.randrange(256), r.choice([0, 1, 2, 7, 30]), f2i(r.uniform(-100, 500)), r.randrange(-300, 0), r.randrange(0, 300)]
CASES += [dict(orig=0x084570, new='R_StreakSplash', args=_streak, out=OUT, n=100)]

def _burst(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 1030]))
    vec(u, ORG, rv(r))
    return [ORG, r.choice([0, 1, 10, 200]), r.randrange(256), f2i(r.choice([0.5, 1.0, r.uniform(0.1, 5)]))]
CASES += [dict(orig=0x084710, new='R_ParticleBurst', args=_burst, out=OUT, n=40)]
CASES += [dict(orig=0x084A60, new='R_LavaSplash', args=_effect(1030), out=OUT, n=40)]
def _funnel(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 300]))
    vec(u, ORG, rv(r))
    return [ORG, r.choice([0, 1])]
CASES += [dict(orig=0x084DE0, new='R_LargeFunnel', args=_funnel, out=OUT, n=60)]

CASES += [dict(orig=0x0850B0, new='R_TeleportSplash', args=_effect(900), out=OUT, n=40)]
def _line(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 300]))
    a = rv(r); vec(u, ORG, a); vec(u, DIR, [x + r.choice([0.0, r.uniform(-100, 100), r.uniform(-1000, 1000)]) for x in a])
    wr(u, 0x551DFC, '3f', 0, 0, 0)
    return [ORG, DIR]
CASES += [dict(orig=0x085470, new='R_ShowLine', args=_line, out=OUT + [(ORG, 12, 'bytes')], n=100)]

def _bstream(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 150, 300, 1000]))
    vec(u, ORG, rv(r)); vec(u, DIR, rv(r, r.choice([1, 100])))
    return [ORG, DIR, r.randrange(256), r.choice([0, 4, 5, 37, 100, 300, r.randrange(-50, 1000)])]
CASES += [dict(orig=0x085590, new='R_BloodStream', args=_bstream, out=OUT + [(DIR, 12, 'bytes')], n=150)]
CASES += [dict(orig=0x085AB0, new='R_Blood', args=_bstream, out=OUT + [(DIR, 12, 'bytes')], n=150)]
def _trail(r, u):
    s, n = base(r, u, r.choice([0, 1, 5, 40, 300]))
    a = rv(r); vec(u, ORG, a); vec(u, DIR, [x + r.choice([0.0, r.uniform(-10, 10), r.uniform(-300, 300)]) for x in a])
    wr(u, 0x551DFC, '3f', 0, 0, 0); wr(u, 0x49F684, 'i', r.randrange(1 << 31))
    import os; ty = os.environ.get('W42TY'); return [ORG, DIR, int(ty) if ty else r.choice(list(range(-1, 9)) + [128, 129, 133, 134, 200])]
CASES += [dict(orig=0x085FA0, new='R_RocketTrail', args=_trail, out=OUT + [(ORG, 12, 'bytes'), (0x49F684, 4, 'bytes')], n=400)]
def _impl(r, u):
    s, n = base(r, u, 0); s.add(0x083EB0, ['s0*12', 's1*12', 's2'])
    vec(u, ORG, rv(r))
    return [ORG, f2i(r.uniform(-50, 500)), r.choice([0, 1, 5, 20, -3]), f2i(r.choice([0.5, 1.0, r.uniform(-1, 5)]))]
CASES += [dict(orig=0x087AF0, new='R_Implosion', args=_impl, out=RNG + [logout(0x20)], n=100)]
import os as _os
if _os.environ.get('W42ONLY'): CASES = [c for c in CASES if c['new'] in _os.environ['W42ONLY'].split(',')]
