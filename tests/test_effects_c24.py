"""voice ban list, glass, smoke, debris, the helpers of the weapon events (voice_banmgr_c2.c, glass_c2.c, effects_c2.c, ev_hldm_c2.c)"""
from hud24lib import *
gaps(a1DF1D0=0x57, a1DF230=0x6C, a1F4500=0x40, a1F4540=0x1F, a1F6320=0x14A, a1DE3E0=0x2C3)
clc23.EFX.update({72: 'R_DecalRemoveAll v i', 43: 'R_TracerEffect v vv', 62: 'R_BeamPoints p vvifffffiffff', 57: 'R_BeamEntPoint p ivifffffifff', 40: 'R_Sprite_Trail v ivviifffif'})
SPR = 0x7700
def ev(e, t=None):
    """client engine, particle manager, sprites"""
    t = hud(e, t); cl24(e, t); pman(e); m = e.alloc(0x50); e.wi(m + 0x48, 7); e.sprite = m; clset(e, 'SPR_Load', 55); clset(e, 'GetSpritePointer', m if B(e, .92) else 0); clset(e, 'AngleVectors', fn=lambda e, a: anglevectors(e, *a)); return t
def blk(e, cls, size=0x140):
    """RequestNewMemBlock gives a block whose vtable the constructor sets: InitializeSprite and so on are the real ones"""
    pass
v3 = lambda e, s=300: vec(e, s)
nrm = lambda e: c_(e, [0.0, 0.0, 1.0], [1.0, 0.0, 0.0], [0.0, -1.0, 0.0], vec(e, 1))
# --- voice ban list
def bans(e):
    m = e.alloc(0x1800); e.ids = []
    for i in range(256): e.wi(m + 24 * i + 16, m + 24 * i, m + 24 * i)
    for _ in range(e.r.randrange(6)):
        i = c_(e, bytes(16), bytes(e.r.randrange(256) for _ in range(16)), b'\1' + bytes(15), bytes(15) + b'\1'); h = m + 24 * (sum(i) & 255); a = e.alloc(24); e.w(a, i); p = e.ru(h + 16); e.wu(a + 16, p, h); e.wu(p + 20, a); e.wu(h + 16, a); e.ids.append(i)
    libc(e); return m
def pid(e): a = e.alloc(16); e.w(a, c_(e, *(e.ids or [bytes(16)]), bytes(range(16)), b'\2' * 16)); return a
def files(e, ver=1, n=3):
    e.stub_addr(SNP, 'Q_snprintf', 'i', 'c', [('s', 'p'), ('s', 'i'), ('s', 's')], 9, lambda e, a: (logva(e, a), e.w(a[0], b'cstrike/x\0'))); e.stub_addr(0x22D56D, 'fopen', 'p', 'c', [('s', 's'), ('s', 's')], 0x7770 if B(e, .85) else 0); e.stub_addr(0x22D75E, 'fclose', 'i', 'c', [('s', 'p')]); k = [0]
    def rd(e, a): k[0] += 1; e.w(a[0], struct.pack('<I', ver) if a[2] == 4 else bytes((k[0] * 7 + i) & 255 for i in range(16)))
    e.stub_addr(0x22E0FF, 'fread', 'i', 'c', [('s', 'o'), ('s', 'i'), ('s', 'i'), ('s', 'p')], 1, rd); e.stub_addr(0x22F0F5, 'fseek', 'i', 'c', [('s', 'p'), ('s', 'i'), ('s', 'i')]); return n
def _vinit(e): m = bans(e); n = files(e, c_(e, 1, 1, 1, 2), 0); e.stub_addr(FT, 'ftell', 'i', 'c', [('s', 'p')], c_(e, 4, 20, 52, 19)); return [m, e.cstr('cstrike')]
def _vsave(e): m = bans(e); files(e); e.stub_addr(FW, 'fwrite', 'i', 'c', [('s', 'p'), ('s', 'i'), ('s', 'i'), ('s', 'p')], 1, lambda e, a: e.log[-1][1].append(('b', bytes(e.u.mem_read(a[0], a[2]))))); return [m, e.cstr('cstrike')]
SNP, FT, FW = 0x22CB64, 0x22F2A0, 0x22D6C6
# --- glass
def _cg(e):
    t = ev(e, 100.0); n = [0]; k = c_(e, 99, 99, 99, 2); a = [e.alloc(0x140) for _ in range(20)]; e.virtual(e.pm, 'IParticleMan', 'RequestNewMemBlock', lambda x: (n.__setitem__(0, n[0] + 1), a[n[0] - 1] if n[0] <= min(k, 20) else 0)[1])
    e.wi(LVL, e.cstr(c_(e, 'cs_militia', 'cs_office'))); nm = nrm(e); return [*v3(e), *nm, c_(e, 0.0, 10.0, 35.5, 40.0), c_(e, 0.0, 10.0, 25.0, 40.0), c_(e, 0, 3, 39)]
