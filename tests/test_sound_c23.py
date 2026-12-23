"""tests of soundent.cpp and sound.cpp (agent 3)"""
from c23lib import *
NONE = 0xFFFFFFFF
size(a14FAA0=9, a14FAB0=9, a14FDE0=9, a1506C0=9, a150B40=9, a151CE0=9, a1532C0=9, a153640=118)
def _pk(e, keys, vals):
    k = e.alloc(16); e.wi(k, e.cstr('class'), e.cstr(e.r.choice(keys + ['other'])), e.cstr(e.r.choice(vals)), e.r.choice([0, 7])); return k
def _fac(sz):
    def f(e):
        s = e.ent(); m = e.alloc(sz + 16); e.engine('PvAllocEntPrivateData', m); e.engine('CreateEntity', e.edict(s))
        if B(e): e.wi(e.edict(s) + 0x7C, 0)
        return [e.r.choice([0, e.pev(s)])]
    return f
def pool(e):
    s = e.ent('CSoundEnt'); idx = list(range(64)); e.r.shuffle(idx); n = e.r.randrange(0, 9); act, fr = idx[:n], idx[n:]
    if B(e, .1): fr = []
    for l, f in ((act, 'm_iActiveSound'), (fr, 'm_iFreeSound')):
        e.set(s, 'CSoundEnt', **{f: l[0] if l else NONE})
        for a, b in zip(l, l[1:] + [NONE]): e.wi(s + 0xA4 + 32 * a + 24, b)
    for i in range(64): e.f(s + 0xA4 + 32 * i + 20, e.r.choice([-1.0, now(e), now(e) - 1, now(e) + 1, 0.0]))
    e.set(s, 'CSoundEnt', m_cLastActiveSounds=e.r.randrange(9), m_fShowReport=B(e)); e.wi(0x53811C, s); e.act = act; return s
def _think(e): return [pool(e)]
def _spawn(e): e.stub('CSoundEnt_Initialize'); return [e.ent('CSoundEnt')]
def gone(e):
    if B(e, .1): e.wi(0x53811C, 0)
def _free(e): pool(e); a = e.act or [3]; i = e.r.randrange(len(a)); gone(e); return [a[i], a[i - 1] if i else -1]
def _ins(e): pool(e); gone(e); return [4, pvec(e), 300, 0.5]
def _init(e): s = pool(e); maxcl(e, e.r.choice([1, 6, 32, 64, 65])); e.engine('CVarGetFloat', e.r.choice([0.0, 1.0, 2.0])); return [s]
def _ptr(e): pool(e); gone(e); return [e.r.choice([-1, 0, 5, 63, 64])]
def _saves(e): e.stub('CSave_WriteFields', [e.r.choice([0, 1, 1, 1, 1]) for _ in range(6)]); return [e.ent(), e.alloc(64)]
def _rest(e): e.stub('CRestore_ReadFields', B(e)); e.stub('CBaseEntity_Restore', B(e)); return [e.ent(), e.alloc(64)]
def amb(e):
    client(e, .1); s = e.ent('CAmbientGeneric', spawnflags=e.r.choice([0, 1, 2, 4, 8, 0xC, 0x10, 0x20, 0x30]), message=e.r.choice([0, e.string('')] + [e.string('ambience/a.wav')] * 5 + [e.string('!HG'), e.string('x')]), health=e.r.choice([5.0, 10.0, 11.0, -1.0, 0.0, 3.3]), origin=vec(e))
    e.stub('UTIL_EmitAmbientSound'); r = e.r; f = lambda *a: r.choice([0, 0] + list(a)); st = [r.randrange(1, 900), r.randrange(2000, 6400)]
    p = dict(preset=r.choice([0, 0, r.randrange(1, 28), 28]), pitchrun=r.choice([100, 200, 255, 50, 300]), pitchstart=r.choice([0, 75, 100, -5]), spinup=f(*st), spindown=f(*st), volrun=r.choice([100, 50, 10, 120]), volstart=r.choice([0, 10, 40, -10]), fadein=f(*st), fadeout=f(*st),
             lfotype=r.randrange(5), lforate=r.choice([0, 256, 2560, -2560, 25600]), lfomodpitch=f(20, 100), lfomodvol=f(20, 100), cspinup=f(5, 3, 1), cspincount=r.randrange(7), pitch=r.choice([100, 99, 101, 1, 255, r.randrange(1, 256)]), spinupsav=f(*st), spindownsav=f(*st),
             pitchfrac=r.randrange(65536), vol=r.choice([100, 1, r.randrange(101)]), fadeinsav=f(*st), fadeoutsav=f(*st), volfrac=r.randrange(25600), lfofrac=r.choice([r.randrange(65536), 65500, 100, 0x70000000]), lfomult=r.randrange(256))
    if B(e, .3): p['pitchfrac'] = p['pitch'] * 256 + r.randrange(40)
    e.wi(s + 0x98, *p.values()); e.set(s, 'CAmbientGeneric', m_fActive=B(e), m_fLooping=B(e), m_flAttenuation=0.8); return s
