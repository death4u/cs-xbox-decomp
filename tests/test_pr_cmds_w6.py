from w6env import *
import struct
F = f2i
V = MISC
def _makevectors(r, u):
    return [vec(r, u, V, -720, 720)]
def _setorigin(r, u):
    edicts(r, u); Stubs(u).add(0x0B79C0, ['esi', 's0'])
    return [ed(r.randrange(NED)), vec(r, u, V)]
def _minmax(r, u):
    edicts(r, u); Stubs(u).add(0x0B79C0, ['esi', 's0']).add(0x05BD30, ['s0$'])
    mn = [r.uniform(-100, 100) for _ in range(3)]; mx = [x + (r.uniform(0, 50) if r.random() < 0.9 else -1) for x in mn]
    if r.random() < 0.1: mx[1] = mn[1]
    wr(u, V, '6f', *mn, *mx)
    return [ed(r.randrange(NED)), V, V + 12]
def _setmodel(r, u):
    edicts(r, u); s = Strs(u)
    st = Stubs(u).add(0x0B79C0, ['esi', 's0']).add(0x05BD30, ['s0$'])
    names = ['', 'models/player.mdl', 'models/w_ak47.mdl', '*1', '*2', 'sprites/x.spr']
    if r.random() < 0.1: names = []
    precache(r, u, s, G_MODEL_PRECACHE, names)
    for i in range(len(names)):
        if r.random() < 0.3: wr(u, G_MODELS + 4 * i, 'I', 0)
        else:
            mn = [r.uniform(-50, 0) for _ in range(3)]
            wr(u, G_MODELS + 4 * i, 'I', model(u, i, r.randrange(4), mn, [x + r.uniform(0, 80) for x in mn]))
    wr(u, G_PRSTRINGS, 'I', STR - 0x1000)
    m = r.choice(names + ['models/none.mdl']) if names else 'x'
    if r.random() < 0.3: m = m.upper()
    return [ed(r.randrange(NED)), s.add(m)]
def _modelindex(r, u):
    s = Strs(u); Stubs(u).add(0x09EB30, ['edi$'], eax=r.randrange(100))
    return [s.add('models/x%d.mdl' % r.randrange(10))]
def _modelframes(r, u):
    for i in range(8):
        t = r.randrange(5)
        if t == 4: wr(u, G_MODELS + 4 * i, 'I', 0); continue
        wr(u, MISC + 0x10 * i, '4i', 0, 0, 0, r.randrange(-2, 20))
        wr(u, G_MODELS + 4 * i, 'I', model(u, i, t, data=MISC + 0x10 * i))
    Stubs(u).add(0x08B9E0, ['eax'], eax=r.randrange(-2, 10))
    return [r.choice([-1, 0, 1, 2, 3, 4, 5, 6, 7, 512, 600])]
def _serverprint(r, u):
    s = Strs(u); Stubs(u).add(0x040790, ['s0$', 's1$'])
    return [s.add('hello %d\n' % r.randrange(100))]
def _clientprintf(r, u):
    edicts(r, u); clients(r, u); s = Strs(u)
    Stubs(u).add(0x040790, ['s0$'])
    return [ed(r.randrange(0, 7)), r.choice([0, 1, 2, 3, -1]), s.add('message %d' % r.randrange(1000))]
CL_OUT = [(cl(i) + 0x7C, 0x14, 'bytes') for i in range(NCL)] + bufs_out(0x800) + [logout(4)]
def _vectoyaw(r, u):
    k = r.random()
    v = [0.0, 0.0, r.uniform(-1, 1)] if k < 0.1 else [r.uniform(-100, 100), 0.0, 0] if k < 0.2 else [r.uniform(-100, 100) for _ in range(3)]
    wr(u, V, '3f', *v); ftramp(u, 0x076A50, 'PF_vectoyaw_I'); return [V]
def _vectoangles(r, u):
    k = r.random()
    v = [0.0, 0.0, r.uniform(-1, 1)] if k < 0.1 else [r.uniform(-100, 100) for _ in range(3)]
    wr(u, V, '3f', *v); return [V, V + 12]
def _particle(r, u):
    Stubs(u).add(0x095BE0, ['eax*12', 'edi*12', 's0', 's1'])
    return [vec(r, u, V), vec(r, u, V + 12), F(r.uniform(0, 255)), F(r.uniform(0, 300))]
def _ambient(r, u):
    edicts(r, u); s = Strs(u)
    Stubs(u).add(0x040790, ['s0$', 's1$'])
    names = ['weapons/ak47-1.wav', 'ambience/wind.wav', 'items/gunpickup2.wav']
    if r.random() < 0.1: names = []
    precache(r, u, s, G_SOUND_PRECACHE, names)
    sizebuf(u, G_DATAGRAM, BUF, 0x100, r.randrange(4)); sizebuf(u, G_SIGNON, BUF + 0x200, 0x100, r.randrange(4))
    k = r.random()
    samp = '!%d' % r.choice([0, 5, 1535, 1536, 2000]) if k < 0.3 else r.choice(names + ['x.wav']) if names else 'y.wav'
    if r.random() < 0.2: samp = samp.upper()
    return [ed(r.randrange(NED)), vec(r, u, V, -4000, 4000), s.add(samp), F(r.uniform(0, 1)), F(r.uniform(0, 4)),
            r.choice([0, 0x100, 0x2, 0x102]), r.randrange(256)]
AMB_OUT = [(G_DATAGRAM, 0x14, 'bytes'), (G_SIGNON, 0x14, 'bytes'), (BUF, 0x300, 'bytes'), logout(4)]
def _sound(r, u):
    edicts(r, u); s = Strs(u)
    Stubs(u).add(0x095CF0, ['s0', 'esi', 'eax', 's1$', 's2', 's3', 'ebx', 'ecx'])
    return [ed(r.randrange(NED)), r.randrange(8), s.add('w%d.wav' % r.randrange(9)), F(r.uniform(0, 1)), F(r.uniform(0, 4)),
            r.randrange(512), r.randrange(256)]
TR = MISC + 0x100
def _rtrace(r, u, a):
    wr(u, a, '4i', *[r.choice([0, 1]) for _ in range(4)]); wr(u, a + 0x10, '8f', *[r.uniform(-500, 500) for _ in range(8)])
    wr(u, a + 0x30, 'Ii', r.choice([0, ed(3), ed(5)]), r.randrange(8))
def _setglobaltrace(r, u):
    edicts(r, u, rnd=False); _rtrace(r, u, TR); return [TR]
