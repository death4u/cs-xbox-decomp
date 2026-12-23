"""w8: the start-up chain (game main, file system set-up, init tracker, command line)"""
import struct, zlib
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, cstr, post, canon
from w8util import W8Stubs
S = SCRATCH + 0x10000           # strings
HEAP = SCRATCH + 0x40000        # stub heap
OUT = SCRATCH + 0x20000
WORDS = ['-game', '-basedir', '+map', '-dev', '-console', 'cstrike', 'valve', '+test', '-toconsole', 'de_dust', 'x/', 'a\\']
class Strs:
    def __init__(self, u, base=S): self.u = u; self.p = base
    def add(self, s):
        if isinstance(s, str): s = s.encode()
        a = self.p; self.u.mem_write(a, s + b'\0'); self.p += (len(s) + 4) & ~3; return a
def heap(st, u, fail=0.0, r=None):
    """malloc / realloc stubs: a bump allocator in HEAP (block sizes logged)"""
    wr(u, HEAP, 'I', HEAP + 0x10)
    def m(uc, regs, esp, re=False):
        if r and r.random() < fail: return 0
        n = struct.unpack('<I', uc.mem_read(esp + (8 if re else 4), 4))[0]
        p = struct.unpack('<I', uc.mem_read(HEAP, 4))[0]
        if re:
            old = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
            uc.mem_write(p, bytes(uc.mem_read(old, min(n, 0x100))))
        uc.mem_write(HEAP, struct.pack('<I', p + ((n + 15) & ~15)))
        return p
    st.add(0x22D86A, ['s0'], fn=m).add(0x22E1E7, ['s0', 's1'], fn=lambda uc, rg, esp: m(uc, rg, esp, True))
    return st
def argv(r, u, s, words=WORDS, base=OUT + 0x800):
    n = r.randrange(1, 8)
    v = [s.add('cs.xbe')] + [s.add(r.choice(words)) for _ in range(n - 1)]
    if r.random() < 0.1 and n > 1: v[r.randrange(1, n)] = 0
    for i, a in enumerate(v): wr(u, base + 4 * i, 'I', a)
    wr(u, 0x748528, 'i', n); wr(u, 0x7482E4, 'I', base)
CASES = []
def _stristr(r, u):
    s = Strs(u)
    hay = ''.join(r.choice('abcAB+-xyz ') for _ in range(r.randrange(0, 30)))
    sub = r.choice(['+ab', 'AB', 'x', 'zzz', '+sxwadlog', hay[3:6] or 'q'])
    if r.random() < 0.2: hay += '+SxWadLog'
    return [s.add(hay) if r.random() > 0.05 else 0, s.add(sub)]
CASES.append(dict(orig=0x0C9F50, new='Q_stristr', args=_stristr, orig_regs={'eax': 0, 'ebx': 1}, ret='eax', n=400))
def _launchdata(r, u):
    wr(u, 0x552080, 'ii', r.choice([0, 0, 1, 2]), r.choice([0, 0, 0x490])); return []
CASES.append(dict(orig=0x0BF010, new='GetLaunchData', args=_launchdata, ret='eax', n=50))
VEC = OUT
def _grow(r, u):
    st = heap(W8Stubs(u), u)
    wr(u, VEC, 'IiiiI', r.choice([0, HEAP + 0x8000]), r.randrange(0, 5), r.choice([0, 0, 1, 3]), r.randrange(0, 5), 0)
    return [VEC, r.randrange(1, 4)]
CASES.append(dict(orig=0x0B1290, new='InitVec_Grow', args=_grow, orig_regs={'esi': 0, 'edi': 1}, out=[(VEC, 0x14, 'bytes'), logout(8)], n=200))
TRK = OUT + 0x100
def tracker(r, u, s, fill=True):
    """a CInitTracker at TRK with random lists of initfunc_t (shutdown names from a small set)"""
    u.mem_write(TRK, b'\0' * 0x60)
    p = OUT + 0x400
    for l in range(4):
        n = r.randrange(0, 4) if fill else 0
        arr = p; p += 0x20
        for i in range(n):
            f = p; p += 0x28
            u.mem_write(f, b'\0' * 0x28)
            wr(u, f, 'IIii', s.add('I%d' % r.randrange(3)), s.add(r.choice(['Sys_Shutdown()', 'Host_Shutdown()', 'X()'])), r.choice([0, 1, 1, 2]), i)
            u.mem_write(f + 0x10, bytes([r.choice([0, 0, 1])]))
            wr(u, arr + 4 * i, 'I', f)
        wr(u, TRK + 4 * l, 'i', n)
        wr(u, TRK + 0x10 + 0x14 * l, 'IiiiI', arr if (n or r.random() < 0.5) else 0, n + r.randrange(0, 2), 0, n, 0)
