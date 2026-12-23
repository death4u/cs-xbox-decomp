"""voice chat (src/cl_dll/voice_c2.c, src/dlls/voice_gamemgr_c2.c, src/dlls/vector_c2.c)"""
from ui21lib import *
CH, CS = 0x3855B8, 0x5688
CV = dict(enable=0x37B1F8, maxgain=0x37B16C, avggain=0x37B158, scale=0x37B180, fade=0x37B1A8, profile=0x37B1BC, showch=0x37B1D0, showin=0x37B1E4, over=0x37B250, overfade=0x37B264, dbg=0x37B228)
def cv(e, **kw):
    for k, v in kw.items(): e.f(CV[k] + 12, v)
def base(e):
    libc(e); printf(e); e.stub('Sys_FloatTime', [e.r.uniform(1, 5), e.r.uniform(5, 9), e.r.uniform(10, 12), 13.5, 14.0, 15.25, 17.0])
    e.wu(0x7D6D34, B(e, .8) and e.fn('HudVoiceStatus', 'v', 'ii')); cv(e, maxgain=5.0, avggain=e.r.random(), scale=e.r.choice([1.0, 0.7]), profile=float(B(e)), showin=float(B(e)), showch=float(B(e)))
    e.wu(0x37B132, 0x1F400001, 0x3E800000, 0, 0); e.h(0x37B130, 1, 1); e.wu(0x37B134, 8000, 16000); e.h(0x37B13C, 2, 16)
    for a in (0x5526D8, 0x5526D0, 0x5526C8, 0x5526C0): e.w(a, struct.pack('<d', e.r.uniform(0, 0.01)))
def obj(e, cls, n=8): o = e.alloc(16); e.wu(o, e.vtable(cls, n)); return o
def channels(e):
    for i in range(5):
        c = CH + CS * i; e.wi(c, e.r.choice([-1, -1, 3, 4, 7, -2]), 5, 6, 7, 22050); e.wu(c + 0x5650, B(e, .7) and obj(e, 'IVoiceCodec')); e.b(c + 0x564A, B(e, .3)); e.f(c + 0x564C, e.r.choice([-0.1, 0.0, 0.05, 0.15, 0.3])); e.w(c + 0x5640, struct.pack('<d', e.r.random()))
def objs(e, rec=None):
    r = B(e, .8) and obj(e, 'IVoiceRecord'); c = B(e, .85) and obj(e, 'IVoiceCodec'); m = B(e, .8) and obj(e, 'IMixerControls')
    e.wu(0x5526E8, r, c); e.wu(0x5526BC, m)
    if r: e.virtual(r, 'IVoiceRecord', 'RecordStart', B(e, .7))
    return r, c, m
def files(e, full=False):
    for a in (0x5526F4, 0x552700):
        n = e.r.choice([0, 100, 0xFFFFA]) if full else 0; e.wu(a, B(e) and e.alloc(0x100000 if full else 16), n, e.cstr('file%x' % a))
    e.wu(0x55270C, B(e, .3) and e.alloc(64)); e.wi(0x5526F0, B(e))
def _init(e): base(e); return [CH, 9]
def _reg(e): e.stub('Cvar_RegisterVariable'); return []
def _endall(e): base(e); channels(e); return []
def _deinit(e): base(e); channels(e); objs(e); files(e); e.b(0x5526B9, B(e, .85)); e.stub('WriteWaveFile'); return []
def _ack(e): base(e); e.wi(0x5526E0, B(e)); e.f(0x5526E4, 3.0); return []
def _tweak(e): base(e); objs(e); e.b(0x5526B8, B(e, .7)); e.stub('Voice_GetCompressedData', 77); e.stub('Voice_AddIncomingData'); return []
def _idle(e):
    base(e); channels(e); objs(e); cv(e, enable=float(B(e, .93)), fade=e.r.choice([0.1, 0.0, 0.00025, 0.5]), over=2.0, overfade=0.4, showch=e.r.choice([0.0, 0.5, 1.0, 2.0])); e.wi(0x5526E0, B(e)); e.f(0x5526E4, e.r.choice([0.0, 0.1, 0.15])); e.b(0x552724, B(e))
    e.stub('Voice_UpdateVoiceTweakMode'); e.stub('VoiceSE_StartChannel'); e.stub('VoiceSE_Idle'); e.b(0x5526B9, B(e)); e.stub('WriteWaveFile'); return [e.r.choice([0.05, 0.1, 0.05000000074505806, 0.01])]
