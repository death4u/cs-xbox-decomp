"""w13: the start-up path after w8 (CS_main's remaining callees, RunEngine and the frame)"""
import struct, zlib
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, post, canon, sym
from w8util import W8Stubs
S = SCRATCH + 0x10000           # strings
HEAP = SCRATCH + 0x40000        # stub heap
OUT = SCRATCH + 0x20000
class Strs:
    def __init__(self, u, base=S): self.u = u; self.p = base
    def add(self, s):
        if isinstance(s, str): s = s.encode()
        a = self.p; self.u.mem_write(a, s + b'\0'); self.p += (len(s) + 4) & ~3; return a
def heap(st, u):
    """malloc / free stubs: a bump allocator in HEAP (block sizes and frees logged)"""
    wr(u, HEAP, 'I', HEAP + 0x10)
    def m(uc, regs, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        p = struct.unpack('<I', uc.mem_read(HEAP, 4))[0]
        uc.mem_write(HEAP, struct.pack('<I', p + ((n + 15) & ~15)))
        return p
    st.add(0x22D86A, ['s0'], fn=m).add(0x22C609, ['s0'])
    return st
def mstr(u, a, s, s_heap=None):
    """a std::string at a (short in the object, long at s_heap)"""
    if isinstance(s, str): s = s.encode()
    if len(s) < 16: u.mem_write(a, b'\0' * 4 + s.ljust(16, b'\0') + struct.pack('<II', len(s), 15))
    else:
        u.mem_write(s_heap, s + b'\0'); u.mem_write(a, b'\0' * 4 + struct.pack('<I', s_heap) + b'\0' * 12 + struct.pack('<II', len(s), len(s) + 3))
def mstr_read(u, a):
    size, res = struct.unpack('<II', u.mem_read(a + 0x14, 8))
    p = a + 4 if res < 16 else struct.unpack('<I', u.mem_read(a + 4, 4))[0]
    return bytes(u.mem_read(p, size))
CASES = []
# ---- language table
def _langinit(r, u):
    st = W8Stubs(u); st.add(0x0BAAA0, [])
    base = OUT
    for i in range(12): mstr(u, base + 0x20 * i, r.choice(['', 'x', 'Deutsch']))
    st.add(0x0AE5E0, ['ecx*4', 'edx'], fn=lambda uc, rg, esp: base + 0x20 * (struct.unpack('<I', uc.mem_read(rg['ecx'], 4))[0] % 12))
    return []
CASES.append(dict(orig=0x0BA550, new='Lang_Init', args=_langinit, out=[(OUT, 0x20 * 12, 'bytes'), logout(12)], n=10))
def _langset(r, u):
    s = Strs(u); st = heap(W8Stubs(u), u)
    mstr(u, 0x384DC0, r.choice(['', 'valve', 'cstrike_long_name_xx']), HEAP + 0x8000)
    mstr(u, 0x384E30, r.choice(['\\lang.txt', '\\resource\\strings_english.txt', '']), HEAP + 0x8100)
    def lf(uc, rg, esp):
        v = mstr_read(uc, esp + 4); uc.mem_write(OUT, struct.pack('<I', len(v)) + v + b'\0'); return r.randrange(3)
    st.add(0x0BAD30, [], fn=lf)
    return [s.add(r.choice(['cstrike', 'valve', 'czero', 'a_very_long_game_directory']))]
CASES.append(dict(orig=0x0BABF0, new='Lang_SetGame', args=_langset, orig_regs={'edx': 0}, ret='eax',
                  out=[(OUT, 0x80, 'bytes'), (0x384DC0, 0x1C, 'bytes'), (HEAP, 0x100, 'bytes'), logout(8)], n=100))
# ---- export table
def _linkents(r, u):
    st = W8Stubs(u); st.add(0x0C25D0, [], eax=fake(1))
    wr(u, OUT, 'I', 0)
    def ins(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(OUT, 4))[0]
        name, fn = struct.unpack('<II', uc.mem_read(rg['ebx'], 8))
        uc.mem_write(OUT + 4 + 8 * n, struct.pack('<II', zlib.crc32(cstr(uc, name)), fn)); uc.mem_write(OUT, struct.pack('<I', n + 1))
        return struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
    st.add(0x0C2980, ['eax'], retn=4, fn=ins)
    return []
CASES.append(dict(orig=0x0C2710, new='LinkEntityTable_Init', args=_linkents, out=[(OUT, 0x50, 'bytes'), logout(20)], n=3))
# ---- input
INP = 0x384E70
def _input(r, u):
    st = W8Stubs(u)
    u.mem_write(INP, bytes(r.randrange(256) for _ in range(0x4F0)))
    hs = [r.choice([0, fake(5 + i)]) for i in range(4)]
    seed = r.randrange(1 << 30)
    def fill(n):
        def f(uc, rg, esp):
            p = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]
            import random; rr = random.Random(seed + p)
            uc.mem_write(p, bytes(rr.choice([0, 10, 30, 31, 200, 255, rr.randrange(256)]) for _ in range(n))); return 0
        return f
    st.add(0x3193A2, ['s0', 's1'], retn=8).add(0x3193A7, ['s0'], retn=4, eax=r.randrange(16))
    st.add(0x319436, ['s0', 's1', 's2', 's3'], retn=0x10, fn=lambda uc, rg, esp: hs[struct.unpack('<I', uc.mem_read(esp + 8, 4))[0] & 3])
    st.add(0x319498, ['s0', 's1'], retn=8, fn=fill(0x1A)).add(0x319670, ['s0', 's1'], retn=8, fn=fill(0x16))
    return [INP]
