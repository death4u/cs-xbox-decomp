"""test_sxwad_real_p4.py (p4): the SXWad reader (test_sxwad_w9.py's harness) on the real de_aztec.SXWad from the disc
(/home/claude/disc, read-only, never committed; skipped when absent). The fake disc file holds the archive's first
0x2F0000 bytes (the harness has 3 MB below its heap): the whole directory (1337 entries) and every entry that ends
before that (the textures .xpr, the loading screens, the .cfg files ...).
  - SXWad_ConstructOpen: the real directory into the map (heap, object compared)
  - SXWad_OpenEntry + SXWad_Read: real compressed entries inflated (in pieces of several sizes), output compared
  - SXWad_EntrySize / SXWad_Exists on real names, in the case and slash variants the engine passes"""
import os, struct
from difftest import SCRATCH
from w9util import *
from w3lib import wr
import realmap_p4 as M
DISC = '/home/claude/disc/' + M.ARCH
LIMIT = 0x2F0000
DATA = open(DISC, 'rb').read(LIMIT) if os.path.exists(DISC) else None
NAME = SCRATCH + 0x22000
OUTB = SCRATCH + 0x60000
def entries():
    ver, count, tend, flags = struct.unpack_from('<4I', DATA, 0)
    o = 16; out = []
    for _ in range(count):
        size, csize, off, nl = struct.unpack_from('<4I', DATA, o); o += 16
        name = DATA[o:o + nl].split(b'\0')[0].decode('latin1'); o += (nl + 4) & ~3
        out.append((name, size, csize, off))
    return out
ENTS = entries() if DATA else []
READABLE = [e for e in ENTS if e[3] + e[2] <= LIMIT and e[1] != 0xFFFFFFFF]
def _open_real(r, u):
    heap(u); xapi(u, DATA)
    u.mem_write(PATH, b'D:\\' + M.ARCH.encode() + b'\0')
    return [OBJ, PATH]
def _opened(r, u):
    heap(u); xapi(u, DATA); u.mem_write(PATH, b'D:\\' + M.ARCH.encode() + b'\0')
    call(u, 0x1FBB10, [OBJ, PATH]); u.mem_write(LOG, b'\0' * 4)
def _variant(r, nm):
    nm = ''.join(c.upper() if r.random() < 0.3 else c for c in nm)
    return ''.join('/' if c == '\\' and r.random() < 0.5 else c for c in nm)
def _exists(r, u):
    _opened(r, u)
    nm = _variant(r, r.choice(ENTS)[0]) if r.random() < 0.9 else 'maps\\nothere.bsp'
    u.mem_write(NAME, nm.encode()[:250] + b'\0')
    return [OBJ, NAME]
def _read(r, u):
    _opened(r, u)
    e = r.choice(READABLE)
    u.mem_write(NAME, _variant(r, e[0]).encode()[:250] + b'\0')
    call(u, 0x1FC6B0, [NAME], {'edi': OBJ})
    for _ in range(r.choice([0, 0, 1, 2])): call(u, 0x1FC970, [OUTB, r.choice([1, 333, 4096, 70000])], {'esi': OBJ})
    u.mem_write(OUTB, b'\0' * 0x40000); u.mem_write(LOG, b'\0' * 4)
    return [OBJ, OUTB, r.choice([16, 4096, 0x20000, 0x3FFFF])]
READOUT = OBJOUT + HEAPOUT + XOUT + [(OUTB, 0x40000, 'bytes'), (0x5CFDF8, 0x1000, 'bytes')]
import difftest as _dt
def _strict(m, c, rng):
    old = m.strict; m.strict = True
    try: return _dt.run_case(m, c, rng)
    finally: m.strict = old
# de_aztec keeps the full case counts; the other maps (tools/real_maps.py) run a third of them: the reader is the same,
# only the directory and the entries differ
K = 1 if M.MAP == 'de_aztec' else 3
CASES = []
if DATA:
    CASES += [
        dict(orig=0x1FBB10, new='SXWad_ConstructOpen', args=_open_real, ret='eax', out=OBJOUT + HEAPOUT + XOUT, n=2, run=_strict),
        dict(orig=0x1FC5D0, new='SXWad_EntrySize', args=_exists, orig_regs={'edi': 0}, ret='eax', out=HEAPOUT, n=60 // K),
        dict(orig=0x1FC4F0, new='SXWad_Exists', args=_exists, orig_regs={'edi': 0}, ret='eax_lo8', out=HEAPOUT, n=60 // K),
        dict(orig=0x1FC970, new='SXWad_Read', args=_read, orig_regs={'esi': 0}, ret='eax', out=READOUT, n=40 // K, run=_strict),
    ]