TRK_OUT = [(TRK, 0x60, 'bytes'), (OUT + 0x400, 0x400, 'bytes')]
def _tinit(r, u):
    s = Strs(u); tracker(r, u, s); heap(W8Stubs(u), u)
    return [TRK, s.add('Foo_Init()'), s.add('Foo_Shutdown()'), r.randrange(4)]
CASES.append(dict(orig=0x0B10A0, new='CInitTracker_Init', args=_tinit, out=TRK_OUT + [(HEAP, 0x100, 'bytes'), logout(8)], n=200))
def _tshut(r, u):
    s = Strs(u); tracker(r, u, s); W8Stubs(u).add(0x0AC190, ['s0$', 's1$'])
    return [TRK, s.add(r.choice(['Sys_Shutdown()', 'host_shutdown()', 'X()', 'Y()'])), r.randrange(4)]
CASES.append(dict(orig=0x0B1130, new='CInitTracker_Shutdown', args=_tshut, orig_regs={'ebx': 2}, out=TRK_OUT + [logout(4)], n=300))
def _fscreate(r, u):
    st = W8Stubs(u); k = r.random()
    st.add(0x22D86A, ['s0'], eax=0 if k < 0.2 else HEAP).add(0x110420, ['eax'], fn=lambda uc, rg, esp: rg['eax'])
    return []
CASES.append(dict(orig=0x046730, new='FileSystem_Create', args=_fscreate, ret='eax_lo8', out=[(0x438C28, 8, 'bytes'), (HEAP, 4, 'bytes'), logout(3)], n=30))
def _checkparm(r, u):
    s = Strs(u); argv(r, u, s)
    return [s.add(r.choice(WORDS + ['-nosound', '']))]
CASES.append(dict(orig=0x03F160, new='COM_CheckParm', args=_checkparm, orig_regs={'edi': 0}, ret='eax', n=300))
def _filebase(r, u):
    s = Strs(u)
    p = ''.join(r.choice(['dir/', 'a\\', 'file', '.bsp', '.', 'x']) for _ in range(r.randrange(0, 6)))
    return [s.add(p), OUT]
CASES.append(dict(orig=0x03EED0, new='COM_FileBase', args=_filebase, orig_regs={'edi': 0, 'ebx': 1}, out=[(OUT, 0x40, 'bytes')], n=300))
def _parmval(r, u):
    s = Strs(u); argv(r, u, s)
    return [s.add(r.choice(['-game', '-basedir', '+map'])), r.choice([0, s.add('valve'), s.add('dir/')]), OUT]
CASES.append(dict(orig=0x03F970, new='COM_ParmValueByName', args=_parmval, orig_regs={'edi': 0, 'esi': 1, 'ebx': 2}, out=[(OUT, 0x40, 'bytes')], n=300))
FS = OUT + 0x200
def fs(u, st):
    wr(u, 0x438C28, 'I', FS); wr(u, FS, 'I', FS + 0x10)
    for i in range(16): wr(u, FS + 0x10 + 4 * i, 'I', fake(i))
    st.add(fake(3), ['ecx']).add(fake(4), ['ecx', 's0$', 's1$'], retn=8)
def _setgamedir(r, u):
    s = Strs(u); fs(u, W8Stubs(u)); u.mem_write(0x438A28, b'd:\0')
    b = s.add(r.choice(['valve', 'cstrike', 'CSTRIKE']))
    return [b, r.choice([0, s.add('cstrike'), s.add('valve')])]
CASES.append(dict(orig=0x046770, new='FileSystem_SetGameDirectory', args=_setgamedir, orig_regs={'edi': 0, 'esi': 1}, ret='eax', out=[logout(8)], n=100))
def _fsinit(r, u):
    s = Strs(u); fs(u, W8Stubs(u)); u.mem_write(0x438A28, b'd:\0'); argv(r, u, s, ['-game', '-basedir', 'cstrike', 'valve', 'mod/', '+x'])
    return []
