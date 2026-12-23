from clc23 import *
G_API = 0x548E80; R = 'CGameStudioModelRenderer_'; c_ = lambda e, *x: e.r.choice(x)
API = dict(enumerate('-|-|-|-|Mod_Extradata p p|GetModelByIndex p i|GetCurrentEntity p|PlayerInfo p i|GetPlayerState p i|GetViewEntity p|GetTimes v ppp|GetCvar p s|GetViewInfo v pppp|GetChromeSprite p|-|GetAliasScale v pp|-|-|-|-|-|StudioCheckBBox i|StudioDynamicLight v pp|StudioEntityLight v p|StudioSetupLighting v p|-|-|-|-|-|StudioSetRemapColors v ii|SetupPlayerModel p i|StudioClientEvents v|-|-|StudioSetHeader v p|SetRenderModel v p|-|-|-|IsHardware i|-|-|-|StudioFinish v'.split('|')))
def api(e): cl(e); clput(e, G_API, {k: v for k, v in API.items() if v != '-'}, 0x212); return e
BONES = ['Bip01', 'Bip01 Pelvis', 'Bip01 L Thigh', 'Bip01 Spine', 'Bip01 Spine1', 'Bip01 Head', 'Bip01 R Thigh', 'Bip01 Spine2', 'Bip01 Spine3', 'x']
def hdr(e, numseq=None):
    """a studio model: header, bones, sequences"""
    n = e.r.randrange(1, 11); ns = numseq or e.r.choice([1, 5, 12, 103]); h = e.alloc(0x100 + 0x70 * n + 0xB0 * ns); b = 0x100; s = b + 0x70 * n; e.wi(h + 0x8C, n, b); e.wi(h + 0xA4, ns, s); e.wi(h + 0xCC, c_(e, 0, 1, 1, 1, 1)); e.wi(h + 0xD4, c_(e, 0, 1, 3)); nm = BONES[:]; e.r.shuffle(nm) if B(e, .5) else 0
    for i in range(n): e.w(h + b + 0x70 * i, nm[i].encode()); e.wi(h + b + 0x70 * i + 0x20, -1 if i == 0 or B(e, .1) else e.r.randrange(i))
    for i in range(min(ns, 12) if ns > 12 else ns): seq(e, h + s + 0xB0 * i)
    for i in range(12, ns): e.wi(h + s + 0xB0 * i + 0x38, 10); e.wi(h + s + 0xB0 * i + 0x78, c_(e, 1, 9))
    return h
def seq(e, q): e.f(q + 0x20, c_(e, 10.0, 30.0)); e.wi(q + 0x24, e.r.randrange(4)); e.wi(q + 0x38, c_(e, 1, 2, 12, 30)); e.f(q + 0x4C, c_(e, 0.0, 60.0, -5.0, 120.0), e.r.uniform(-5, 5), 0.0); e.wi(q + 0x78, c_(e, 1, 2, 9, 9, 9))
def ren(e, h=None, pi=1, ns=None):
    """the renderer with a current entity, model header and player info; vtable of fakes"""
    s = e.alloc(0x4118); e.wi(s, e.vtable('CStudioModelRenderer', 32)); t = e.r.uniform(1, 500); d = c_(e, -.1, 0.0, .016, .1, .25, .3, 1.0, 2.0); e.w(s + 8, struct.pack('<2d', t, t - d)); h = h or hdr(e, ns); en = cent(e, e.r.randrange(1, 9)); e.wi(en + 4, 1); C = en + CUR
    e.b(C + 5, e.r.randrange(e.ru(h + 0xA4))); e.wi(s + 0x18, B(e, .8), B(e), e.r.randrange(9)); e.wi(s + 0x30, en, 0x777000); e.wi(s + 0x44, h); p = e.alloc(0x198); e.wi(p + 0x170, c_(e, -1, 0, 100, 360, 400), c_(e, -1, 0, 100, 360, 400), c_(e, 3, e.ru(s + 0x20) if B(e, .3) else 4), e.r.randrange(e.ru(h + 0xA4))); e.f(p + 0x180, e.r.uniform(0, 30), e.r.uniform(-180, 180)); o = e.rv(en + 0x6C0); k = c_(e, 0.0, .01, 3.0, 300.0)
    e.f(p + 0x188, o[0] + k, o[1] + k * c_(e, 0, 1, -1), o[2]); e.f(en + 0x6CC, e.r.uniform(-60, 60), e.r.uniform(-400, 400), 0.0); e.wi(s + 0x38, p if pi else 0); return s