LVL = 0x55209C
def P(e, size=0x140): t = ev(e, 100.0); p = particle(e, 100.0, size); return p, 100.0
def _gt(e): p, t = P(e); e.f(p + 0x11C, c_(e, 0.0, t - 1, t, t + 1)); return [p, t]
def _gtouch(e): p, t = P(e); e.wi(p + 0x138, c_(e, 0, 1, 1)); return [p, *v3(e), *nrm(e), 3]
def _bg(e):
    ev(e, 100.0); i = c_(e, 0, 7); b = 0x57F0A8 + 6400 * i; n, m = e.r.randrange(1, 12), e.r.randrange(1, 12)
    for h in range(m):
        for w in range(n):
            if B(e, .9): e.wi(b + 160 * w + 4 * h, e.alloc(0x140))
    return [i, e.r.uniform(0, 100), e.r.uniform(0, 100), c_(e, 0, 20, 50), *nrm(e)]
# --- smoke
def dmp(o, *more):
    def f(e):
        p, t = P(e); e.f(p + o, c_(e, 0.0, t - 1, t, t + 1)); e.wi(p + 0x54, c_(e, 0, 7, 8, 9)); e.f(p + 0x2C, c_(e, 0.0, 100.0, 104.9, 105.0, 255.0, 200.0, .05)); e.f(p + 0x38, t + c_(e, 1, 2.9, 3.0, 4.9, 5.1, 10)); e.f(p + 0x34, t - c_(e, 0, .5, 3)); e.f(p + 0x30, c_(e, 0.0, -1.0)); e.f(p + 0x7C, c_(e, 0.0, .4, .01, .005, -.3))
        for a, l in more: e.b(p + a, c_(e, *l))
        if o == 0x48: e.stub('CreateSmokeRings')
        return [p, t]
    return f
def _touch(e): p, t = P(e); e.wi(p + 0x10, c_(e, 0, 0, 0x20)); return [p, *v3(e), 0.0, 0.0, c_(e, 1.0, .5, .51, 0.0, -1.0), 1]
def _wp(e): ev(e); return [*v3(e), *nrm(e), 100.0, 90.0, 80.0, B(e, .4), c_(e, 0, 0, 1, 2, 3)]
def _es(e): ev(e); return [*v3(e), *v3(e, 100), e.r.uniform(75, 145), e.r.uniform(4, 14)]
def _gs(e): ev(e); return [*v3(e), *v3(e, 100), B(e), e.r.uniform(5, 8)]
def _fl(e): ev(e); return [*v3(e), c_(e, 1, 2)]
def _spk(e): ev(e); e.stub_addr(0x22D58D, 'rand', 'i', 'c', [], e.r.getrandbits(15)); return v3(e)
def _spark(e): ev(e); return [*v3(e), *nrm(e), e.cstr('sprites/richo1.spr')]
def minfo(e):
    a = e.alloc(0xEC); r = e.r.uniform; e.w(a, c_(e, b'X', b'C', b'M')); e.w(a + 1, b'sprites/con\0'); e.wi(a + 0x28, 5); e.f(a + 0x2C, c_(e, 0.0, 2.5), 1.0, 200.0, 3.0, 4.0, .5, .7, .3); e.wi(a + 0x4C, 3); e.f(a + 0x5C, r(.5, 2)); e.wi(a + 0x60, 5); e.f(a + 0x64, 200.0, 190.0, 180.0, c_(e, 0.0, 1.5)); e.wi(a + 0x74, 0x20, 0x1000, B(e, .8), B(e), B(e), 1)
    e.f(a + 0x8C, 100.0, 90.0, 80.0); e.w(a + 0x98, c_(e, b'{shot1\0', b'{break2\0')); e.w(a + 0xCC, b'TEX\0'); return a