def _amb(e): e.stub('CAmbientGeneric_InitModulationParms'); return [amb(e)]
def _amb0(e): return [amb(e)]
def _use(e): return _amb(e) + [e.ent(), e.ent(), e.r.choice([0, 1, 2, 2, 3, 3, 3, 3]), e.r.choice([0.0, -1.0, 0.5, 1.0, 2.0, .01])]
AK = ['preset', 'pitch', 'pitchstart', 'spinup', 'spindown', 'volstart', 'fadein', 'fadeout', 'lfotype', 'lforate', 'lfomodpitch', 'lfomodvol', 'cspinup']
def _akv(e): return [amb(e), _pk(e, AK, ['0', '-4', '5', '50', '100', '101', '256', '1001', 'abc'])]
def _ekv(e): return [e.ent(), _pk(e, ['radius', 'roomtype'], ['1024', '5', 'x'])]
def _range(e):
    client(e); a = e.ent(origin=vec(e, 300), view_ofs=vec(e, 30)); b = e.ent(origin=vec(e, 300), view_ofs=vec(e, 30)); s = e.ent('CEnvSound'); e.stub('GetClassPtr_CEnvSound', s); e.set(s, 'CEnvSound', m_flRadius=e.r.choice([100.0, 600.0, 2000.0]))
    tr = [e.r.choice([0, 0, 1]), 0, e.r.choice([0, 1]), e.r.choice([0, 1])]; fr = e.r.choice([1.0, 1.0, 1.0, 0.5]); v = vec(e, 300)
    def t(e, p): e.wi(p, *tr); e.f(p + 16, fr, *v)
    e.engine('TraceLine', fn=lambda e, a: t(e, a[4])); e.stub('ClientSide_TraceLine', fn=lambda e, a: t(e, a[2])); return [e.pev(a), e.pev(b), e.r.choice([0, e.alloc(4), e.alloc(4)])]
def _ethink(e):
    w = e.ent(); s = e.ent('CEnvSound'); p = e.player(); e.engine('FindClientInPVS', e.r.choice([0, e.edict(w)] + [e.edict(p)] * 6)); e.engine('EntOffsetOfPEntity', lambda a: 0 if a[0] == e.edict(w) else 0x80)
    e.set(s, 'CEnvSound', m_flRoomtype=e.r.choice([5.0, 23.0])); e.stub('GetClassPtr_CBasePlayer', p); e.set(p, 'CBasePlayer', m_pentSndLast=e.r.choice([0, e.edict(w), e.edict(s), e.edict(s), e.edict(p)]), m_flSndRoomtype=e.r.choice([0.0, 2.0, 2.0]), m_flSndRange=e.r.choice([0.0, 50.0, 100.0, 200.0]))
    e.stub('FEnvSoundInRange', e.r.choice([0, 1, 1]), lambda e, a: e.f(a[2], 100.0)); return [s]
