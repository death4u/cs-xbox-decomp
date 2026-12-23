"""agent w16: gl_draw texture loading (GL_Bind 046900, GL_LoadTexture 048880)"""
from difftest import SCRATCH
from w3lib import Stubs, logout, wr
from w10env import run
G_GLT, G_NUMGL, G_XPRNUM, G_CUR, G_DEF, G_NOBIND, G_SC = 0x723280, 0x723268, 0x377788, 0x372A24, 0x741F30, 0x372954, 0x551D98
G_BIND, G_CTAB, G_CURPAL, G_HOOK, G_LSOFF, G_LSCNT, G_LSMAX, G_LAST = 0x6A8AA0, 0x6A88D8, 0x372A20, 0x43EB48, 0x5520B4, 0x37A5B8, 0x5520A8, 0x526BE8
FAKE = SCRATCH + 0xA0000
NAME = SCRATCH + 0x100
def gl(r, u, s):
    s.add(FAKE, ['s0', 's1'], retn=8); wr(u, G_BIND, 'I', FAKE)
    s.add(FAKE + 0x10, ['s0', 's1', 's2', 's3', 's4', 's5'], retn=24); wr(u, G_CTAB, 'I', r.choice([0, FAKE + 0x10]))
    wr(u, G_NOBIND, 'f', r.choice([0.0, 0.0, 1.0])); wr(u, G_DEF, 'i', 77); wr(u, G_CURPAL, 'i', r.choice([-1, 2, 3]))
def _bind(r, u):
    s = Stubs(u); gl(r, u, s)
    return [r.choice([0, 5, 0x10005, 0x30010, 0xFFFF, -1, r.randrange(1 << 20)])]
NAMES = [b'abcd', b'abce', b'abcf', b'wall', b'', b'x' * 70, b'sky', b'abd']
def _load(r, u):
    s = Stubs(u); gl(r, u, s)
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], eax=r.choice([-1, -1, -1, 40]))
    s.add(0x047990, ['eax', 'ebx']); s.add(FAKE + 0x20, ['s0$', 's1', 's2', 's3']); wr(u, G_HOOK, 'I', r.choice([0, FAKE + 0x20]))
    s.add(0x0480F0, ['s0', 's1', 's2', 's3', 's4', 's5']); s.add(0x048420, ['s0', 's1', 's2', 's3', 's4', 's5', 'esi'])
    s.add(0x0C2FE0, ['s0$', 's1', 's2']); s.add(0x0AC090, ['s0$'])
    n = r.choice([0, 3, 20, 1499]); wr(u, G_NUMGL, 'i', n); wr(u, G_XPRNUM, 'i', r.randrange(0, 2000)); wr(u, G_SC, 'i', r.randrange(1, 9))
    for i in range(min(n, 24)):
        g = G_GLT + 0x54 * i; u.mem_write(g, b'\0' * 0x54)
        wr(u, g, 'ihhiii', r.randrange(1, 3000), r.choice([-1, 0, 3, 5]), r.choice([-1, -1, 2]), r.choice([16, 32]), r.choice([16, 64]), 0)
        u.mem_write(g + 0x14, r.choice(NAMES)[:63])
    u.mem_write(NAME, r.choice(NAMES) + b'\0' * 8)
    wr(u, G_LSOFF, 'i', r.choice([0, 1])); wr(u, G_LSCNT, 'i', r.choice([-3, 0, 10])); wr(u, G_LSMAX, 'i', r.choice([0, 5, 50]))
    return [NAME, r.choice([0, 4, 5]), r.choice([16, 32]), r.choice([16, 64]), SCRATCH + 0x8000, r.randrange(2), r.choice([1, 2, 3, 4]), SCRATCH + 0x9000, r.randrange(3)]