def _start(e): base(e); objs(e); files(e); e.stub('Voice_RecordStop'); e.stub('ReadWaveFile', 1, lambda e, a: e.u.mem_write(a[2], struct.pack('<I', 5))); s = e.cstr('f.wav'); return [B(e) * s, B(e) * e.cstr('g.wav'), B(e) * e.cstr('m.wav')]
def _stop(e): base(e); objs(e); files(e); e.stub('WriteWaveFile'); return []
def pcm(e, n, amp=30000): return struct.pack('<%dh' % n, *[e.rs.randrange(-amp, amp) for _ in range(n)])
def _get(e):
    base(e); r, c, m = objs(e); files(e, e.r.random() < 0.6)
    if r: e.virtual(r, 'IVoiceRecord', 'GetRecordedData', lambda a: min(a[2], 60), lambda e, a: e.u.mem_write(a[1], pcm(e, 80)))
    if c: e.virtual(c, 'IVoiceCodec', 'Compress', 33, lambda e, a: e.log[-1][1].append(('b', e.cs(a[1])[:40])))
    if e.ru(0x55270C): n = e.r.choice([100, 40000]); w = e.alloc(n + 64); e.w(w, bytes(e.r.getrandbits(8) for _ in range(n))); e.wu(0x55270C, w, n, e.r.choice([0, 50]))
    e.w(0x527280, struct.pack('<d', e.r.choice([0.9, -3.0, 0.999]))); return [e.alloc(16), e.r.choice([100, 4096, 40000]), B(e)]
def _assign(e): base(e); channels(e); e.b(0x5526B8, B(e, .1)); return [e.r.choice([3, 4, 5, 6])]
def _getch(e): channels(e); return [e.r.choice([3, 4, 5])]
def _ups(e):
    b = e.alloc(16 + 400); e.wu(b, 0, 0, e.r.choice([0, 100, 398]), 400); n = e.r.choice([0, 1, 2, 30, 100]); s = e.alloc(400); e.w(s, struct.pack('<100h', *[e.r.randrange(-32768, 32768) for _ in range(100)]))
    return [s, n, b] + dbl(e.r.choice([0.0, 0.999, e.r.random()])) + dbl(e.r.choice([8000 / 11025.0, 1.0, 0.5, 1.3]))
def dbl(x): return list(struct.unpack('<2I', struct.pack('<d', x)))
def _add(e):
    base(e); channels(e); files(e, B(e)); tw = B(e, .2); e.b(0x5526B8, tw); ch = e.r.choice([-100, 1]) if tw else e.r.randrange(-1, 6); n = e.r.choice([0, 1, 100, 200]); 
    for i in range(5):
        c = e.ru(CH + CS * i + 0x5650); e.wi(CH + CS * i + 0x5654, 128); e.f(CH + CS * i + 0x5658, 5.0, 0.5); e.wi(CH + CS * i + 0x5660, 0, 0, 0); e.f(CH + CS * i + 0x566C, 1.0, 1.0, 1.0); e.wi(CH + CS * i + 0x5678, 128, 0)
        if c: e.virtual(c, 'IVoiceCodec', 'Decompress', n, lambda e, a: e.u.mem_write(a[3], pcm(e, 300)))
    return [ch, e.alloc(16), 55]
def _twst(e): base(e); channels(e); objs(e); e.b(0x5526B8, B(e, .1)); e.stub('Voice_RecordStop'); return []
def _twend(e): base(e); m = obj(e, 'IMixerControls'); objs(e); e.wu(0x5526BC, m); files(e); e.b(0x5526B8, B(e, .8)); e.stub('WriteWaveFile'); return []
def _twset(e): m = obj(e, 'IMixerControls'); e.wu(0x5526BC, m); e.b(0x5526B8, B(e, .85)); return [e.r.randrange(0, 4), e.r.random()]
def _twget(e): m = obj(e, 'IMixerControls'); e.wu(0x5526BC, m); cv(e, scale=0.4); e.b(0x5526B8, B(e, .85)); w = B(e); e.virtual(m, 'IMixerControls', 'GetValue_Float', 1, lambda e, a: w and e.u.mem_write(a[2], struct.pack('<f', 0.25))); return [e.r.randrange(0, 4)]
def _gain(e):
    g = e.alloc(48); n = e.r.choice([0, 5, 128, 200, 400]); bs = e.r.choice([128, 128, 50, 2]); e.wi(g, bs); e.f(g + 4, e.r.choice([5.0, 1.0]), e.r.random()); e.wi(g + 12, e.r.choice([0, 0, 0, 1]), 50, 30); e.f(g + 24, e.r.choice([1.0, 0.5]), 1.0, e.r.uniform(0.5, 5)); e.wi(g + 36, e.r.randrange(64, 640), e.r.choice([0, 1, -1]))
    s = e.alloc(1000); e.w(s, struct.pack('<400h', *[int(e.r.choice([0.02, 1.0]) * e.r.randrange(-32768, 32768)) for _ in range(400)])); return [g, s, n]
