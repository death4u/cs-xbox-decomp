"""S_* and VOX_* (src/cl_dll/snd_dma_c2.c, vox_c2.c)"""
from ui21lib import *
NAMES = ['weapons/ak47-1.wav', 'WEAPONS/AK47-1.wav', 'a.wav', 'A.wav', 'b.wav', 'player/x.wav', 'player/xy.wav', '*tentacle.wav', '!alarm', 'zZ_9.wav', '']
def sfx(e, full=False):
    """known_sfx with n entries"""
    a = e.alloc(0x48 * 0x202); n = 0x200 if full else e.r.randrange(0, 7); e.wu(0x5DD740, a, n); e.wi(0x74A058, 3)
    for i in range(n if not full else 0): e.w(a + 0x48 * i, e.r.choice(NAMES).encode() + b'\0'); e.wi(a + 0x48 * i + 0x40, B(e) * 77, e.r.choice([-1, 0, 1, 2, 3, 3]))
    return a
def cache(e): e.stub('Cache_Check', [B(e) * 9, B(e) * 9]); e.stub('Cache_Free'); printf(e, 'Sys_Error', 'Con_Printf')
def _find(e): sfx(e, e.r.random() < 0.02); cache(e); return [e.cstr(e.r.choice(NAMES + ['n' * 64, 'n' * 63, 'm' * 70])), B(e) and e.alloc(4)]
def on(e): e.wi(0x5526B4, int(e.r.random() < 0.95)); e.f(0x37B100, float(e.r.random() < 0.05))
def _pre(e): sfx(e); cache(e); on(e); return [e.cstr(e.r.choice(NAMES))]
def mouth(e):
    a = e.alloc(0x74C * 4); e.wu(0x551890, a); e.wi(0x749D40, 4)
    for i in range(4): e.wu(a + 0x74C * i + 0x680, 0x01020304, 77)
def _mouth(e): mouth(e); return [e.r.randrange(-1, 6), e.r.randrange(0, 7)]
def start(e):
    on(e); mouth(e); e.f(0x377D00, e.r.choice([1.0, 1.0, 0.5, 2.0])); printf(e); e.stub('VOX_LoadSound', B(e, .7) and (lambda x: (e.wi(x, 1234), x)[1])(e.alloc(20)))
    return e.cstr(e.r.choice(['snd/a.wav', '*b.wav', '!sentence', '!' + 'l' * 63, '!' + 'l' * 64, '!' + 'l' * 80, '!']))
def chans(e, n):
    for i in range(12): e.wu(0x5DD760 + 64 * i, e.r.choice([0, 5, n, n]), 0, 0, 0, e.r.choice([0, 0, 9]))
def _dyn(e):
    n = start(e); chans(e, n); e.stub('RandomLong', 3); e.stub('S_StartChannel', B(e, .7) * 0x999); s = e.alloc(64); e.wu(0x5526B0, s); e.wi(s + 0x20, 11025)
    e.stub('VOX_MakeSingleWordSentence')
    return [e.r.randrange(-1, 5), e.r.randrange(0, 9), n if e.r.random() < 0.96 else 0, (lambda v: (e.f(v, *vec(e)), v)[1])(e.alloc(12)), e.r.choice([0.0, 1.0, 0.3, 0.7, 1.4]), e.r.choice([0.0, 0.8, 1.25]), e.r.choice([0, 100, 100, 90, 120]), B(e)]
def _stat(e):
    n = start(e); e.stub('S_Play3D'); e.stub('S_StopByName'); e.wu(0x5DD760, *range(1, 17))
    return [3, e.r.randrange(0, 9), n if e.r.random() < 0.96 else 0, (lambda v: (e.f(v, *vec(e)), v)[1])(e.alloc(12)), e.r.choice([0.0, 1.0, 0.3, 1.4]), e.r.choice([0.0, 0.8, 1.25]), e.r.choice([0, 0, 0, 0x20, 1]), e.r.choice([0, 100, 90, 120])]