GT_OUT = [(GV + 0x4C, 0x3C, 'bytes')]
def sv_move_stub(r, u, regs_log=True):
    seed = r.randrange(1 << 30)
    def fn(uc, regs, esp):
        import random
        hp = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        _rtrace(random.Random(seed), uc, hp); return hp
    Stubs(u).add(0x0B8EF0, ['s1*12', 's2*12', 's3*12', 'edx*12', 's4', 's5', 's6'], fn=fn)
def _traceline_shared(r, u):
    edicts(r, u, rnd=False); sv_move_stub(r, u)
    return [vec(r, u, V), vec(r, u, V + 12), r.randrange(3), ed(r.randrange(NED))]
def _traceline(r, u):
    edicts(r, u, rnd=False); sv_move_stub(r, u)
    return [vec(r, u, V), vec(r, u, V + 12), r.randrange(3), r.choice([0, ed(r.randrange(NED))]), MISC + 0x200]
TL_OUT = GT_OUT + [(MISC + 0x200, 0x38, 'bytes'), logout(2)]
def _tracehull(r, u):
    edicts(r, u, rnd=False); sv_move_stub(r, u)
    return [vec(r, u, V), vec(r, u, V + 12), r.randrange(3), r.choice([-1, 0, 1, 2, 3, 4]), ed(r.randrange(NED)), MISC + 0x200]
def _tracemodel(r, u):
    edicts(r, u); seed = r.randrange(1 << 30)
    for i in range(4): wr(u, G_MODELS + 4 * i, 'I', 0 if i == 3 else model(u, i, r.choice([0, 0, 1, 3])))
    e = ed(r.randrange(NED)); wr(u, e + 0x134, 'i', r.randrange(4))
    def fn(uc, regs, esp):
        import random
        _rtrace(random.Random(seed), uc, regs['ebx'])
        uc.mem_write(MISC + 0x300, bytes(uc.mem_read(e + 0x188, 8)))   # movetype, solid during the call
    Stubs(u).add(0x0B8240, ['s0', 's1*12', 's2*12', 'edx*12', 's3*12'], fn=fn)
    return [vec(r, u, V), vec(r, u, V + 12), r.choice([-1, 0, 1, 2, 3, 4]), e, MISC + 0x200]
CASES = [
    dict(orig=0x076690, new='PF_makevectors_I', args=_makevectors, out=[(GV + 0x28, 36, 'f32')], n=200),
    dict(orig=0x0766C0, new='PF_setorigin_I', args=_setorigin, out=edict_out(0, NED) + [logout(2)], n=30),
    dict(orig=0x0766F0, new='SetMinMaxSize', args=_minmax, orig_regs={'eax': 0, 'edi': 2}, out=edict_out(0, NED) + [logout(5)], n=100),
    dict(orig=0x0767D0, new='PF_setsize_I', args=_minmax, out=edict_out(0, NED) + [logout(5)], n=50),
    dict(orig=0x0767F0, new='PF_setmodel_I', args=_setmodel, out=edict_out(0, NED) + [logout(5)], n=200),
    dict(orig=0x0768F0, new='PF_modelindex', args=_modelindex, out=[logout(2)], ret='eax', n=20),
    dict(orig=0x076900, new='ModelFrames', args=_modelframes, out=[logout(2)], ret='eax', n=200),
    dict(orig=0x076950, new='ServerPrint', args=_serverprint, out=[logout(2)], n=10),
    dict(orig=0x076970, new='ClientPrintf', args=_clientprintf, out=CL_OUT, n=200),
    dict(orig=FT_O, new='w3_ftramp', args=_vectoyaw, out=[(OUTF, 4, 'bytes')], n=300),
    dict(orig=0x076AB0, new='PF_vectoangles_I', args=_vectoangles, out=[(V + 12, 12, 'bytes')], n=200),
    dict(orig=0x076AC0, new='PF_particle_I', args=_particle, out=[logout(2)], n=100),
    dict(orig=0x076AF0, new='PF_ambientsound_I', args=_ambient, out=AMB_OUT, n=300),
    dict(orig=0x076CA0, new='PF_sound_I', args=_sound, out=[logout(2)], n=100),
    dict(orig=0x077530, new='SV_SetGlobalTrace', args=_setglobaltrace, orig_regs={'eax': 0}, out=GT_OUT, n=100),
    dict(orig=0x076D90, new='PF_traceline_Shared', args=_traceline_shared, orig_regs={'edx': 0, 'ecx': 2, 'eax': 3}, out=TL_OUT[:1] + [(GV + 0x88, 4, 'bytes'), logout(2)], n=100),
    dict(orig=0x076DE0, new='PF_traceline_DLL', args=_traceline, out=TL_OUT, n=100),
    dict(orig=0x076EA0, new='TraceHull', args=_tracehull, out=TL_OUT[1:], n=100),
    dict(orig=0x076F80, new='TraceModel', args=_tracemodel, out=TL_OUT[1:] + edict_out(0, NED) + [(MISC + 0x300, 8, 'bytes')], n=100),
]
def _surfaceatpoint(r, u):
    m = model(u, 0, 0); nodes, _ = bsp(r, u, m)
    return [m, nodes + 0x34 * r.randrange(3), vec(r, u, V, -300, 300), vec(r, u, V + 12, -300, 300)]
def _tracetexture(r, u):
    edicts(r, u, rnd=False); m = model(u, 0, r.choice([0, 0, 0, 1])); bsp(r, u, m)
    wr(u, 0x5EF8F0, 'I', r.choice([0, m, m]))
    for i in range(3): wr(u, G_MODELS + 4 * i, 'I', [m, 0, model(u, 2, 3)][i])
    e = r.choice([0, ed(1), ed(2), ed(3)])
    if e:
        wr(u, e + 0x134, 'i', r.choice([0, 0, 0, 1, 2]))
        wr(u, e + 0x80 + 0x50, '3f', *([0.0] * 3 if r.random() < 0.4 else [r.uniform(-180, 180) for _ in range(3)]))
    off = [r.uniform(-50, 50) for _ in range(3)]; hull = MISC + 0x400; wr(u, hull + 8, 'i', r.randrange(4))
    def fn(uc, regs, esp):
        uc.mem_write(regs['esi'], struct.pack('<3f', *off)); return hull
    Stubs(u).add(0x0B7380, ['ebx', 's0*12', 's1*12'], fn=fn)
    return [e, vec(r, u, V, -300, 300), vec(r, u, V + 12, -300, 300)]
