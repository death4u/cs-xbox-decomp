from sv21lib import *
def rt(e): D(e, REALTIME, e.r.choice([100.0, 0.0, 5000.5]))
def _delta(e):
    p = 0; syserror(e)
    for s in e.r.sample(['clientdata_t', 'Entity_State_t', 'event_t', 'a'], e.r.randrange(4)): d = e.alloc(16); e.wu(d, p, e.cstr(s), 0, e.r.randrange(1, 99)); p = d
    e.wu(0x551F04, p); return [e.cstr(e.r.choice(['clientdata_t', 'entity_state_t', 'EVENT_t', 'event', 'a', '']))]
def _dl(e): variadic(e, 'Con_Printf'); return []
def _stats(e):
    clients(e, use=0.9); t = e.r.uniform(100, 9000); D(e, REALTIME, t)
    for c in e.cl: e.f(c + C['latency'], e.r.uniform(0, 0.3))
    D(e, SVS + 0x38, t + e.r.choice([-5, 0, 100, 100, 100]), t + e.r.choice([-3, 0, 5])); s = SVS + 0x48
    e.wu(s, e.r.choice([-1, 0, 1, 5, 40]), e.r.randrange(20), e.r.randrange(20)); e.f(s + 12, 1, 2); e.wu(s + 20, e.r.randrange(4), e.r.randrange(4)); e.f(s + 28, e.r.uniform(0, 900), 3)
    e.wu(s + 36, e.r.choice([0, 1, 7])); e.f(s + 40, e.r.uniform(0, 900), 1, e.r.uniform(0, 30), 2); return []
def _realloc(e): heap(e); variadic(e, 'Con_Printf'); e.wu(SV + 0x3BC5C, e.r.choice([0, 1, 5, 800])); e.wu(0x5EF7A8, e.r.choice([0, 0x100]), e.r.choice([0, 0x100])); return []
def _alloc(e): clients(e, 2, e.r.choice([0, 1, 2, 4])); heap(e); e.wu(0x379970, e.r.choice([1, 8, 16])); return []
def estate(e, a, num): e.w(a, bytes(e.r.randrange(256) for _ in range(0xFB))); e.h(a + 10, num); return a
def pool(e, blocks=1, full=False, few=0):
    """the shared entity states"""
    e.pool = []
    for b in range(blocks):
        a = e.alloc(0x10000, 256); e.wu(0x379200 + 4 * b, a); e.pool += [a + 0x100 * i for i in range(256)]
    e.wu(0x3791F8, 256 * blocks); act = 0
    for i, a in enumerate(e.pool):
        r = e.r.choice([1, 1, 2, 3]) if full or e.r.random() < 0.5 else 0
        if full and few and i in few: r = 0
        if r: act += 1; e.wu(a + 0xFC, r); e.h(a + 10, e.r.randrange(1, 300))
    e.wu(0x551F44, act); e.wu(0x551F48, e.r.choice([0, 300])); e.wu(0x551F4C, e.r.randrange(500)); e.wu(0x551F34, e.r.choice([0, 1, 255, 100, 256 * blocks - 1]))
def frame_with(e, f, l): e.wu(f + 0x3FC, len(l)); e.wu(f + 0x420, *l) if l else None
def _clearpe(e):
    pool(e); syserror(e); f = e.alloc(0x828); n = e.r.choice([0, 0, 1, 5, 40]); used = [a for a in e.pool if e.ru(a + 0xFC)]
    frame_with(e, f, [e.r.choice(used + ([e.pool[0]] if B(e, 0.1) else [])) for _ in range(n)]); return [0 if B(e, 0.05) else f]
