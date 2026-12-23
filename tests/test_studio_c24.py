from hud24lib import *
import c2lib as _c, test_studio_c23 as T
from test_studio_c23 import hdr, seq, ren, R_, G_API, BONES
S = 'CStudioModelRenderer_'; V = 'CStudioModelRenderer'
_c.fsize(0); _c._fsize[0x1D2000] = 54 + 1066
API2 = dict(T.API); API2.update({0: 'Mem_Calloc p ii', 1: 'Cache_Check p p', 2: 'LoadCacheFile v sp', 0xE: 'GetModelCounters v pp', 0x10: 'StudioGetBoneTransform p', 0x11: 'StudioGetLightTransform p', 0x12: 'StudioGetAliasTransform p', 0x13: 'StudioGetRotationMatrix p', 0x14: 'StudioSetupModel v ipp', 0x19: 'StudioDrawPoints v', 0x1A: 'StudioDrawHulls v', 0x1B: 'StudioDrawAbsBBox v', 0x1C: 'StudioDrawBones v',
    0x21: 'GetForceFaceFlags i', 0x22: 'SetForceFaceFlags v i', 0x25: 'SetupRenderer v i', 0x26: 'RestoreRenderer v', 0x27: 'SetChromeOrigin v', 0x29: 'GL_SetRenderMode v i'})
def api(e): cl24(e); clput(e, G_API, {k: v for k, v in API2.items() if v != '-'}, 0x212); return e
def rr(e, **k): api(e); s = e.self_ = ren(e, **k); return s
U = lambda e: e.r.uniform(-1, 1)
def quat(e): v = [U(e) for _ in range(4)]; k = math.sqrt(sum(x * x for x in v)) or 1; return [x / k for x in v]
def _dot(e): return [pf(e, quat(e)), pf(e, quat(e))]
def pf(e, v): a = e.alloc(4 * len(v)); e.f(a, *v); return a
def _slerp(e): a = quat(e); k = c_(e, 0, 0, 1, .01, .001); b = [x * k + y * (1 - k) for x, y in zip(a, quat(e))] if k else c_(e, a, [-x for x in a], quat(e)); n = math.sqrt(sum(x * x for x in b)); return [e.alloc(16), pf(e, a), pf(e, [x / n for x in b]), c_(e, 0.0, 1.0, e.r.random())]
def _aq(e): return [e.alloc(16)] + [e.r.uniform(-4, 4) for _ in range(3)]
def _am(e): return [pf(e, vec(e, 360)), e.alloc(48)]
def _init(e): api(e); [clset(e, n, 0x1000 + i) for i, n in enumerate(('GetCvar', 'GetChromeSprite', 'StudioGetBoneTransform', 'StudioGetLightTransform', 'StudioGetAliasTransform', 'StudioGetRotationMatrix'))]; return [e.alloc(0x4100)]
def _obj(e): libc(e); s = e.alloc(0x4100); rbytes(e, s, 0x4100); return [s]
def _adj(e):
    s = rr(e); h = e.ru(s + 0x44); n = c_(e, 0, 1, 4); c = e.alloc(0x18 * 4 + 16); e.wi(h + 0x94, n, c - h)
    for i in range(n): e.wi(c + 0x18 * i, 0, c_(e, 1, 2, 4, 8, 0x10, 0x20, 0x8008, 0x8010, 0x8020, 0x8001, 0x40)); e.f(c + 0x18 * i + 8, -30.0, 30.0); e.wi(c + 0x18 * i + 0x10, 0, c_(e, 0, 1, 2, 3, 3, 4))
    p, q = e.alloc(8), e.alloc(8); rbytes(e, p, 8); rbytes(e, q, 8); return [s, c_(e, 0.0, 1.0, .5, 2.0, e.r.uniform(-1, 3)), e.alloc(16), p, q, e.r.randrange(256)]
def bone(e, scale=.01, big=False):
    b = e.alloc(0x70); e.wi(b + 0x28, *[c_(e, -1, -1, 0, 3) for _ in range(6)]); e.f(b + 0x40, *[e.r.uniform(-9000, 9000) if big else e.r.uniform(-3, 3) for _ in range(6)], *[scale * U(e) for _ in range(6)]); return b