CASES += [
    dict(orig=0x0770C0, new='SurfaceAtPoint', args=_surfaceatpoint, ret='eax', n=1000),
    dict(orig=0x0772E0, new='PF_TraceTexture', args=_tracetexture, ret='eax', out=[logout(2)], n=1000),
]
def _tracetoss(r, u):
    edicts(r, u, rnd=False); seed = r.randrange(1 << 30)
    def fn(uc, regs, esp):
        import random
        hp = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; _rtrace(random.Random(seed), uc, hp); return hp
    Stubs(u).add(0x0A6700, ['ecx', 'ebx'], fn=fn)
    return [ed(r.randrange(NED)), r.choice([0, ed(2)]), MISC + 0x200]
def _monsterhull(r, u):
    edicts(r, u); seed = r.randrange(1 << 30); k = r.random()
    def fn(uc, regs, esp):
        import random
        hp = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; rr = random.Random(seed); _rtrace(rr, uc, hp)
        if k < 0.5: wr(uc, hp, 'i', 0)
        if k < 0.3: wr(uc, hp + 0x10, 'f', 1.0)
        return hp
    Stubs(u).add(0x0B8EF0, ['s1*12', 's2*12', 's3*12', 'edx*12', 's4', 's5', 's6'], fn=fn)
    return [ed(r.randrange(NED)), vec(r, u, V), vec(r, u, V + 12), r.randrange(3), ed(r.randrange(NED)), r.choice([0, MISC + 0x200])]
WM = MODELS + 0x1000; LEAFS = MISC + 0x1000; PVS = MISC + 0x800
def _world(r, u):
    u.mem_write(WM, b'\0' * 0x200); wr(u, 0x5EF8F0, 'I', WM); wr(u, WM + 0x88, 'iI', r.randrange(0, 600), LEAFS)
    u.mem_write(PVS, bytes(r.randrange(256) for _ in range(0x60)))
    u.mem_write(0x6A8FE0, bytes(r.randrange(256) for _ in range(0x60)))
def _clients_ed(r, u, nmax):
    edicts(r, u)
    for i in range(1, nmax + 2):
        wr(u, ed(i), 'i', 1 if r.random() < 0.15 else 0); wr(u, ed(i) + 0x7C, 'I', 0 if r.random() < 0.15 else 0x1234)
        wr(u, ed(i) + 0x224, 'I', r.choice([0, 0, 0x80, 0x8]))
        vec(r, u, ed(i) + 0x88); vec(r, u, ed(i) + 0x1F4, -50, 50)
def _leafstubs(r, u):
    Stubs(u).add(0x048DB0, ['esi*12', 'edi'], eax=LEAFS + 0x3C * r.randrange(0, 700)).add(0x03CF30, ['eax', 'edx'], eax=PVS)
def _newcheck(r, u):
    n = r.randrange(1, 9); wr(u, G_MAXCLIENTS, 'i', n); _clients_ed(r, u, n); _world(r, u); _leafstubs(r, u)
    return [r.randrange(-1, n + 3)]
def _checkclient(r, u):
    n = r.randrange(1, 9); wr(u, G_MAXCLIENTS, 'i', n); _clients_ed(r, u, n); _world(r, u); _leafstubs(r, u)
    wr(u, 0x5EF7D0, 'd', r.uniform(0, 100)); wr(u, 0x5EF7E8, 'd', r.uniform(0, 100) if r.random() < 0.5 else 1e9)
    wr(u, 0x5EF7E0, 'i', r.randrange(0, n + 1)); wr(u, 0x6A93E0, 'ii', 7, 9); wr(u, 0x6A8FC4, 'i', 11)
    return [ed(r.randrange(NED))]
CHK_OUT = [(0x6A8FE0, 0x60, 'bytes'), (0x5EF7E0, 16, 'bytes'), (0x6A93E0, 4, 'bytes'), (0x6A8FC4, 4, 'bytes'), logout(3)]
CASES += [
    dict(orig=0x0775D0, new='PF_TraceToss_DLL', args=_tracetoss, out=TL_OUT, n=100),
    dict(orig=0x0776B0, new='TraceMonsterHull', args=_monsterhull, ret='eax', out=TL_OUT[1:], n=200),
    dict(orig=0x0777A0, new='PF_newcheckclient', args=_newcheck, orig_regs={'ecx': 0}, ret='eax', out=CHK_OUT, n=300),
    dict(orig=0x0778D0, new='PF_checkclient_I', args=_checkclient, ret='eax', out=CHK_OUT, n=300),
]
from w3lib import fake
def _pvstree(r, u, nn=24):
    """world model nodes (bsp()) with visframes, leaves with contents/visframe/parent"""
    wm = model(u, 5, 0); nodes, _ = bsp(r, u, wm, nn)
    vf = r.randrange(1, 100); wr(u, 0x6E7AEC, 'i', vf)
    for i in range(nn):
        wr(u, nodes + 0x34 * i + 4, 'i', vf if r.random() < 0.8 else vf - 1)
        wr(u, BSP + 0x1000 + 0x14 * i + 0x10, 'B', r.choice([0, 1, 2, 3, 3]))
    for i in range(8):   # leaves replace some children
        lf = BSP + 0x6000 + 0x3C * i
        wr(u, lf, 'ii', r.choice([-1, -2, -3]), vf if r.random() < 0.8 else 0)
    for i in range(nn):
        for c in range(2):
            if r.random() < 0.3: wr(u, nodes + 0x34 * i + 0x28 + 4 * c, 'I', BSP + 0x6000 + 0x3C * r.randrange(8))
    return wm, nodes
def _pvsnode(r, u):
    wm, nodes = _pvstree(r, u)
    mn = [r.uniform(-300, 250) for _ in range(3)]; wr(u, V, '6f', *mn, *[x + r.uniform(0, 100) for x in mn])
    return [nodes, V, V + 12]
def _pvsmark(r, u):
    nl = r.randrange(0, 40); wm = model(u, 5, 0); wr(u, wm + 0x88, 'iI', nl, LEAFS)
    wr(u, 0x6E7AEC, 'i', 5)
    for i in range(nl + 1):
        p = r.choice([0, 0, LEAFS + 0x3C * (nl + 1 + r.randrange(10))])
        wr(u, LEAFS + 0x3C * i, 'ii', -1, r.choice([0, 5, 6]) ); wr(u, LEAFS + 0x3C * i + 0x20, 'I', p)
    for i in range(10): wr(u, LEAFS + 0x3C * (nl + 1 + i), 'ii', 0, r.choice([0, 6])); wr(u, LEAFS + 0x3C * (nl + 1 + i) + 0x20, 'I', 0)
    u.mem_write(PVS, bytes(r.randrange(256) for _ in range(8)))
    return [wm, PVS]