def _xg(e): e.stub('XMemFree'); a = e.alloc(12); e.wi(a, c_(e, 1, 1, 2, 5), c_(e, 0, 0x1234)); return [a]
def _obj(e): e.stub('CStudioModelRenderer_ctor', lambda a: a[0]); libc(e); s = e.alloc(0x4118); rbytes(e, s, 0x4118); return [s]
def anim(e): e.virtual(R_(e), 'CStudioModelRenderer', 'StudioGetAnim', lambda a: 0x900000 + a[2] % 0x10000)
def R_(e): return e.self_
def _bones(e):
    api(e); e.stub('CStudioModelRenderer_StudioSetupBones'); s = e.self_ = ren(e, ns=c_(e, 5, 12, 12, 12, 103)); n = e.ru(e.ru(s + 0x44) + 0x8C); en = e.ru(s + 0x30); C = en + CUR; anim(e); e.virtual(s, 'CStudioModelRenderer', 'StudioEstimateFrame', e.r.uniform(0, 30)); ns = e.ru(e.ru(s + 0x44) + 0xA4); e.wi(0x5C9210, c_(e, 0, 0, 15, 31, 2))
    e.wi(en + 4, B(e, .97)); e.b(C + 5, c_(e, e.r.randrange(ns), e.r.randrange(ns), min(255, ns), 8 % ns, 9 % ns, min(ns - 1, 100), min(ns - 1, 101))); e.wi(e.ru(s + 0x38) + 0x17C, c_(e, 0, 3, 3, 6, 1, 4, ns, -1)); e.wi(s + 0x40B0 + 4 * (e.ru(en) - 1), c_(e, 0, 6)); e.b(C + 0x63, c_(e, 0, 26, 27, 127, 128, 200, 255), c_(e, 0, 127, 128, 255)); t = struct.unpack('<d', e.rd(s + 8, 8))[0]
    e.f(en + 0x68C, c_(e, 0.0, t - .1, t - .05, t - .3)); e.wi(en + 0x6AC, c_(e, e.r.randrange(ns), e.r.randrange(ns), ns)); e.f(en + 0x6B0, 2.5); e.b(en + 0x690, c_(e, 0, 127, 128, 255), c_(e, 0, 127, 128, 255)); clset(e, 'IsHardware', B(e))
    m = e.alloc(0x60); e.randomize(m, 24, -2, 2); e.wi(s + 0x40A0, m, m + 0x30, e.alloc(0x30 * 11), e.alloc(0x30 * 11))
    for a, k in ((0x5C8410, 3), (0x5C7610, 3)): e.f(a, *[e.r.uniform(-9, 9) for i in range(30)]); e.f(a + 0x600, *[e.r.uniform(-1, 1) for i in range(40)])
    return [s]
def _gait(e): s = ren(e); p = e.alloc(0xFB); e.f(p + 0x67, c_(e, 0.0, 0.0, 100.0, -50.0), c_(e, 0.0, 0.0, 30.0, -30.0), 1.0); e.b(p + 0x99, e.r.randrange(e.ru(e.ru(s + 0x44) + 0xA4))); e.f(s + 0x40, e.r.uniform(-9, 9)); e.f(e.ru(s + 0x30) + CUR + 0x34, c_(e, 1.0, .5, -1.0, 100.0)); return [s, p]
def _pb(e): b = e.alloc(8); e.f(b + 4, c_(e, -15.0, 15.0, -14.9, 14.6, 0.0, e.r.uniform(-20, 20))); return [e.alloc(8), e.alloc(4), b, b + 4]
def _pitch(e): s, p = _gait(e); e.virtual(s, 'CStudioModelRenderer', 'StudioPlayerBlend', fn=lambda e, a: e.u.mem_write(a[2], struct.pack('<i', e.rs.randrange(300)))); return [s, p]
def _hdrs(e): h = hdr(e); st = 0x56D4E8; e.wi(st + 0x2C, c_(e, 0, 0, -1, e.ru(h + 0xA4), e.ru(h + 0xA4) - 1)); return [h * B(e, .95), st, e.alloc(4), e.alloc(4)]
def _adv(e): cl(e); st = 0x56D4E8; t = e.r.uniform(1, 90); clset(e, 'GetClientTime', t); e.f(st + 0x24, c_(e, t, t - .1, 0.0, t + 1), c_(e, 0.0, 250.0, 100.0, -5.0)); e.f(st + 0x34, c_(e, 1.0, .5, -1.0)); e.wi(st + 0x38, B(e)); return [st, c_(e, 256.0, 20.0, 1000.0), c_(e, 0.0, 0.0, .1, .5)]
def _state(e):
    api(e); clset(e, 'GetCurrentEntity', cent(e) * B(e, .95)); t = e.r.uniform(1, 90); clset(e, 'GetClientTime', t); e.w(0x5CC430, struct.pack('<d', c_(e, t - .1, t - 5, t + 1, t))); h = hdr(e); clset(e, 'Mod_Extradata', h * B(e, .9)); n = e.ru(h + 0xA4); e.wi(0x552BA0, c_(e, 0, n - 1, n)); e.f(0x5692C8, *vec(e, 180), *vec(e)); [rbytes(e, a, 0x7C) for a in (0x56D5A8,)]
    st = 0x56D4E8; e.randomize(st, 31, 0, 200); e.f(st + 0x24, t - c_(e, .1, 0, 9), e.r.uniform(0, 250)); e.wi(st + 0x2C, c_(e, 0, n - 1, 99)); p = e.alloc(0xFB); rbytes(e, p, 0xFB); return [p]
