"""w26: draw.c's wad caches"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, sym
from w8util import W8Stubs
from w14util import Strs
CASES = []
OUT = SCRATCH + 0x20000
BIG = SCRATCH + 0x100000
WAD = OUT + 0x500
def heap(st, u, size=0x8000):
    u.mem_write(BIG, b'\xAB' * size); p = [BIG]
    def m(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; a = p[0]; p[0] = (a + n + 15) & ~15; return a
    st.add(0x22D86A, ['s0'], fn=m).add(0x22C609, ['s0'])
def _alloc(r, u):
    st = W8Stubs(u); heap(st, u); u.mem_write(WAD, b'\x11' * 0x24)
    return [WAD, r.choice([0, 1, 5, 256]), r.choice([0, 1])]
CASES.append(dict(orig=0x042BF0, new='Draw_AllocateCacheSpace', args=_alloc, orig_regs={'ebx': 0, 'eax': 1}, out=[(WAD, 0x24, 'bytes'), (BIG, 0x8000, 'bytes'), logout(4)], n=30))
FS = OUT + 0x3000
def _init(r, u):
    s = Strs(u); st = W8Stubs(u); heap(st, u); u.mem_write(WAD, b'\x11' * 0x24)
    n = r.choice([0, 1, 3, 20]); ofs = 0x40
    data = bytearray(r.choice([b'WAD3', b'WAD2', b'XAD3']) + struct.pack('<ii', n, ofs) + bytes(ofs - 12))
    for i in range(n):
        data += bytes(16) + (r.choice([b'{Blood', b'LOGO', b'abcdefghijklmnop', b'x']) + b'\0' * 16)[:16]
    pos = [0]
    vt = FS + 0x10; wr(u, FS, 'I', vt)
    for k in range(0x34): wr(u, vt + 4 * k, 'I', fake(16 + k))
    def rd(uc, rg, esp):
        p, k = struct.unpack('<II', uc.mem_read(esp + 4, 8)); uc.mem_write(p, bytes(data[pos[0]:pos[0] + k])); pos[0] += k; return k
    def sk(uc, rg, esp):
        pos[0] = struct.unpack('<i', uc.mem_read(esp + 8, 4))[0]
    st.add(fake(16 + 0x54 // 4), ['ecx', 's1', 's2'], retn=12, fn=rd).add(fake(16 + 0x34 // 4), ['ecx', 's0', 's1', 's2'], retn=12, fn=sk)
    wr(u, 0x438C28, 'I', FS)
    st.add(0x0AC090, ['s0$', 's1$'])
    return [0x4444, len(data), s.add(r.choice(['gfx.wad', 'decals.wad', ''])), r.choice([0, 16, 512]), WAD]
CASES.append(dict(orig=0x042C50, new='Draw_CacheWadInitFromFile', args=_init, orig_regs={'edx': 1, 'ecx': 3},
                  out=[(WAD, 0x24, 'bytes'), (BIG, 0x8000, 'bytes'), logout(8)], n=60))
PICS = SCRATCH + 0x60000
def _free(r, u):
    st = W8Stubs(u); st.add(0x22C609, ['s0']).add(0x0C9020, ['eax'])
    st.add(0x0C9080, ['s0'], fn=lambda uc, rg, esp: r.choice([0, 1]))
    n = r.choice([0, 1, 4])
    wr(u, WAD, 'IIiiIiiIi', 0x1234, r.choice([0, PICS]), n, 16, r.choice([0, 0x5678]), 3, 0, 0, r.choice([0, 0, 1]))
    return [r.choice([0, WAD, WAD])]
CASES.append(dict(orig=0x043050, new='Draw_FreeWad', args=_free, orig_regs={'esi': 0}, out=[(WAD, 0x24, 'bytes'), logout(16)], n=60))
