"""test_hullcheck_real_p4.py (p4): SV_RecursiveHullCheck on a real map's clipping hulls (REALMAP, default de_aztec),
original vs C, the trace_t compared bit for bit. The map is loaded once by the original (as test_lightcache_real_p4);
the traces are the kinds the game makes: player-hull moves of a few units from entity origins, ground checks
straight down, long point traces (bullets, sight lines) between origins, and point-hull traces of every length.
Prints the instructions per trace of both sides (tools/inscount.py)."""
import struct, random
from w10env import *
import test_lightcache_real_p4 as LC
import realmap_p4 as M
TR = SCRATCH + 0x400; P1 = SCRATCH + 0x300; P2 = SCRATCH + 0x310
HULLS = 0xD0                                # model_t.hulls[4], hull_t 0x28 bytes
def traces(r, org, n):
    out = []
    for _ in range(n):
        o = list(r.choice(org)) if org and r.random() < 0.85 else [r.uniform(-3000, 3000) for _ in range(3)]
        k = r.random()
        if k < 0.35:                          # a movement step
            h = 1; d = [r.uniform(-24, 24), r.uniform(-24, 24), r.uniform(-18, 18)]
            e = [o[i] + d[i] for i in range(3)]
        elif k < 0.55:                        # a ground check
            h = r.choice([1, 1, 3]); e = [o[0], o[1], o[2] - r.choice([2, 18, 64])]
        elif k < 0.8:                         # a sight line / bullet to another origin
            h = 0; e = list(r.choice(org)) if org else [r.uniform(-3000, 3000) for _ in range(3)]
            e[2] += r.choice([0, 17, 28])
        else:                                 # any point trace
            h = 0; e = [o[i] + r.uniform(-4096, 4096) for i in range(3)]
        out.append((h, o, e))
    return out
def one(m, which, h, s, e):
    u = m.u; u.mem_write(P1, struct.pack('<3f', *s)); u.mem_write(P2, struct.pack('<3f', *e))
    u.mem_write(TR, struct.pack('<5i', 1, 0, 0, 0, 0x3F800000) + struct.pack('<3f', *e) + b'\0' * 0x20)   # as SV_ClipMoveToEntity sets it up
    hull = MOD + HULLS + 0x28 * h; first = struct.unpack('<i', u.mem_read(hull + 8, 4))[0]
    args = [hull, first, 0, 0x3F800000, P1, P2, TR]
    eax = m.call(0x0B7E80 if which == 'orig' else m.sym['SV_RecursiveHullCheck'], args)
    return eax, bytes(u.mem_read(TR, 0x38))
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    LC.loaded(m); u = m.u
    from inscount import InsCount
    ic = InsCount(u); cost = {'orig': 0, 'new': 0}; bad = 0
    r = random.Random(7); T = traces(r, LC.origins(), c.get('ntr', 3000))
    for h, s, e in T:
        res = {}
        for w in ('orig', 'new'):
            ic.start(); res[w] = one(m, w, h, s, e); cost[w] += ic.stop()
        if res['orig'] != res['new']:
            bad += 1
            if bad <= 3: print('  hull %d %s -> %s: %s / %s' % (h, s, e, res['orig'], res['new']))
    print('  %d traces: instructions per trace: original %.0f, C %.0f' % (len(T), cost['orig'] / len(T), cost['new'] / len(T)))
    return bad
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x0B7E80, new='SV_RecursiveHullCheck', args=None, n=1, run=run, label=M.MAP + ' real hulls'))