def _deb(e): ev(e); return [minfo(e) if B(e, .95) else 0, e.cstr(c_(e, '', 'sprites/con1.spr')), *v3(e), *nrm(e), c_(e, 1.0, 1.05, 1.5)]
def _sg(e): ev(e); e.wi(0x552B8C, 0) if B(e, .05) else 0; return [*v3(e), *v3(e, 100), B(e), B(e), B(e)]
def _rings(e): ev(e); e.stub('CreateSmokeGrenadePuff'); return v3(e)
def _mcopy(e): a, b = e.alloc(0xEC), e.alloc(0xEC); rbytes(e, a, 0xEC); rbytes(e, b, 0xEC); e.u.mem_write(a + 0x21, bytes(3)); e.u.mem_write(b + 0x21, bytes(3)); return [a, b]
# --- weapon events
def tr(e, frac=None, ent=0):
    a = e.alloc(0x44); n = nrm(e); e.wi(a, 0, 0, 1, 0); e.f(a + 0x10, e.r.random() if frac is None else frac, *v3(e), *n, 5.0); e.wi(a + 0x30, ent); return a
TEX = ['-0METAL1', '{GLASS', '~LIGHT', ' SPACE', 'CRETE4_A01', '+A!WATER', 'averylongtexturename']
def _pts(e): ev(e); clset(e, 'EV_IndexFromTrace', c_(e, 0, 0, 0, 0, 1, 32, 33, -1)); clset(e, 'EV_TraceTexture', 0); x = e.cstr(c_(e, *TEX)); f = e.clf['EV_TraceTexture'][0]; e.mc.act[f] = e._mk('cl.EV_TraceTexture', 'p', [('s', 'i'), ('s', 'v'), ('s', 'v')], 'c', None, x if B(e, .9) else 0); e.stub('PM_FindTextureType', ord(c_(e, *'CMDVGTSNWPYF'))); clset(e, 'GetMaxClients', 32); vs = e.alloc(24); e.f(vs, *v3(e), *v3(e)); return [tr(e), vs, vs + 12, c_(e, 5, 1, 2)]
def tent(e): ev(e); a = e.alloc(0x790); e.f(a + 0x90, *c_(e, vec(e, 100), vec(e, 3000), [0.0] * 3, [0.0, 0.0, 74.0])); e.b(a + 0x249, c_(e, 74, 75, 200)); e.f(a + 0x262, c_(e, 0.0, 7.0, 7.5), c_(e, 1.0, 9.99, 10.0, 11.0)); e.f(a + 0x305, 1.0, 2.0); e.f(a + 0x10F, 10.0); e.f(a + 0x70C, 50.0); clset(e, 'RandomLong', c_(e, 0, 5)); return a
def pent(e): a = e.alloc(0xD4); e.wi(a + 0x60, c_(e, 4, 4, 3)); e.wi(a + 0x68, c_(e, 0, 5)); e.wi(a + 0x7C, c_(e, 7, 13)); e.wi(a + 0x8C, c_(e, 0, 1)); return a
def _dd(e): ev(e); return [pent(e)]
def _ms(e): ev(e); clset(e, 'EV_FindModelIndex', c_(e, 0, 31, 31, 31, 31, 31)); return [*v3(e), *nrm(e)]
def _gdt(e): ev(e); clset(e, 'RandomLong', c_(e, 0x3FFE, 0x3FFF, e.r.randrange(0x4000), e.r.randrange(0x4000), e.r.randrange(0x4000), 0x7000)); clset(e, 'EV_GetPhysent', pent(e) if B(e, .9) else 0); clset(e, 'GetCvarFloat', c_(e, 0.0, 300.0, 300.0)); return [tr(e), e.cstr(c_(e, '{shot1', '{shot2', '')) if B(e, .9) else 0, ord(c_(e, *'MVLNCDX')), B(e, .85)]
def mats(e, n=3, info=None):
    l = [e.alloc(0x4C) for _ in range(n)]
    for i, m in enumerate(l): e.wi(m, i); e.wi(m + 0x44, l[i + 1] if i + 1 < n else 0, info or minfo(e))
    if B(e, .1) and n: e.wi(l[0] + 0x48, 0)
    e.wi(0x57F098, l[0] if n and B(e, .95) else 0)