ST = [(G_CUR, 4, 'bytes'), (G_CURPAL, 4, 'bytes'), logout(12)]
CASES = [
    dict(orig=0x046900, new='GL_Bind', args=_bind, orig_regs={'ecx': 0}, out=ST, n=200, run=run),
    dict(orig=0x048880, new='GL_LoadTexture', args=_load, ret='eax', out=ST + [(G_GLT, 0x54 * 26, 'bytes'), (G_NUMGL, 4, 'bytes'), (G_XPRNUM, 4, 'bytes'),
         (NAME, 80, 'bytes'), (G_LAST, 80, 'bytes'), (G_LSCNT, 4, 'bytes'), (G_LSMAX, 4, 'bytes')], n=600, run=run),
]
# ---- cache wads (draw.c) and decal textures ----
import struct as _st
WAD, CACHE, LUMPS, PATH = SCRATCH + 0x200, SCRATCH + 0x1000, SCRATCH + 0x3000, SCRATCH + 0x180
PICS = [b'decals.wad/{blood1', b'{blood1', b'lambda', b'x' * 70, b'', b'gfx/{scorch2.bmp', b'LAMBDA']
def wad(r, u, n, cmax, pics=PICS):
    u.mem_write(SCRATCH + 0x5000, b'decals.wad\0'); wr(u, WAD, 'IIiiIiiIi', SCRATCH + 0x5000, CACHE, n, cmax, LUMPS, 6, r.choice([0x20, 0x20, 0]), 0, r.choice([0, 0, 1]))
    for i in range(n): u.mem_write(CACHE + 0x44 * i, (r.choice(pics)[:63] + b'\0').ljust(0x40, b'\0')); wr(u, CACHE + 0x44 * i + 0x40, 'I', r.choice([0, SCRATCH + 0x9000]))
    for i in range(6): u.mem_write(LUMPS + 0x20 * i, bytes(16) + r.choice([b'{BLOOD1', b'LAMBDA', b'{SCORCH2', b'XXXXXXXXXXXXXXX']).ljust(16, b'\0'))
