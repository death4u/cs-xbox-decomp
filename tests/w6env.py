"""w6env: a small server for the w6 tests (agent w6): edicts, clients, precache lists, models and sizebufs in the
scratch area.  Callee stubs and the call log come from w3lib (Stubs, logout)."""
import struct, zlib
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, i2f, cstr, flush, ftramp, FT_O, OUTF, LOG
EDICTS = SCRATCH + 0x20000; EDSZ = 0x318; NED = 16
CLIENTS = SCRATCH + 0x30000; CLSZ = 0x5010; NCL = 4
STR = SCRATCH + 0x50000         # strings
MODELS = SCRATCH + 0x60000      # model_t (0x200 each)
BUF = SCRATCH + 0x70000         # sizebuf data
MISC = SCRATCH + 0x7C000
G_SV_EDICTS, G_SV_NUM_EDICTS, G_SV_MAX_EDICTS = 0x62B420, 0x62B418, 0x62B41C
G_MODELS, G_MODEL_PRECACHE, G_SOUND_PRECACHE = 0x620110, 0x61F910, 0x621B10
G_DATAGRAM, G_SIGNON = 0x62B430, 0x62DBC0
G_CLIENTS, G_MAXCLIENTS = 0x636CE4, 0x636CE8
G_PRSTRINGS, GV = 0x3791EC, 0x63B000
VEC3_ORIGIN = 0x551DFC
def ed(i): return EDICTS + EDSZ * i
def cl(i): return CLIENTS + CLSZ * i
class Strs:
    def __init__(self, u, base=STR): self.u = u; self.p = base
    def add(self, s):
        if isinstance(s, str): s = s.encode()
        a = self.p; self.u.mem_write(a, s + b'\0'); self.p += (len(s) + 4) & ~3; return a
def edicts(r, u, n=NED, rnd=True):
    """n edicts (random entvars when rnd), sv.edicts / num_edicts / max_edicts"""
    for i in range(n):
        u.mem_write(ed(i), bytes(r.randrange(256) for _ in range(EDSZ)) if rnd else b'\0' * EDSZ)
        wr(u, ed(i), 'i', 0)
    wr(u, G_SV_EDICTS, 'I', EDICTS); wr(u, G_SV_NUM_EDICTS, 'ii', n, n + 8)
def sizebuf(u, addr, data, maxsize, cursize=0, flags=0, name=0):
    wr(u, addr, 'IiIii', name, flags, data, maxsize, cursize)
def clients(r, u, n=NCL):
    """svs.clients: netchan.message sizebufs (0x100 bytes of data each), fakeclient mostly 0"""
    wr(u, G_CLIENTS, 'Ii', CLIENTS, n)
    for i in range(n):
        sizebuf(u, cl(i) + 0x7C, BUF + 0x200 * i, 0x100, r.choice([0, 0, 5]), 0)
        wr(u, cl(i) + 0x2548, 'i', 1 if r.random() < 0.15 else 0)
def precache(r, u, s, table, names, n=None):
    """a NULL-terminated precache list of names"""
    for i, nm in enumerate(names): wr(u, table + 4 * i, 'I', s.add(nm))
    wr(u, table + 4 * len(names), 'I', 0)
def model(u, i, typ, mins=(0, 0, 0), maxs=(0, 0, 0), data=0):
    m = MODELS + 0x200 * i
    u.mem_write(m, b'\0' * 0x200)
    wr(u, m + 0x44, 'i', typ); wr(u, m + 0x54, '6f', *mins, *maxs); wr(u, m + 0x184, 'I', data)
    return m
def vec(r, u, a, lo=-500, hi=500):
    wr(u, a, '3f', *[r.uniform(lo, hi) for _ in range(3)]); return a
def bufs_out(n=0x400): return [(BUF, n, 'bytes')]
def edict_out(i, n=1): return [(ed(i), EDSZ * n, 'bytes')]
BSP = SCRATCH + 0x80000         # nodes, planes, surfaces, texinfo, textures of a test brush model
def bsp(r, u, mdl, nn=24, ns=40):
    """a random node tree (node i's children are later nodes or leaves) with planes and textured surfaces;
    returns (nodes, surfaces)"""
    nodes, planes, surfs, tinfo, tex, leaf = BSP, BSP + 0x1000, BSP + 0x2000, BSP + 0x4000, BSP + 0x5000, BSP + 0x5800
    wr(u, leaf, 'i', -1)
    for i in range(nn):
        t = r.randrange(3)
        n = [0.0, 0.0, 0.0]; n[t] = 1.0
        if r.random() < 0.4: n = [r.uniform(-1, 1) for _ in range(3)]
        wr(u, planes + 0x14 * i, '4fBBxx', *n, r.uniform(-200, 200), 0, 0)
        ch = [nodes + 0x34 * r.randrange(i + 1, nn) if i + 1 < nn and r.random() < 0.75 else leaf for _ in range(2)]
        fs = r.randrange(ns - 5); cnt = r.randrange(5)
        u.mem_write(nodes + 0x34 * i, struct.pack('<ii6fII2IHH', 0, 0, *[0.0] * 6, 0, planes + 0x14 * i, *ch, fs, cnt))
    for i in range(16):
        u.mem_write(tex + 0x40 * i, b'tex%d\0' % i)
        vec = [r.uniform(-1, 1) for _ in range(3)] + [r.uniform(-100, 100)] + [r.uniform(-1, 1) for _ in range(3)] + [r.uniform(-100, 100)]
        wr(u, tinfo + 0x30 * i, '9fIi', *vec, 1.0, tex + 0x40 * i, 0)
    for i in range(ns):
        u.mem_write(surfs + 0x5C * i, b'\0' * 0x5C)
        wr(u, surfs + 0x5C * i + 0x14, '4h', r.randrange(-300, 100), r.randrange(-300, 100), r.randrange(0, 400), r.randrange(0, 400))
        wr(u, surfs + 0x5C * i + 0x2C, 'I', tinfo + 0x30 * r.randrange(16))
    wr(u, mdl + 0xA4, 'I', nodes); wr(u, mdl + 0xB4, 'I', surfs)
    return nodes, surfs