def _one(e): return [e.ent(health=e.r.choice([3.0, 10.0]), spawnflags=B(e))]
def spk(e): s = e.ent('CSpeaker', health=e.r.choice([3.0, 10.0]), message=e.r.choice([0, e.string(''), e.string('!SENT'), e.string('GROUP')]), origin=vec(e), nextthink=e.r.choice([0.0, 5.0, -1.0])); e.set(s, 'CSpeaker', m_preset=e.r.choice([0, 0, e.r.randrange(13)])); return s
def _sthink(e):
    s = spk(e); e.f(0x552B0C, now(e) + e.r.choice([-5, -1, 0, 5])); e.stub('UTIL_EmitAmbientSound'); e.stub('SENTENCEG_PlayRndSz', e.r.choice([-1, 0, 3]))
    if B(e): e.set(e.pev(s), 'entvars_t', message=e.string('!SENT'))
    return [s]
def _sspawn(e): return [spk(e)]
def _suse(e): return [spk(e), 0, 0, e.r.randrange(4), 1.0]
def _skv(e): return [spk(e), _pk(e, ['preset'], ['3', 'x', '-1'])]
# --- sentences
SI, NS, NAMES, GR = 0x552AF8, 0x552AFC, 0x539D20, 0x53FD20
def groups(e):
    e.wi(SI, B(e, .93)); names = ['HG_GREN', 'HG_ALERT', 'BA', 'C1A0_']; e.b(GR, *[0] * 5 * 52)
    for i, s in enumerate(names):
        c = e.r.randrange(1, 12); a = GR + 52 * i; e.w(a, s.encode() + b'\0'); e.wi(a + 16, c); l = list(range(c)); e.r.shuffle(l); k = e.r.choice([0, 0, 1, c]); k = min(k, c); e.b(a + 20, *([255] * k + l[k:] + [0x77] * (32 - c)))
def _lru(e): e.wi(SI, B(e, .9)); return [e.alloc(48), e.r.choice([0, 1, 2, 9, 32, 40])]
def _seq(e): groups(e); return [e.r.randrange(-1, 5), e.alloc(64), e.r.randrange(14), B(e)]
def _pick(e): groups(e); return [e.r.randrange(-1, 4), e.alloc(64)]
def _idx(e): groups(e); return [e.r.choice([0, e.cstr('NONE'), e.cstr('HG_GREN'), e.cstr('BA'), e.cstr('C1A0_'), e.cstr('HG_')])]
def _pw(nm): return lambda e, a: e.u.mem_write(a[1], nm)
def _rndi(e): groups(e); e.stub('USENTENCEG_Pick', e.r.choice([-1, 0, 4]), _pw(b'!HG_1\0')); e.stub('EMIT_SOUND_DYN'); return [e.edict(e.ent()), 2, .5, .8, 0, 95]
def _pseq(e): groups(e); e.stub('SENTENCEG_GetIndex', e.r.choice([-1, 3, 3, 3])); e.stub('USENTENCEG_PickSequential', e.r.choice([-1, 0, 4]), _pw(e.r.choice([b'\0', b'!HG_1\0']))); e.stub('EMIT_SOUND_DYN'); return [e.edict(e.ent()), e.cstr('HG_GREN'), .5, .8, 0, 95, 3, B(e)]
def file(e, lines):
    t = b''.join(l + e.r.choice([b'\n', b'\r\n', b'\n']) for l in lines)
    if B(e): t = t.rstrip(b'\n')
    a = e.alloc(len(t) + 1); e.w(a, t); e.engine('LoadFileForMe', a if B(e, .95) else 0, lambda e, x: e.wi(x[1], len(t)))