def _cidx(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$', 's1$', 's2']); n = r.randrange(0, 8); wad(r, u, n, r.choice([n, n + 1, 20]))
    u.mem_write(PATH, r.choice(PICS) + b'\0'); return [WAD, PATH]
def _cget(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$', 's1']); s.add(0x0C9080, ['s0'], eax=r.choice([0, 0, 0x1234]))
    s.add(0x043970, ['s0', 's1', 's2', 's3', 'ebx'], eax=r.choice([0, 1, 1]))
    vt = SCRATCH + 0x5100; f = SCRATCH + 0xA0100
    for k in range(0x20): wr(u, vt + 4 * k, 'I', 0)
    s.add(f, ['ecx', 's0$', 's1$', 's2'], retn=12, eax=r.choice([0, 0x77, 0x77])); s.add(f + 0x10, ['ecx', 's0'], retn=4)
    wr(u, vt + 0x2C, 'II', f, f + 0x10); wr(u, SCRATCH + 0x5200, 'I', vt); wr(u, 0x438C28, 'I', SCRATCH + 0x5200)
    n = r.randrange(1, 8); wad(r, u, n + 1, 20, [p for p in PICS if len(p) < 20]); wr(u, WAD + 8, 'i', n)   # names that fit COM_FileBase's 16 bytes
    return [WAD, r.randrange(0, n + 1)]
DATA = SCRATCH + 0x20000
def _miptex(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$', 's1$']); s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8'], eax=55); s.add(0x048740, ['eax$'])
    wad(r, u, 2, 20); wr(u, WAD + 0x18, 'i', 0x20); w, h = r.choice([(16, 16), (32, 64), (8, 8)]); pix = w * h; off0 = 0x28
    u.mem_write(DATA, b'\xcc' * 0x20); u.mem_write(DATA + 0x20, r.choice([b'{blood1', b'lambda', b'abcdefghijklmnop']).ljust(16, b'\0')[:16])
    wr(u, DATA + 0x30, 'II4I', w, h, off0, off0 + pix, off0 + pix + pix // 4, off0 + pix + pix // 4 + pix // 16)
    pal = DATA + 0x20 + off0 + pix + pix // 4 + pix // 16 + pix // 64 + 2
    u.mem_write(pal, bytes(r.randrange(256) for _ in range(765)) + r.choice([b'\0\0\xff', b'\0\0\xfe', b'\x01\0\xff']))
    wr(u, 0x55192C, 'i', r.choice([0, 1])); u.mem_write(0x743FC0, r.choice([b'', b'player', b'abcdefghijklmnopq']) + b'\0'); wr(u, 0x3729B4, 'i', r.randrange(3))
    return [WAD, DATA]
CASES += [
    dict(orig=0x043CF0, new='Draw_CacheIndex', args=_cidx, orig_regs={'eax': 0}, ret='eax', out=[(WAD, 0x24, 'bytes'), (CACHE, 0x44 * 21, 'bytes'), logout(2)], n=400, run=run),
    dict(orig=0x043790, new='Draw_CacheGet', args=_cget, orig_regs={'ecx': 1}, ret='eax', out=[logout(6)], n=400, run=run),
    dict(orig=0x048BD0, new='Draw_MiptexTexture', args=_miptex, out=[(DATA, 0x60, 'bytes'), logout(4)], n=300, run=run),
]
def _up16(r, u):
    s = Stubs(u); s.add(0x0AC090, ['s0$']); s.add(0x040790, ['s0$']); heap(u)
    s.add(0x0480F0, ['s0*64', 's1', 's2', 's3', 's4', 's5']); s.add(0x22C609, ['s0'])
    w, h = r.choice([(8, 8), (4, 2), (3, 3), (16, 4)]); d = SCRATCH + 0x8000; pal = SCRATCH + 0x9000
    u.mem_write(d, bytes(r.choice([0, 1, 255, r.randrange(256)]) for _ in range(w * h)) if r.random() < 0.8 else bytes(r.randrange(255) for _ in range(w * h)))
    u.mem_write(pal, bytes(r.randrange(256) for _ in range(772)))
    return [d, w, h, r.randrange(2), r.choice([0, 1, 2, 3, 4, 5]), r.randrange(3), r.choice([pal, pal, pal, 0])]
from w10env import heap
CASES += [dict(orig=0x048420, new='GL_Upload16', args=_up16, orig_regs={'esi': 6}, out=[(SCRATCH + 0x9000, 772, 'bytes'), (0x0C400000, 0x400, 'bytes'), logout(4)], n=500, run=run)]
def _up32(r, u):
    s = Stubs(u); heap(u); s.add(0x22C609, ['s0'])
    w, h = r.choice([(8, 8), (4, 2), (16, 4), (1, 1)]); sw, sh = r.choice([(0, 0), (w, h), (w, h), (w * 2, h), (w // 2 or 1, h), (w, 0)])
    def scaled(uc, regs, esp):
        a, b = _st.unpack('<II', uc.mem_read(esp + 4, 8)); uc.mem_write(a, _st.pack('<i', sw)); uc.mem_write(b, _st.pack('<i', sh))
    s.add(0x047990, ['eax', 'ebx'], fn=scaled); s.add(0x047FD0, ['s0', 's1', 's2', 's3', 'edx', 'edi'])
    s.add(0x047AE0, ['s0', 's1', 's2', 's3', 's4', 's5']); s.add(0x047CB0, ['s0', 's1', 's2', 's3', 's4', 's5']); s.add(0x047E90, ['s0', 'ecx', 'eax'])
    f = SCRATCH + 0xA0200; s.add(f, ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8', 's8*16'], retn=36); s.add(f + 0x10, ['s0', 's1', 's2'], retn=12)
    wr(u, 0x6A882C, 'II', f, 0); wr(u, 0x6A8F30, 'I', f + 0x10)
    wr(u, 0x37777C, 'f', r.choice([0.0, 1.0])); wr(u, 0x3774F8, 'f', r.choice([0.0, 1.0])); wr(u, 0x3729B0, 'ii', r.randrange(3), r.randrange(3))
    d = SCRATCH + 0x8000; u.mem_write(d, b''.join(_st.pack('<I', r.choice([0, 0x11223344, r.randrange(1 << 32)])) for _ in range(w * h)))
    return [d, w, h, r.randrange(2), r.choice([0, 1, 2, 3, 4]), r.randrange(5)]
CASES += [dict(orig=0x0480F0, new='GL_Upload32', args=_up32, out=[(0x55197C, 4, 'bytes'), (0x551978, 4, 'bytes'), (0x741F3C, 4, 'bytes'), (0x452808, 4, 'bytes'),
          (0x0C400000, 0x400, 'bytes'), logout(24)], n=500, run=run)]