def anim(e, amp=3000):
    """an mstudioanim_t with run-length coded channels of at least 40 frames"""
    a = e.alloc(12 + 6 * 400); off = 12
    for ch in range(6):
        if B(e, .2): continue
        e.h(a + 2 * ch, off); p = a + off; left = 60
        while left > 0:
            tot = c_(e, 1, 2, 5, 12, 40); val = c_(e, 1, tot, e.r.randrange(1, tot + 1)); val = min(val, tot); vv = e.r.randrange(-amp, amp)
            if B(e, .03): tot, val = 1, 2                    # broken span
            e.b(p, val, tot); e.h(p + 2, *[c_(e, vv, e.r.randrange(-amp, amp)) for _ in range(val)]); p += 2 + 2 * val; left -= tot
        e.b(p, 1, 60); e.h(p + 2, 5, 6, 7); off = p + 8 - a
    return a
def _cq(e, big=False): s = rr(e); return [s, e.r.randrange(30), c_(e, 0.0, 0.0, .5, 1.0, e.r.random()), bone(e, .0005, big), anim(e), pf(e, [e.r.uniform(-1, 1) for _ in range(4)]), e.alloc(16)]
def _cp(e): a = _cq(e); a[5] *= B(e, .9); return a
def _bsl(e): s = rr(e); n = e.ru(e.ru(s + 0x44) + 0x8C); f = lambda k: pf(e, [e.r.uniform(-9, 9) for _ in range(k * n)]); g = lambda: pf(e, sum([quat(e) for _ in range(n)], [])); return [s, g(), f(3), g(), f(3), c_(e, 0.0, 1.0, .5, -1.0, 2.0)]
def _ga(e):
    s = rr(e); h = e.ru(s + 0x44); g = e.alloc(0x68 * 3); e.wi(h + 0xAC, 3, g - h)
    for i in range(3): e.w(g + 0x68 * i + 0x20, b'grp%d' % i); e.wi(g + 0x68 * i + 0x64, 0x100 * i)
    q = e.alloc(0xB0); e.wi(q + 0x7C, 0x40, 0); e.wi(q + 0x9C, c_(e, 0, 1, 2)); m = e.alloc(0x100); arr = e.alloc(64); e.wi(arr, *range(0x5000, 0x5040, 4)); e.wi(m + 0x7C, arr * B(e)); clset(e, 'Mem_Calloc', arr); clset(e, 'Cache_Check', B(e)); return [s, m, q]
def _pb(e): s = rr(e); q = e.alloc(0xB0); e.f(q + 0x88, c_(e, -45.0, 0.0), 0.0, c_(e, 45.0, .05)); return [s, q, e.alloc(4), pf(e, [c_(e, 0.0, 15.0, -15.0, -20.0, .01, e.r.uniform(-30, 30))])]
def _mats(e, s, n=12): m = e.alloc(0x60); e.randomize(m, 24, -2, 2); e.wi(s + 0x40A0, m, m + 0x30, e.alloc(0x30 * n), e.alloc(0x30 * n)); [e.f(e.ru(s + o) + 4 * i, e.r.uniform(-9, 9)) for o in (0x40A8, 0x40AC) for i in range(12 * n)]
def _su(e): s = rr(e); _mats(e, s); clset(e, 'IsHardware', B(e)); en = e.ru(s + 0x30); e.b(en + 0x206, c_(e, 0, 3)); e.f(en + 0x24E, *vec(e, 360)); e.f(en + 0x6CC, *vec(e, 360)); e.f(en + 0x6C0, *vec(e)); e.f(s + 0x4060, 320.0, 240.0, *vec(e, 1), *vec(e, 1), *vec(e, 1), *vec(e)); return [s, B(e)]
def _int(e): s = rr(e); en = e.ru(s + 0x30); t = struct.unpack('<d', e.rd(s + 8, 8))[0]; a = t - c_(e, 0, .05, .1, .3, -.1); e.f(en + 0x22E, a); e.f(en + 0x688, a - c_(e, 0.0, .1, .01, -.1)); return [s]
def _sq(e): q = e.alloc(0xB0); seq(e, q); e.wi(q + 0x44, 0, e.r.choice([0, 7, 0x41, 0x82, 0x1C4]), 0); e.wi(q + 0x44, e.r.choice([0, 7, 0x41, 0x82, 0x1C4]), e.r.randrange(3)); e.wi(q + 0x38, c_(e, 1, 2, 12, 30)); return q
def _cr(e):
    s = rr(e); h = e.ru(s + 0x44); q = _sq(e); n = e.ru(q + 0x38); e.wi(h + 4, c_(e, 10, 10, 11)); e.wi(h + 0x94, 0); e.virtual(s, V, 'StudioEstimateInterpolant', e.r.random())
    pos = e.alloc(12 * 12); e.f(pos, *[e.r.uniform(-9, 9) for _ in range(36)]); e.f(e.ru(s + 0x30) + 0x232, 1.0); return [s, pos, e.alloc(16 * 12), q, 0x700000, c_(e, 0.0, n - 1.0, n - 1 + .5, -.005, -.01, -5.0, e.r.uniform(0, n))]