def _draw(e): api(e); s = ren(e); en = cent(e); clset(e, 'GetLocalPlayer', en); clset(e, 'GetCurrentEntity', c_(e, en, en, s)); e.b(s + 0x40F4, B(e)); e.wi(0x551998, B(e, .1)); [e.stub(R + n) for n in ('SavePlayerState', 'SetupClientAnimation', 'RestorePlayerState')]; return [s, 3, e.alloc(0xFB)]
def _wha(e): api(e); clset(e, 'GetModelByIndex', 0x1000); clset(e, 'Mod_Extradata', hdr(e)); p = e.alloc(0xFB); e.h(p + 0x9D, 55); return [p * B(e, .9)]
def _real(e):
    api(e); s = e.self_ = ren(e, pi=0); h = e.ru(s + 0x44); en = e.ru(s + 0x30); n = e.ru(h + 0xA4); p = e.alloc(0x104); rbytes(e, p, 0xFB); e.wi(s + 0x30, 0, 0, 0); e.wi(s + 0x44, 0); clset(e, 'GetCurrentEntity', en); i = c_(e, 0, 1, 2, 3, 8, 9); e.h(p + 10, i); clset(e, 'GetMaxClients', 8); cv = cvarp(e, c_(e, 0.0, 1.0)); e.wi(0x552BB8, cv * B(e, .8)); e.wi(0x5430D8, 0, e.cstr('leet'), e.cstr('gign'), e.cstr('vip'))
    [e.h(0x57E9A2 + 0x4C * k, c_(e, 1, 2, 2, 3)) for k in range(10)]; [e.wi(0x57E984 + 0x4C * k, B(e)) for k in range(10)]; clset(e, 'CL_LoadModel', 0x2000); clset(e, 'SetupPlayerModel', 0x3000 * B(e, .9)); h2 = hdr(e); clset(e, 'Mod_Extradata', lambda a: h if a[0] in (0x2000, 0x3000) else h2); clset(e, 'GetModelByIndex', 0x4000); q = e.alloc(0x198); e.wi(q + 0x170, c_(e, -1, 0, 100, 360, 400), c_(e, -1, 0, 100, 360, 400)); clset(e, 'PlayerInfo', q)
    e.b(p + 5, c_(e, 0, 200)); e.b(p + 0x99, c_(e, 0, 0, n - 1 & 255, 3 % n, 200)); e.b(en + CUR + 5, c_(e, 0, 200)); e.b(en + CUR + 0x99, c_(e, 0, 200)); e.h(p + 0x9D, c_(e, 0, 7, 7)); e.wi(en, c_(e, 0, 3)); clset(e, 'StudioCheckBBox', B(e, .9)); g = e.alloc(8); e.wi(s + 0x4098, g, g + 4); clset(e, 'GetEntityByIndex', cent(e, 3)); e.f(0x371C8C, c_(e, 0.0, 50.0)); e.f(0x3808F8, c_(e, 0.0, 1.0, 1.0))
    lt = lambda e, a: e.u.mem_write(a[-1], struct.pack('<2i3f', *[e.rs.choice([0, 49, 50, 100]) for _ in range(2)], 1, 1, 1)); clset(e, 'StudioDynamicLight', fn=lt); clset(e, 'StudioEntityLight', fn=lt); e.stub('R_DrawShadowQuad'); clset(e, 'EV_FindModelIndex', 0x8765); e.randomize(s + 0x1060, 12 * 12, -200, 200)
    clset(e, 'EV_PlayerTrace', fn=lambda e, a: e.u.mem_write(a[4], struct.pack('<4i7f', 0, e.rs.choice([0, 0, 0, 1]), 0, 0, e.rs.choice([1.0, .2, .5, .0]), 1, 2, 3, *e.rs.choice([[0, 0, 1.0], [.2, .1, .9], [.8, .1, .3], [3.0, 1.0, 9.0]]))))
    e.virtual(s, 'CStudioModelRenderer', 'StudioCalcAttachments', fn=lambda e, a: e.u.mem_write(en + 0x6D8, struct.pack('<12f', *range(12)))); e.virtual(s, 'CStudioModelRenderer', 'StudioRenderModel', fn=lambda e, a: e.u.mem_write(en + 0x20, b'abcd')); return [s, c_(e, 3, 3, 1, 2, 0, 7, 3), p]