def _allocpe(e):
    variadic(e, 'Sys_Error'); e.stub('Mem_ZeroMalloc', lambda a: e.alloc(a[0], 256)); k = e.r.choice([4, 8]); e.wu(0x379970, k); mode = e.r.choice(['half', 'full', 'few', 'full']); pool(e, e.r.choice([1, 2]), mode != 'half', e.r.sample(range(256), 3) if mode == 'few' else ())
    clients(e, frames=True); D(e, REALTIME, 5.0)
    keep = e.r.choice([1.0, 1.0, 0.5, 0.0]); i = 0; fr = [e.ru(c + C['frames']) + 0x828 * j for c in e.cl for j in range(k)]
    for f in fr:
        l = [e.r.choice(e.pool) for _ in range(e.r.choice([0, 1, 30]))] if keep < 1 else e.pool[i:i + 100]; i += 100; frame_with(e, f, l)
        if l and B(e, 0.1): e.wu(f + 0x420, 0)
    if mode != 'half' and B(e, 0.1): e.wu(0x551F44, 3)
    fe = [a for a in e.pool if e.ru(a + 0xFC)][:e.r.choice([0, 5, 60])]
    if B(e, 0.05): fe = [fe[0] if fe else e.pool[3]] * 1023
    e.wu(0x6381A0, *fe) if fe else None; e.wu(0x551F30, len(fe)); n = e.r.choice([0, 1, 3, 10, 40]); s = e.alloc(0xFB * n + 4)
    for j in range(n): estate(e, s + 0xFB * j, e.r.randrange(1, 300))
    if not e.ru(0x551F44) : e.wu(0x551F44, 1)
    e.wu(0x551F58, e.r.choice([0, 20])); e.wu(0x551F5C, e.r.choice([0, 20])); f = e.alloc(0x828); return [f, n, s]
def _clearframes(e): heap(e); e.stub('SV_ClearPacketEntities'); e.wu(0x379970, e.r.choice([1, 8, 16])); p = e.alloc(4); e.wu(p, 0 if B(e, 0.1) else e.alloc(0x828 * 16)); return [p]
def info(e, *a):
    prints(e); e.stub('Info_Print'); e.stub('Info_SetValueForStarKey'); args(e, *a); S(e, 0x748420, 'k\\v'); return []
def _serverinfo(e):
    v = e.r.choice([None, 'hostname', '*x', 'mp_x']); a = ['serverinfo', v or 'k', e.r.choice(['3.5', 'abc', ''])][:e.r.choice([3, 3, 3, 3, 1, 2])]; info(e, *a)
    cv = e.alloc(20); e.wu(cv, 0, e.cstr('old')); e.stub('Cvar_FindVar', e.r.choice([0, cv])); e.stub('Z_Free'); e.stub('CopyString', lambda a: a[0]); return []
def _localinfo(e): return info(e, *['localinfo', e.r.choice(['k', '*k', '']), 'v'][:e.r.choice([3, 3, 3, 1, 2])])
def _user(e): prints(e); e.stub('Info_Print'); clients(e, 5, use=0.95); e.wu(SV, B(e, 0.9)); args(e, *['user', e.r.choice(['Bob', 'alice', '11', '13', 'Player 3', 'bob', ''])][:e.r.choice([2, 2, 2, 2, 1])]); return []
def _users(e): prints(e); clients(e); e.wu(SV, B(e, 0.9)); e.stub('SV_GetClientIDString', e.cstr('ID')); return []
def _count(e): clients(e); return [e.alloc(4)]
def _models(e):
    n = e.r.choice([0, 1, 5, 512])
    for i in range(n): e.wu(SV + 0x30150 + 4 * i, e.late('m%d' % e.r.randrange(3), e.r.choice(['maps/a.bsp', 'models/player.mdl', 'Models/PLAYER.mdl', 'x'])))
    return []