def _me(e):
    ev(e, 100.0); mats(e); clset(e, 'EV_IndexFromTrace', c_(e, 0, 0, 0, 0, 1, 32, 33)); clset(e, 'GetMaxClients', 32); clset(e, 'PM_PointContents', c_(e, -1, -1, -3)); clset(e, 'CL_AllocDlight', e.alloc(0x28)); [e.stub(n) for n in ('CreateWallPuff', 'EV_MetalSparks', 'CreateSpark', 'CreateDebris')]; return [tr(e), c_(e, -1, 0, 1, 1, 2, 2, 0, 5), e.r.randrange(17)]
def _dg(e): ev(e); mats(e); clset(e, 'EV_GetPhysent', pent(e) if B(e, .9) else 0); [e.stub(n) for n in ('EV_HLDM_GunshotDecalTrace', 'EV_HLDM_MaterialEffects')]; return [tr(e), c_(e, 0, 1, 2, 9), 3, ord('M')]
def V(e, *l): a = e.alloc(12 * len(l)); [e.f(a + 12 * i, *x) for i, x in enumerate(l)]; return [a + 12 * i for i in range(len(l))]
def _ct(e): ev(e); clset(e, 'GetMaxClients', 32); c = e.alloc(4); e.wi(c, e.r.randrange(5)); return [c_(e, 0, 1, 32, 33), *V(e, v3(e), v3(e), nrm(e), nrm(e)), c_(e, 0, 1, 2, 3), c]
def view(e): e.wi(0x548748, c_(e, 0, 0, 1, 4)); e.wi(0x548744, c_(e, 1, 2)); e.wi(0x563580, cvarp(e, c_(e, 0.0, 2.0))); clset(e, 'EV_IsLocal', c_(e, 0, 1, 7))
def traces(e):
    def pt(e, a): x = tr(e, c_(e, 0.0, e.rs.random(), e.rs.random(), e.rs.random())); e.w(a[4], bytes(e.u.mem_read(x, 0x44)))
    k = [0]; fr = [c_(e, 0.0, .1, .3, .5, .02, .01) for _ in range(40)]; pos = [v3(e) for _ in range(40)]
    def pt(e, a): i = k[0] % 40; k[0] += 1; e.wi(a[4], 0, 0, 1, 0); e.f(a[4] + 0x10, fr[i], *pos[i], 0.0, 0.0, 1.0, 3.0); e.wi(a[4] + 0x30, 0)
    clset(e, 'EV_PlayerTrace', fn=pt)
def _fb(e):
    ev(e); view(e); traces(e); e.stub('Material_FromTrace', c_(e, 0, 5)); e.stub('EV_HLDM_DecalGunshot'); e.stub('EV_HLDM_CheckTracer', B(e)); ty = [ord(c_(e, *'CMGVTPWF')) for _ in range(30)]; j = [0]
    def pts(a): j[0] += 1; return ty[j[0] % 30]
    e.stub('EV_HLDM_PlayTextureSound', pts); rf = [e.r.uniform(-.5, .5) for _ in range(60)]; q = [0]
    def rnd(a): q[0] += 1; return rf[q[0] % 60]
    clset(e, 'RandomFloat', rnd); c = e.alloc(4); f, r, u, s, d = V(e, nrm(e), nrm(e), nrm(e), v3(e), nrm(e)); sp = e.alloc(12); e.f(sp, .02, .03, 0.0); ty_ = e.r.randrange(17); return [c_(e, 1, 2), f, r, u, c_(e, 0, 1, 1, 1, 3), s, d, sp, c_(e, 8192.0, 3000.0), ty_, 2, c, c_(e, 0, 1, 2, 3)]
def evargs(e, **kw):
    a = e.alloc(0x48); e.wi(a, 0, c_(e, 1, 2, 5)); e.f(a + 8, *v3(e), *vec(e, 80), *vec(e, 200)); e.wi(a + 0x2C, B(e)); e.f(a + 0x30, e.r.uniform(-.1, .1), e.r.uniform(-.1, .1)); e.wi(a + 0x38, e.r.randrange(200), e.r.randrange(200), B(e), B(e)); return a