CASES.append(dict(orig=0x0BD7E0, new='Input_Init', args=_input, out=[(INP, 0x4F0, 'bytes'), logout(20)], n=200))
# ---- profiles: a fake file system with one file, signatures = crc-based
PROF = 0x552F78
def sigof(b):
    c = zlib.crc32(b); return b''.join(struct.pack('<I', (c * (i + 7)) & 0xFFFFFFFF) for i in range(5))
def filesys(r, u, data, st):
    pos = [0]; acc = [b'']
    k = r.random()
    st.add(0x1FE8E5, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6'], retn=0x1C, eax=0xFFFFFFFF if k < 0.1 else fake(9))
    def rd(uc, rg, esp):
        buf, n, gotp = struct.unpack('<III', uc.mem_read(esp + 8, 12))
        if r.random() < 0.03: return 0
        d = data[pos[0]:pos[0] + n]; pos[0] += len(d)
        uc.mem_write(buf, d); uc.mem_write(gotp, struct.pack('<I', len(d))); return 1
    st.add(0x1FED71, ['s0', 's2'], retn=0x14, fn=rd)
    st.add(0x200046, ['s0'], retn=4, eax=0xFFFFFFFF if r.random() < 0.05 else fake(10))
    def upd(uc, rg, esp):
        p, n = struct.unpack('<II', uc.mem_read(esp + 8, 8)); acc[0] += bytes(uc.mem_read(p, n))
        return 1 if r.random() < 0.04 else 0
    st.add(0x20005A, ['s0', 's2'], retn=0xC, fn=upd)
    def end(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 8, 4))[0]; uc.mem_write(p, sigof(acc[0])); return 1 if r.random() < 0.04 else 0
    st.add(0x2000A8, ['s0'], retn=8, fn=end)
    st.add(0x1FEFB8, ['s0', 's1', 's2', 's3'], retn=0x10, fn=lambda uc, rg, esp: pos[0])
    st.add(0x1FF2B7, ['s0', 's1'], retn=8, eax=len(data) + (r.choice([1, -1]) if r.random() < 0.1 else 0))
    st.add(0x1FF2F2, ['s0'], retn=4, eax=0 if r.random() < 0.05 else 1)