def _particle(e): sizebuf(e, SV + 0x3BC70, 4000, SV + 0x3BC70 + 20, e.r.choice([0, 7, 3984, 3985, 3999])); a = e.alloc(12); b = e.alloc(12); e.f(a, *[e.r.uniform(-4000, 4000) for _ in range(3)]); e.f(b, *[e.r.choice([e.r.uniform(-10, 10), 8.0, -8.0, 7.95]) for _ in range(3)]); return [a, b, e.r.randrange(256), e.r.randrange(256)]
def ent1(e): clients(e, 3); edicts(e, 8); x = e.r.choice(e.ed); v = x + 0x80; e.f(v + 8, *[e.r.uniform(-900, 900) for _ in range(3)]); e.f(v + 0xDC, *[e.r.uniform(-90, 0) for _ in range(3)]); e.f(v + 0xE8, *[e.r.uniform(0, 90) for _ in range(3)]); return x
def _startsound(e):
    x = ent1(e); e.wu(SV, B(e)); e.wu(0x778A5C, e.r.choice([1, 8])); e.wu(SVS + 8, e.r.choice([1, 3])); e.stub('SV_BuildSoundMsg', B(e, 0.9)); e.stub('SV_Multicast'); variadicless = 0
    return [e.r.choice([0, 1, 2]), x, e.r.choice([0, 1, 6, 5]), e.cstr('a.wav'), 255, 0.8, e.r.choice([0, 32, 16, 33]), 100]
def _buildsound(e):
    x = ent1(e); prints(e); variadic(e, 'Sys_Error'); e.stub('SV_LookupSoundIndex', e.r.choice([0, 3, 4, 300])); e.wu(SV + 0x32350 + 12, e.cstr('s')); e.wu(SV + 0x32350 + 1200, e.cstr('t')); b = newbuf(e); o = e.alloc(12); e.f(o, *[e.r.choice([0.0, e.r.uniform(-3000, 3000)]) for _ in range(3)])
    if B(e, 0.05): x = e.ed[0] + 0x318 * 9
    return [x, e.r.choice([0, 1, 7, 8, -1, 6, 3]), 0 if B(e, 0.05) else e.cstr(e.r.choice(['!12', '!1535', '!1536', '!1700', '#5', '#200', 'x.wav', 'y.wav', ''])), e.r.choice([255, 255, 0, 100, 256, -1]), e.r.choice([1.0, 0.8, 4.0, 4.5, 0.0, -0.1]), e.r.choice([0, 32, 64]), e.r.choice([100, 100, 95, 256, 0, 255, -1]), o, b]
def _hash(e): return [e.cstr(e.r.choice(['', 'Weapons/AK47.wav', 'x', 'player/pl_step1.wav'])), e.r.choice([1023, 7])]
NAMES = ['', 'a.wav', 'B.wav', 'weapons/ak47.wav', 'c/d.wav', 'e']
def sounds(e, n):
    for i in range(n): e.wu(SV + 0x32350 + 4 * i, e.cstr(NAMES[i] if i < 6 else 'snd%d.wav' % i))
def _lookup(e):
    m = e.r.choice(['load', 'load', 'build', 'built', 'built', 'chain']); n = e.r.choice([1, 4, 6, 20]) if m != 'load' or B(e, 0.8) else 512; sounds(e, n); e.wu(SV + 0x3BC6C, 1 if m == 'load' else 2); e.wu(SV + 0x33350, m in ('built', 'chain'))
    s = e.r.choice(NAMES + ['snd7.wav', 'SND9.WAV', 'none.wav', 'WEAPONS/ak47.wav', 'snd19.wav']); h = 0
    if m == 'built':
        for i in range(n):
            h = 0
            for ch in (NAMES[i] if i < 6 else 'snd%d.wav' % i).lower(): h = (ord(ch) + h * 2) & 0xFFFFFFFF
            h %= 1023
            while e.rd(SV + 0x32B50 + 2 * h, 2) != b'\0\0': h = (h + 1) % 1023
            e.h(SV + 0x32B50 + 2 * h, i)
    elif m == 'chain': e.h(SV + 0x32B50, *([e.r.randrange(1, 5)] * 1023)); sounds(e, 6)
    e.stub('SV_BuildHashedSoundLookupTable', 0) if m == 'build' and B(e) else None; return [e.cstr(s)]
