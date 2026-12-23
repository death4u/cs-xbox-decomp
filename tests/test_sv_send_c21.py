from sv21lib import *
MV = 0x6A9500
CV = [0x3799F8, 0x3799E4, 0x379BFC, 0x379A70, 0x379C10, 0x379A84, 0x379A98, 0x3799D0, 0x379BE8, 0x379AAC, None, 0x379A48, 0x379A20, 0x379A0C, 0x379AC0, 0x379AD4]
CV2 = [0x379C38, 0x379C24, 0x3798E4, 0x3798F8, 0x37990C, 0x379920, 0x379934, 0x379948]
def movevars(e, differ=None):
    k = 0
    for i, a in enumerate(CV + ['f'] + CV2):
        v = 1.0 if a is None else e.r.uniform(-50, 900); off = 4 * i if i < 16 else 0x40 if i == 16 else 0x64 + 4 * (i - 17); m = v + 1 if differ == i else v
        if a == 'f': v = e.r.choice([0.0, 1.0, 2.0]); e.wu(MV + 0x40, int(v) + (differ == i)); cvarf(e, 0x379BD4, v); continue
        e.f(MV + off, m)
        if a: cvarf(e, a, v)
    s = e.r.choice(['desert', '', 'x' * 40, 'night']); e.wu(0x379AE8 + 4, e.cstr(s)); S(e, MV + 0x44, 'other' if differ == 25 else s[:31], 32)
def _wmv(e): movevars(e); return [newbuf(e)]
def _setmv(e): movevars(e, e.r.choice([None, 3])); e.w(MV, b'\0' * 0x84); return []
def _querymv(e): movevars(e, e.r.randrange(-3, 26)); clients(e); e.stub('SV_SetMoveVars'); e.stub('SV_WriteMovevarsToClient'); return []
TYPES = [1, 2, 4, 8, 16, 0x80000001, 0x80000002, 0x80000008, 0x80000004]
def delta(e, size, fixed=None, align=4, maxf=10):
    """a delta table over a structure of `size` bytes"""
    n = e.r.randrange(1, maxf); d = e.alloc(0x34); p = e.alloc(0x44 * n); e.wu(d, 0, n); e.wu(d + 0x2C, p)
    offs = sorted(e.r.sample(range(0, size - 4, align), n))
    for i in range(n):
        t = e.r.choice(TYPES); a = p + 0x44 * i; e.wu(a, t); S(e, a + 4, 'f%d' % i); e.wu(a + 0x24, offs[i]); e.h(a + 0x28, 1); e.wu(a + 0x2C, 8 if t & 0xFF == 1 else 10 if t & 0xFF == 2 else e.r.choice([8, 12, 20])); e.f(a + 0x30, 1.0, 1.0); e.h(a + 0x38, e.r.randrange(2))
        e.wu(a + 0x3C, e.r.randrange(9))
    return d
def deltas(e): 
    for i, s in enumerate([0xFB, 0xFB, 0xFB, 0x1D0, 0x44, 0x48]): e.wu(0x551F08 + 4 * i, delta(e, s))
def deltalist(e):
    p = 0
    for i in range(e.r.choice([0, 1, 2])): a = e.alloc(16); e.wu(a, p, e.cstr('table%d' % i) if B(e, 0.9) else 0, 0, delta(e, 0x40)); p = a
    e.wu(0x551F04, p)