def wcpyn(uc, rg, esp):
    d, s, n = struct.unpack('<III', uc.mem_read(esp + 4, 12)); i = 0
    while i < n - 1:
        c = uc.mem_read(s + 2 * i, 2)
        if c == b'\0\0': break
        uc.mem_write(d + 2 * i, bytes(c)); i += 1
    if n: uc.mem_write(d + 2 * i, b'\0\0')
    return d
def _profcur(r, u):
    st = W8Stubs(u)
    u.mem_write(PROF, bytes(r.randrange(256) for _ in range(0x152)))
    name = bytes(r.randrange(256) for _ in range(0x20))
    data = name + (sigof(name) if r.random() < 0.5 else bytes(20)) + (b'xx' if r.random() < 0.1 else b'')
    data = data[:r.choice([len(data)] * 8 + [10, 0x25])]
    filesys(r, u, data, st)
    return []
CASES.append(dict(orig=0x019820, new='Profile_LoadCurrent', args=_profcur, ret='eax', out=[(PROF, 0x152, 'bytes'), logout(20)], n=300))
def _profdata(r, u):
    st = W8Stubs(u); st.add(0x1FFCB5, ['s2'], retn=0xC, fn=wcpyn)
    P = OUT + 0x400
    u.mem_write(P, bytes(r.randrange(256) for _ in range(0x152)))
    u.mem_write(P, ''.join(r.choice('abcXYZ') for _ in range(r.randrange(0, 20))).encode('utf-16-le') + b'\0\0')
    def csg(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 20, 4))[0]; uc.mem_write(p, b'U:\\0123ABCD\\\0'); return 0 if r.random() < 0.9 else 5
    st.add(0x1FF75E, ['s0$', 's1*40', 's2', 's3', 's5'], retn=0x18, fn=csg)
    body = struct.pack('<I', 13 if r.random() < 0.9 else 12) + bytes(r.randrange(256) for _ in range(0x152))
    data = body + (sigof(body) if r.random() < 0.6 else bytes(20)) + (b'xx' if r.random() < 0.1 else b'')
    data = data[:r.choice([len(data)] * 8 + [3, 0x100, 0x160])]
    filesys(r, u, data, st)
    return [P]
CASES.append(dict(orig=0x0191F0, new='Profile_LoadData', args=_profdata, orig_regs={'ebx': 0}, ret='eax', out=[(OUT + 0x400, 0x152, 'bytes'), logout(24)], n=400))
# ---- launcher UI
def _uilaunch(r, u):
    st = W8Stubs(u); u.mem_write(0x55230D, bytes([r.randrange(256)]))
    st.add(0x03C760, ['s0$', 's1'])
    return []
CASES.append(dict(orig=0x0E4980, new='XboxUI_InitLauncher', args=_uilaunch, out=[(0x55230D, 1, 'bytes'), logout(0x58)], n=3))
# ---- RunEngine and its small callees
def _initargv(r, u):
    s = Strs(u); wr(u, 0x379F94, 'I', s.add('cs.xbe'))
    W8Stubs(u).add(0x03F1B0, ['eax', 's0'])
    words = ['-dev', '+map', 'de_dust', '\x7fx', '\x01', ' ', '  ', '\xe9t', '+set developer 1']
    c = ''.join(r.choice(words) + r.choice(['', ' ', '\t', '  ']) for _ in range(r.randrange(0, 120 if r.random() < 0.1 else 12)))
    a = OUT + 0x1000; u.mem_write(a, c.encode('latin-1') + b'\0')
    wr(u, 0x748528, 'i', r.randrange(5)); wr(u, 0x7482E4, 'I', r.randrange(1 << 32))
    return [a]
CASES.append(dict(orig=0x0AD250, new='Sys_InitArgv', args=_initargv, orig_regs={'eax': 0},
                  out=[(OUT + 0x1000, 0x400, 'bytes'), (0x5EF4E0, 400, 'bytes'), (0x6CE0C0, 0x18, 'bytes'), logout(2)], n=300))