def _buildhash(e): sounds(e, e.r.choice([0, 1, 6, 40, 512])); e.w(SV + 0x32B50, bytes(e.r.randrange(256) for _ in range(300))); return []
def _addhash(e):
    syserror(e); s = e.cstr(e.r.choice(NAMES + ['~~~~~~~~~'])); k = e.r.choice([0, 0.5, 0.99])
    e.h(SV + 0x32B50, *[int(e.r.random() < k) for _ in range(1023)]); return [s, e.r.randrange(1, 512)]
def world(e):
    m = e.alloc(0x188); l = e.alloc(0x3C * 40); e.wu(m + 0x88, 40, l); e.wu(SV + 0x130, m); e.leafs = l; return m
def _valid(e):
    ent1(e); world(e); variadic(e, 'Con_Printf'); e.wu(SV, B(e)); e.wu(0x778A5C, e.r.choice([1, 8, 8])); e.wu(SVS + 8, e.r.choice([1, 3, 3])); v = e.alloc(16); e.w(v, bytes(e.r.randrange(256) for _ in range(16)))
    e.stub('CM_LeafPVS', e.r.choice([v, v, v, 0])); e.stub('CM_LeafPAS', e.r.choice([v, v, 0])); e.stub('SV_PointLeafnum', e.r.randrange(1, 40)); c = e.r.choice(e.cl); e.wu(c + C['proxy'], B(e, 0.1)); return [c, e.r.randrange(40), e.r.choice([1, 2, 4, 2, 4, 0x82, 0x84, 0x81, 0, 3])]
def _multicast(e):
    ent1(e); world(e); e.stub('Mod_PointInLeaf', 0 if B(e, 0.1) else e.leafs + 0x3C * e.r.randrange(40)); e.stub('SV_ValidClientMulticast', lambda a: e.rs.randrange(4)); sizebuf(e, SV + 0x3DBD8, 1024, SV + 0x3DBD8 + 20 + e.r.choice([0, 1]), e.r.choice([0, 1, 4, 5, 64]))
    e.w(SV + 0x3DBD8 + 20, bytes(e.r.randrange(256) for _ in range(70))); e.wu(0x551ECC, e.r.choice([0, 1, 2]))
    for x in e.ed: e.wu(x + 0x2C0, e.r.choice([0, 0, 1, 2, 3]))
    for c in e.cl:
        if B(e, 0.2): e.wu(c + C['datagram'] + 12, 40); e.wu(c + C['netchan'] + NC['message'] + 12, 69)
    if B(e, 0.2): e.wu(HOSTCL, 0)
    o = e.alloc(12); return [0 if B(e, 0.1) else e.r.choice(e.ed), o, e.r.choice([1, 2, 4, 0x82, 0x84, 0x81]), B(e)]
CASES = [case('SV_LookupDelta', _delta), case('SV_PrintSecurityDownload', _dl, n=2), case('SV_GatherStatistics', _stats, n=300), case('SV_ReallocateDynamicData', _realloc), case('SV_AllocClientFrames', _alloc, n=30),
    case('SV_ClearPacketEntities', _clearpe, n=100), case('SV_AllocPacketEntities', _allocpe, n=100), case('SV_ClearFrames', _clearframes, n=60), case('SV_Serverinfo_f', _serverinfo), case('SV_Localinfo_f', _localinfo, n=60),
    case('SV_User_f', _user), case('SV_Users_f', _users), case('SV_CountPlayers', _count), case('SV_CountProxies', _count), case('SV_FindModelNumbers', _models, n=60), case('SV_StartParticle', _particle), case('SV_StartSound', _startsound),
    case('SV_BuildSoundMsg', _buildsound, n=600), case('SV_HashString', _hash, n=20), case('SV_LookupSoundIndex', _lookup), case('SV_BuildHashedSoundLookupTable', _buildhash, n=20), case('SV_AddSampleToHashedLookupTable', _addhash, n=60),
    case('SV_ValidClientMulticast', _valid, n=300), case('SV_Multicast', _multicast, n=300)]