def _wdd(e): deltalist(e); return [newbuf(e, 6000)]
def _sinfo(e):
    n = e.r.choice([1, 2, 5]); clients(e, n); edicts(e, 8); prints(e); variadic(e, 'Sys_Error'); cvarf(e, 0x377DC0, e.r.choice([0.0, 0.0, 1.0])); cvarf(e, 0x377E10, e.r.choice([0.0, 1.0])); cvarf(e, 0x377DFC, e.r.choice([0.0, 1.0, 1.0]))
    e.wu(SVS + 0x10, 1234); e.stub('build_number', 4711); e.w(SV + 0x134, bytes(e.r.randrange(256) for _ in range(20))); S(e, 0x7481E0, e.r.choice(['cstrike', 'd:\\x\\cstrike'])); S(e, SV + 0xF0, 'maps/de_dust.bsp'); S(e, 0x748300, 'fb')
    cv = e.alloc(20); e.wu(cv, 0, e.cstr('my host')); e.stub('Cvar_FindVar', e.r.choice([cv, 0])); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
    e.stub('COM_LoadFileForMe', e.r.choice([0, e.cstr('de_dust\nde_aztec\n'), e.cstr('x')]), lambda e, a: e.u.mem_write(a[1], struct.pack('<I', e.rs.choice([0, 17, 17])))); e.wu(0x636DC8, e.r.choice([0, 0, 1])); e.w(0x636D80, bytes(range(16))); e.wu(0x5E6444, 77); e.wu(0x638198, B(e))
    e.stub('SV_WriteDeltaDescriptionsToClient'); e.stub('SV_SetMoveVars'); e.stub('SV_WriteMovevarsToClient'); e.wu(0x63B08C, 3); c = e.r.choice(e.cl)
    if B(e, 0.05): e.wu(c + C['edict'], e.ed[0] + 0x318 * 9)
    return [newbuf(e, 6000), c]
def _sres(e):
    n = e.r.choice([0, 1, 3, 6]); e.wu(SV + 0x2A948, n); e.wu(SVS + 0x10, 99); e.stub('SV_SendConsistencyList')
    for i in range(n):
        a = SV + 0x148 + 0x88 * i; S(e, a, e.r.choice(['maps/x.bsp', '', 'sound/a.wav'])); e.wu(a + 0x40, e.r.randrange(6), i, e.r.randrange(1 << 20)); e.b(a + 0x4C, e.r.randrange(8)); e.w(a + 0x4D, bytes(e.r.randrange(256) for _ in range(16))); e.b(a + 0x5D, 1)
        if B(e): e.b(a + 0x5E + e.r.randrange(32), 5)
    return [newbuf(e, 6000)]
def rnd(e, a, n): e.w(a, bytes(e.r.choice([0, 0, 1, 7, 200, e.r.randrange(256)]) for _ in range(n)))
def _wcd(e):
    e.wu(0x379970, 8); clients(e, 2, frames=True); edicts(e, 8); deltas(e); syserror(e); D(e, REALTIME, 77.5); c = e.r.choice(e.cl); e.wu(HOSTCL, c if B(e, 0.8) else e.r.choice(e.cl))
    for x in e.cl:
        e.wu(x + C['chokecount'], B(e)); e.wu(x + C['delta_sequence'], e.r.choice([-1, 3, 9, 250])); e.wu(x + C['netchan'] + 0x48, e.r.randrange(1000)); e.wu(x + C['lw'], B(e, 0.7)); e.wu(x + C['proxy'], B(e, 0.1))
        for j in range(8):
            f = e.ru(x + C['frames']) + 0x828 * j; rnd(e, f + 0xC, 0x1D0); ids = sorted(e.r.sample(range(32), 8)) if B(e, 0.8) else [e.r.randrange(32) for _ in range(8)]; k = e.r.randrange(9)
            for w in range(8): rnd(e, f + 0x1DC + 0x44 * w, 0x44); e.wu(f + 0x1DC + 0x44 * w, ids[w] if w < k else 99)
    v = e.ru(c + C['edict']) + 0x80; e.wu(v + 0xA0, e.r.choice([0, 1, 2])); e.f(v + 0x50, *[e.r.uniform(-360, 360) for _ in range(3)]); e.f(v + 0x5C, 1.0, e.r.uniform(-360, 360))
    e.wu(0x5EF1A0 + 0x98, e.fn('UpdateClientData', 'v', 'pip', cb=lambda e, a: e.w(a[2], bytes(e.rs.choice([0, 1, 9]) for _ in range(0x1D0)))))
    def gw(e, a):
        ids = sorted(e.rs.sample(range(32), 8)); k = e.rs.randrange(9)
        for w in range(k): e.w(a[1] + 0x44 * w, bytes(e.rs.choice([0, 3]) for _ in range(0x44))); e.wu(a[1] + 0x44 * w, ids[w])
        for w in range(k, 8): e.wu(a[1] + 0x44 * w, 77)
    e.wu(0x5EF1A0 + 0xA8, e.fn('GetWeaponData', 'i', 'pp', val=B(e, 0.9), cb=gw)); return [c, newbuf(e, 6000)]
