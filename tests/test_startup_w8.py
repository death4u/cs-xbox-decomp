"""w8: the start-up chain (game main, file system set-up, init tracker, command line)"""
import struct, zlib
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, cstr, post, canon
from w8util import W8Stubs
from w3lib import sym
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
    for i in range(64): wr(u, FS + 0x10 + 4 * i, "I", fake(i))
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
    s = Strs(u); W8Stubs(u).own(0x0422A0, ['s0'], 'Cvar_RegisterVariable')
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
    st.add(0x108340, []).add(0x110280, ['ebx$'])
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
# ---- sys_init_w8.c
def _memdp(r, u):
    s = Strs(u); wr(u, 0x552314, 'i', r.randrange(0, 4)); W8Stubs(u).add(0x040790, ['s0$', 's1$'])
    return [r.randrange(0, 4), s.add('zone %d: %s(%d)\n'), r.randrange(100), s.add('x')]
CASES.append(dict(orig=0x0C8690, new='Mem_DPrintf', args=_memdp, orig_regs={'ecx': 0}, out=[logout(2)], n=50))
MDP = (0x0C8690, ['ecx', 's0$', 's1', 's2'], 'Mem_DPrintf', ['s0', 's1$', 's2', 's3'])
def _zmalloc(r, u):
    st = heap(W8Stubs(u), u); u.mem_write(HEAP + 0x10, bytes(r.randrange(1, 256) for _ in range(0x80)))
    st.own(*MDP); wr(u, 0x552318, 'i', r.randrange(50))
    return [r.randrange(0, 0x40)]
CASES.append(dict(orig=0x0C8E90, new='Z_Malloc', args=_zmalloc, orig_regs={'eax': 0}, ret='eax', out=[(HEAP, 0x90, 'bytes'), (0x552318, 4, 'bytes'), logout(4)], n=100))
def _setbind(r, u):
    s = Strs(u); st = W8Stubs(u)
    for k in (27, 13, 200): wr(u, 0x6CABE0 + 4 * k, 'I', r.choice([0, s.add('cancelselect'), s.add('+attack'), s.add('cancel')]))
    HB = HEAP + 0x100; u.mem_write(HB, b'\xAA' * 0x40)
    st.own(0x0C8690, ['ecx', 's0$', 's1'], 'Mem_DPrintf', ['s0', 's1$', 's2']).own(0x0C8E90, ['eax'], 'Z_Malloc', ['s0'], eax=HB).add(0x22C609, ['s0'])
    wr(u, 0x552318, 'i', r.randrange(50))
    return [r.choice([27, 13, 200, -1]), s.add(r.choice(['cancelselect', '+attack', '', 'toggleconsole']))]
CASES.append(dict(orig=0x065D20, new='Key_SetBinding', args=_setbind, orig_regs={'ebx': 0, 'eax': 1}, out=[(0x6CABE0, 0x400, 'bytes'), (HEAP + 0x100, 0x40, 'bytes'), (0x552318, 4, 'bytes'), logout(6)], n=200))
def _floattime(r, u):
    s = Strs(u); argv(r, u, s, ['-starttime', '12.5', '-game', 'x'])
    W8Stubs(u).add(0x0AC240, [], st0=1.0).add(0x03DD30, ['ecx$'], st0=r.uniform(0, 1000))
    return []
