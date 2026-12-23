"""texture lumps of .wad files, the worker thread, titles.txt, the init tracker"""
from eng23lib import *
NAMES = [b'+0A', b'+1a', b'+A~X', b'-3SKY', b'WALL', b'wall2', b'+0abcdefghijklm', b'SKY', b'{LADDER', b'-0RND']
def lumps(e):
    n = e.r.randrange(0, 9); a = e.alloc(0x24 * 24); L = []
    for i in range(n):
        s = e.r.choice(NAMES).upper()
        if s[:1] in b'+-' and flip(e): s = s[:1] + bytes([e.r.choice(b'0123456789ABCDEFGHIJ')]) + s[2:]
        if s not in L: L.append(s)
    L.sort()
    for i, s in enumerate(L): e.wu(a + 0x24 * i, e.r.randrange(9999), e.r.randrange(1, 9999)); e.w(a + 0x24 * i + 16, s.ljust(16, b'\0')[:16]); e.wu(a + 0x24 * i + 32, e.r.randrange(4))
    e.wu(0x551FEC, 4); e.wu(0x551FF0, a, len(L)); e.wu(0x5EECA0, *[0x1000 + i for i in range(4)]); return L
def _cleanup(e): libc(e); filesystem(e); lumps(e); e.wu(0x551FEC, e.r.randrange(0, 5)); e.wu(0x551FF0, 0 if flip(e, .3) else e.alloc(4)); return []
def _load(e):
    L = lumps(e); filesystem(e, Read=(lambda a: a[2] - e.rs.choice([0, 0, 1]), None)); e.stub('Sys_Error'); e.stub('eng_Con_SafePrintf')
    s = e.r.choice(L) if L and flip(e, .7) else e.r.choice(NAMES); return [e.cstr(s.lower() if flip(e) else s), e.alloc(64)]
def mips(e, names, n=None):
    for i, s in enumerate(names): e.w(0x5E6CA0 + 64 * i, s.ljust(64, b'\0'))
    e.wu(0x5E6C8C, len(names) if n is None else n)
def _find(e):
    e.stub('Sys_Error'); L = e.r.sample(NAMES, e.r.randrange(0, 8)); mips(e, L)
    if flip(e, .1): mips(e, [b'X%d' % i for i in range(512)])
    s = e.r.choice(NAMES + [b'', b'LONG' * 15, b'LONG' * 15 + b'abc', b'LONG' * 18]); return [e.cstr(s.swapcase() if flip(e) else s)]
def _anim(e): lumps(e); L = [x.upper() if flip(e) else x for x in e.r.sample(NAMES, e.r.randrange(0, 8))] + ([b'+0' + b'Q' * 40] if flip(e, .2) else []); mips(e, L); return []
def thread(e, n=0): o = e.alloc(0x140); e.wu(o, 0x33A0A8, 0x77); e.b(o + 0x24, 1, 0); e.wu(o + 0x28, n, 0); e.wu(o + 0x30, *[e.r.randrange(1, 30) for _ in range(3 * n)]); return o
def _dtor(e): libc(e); return [e.alloc(0x140), e.r.randrange(4)]
def _obj(e): o = e.alloc(0x140); e.randomize(o, 80); return [o]
def _proc(e):
    locks(e); o = thread(e, e.r.randrange(11)); e.b(o + 0x24, flip(e, .9)); k = [e.r.randrange(1, 4)]
    def wait(e, a):
        k[0] -= 1
        if not k[0]: e.b(o + 0x24, 0)
    e.stub('WaitForSingleObject_xb', 0, wait); e.stub('ResetEvent_xb'); return [o]
def _shut(e):
    o = thread(e); k = [e.r.randrange(0, 3)]
    if flip(e, .2): e.wu(o + 4, 0)
    def tick(e, a): e.b(o + 0x25, k[0] == 0); k[0] -= 1
    e.stub('SetEvent_xb', 0, tick); e.stub('Sleep_xb', fn=tick); e.stub('CloseHandle_xb'); return [o]