PVSM_OUT = [(LEAFS, 0x3C * 60, 'bytes'), (0x6E7AEC, 4, 'bytes')]
def _entsinpvs(r, u):
    wm, nodes = _pvstree(r, u); wr(u, 0x5EF8F0, 'I', wm); wr(u, wm + 0x88, 'iI', 10, LEAFS)
    vf = struct.unpack('<i', u.mem_read(0x6E7AEC, 4))[0]; wr(u, 0x6E7AEC, 'i', vf - 1)
    for i in range(12): wr(u, LEAFS + 0x3C * i, 'ii', -1, 0); wr(u, LEAFS + 0x3C * i + 0x20, 'I', 0)
    edicts(r, u)
    for i in range(NED):
        wr(u, ed(i), 'i', 1 if r.random() < 0.1 else 0)
        wr(u, ed(i) + 0x188, 'i', r.choice([0, 12, 12, 5])); wr(u, ed(i) + 0x214, 'I', r.choice([0, ed(r.randrange(NED))]))
        mn = [r.uniform(-300, 250) for _ in range(3)]; wr(u, ed(i) + 0x144, '6f', *mn, *[x + r.uniform(0, 100) for x in mn])
    Stubs(u).add(0x048DB0, ['esi*12', 'edi'], eax=LEAFS).add(0x03CF30, ['eax', 'edx'], eax=PVS).add(0x052380, [])
    u.mem_write(PVS, bytes(r.randrange(256) for _ in range(2)))
    wr(u, 0x778A68, 'I', r.choice([0, 1])); wr(u, 0x6E7FF0, 'I', 0x55)
    return [ed(r.randrange(NED))]
def _validcmd(r, u):
    s = Strs(u); return [s.add(r.choice(['', 'a', 'echo hi\n', 'x;', 'x; ', ';', '\n', 'say a']))]
def _stuffcmd(r, u):
    edicts(r, u); clients(r, u); s = Strs(u)
    Stubs(u).add(0x040790, ['s0$', 's1$']).add(0x05C540, ['s0$', 's1$'])
    return [ed(r.randrange(0, 7)), s.add(r.choice(['cmd %d\n', 'bad %d', '%d;'])), r.randrange(100)]
def _localcmd(r, u):
    s = Strs(u); Stubs(u).add(0x040790, ['s0$', 's1$']).add(0x03B970, ['edi$'])
    return [s.add(r.choice(['', 'a', 'echo hi\n', 'x;', 'map de_dust']))]
def _localexec(r, u):
    Stubs(u).add(0x03BB50, []); return []
def _sphere(r, u):
    edicts(r, u); clients(r, u); wr(u, G_CLIENTS, 'Ii', CLIENTS, r.randrange(0, 5))
    for i in range(NCL): wr(u, cl(i), 'i', r.choice([0, 1, 1]))
    for i in range(NED):
        wr(u, ed(i), 'i', 1 if r.random() < 0.1 else 0); wr(u, ed(i) + 0x80, 'i', r.choice([0, 5, 5, 5]))
        mn = [r.uniform(-300, 250) for _ in range(3)]; wr(u, ed(i) + 0x144, '6f', *mn, *[x + r.uniform(0, 100) for x in mn])
    wr(u, G_SV_NUM_EDICTS, 'i', r.randrange(6, NED + 1))
    return [r.choice([0, ed(0), ed(1), ed(4)]), vec(r, u, V, -300, 300), F(r.uniform(0, 200))]
NEWED = SCRATCH + 0x7E000
def _edenv(r, u):
    edicts(r, u)
    for i in range(NED): wr(u, ed(i), 'ii', r.choice([0, 1]), 0); wr(u, ed(i) + 8, 'II', 0, 0); wr(u, ed(i) + 0x78, 'fI', 0.0, 0)
    wr(u, G_SV_NUM_EDICTS, 'ii', 8, NED); wr(u, G_MAXCLIENTS, 'i', 2); wr(u, 0x5EF4C0, 'I', 0)
    Stubs(u).add(0x22C609, ['s0'])
def _named(r, u):
    _edenv(r, u); wr(u, G_PRSTRINGS, 'I', STR - 0x100); wr(u, 0x551FD0, 'i', r.randrange(0, 3))
    s = Strs(u); cn = s.add('weapon_ak47') - (STR - 0x100)
    Stubs(u).add(0x0C2690, ['s0$'], eax=r.choice([0, fake(1)])).add(fake(1), ['s0'])
    return [cn]
def _remove(r, u):
    _edenv(r, u); return [ed(r.randrange(NED))]
def _find(r, u):
    edicts(r, u); s = Strs(u); wr(u, G_PRSTRINGS, 'I', STR - 0x100)
    vals = [s.add(x) - (STR - 0x100) for x in ['info_player_start', 'weapon_ak47', 'func_door', '']]
    for i in range(NED):
        wr(u, ed(i), 'i', 1 if r.random() < 0.1 else 0)
        for off in (0, 0x1CC, 0xB8): wr(u, ed(i) + 0x80 + off, 'i', r.choice(vals + [0]))
    return [r.randrange(-1, NED), r.choice([0, 0x1CC, 0xB8]), s.add(r.choice(['weapon_ak47', 'func_door', 'nothing', '']))]
FIELDS = ['classname', 'model', 'viewmodel', 'weaponmodel', 'netname', 'target', 'targetname', 'message', 'noise',
          'noise1', 'noise2', 'noise3', 'globalname', 'origin', '', 'Model', 'TARGET', 'classnam', 'modelx', 'x' * 600]
def _igetindex(r, u):
    s = Strs(u); f = r.choice(FIELDS)
    return [s.add(f.upper() if r.random() < 0.2 else f)]
def _findbystring(r, u):
    a = _find(r, u); s = Strs(u, STR + 0x2000)
    return [r.choice([0, ed(0), ed(2), ed(7)]), s.add(r.choice(['classname', 'targetname', 'model', 'origin', 'TargetName'])), r.choice([0, a[2]])]