CASES.append(dict(orig=0x0C2960, new='Launcher_C2960', args=lambda r, u: [0], n=2))
def _vmcreate(r, u):
    st = W8Stubs(u); wr(u, HEAP + 0x10, 'I', 0)
    st.add(0x22D86A, ['s0'], eax=0 if r.random() < 0.2 else HEAP + 0x100)
    u.mem_write(HEAP + 0x100, bytes(r.randrange(256) for _ in range(0x240)))
    return []
CASES.append(dict(orig=0x0AF8B0, new='VideoMode_Create', args=_vmcreate, out=[(HEAP + 0x100, 0x240, 'bytes'), (0x551FE8, 4, 'bytes'), (0x551D60, 4, 'bytes'), logout(2)], n=20))
def _gameinit(r, u):
    W8Stubs(u).add(0x2009BD, ['s0', 's1', 's2', 's3'], retn=0x10, eax=r.choice([0, 0x1234]))
    u.mem_write(OUT, bytes(r.randrange(256) for _ in range(0x20)))
    return [OUT, r.randrange(1 << 32)]
CASES.append(dict(orig=0x0AFAF0, new='CGame_Init', args=_gameinit, orig_regs={'ecx': 0}, ret='eax_lo8', out=[(OUT, 0x20, 'bytes'), logout(2)], n=20))
def _finduser(r, u):
    for i in range(4):
        wr(u, OUT + 0x268 + 0x28 * i, 'I', r.choice([0, 0, 1, 0x55])); wr(u, OUT + 0x270 + 0x28 * i, 'I', r.choice([0, 0, 1]))
    return [OUT]