def _init(e): locks(e); o = e.alloc(0x140); e.stub('CreateEvent_xb', e.r.choice([0, 0x44])); e.stub('CreateThread_xb', e.r.choice([0, 0x88])); return [o]
def _add(e): locks(e); e.stub('SetEvent_xb'); return [thread(e, e.r.randrange(11)), e.r.randrange(1, 30), 5, 6]
def buf(e, s): a = e.alloc(len(s) + 1); e.w(a, s + b'\0'); return a
def _fgets(e):
    s = b''.join(text(e, e.r.randrange(12)) + e.r.choice([b'\n', b'\r\n', b'']) for _ in range(5)); n = len(s); p = vec23(e, e.r.choice([0, 0, n // 2, n // 3, n, n + 1]))
    return [buf(e, s) if flip(e, .9) else 0, n, p, e.alloc(64) if flip(e, .9) else 0, e.r.choice([1, 4, 5, 9, 60])]
NUM = [b'1', b'0.5', b'-1', b'255', b'100.25', b'0x1F', b'abc', b'2.75', b'']
def _floats(e): return [buf(e, b'$x' + b''.join(e.r.choice([b' ', b'\t', b'  ', b'\r\n']) + e.r.choice(NUM) for _ in range(e.r.randrange(4)))) if flip(e, .9) else 0, e.alloc(32), e.r.randrange(-1, 5)]
def _trim(e): s = e.r.choice([b'', b' ', b'\t\r\n ', b' a', b'a ', b'abc', b'\r\n  a b\tc \r\n', text(e, 9, b'a \t\r\n')]); return [buf(e, s), e.alloc(64)]
def _token(e): t = e.r.choice([b'color', b'color2', b'effect', b'']); return [buf(e, b'$' + e.r.choice([b'color', b'COLOR2 1', b'eff', b'effect'])) if flip(e, .9) else 0, buf(e, t) if flip(e, .9) else 0]
DIR = [b'position', b'effect', b'fxtime', b'color2', b'color', b'fadein', b'fadeout', b'holdtime', b'nothing', b'']
def directive(e): return b'$' + e.r.choice(DIR) + b''.join(b' ' + b'%g' % e.r.choice([0, 1, 2, .25, 255, 128.7, e.r.uniform(0, 300)]) for _ in range(3))
def _dir(e): e.randomize(0x5E6C60, 11); e.wu(0x5E6C60, 77); return [buf(e, e.r.choice([directive(e)] * 12 + [b'color 1 2', b''])) if flip(e, .97) else 0]
def titles(e):
    s = []
    for i in range(e.r.randrange(0, 7)):
        s += [directive(e) for _ in range(e.r.randrange(3))] + e.r.choice([[], [b'// comment'], [b''], [b'/']]) + [e.r.choice([b'  NAME%d' % i, b'N', b'LONG' * 30])] * (not flip(e, .05))
        s += [e.r.choice([b'{'] * 12 + [b'}'])] + [text(e, e.r.randrange(20), b'abc $/ ') for _ in range(e.r.randrange(4))] + [e.r.choice([b'}'] * 12 + [b'{', b' } x'])]
    return e.r.choice([b'\r\n', b'\n']).join(s) + e.r.choice([b'', b'\n'])
def ptrs(e):
    """the name offsets are relative to the C's own stack array: only what ends up in the table counts"""
def _parse(e): libc(e); e.stub('Sys_Error'); s = titles(e); return [buf(e, s), len(s)]
def _many(e):
    libc(e); s = b''.join(b'N%d\n{\nT%d\n}\n' % (i, i) for i in range(e.r.choice([999, 1000]))) + b'\n'; return [buf(e, s), len(s)]
def _heap(e): libc(e); k = e.r.choice([32, 33, 40]); s = b''.join(b'%s\n{\nx\n}\n' % (b'Q' * 511) for i in range(k)); return [buf(e, s), len(s)]
def _demo(e): e.wu(0x37192C, e.alloc(64)); return [buf(e, e.r.choice([b'', b'x', b'hello'])) if flip(e, .9) else 0, 1.5, 2.5, 3.5]
def hooks(e, name, k, change=None): e.wu({'get': 0x378524, 'draw': 0x378528}[name], e.fn('hook:' + name, 'v', 'o' * k, cb=change))
def _get(e):
    n = e.r.randrange(0, 5); t = e.alloc(0x2C * 5); L = [b'HUMAN_%d' % i for i in range(n)]
    for i, s in enumerate(L): e.wu(t + 0x2C * i + 0x24, buf(e, s))
    e.wu(0x551FF8, t if flip(e, .9) else 0, n)
    hooks(e, 'get', 1, (lambda e, a: e.u.mem_write(a[0], struct.pack('<I', other))) if flip(e, .1) else None); other = buf(e, b'__netmessage__3')
    return [buf(e, e.r.choice(L + [b'__DEMOMESSAGE__', b'none', b'__DemoMessage__'] + [b'__NETMESSAGE__%d' % i for i in range(1, 6)]))]
def _draw(e): hooks(e, 'draw', 6, (lambda e, a: e.u.mem_write(a[e.rs.randrange(6)], struct.pack('<I', 9))) if flip(e, .3) else None); e.stub('Draw_MessageCharacterAdd', 12); return [5, 6, 65] + [e.r.choice([0, 0, 200]) for _ in range(3)]
def tracker(e):
    o = e.alloc(0x60)
    for i in range(4):
        n = e.r.randrange(4); m = e.alloc(16) if n or flip(e) else 0; e.wu(o + 4 * i, n); e.wu(o + 16 + 20 * i, m, 4, e.r.choice([0, 0, -1]), n, m)
        for j in range(n): f = e.alloc(0x28, 8); e.wu(f, e.cstr('Init%d' % j), e.cstr('Shut%d' % j), e.r.choice([0, 0, 1])); e.wu(m + 4 * j, f)
    return o
def _ctrk(e): o = e.alloc(0x60); e.randomize(o, 24); return [o]
def _dtrk(e): libc(e); e.stub_addr(0xAC190, 'printf', 'v', 'c', [('s', 's')], fn=lambda e, a: vargs(e, a, 0)); return [tracker(e)]
def _cvec(e): libc(e); o = e.alloc(20); e.wu(o + 16, 77); return [o, e.r.choice([0, 0, 1, 7]), e.r.choice([0, 4, -1])]
def _dvec(e): libc(e); return [tracker(e) + 16]
CASES = [case('TEX_CleanupWadInfo', _cleanup, n=60), case('TEX_LoadLump', _load), case('FindMiptex', _find), case('TEX_AddAnimatingTextures', _anim, n=150), case('IThread_DeletingDestruct', _dtor, n=20), case('CThread_DeletingDestruct', _dtor, n=20), case('CThread_Destruct', _obj, n=5),
    case('CThread_Construct', _obj, n=10), case('CThread_ThreadProc', _proc, n=60), case('CThread_Shutdown', _shut, n=60), case('CThread_Init', _init, n=20), case('CThread_AddThreadItem', _add, n=100),
    case('memfgets', _fgets, n=300), case('ParseFloats', _floats, n=300), case('TrimSpace', _trim), case('IsToken', _token), case('ParseDirective', _dir, n=300), case('TextMessageParse', _parse, n=200), case('TextMessageParse', _many, n=6, mincov=50, note='exactly 999 and 1000 messages'), case('TextMessageParse', _heap, n=8, mincov=30, note='only the overflow of the name heap'), case('SetDemoMessage', _demo, n=30), case('TextMessageGet', _get), case('TextMessageDrawCharacter', _draw),
    case('CInitTracker_Construct', _ctrk, n=10), case('InitVec_DefaultConstruct', _ctrk, n=10), case('CInitTracker_Destruct', _dtrk, n=60), case('InitVec_Construct', _cvec, n=40), case('InitVec_Destruct', _dvec, n=40)]