def _wspawn(e):
    clients(e, 3); edicts(e, 8); prints(e); syserror(e); c = e.ru(HOSTCL); e.wu(0x5EF7A4, e.ru(c + C['edict'])); e.wu(SV + 8, B(e)); e.wu(SV + 4, 1); D(e, SV + 0x10, 12.25); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')]); x = e.ru(0x5EF7A4)
    e.wu(x + 0x7C, e.r.choice([0, 0x1234])); rnd(e, x + 0x80, 0x298); e.f(x + 0xF4, 10.0, 20.0); e.wu(0x5EF4C0, e.r.choice([0, e.fn('OnFreeEntPrivateData', 'v', 'p')])); e.wu(0x5EF1A0 + 0x48, e.fn('ClientPutInServer', 'v', 'p')); 
    if B(e, 0.05): e.wu(0x5EF7A4, x + 0x318 * 30)
    n = e.r.choice([0, 1, 3])
    def pcl(e, a):
        p = e.ru(0x63B09C); e.u.mem_write(p + 0x24, struct.pack('<I', n))
        for i in range(n): e.u.mem_write(p + 0x2C + 0x50 * i, b'level%d\0' % i)
    e.wu(0x5EF1A0 + 0x6C, e.fn('ParmsChangeLevel', 'v', '', cb=pcl)); S(e, SV + 0x30, 'c1a0'); e.stub('SV_FullClientUpdate'); e.stub('SV_WriteClientdataToMessage')
    for i in range(64): e.wu(SV + 0x3BB58 + 4 * i, e.r.choice([0, e.late('ls', 'mmnmmommommnonmmonqnmmo'), e.late('m', 'm')]))
    return [newbuf(e, 6000)]
def usermsgs(e, n):
    p = 0
    for i in range(n): a = e.alloc(28); e.wu(a, 64 + i, e.r.choice([-1, 3])); S(e, a + 8, 'Msg%d' % i, 16); e.wu(a + 24, p); p = a
    return p
def _userreg(e): e.wu(0x551F28, usermsgs(e, e.r.randrange(4))); return [newbuf(e)]
def pings(e):
    k = e.r.choice([4, 8, 16, 40]); e.wu(0x379970, k); D(e, REALTIME, 100.0); clients(e, frames=True)
    for c in e.cl:
        e.wu(c + C['netchan'] + 0x3C, e.r.randrange(500)); D(e, c + C['nextping'], e.r.choice([99.0, 100.0, 101.0])); e.f(c + C['packet_loss'], e.r.uniform(0, 100)); e.h(c + C['lastcmd'] + 0x1E, e.r.choice([0, 0x8000, 0x8001, 4]))
        z = B(e, 0.1)
        for j in range(k): e.f(e.ru(c + C['frames']) + 0x828 * j + 8, 0.0 if z else e.r.choice([-1.0, 0.0, e.r.uniform(0, 0.4)]))