CASES.append(dict(orig=0x0ACFA0, new='Live_FindSignedInUser', args=_finduser, orig_regs={'edx': 0}, ret='eax', n=200))
ENG, GAME, VM = OUT + 0x2000, OUT + 0x2100, OUT + 0x2200
def _runengine(r, u):
    s = Strs(u); st = heap(W8Stubs(u), u)
    for o, base in ((ENG, 20), (GAME, 40), (VM, 50)):
        wr(u, o, 'I', o + 0x10)
        for i in range(20): wr(u, o + 0x10 + 4 * i, 'I', fake(base + i))
    wr(u, 0x379FA4, 'I', ENG); wr(u, 0x379FAC, 'I', GAME); wr(u, 0x551FE8, 'I', 0)
    for a, v in ((0x551854, r.choice([0, 1])), (0x552080, r.choice([0, 1])), (0x552060, r.choice([0, 1])), (0x5522E8, 0),
                 (0x5518A4, r.choice([0, 0, 1])), (0x55194C, r.choice([0, 3]))):
        wr(u, a, 'i', v)
    for a in (0x554E78, 0x552495, 0x552D68, 0x552089, 0x55230D): u.mem_write(a, bytes([r.choice([0, 1])]))
    wr(u, 0x55209C, 'I', r.choice([0, s.add('de_dust')]))
    # the engine: quits after a few frames (or the frame asks for the dashboard)
    nq = r.randrange(0, 4); cnt = [0]; quit = r.choice([1, 2])
    def getq(uc, rg, esp):
        cnt[0] += 1; return 0 if cnt[0] <= nq else quit
    def frame(uc, rg, esp):
        pass   # (the reboot to the dashboard, 108470, is jumped to and never returns: not exercised)
    st.add(fake(36), ['ecx', 's0'], retn=4)                                   # SetQuitting
    st.add(fake(21), ['ecx', 's0', 's1$', 's2$'], retn=0xC, eax=0 if r.random() < 0.1 else 1)   # Load
    st.add(fake(22), ['ecx']).add(fake(27), ['ecx'], fn=frame).add(fake(35), ['ecx'], fn=getq)
    st.add(fake(41), ['ecx', 's0'], retn=4, eax=0 if r.random() < 0.1 else 1).add(fake(42), ['ecx'])
    st.add(fake(51), ['ecx', 's0'], retn=4, eax=0 if r.random() < 0.1 else 1).add(fake(52), ['ecx'])
    st.own(0x0AF8B0, [], 'VideoMode_Create', fn=lambda uc, rg, esp: uc.mem_write(0x551FE8, struct.pack('<I', VM)))
    st.own(0x0AD250, ['eax'], 'Sys_InitArgv', ['s0']).own(0x0C2960, ['s0$'], 'Launcher_C2960')
    st.add(0x0B10A0, ['s0', 's1$', 's2$', 's3'], retn=0x10).add(0x0B1130, ['s0', 's1$', 'ebx'], retn=8)
    st.add(0x110420, ['eax'], fn=lambda uc, rg, esp: rg['eax'])
    fsv = struct.unpack('<I', u.mem_read(0x345A58 + 0xC, 4))[0]
    st.add(fsv, ['ecx']).add(0x03FA00, [])
    st.add(0x0F2CF0, [], eax=r.choice([0, 1])).add(0x0F1770, ['eax', 'esi', 's0'], retn=4)
    for a in (0x0F07D0, 0x0F0640, 0x0F04C0): st.add(a, ['s0'], retn=4)
    st.add(0x0CA0B0, []).add(0x0CA6F0, ['edx$'])
    ld = OUT + 0x2400; wr(u, ld, 'ii', 0, r.randrange(1, 8))
    st.add(0x0BF010, [], eax=r.choice([0, 0, ld]))
    st.add(0x20179E, [], eax=r.randrange(1, 4))
    mstr(u, OUT + 0x2500, r.choice(['English', 'French']))
    st.add(0x0AE5E0, ['ecx*4', 'edx'], eax=OUT + 0x2500)
    st.add(0x200193, ['s0$'], retn=4, eax=r.choice([0xFFFFFFFF, 0x10])).add(0x2012E4, [])
    st.add(0x0C6670, ['s0'], retn=4, eax=r.choice([0, 1])).add(0x0C6490, ['esi'])
    st.add(0x0C6F70, ['eax$', 's0', 's1'])
    def midle(uc, rg, esp):
        k = r.random()
        if k < 0.3: uc.mem_write(0x552D68, b'\1')
    st.add(0x0C5E70, [], fn=midle).add(0x2017D8, [], eax=r.choice([1, 2]))
    st.add(0x105CA0, ['s0', 's1$', 's2'], retn=0xC).add(0x1055D0, ['s0', 's1$', 's2'], retn=0xC)
    dlg = OUT + 0x2600; wr(u, dlg + 0x380, 'I', dlg + 0x400)
    st.add(0x0D71E0, ['edi$'], eax=dlg)
    def w2m(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 20, 4))[0]; uc.mem_write(p, b'player\0'); return 7
    st.add(0x2016D6, ['s0', 's1', 's2', 's3', 's5'], retn=0x20, fn=w2m).add(0x041F90, ['s0', 's1$'])
    st.own(0x0ACFA0, ['edx'], 'Live_FindSignedInUser', ['s0'], eax=r.choice([0, s.add('gamer')]))
    st.add(0x0BEE90, ['s0$']).add(0x02F420, []).add(0x03B970, ['edi$']).add(0x108470, [])
    cmd = r.choice(['-dev +map de_dust', '-game cstrike +mp_dedicated_server 1', ''])
    return [s.add('d:'), r.randrange(1 << 32), s.add(cmd), r.choice([0, s.add('+map x'), s.add('+connect')])]
RE_OUT = [(0x5D35C0, 0x40, 'bytes'), (0x438A28, 0x10, 'bytes'), (0x6CE0C0, 4, 'bytes'), (0x438C28, 8, 'bytes'), (0x379FA8, 4, 'bytes'),
          (0x552488, 1, 'bytes'), (0x554214, 4, 'bytes'), (0x552D68, 1, 'bytes'), (0x552089, 1, 'bytes'), (0x5518A4, 4, 'bytes'),
          (0x55194C, 4, 'bytes'), (OUT + 0x2600 + 0x400, 0xA0, 'bytes'), (HEAP, 0x200, 'bytes'), logout(0x50)]
