"""w40: delta.c (FindFieldIndex, TestDelta, encoders, description parsing, registry, stats) and COM_LoadFile"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, f2i, fake
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, HEAP_OUT
from w38util import Heap38
CASES = []
D = SCRATCH + 0x30000; P = SCRATCH + 0x31000; F = SCRATCH + 0x32000; T = SCRATCH + 0x33000; L = SCRATCH + 0x34000
NAMES = ['origin[0]', 'angles[1]', 'Health', 'modelindex', 'frame', '']
def rb(r, n): return bytes(r.randrange(256) for _ in range(n))
def stubs(u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); printf_stub(st, u, 0x0AC090); return st
def mkdelta(r, u, n=None):
    n = r.choice([0, 1, 4, 6]) if n is None else n; wr(u, D + 4, 'i', n); wr(u, D + 0x2C, 'I', P)
    for i in range(n):
        u.mem_write(P + 0x44 * i, rb(r, 0x44))
        u.mem_write(P + 0x44 * i + 4, (r.choice(NAMES) + '\0').encode().ljust(32, b'\0'))
    return n
def _fidx(r, u):
    s = Strs(u); stubs(u); mkdelta(r, u); return [D, s.add(r.choice(NAMES + ['ORIGIN[0]', 'health', 'nope']))]
CASES.append(dict(orig=0x043E50, new='DELTA_FindFieldIndex', args=_fidx, ret='eax', out=[PBUF_OUT], n=200))
TYPES = [1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80, 0x80000004, 0x80000001, 3, 0]
def _test(r, u):
    stubs(u); n = mkdelta(r, u, r.choice([0, 1, 3, 9, 12]))
    u.mem_write(F, rb(r, 0x100)); u.mem_write(T, rb(r, 0x100))
    for i in range(n):
        a = P + 0x44 * i; t = r.choice(TYPES); off = r.randrange(0, 0xC0)
        wr(u, a, 'I', t); wr(u, a + 0x24, 'i', off)
        if r.random() < 0.5: u.mem_write(T + off, bytes(u.mem_read(F + off, 8)))
        if t & 0x60: wr(u, F + (off & ~3), 'f', r.uniform(0, 30)); wr(u, T + (off & ~3), 'f', r.uniform(0, 30)); wr(u, a + 0x24, 'i', off & ~3)
        if t & 0x80:
            s1 = r.choice(['abc', 'ABC', '', 'abd', 'abcdef']); s2 = r.choice(['abc', 'abc', '', 'xbc', 'ab'])
            u.mem_write(F + off, s1.encode() + b'\0' * 8); u.mem_write(T + off, s2.encode() + b'\0')
    return [F, T, D]
CASES.append(dict(orig=0x043F80, new='DELTA_TestDelta', args=_test, ret='eax', out=[(P, 0x44 * 12, 'bytes'), PBUF_OUT], n=400))
def _enc(r, u):
    s = Strs(u); prev = 0
    for k in range(r.choice([0, 1, 3])):
        a = L + 0x20 * k; wr(u, a, 'III', prev, s.add(r.choice(['Player_Encode', 'Entity_Encode', 'x'])), 0x5000 + k); prev = a
    wr(u, 0x551940, 'I', prev)
    return [s.add(r.choice(['player_encode', 'Entity_Encode', 'none']))]
CASES.append(dict(orig=0x044FA0, new='DELTA_LookupEncoder', args=_enc, orig_regs={'ecx': 0}, ret='eax', n=100))
def _build(r, u):
    st = stubs(u); Heap38(st, u); prev = 0
    for k in range(r.choice([0, 1, 2, 5])):
        a = L + 0x100 * k; d = a + 0x10; wr(u, a, 'II', prev, d); u.mem_write(d, rb(r, 0x44)); prev = a
    wr(u, F, 'I', prev); return [F]
CASES.append(dict(orig=0x045020, new='DELTA_BuildFromLinks', args=_build, ret='eax', out=[(F, 4, 'bytes'), (L, 0x500, 'bytes'), HEAP_OUT(0x400), logout(16)], n=100))
def mkdefs(r, u, s, n=None):
    n = r.choice([0, 1, 4]) if n is None else n
    names = ['origin[0]', 'angles[0]', 'modelindex', 'msec', 'lerp_msec', 'Health']
    for i in range(n): wr(u, F + 8 * i, 'Ii', s.add(names[i % 6]), 4 * i + r.randrange(3))
    return n
def _off(r, u):
    s = Strs(u); stubs(u); n = mkdefs(r, u, s); return [n, F, s.add(r.choice(['ORIGIN[0]', 'msec', 'Health', 'nope']))]
CASES.append(dict(orig=0x045140, new='DELTA_FindOffset', args=_off, ret='eax', out=[PBUF_OUT], n=100))
def setstream(u, s, txt): wr(u, 0x5518F4, 'i', 0); u.mem_write(0x747DC0, b'\0' * 64); a = s.add(txt); wr(u, T, 'I', a); return a
def _ptype(r, u):
    s = Strs(u); stubs(u)
    setstream(u, s, r.choice(['DT_SIGNED | DT_FLOAT, 16', 'dt_byte , x', 'DT_TIMEWINDOW_8|DT_STRING|DT_ANGLE,', 'DT_SHORT DT_INTEGER DT_TIMEWINDOW_BIG ,', 'DT_FOO,', '', 'DT_BYTE']))
    wr(u, D, 'I', r.choice([0, 0x10, 0x80000000])); return [D, T]
CASES.append(dict(orig=0x0451E0, new='DELTA_ParseType', args=_ptype, orig_regs={'ebx': 0}, ret='eax', out=[(D, 4, 'bytes'), (T, 4, 'bytes'), (0x5518F4, 4, 'bytes'), PBUF_OUT], n=100))
FIELDS = ['( origin[0], DT_SIGNED | DT_FLOAT, 21, 8.0 ),', '( msec, DT_BYTE, 8, 1.0 )', '( angles[0], DT_ANGLE, 16, 1.5, 0.25 ),',
          '( Health DT_SHORT, 9, 2 ) }', '( nope, DT_INTEGER, 3, 1 ),', 'origin[0], DT_FLOAT, 2, 1)', '( lerp_msec, DT_BAD, 3, 1 ),', '( msec, DT_BYTE, 8, 1.0 x', '(']
def _pfield(r, u):
    s = Strs(u); stubs(u); n = mkdefs(r, u, s, 6)
    tok = r.choice(['DEFINE_DELTA', 'define_delta_post', 'DEFINE_DELTA_POST', 'DEFINE_X'])
    setstream(u, s, r.choice(FIELDS)); u.mem_write(0x747DC0, tok.encode() + b'\0')
    u.mem_write(D, rb(r, 0x44)); wr(u, L, 'II', 0, D)
    return [n, F, L, T]
CASES.append(dict(orig=0x045440, new='DELTA_ParseField', args=_pfield, orig_regs={'eax': 2, 'esi': 3}, ret='eax', out=[(D, 0x44, 'bytes'), (T, 4, 'bytes'), (0x5518F4, 4, 'bytes'), PBUF_OUT], n=300))
def _free(r, u):
    st = W8Stubs(u); st.add(0x22C609, ['s0']); wr(u, D, 'i', r.choice([0, 1])); wr(u, D + 0x2C, 'I', 0x1234)
    wr(u, F, 'I', r.choice([0, D, D])); return [r.choice([0, F, F, F])]
CASES.append(dict(orig=0x045670, new='DELTA_FreeDescription', args=_free, orig_regs={'esi': 0}, out=[(F, 4, 'bytes'), logout(4)], n=40))
def mkdeflist(r, u, s):
    prev = 0
    for k, nm in enumerate(r.sample(['entity_state_t', 'usercmd_t', 'weapon_data_t', 'clientdata_t'], r.choice([0, 1, 2, 4]))):
        a = L + 0x800 + 0x10 * k; wr(u, a, 'IIiI', prev, s.add(nm), 6, F); prev = a
    wr(u, 0x55193C, 'I', prev)
def _fdef(r, u):
    s = Strs(u); mkdeflist(r, u, s); wr(u, P, 'i', 77)
    return [s.add(r.choice(['USERCMD_T', 'entity_state_t', 'clientdata_t', 'x'])), P]
CASES.append(dict(orig=0x0457B0, new='DELTA_FindDefinition', args=_fdef, orig_regs={'ecx': 0}, ret='eax', out=[(P, 4, 'bytes')], n=100))
def _skip(r, u):
    s = Strs(u); stubs(u)
    setstream(u, s, r.choice(['x { a b c } tail', '{ }', 'a b', '', 'q } }', 'x {DEFINE_DELTA( a, DT_BYTE, 1, 1 )} more']))
    return [T]
CASES.append(dict(orig=0x045840, new='DELTA_SkipDescription', args=_skip, orig_regs={'edi': 0}, out=[(T, 4, 'bytes'), (0x5518F4, 4, 'bytes'), PBUF_OUT], n=60))
BODY = ['DEFINE_DELTA( origin[0], DT_SIGNED | DT_FLOAT, 21, 8.0 ), DEFINE_DELTA_POST( angles[0], DT_ANGLE, 16, 1.0, 0.5 ), DEFINE_DELTA( msec, DT_BYTE, 8, 1.0 ) }',
        'DEFINE_DELTA( lerp_msec, DT_SHORT, 9, 1.0 ) }', '}', '', 'DEFINE_DELTA( msec, DT_BYTE, 8, 1.0 ), DEFINE_X( msec ) }',
        'DEFINE_DELTA( Health, DT_INTEGER, 10, 1.0 )']
def _one(r, u):
    s = Strs(u); st = stubs(u); Heap38(st, u); n = mkdefs(r, u, s, 6)
    setstream(u, s, r.choice(BODY)); u.mem_write(0x747DC0, r.choice([b'{\0', b'}\0']))
    wr(u, P, 'I', r.choice([0, 0x4444])); return [T, P, n, F]
CASES.append(dict(orig=0x0458D0, new='DELTA_ParseOneField', args=_one, orig_regs={'eax': 0}, ret='eax', out=[(T, 4, 'bytes'), (P, 4, 'bytes'), (0x5518F4, 4, 'bytes'), HEAP_OUT(0x800), PBUF_OUT], n=200))
LST = ['entity_state_t gamedll Entity_Encode\n{\n DEFINE_DELTA( origin[0], DT_SIGNED | DT_FLOAT, 21, 8.0 ),\n DEFINE_DELTA_POST( angles[0], DT_ANGLE, 16, 1.0, 0.5 ),\n DEFINE_DELTA( modelindex, DT_INTEGER, 10, 1.0 )\n}\n'
       'usercmd_t none\n{\n DEFINE_DELTA( lerp_msec, DT_SHORT, 9, 1.0 ),\n DEFINE_DELTA( msec, DT_BYTE, 8, 1.0 )\n}\n',
       'usercmd_t none { DEFINE_DELTA( msec, DT_BYTE, 8, 1.0 ) } usercmd_t none { DEFINE_DELTA( Health, DT_BYTE, 8, 1.0 ) }',
       'weapon_data_t clientdll AVeryLongEncoderNameThatGoesPast31Characters { DEFINE_DELTA( msec, DT_BYTE, 8, 1.0 ) }',
       'usercmd_t none x', 'usercmd_t gamedll', 'bogus_t none { }', 'usercmd_t none { DEFINE_DELTA( msec, DT_FOO, 8, 1.0 ) }', '']
def _pdesc(r, u):
    s = Strs(u); st = stubs(u); Heap38(st, u); mkdefs(r, u, s, 6); mkdeflist(r, u, s)
    a = setstream(u, s, r.choice(LST)); wr(u, P, 'I', 0x4444)
    return [s.add(r.choice(['entity_state_t', 'usercmd_t', 'weapon_data_t', 'bogus_t'])), r.choice([P, P, P, 0]), r.choice([a, a, a, 0])]
CASES.append(dict(orig=0x0459F0, new='DELTA_ParseDescription', args=_pdesc, ret='eax', out=[(P, 4, 'bytes'), (0x5518F4, 4, 'bytes'), HEAP_OUT(0x800), PBUF_OUT], n=300))
HOOK = SCRATCH + 0x2D00
def _load(r, u):
    s = Strs(u); st = stubs(u); Heap38(st, u); mkdefs(r, u, s, 6); mkdeflist(r, u, s); wr(u, 0x5518F4, 'i', 0)
    FakeFS(st, u, files={'delta.lst': r.choice(LST[:4]).encode()})
    wr(u, 0x3785FC, 'I', HOOK); st.add(HOOK, [])
    wr(u, P, 'I', 0x4444)
    return [s.add(r.choice(['entity_state_t', 'usercmd_t'])), P, s.add(r.choice(['delta.lst', 'delta.lst', 'none.lst']))]
CASES.append(dict(orig=0x045DA0, new='DELTA_Load', args=_load, ret='eax', out=[(P, 4, 'bytes'), HEAP_OUT(0x1000), PBUF_OUT, logout(30)], n=60))
def _loadfile(r, u):
    s = Strs(u); st = stubs(u); Heap38(st, u)
    FakeFS(st, u, files={'a.txt': rb(r, r.choice([0, 5, 100])), 'b.bin': rb(r, 0x30)})
    wr(u, 0x3785FC, 'I', HOOK); st.add(HOOK, [])
    for a, v in [(0x0C8EE0, 0x1100), (0x0C8FA0, 0x1200), (0x0C8E90, 0x1300), (0x0C9130, 0x1400)]:
        st.add(a, ['eax', 'ebx', 's0'], eax=r.choice([0, D + v, D + v]))
    wr(u, 0x747DA0, 'I', 0x5555); wr(u, 0x748520, 'I', D + 0x1500); wr(u, 0x74852C, 'i', r.choice([0, 10, 0x100]))
    wr(u, P, 'i', 0x77)
    return [s.add(r.choice(['a.txt', 'b.bin', 'c'])), r.choice([0, 1, 2, 3, 4, 5, 6, -1]), r.choice([0, P])]
CASES.append(dict(orig=0x03F540, new='COM_LoadFile', args=_loadfile, ret='eax', out=[(P, 4, 'bytes'), (D + 0x1100, 0x500, 'bytes'), HEAP_OUT(0x200), PBUF_OUT, logout(30)], n=200))
def _reg(r, u):
    s = Strs(u); st = W8Stubs(u); Heap38(st, u, fail=r.choice([0x100000, 0x100000, 4])); wr(u, 0x551944, 'I', r.choice([0, 0x9999]))
    return [r.choice([0, s.add(''), s.add('entity_state_t'), s.add('abc')])]
CASES.append(dict(orig=0x045F70, new='DELTA_RegisterDescription', args=_reg, orig_regs={'eax': 0}, out=[(0x551944, 4, 'bytes'), HEAP_OUT(0x100)], n=60))
def mkreg(r, u, s):
    prev = 0
    for k in range(r.choice([0, 1, 3])):
        a = L + 0x40 * k; d = r.choice([0, D]); wr(u, a, 'III', prev, s.add(r.choice(['entity_state_t', 'usercmd_t'])), d); prev = a
    wr(u, 0x551944, 'I', prev)
def _stats(r, u):
    s = Strs(u); stubs(u); mkdelta(r, u); mkreg(r, u, s); return []
CASES.append(dict(orig=0x0460F0, new='DELTA_ClearStats_f', args=_stats, out=[(P, 0x44 * 6, 'bytes'), PBUF_OUT], n=60))
CASES.append(dict(orig=0x0461B0, new='DELTA_DumpStats_f', args=_stats, out=[PBUF_OUT], n=60))
def _pstats(r, u):
    s = Strs(u); stubs(u); mkdelta(r, u); return [s.add('usercmd_t'), r.choice([0, D, D])]
CASES.append(dict(orig=0x046150, new='DELTA_PrintStats', args=_pstats, orig_regs={'eax': 0, 'edi': 1}, out=[PBUF_OUT], n=60))
from w34util import WBUF_OUT
def _freefile(r, u):
    st = W8Stubs(u); st.add(0x22C609, ['s0'])
    def hk(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        if r2: uc.mem_write(p, b'\0\0\0\0')
    r2 = r.random() < 0.3
    wr(u, 0x378604, 'I', HOOK); st.add(HOOK, [], fn=hk)
    return [r.choice([0, 0x1234])]
CASES.append(dict(orig=0x03F6D0, new='COM_FreeFile', args=_freefile, out=[logout(4)], n=40))
def _copy(r, u):
    st = W8Stubs(u); fs = FakeFS(st, u, files={'src': rb(r, 5000), 'dst': b''})
    fs.h[0x201] = ['src', r.randrange(100)]; fs.h[0x202] = ['dst', 0]
    st.add(fake(40 + 0x4C // 4), ['ecx', 's0'], retn=4)
    return [0x202, 0x201, r.choice([0, 1, 1023, 1024, 1025, 2048, 3000, 4100])]
CASES.append(dict(orig=0x03F6F0, new='COM_CopyFileChunk', args=_copy, orig_regs={'ebx': 0, 'edi': 1}, out=[WBUF_OUT, logout(40)], n=60))
def _lcache(r, u):
    s = Strs(u); st = stubs(u); Heap38(st, u)
    FakeFS(st, u, files={'a.mdl': rb(r, r.choice([0, 5, 100]))})
    wr(u, 0x3785FC, 'I', HOOK); st.add(HOOK, [])
    st.add(0x0C9130, ['eax', 'ebx'], eax=r.choice([0, D + 0x1400]))
    return [s.add(r.choice(['a.mdl', 'c'])), r.choice([0x3333, 0x4444])]
CASES.append(dict(orig=0x03F7B0, new='COM_LoadCacheFile', args=_lcache, out=[(0x747DA0, 4, 'bytes'), (D + 0x1400, 0x80, 'bytes'), PBUF_OUT, logout(30)], n=60))
def _forme(r, u):
    s = Strs(u); st = stubs(u); Heap38(st, u, fail=r.choice([0x100000, 0x100000, 4]))
    FakeFS(st, u, files={'a.txt': rb(r, r.choice([0, 5, 100]))})
    wr(u, 0x3785FC, 'I', HOOK); st.add(HOOK, []); wr(u, P, 'i', 0x77)
    return [s.add(r.choice(['a.txt', 'c'])), r.choice([0, P])]
CASES.append(dict(orig=0x03FD30, new='COM_LoadFileForMe', args=_forme, ret='eax', out=[(P, 4, 'bytes'), HEAP_OUT(0x100), PBUF_OUT, logout(30)], n=60))
def _fsopen(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u, files={'a': b'x'}); return [s.add(r.choice(['a', 'b'])), s.add(r.choice(['rb', 'wb']))]
CASES.append(dict(orig=0x046870, new='FS_Open', args=_fsopen, orig_regs={'edx': 1}, ret='eax', out=[logout(4)], n=20))
def _fsclose(r, u): st = W8Stubs(u); FakeFS(st, u); return [r.randrange(0x200)]
CASES.append(dict(orig=0x046890, new='FS_Close', args=_fsclose, orig_regs={'edx': 0}, out=[logout(4)], n=10))
def fpr(st):
    st.add(fake(40 + 0x60 // 4), ['s1', 's2$'])
def _fpf(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u); fpr(st)
    return [0x101, s.add(r.choice(['%s=%d\n', 'plain %s', '%s'])), s.add(r.choice(['abc', 'x' * 100])), r.randrange(-500, 500)]
CASES.append(dict(orig=0x0468A0, new='FS_FPrintf', args=_fpf, out=[logout(4)], n=40))
def _log(r, u):
    s = Strs(u); st = W8Stubs(u); fs = FakeFS(st, u); fs.nowrite = r.random() < 0.3; fpr(st)
    return [r.choice([0, s.add('log.txt')]), s.add(r.choice(['%s=%d\n', 'plain %s'])), s.add('abc'), r.randrange(99)]
CASES.append(dict(orig=0x03FCA0, new='COM_Log', args=_log, orig_regs={'ecx': 0}, out=[logout(8)], n=40))
def _res(r, u):
    n = r.choice([0, 1, 4, 9]); head = L; prev = head
    for k in range(n):
        a = L + 0x100 * (k + 1); wr(u, prev + 0x80, 'I', a); wr(u, a + 0x40, 'iii', r.randrange(8), r.choice([0, 1, 2]), r.randrange(10000)); prev = a
        if r.random() < 0.3: wr(u, a + 0x40, 'ii', 2, 1)
    wr(u, prev + 0x80, 'I', head); u.mem_write(P, b'\x55' * 32)
    return [head, P]
CASES.append(dict(orig=0x03D9F0, new='COM_SizeofResourceList', args=_res, orig_regs={'edi': 0, 'ebx': 1}, ret='eax', out=[(P, 32, 'bytes')], n=60))
def _maps(r, u):
    s = Strs(u); st = stubs(u)
    names = r.sample(['de_dust.bsp', 'cs_italy.bsp', 'de_aztec.bsp', 'old.bsp', 'missing.bsp'], r.choice([0, 1, 3, 5]))
    files = {}
    for n in names:
        if n != 'missing.bsp': files['maps/' + n] = struct.pack('<i', r.choice([30, 30, 29])) + rb(r, 0x80)
    FakeFS(st, u, files=files, find=names)
    gd = r.choice(['cstrike', 'valve'])
    def lp(uc, rg, esp):
        b = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]; p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        from w3lib import cstr
        nm = cstr(uc, p); uc.mem_write(b, b'D:\\' + (b'cstrike' if b'italy' not in nm else b'other') + b'\\' + nm + b'\0'); return b
    st.add(fake(40 + 0x7C // 4), ['ecx', 's0$'], retn=12, fn=lp)
    u.mem_write(0x7481E0, gd.encode() + b'\0'); wr(u, 0x379D40, 'i', r.choice([-1, -1, -1, 3]))
    return [r.choice([0, s.add(''), s.add('de_'), s.add('DE_D')])]
CASES.append(dict(orig=0x03FA70, new='COM_ListMaps', args=_maps, out=[(0x379D40, 4, 'bytes'), PBUF_OUT, logout(40)], n=100))