def _calcping(e): pings(e); return [e.r.choice(e.cl)]
def _netinfo(e): pings(e); e.h(0x4E0448, 5, 6, 7, 8, 9); e.b(0x4E449C, 1, 2, 3, 4, 5); return [e.r.choice(e.cl), e.alloc(4), e.alloc(4)]
def _fcu(e): clients(e, 3); c = e.r.choice(e.cl); S(e, c + C['userinfo'], e.r.choice(['', '\\name\\Bob\\_x\\1\\rate\\2500', '\\name\\' + 'a' * 249, 'x' * 255])); rnd(e, c + C['hashedcdkey'], 64); return [c, newbuf(e)]
def _events(e):
    e.wu(0x551F1C, delta(e, 0x48)); clients(e, 1); c = e.cl[0]; p = e.alloc(0x428); m = e.r.choice([0, 1, 5]); e.wu(p, m); dens = e.r.choice([0, 0.05, 0.3, 0.9])
    for i in range(m): s = e.alloc(0x100); e.h(s + 10, e.r.randrange(1, 9)); e.wu(p + 0x24 + 4 * i, s)
    for i in range(64):
        a = c + C['events'] + 0x58 * i; e.h(a, e.r.randrange(1, 200) if e.r.random() < dens else 0, 5, e.r.randrange(-1, 9)); e.f(a + 8, e.r.choice([0.0, 0.25, 1.5])); rnd(e, a + 12, 0x4C) if B(e) else None; e.wu(a + 12, e.r.randrange(4))
        if B(e, 0.1): e.w(a + 12, b'\0' * 0x48)
    if m == 0 and B(e): e.wu(p, 0xFFFF)  if False else None
    return [c, p, newbuf(e, 6000)]
def tree(e, depth=4):
    """a BSP tree: nodes and leafs of the world model"""
    m = e.alloc(0x188); nl = 40; lf = e.alloc(0x3C * nl); nd = e.alloc(0x34 * 64); e.wu(m + 0x88, nl, lf); e.wu(m + 0xA4, nd); e.nn = 0; e.nl = 1; e.wu(lf, -2); e.leafs = lf; e.nodes = nd
    def make(d):
        if d == 0 or B(e, 0.15):
            if B(e, 0.2) or e.nl >= nl: return lf
            a = lf + 0x3C * e.nl; e.nl += 1; e.wu(a, e.r.choice([-1, -3])); return a
        a = nd + 0x34 * e.nn; e.nn += 1; pl = e.alloc(20); n = [0.0] * 3
        if B(e): n[e.r.randrange(3)] = 1.0
        else: n = [0.6, 0.8, 0.0]
        e.f(pl, *n, e.r.uniform(-60, 60)); e.wu(a, 0); e.wu(a + 0x24, pl); e.wu(a + 0x28, make(d - 1), make(d - 1)); return a
    r = make(depth) if not B(e, 0.05) else None
    if r != nd: e.nn = 1; pl = e.alloc(20); e.f(pl, 1.0, 0, 0, 0); e.wu(nd, 0); e.wu(nd + 0x24, pl); e.wu(nd + 0x28, lf + 0x3C, lf); e.wu(lf + 0x3C, -1); e.nl = max(e.nl, 2)
    e.wu(SV + 0x130, m); return m
def vis(e, m, n):
    e.wu(m + 0x88, n); e.stub('Mod_LeafPVS', lambda a: e.late('v%d' % (a[0] - e.leafs), bytes((a[0] * 7 + i * 13) % 251 + 1 for i in range(64)))); e.wu(0x4257F0, 16); pas = e.alloc(16 * 45); e.w(pas, bytes(e.r.randrange(256) for _ in range(16 * 45))); e.wu(0x5518E8, e.r.choice([pas, pas, pas, 0])); e.w(0x4253F0, b'\xff' * 64)