SENT = ['hello world', 'a. b, c', 'one(p90 v50) two(e80)', '(p80) x y', 'vox/dir/alert, red. ', 'end.', 'end.\n', 'x,\r', 'a,,b', 'q(v5', 'q(v5)', 'w(p1) ', ' lead', '.', '', 'a. b. c. d. e. f. g. h. i. j. k. l. m. n. o. p. q. r. s. t. u', ' '.join('w%d' % i for i in range(40)), 'a. ' * 40, 'b, ' * 15 + 'z z z z', '(t50) (s10 e20) boo(v10)']
def buf(e, s, n=0x400): a = e.alloc(n); e.w(a + 4, s.encode() + b'\0'); return a + 4
def _parse(e): return [e.r.random() < 0.97 and buf(e, e.r.choice(SENT))]
def _dir(e): return [e.alloc(64), e.cstr(e.r.choice(['plain word', 'dir/word one', 'a/b/word', '/x', 'x/', 'q', '/']))]
WPAR = ['word', 'word(p90)', 'word(v5 p1 s2 e3 t4)', '(p90 v80)', '(e50 s1 t9)', 'x(v123456789)', 'x(p)', 'x(p12a v3)', 'x(zz)', 'x)', 'x()', '()', 'w(v5,p7)', 'w(v1(p2))', 'w(v 5 p6)', 'x(1 v2)']
def _par(e): e.wi(0x52725C, *[e.r.randrange(1, 100) for _ in range(9)]); return [buf(e, e.r.choice(WPAR)), e.alloc(36), B(e)]
def rows(e):
    p = e.r.choice([0.0, 0.5, 0.9, 1.0])
    for i in range(16): e.wu(0x5D8F60 + 0x480 * i, B(e, p) * 5)
def _free(e): rows(e); return []
def _single(e):
    rows(e)
    for i in range(16): e.ignore(0x5D8F40 + 0x480 * i + 16, 4)      # cbtrim: the original stores an uninitialised stack word
    c = e.alloc(64); e.wu(c, 0x1234); return [c, e.r.randrange(50, 150)]
def sentences(e):
    l = [('ALARM', 'alarm one. two'), ('HG_GREN0', '  \tclik(p120) grenade'), ('hg_gren1', ''), ('zz', 'x'), ('BIG', 'q' * 520), ('BIG2', 'dir/' + ('r' * 19 + ' ') * 25 + 'r' * 7), ('P', '(p80 v70) dir/sub/x(e50) (v10) y, z'), ('M', 'a b')]
    n = e.r.randrange(0, len(l) + 1); e.r.shuffle(l); e.wi(0x55205C, n)
    for i, (a, b) in enumerate(l[:n]): x = e.alloc(len(a) + len(b) + 2); e.w(x, (a + '\0' + b + '\0').encode()); e.wu(0x5DF780 + 4 * i, x)
def name(e): return e.r.choice(['ALARM', 'alarm', 'HG_GREN0', 'HG_GREN1', 'ZZ', 'nope', '#3', '#0', '#zz', 'P', 'BIG', 'BIG2', 'P', 'P', 'M', ''])
def seq(e): x = e.alloc(16); e.wu(x, e.cstr('radio/seq one, two')); e.stub('SequenceGetSentenceByIndex', lambda a: x if a[0] in (3, 0) else 0)
def _look(e): sentences(e); seq(e); return [e.cstr(name(e)), B(e) and e.alloc(4)]
def _load(e):
    sentences(e); seq(e); e.stub('S_Play3D'); e.stub('S_Play2D'); e.stub('S_FindName', 0x77, lambda e, a: e.u.mem_write(a[1], struct.pack('<I', 1)) if a[1] else 0)
    c = e.alloc(64); e.f(c + 0x20, *vec(e)); e.wi(c + 0x30, 200); return [e.r.random() < 0.97 and e.cstr(name(e)), c, B(e)]
def _shut(e): libc(e); sentences(e); return []
FILE = ['// c\nA one two\nB  x, y\n', 'AA b', 'AA', '\r\n\t  Q w\r\nR e', '', '//x', '/', 'Z \n', 'n v\n/ c\n\n\nm u\r\n', ' ', 'TOKEN', '\n']
def _read(e):
    libc(e); sentences(e); s = e.r.choice(FILE).encode(); big = e.r.random() < 0.03
    if big: s = b'a b\n' * 1600
    a = e.alloc(len(s) + 8); e.w(a, s + b'\0'); ok = e.r.random() < 0.95
    e.stub('COM_LoadFileForMe', ok and a, lambda e, x: e.u.mem_write(x[1], struct.pack('<I', len(s)))); return []
CASES = [case('S_FindName', _find, n=400), case('S_PrecacheSound', _pre), case('S_StartDynamicSound', _dyn, n=600), case('S_StartStaticSound', _stat, n=400), case('SND_InitMouth', _mouth), case('VOX_ParseString', _parse), case('VOX_GetDirectory', _dir, n=60), case('VOX_ParseWordParams', _par, n=300), case('VOX_GetFreeSentence', _free), case('VOX_MakeSingleWordSentence', _single), case('VOX_LoadSound', _load, n=300), case('VOX_ReadSentenceFile', _read, n=300), case('VOX_Shutdown', _shut, n=30), case('VOX_LookupString', _look, n=300)]