def _sinit(e):
    L = [b'// comment', b'', b'   ', b'  SP0 hgrunt/x', b'NOSPACE1', b'1bad a', b'LONGSENTENCENAME12 a/b', b'SINGLE a/b', b'X9 a/b']
    for g in [b'HG_GREN', b'BA_', b'C1A0_', b'HG_GREN'][:e.r.randrange(5)]: L += [g + str(i).encode() + b' hgrunt/clik(p120) x!' for i in range(e.r.randrange(1, 13))]
    L.append(b'A' * 600 + b' x')
    if B(e, .3): e.r.shuffle(L)
    many = e.r.random()
    if many < .06: L = [b'S%dA q' % i for i in range(1540)]
    elif many < .12: L = [b'S%dA0 q' % i for i in range(205)]
    e.wi(SI, B(e, .05)); file(e, L); return []
def _tinit(e):
    L = [b'// c', b'', b' \t', b'm METAL1', b'M  \tMETAL2 ', b'9 X', b'T', b'T ', b'V DUCTTEXTURENAMELONG x', b'w WOOD\t', b'P comp ']
    if B(e): e.r.shuffle(L)
    if B(e, .1): L = [b'M T%d ' % i for i in range(520)]
    e.wi(0x552B00, B(e, .05)); file(e, L); return []
def _look(e):
    n = e.r.randrange(6); e.wi(NS, n)
    for i, s in enumerate(['HG_GREN0', 'HG_GREN1', 'BA_A', 'x', 'y'][:n]): e.w(NAMES + 16 * i, s.encode() + b'\0')
    return [e.cstr(e.r.choice(['!HG_GREN1', '!ba_a', '!none', '!y'])), e.r.choice([0, e.alloc(32), e.alloc(32)])]
def _emit(e): client(e); e.wi(0x5EF7C4, B(e, .1)); e.stub('SENTENCEG_Lookup', e.r.choice([-1, 0, 9]), lambda e, a: e.u.mem_write(a[1], b'!9\0')); return [e.r.choice([0, e.cstr('a.wav'), e.cstr('!HG'), e.cstr('!HG')]), e.edict(e.ent()), 2, .7, .8, 32, 95]
def _suit(e): e.engine('CVarGetFloat', e.r.choice([0.0, .05, .5, 1.0])); e.stub('EMIT_SOUND_DYN'); return [e.edict(e.ent()), e.cstr('!HEV')]
def _suitg(e): e.engine('CVarGetFloat', e.r.choice([0.0, .05, .5, 1.0])); e.stub('SENTENCEG_PlayRndI'); return [e.edict(e.ent()), 7]
def _gets(e):
    t = b''.join(b'x' * e.r.randrange(12) + b'\n' for _ in range(4)); a = e.alloc(80); e.w(a, t); p = e.alloc(4); e.wi(p, e.r.randrange(len(t) + 2)); return [e.r.choice([0] + [a] * 9), len(t), p, e.r.choice([0] + [e.alloc(64)] * 9), e.r.choice([4, 9, 60])]
def _play(e):
    g = rules(e); e.virtual(g, RULES, 'PlayTextureSounds', B(e, .95)); w = e.ent(); o = e.ent(classname=e.r.choice(['func_wall', 'func_breakable'])); e.virtual(o, 'CBaseEntity', 'Classify', e.r.choice([0, 0, 1, 4])); e.virtual(w, 'CBaseEntity', 'Classify', 0)
    if B(e, .3): e.wi(e.edict(o) + 0x7C, 0)
    if B(e, .3): e.wi(e.edict(w) + 0x7C, 0)
    e.engine('PEntityOfEntOffset', e.edict(w)); t = e.alloc(64); e.f(t + 16, e.r.choice([1.0, .5]), *vec(e)); e.wi(t + 0x30, e.r.choice([0, e.edict(o), e.edict(o)])); nm = e.r.choice(['-0METAL', '+0~LAB', '{GRATE', '!WATER', 'WALLTEXTURENAMELONG', ' x']); nm = e.r.choice([0] + [e.cstr(nm)] * 4)
    e.engine('TraceTexture', nm); e.stub('TEXTURETYPE_Find', ord(e.r.choice('CMDVGTSNWYPPPPFZ'))); e.stub('UTIL_EmitAmbientSound'); e.stub('UTIL_Sparks'); return [t, *vec(e), *vec(e), e.r.choice([1, 5])]