CASES += [
    dict(orig=0x0779E0, new='PVSNode', args=_pvsnode, ret='eax', n=500),
    dict(orig=0x077AA0, new='PVSMark', args=_pvsmark, orig_regs={'edi': 0, 'ebx': 1}, out=PVSM_OUT, n=200),
    dict(orig=0x077B10, new='PF_EntitiesInPVS', args=_entsinpvs, ret='eax', out=edict_out(0, NED) + [(BSP, 0x34 * 24, 'bytes'), (0x6E7FF0, 4, 'bytes'), logout(4)], n=200),
    dict(orig=0x077C20, new='ValidCmd', args=_validcmd, orig_regs={'ecx': 0}, ret='eax', n=50),
    dict(orig=0x077C50, new='PF_stuffcmd_I', args=_stuffcmd, out=[logout(3), (0x49F278, 64, 'bytes')], n=100),
    dict(orig=0x077D40, new='PF_localcmd_I', args=_localcmd, out=[logout(2)], n=50),
    dict(orig=0x077D80, new='PF_localexec_I', args=_localexec, out=[logout(2)], n=2),
    dict(orig=0x077D90, new='FindEntityInSphere', args=_sphere, ret='eax', n=500),
    dict(orig=0x077F20, new='CreateNamedEntity', args=_named, ret='eax', out=[logout(4)] + edict_out(0, NED), n=30),
    dict(orig=0x077F90, new='PF_Remove_I', args=_remove, out=edict_out(0, NED), n=20),
    dict(orig=0x077FA0, new='PF_find_Shared', args=_find, orig_regs={'eax': 0, 'ebx': 2}, ret='eax', n=300),
    dict(orig=0x078010, new='iGetIndex', args=_igetindex, orig_regs={'ecx': 0}, ret='eax', n=200),
    dict(orig=0x078370, new='FindEntityByString', args=_findbystring, ret='eax', n=300),
    dict(orig=0x07BA60, new='NUM_FOR_EDICT', args=lambda r, u: (edicts(r, u, rnd=False), [ed(r.randrange(NED))])[1], orig_regs={'ecx': 0}, ret='eax', n=20),
]
FSOBJ = SCRATCH + 0x7D000
def fakefs(u):
    wr(u, FSOBJ, 'I', FSOBJ + 0x10)
    for i in range(64): wr(u, FSOBJ + 0x10 + 4 * i, 'I', fake(0x40 + i))
    wr(u, 0x438C28, 'I', FSOBJ)
def _illum(r, u):
    edicts(r, u); wr(u, G_MAXCLIENTS, 'i', r.randrange(0, 5)); wr(u, 0x7812E0, 'i', r.randrange(0, 7))
    ce = SCRATCH + 0x90000; wr(u, 0x551890, 'I', ce)
    for i in range(NED): wr(u, ce + 0x74C * i + 0x720, '4i', *[r.randrange(0, 256) for _ in range(4)])
    return [r.choice([0] + [ed(i) for i in range(NED)])]
NAMES = ['weapons/ak47-1.wav', 'items/gunpickup2.wav', 'player/pl_step1.wav', 'ambience/x.wav', 'common/null.wav']
def _ptable(r, u, s, table, n=None, empty_at=None):
    """a precache table of up to 512 entries: some names, a NULL hole (end) or full"""
    k = r.choice([0, 2, 5, 512]) if n is None else n
    for i in range(512): wr(u, table + 4 * i, 'I', s.add(r.choice(NAMES) + ('%d' % i if i >= 5 else '')) if i < k else 0)
def _psound(r, u):
    s = Strs(u); _ptable(r, u, s, G_SOUND_PRECACHE); wr(u, 0x62B42C, 'i', r.choice([1, 2])); wr(u, 0x622B10, 'i', 1)
    Stubs(u).add(0x05BD30, ['s0$', 's1$']).add(0x094090, ['s0$', 's1$', 's2'])
    nm = r.choice(NAMES + ['!SENT', ' bad', '\x81', 'new.wav']); nm = nm.upper() if r.random() < 0.2 else nm
    return [s.add(nm.encode('latin1'))]
PS_OUT = [(G_SOUND_PRECACHE, 0x800, 'bytes'), (0x622B10, 4, 'bytes'), logout(3)]
def _pevent(r, u):
    s = Strs(u); fakefs(u); Stubs(u).add(0x05BD30, ['s0$']).add(fake(0x40 + 48), [])
    k = r.choice([0, 3, 256])
    for i in range(256): wr(u, 0x620B10 + 0x10 * i, 'HxxIiI', 0, s.add(r.choice(NAMES) + str(i)) if 0 < i < k else 0, 0, 0)
    wr(u, 0x62B42C, 'i', r.choice([1, 1, 2]))
    nm = r.choice([x + str(r.randrange(1, 5)) for x in NAMES] + ['events/a/b.sc', ' ']); nm = nm.upper() if r.random() < 0.2 else nm
    return [r.choice([1, 1, 1, 2]), s.add(nm)]
PE_OUT = [(0x620B10, 0x1000, 'bytes'), logout(3)]
def _pmodel(r, u):
    s = Strs(u); _ptable(r, u, s, G_MODEL_PRECACHE); wr(u, 0x62B42C, 'i', r.choice([1, 2]))
    u.mem_write(0x620910, bytes(r.randrange(4) for _ in range(512)))
    Stubs(u).add(0x05BD30, ['s0$', 's1$']).add(0x094090, ['s0$', 's1$', 's2']).add(0x048E40, ['eax$', 's0'], eax=0x1234).add(0x048F30, ['eax', 's0', 's1'], eax=0x5678)
    nm = r.choice(NAMES + ['!' + NAMES[1], '!new.mdl', ' bad', 'new.mdl']); nm = nm.upper() if r.random() < 0.2 else nm
    return [s.add(nm)]
PM_OUT = [(G_MODEL_PRECACHE, 0x800, 'bytes'), (G_MODELS, 0x800, 'bytes'), (0x620910, 0x200, 'bytes'), logout(4)]
def _pgeneric(r, u):
    s = Strs(u); _ptable(r, u, s, 0x622B14); wr(u, 0x62B42C, 'i', r.choice([1, 2]))
    Stubs(u).add(0x05BD30, ['s0$', 's1$']).add(0x094090, ['s0$', 's1$', 's2'])
    nm = r.choice(NAMES + [' bad', 'new.txt']); nm = nm.upper() if r.random() < 0.2 else nm
    return [s.add(nm)]
PG_OUT = [(0x622B14, 0x800, 'bytes'), logout(3)]
def _mapvalid(r, u):
    s = Strs(u); fakefs(u)
    Stubs(u).add(fake(0x40 + 9), ['s0$'], retn=4, eax=r.choice([0, 1, 0])).add(fake(0x40 + 8), ['s0$'], retn=4, eax=r.choice([0, 1, 0x100]))
    return [s.add(r.choice(['de_dust', 'cs_italy', 'x' * 40]))]