def _se(e): cv(e, over=e.r.choice([2.0, 0.5, 4.0]), overfade=e.r.choice([0.4, 1.0])); e.b(0x552724, B(e)); e.f(0x55271C, 1.0, e.r.choice([0.0, 0.4, 1.0, e.r.random(), e.r.random()])); return [e.r.choice([0.01, 0.1, 0.4, 1.5])]
def _sest(e): e.stub('S_StartDynamicSound'); e.wi(0x778A64, 4); e.w(0x527288, b'\x55' * 500); return [e.r.randrange(-1, 6)]
def fs(e, ok=.9):
    f = obj(e, 'IFileSystem', 70); e.wu(0x438C28, f); e.virtual(f, 'IFileSystem', 'Open', B(e, ok) * 0x1234)
    e.virtual(f, 'IFileSystem', 'Read', 4, lambda e, a: e.u.mem_write(a[1], bytes(e.rs.randrange(1, 90) for _ in range(min(a[2], 2))) + b'\0\0' * (a[2] == 4)))
    e.virtual(f, 'IFileSystem', 'Write', 4, lambda e, a: e.log[-1][1].append(('b', bytes(e.u.mem_read(a[1], a[2]))))); e.virtual(f, 'IFileSystem', 'Tell', 555)
def _rd(e): fs(e); f = B(e, .8); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: f and e.alloc(a[0])); return [e.cstr('x.wav'), e.alloc(4), e.alloc(4), e.alloc(4), e.alloc(4), e.alloc(4)]
def _wr(e): fs(e); d = e.alloc(64); e.w(d, b'0123456789' * 5); return [e.cstr('x.wav'), d, e.r.choice([0, 7, 50]), e.r.choice([8, 16, -1]), e.r.choice([1, 2]), 8000]
# CVoiceGameMgr
def _bit(e): a = e.alloc(8); bits(e, a, 2); o = e.alloc(8); e.wu(o, a, e.r.randrange(0, 64)); return [o, B(e) * 5]
def _dbg(e): cv(e, dbg=float(B(e))); return [e.cstr('plain text')]
def mgr(e, n=None): m = e.alloc(0x20); e.wu(m, 0x343220, 0, 71, 72, 0, n if n is not None else e.r.choice([2, 4, 17])); return m
def _del(e): libc(e); m = mgr(e); e.wu(m, 5); return [m, e.r.choice([0, 1, 2, 3])]
def _des(e): m = mgr(e); e.wu(m, 5); return [m]
def _ginit(e): e.engine('CVarGetPointer', ret=lambda a: e.rs.randrange(2)); return [mgr(e), 0x99, e.r.choice([1, 16, 17, 18, 32])]
def masks(e, p=.6): bits(e, 0x561FCC, 1 + 17, p); bits(e, 0x562018, 17, p); bits(e, 0x562060, 17, p); bits(e, 0x5620A4, 1, p)
def _conn(e): masks(e, 1); [e.player() for _ in range(5)]; return [e.edict(e.r.choice(e.ents))]
def _block(e): masks(e, 1); [e.player() for _ in range(5)]; e.engine('IndexOfEdict', ret=lambda a: [e.edict(o) for o in e.ents].index(a[0]) + (e.rs.random() < .95)); return [mgr(e, e.r.choice([2, 4, 5, 17])), B(e, .95) and e.r.choice(e.ents), B(e, .95) and e.r.choice(e.ents)]
def _cmd(e):
    masks(e, 1); cv(e, dbg=1.0); [e.player() for _ in range(5)]; av = [e.cstr(x) for x in ['vban', e.r.choice(['0', '1', 'ff', '12ab', 'zz']), '7']]; e.engine('Cmd_Argc', e.r.choice([1, 2, 2, 3])); e.engine('Cmd_Argv', ret=lambda a: av[a[0]]); return [mgr(e, e.r.choice([4, 17])), e.r.choice(e.ents), e.cstr(e.r.choice(['vban', 'VBAN', 'vmodenable', 'VModEnable', 'other']))]