def _cp(e): a, b = e.alloc(0x74C), e.alloc(0x74C); rbytes(e, a, 0x74C); rbytes(e, b, 0x74C); return [a, b]
def _cache(e): cl(e); s = ren(e); e.b(s + 0x410C, B(e, .3)); clset(e, 'EV_FindModelIndex', 77); return [s]
def _pos(e): s, = _cache(e); e.randomize(s + 0x1060, 12 * 12); e.wi(s + 0x40F8, *[c_(e, -1, 0, 3, 9, 200) for i in range(5)]); return [s, e.r.randrange(5), e.alloc(12)]
def _fx(e):
    cl(e); s = ren(e); en = e.ru(s + 0x30); e.wi(en + CUR + 0x2C, c_(e, 0, 14, 15, 16, 16, 17, 18, 18, 18, 19)); clset(e, 'RandomLong', lambda a: e.rs.choice([0, 0, 1]) if a[1] < 9 or e.rs.random() < .7 else 5); e.wi(0x5437C8, B(e, .2)); t = struct.unpack('<d', e.rd(s + 8, 8))[0]; e.f(0x5437BC, t - c_(e, 0, -1, .5, 1.5, 2.5)); m = e.alloc(48); e.randomize(m, 12); return [s, en, m]
def _rd(*n):
    def f(e): e.stub(R + 'StudioDrawPlayer', 1); e.stub('CStudioModelRenderer_StudioDrawModel', 1); e.stub('CStudioModelRenderer_Init'); return list(n)
    return f
def _gi(e): e.stub('CStudioModelRenderer_Init'); a = e.alloc(0xC0); rbytes(e, a, 0xB4); return [c_(e, 0, 1, 1, 2), e.alloc(4), a]
CASES = [case('XGBuffer_Release', _xg, n=20), case('CStudioModelRenderer_dtor', _obj, n=2), case(R + 'ctor', _obj, n=2), case(R + 'ScalarDeletingDtor', lambda e: _obj(e) + [B(e)], n=9), case(R + 'StudioSetupBones', _bones, n=1500), case(R + 'StudioEstimateGait', _gait, n=600), case(R + 'StudioPlayerBlend', _pb), case(R + 'CalculatePitchBlend', _pitch, n=60),
    case(R + 'CalculateYawBlend', _gait, n=400), case(R + 'StudioProcessGait', _gait, n=300), case(R + 'SavePlayerState', _state, n=30), case('ClientGetSequenceInfo', _hdrs), case('StudioFrameAdvance', _adv), case(R + 'SetupClientAnimation', _state), case(R + 'RestorePlayerState', _state, n=30), case(R + 'StudioDrawPlayer', _draw, n=60), case('WeaponHasAttachments', _wha, n=40),
    case(R + '_StudioDrawPlayer', _real, n=1500), case('cl_entity_Copy', _cp, n=9), case('entity_state_Copy', _cp, n=9), case(R + 'CachePlayerBoneIndices', _cache, n=60), case(R + 'GetPlayerBoneWorldPosition', _pos), case(R + 'StudioFxTransform', _fx, n=300), case('R_StudioDrawPlayer', _rd(3, 0x1000), n=2), case('R_StudioDrawModel', _rd(3), n=2), case('HUD_GetStudioModelInterface', _gi, n=20)]
size(a193BF0=0x38)