CASES.append(dict(orig=0x0AD8A0, new='RunEngine', args=_runengine, orig_regs={'ecx': 0}, ret='eax', out=RE_OUT, n=500))
# ---- the frame
from w3lib import TRAMP
def clock(st, u, r, vals):
    """Sys_FloatTime stub returning vals in turn (st0)"""
    k = [0]; slot = st.n
    def f(uc, rg, esp):
        v = vals[min(k[0], len(vals) - 1)]; k[0] += 1
        uc.mem_write(TRAMP + 0x20 * slot + 0x18, struct.pack('<f', v))
    st.add(0x0AC240, [], st0=vals[0], fn=f)
CENG = OUT + 0x3000
def _cframe(r, u):
    st = W8Stubs(u)
    wr(u, CENG, 'IiiI', CENG + 0x40, 0, r.choice([0, 1, 1, 2, 3, 5]), 0)
    old = r.choice([0.0, 100.0, 99.9, 100.5, 101.0])
    u.mem_write(CENG + 0x10, struct.pack('<ddd', r.random(), r.random(), old))
    for i in range(20): wr(u, CENG + 0x40 + 4 * i, 'I', fake(60 + i))
    st.add(fake(63), ['ecx', 's0'], retn=4).add(fake(76), ['ecx', 's0'], retn=4)
    G = OUT + 0x3100; wr(u, 0x379FAC, 'I', G); wr(u, G, 'I', G + 0x10)
    for i in range(20): wr(u, G + 0x10 + 4 * i, 'I', fake(80 + i))
    st.add(fake(80 + 10), ['ecx'], eax=r.choice([0, 1])).add(fake(80 + 4), ['ecx', 's0'], retn=4)
    wr(u, 0x5EF7C4, 'i', r.choice([0, 0, 0, 1]))
    clock(st, u, r, [r.choice([100.0, 100.125, 99.0, 100.75, 103.5])])
    ns = r.choice([0, 1, 2, 3, 5])
    st.own(0x05D5D0, ['s0', 's1'], 'Host_Frame', eax=ns)
    return [CENG]
CASES.append(dict(orig=0x0AEDA0, new='CEngine_Frame', args=_cframe, orig_regs={'ecx': 0}, ret='eax', out=[(CENG, 0x28, 'bytes'), logout(8)], n=300))
def _hframe(r, u):
    st = W8Stubs(u)
    st.add(0x0E9C00, ['ecx']).add(0x22EC0C, ['s0', 's1'], eax=0 if r.random() < 0.9 else 1)
    u.mem_write(0x377DB8, struct.pack('<f', r.choice([0.0, 1.0])))
    clock(st, u, r, [r.choice([10.0, 10.5]), r.choice([10.0, 10.25, 11.0])])
    st.own(0x05D2E0, ['s0'], 'Host_RunFrame').add(0x03BB50, []).add(0x040790, ['s0$', 's1', 's2'])
    wr(u, 0x551F98, 'i', r.choice([0, 0, 4])); wr(u, 0x5EF7A0, 'i', r.randrange(5))
    wr(u, 0x43E104, 'i', r.choice([0, 998, 999, 1000])); u.mem_write(0x43E0C8, struct.pack('<d', r.choice([0.0, 12.5, 1.0 / 3])))
    n = r.randrange(0, 5); wr(u, 0x636CE8, 'i', n); wr(u, 0x636CE4, 'I', HEAP)
    for i in range(n): wr(u, HEAP + 0x5010 * i, 'i', r.choice([0, 1]))
    return [struct.unpack('<I', struct.pack('<f', r.choice([0.01, 0.1, 0.25])))[0], r.randrange(6), OUT]
CASES.append(dict(orig=0x05D5D0, new='Host_Frame', args=_hframe, ret='eax', out=[(OUT, 4, 'bytes'), (0x5EF7A0, 4, 'bytes'), (0x551F98, 4, 'bytes'),
              (0x43E0C8, 8, 'bytes'), (0x43E104, 4, 'bytes'), logout(8)], n=400))