def _fx(e): s = rr(e); en = e.ru(s + 0x30); e.wi(en + 0x22A, c_(e, 0, 14, 15, 16, 16, 17, 18, 18, 18, 19)); clset(e, 'RandomLong', lambda a: e.rs.choice([0, 0, 1]) if a[1] < 9 or e.rs.random() < .6 else 5); t = struct.unpack('<d', e.rd(s + 8, 8))[0]; e.f(en + 0x22E, t - c_(e, 0, .05, .2)); m = e.alloc(48); e.randomize(m, 12); return [s, en, m]
def _ef(e): s, = _int(e); q = _sq(e); en = e.ru(s + 0x30); e.wi(q + 0x24, c_(e, 0, 1)); e.f(en + 0x21E, e.r.uniform(-10, 256)); e.f(en + 0x232, c_(e, 1.0, -1.0, 3.0)); return [s, q]
def aset(e): e.virtual(e.self_, V, 'StudioGetAnim', lambda a: 0x900000 + a[2] % 0x10000)
def _sb(e, merge=False):
    api(e); s = e.self_ = ren(e, ns=c_(e, 5, 12)); h = e.ru(s + 0x44); n = e.ru(h + 0x8C); ns = e.ru(h + 0xA4); en = e.ru(s + 0x30); C = en + CUR; aset(e); e.virtual(s, V, 'StudioEstimateFrame', e.r.uniform(0, 30)); e.virtual(s, V, 'StudioEstimateInterpolant', e.r.random()); _mats(e, s); clset(e, 'IsHardware', B(e))
    q0 = h + e.ru(h + 0xA8); [e.wi(q0 + 0xB0 * i + 0x78, c_(e, 1, 2, 4, 4, 9)) for i in range(ns)]; e.b(C + 5, c_(e, e.r.randrange(ns), ns)); e.b(C + 0x63, e.r.randrange(256), e.r.randrange(256)); e.b(en + 0x690, e.r.randrange(256), e.r.randrange(256)); e.b(en + 0x6B8, e.r.randrange(256), e.r.randrange(256)); t = struct.unpack('<d', e.rd(s + 8, 8))[0]
    e.f(en + 0x68C, c_(e, 0.0, t - .1, t - .05, t - .3)); e.wi(en + 0x6AC, c_(e, e.r.randrange(ns), ns)); e.f(en + 0x6B0, 2.5); pi = e.ru(s + 0x38); e.wi(pi + 0x17C, c_(e, 0, 1, ns - 1)); e.wi(s + 0x38, pi * B(e, .8)); clset(e, 'GetViewModel', c_(e, 0, en, en, 0x1234)); e.wi(0x552CB0, cvarp(e, c_(e, 0.0, 1.0, 1.0)) * B(e, .9)); e.wi(0x5C4BD0, c_(e, 0, 0, 31))
    for a in (0x5C3DD0, 0x5C2FD0, 0x5BF7C0): e.f(a, *[e.r.uniform(-9, 9) for _ in range(36)]); e.f(a + 0x600, *[U(e) for _ in range(48)])
    return [s]
def _mb(e):
    s, = _sb(e); h = e.ru(s + 0x44); k = c_(e, 0, 1, 4, 8); e.wi(s + 0x5C, k); nm = e.r.sample(BONES, k)
    for i, x in enumerate(nm): e.w(s + 0x60 + 32 * i, c_(e, x, x.upper()).encode()); e.f(s + 0x1060 + 48 * i, *vec(e, 9)); e.f(s + 0x2860 + 48 * i, *vec(e, 9))
    return [s, 0x4321]
def _save(e): s = rr(e); _mats(e, s); return [s]
def _att(e):
    s, = _save(e); h = e.ru(s + 0x44); n = c_(e, 0, 1, 3, 4, 4); a = e.alloc(0x58 * 5); e.wi(h + 0xD4, n, a - h); e.stub_addr(0x22DEF5, 'exit', 'v', 'c', [('s', 'i')]); e.wi(e.ru(s + 0x30) + 0x70C, e.cstr('models/x.mdl'))
    for i in range(5): e.wi(a + 0x58 * i + 0x24, e.r.randrange(10)); e.f(a + 0x58 * i + 0x28, *vec(e, 20))
    return [s]