def org(e): o = e.alloc(12); e.f(o, *[e.r.choice([e.r.uniform(-80, 80), 0.0, 8.0]) for _ in range(3)]); return o
def _addfat(e): m = tree(e); vis(e, m, 40); e.wu(0x6399C0, 8); e.wu(0x637C00, 8); return [org(e), e.nodes]
def _fat(e): m = tree(e); vis(e, m, e.r.choice([33, 40, 1, 8, 64, 65, 97])); e.w(0x6420C0, b'\7' * 20); e.w(0x636E00, b'\7' * 20); return [org(e)]
def _pln(e): m = tree(e); return [org(e)]
def _hdr(e): b = e.alloc(4); e.wu(b, e.r.choice([0, 5, 40])); bl = e.alloc(16); e.wu(SV + 0x3BC68, bl); e.wu(bl, e.r.choice([0, 3])); bw(e); return [e.r.choice([1, 6, 41, 5, 80, 103, 104, 700]), B(e, 0.2), e.r.choice([0, 2]), b, B(e), e.r.randrange(64), B(e), e.r.choice([0, 7])]
def bw(e): b = newbuf(e, 4000, 0); e.wu(0x4319C0, 0, e.ru(b + 8), b)
def _invoke(e): e.stub('SV_WriteDeltaHeader'); e.wu(0x6424C0, *[0x100 + i for i in range(8)]); return []
def states(e, nums, l=None):
    out = []
    for n in nums: s = e.alloc(0x100); rnd(e, s, 0xFB); e.h(s + 10, n); e.b(s + 4, e.r.choice([1, 1, 1, 2, 3])); out.append(s)
    return out
def _best(e):
    deltas(e); e.wu(SVS + 8, 4); n = e.r.choice([1, 2, 10, 80]); st = states(e, range(1, n + 1)); k = e.r.choice([n - 1, n - 1, e.r.randrange(n)])
    for i in range(1, n):
        if B(e, 0.7): e.w(st[i], e.rd(st[e.r.randrange(i)], 0xFB)); e.b(st[i] + e.r.randrange(0xFB), 3)
    t = e.alloc(4 * n); e.wu(t, *st); b = e.alloc(4); bs = states(e, [k + 1])[0]; e.wu(b, bs)
    if B(e, 0.2): e.w(bs, e.rd(st[k], 0xFB))
    return [k, b, t, e.r.choice([k + 1, 0, 4, 5]), B(e, 0.2)]
def pack(e, p, nums): st = states(e, nums); e.wu(p, len(st)); e.wu(p + 0x24, *st) if st else None; return st
def _cpe(e):
    e.wu(0x379970, 8); clients(e, e.r.choice([1, 4]), frames=True); edicts(e, 60, e.r.choice([60, 60, 60, 20])); deltas(e); variadic(e, 'Sys_Error'); c = e.r.choice(e.cl); e.wu(c + C['delta_sequence'], e.r.randrange(200)); k = e.r.choice([0, 1, 4, 20])
    nums = sorted(e.r.sample(range(1, 60), k)); fn = sorted(set([n for n in nums if B(e, 0.7)] + e.r.sample(range(1, 60), e.r.choice([0, 2, 9])))); t = e.alloc(0x430); st = pack(e, t, nums); f = e.ru(c + C['frames']) + 0x828 * (e.ru(c + C['delta_sequence']) % 8) + 0x3FC; sf = pack(e, f, fn)
    for n, s in zip(fn, sf):
        if n in nums and B(e, 0.6): e.w(s, e.rd(st[nums.index(n)], 0xFB))
    rnd(e, e.ru(SV + 0x3BC64), 0xFB * 60); bl = e.alloc(0x104 + 0xFB * 4); e.wu(SV + 0x3BC68, bl); e.wu(bl, e.r.choice([0, 0, 3]), 11, 12, 13); rnd(e, bl + 0x104, 0xFB * 3); cvarf(e, 0x379614, e.r.choice([1.0, 1.0, 0.0])); e.wu(0x551F00, e.r.choice([0, 30, 59]))
    for x in e.ed: e.wu(x + 0x80, e.r.choice([11, 12, 13, 14]))
    return [e.r.choice([0, 1, 1]), c, t, newbuf(e, 60000)]