def _corpse(e): ev(e, 100.0); a = e.alloc(0x790); clset(e, 'R_TempModel', a if B(e, .9) else 0); clset(e, 'GetCvarFloat', c_(e, 0.0, 30.0)); n = c_(e, 0, 5, 63, 64); e.wi(0x549670, *([0x1000] * n + [0] * (64 - n))); return [*v3(e), *vec(e, 90), e.cstr('models/player/sas/sas.mdl'), 12.5, 101, 3]
def _cc(e): a = tent(e); clset(e, 'GetCvarFloat', c_(e, 0.0, 30.0)); return [a, .05, c_(e, 5.0, 7.0, 8.0, 50.0)]
CASES = [case('HashPlayerID', lambda e: (bans(e), [pid(e)])[1], n=20), case('CVoiceBanMgr_Destruct', lambda e: [bans(e)], n=4), case('CVoiceBanMgr_AddBannedPlayer', lambda e: [bans(e), pid(e)], n=10), case('CVoiceBanMgr_Init', _vinit, n=30), case('CVoiceBanMgr_Term', lambda e: [bans(e)], n=10), case('CVoiceBanMgr_SaveState', _vsave, n=20), case('CVoiceBanMgr_Construct', lambda e: [e.alloc(0x1800)], n=1), case('CVoiceBanMgr_GetPlayerBan', lambda e: [bans(e), pid(e)], n=60),
    case('CVoiceBanMgr_ForEachBannedPlayer', lambda e: [bans(e), e.fn('cb', 'v', 'p')], n=10), case('Game_HookEvents', lambda e: (cl24(e), [])[1], n=1),
    case('CreateGlass', _cg, n=100), case('CGlassShard_Think', _gt, n=100), case('CGlassShard_Touch', _gtouch, n=20), case('BreakGlass', _bg, n=100),
    case('MaterialInfo_Copy', _mcopy, n=3), case('CWallPuff_Think', dmp(0x118), n=200), case('CreateWallPuff', _wp, n=200), case('CExploSmoke_Think', dmp(0x11C), n=200), case('CreateExploSmoke', _es, n=100), case('CGasSmoke_Think', dmp(0x118, (0x11C, (0, 1))), n=300), case('CreateGasSmoke', _gs, n=100), case('CreateFlare', _fl, n=60), case('CreateExploSpark', _spk, n=100), case('CreateSpark', _spark, n=300),
    case('CDebris_Think', dmp(0x118), n=100), case('CDebris_Touch', _touch, n=60), case('CreateDebris', _deb, n=300), case('CSmokeGrenadePuff_Think', dmp(0x48, (0x124, (0, 1)), (0x125, (0, 1)), (0x126, (0, 0, 1))), n=600), case('CreateSmokeGrenadePuff', _sg, n=200), case('CreateSmokeRings', _rings, n=100),
    case('VectorRotateYaw', lambda e: [V(e, v3(e))[0], c_(e, 0, 90, 37, -20, 200), e.alloc(12)], n=100), case('EV_HLDM_PlayTextureSound', _pts, n=300), case('TempEnt_FadeAndGrow', lambda e: [tent(e)], n=60), case('TempEnt_Rise', lambda e: [tent(e)], n=100), case('TempEnt_SlideAlong', lambda e: [tent(e), tr(e)], n=200), case('EV_HLDM_DamageDecal', _dd, n=30), case('EV_MetalSparks', _ms, n=200), case('EV_HLDM_GunshotDecalTrace', _gdt, n=400),
    case('EV_HLDM_MaterialEffects', _me, n=300), case('EV_HLDM_DecalGunshot', _dg, n=60), case('EV_HLDM_CheckTracer', _ct, n=100), case('EV_HLDM_FireBullets', _fb, n=400), case('EV_SpinGauss', lambda e: (ev(e), [evargs(e)])[1], n=10), case('Corpse_Callback', _cc, n=60), case('Corpse_HitCallback', lambda e: [tent(e), tr(e)], n=20), case('CreateCorpse', _corpse, n=30)]
