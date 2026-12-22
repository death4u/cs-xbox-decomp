from c22lib import *
sizes(F131B20=86)
BONES = ['Bip01', 'Bip01 Pelvis', 'Bip01 Spine', 'Bip01 Head', 'Bip01 L Leg', 'Bip01 R Leg', 'Bone x']; PARENT = [-1, 0, 1, 2, 1, 4, 0]
def studio(e, nseq=None, blends=None):
    """a studio model in memory: header, bones, controllers, sequences with events, compressed animations"""
    r = e.r; h = e.alloc(0xC0000); u = h + 0x200; nb = r.choice([1, 3, 7, 7]); nseq = nseq or r.randrange(1, 6)
    def at(n): nonlocal u; a = u; u += (n + 15) & -16; assert u < h + 0xC0000; return a
    bones, nc = at(0x70 * nb), r.randrange(0, 6); ctl = at(0x18 * 8); seqs = at(0xB0 * nseq); grp = at(0x68 * 4)
    e.wi(h + 0x8C, nb, bones - h, nc, ctl - h); e.wi(h + 0xA4, nseq, seqs - h, 4, grp - h)
    for i in range(nb):
        b = bones + 0x70 * i; e.w(b, BONES[i].encode()); e.wi(b + 0x20, PARENT[i], 0, *[r.choice([-1, -1, r.randrange(8)]) for _ in range(6)]); e.f(b + 0x40, *[r.uniform(-30, 30) for _ in range(3)], *[r.uniform(-3, 3) for _ in range(3)], *[r.uniform(0, 0.01) for _ in range(6)])
    for i in range(8):
        a = r.uniform(-180, 180); e.wi(ctl + 0x18 * i, 0, r.choice([1, 2, 4, 8, 16, 32, 0x8008, 0x8010, 0x8020, 0, 3]))
        e.f(ctl + 0x18 * i + 8, a, r.choice([a + 60, a + 360, a + 359, a - 40, a + 400])); e.wi(ctl + 0x18 * i + 16, 0, r.randrange(6))
    for i in range(4): e.w(grp + 0x68 * i + 0x20, b'models/x%02d.mdl' % i); e.wi(grp + 0x68 * i + 0x64, 0x1000 if not i else 0)
    lab = ['idle', 'Walk', 'run', 'fire', 'die']; e.nb, e.bones, e.seqs, e.hdr = nb, bones, seqs, h
    for i in range(nseq):
        s = seqs + 0xB0 * i; nf = r.choice([1, 2, 10, 30]); bl = blends or r.choice([1, 1, 2, 9]); ne = r.randrange(0, 4); ev = at(0x4C * 4); g = r.choice([0, 0, 1, 2]); an = at(12 * nb * bl)
        e.w(s, r.choice(lab).encode()); e.f(s + 0x20, r.uniform(1, 40)); e.wi(s + 0x24, r.randrange(2), r.randrange(3), r.choice([0, 1, 5]), ne, ev - h, nf); e.f(s + 0x4C, *[r.uniform(-90, 90) for _ in range(3)]); e.wi(s + 0x78, bl, an - h - (0x1000 if g == 0 else 0)); e.wi(s + 0x9C, g)
        for k in range(4): e.wi(ev + 0x4C * k, r.randrange(nf + 1), r.choice([1, 2004, 4999, 5000, 5001]))
        for k in range(nb * bl):
            for c in range(6):
                if r.random() < 0.5 or 10 < i < 83: continue
                v = at(64); off = v - (an + 12 * k)
                if off > 0xFFFF: continue
                e.h(an + 12 * k + 2 * c, off); left = nf + 1; p = v
                while left > 0:
                    if nf == 30: tot = 30; val = 2
                    else: tot = min(left, r.randrange(1, 6)); val = r.randrange(1, tot + 1)
                    if p + 2 * val + 8 > v + 60: tot = left; val = 1
                    e.b(p, val, tot); e.h(p + 2, *[r.randrange(-300, 300) for _ in range(val)]); p += 2 * val + 2; left -= tot
                e.b(p, 1, 50); e.h(p + 2, r.randrange(-300, 300), 7, 8)
    m = e.alloc(0x100); cu = e.alloc(64); e.wi(cu, 0, *[h] * 15)
    if chance(e, 0.7): e.wi(m + 0x7C, cu)
    e.wu(0x527CEC, e.fn('Mem_Calloc', 'p', 'ii', val=cu), e.fn('Cache_Check', 'i', 'p', val=e.r.randrange(2)), e.fn('LoadCacheFile', 'v', 'sp'), e.fn('Mod_Extradata', 'p', 'p', val=h)); e.wu(0x527D08, h); e.wu(0x527D14, e.alloc(48)); e.wu(0x527CFC, e.alloc(48 * 128)); e.model = m
    return h
def _act(e): h = studio(e); return [h if chance(e, 0.95) else 0, e.r.randrange(4)]
def _seq(e): h = studio(e); return [h if chance(e, 0.95) else 0, e.cstr(e.r.choice(['idle', 'WALK', 'nothing', 'die']))]
def _info(e): h = studio(e); return [h if chance(e, 0.95) else 0, e.pev(e.ent(sequence=e.r.randrange(4))), e.alloc(4), e.alloc(4)]
def _event(e): h = studio(e); a = e.r.choice([0.0, 100.0, 200.0]); return [h if chance(e, 0.95) else 0, e.pev(e.ent(sequence=e.r.randrange(4))), e.alloc(8) if chance(e, 0.95) else 0, a, a + e.r.choice([10.0, 60.0, 300.0]), e.r.randrange(4)]
def _ctl(e): h = studio(e); return [h if chance(e, 0.95) else 0, e.pev(e.ent()), e.r.randrange(4), e.r.choice([e.r.uniform(-900, 900), e.r.uniform(-200, 200), 0.0])]
def _iface(e): s = e.alloc(16); e.wi(s, 1, 2, 3, 4); return [e.r.choice([1, 1, 0, 2]), e.alloc(4), s, 55, 66]
def _aq(e): a = e.alloc(28); e.f(a, *vec(e, 6)); return [a, a + 12]
def quat(e, a):
    v = [e.r.gauss(0, 1) for _ in range(4)]; n = sum(x * x for x in v) ** 0.5; e.f(a, *[x / n for x in v])