A, V, S = 'CAmbientGeneric_', 'CEnvSound_', 'CSpeaker_'
CASES = [case('CSoundEnt_Spawn', _spawn, n=5), case('CSoundEnt_Think', _think), case('CSoundEnt_FreeSound', _free), case('CSoundEnt_IAllocSound', _think, n=60), case('CSoundEnt_InsertSound', _ins), case('CSoundEnt_Initialize', _init, n=40), case('CSoundEnt_SoundPointerForIndex', _ptr, n=40),
    case('GetClassPtr_CSoundEnt', _fac(0x8A4), n=20), case('GetClassPtr_CAmbientGeneric', _fac(0x104), n=20), case('GetClassPtr_CEnvSound', _fac(0x9C), n=20), case('GetClassPtr_CSpeaker', _fac(0x98), n=20),
    case(A + 'Save', _saves, n=40), case(A + 'Restore', _rest, n=20), case(A + 'Spawn', _amb), case(A + 'Restart', _amb), case(A + 'Precache', _amb), case(A + 'RampThink', _amb0, n=2000), case(A + 'InitModulationParms', _amb0, n=500), case(A + 'ToggleUse', _use, n=400), case(A + 'KeyValue', _akv, n=600),
    case(V + 'Save', _saves, n=40), case(V + 'Restore', _rest, n=20), case(V + 'KeyValue', _ekv, n=40), case('FEnvSoundInRange', _range, n=300), case(V + 'Think', _ethink, n=300), case(V + 'Spawn', _one, n=5),
    case('USENTENCEG_InitLRU', _lru, n=40), case('USENTENCEG_PickSequential', _seq), case('USENTENCEG_Pick', _pick), case('SENTENCEG_GetIndex', _idx, n=60), case('SENTENCEG_PlayRndI', _rndi, n=40), case('SENTENCEG_PlaySequentialSz', _pseq, n=60), case('SENTENCEG_Init', _sinit, n=60), case('SENTENCEG_Lookup', _look, n=80),
    case('EMIT_SOUND_DYN', _emit), case('EMIT_SOUND_SUIT', _suit, n=40), case('EMIT_GROUPID_SUIT', _suitg, n=40), case('memfgets_dll', _gets), case('TEXTURETYPE_Init', _tinit, n=60), case('TEXTURETYPE_PlaySound', _play, n=800),
    case(S + 'Save', _saves, n=40), case(S + 'Restore', _rest, n=20), case(S + 'Spawn', _sspawn, n=40), case(S + 'Precache', _one, n=10), case(S + 'SpeakerThink', _sthink, n=300), case(S + 'ToggleUse', _suse, n=60), case(S + 'KeyValue', _skv, n=20)]
# entity factories: the engine finds them by class name
CASES += [case(n, _fac(0x8A4), n=20) for n in ('info_null', 'info_player_deathmatch', 'DelayedUse', 'soundent', 'ambient_generic', 'env_sound', 'speaker')]
def _tfind(e):
    n = e.r.randrange(4); e.wi(0x552B04, n)
    for i, (t, c) in enumerate([('METAL1', 'M'), ('duct', 'V'), ('TWELVELETTER', 'W')][:n]): e.w(0x538120 + 13 * i, t.encode() + b'\0'); e.w(0x539B20 + i, c.encode())
    return [e.cstr(e.r.choice(['metal1', 'METAL', 'DUCT', 'TWELVELETTERS', 'none']))]
CASES += [case('TEXTURETYPE_Find', _tfind, n=80)]
