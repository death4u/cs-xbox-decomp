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