def _gait(e): s = rr(e); p = e.alloc(0xFB); e.f(p + 0x67, c_(e, 0.0, 0.0, 100.0, -50.0), c_(e, 0.0, 0.0, 30.0, -30.0), 1.0); e.b(p + 0x99, e.r.randrange(e.ru(e.ru(s + 0x44) + 0xA4))); e.f(s + 0x40, e.r.uniform(-9, 9)); return [s, p]
def _pg(e): s, p = _gait(e); e.virtual(s, V, 'StudioPlayerBlend', fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<i', e.rs.randrange(300)))); return [s, p]
def drawable(e):
    s = rr(e, pi=0); h = e.ru(s + 0x44); en = e.ru(s + 0x30); m = e.alloc(0x100); e.w(m, c_(e, 'models/v_ak47.mdl', 'models/v_awp.mdl', 'models/v_scout.mdl', 'models/v_g3sg1.mdl', 'models/v_sg550.mdl', 'models/hostage.mdl', 'models/hostage2.mdl').encode()); e.wi(en + 0x70C, m); clset(e, 'GetCurrentEntity', en); e.wi(s + 0x30, 0, 0, 0); e.wi(s + 0x44, 0)
    clset(e, 'Mod_Extradata', h); clset(e, 'StudioCheckBBox', B(e, .9)); g = e.alloc(8); e.wi(s + 0x4098, g, g + 4); clset(e, 'GetEntityByIndex', cent(e, 3)); e.wi(en, c_(e, 0, 3)); clset(e, 'GetMaxClients', 8); e.randomize(en + 0x6D8, 12)
    lt = lambda e, a: e.u.mem_write(a[-1], struct.pack('<2i3f', *[e.rs.choice([0, 49, 50, 100]) for _ in range(2)], 1, 1, 1)); clset(e, 'StudioDynamicLight', fn=lt); clset(e, 'StudioEntityLight', fn=lt)
    clset(e, 'GetTimes', fn=lambda e, a: (e.wi(a[0], 7), e.w(a[1], struct.pack('<d', 5.5)), e.w(a[2], struct.pack('<d', 5.25)))); clset(e, 'GetViewInfo', fn=lambda e, a: [e.f(p, i, 2, 3) for i, p in enumerate(a)]); clset(e, 'GetAliasScale', fn=lambda e, a: [e.f(p, 5.0) for p in a]); return s, h, en, m
def _dm(e):
    s, h, en, m = drawable(e); clset(e, 'GetViewModel', c_(e, 0, en, en, 0x1234)); e.b(0x552BA9, B(e)); e.wi(0x552CB0, cvarp(e, c_(e, 0.0, 1.0, 1.0))); e.wi(0x562468, c_(e, 90, 90, 40)); e.wi(en + 0x22A, c_(e, 0, 0, 0, 17)); e.b(en + 0x205, c_(e, 0, 1, 8, 9)); ps = e.alloc(0xFB); rbytes(e, ps, 0xFB); clset(e, 'GetPlayerState', ps); e.b(en + 0x206, c_(e, 0, 12))
    e.virtual(s, V, 'StudioDrawPlayer', 1, lambda e, a: e.log[-1][1].append(('s', e.rd(a[2], 0xFB)))); e.f(0x3808F8, c_(e, 0.0, 1.0, 1.0)); e.stub('R_DrawShadowQuad'); clset(e, 'EV_FindModelIndex', 0x765); e.b(0x5D3528, B(e)); e.h(0x5D3524, 0x55)
    clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<4i7f', 0, e.rs.choice([0, 0, 0, 1]), 0, 0, e.rs.choice([1.0, .2, .5, .0]), 1, 2, 3, *e.rs.choice([[0, 0, 1.0], [.2, .1, .9], [.8, .1, .3], [3.0, 1.0, 9.0]])))); return [s, c_(e, 3, 3, 1, 2, 0, 7, 3)]
def _dp(e):
    s, h, en, m = drawable(e); e.wi(0x551998, B(e, .1)); p = e.alloc(0xFB); rbytes(e, p, 0xFB); e.h(p + 10, c_(e, 0, 1, 2, 3, 8, 9)); clset(e, 'SetupPlayerModel', c_(e, 0x3000, m, m, 0) if B(e, .5) else m); e.b(p + 0x99, c_(e, 0, 1)); e.h(p + 0x9D, c_(e, 0, 7, 7)); q = e.alloc(0x198); e.wi(q + 0x170, c_(e, -1, 0, 100, 360, 400), c_(e, -1, 0, 100, 360, 400)); clset(e, 'PlayerInfo', q); clset(e, 'GetMaxClients', c_(e, 8, 8, 1)); clset(e, 'GetModelByIndex', 0x4000)
    e.wi(s + 0x24, cvarp(e, c_(e, 0.0, 1.0)), cvarp(e, c_(e, 0.0, 1.0))); e.virtual(s, V, 'StudioCalcAttachments', fn=lambda e, a: e.u.mem_write(en + 0x6D8, struct.pack('<12f', *range(12)))); e.virtual(s, V, 'StudioRenderModel', fn=lambda e, a: e.u.mem_write(en + 0x20, b'abcd')); return [s, c_(e, 3, 3, 1, 2, 0, 7, 3), p]
def _rm(e): s = rr(e); e.wi(e.ru(s + 0x30) + 0x22A, c_(e, 0, 19, 19)); clset(e, 'IsHardware', B(e)); e.wi(s + 0x58, 0x321); return [s]
def _rf(e):
    s = rr(e); h = e.ru(s + 0x44); e.wi(h + 0xCC, c_(e, 0, 1, 3)); e.wi(s + 0x2C, cvarp(e, c_(e, 1.0, 1.0, 2.0, 3.0, 4.0, 5.0))); clset(e, 'GetForceFaceFlags', c_(e, 0, 0, 2)); e.wi(e.ru(s + 0x30) + 0x226, c_(e, 0, 2)); e.f(0x3771D8, c_(e, 0.0, 1.0)); r = e.alloc(0x300); e.wi(r + 0x236, 17); e.wi(0x6E7FA4, r); b = e.alloc(0x4C); e.wi(b + 0x40, c_(e, 1, 3), c_(e, 1, 4)); e.wi(0x4D2F60, b); e.stub('StudioMesh_Draw', B(e)); return [s]
CASES = [case('Quaternion_Dot', _dot, atol=1e-6, note='the sum is made with SSE in another order'), case('QuaternionRotationYawPitchRoll_xb', _aq), case('QuaternionSlerp_xb', _slerp, n=600, atol=2e-6, note='SSE rounds each product to float'), case('AngleMatrix_cl', _am), case(S + 'Init', _init, n=3), case(S + 'ctor', _obj, n=2), case(S + 'ScalarDeletingDtor', lambda e: _obj(e) + [B(e)], n=6), case(S + 'StudioCalcBoneAdj', _adj, n=400), case(S + 'StudioCalcBoneQuaterion', _cq, n=500, atol=3e-6, note='SSE slerp'),
    case(S + 'StudioCalcBoneQuaterionPacked', lambda e: _cq(e, True), n=500, atol=3e-6, note='SSE slerp'), case(S + 'StudioCalcBonePosition', _cp, n=500), case(S + 'StudioSlerpBones', _bsl, atol=3e-6, note='SSE slerp'), case(S + 'StudioGetAnim', _ga, n=60), case(S + 'StudioPlayerBlend', _pb), case(S + 'StudioSetUpTransform', _su), case(S + 'StudioEstimateInterpolant', _int), case(S + 'StudioCalcRotations', _cr), case(S + 'StudioFxTransform', _fx, n=300), case(S + 'StudioEstimateFrame', _ef, n=400),
    case(S + 'StudioSetupBones', _sb, n=500), case(S + 'StudioSaveBones', _save, n=20), case(S + 'StudioMergeBones', _mb, n=200), case(S + 'StudioCalcAttachments', _att, n=60, note='more than four attachments: the game exits'), case(S + 'StudioEstimateGait', _gait, n=600), case(S + 'StudioProcessGait', _pg, n=400), case(S + 'StudioDrawModel', _dm, n=1200, atol=1e-6, note='corners of the shadow: cancellation'), case(S + 'StudioDrawPlayer', _dp, n=800), case(S + 'StudioRenderModel', _rm, n=20), case(S + 'StudioRenderFinal', _rm, n=9), case(S + 'StudioRenderFinal_Software', _rf, n=60), case(S + 'StudioRenderFinal_Hardware', _rf)]