def _numents(r, u):
    edicts(r, u)
    for i in range(NED): wr(u, ed(i), 'i', r.choice([0, 0, 1]))
    wr(u, G_SV_NUM_EDICTS, 'i', r.randrange(0, NED + 1)); return []
def _infobuf(r, u):
    edicts(r, u); clients(r, u); return [r.choice([0] + [ed(i) for i in range(NED)])]
def _infovalue(r, u):
    s = Strs(u); return [s.add('\\name\\bob\\model\\gign'), s.add(r.choice(['name', 'model', 'x']))]
def _setkey(r, u):
    s = Strs(u); Stubs(u).add(0x040790, ['s0$']).add(0x065760, ['s0', 's1$', 's2$', 's3'])
    return [r.choice([0x6399E0, 0x748420, s.add('x')]), s.add(r.choice(['*ver', 'name', 'x'])), s.add('v')]
def _removekey(r, u):
    s = Strs(u); b = s.add('\\name\\bob\\model\\gign\\x\\1'); return [b, s.add(r.choice(['name', 'model', 'q']))]
def _setclientkey(r, u):
    s = Strs(u); clients(r, u); wr(u, G_MAXCLIENTS, 'i', r.randrange(0, 5))
    Stubs(u).add(0x0659B0, ['s0', 'eax$', 's1$', 's2'])
    b = s.add('\\name\\bob\\model\\gign' + '\0' * 64)
    return [r.randrange(-1, 6), r.choice([0x6399E0, 0x748420, b, b]), s.add(r.choice(['name', 'model', 'q'])), s.add(r.choice(['bob', 'gign', 'x']))]
CASES += [
    dict(orig=0x0783C0, new='GetEntityIllum', args=_illum, ret='eax', n=300),
    dict(orig=0x078480, new='PF_precache_sound_I', args=_psound, ret='eax', out=PS_OUT, n=300),
    dict(orig=0x0785A0, new='EV_Precache', args=_pevent, ret='eax', out=PE_OUT, n=300),
    dict(orig=0x078E70, new='PF_precache_model_I', args=_pmodel, ret='eax', out=PM_OUT, n=300),
    dict(orig=0x078FC0, new='PF_precache_generic_I', args=_pgeneric, ret='eax', out=PG_OUT, n=300),
    dict(orig=0x0790D0, new='PF_IsMapValid_I', args=_mapvalid, ret='eax', out=[logout(3)], n=50),
    dict(orig=0x079150, new='PF_NumberOfEntities_I', args=_numents, ret='eax', n=50),
    dict(orig=0x079180, new='PF_GetInfoKeyBuffer_I', args=_infobuf, ret='eax', n=50),
    dict(orig=0x0791F0, new='PF_InfoKeyValue_I', args=_infovalue, ret='eax', n=20),
    dict(orig=0x079200, new='PF_SetKeyValue_I', args=_setkey, out=[logout(2)], n=50),
    dict(orig=0x079260, new='PF_RemoveKey_I', args=_removekey, out=[(STR, 0x40, 'bytes')], n=20),
    dict(orig=0x079270, new='PF_SetClientKeyValue_I', args=_setclientkey, out=[logout(2)] + [(cl(i) + 0x4CC8, 8, 'bytes') for i in range(NCL)], n=200),
]
def _walkmove(r, u):
    edicts(r, u); e = ed(r.randrange(NED)); wr(u, e + 0x224, 'I', r.choice([0, 1, 2, 0x200, 0x1000]))
    Stubs(u).add(0x0A2FF0, ['ebx', 's0*12', 's1'], eax=7).add(0x0A3240, ['ebx', 's0*12', 's1'], eax=9)
    return [e, F(r.uniform(-720, 720)), F(r.uniform(-50, 50)), r.randrange(4)]
def _droptofloor(r, u):
    edicts(r, u); seed = r.randrange(1 << 30); k = r.random()
    def fn(uc, regs, esp):
        import random
        hp = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; _rtrace(random.Random(seed), uc, hp)
        if k < 0.6: wr(uc, hp, 'i', 0)
        if k < 0.2: wr(uc, hp + 0x10, 'f', 1.0)
        return hp
    Stubs(u).add(0x0B8EF0, ['s1*12', 's2*12', 's3*12', 'edx*12', 's4', 's5', 's6'], fn=fn).add(0x0B79C0, ['esi', 's0'])
    return [ed(r.randrange(NED))]
def _decalindex(r, u):
    s = Strs(u); n = r.randrange(0, 6); wr(u, 0x551F24, 'i', n)
    names = ['{bigshot1', '{scorch1', '{blood1', 'yellowblood', 'shot1', 'shot2']
    for i in range(6): u.mem_write(0x635BE0 + 17 * i, names[i].encode().ljust(17, b'\0'))
    nm = r.choice(names + ['nope']); return [s.add(nm.upper() if r.random() < 0.3 else nm)]
def _lightstyle(r, u):
    s = Strs(u); clients(r, u)
    for i in range(NCL): wr(u, cl(i), 'ii', r.choice([0, 1]), r.choice([0, 1]))
    wr(u, 0x62B42C, 'i', r.choice([1, 2, 2]))
    return [r.randrange(64), s.add(r.choice(['m', 'abcdefg', '']))]
LS_OUT = [(0x62B318, 0x100, 'bytes')] + [(cl(i) + 0x7C, 0x14, 'bytes') for i in range(NCL)] + bufs_out(0x800)
def _checkbottom(r, u):
    Stubs(u).add(0x0A2CD0, ['s0'], eax=r.randrange(2)); return [ed(2)]
def _pointcontents(r, u):
    Stubs(u).add(0x0B7DC0, ['eax*12'], eax=r.randrange(-6, 0)); return [vec(r, u, V)]
def _changeangle(r, u):
    edicts(r, u, rnd=False); e = ed(r.randrange(NED))
    a = r.uniform(-720, 720); ideal = r.choice([a, r.uniform(-360, 360), r.uniform(0, 360)])
    wr(u, e + 0x80, 'f', 0)
    wr(u, e + 0xD0, '2f', a, r.uniform(-720, 720)); wr(u, e + 0x124, '4f', ideal, r.uniform(0, 50), ideal, r.uniform(0, 50))
    if r.random() < 0.1: wr(u, e + 0xD4, 'f', ideal); wr(u, e + 0x12C, 'f', ideal)
    return [e]
