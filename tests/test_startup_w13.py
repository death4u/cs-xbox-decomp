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