CASES.append(dict(orig=0x0AC360, new='Sys_InitFloatTime', args=_floattime, out=[(0x551FA0, 16, 'bytes'), logout(3)], n=100))
def _sysinit(r, u):
    st = W8Stubs(u); wr(u, 0x3210C8, 'I', fake(50)); wr(u, 0x551FC0, 'i', r.choice([0, 1]))
    f = r.choice([3579545, 733333333, 1 << 33, (5 << 32) + 12345, 1000000, 2000000, 2000001, 0])
    def qpf(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; uc.mem_write(p, struct.pack('<Q', f)); return 1 if f else 0
    st.add(fake(50), ['s0'], retn=4).add(0x200E3D, [], retn=4, fn=qpf).add(0x0AC090, ['s0$']).own(0x0AC360, [], 'Sys_InitFloatTime')
    return []
CASES.append(dict(orig=0x0AD190, new='Sys_Init', args=_sysinit, out=[(0x5EF100, 0x10, 'bytes'), (0x5EF268, 4, 'bytes'), (0x551FC0, 4, 'bytes'), logout(4)], n=100))
def _sysmem(r, u):
    s = Strs(u); argv(r, u, s, ['-heapsize', '32000', 'x']); W8Stubs(u).add(0x200E51, ['s0*4'], retn=4)
    return []
CASES.append(dict(orig=0x0AD310, new='Sys_InitMemory', args=_sysmem, out=[(0x6CE0C0, 0x18, 'bytes'), logout(2)], n=50))
def _sysauth(r, u):
    s = Strs(u); argv(r, u, s, ['-comm', 'my.lst', 'x']); W8Stubs(u).add(0x0AC190, ['s0$']); wr(u, 0x5EF670, 'i', r.choice([0, 1]))
    return []
CASES.append(dict(orig=0x0AD380, new='Sys_InitAuthentication', args=_sysauth, out=[logout(2)], n=50))
def fs2(u, st):
    fs(u, st)
    st.add(fake(38), ['ecx', 's0$'], retn=4).add(fake(47), ['s0'], retn=4).add(fake(45), ['s0'], retn=4).add(fake(41), ['s0$', 's1'], retn=8)
    C2 = FS + 0x200; wr(u, 0x438C2C, 'I', C2); wr(u, C2, 'I', C2 + 0x10); wr(u, C2 + 0x18, 'I', fake(60)); st.add(fake(60), ['ecx', 's0$'], retn=4)
def _initgame(r, u):
    s = Strs(u); st = W8Stubs(u); fs2(u, st)
    argv(r, u, s, ['-steam', '+fs_preload', '1', '0', '-game'])
    u.mem_write(0x7481E0, r.choice([b'cstrike\0', b'd:/x/valve.dir\0']))
    wr(u, 0x377E38 + 12, 'f', r.choice([0.0, 0.0, 1.0]))
    hi = r.random() < 0.8
    st.own(0x0B10A0, ['s0', 's1$', 's2$', 's3'], 'CInitTracker_Init', retn=0x10).own(0x0AD190, [], 'Sys_Init')
    st.add(0x22D890, ['s0'], eax=r.choice([1072000000, 500, -500, 1000, -1000, 0, 999, -2000]))
    st.own(0x0AD310, [], 'Sys_InitMemory').own(0x0AFC00, [], 'Sys_CheckMMX', eax=1)
    st.add(0x056A70, ['eax', 'ebx', 'edi', 'esi$', 's0$'], eax=r.choice([0, 1, 1, 1]))
    st.own(0x05D9E0, ['eax'], 'Host_Init', ['s0'], fn=lambda uc, rg, esp: uc.mem_write(0x551D7C, struct.pack('<i', 1 if hi else 0)))
    st.own(0x0AD380, [], 'Sys_InitAuthentication').add(0x041F90, ['s0', 's1$'])
    return [r.choice([0, 1]), s.add('-dev +map de_dust'), 0x1234]
SIG_OUT = [(0x5255C8, 4, 'bytes'), (0x5EF670, 4, 'bytes'), (0x551D7C, 4, 'bytes'), (0x5EF280, 0x238, 'bytes'), (0x551EC0, 4, 'bytes'),
           (0x5EF0F8, 4, 'bytes'), (0x5EF674, 4, 'bytes'), (0x4E50AC, 4, 'bytes'), (0x551FB8, 4, 'bytes'), logout(0x14)]
CASES.append(dict(orig=0x0AD540, new='Sys_InitGame', args=_initgame, orig_regs={'ecx': 0}, ret='eax', out=SIG_OUT, n=200))
def _engload(r, u):
    s = Strs(u); st = W8Stubs(u); E = OUT + 0x300; G = OUT + 0x380
    wr(u, E, 'I', E + 0x10); wr(u, E + 0x10 + 0xC, 'I', fake(70)); st.add(fake(70), ['ecx', 's0'], retn=4)
    wr(u, 0x379FAC, 'I', G); wr(u, G, 'I', G + 0x10); wr(u, G + 0x10 + 0x18, 'I', fake(71)); st.add(fake(71), ['ecx'], eax=0x4321)
    st.own(0x0AD540, ['ecx', 's0$', 's1'], 'Sys_InitGame', ['s0', 's1$', 's2'], eax=r.choice([0, 1]))
    st.own(0x03B970, ['edi$'], 'Cbuf_AddText', ['s0$']).add(0x03BB50, []).own(0x065D20, ['ebx', 'eax$'], 'Key_SetBinding', ['s0', 's1$'])
    return [E, r.choice([0, 1, 0x101]), s.add('d:'), s.add('-dev')]
CASES.append(dict(orig=0x0AED30, new='CEngine_Load', args=_engload, orig_regs={'ecx': 0}, ret='eax_lo8', out=[logout(6)], n=50))
# ---- host_init_w8.c
XB = 0x55231C
def _addblock(r, u):
    st = W8Stubs(u).add(0x0AC090, ['s0$'])
    B = OUT + 0x100; wr(u, OUT, 'II', 0, 0)
    for i in range(4): wr(u, XB + 8 * i, 'II', 0, 0)
    li = r.randrange(4)
    if r.random() < 0.6: wr(u, B + 0x40, 'iiII', 5, 0, 0, 0); wr(u, XB + 8 * li, 'II', B + 0x40, B + 0x40)
    u.mem_write(B, bytes(r.randrange(256) for _ in range(16)))
    return [B, XB + 8 * li if r.random() < 0.9 else OUT]
CASES.append(dict(orig=0x0C86F0, new='X_AddBlockToListTail', args=_addblock, orig_regs={'esi': 0, 'edi': 1}, out=[(XB, 0x20, 'bytes'), (OUT + 0x100, 0x50, 'bytes'), logout(2)], n=100))
OWN = {0x0C9220: 'Memory_Init', 0x03B900: 'Cbuf_Init', 0x03C560: 'Cmd_Init', 0x05D710: 'CheckGore'}
HI_VOID = [0x0C9220, 0x101DE0, 0x05BE30, 0x03B900, 0x03C560, 0x0B6710, 0x03E0D0, 0x05BA60, 0x0662B0, 0x040650, 0x0433B0, 0x06D530, 0x0461F0,
           0x0A2090, 0x05D7B0, 0x04F0C0, 0x0568E0, 0x0B54B0, 0x01C5D0, 0x046E30, 0x0559F0, 0x04F640, 0x101AE0, 0x02BA10, 0x0B6E40, 0x05D710]
def _hostinit(r, u):
    s = Strs(u); st = W8Stubs(u)
    P = OUT + 0x600; argv(r, u, s, ['-lockscoreboard', '-console', '-toconsole', '-dev', 'x'], base=OUT + 0x700)
    wr(u, P, 'IIiIIi', s.add('d:'), 0, r.randrange(1, 6), OUT + 0x700, 0, 0x400)
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 1])); wr(u, 0x37B0EC, 'i', r.choice([0, 1]))
    for i in range(4): wr(u, XB + 8 * i, 'II', 0, 0)
    if r.random() < 0.5: wr(u, OUT + 0x500, 'iiII', 0x77, 0, 0, 0); wr(u, XB + 8, 'II', OUT + 0x500, OUT + 0x500)
    for a in HI_VOID:
        if a in OWN: st.own(a, [], OWN[a])
        else: st.add(a, [])
    PAL = OUT + 0x1000; u.mem_write(PAL, bytes(r.randrange(256) for _ in range(0x300)))
    st.own(0x0422A0, ['s0'], 'Cvar_RegisterVariable').add(0x041F90, ['s0', 's1$']).own(0x0421F0, ['s0$', 's1'], 'Cvar_SetValue').own(0x03C760, ['s0$', 's1'], 'Cmd_AddCommand')
    st.add(0x03F540, ['s0$', 's1', 's2'], eax=0 if r.random() < 0.05 else PAL).add(0x0AC090, ['s0$'])
    hk = lambda uc, rg, esp: HEAP + (0x10000 if (rg['eax'] if rg is not None else 0) == 0x9000 else 0)
    st.add(0x0C8EE0, ['eax'], fn=hk, rid=99); st.add(sym('Hunk_Alloc'), ['s0'], rid=99, fn=lambda uc, rg, esp: HEAP + (0x10000 if struct.unpack('<I', uc.mem_read(esp + 4, 4))[0] == 0x9000 else 0))
    st.add(0x074830, ['s0']).own(0x041F20, ['s0$'], 'Cvar_FindVar', eax=r.choice([0, 0x377770]))
    st.add(0x03B9D0, ['eax$']).add(0x22D86A, ['s0'], eax=r.choice([OUT + 0x540, 0]))
    st.own(0x0C86F0, ['esi', 'edi'], 'X_AddBlockToListTail', ['s0', 's1'])
    wr(u, 0x551D7C, 'i', 0)
    return [P]