def _setview(r, u):
    edicts(r, u); clients(r, u); wr(u, G_MAXCLIENTS, 'i', 4)
    return [ed(r.randrange(1, 5)), ed(r.randrange(NED))]
def _crosshair(r, u):
    edicts(r, u); clients(r, u); wr(u, G_MAXCLIENTS, 'i', r.randrange(0, 5))
    return [ed(r.randrange(0, 6)), F(r.uniform(-400, 400)), F(r.uniform(-400, 400))]
CL_OUT2 = [(cl(i), 0x5010, 'bytes') for i in range(NCL)] + bufs_out(0x800)
CASES += [
    dict(orig=0x079300, new='PF_walkmove_I', args=_walkmove, ret='eax', out=[logout(2)], n=300),
    dict(orig=0x079390, new='PF_droptofloor_I', args=_droptofloor, ret='eax', out=edict_out(0, NED) + [logout(3)], n=200),
    dict(orig=0x079490, new='PF_DecalIndex', args=_decalindex, ret='eax', n=200),
    dict(orig=0x079540, new='PF_lightstyle_I', args=_lightstyle, out=LS_OUT, n=100),
    dict(orig=0x0795D0, new='PF_checkbottom_I', args=_checkbottom, ret='eax', out=[logout(1)], n=5),
    dict(orig=0x0795E0, new='PF_pointcontents_I', args=_pointcontents, ret='eax', out=[logout(1)], n=5),
    dict(orig=0x079970, new='PF_changeyaw_I', args=_changeangle, out=edict_out(0, NED), n=1000),
    dict(orig=0x079A70, new='PF_changepitch_I', args=_changeangle, out=edict_out(0, NED), n=1000),
    dict(orig=0x079B70, new='PF_setview_I', args=_setview, out=CL_OUT2, n=50),
    dict(orig=0x079C40, new='PF_crosshairangle_I', args=_crosshair, out=CL_OUT2, n=200),
]
def _fakeclient(r, u):
    edicts(r, u); s = Strs(u); n = r.randrange(0, 5); wr(u, G_CLIENTS, 'Ii', CLIENTS, n)
    for i in range(NCL):
        u.mem_write(cl(i), bytes(r.randrange(256) for _ in range(0x40)))
        wr(u, cl(i), '4i', *[1 if r.random() < 0.6 else 0 for _ in range(4)])
        wr(u, cl(i) + 0x3598, 'I', r.choice([0, 0x777]))
    wr(u, G_PRSTRINGS, 'I', STR - 0x100); wr(u, 0x3791E8, 'i', r.randrange(100))
    Stubs(u).add(0x0956E0, ['s0']).add(0x065760, ['s0', 's1$', 's2$', 's3']).add(0x09E6C0, ['s0']).add(0x040790, ['s0$'])
    return [s.add(r.choice(['bot', 'Bot with a very long name that does not fit', '']))]
