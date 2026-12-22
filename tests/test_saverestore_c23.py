from c23lib import *
SZ = (4, 4, 4, 4, 4, 4, 4, 12, 12, 4, 4, 4, 4, 2, 1, 4, 4, 4)
def pred(e, p=.2): e.wi(0x7D6D4C, int(e.r.random() < p))
def sr(e, used=0, buf=2000, null=.05, tokens=17, landmark=None, cls='CSave'):
    """a CSave/CRestore object with buffer, token table and entity table"""
    s = e.alloc(16); d = e.alloc(0x600); b = e.alloc(0x1000); t = e.alloc(4 * tokens)
    e.set(d, 'SAVERESTOREDATA', pBaseData=b, pCurrentData=b + used, size=used, bufferSize=buf, tokenCount=tokens, pTokens=t, time=e.r.uniform(0, 500), fUseLandmark=e.r.choice([0, 1]) if landmark is None else landmark, vecLandmarkOffset=vec(e))
    n = 5; tb = e.alloc(24 * n); e.set(d, 'SAVERESTOREDATA', pTable=tb, tableCount=n)
    for i in range(n): o = e.ent(); e.wi(e.edict(o) + 4, e.r.randrange(100)); e.wi(tb + 24 * i, i, e.edict(o))
    e.tab = tb; e.data = d; e.buf = b; e.tok = t; e.ntok = tokens
    if cls == 'CRestore': e.wi(s + 4, e.r.choice([0, 1]), e.r.choice([0, 1]))
    e.wi(s, 0 if e.r.random() < null else d); return s
def full(e): return dict(used=e.r.choice([0, 100]), buf=e.r.choice([2000, 2000, 2000, 100, 103, 106, 110, 118]))
def _eio(e): s = sr(e); e.engine('PEntityOfEntOffset', e.r.choice([0, e.edict(e.r.choice(e.ents)), e.edict(e.ent())])); return [s, 5]
def _ei(e): s = sr(e); return [s, e.r.choice([0, e.edict(e.r.choice(e.ents)), e.edict(e.ent())])]
def _efi(e): s = sr(e); return [s, e.r.randrange(-1, 7)]
def _th(e):
    s = sr(e, null=0, tokens=e.r.choice([1, 2, 5])); w = ['ab', 'abc', 'abd', 'health', 'm_flWait', '\xe9x']
    for i in range(e.ntok):
        if e.r.random() < .7: e.wi(e.tok + 4 * i, e.cstr(e.r.choice(w)))
    return [s, e.cstr(e.r.choice(w + ['']))]
def _wt(e): e.stub('CSaveRestoreBuffer_TokenHash', 321); n = e.r.choice([0, 1, 3, 20]); a = e.alloc(4 * n + 4); e.f(a, *vec(e)[:1]); e.randomize(a, n); return [sr(e, **full(e)), e.cstr('m_flTime'), a, e.r.choice([n, n, n, 20000 if e.r.random() < .1 else n])]
def _ws(e):
    e.stub('CSaveRestoreBuffer_TokenHash', 321); n = e.r.choice([0, 1, 3]); a = e.alloc(16); s = sr(e, **full(e)); e.wi(a, *[e.string(e.r.choice(['abc', 'door1', 'x', 'Q' * 70000 if e.r.random() < 0 else 'yy'])) for _ in range(3)]); return [s, e.cstr('m_str'), a, n]
def _wv(e): e.stub('CSaveRestoreBuffer_TokenHash', 321); n = e.r.choice([0, 1, 3]); return [sr(e, **full(e)), e.cstr('m_vec'), pvec(e, v=vec(e) * 3), n]
def _bigv(e): a = _wv(e); return a
def _wf(e): e.stub('CSaveRestoreBuffer_TokenHash', 321); pred(e); a = e.alloc(4); e.wi(a, 0x149c10); e.engine('NameForFunction', e.r.choice([0, e.cstr('Think'), e.cstr('')])); return [sr(e, **full(e)), e.cstr('m_pfn'), a]
def _bf(e): e.stub('CSaveRestoreBuffer_TokenHash', 321); s = sr(e, **full(e)); return [s, e.cstr('m_x'), e.r.choice([4, 1, 7, 0, 66000 if e.r.random() < .3 else 8]), e.cstr('0123456789abcdef')]
def _bd(e): s = sr(e, **full(e)); return [s, e.cstr('0123456789abcdef'), e.r.choice([4, 1, 7, 0, 3, 10])]
def fields(e, n=10, unknown=True, sizes=(1, 1, 2, 3)):
    """random field table and matching object"""
    base = e.alloc(0x800); f = e.alloc(16 * n + 16); o = 0; F = []
    for i in range(n):
        t = e.r.choice(list(range(18)) + [18] * unknown) if e.r.random() < .9 else 4; c = e.r.choice(sizes); esz = 8 if t == 4 else SZ[t] if t < 18 else 4
        if t == 11: c = 1
        if t == 18: c = 1
        o = (o + 3) & -4; e.wi(f + 16 * i, t, e.cstr('m_f%d' % i), o); e.h(f + 16 * i + 12, c, e.r.choice([0, 0, 1])); F.append((t, c, o, esz)); o += esz * c
    return base, f, F