def _should(e): pings(e); return [e.r.choice(e.cl)]
def _checkvis(e):
    m = tree(e); x = e.alloc(0x318); e.wu(x + 0x10, e.r.choice([-1, -1, e.r.randrange(e.nn), 0])); k = e.r.choice([0, 1, 5, 47, 48]); e.wu(x + 0x14, min(k, 47) if e.ri(x + 0x10) >= 0 else k); e.h(x + 0x18, *[e.r.randrange(40) if i < k else -1 for i in range(48)])
    dens = e.r.choice([0.0, 0.02, 0.1, 0.5]); p = e.alloc(16); e.w(p, bytes(sum((e.r.random() < dens) << b for b in range(8)) for _ in range(16))); return [x, 0 if B(e, 0.05) else p]
def _emitpings(e): pings(e); return [newbuf(e)]
def _wents(e):
    e.wu(0x379970, 8); clients(e, 4, frames=True); n = e.r.choice([1, 3, 9, 30, 400]); edicts(e, n, 400); e.stub('SV_ClearPacketEntities'); e.stub('SV_ShouldUpdatePing', B(e)); e.stub('SV_AllocPacketEntities', 0, lambda e, a: e.log.append(('pack', [('s', e.rd(a[2], 0xFB * a[1]))])))
    for s in ('SV_CreatePacketEntities', 'SV_EmitEvents', 'SV_EmitPings'): e.stub(s)
    def sv(e, a): e.u.mem_write(a[2], struct.pack('<I', 0x111)); e.u.mem_write(a[3], struct.pack('<I', 0x222))
    e.wu(0x5EF1A0 + 0x94, e.fn('SetupVisibility', 'v', 'ppoo', cb=sv)); st = {'k': 0}
    def atfp(e, a): st['k'] += 1; e.u.mem_write(a[0], bytes([st['k'] & 255]) * 0xFB)
    e.wu(0x5EF1A0 + 0x9C, e.fn('AddToFullPack', 'i', 'oippiip', val=lambda a: e.rs.randrange(4) if n < 400 else 1, cb=atfp)); c = e.r.choice(e.cl); e.wu(c + C['lw'], e.r.choice([0, 1, 2])); e.wu(c + C['delta_sequence'], e.r.choice([-1, 4])); e.wu(c + C['netchan'] + 0x48, e.r.randrange(99)); return [c, newbuf(e)]
def _sendgram(e):
    clients(e, 2); prints(e); D(e, SV + 0x10, 33.5); c = e.r.choice(e.cl); big = B(e, 0.3)
    def fill(e, a):
        p = a[1]; k = 3990 if big else 7; e.u.mem_write(e.ru(p + 8) + e.ru(p + 0x10), b'\5' * max(k, 40)); e.u.mem_write(p + 0x10, struct.pack('<I', e.ru(p + 0x10) + k))
    e.stub('SV_WriteClientdataToMessage', 0, fill); e.stub('SV_WriteEntitiesToClient'); e.stub('Netchan_Transmit', 0, lambda e, a: e.log.append(('data', [('s', e.rd(a[2], 5)), ('s', e.rd(a[2] + 12, max(0, min(40, a[1] - 12))))])))
    if B(e, 0.2): e.h(c + C['datagram'] + 4, 3)
    e.stub('Sys_Error'); return [c]