FC_OUT = [(cl(i), 0x5010, 'bytes') for i in range(NCL)] + edict_out(0, 6) + [(0x3791E8, 4, 'bytes'), logout(8)]
def _runplayermove(r, u):
    edicts(r, u); clients(r, u)
    wr(u, 0x6CE0E0, 'd', r.uniform(0, 0.1)); wr(u, 0x5EF7D0, 'd', r.uniform(0, 1000))
    wr(u, 0x5EF7A4, 'I', 0x4444); wr(u, 0x6CDFEC, 'I', 0x5555)
    def fn(uc, regs, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        uc.mem_write(MISC + 0x500, bytes(uc.mem_read(p, 0x34)) + bytes(uc.mem_read(0x6CDFEC, 4)) + bytes(uc.mem_read(0x5EF7A4, 4)) + bytes(uc.mem_read(0x552C34, 4)))
    Stubs(u).add(0x0A9550, ['s1'], fn=fn)
    return [ed(r.randrange(1, 5)), vec(r, u, V, -180, 180), F(r.uniform(-400, 400)), F(r.uniform(-400, 400)), F(r.uniform(-400, 400)),
            r.randrange(0x10000), r.randrange(256), r.randrange(256)]
RPM_OUT = [(cl(i), 0x5010, 'bytes') for i in range(NCL)] + [(MISC + 0x500, 0x40, 'bytes'), (0x6CDFEC, 4, 'bytes'), (0x5EF7A4, 4, 'bytes'), logout(1)]
CASES += [
    dict(orig=0x079D70, new='PF_CreateFakeClient_I', args=_fakeclient, ret='eax', out=FC_OUT, n=100),
    dict(orig=0x079FB0, new='PF_RunPlayerMove_I', args=_runplayermove, out=RPM_OUT, n=100),
    dict(orig=0x07BA30, new='EDICT_NUM', args=lambda r, u: (edicts(r, u, rnd=False), [r.randrange(NED)])[1], orig_regs={'esi': 0}, ret='eax', n=20),
]
GMB = 0x3789B0
def _msgbuf(r, u, started=1):
    sizebuf(u, GMB, BUF + 0x600, 0x100, r.randrange(0, 8), 1); wr(u, 0x551EBC, 'i', started)
def _wbyte(r, u): _msgbuf(r, u); return [r.randrange(-300, 300)]
def _wlong(r, u): _msgbuf(r, u); return [r.randrange(-2**31, 2**31)]
def _wfloat(r, u): _msgbuf(r, u); return [F(r.uniform(-4000, 4000))]
def _wstring(r, u): _msgbuf(r, u); s = Strs(u); return [s.add(r.choice(['', 'hello', 'abc def']))]
MB_OUT = [(GMB, 0x14, 'bytes'), (BUF + 0x600, 0x20, 'bytes')]
def _destparm(r, u):
    edicts(r, u); clients(r, u); wr(u, G_MAXCLIENTS, 'i', 4); wr(u, 0x551EB0, 'I', ed(r.randrange(1, 5)))
    Stubs(u).add(0x05BD30, ['s0$']); return [r.choice([0, 1, 2, 3, 4, 5, 8, 9, 6, 10])]
def _msgbegin(r, u):
    edicts(r, u); _msgbuf(r, u, 0); wr(u, 0x3789B4, 'I', 0xFFFF0002); vec(r, u, 0x49EEA8)
    d = r.choice([0, 1, 2, 4, 5, 8, 9])
    return [d, r.randrange(1, 100), r.choice([0, vec(r, u, V)]), ed(3) if d in (1, 8) else 0]
MBEG_OUT = [(0x551EB0, 0x10, 'bytes'), (0x49EEA8, 12, 'bytes'), (GMB, 0x14, 'bytes')]
def _msgend(r, u):
    edicts(r, u); clients(r, u); wr(u, G_MAXCLIENTS, 'i', 4)
    for i in range(NCL): wr(u, cl(i), '6i', *[r.choice([0, 1, 1]) for _ in range(6)]); wr(u, cl(i) + 0x2548, 'i', r.choice([0, 0, 0, 1])); sizebuf(u, cl(i) + 0x25C0, BUF + 0x800 + 0x100 * i, 0x80, r.randrange(4))
    for i in range(NED): wr(u, ed(i) + 0x224, 'I', r.choice([0, 0, 0x2000]))
    sizebuf(u, G_DATAGRAM, r.choice([BUF + 0xC00, 0]), r.choice([0x20, 0x100]), r.randrange(0x10)); sizebuf(u, 0x62D398, BUF + 0xD00, 0x100, 0)
    sizebuf(u, 0x62C3E4, BUF + 0xE00, 0x100, 0); sizebuf(u, G_SIGNON, BUF + 0xF00, 0x100, 0)
    u.mem_write(BUF + 0x600, bytes(r.randrange(256) for _ in range(0x100)))
    sizebuf(u, GMB, r.choice([BUF + 0x600, BUF + 0x600, 0]), 0x100, r.choice([0, 4, 10, 0xC8]), r.choice([1, 1, 3]))
    wr(u, 0x551EBC, 'i', 1); d = r.choice([0, 1, 2, 3, 4, 5, 6, 7, 8]); wr(u, 0x551EB4, 'i', d)
    wr(u, 0x551EB0, 'I', ed(r.randrange(1, 5)) if d in (1, 8) else r.choice([0, ed(7)]))
    wr(u, 0x551EB8, 'i', r.choice([10, 60, 61, 62]))
    um = MISC + 0x600   # user messages 60 (var), 61 (size 4), 62 not registered
    wr(u, um, 'ii16sI', 60, -1, b'VarMsg', um + 0x20); wr(u, um + 0x20, 'ii16sI', 61, 4, b'Fixed', 0)
    wr(u, 0x551F2C, 'I', r.choice([um, um, 0]))
    Stubs(u).add(0x05BD30, ['s0$']).add(0x096330, ['s0', 'ecx*12', 's1', 's2'])
    return []
MEND_OUT = [(BUF + 0x800, 0x800, 'bytes'), (G_DATAGRAM, 0x14, 'bytes'), (0x62D398, 0x14, 'bytes'), (0x62C3E4, 0x14, 'bytes'), (G_SIGNON, 0x14, 'bytes')] + \
           [(cl(i) + 0x7C, 0x14, 'bytes') for i in range(NCL)] + [(cl(i) + 0x25C0, 0x14, 'bytes') for i in range(NCL)] + [(0x551EBC, 4, 'bytes'), logout(3)]
CASES += [
    dict(orig=0x07A120, new='WriteDest_Parm', args=_destparm, orig_regs={'edi': 0}, ret='eax', out=[logout(2)], n=100),
    dict(orig=0x07A1E0, new='PF_MessageBegin_I', args=_msgbegin, out=MBEG_OUT, n=100),
    dict(orig=0x07A2B0, new='PF_MessageEnd_I', args=_msgend, out=MEND_OUT, n=600),
    dict(orig=0x07A510, new='PF_WriteByte_I', args=_wbyte, out=MB_OUT, n=20),
    dict(orig=0x07A540, new='PF_WriteChar_I', args=_wbyte, out=MB_OUT, n=20),
    dict(orig=0x07A570, new='PF_WriteShort_I', args=_wlong, out=MB_OUT, n=20),
    dict(orig=0x07A5B0, new='PF_WriteLong_I', args=_wlong, out=MB_OUT, n=50),
    dict(orig=0x07A600, new='PF_WriteAngle_I', args=_wfloat, out=MB_OUT, n=200),
    dict(orig=0x07A640, new='PF_WriteCoord_I', args=_wfloat, out=MB_OUT, n=100),
    dict(orig=0x07A690, new='PF_WriteString_I', args=_wstring, out=MB_OUT, n=20),
    dict(orig=0x07A6C0, new='PF_WriteEntity_I', args=_wlong, out=MB_OUT, n=20),
]
def _signon(r, u): sizebuf(u, G_SIGNON, BUF, 0x100, r.randrange(8))
SG_OUT = [(G_SIGNON, 0x14, 'bytes'), (BUF, 0x40, 'bytes')]
def _makestatic(r, u):
    edicts(r, u); _signon(r, u); s = Strs(u); wr(u, G_PRSTRINGS, 'I', STR - 0x100)
    e = ed(r.randrange(NED)); wr(u, e + 0x138, 'i', s.add('models/x.mdl') - (STR - 0x100))
    wr(u, e + 0x1B0, 'f', r.uniform(0, 30)); vec(r, u, e + 0x88, -3000, 3000); vec(r, u, e + 0xD0, -360, 360)
    wr(u, e + 0x1C8, 'if3f', r.choice([0, 0, 1, 5]), r.uniform(0, 255), *[r.uniform(0, 255) for _ in range(3)])
    wr(u, e, 'i', 0); wr(u, e + 8, 'II', 0, 0); wr(u, e + 0x7C, 'I', 0)
    Stubs(u).add(0x09EB30, ['edi$'], eax=r.randrange(600))
    return [e]
def _staticdecal(r, u):
    _signon(r, u); return [vec(r, u, V, -3000, 3000), r.randrange(300), r.choice([0, 0, 5, 300]), r.randrange(300)]
def _changelevel(r, u):
    s = Strs(u); wr(u, 0x636CF0, 'i', r.randrange(3)); wr(u, 0x49F678, 'i', r.randrange(3))
    Stubs(u).add(0x0E7040, ['s0$']).add(0x09E390, []).add(0x03B970, ['edi$'])
    return [s.add('de_dust'), r.choice([0, s.add('landmark')])]
CASES += [
    dict(orig=0x07A700, new='PF_makestatic_I', args=_makestatic, out=SG_OUT + [logout(2)] + edict_out(0, NED), n=200),
    dict(orig=0x07A8C0, new='PF_StaticDecal', args=_staticdecal, out=SG_OUT, n=100),
    dict(orig=0x07A9B0, new='PF_changelevel_I', args=_changelevel, out=[(0x49F678, 4, 'bytes'), logout(3)], n=50),
]