HI_OUT = [logout(0x50), (0x6CE040, 8, 'bytes'), (0x6CE0C0, 0x18, 'bytes'), (0x748528, 4, 'bytes'), (0x7482E4, 4, 'bytes'),
          (0x551D90, 4, 'bytes'), (0x551928, 4, 'bytes'), (0x4253F0, 0x400, 'bytes'), (0x43EB9C, 0x14, 'bytes'), (0x6CE0A0, 4, 'bytes'),
          (HEAP, 0x800, 'bytes'), (0x5518C0, 4, 'bytes'), (0x5526B4, 4, 'bytes'), (0x5DD740, 8, 'bytes'), (0x5D8F40, 0x4800, 'bytes'),
          (0x438A20, 4, 'bytes'), (OUT + 0x500, 0x50, 'bytes'), (XB, 0x20, 'bytes'), (0x6CE0D8, 4, 'bytes'), (0x5EF7A0, 4, 'bytes'),
          (0x6CE234, 4, 'bytes'), (0x551D7C, 4, 'bytes')]
CASES.append(dict(orig=0x05D9E0, new='Host_Init', args=_hostinit, orig_regs={'eax': 0}, ret='eax', out=HI_OUT, n=150))
# ---- cvar_w8.c
CV = OUT + 0x2000; NAMES = ['developer', 'console', 'chase_up', 'Chase_back', 'net_log', 'gl_ztrick', 'vid_d3d', 'a', 'zz', 'sv_gravity', 'sv_', '_x']
def cvars(r, u, s, n=None):
    """a sorted cvar array (0x434A20) of n cvars at CV (0x20 each) linked in name order (cvar_vars)"""
    names = r.sample(NAMES, r.randrange(0, 8) if n is None else n)
    names.sort(key=lambda x: x.lower())
    for i, nm in enumerate(names):
        wr(u, CV + 0x20 * i, 'IIifI', s.add(nm), s.add('%d' % i), 0, float(i), CV + 0x20 * (i + 1) if i + 1 < len(names) else 0)
        wr(u, 0x434A20 + 4 * i, 'I', CV + 0x20 * i)
    wr(u, 0x551928, 'I', len(names)); wr(u, 0x551924, 'I', CV if names else 0)
    return names