HF_PLAIN = [0x0C84D0, 0x0F4CD0, 0x0269A0, 0x03BB50, 0x01CC10, 0x02AC80, 0x0A1D20, 0x0A1CC0, 0x028A40, 0x0323B0, 0x0264E0, 0x0298F0,
            0x0297D0, 0x0269E0, 0x0B70D0, 0x05D280, 0x033B10, 0x02A7F0, 0x05D1E0, 0x030700, 0x05E410, 0x05E740]
def _hostframe(r, u):
    st = W8Stubs(u)
    st.add(0x22EC0C, ['s0', 's1'], eax=0 if r.random() < 0.95 else 1)
    for a in HF_PLAIN: st.add(a, [])
    st.add(0x0F3840, ['ecx']).add(0x0F79F0, ['ecx']).add(0x05CD00, ['s0'], eax=0 if r.random() < 0.1 else 1)
    st.add(0x01CBD0, ['s0', 's1']).add(0x032EB0, ['s0']).add(0x101FD0, ['s0']).add(0x055E10, ['s0'])
    st.add(0x05CFF0, ['esi', 'esi*48'])
    k = [r.randrange(0, 3)]
    def more(uc, rg, esp):
        k[0] -= 1; return 1 if k[0] >= 0 else 0
    st.add(0x02E230, [], fn=more)
    FX = OUT + 0x3200; wr(u, 0x438C2C, 'I', FX); wr(u, FX, 'I', FX + 0x10)
    for i in range(12): wr(u, FX + 0x10 + 4 * i, 'I', fake(100 + i))
    st.add(fake(107), ['ecx', 's0*1'], retn=4)
    for a, f in ((0x43EB50, 110), (0x5EF130, 111), (0x7D6CE8, 112)): wr(u, a, 'I', r.choice([0, fake(f)]))
    st.add(fake(110), []).add(fake(111), ['s0', 's1'])
    st.add(fake(112), [], fn=lambda uc, rg, esp: uc.mem_write(OUT + 0x3300, bytes(uc.mem_read(0x7D6D4C, 4))))
    clock(st, u, r, [float(i) + r.choice([0.0, 0.5]) for i in range(40)])
    u.mem_write(0x377E44, struct.pack('<f', r.choice([0.0, 1.0, -1.0])))
    u.mem_write(0x377D50, struct.pack('<f', r.choice([0.0, 1.0, 2.0])))
    u.mem_write(0x377D3C, struct.pack('<f', r.choice([0.0, 0.0, 5.0, 50.0])))
    u.mem_write(0x5EF7D0, struct.pack('<d', r.choice([0.0, 10.0])))
    u.mem_write(0x6CE0E0, struct.pack('<d', r.choice([0.01, 0.1, 1.0 / 3])))
    u.mem_write(0x551D88, struct.pack('<d', r.choice([0.0, 0.033, 0.7])))
    u.mem_write(0x43E0D0, struct.pack('<6d', *[r.random() for _ in range(6)]))
    for a, v in ((0x5EF7C0, [0, 1]), (0x781320, [5, 6]), (0x371FF0, [5]), (0x7812E0, [0, 1, 2, 3]), (0x379F90, [0, 1]),
                 (0x551FC8, [0, 1]), (0x6CE048, [7]), (0x551F94, [9]), (0x7D6D4C, [3])):
        wr(u, a, 'i', r.choice(v))
    return [struct.unpack('<I', struct.pack('<f', r.choice([0.01, 0.05])))[0]]
CASES.append(dict(orig=0x05D2E0, new='Host_RunFrame', args=_hostframe, out=[(0x551F94, 4, 'bytes'), (0x551D88, 8, 'bytes'), (0x43E0D0, 48, 'bytes'),
              (0x371FF0, 4, 'bytes'), (0x6CE048, 4, 'bytes'), (0x7D6D4C, 4, 'bytes'), (OUT + 0x3300, 4, 'bytes'), logout(0x50)], n=500))