def _upd(e):
    [e.player() for _ in range(5)]; masks(e, e.r.choice([0, .5, 1])); m = mgr(e, e.r.choice([3, 5, 8]))
    if B(e):
        for i in range(5):
            if B(e): e.wu(0x5620A4, 0); e.wu(0x562060 + 4 * i, 5); e.wu(0x561FD0 + 4 * i, 5); e.wu(0x562018 + 4 * i, 0); e.wu(0x561FCC, 0)
    for o in e.ents: e.virtual(o, 'CBaseEntity', 'IsPlayer', B(e, .9)); e.wi(e.edict(o), int(B(e, .1)))
    if B(e, .3): e.wu(e.edict(e.r.choice(e.ents)) + 0x7C, 0)
    h = obj(e, 'IVoiceGameMgrHelper'); e.wu(m + 0x10, h); e.virtual(h, 'IVoiceGameMgrHelper', 'CanPlayerHearPlayer', lambda a: e.rs.randrange(2)); e.cvar(sv_alltalk=float(B(e, .3))); e.wi(e.globals + 0x90, e.r.choice([4, 5, 32]))
    if e.r.random() < .05: e.wu(G_GLOBALS, 0)
    return [m]
def _v2(e): a = vec(e); b = [x if B(e, .8) else x + 1 for x in a]; p, q = e.alloc(12), e.alloc(12); e.f(p, *a); e.f(q, *b); return [p, q]
_u = SIGS['UpsampleIntoBuffer']; SIGS['UpsampleIntoBuffer'] = (_u[0], _u[1], _u[2], list(_u[3][:3]) + [('s', 'i')] * 4)      # the harness passes a double as two dwords
CASES = [case('UpsampleIntoBuffer', _ups), case('CVoiceChannel_Init', _init, n=10), case('Voice_RegisterCvars', _reg, n=3), case('Voice_EndAllChannels', _endall), case('Voice_Deinit', _deinit), case('Voice_LocalPlayerTalkingAck', _ack, n=20), case('Voice_UpdateVoiceTweakMode', _tweak, n=50), case('Voice_Idle', _idle, n=500), case('Voice_RecordStart', _start), case('Voice_RecordStop', _stop),
    case('Voice_GetCompressedData', _get, n=300), case('Voice_AssignChannel', _assign), case('Voice_GetChannel', _getch), case('Voice_AddIncomingData', _add), case('VoiceTweak_StartVoiceTweakMode', _twst), case('VoiceTweak_EndVoiceTweakMode', _twend), case('VoiceTweak_SetControlFloat', _twset, n=50), case('VoiceTweak_GetControlFloat', _twget, n=100), case('CAutoGain_ProcessSamples', _gain), case('VoiceSE_Idle', _se, n=400), case('VoiceSE_StartChannel', _sest, n=20), case('ReadWaveFile', _rd, n=60), case('WriteWaveFile', _wr, n=60),
    case('CBitVecAccessor_Set', _bit), case('ENTINDEX_short', lambda e: [e.player() for _ in range(3)][:1], n=3), case('VoiceServerDebug', _dbg, n=10), case('CVoiceGameMgr_DeletingDestructor', _del, n=10), case('CVoiceGameMgr_Destruct', _des, n=3), case('CVoiceGameMgr_Init', _ginit, n=40), case('CVoiceGameMgr_ClientConnected', _conn, n=50), case('CVoiceGameMgr_PlayerHasBlockedPlayer', _block), case('CVoiceGameMgr_ClientCommand', _cmd, n=300), case('CVoiceGameMgr_UpdateMasks', _upd, n=400),
    case('Vector_Equal', _v2), case('Vector_NotEqual', _v2), case('Vector_LengthSquared', lambda e: _v2(e)[:1])]