def _lbound(r, u):
    s = Strs(u); n = cvars(r, u, s); k = OUT + 0x10; wr(u, k, 'I', s.add(r.choice(NAMES + ['b', 'DEVELOPER', '~'])))
    return [0x434A20, 0x434A20 + 4 * len(n), k, 0]
CASES.append(dict(orig=0x042BA0, new='Cvar_LowerBound', args=_lbound, orig_regs={'ecx': 0, 'eax': 1}, ret='eax', n=300))
def _findvar(r, u):
    s = Strs(u); cvars(r, u, s); wr(u, 0x3785E0, 'I', fake(80)); W8Stubs(u).add(fake(80), [])
    return [s.add(r.choice(NAMES + ['b', 'DEVELOPER', 'chase', '']))]
CASES.append(dict(orig=0x041F20, new='Cvar_FindVar', args=_findvar, ret='eax', out=[logout(1)], n=300))
CVOUT = [(0x434A20, 0x40, 'bytes'), (0x551924, 8, 'bytes'), (CV, 0x200, 'bytes'), (HEAP, 0x100, 'bytes')]
def _register(r, u):
    s = Strs(u); cvars(r, u, s); st = W8Stubs(u)
    wr(u, HEAP, 'I', HEAP + 0x10)
    def zm(uc, rg, esp, own=False):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0] if own else rg['eax']
        p = struct.unpack('<I', uc.mem_read(HEAP, 4))[0]; uc.mem_write(HEAP, struct.pack('<I', p + 0x20)); uc.mem_write(p, b'\x55' * n); return p
    st.add(0x0C8E90, ['eax'], fn=zm, rid=0); st.add(sym('Z_Malloc'), ['s0'], fn=lambda uc, rg, esp: zm(uc, rg, esp, True), rid=0)
    st.add(0x040790, ['s0$', 's1$']).own(0x03C9D0, ['edi$'], 'Cmd_Exists', ['s0$'], eax=1 if r.random() < 0.1 else 0)
    if r.random() < 0.05: wr(u, 0x551928, 'I', 0x1000)
    V = CV + 0x1E0; wr(u, V, 'IIifI', s.add(r.choice(NAMES + ['b', 'DEVELOPER', 'new_var', '0first'])), s.add(r.choice(['1', '0.5', 'abc', ''])), 0, 0.0, 0)
    return [V]