def _toreliable(e):
    clients(e); edicts(e, 9); D(e, REALTIME, 50.0); e.stub('SV_ExtractFromUserinfo'); e.stub('SV_FullClientUpdate'); e.stub('SV_SendUserReg'); e.stub('Netchan_CreateFragments_')
    for c in e.cl:
        e.wu(c + C['sendinfo'], B(e)); e.f(c + C['sendinfo_time'], e.r.choice([49.0, 50.0, 51.0]))
        if B(e, 0.1): e.wu(c + C['edict'], 0)
        if B(e, 0.2): e.wu(c + C['netchan'] + NC['message'] + 12, 30)
        if B(e, 0.2): e.wu(c + C['datagram'] + 12, 30)
    e.wu(0x551F28, usermsgs(e, e.r.choice([0, 0, 2]))); e.wu(0x551F2C, usermsgs(e, e.r.choice([0, 1, 3])))
    for o, k in ((0x3BC70, 4000), (0x3CC24, 4000), (0x3DFEC, 1024)): sizebuf(e, SV + o, k, SV + o + 20 + e.r.choice([0, 0, 1]), e.r.choice([0, 1, 4, 12, 25]), e.r.choice([1, 1, 3])); rnd(e, SV + o + 20, 40)
    return []
def _skip(e): clients(e); return []
def _sendmsgs(e):
    clients(e, use=0.95); edicts(e, e.r.choice([1, 9])); prints(e); t = 60.0; D(e, REALTIME, t); D(e, 0x6CE0E0, e.r.choice([0.0, 0.01, 0.05])); e.stub('SV_UpdateToReliableMessages'); e.stub('SV_SendClientDatagram'); e.stub('Netchan_Transmit', 0, lambda e, a: e.log.append(('empty', [('i', e.ru(0x3799CC))]))); cvarf(e, 0x377DD4, e.r.choice([0.0, 1.0])); cvarf(e, 0x3786D4, e.r.choice([0.0, 1.0])); cvarf(e, 0x37977C, 0.5)
    for x in e.ed: e.wu(x + 0x80 + 0x118, e.r.randrange(256))
    for c in e.cl:
        e.wu(c + C['fakeclient'], B(e, 0.05)); e.wu(c + C['skip_message'], B(e, 0.1)); e.wu(c + C['send_message'], B(e)); e.wu(c + 0x24, e.r.choice([1, 3, 3])); D(e, c + C['next_messagetime'], e.r.choice([t, t + 0.04, t + 0.01, t + 1])); D(e, c + C['next_messageinterval'], 0.05); e.h(c + 0x80, e.r.choice([1, 1, 1, 3])); e.f(c + 0x3C, e.r.choice([t, t - 0.25, t - 0.5, t - 1])); D(e, c + 0x50, e.r.choice([t - 1, t, t + 0.7, 0.0])); e.wu(c + 0x1FDC, B(e)); e.wu(c + 8, B(e, 0.8))
    return []
CASES = [case('SV_WriteMovevarsToClient', _wmv), case('SV_WriteDeltaDescriptionsToClient', _wdd, n=60), case('SV_SetMoveVars', _setmv), case('SV_QueryMovevarsChanged', _querymv), case('SV_SendServerinfo', _sinfo), case('SV_SendResources', _sres, n=100),
    case('SV_WriteClientdataToMessage', _wcd, n=300), case('SV_WriteSpawn', _wspawn), case('SV_SendUserReg', _userreg, n=40), case('SV_CalcPing', _calcping), case('SV_FullClientUpdate', _fcu, n=60), case('SV_EmitEvents', _events),
    case('SV_AddToFatPVS', _addfat, n=300), case('SV_FatPVS', _fat), case('SV_AddToFatPAS', _addfat, n=300), case('SV_FatPAS', _fat), case('SV_PointLeafnum', _pln), case('SV_WriteDeltaHeader', _hdr, n=400), case('SV_InvokeCallback', _invoke, n=4),
    case('SV_FindBestBaseline', _best), case('SV_CreatePacketEntities', _cpe), case('SV_ShouldUpdatePing', _should), case('SV_GetNetInfo', _netinfo), case('SV_CheckVisibility', _checkvis, n=300), case('SV_EmitPings', _emitpings),
    case('SV_WriteEntitiesToClient', _wents, n=60), case('SV_SendClientDatagram', _sendgram), case('SV_UpdateToReliableMessages', _toreliable, n=300), case('SV_SkipUpdates', _skip), case('SV_SendClientMessages', _sendmsgs, n=400)]