def _wfs(e):
    pred(e); s = sr(e, used=e.r.choice([0, 0, 1990, 1996]), null=0, tokens=61); base, f, F = fields(e, sizes=(1, 1, 2, 3))
    if e.r.random() < .1: # an entity array that is too long
        base = e.alloc(0x800); e.wi(f, 3, e.cstr('m_big'), 0); e.h(f + 12, 64, 0); F = [(3, 64, 0, 4)]; e.wi(base + 8, e.r.choice(e.ents))
        return [s, e.cstr('CX'), base, f, 1]
    for t, c, o, z in F:
        for j in range(c):
            a = base + o + j * z
            if e.r.random() < .25: continue
            x = e.r.choice(e.ents[:5])
            if t in (1, 16, 17): e.wi(a, e.string(e.r.choice(['abc', 'models/x.mdl', 'q'])))
            elif t == 2: e.wi(a, e.r.choice([16, 32, 160]))
            elif t == 3:
                e.wi(a, x)
                if e.r.random() < .1: y = e.ent(); e.wi(y + 4, 0); e.wi(a, y)
            elif t == 4: e.wi(a, e.r.choice([0, e.edict(x), e.edict(x)]), e.ru(e.edict(x) + 4) + e.r.choice([0, 0, 0, 1]))
            elif t == 5: e.wi(a, e.pev(x))
            elif t == 6: e.wi(a, e.edict(x))
            elif t in (7, 8): e.f(a, *vec(e))
            elif t == 11: e.wi(a, 0x149c10)
            elif t == 13: e.h(a, e.r.randrange(-9, 99))
            elif t == 14: e.b(a, e.r.randrange(0, 99))
            elif t == 18: e.wi(a, 0)   # unknown type: size read behind the table
            else: e.f(a, e.r.uniform(-9, 99))
    if e.r.random() < .1: e.wi(e.edict(e.ents[0]) + 0x7C, 0)
    e.engine('NameForFunction', e.r.choice([0, e.cstr('Think')])); return [s, e.cstr('CX'), base, f, len(F)]
def indata(e, t, c):
    if t in (1, 16, 17): return b''.join(e.r.choice([b'', b'abc', b'x.mdl', b'q']) + b'\0' for _ in range(c)) + b'\0' * 4
    if t in (2, 3, 4, 5, 6): return b''.join(struct.pack('<i', e.r.choice([-1, 0, 1, 2, 3, 9])) for _ in range(c))
    if t == 11: return e.r.choice([b'Think\0\0\0', b'\0\0\0\0'])
    if t in (0, 7, 8, 15): return struct.pack('<9f', *(vec(e, 90) * 3))[:c * (SZ[t])]
    return bytes(e.r.randrange(256) for _ in range((SZ[t] if t < 18 else 4) * c))
def _tables(e):
    for i in range(5):
        if e.r.random() < .15: e.wi(e.edict(e.ents[i]) + 0x7C, 0)
        if e.r.random() < .1: e.wi(e.tab + 24 * i + 4, 0)
def _rf(e):
    s = sr(e, null=0, cls='CRestore'); pred(e); _tables(e); base, f, F = fields(e, 6); k = e.r.randrange(6); a = e.alloc(256); e.engine('FunctionFromName', 0x149c10)
    if e.r.random() < .03: e.wi(s, 0)
    if F[k][0] == 4 and e.ru(s) == 0: e.wi(s, e.data)
    e.w(a, indata(e, F[k][0], F[k][1])); return [s, base, f, 6, e.r.randrange(0, 7), e.cstr(e.r.choice(['m_f%d' % k, 'm_f%d' % k, 'M_F%d' % k, 'none' if e.r.random() < .3 else 'm_f%d' % k])), a]
def _rfs(e):
    s = sr(e, null=0, cls='CRestore', tokens=31); pred(e); _tables(e); base, f, F = fields(e, 6, unknown=False); e.engine('FunctionFromName', 0x149c10); e.randomize(base, 64); p = e.buf
    toks = ['CX'] + ['m_f%d' % i for i in range(6)]; h = {}
    for w in toks:   # fill the token table with the original's hash
        v = 0
        for ch in w.encode(): v = ((v >> 4 | v << 28) ^ ch) & 0xFFFFFFFF
        i = v % 31
        while e.ru(e.tok + 4 * i): i = (i + 1) % 31
        e.wi(e.tok + 4 * i, e.cstr(w)); h[w] = i
    out = struct.pack('<hhi', 4, h['CX'] if e.r.random() < .8 else 30, 6)
    for i in range(6):
        d = indata(e, F[i][0], F[i][1])
        if e.r.random() < .8: out += struct.pack('<Hh', len(d), h['m_f%d' % i]) + d
        else: out = out[:4] + struct.pack('<i', struct.unpack('<i', out[4:8])[0] - 1) + out[8:]
    e.w(p, out); e.set(e.data, 'SAVERESTOREDATA', bufferSize=e.r.choice([4000, 4000, 4000, len(out), len(out) - 3, 1, 3, 6, 30]) if e.r.random() < .5 else 4000)
    if e.r.random() < .1: e.set(e.data, 'SAVERESTOREDATA', size=-3)
    return [s, e.cstr('CX'), base, f, 6]
def _brb(e): s = sr(e, **full(e), cls='CRestore'); return [s, e.r.choice([0, e.alloc(16)]), e.r.choice([4, 1, 7, 0, 3, 10])]
CASES = [
    case('CSaveRestoreBuffer_EntityIndexOffset', _eio), case('CSaveRestoreBuffer_EntityIndex', _ei), case('CSaveRestoreBuffer_EntityFromIndex', _efi), case('CSaveRestoreBuffer_TokenHash', _th),
    case('CSave_WriteTime', _wt), case('CSave_WriteString', _ws), case('CSave_WriteVector', _wv), case('CSave_WritePositionVector', _wv), case('CSave_WriteFunction', _wf),
    case('CSave_BufferField', _bf), case('CSave_BufferData', _bd), case('CSave_WriteFields', _wfs), case('CRestore_ReadField', _rf), case('CRestore_ReadFields', _rfs), case('CRestore_BufferReadBytes', _brb),
]