CASES.append(dict(orig=0x0422A0, new='Cvar_RegisterVariable', args=_register, out=CVOUT + [logout(4)], n=300))
def _setvalue(r, u):
    s = Strs(u); st = W8Stubs(u); wr(u, 0x378554, 'I', fake(81)); st.add(fake(81), [])
    st.own(0x041F20, ['s0$'], 'Cvar_FindVar', eax=r.choice([0, CV])).add(0x041F90, ['s0', 's1$'])
    def snp(uc, rg, esp):   # the CRT's %f reaches a debug break in the emulator: format here
        b, n, f = struct.unpack('<III', uc.mem_read(esp + 4, 12)); f = cstr(uc, f)
        out = (b'%d' % struct.unpack('<i', uc.mem_read(esp + 16, 4))[0]) if f == b'%d' else (b'%f' % struct.unpack('<d', uc.mem_read(esp + 16, 8))[0])
        uc.mem_write(b, out[:n - 1] + b'\0'); return len(out)
    st.add(0x22CB64, ['s1', 's2$'], fn=snp)
    return [s.add('developer'), f2i(r.choice([1.0, 0.0, -3.0, 0.5, 1e-7, 2.9999999, 123456.78, -0.25, r.uniform(-1000, 1000)]))]
CASES.append(dict(orig=0x0421F0, new='Cvar_SetValue', args=_setvalue, out=[logout(3)], n=300))
# ---- cmd_w8.c
def _cbufinit(r, u):
    st = W8Stubs(u); st.add(0x22D86A, ['s0'], eax=HEAP); u.mem_write(HEAP, b'\x33' * 0x4010)
    st.own(0x0C86F0, ['esi', 'edi'], 'X_AddBlockToListTail', ['s0', 's1'])
    post(lambda u: canon(u, 0x748660))
    return []
CASES.append(dict(orig=0x03B900, new='Cbuf_Init', args=_cbufinit, out=[(0x748660, 0x14, 'bytes'), (HEAP, 0x4010, 'bytes'), logout(3)], n=5))
CMDN = ['exec', 'echo', 'alias', 'wait', 'cmdlist', 'Exec', 'map', 'zz', 'a']
def cmds(r, u, s):
    n = r.sample(CMDN, r.randrange(0, 6)); n.sort(key=lambda x: x.lower()); C = OUT + 0x3000
    for i, nm in enumerate(n): wr(u, C + 0x10 * i, 'IIIi', C + 0x10 * (i + 1) if i + 1 < len(n) else 0, s.add(nm), 0x1000 + i, 0)
    wr(u, 0x5518E4, 'I', C if n else 0)