CASES.append(dict(orig=0x03FA00, new='FileSystem_Init', args=_fsinit, out=[logout(8), (0x7481E0, 0x40, 'bytes'), (0x748300, 4, 'bytes')], n=300))
def _xbetime(r, u):
    wr(u, 0x552060, 'i', r.choice([0, 1]))
    def gft(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 16, 4))[0]; uc.mem_write(p, struct.pack('<II', 0x12345678, r.randrange(1 << 32))); return 1
    W8Stubs(u).add(0x200193, ['s0$'], retn=4, eax=r.choice([0, 0xFFFFFFFF])).add(0x1FE8E5, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6'], retn=0x1C, eax=0x77) \
        .add(0x1FF17A, ['s0', 's1', 's2'], retn=0x10, fn=gft).add(0x1FF2F2, ['s0'], retn=4)
    return []
CASES.append(dict(orig=0x0BF290, new='Xbe_GetFileTime', args=_xbetime, out=[(0x552070, 8, 'bytes'), logout(5)], n=40))
CVARS = [0x371BA4, 0x377720, 0x377734, 0x37BF90, 0x37BFA4]
def _startcvars(r, u):
    s = Strs(u); W8Stubs(u).add(0x0422A0, ['s0'])
    c = ' '.join(w if '%' not in w else w % r.randrange(-3, 30) for w in [r.choice(['teampreference %d', 'mp_dedicated_server %d', 'mp_player_voting %d', 'bot_quota %d', 'bot_quota_match %d', '+map de_dust']) for _ in range(r.randrange(0, 5))])
    wr(u, 0x552068, 'I', s.add(c))
    return []
CASES.append(dict(orig=0x0BF340, new='StartupCvars_Register', args=_startcvars, out=[(a + 12, 4, 'f32') for a in CVARS] + [logout(6)], n=200))
def _relmap(r, u):
    st = heap(W8Stubs(u), u)
    k = r.random(); FP = OUT + 0x700
    data = r.choice([b'+map de_dust\r\nrest', b'+connect 1.2.3.4\n', b'', b'x' * 50, b'\n', b'line'])
    def fread(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(p, data); return len(data)
    st.add(0x22D56D, ['s0$', 's1$'], fn=lambda uc, rg, esp: 0 if k < 0.2 else FP if k > 0.4 or b'T:' not in cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]) else 0)
    st.add(0x22E0FF, ['s1', 's2', 's3'], fn=fread).add(0x22D75E, ['s0'])
    return []
CASES.append(dict(orig=0x0BEF10, new='ReadReleaseMapFile', args=_relmap, ret='eax', out=[(HEAP, 0x100, 'bytes'), logout(6)], n=100))
def _main(r, u):
    s = Strs(u); st = W8Stubs(u)
    res, typ = r.choice([0, 0, 0, 0x490, 5]), r.choice([0, 0, 0, 1, 2, 3])
    blk = bytearray(r.randrange(256) for _ in range(0xC00))
    struct.pack_into('<I', blk, 0, r.choice([0x646C3031, 0x646C3031, 1, 2, 5, 6, 0]))
    for o in (0x204, 0x204 + 0x204): struct.pack_into('<I', blk, o, r.choice([0, 0x646C3031, 1, 3, 9]))
    def gli(uc, rg, esp):
        a, b = struct.unpack('<II', uc.mem_read(esp + 4, 8))
        if res == 0: uc.mem_write(a, struct.pack('<I', typ)); uc.mem_write(b, bytes(blk))
        return res
    cmd = r.choice([0, 0, '+map de_dust', '+connect 10.0.0.1', '+test +SXWADLOG', 'teampreference 2 +autoexportresources', '+test'])
    cmdp = s.add(cmd) if cmd else 0
    st.add(0x108340, []).add(0x110280, [])
    st.own(0x0B10A0, ['s0', 's1$', 's2$', 's3'], 'CInitTracker_Init', retn=0x10)
    st.own(0x046730, [], 'FileSystem_Create', eax=r.choice([0, 1])).own(0x03FA00, [], 'FileSystem_Init')
    st.add(0x201372, ['s0$'], retn=4, eax=r.choice([0x800, 0x200])).add(0x20098D, ['s0'], retn=4)
    st.own(0x0BF290, [], 'Xbe_GetFileTime').add(0x22D580, []).add(0x0BA550, []).add(0x0BABF0, ['edx$'])
    st.add(0x201E35, ['s0', 's1'], retn=8, fn=gli).own(0x0BEF10, [], 'ReadReleaseMapFile', eax=cmdp)
    st.own(0x0BF340, [], 'StartupCvars_Register').add(0x0C2710, [])
    st.add(0x247A2D, ['s0', 's1', 's2'], retn=0xC, eax=r.choice([0, 0x80004005])).add(0x1066A0, ['s0'], retn=4).add(0x0BD7E0, ['s0'], retn=4)
    st.add(0x019820, []).add(0x0191F0, ['ebx']).add(0x0E4980, []).add(0x105550, ['ebx']).add(0x0E8610, [])
    st.add(0x0AD8A0, ['ecx$', 's0', 's1$', 's2$'], eax=r.randrange(5))
    post(lambda u: canon(u, 0x552068))
    return [0, 0, 0]
MAIN_OUT = [logout(0x20), (0x5259E0, 0xC00, 'bytes'), (0x552060, 4, 'bytes'), (0x552068, 4, 'bytes'), (0x552080, 0xC, 'bytes'),
            (0x552309, 1, 'bytes'), (0x552344, 1, 'bytes'), (0x5523B8, 8, 'bytes'), (0x371608, 4, 'bytes'), (0x551EFC, 4, 'bytes'),
            (0x552748, 1, 'bytes'), (0x551854, 4, 'bytes'), (0x3852F8, 4, 'bytes'), (0x552CEC, 8, 'bytes'), (0x552CFC, 8, 'bytes'),
            (0x438A28, 8, 'bytes'), (0x6CE0C0, 4, 'bytes')]
CASES.append(dict(orig=0x0BF470, new='CS_main', args=_main, ret='eax', out=MAIN_OUT, n=300))