def _slerp(e):
    a = e.alloc(48); quat(e, a); w = e.r.randrange(4)
    if w: quat(e, a + 16)
    else: e.f(a + 16, *[x * e.r.choice([1, 1, -1]) for x in e.rv(a, 4)])
    if e.r.random() < 0.1: p = e.rv(a, 4); e.f(a + 16, -p[1], p[0], -p[3], p[2])
    return [a, a + 16, e.r.choice([0.0, 1.0, 0.5, e.r.random()]), a + 32]
def _qm(e): a = e.alloc(64); quat(e, a); return [a, a + 16]
def _anim(e): studio(e); return [e.model, e.seqs]
def _adj(e): studio(e); a = e.alloc(64); c = e.alloc(16); e.b(c, *[e.r.choice([0, 1, 127, 128, 254, 255, e.r.randrange(256)]) for _ in range(16)]); return [e.r.choice([0.0, 1.0, e.r.random()]), a, c, c + 8 if chance(e, 0.8) else c, e.r.choice([0, 30, 64, 65, 255])]
def panim(e, h): return h + 0x1000 + e.ri(e.seqs + 0x7C) if e.ri(e.seqs + 0x9C) == 0 else h + e.ri(e.seqs + 0x7C)
def _bq(e):
    h = studio(e); i = e.r.randrange(e.nb); a = e.alloc(64); e.f(a, *[e.r.uniform(-1, 1) for _ in range(8)]); return [e.r.randrange(e.ri(e.seqs + 0x38)), e.r.choice([0.0, e.r.random()]), e.bones + 0x70 * i, panim(e, h) + 12 * i, a, a + 32]
def _sb(e):
    studio(e); a = e.alloc(0x800)
    for i in range(7): quat(e, a + 16 * i); quat(e, a + 0x200 + 16 * i); e.f(a + 0x400 + 12 * i, *vec(e, 20)); e.f(a + 0x600 + 12 * i, *vec(e, 20))
    return [a, a + 0x400, a + 0x200, a + 0x600, e.r.choice([-1.0, 0.0, 0.4, 1.0, 2.0])]
def _cr(e):
    h = studio(e); a = e.alloc(0x1000); n = e.r.randrange(e.nb + 1); e.wi(a, *range(n)) if n else 0; e.f(a + 64, *[e.r.uniform(-1, 1) for _ in range(8)]); return [e.bones, a, n, a + 64, a + 0x100, a + 0x800, panim(e, h), float(e.r.randrange(e.ri(e.seqs + 0x38))), e.r.random()]
def _ct(e): a = e.alloc(160); e.f(a, *[e.r.uniform(-2, 2) for _ in range(24)]); return [a, a + 48, a + 96]
def _setup(e):
    big = chance(e, 0.15); studio(e, e.r.choice([10, 10, 86]) if big else None, e.r.choice([None, 9, 9, 2]) if not big else 9); p = e.player(); e.engine('PEntityOfEntOffset', e.r.choice([0, e.edict(p)]))
    e.set(p, 'CBasePlayer', m_iGaitsequence=e.r.randrange(-1, 5), m_flYaw=e.r.choice([0.0, 127.0, 128.0, e.r.uniform(0, 255)]), m_flPitch=e.r.choice([0.0, 127.0, 200.0, e.r.uniform(0, 255)]))
    if chance(e, 0.1): e.set(e.pev(p), 'entvars_t', pContainingEntity=0)
    if chance(e, 0.05): e.wi(e.edict(p) + 0x7C, 0)
    c = e.alloc(32); e.b(c, *[e.r.randrange(256) for _ in range(12)]); a = e.alloc(24); e.f(a, *vec(e, 180), *vec(e, 100))
    return [e.model, e.r.choice([0.0, e.r.uniform(0, 255)]), e.r.choice([-1, 0, 1, 2, 7]) if not big else e.r.choice([8, 9, 85, 84, 3]), a, a + 12, c, c + 8, e.r.choice([-1, -1, -2, 0, 2, 5, 9]), e.r.choice([0, e.edict(p), e.edict(p), e.edict(p)])]
R = dict(atol=3e-6, note='atol: sums of products of numbers around 1 that cancel; the _CIacos / fsin results are rounded to double in the C')
CASES = [case('LookupActivity', _act), case('LookupSequence', _seq, n=80), case('GetSequenceInfo', _info), case('GetAnimationEvent', _event, n=400), case('SetController', _ctl, n=400), case('Server_GetBlendingInterface', _iface, n=20),
    case('AngleQuaternion', _aq, **R), case('QuaternionSlerp', _slerp, atol=3e-6, note='atol as below; the branch for opposite quaternions cannot run: q is negated when the dot product is negative'), case('QuaternionMatrixZXY', _qm, **R), case('StudioGetAnim', _anim, n=80), case('StudioCalcBoneAdj', _adj, **R), case('StudioCalcBoneQuaterion', _bq, **R),
    case('StudioSlerpBones', _sb, **R), case('StudioCalcRotations', _cr, **R), case('ConcatTransforms', _ct, **R), case('SV_StudioSetupBones', _setup, atol=3e-5, note='atol: positions around 100 that cancel, after several rotations')]