def _cmdexists(r, u):
    s = Strs(u); cmds(r, u, s); return [s.add(r.choice(CMDN + ['ex', 'exec2', '']))]
CASES.append(dict(orig=0x03C9D0, new='Cmd_Exists', args=_cmdexists, orig_regs={'edi': 0}, ret='eax', n=200))
def _addcmd(r, u):
    s = Strs(u); cmds(r, u, s); st = W8Stubs(u)
    wr(u, 0x551D7C, 'i', 1 if r.random() < 0.05 else 0)
    V = OUT + 0x10; wr(u, V, 'II', 0, s.add(r.choice(['', '', 'x'])))
    st.add(0x0AC090, ['s0$']).own(0x041F20, ['s0$'], 'Cvar_FindVar', eax=r.choice([0, 0, V])).add(0x040790, ['s0$', 's1$'])
    st.add(0x22D86A, ['s0'], eax=HEAP); u.mem_write(HEAP, b'\x33' * 0x20)
    st.own(0x0C86F0, ['esi', 'edi'], 'X_AddBlockToListTail', ['s0', 's1'])
    return [s.add(r.choice(CMDN + ['b', 'map2', '0', 'ZZZ'])), 0x4444]
CASES.append(dict(orig=0x03C760, new='Cmd_AddCommand', args=_addcmd, out=[(0x5518E4, 4, 'bytes'), (OUT + 0x3000, 0x60, 'bytes'), (HEAP, 0x20, 'bytes'), logout(5)], n=300))
def _cmdinit(r, u):
    W8Stubs(u).own(0x03C760, ['s0$', 's1'], 'Cmd_AddCommand'); return []
CASES.append(dict(orig=0x03C560, new='Cmd_Init', args=_cmdinit, out=[logout(8)], n=2))
def _meminit(r, u):
    s = Strs(u); argv(r, u, s, ['-zone', '1024', 'x'])
    W8Stubs(u).own(0x03C760, ['s0$', 's1'], 'Cmd_AddCommand').add(0x0AC090, ['s0$']); return []
CASES.append(dict(orig=0x0C9220, new='Memory_Init', args=_meminit, out=[logout(9)], n=50))
def _hunkalloc(r, u):
    st = W8Stubs(u); st.add(0x22D86A, ['s0'], eax=HEAP); u.mem_write(HEAP, b'\x33' * 0x60)
    st.own(0x0C86F0, ['esi', 'edi'], 'X_AddBlockToListTail', ['s0', 's1'])
    return [r.randrange(0, 0x40)]
CASES.append(dict(orig=0x0C8EE0, new='Hunk_Alloc', args=_hunkalloc, orig_regs={'eax': 0}, ret='eax', out=[(HEAP, 0x60, 'bytes'), logout(3)], n=60))
def _gore(r, u):
    W8Stubs(u).own(0x0421F0, ['s0$', 's1'], 'Cvar_SetValue'); return []
CASES.append(dict(orig=0x05D710, new='CheckGore', args=_gore, out=[logout(5)], n=2))
def _addtext(r, u):
    s = Strs(u); B = OUT + 0x4000; u.mem_write(B, b'\x11' * 0x40)
    wr(u, 0x748660, 'IHHIii', s.add('cmd_text'), 0, 0, B, 0x40, r.choice([0, 5, 30, 0x3F]))
    W8Stubs(u).add(0x040790, ['s0$'])
    return [s.add(r.choice(['exec config.cfg\n', 'map de_dust\n', '', 'x' * 20]))]
CASES.append(dict(orig=0x03B970, new='Cbuf_AddText', args=_addtext, orig_regs={'edi': 0}, out=[(0x748660, 0x14, 'bytes'), (OUT + 0x4000, 0x40, 'bytes'), logout(2)], n=100))
