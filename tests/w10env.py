"""w10env: test helpers for model loading (agent w10): a model_t, BSP lumps and the heap in the scratch area.
malloc goes to w10_test_malloc (src/test/heap_w10.c, heap at 0x0C400000); Sys_Error and other callees are stubbed
with w3lib's Stubs (their calls land in the compared log)."""
import struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, i2f, sym, flush, LOG
MOD = SCRATCH + 0x20000         # the model being loaded (0x188 bytes)
LUMP = SCRATCH + 0x100          # a lump_t
BUF = SCRATCH + 0x30000         # file data (mod_base)
AUX = SCRATCH + 0x60000         # planes / textures / etc. the loaders point into
HEAP = 0x0C400000
G_LOADMODEL, G_MODBASE, G_LOADNAME = 0x723224, 0x723264, 0x723200
G_MOD_KNOWN, G_MOD_NUMKNOWN, G_MOD_INFO = 0x6E88E0, 0x551984, 0x438C38
def heap(u):
    """the original malloc -> the w10 bump allocator (cleared per case: its pointer lives in the scratch page)"""
    t = sym('w10_test_malloc')
    u.mem_write(0x22D86A, b'\xe9' + struct.pack('<i', t - (0x22D86A + 5))); flush(u, 0x22D86A, 5)
    u.mem_write(HEAP, b'\0' * 0x20000)
def syserr(s, n=6):
    """log Sys_Error's format (CRC) and n more stack arguments, then return as the stub does"""
    return s.add(0x0AC090, ['s0$'] + ['s%d' % i for i in range(1, n + 1)])
def model(u, name=b'maps/test.bsp'):
    u.mem_write(MOD, b'\0' * 0x188); u.mem_write(MOD, name + b'\0')
    wr(u, G_LOADMODEL, 'I', MOD)
    return MOD
def lump(r, u, data, esize, funny=0.1):
    """data at BUF + random offset; filelen sometimes not a multiple of esize"""
    ofs = r.randrange(0, 64) * 4
    u.mem_write(BUF + ofs, data)
    n = len(data)
    if esize > 1 and r.random() < funny: n += r.randrange(1, esize)
    wr(u, LUMP, 'ii', ofs, n); wr(u, G_MODBASE, 'I', BUF)
    return LUMP
def rf(r, lo=-4000, hi=4000): return r.uniform(lo, hi)
HEAP_OUT = [(HEAP, 0x8000, 'bytes')]
def mod_out(): return [(MOD, 0x188, 'bytes')]
OUT = lambda: mod_out() + HEAP_OUT + [logout(8), (0x552324, 8, 'bytes')]
import random as _random
REG = None
def run(m, c, rng):
    """difftest's run_case with a short report: the first differing offsets of each output"""
    from difftest import REG as _REG
    bad = 0
    for i in range(c.get('n', 200)):
        seed = rng.random(); res = []
        for which in ('orig', 'new'):
            m.reset(); r = _random.Random(seed)
            args = c['args'](r, m.u)
            addr = c['orig'] if which == 'orig' else m.sym[c['new']]
            regs = None
            if which == 'orig' and 'orig_regs' in c:
                regs = {_REG[k]: args[j] for k, j in c['orig_regs'].items()}
                args = [a for j, a in enumerate(args) if j not in c['orig_regs'].values()]
            eax = m.call(addr, args, regs)
            if c.get('post'): c['post'](m.u)
            outs = [bytes(m.u.mem_read(a, n)) for a, n, k in c.get('out', [])]
            res.append((eax if c.get('ret') == 'eax' else None, outs))
        (e1, o1), (e2, o2) = res
        diffs = []
        if e1 != e2: diffs.append('eax %s/%s' % (e1, e2))
        for (a, n, k), x, y in zip(c.get('out', []), o1, o2):
            if x != y:
                d = [j for j in range(n) if x[j] != y[j]]
                diffs.append('%08X+%X: %s / %s' % (a, d[0], x[d[0] & ~3:(d[0] & ~3) + 16].hex(), y[d[0] & ~3:(d[0] & ~3) + 16].hex()))
        if diffs:
            bad += 1
            if bad <= 3: print('  mismatch case %d: %s' % (i, '; '.join(diffs)))
    return bad
