"""w22env: test helpers for the engine renderer (agent w22).
qgl(s, r, u, names): every qgl pointer named gets a stub (stdcall, logs all its argument dwords); the log is compared."""
import os, re, struct
from difftest import SCRATCH
from w3lib import Stubs, logout, wr, f2i, i2f, sym, flush, LOG
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QFAKE = SCRATCH + 0xA8000       # fake addresses of the qgl entry points (0x10 each)
_q = None
def qtable():
    global _q
    if _q is None:
        _q = {}
        h = open(ROOT + '/src/engine/qgl_w22.h').read()
        for m in re.finditer(r'typedef .*?\(QGLAPI \*q(\w+)_t\)\((.*?)\);\nGLOBAL\(q\w+_t, q\w+\);\s*/\* ([0-9A-F]{6})', h):
            args = [a.strip() for a in m.group(2).split(',') if a.strip() and a.strip() != 'void']
            n = sum(2 if re.match(r'(const )?double\b', a) and '*' not in a else 1 for a in args)
            _q[m.group(1)] = (int(m.group(3), 16), n)
    return _q
PTRARGS = {'glVertex3fv': ['s0*12'], 'glVertex2fv': ['s0*8'], 'glColor4fv': ['s0*16'], 'glColor3fv': ['s0*12'], 'glColor4ubv': ['s0*4'],
           'glTexCoord2fv': ['s0*8'], 'glLoadMatrixf': ['s0*64'], 'glMultMatrixf': ['s0*64'], 'glFogfv': ['s0', 's1*16']}
def qgl(s, u, names, ret=None, args=None):
    """stub each qgl entry point of names ('glBegin', ...); ret: {name: eax}; args: {name: Stubs argument list}
    (pointer arguments of the usual vector entry points log the data they point at: PTRARGS)"""
    t = qtable()
    for i, n in enumerate(names):
        ptr, na = t[n]; f = QFAKE + 0x10 * i
        a = (args or {}).get(n) or PTRARGS.get(n) or ['s%d' % k for k in range(na)]
        s.add(f, a, retn=4 * na, eax=(ret or {}).get(n, 0))
        wr(u, ptr, 'I', f)
def rf(r, lo=-4000, hi=4000): return r.uniform(lo, hi)
def vec(u, a, *v): wr(u, a, '%df' % len(v), *v)
# ---- a small random BSP world in the scratch area (nodes, leaves, planes, surfaces, texinfo, light samples) ----
WORLD = SCRATCH + 0x40000       # model_t (0x188)
NODES = SCRATCH + 0x40200       # mnode_t 0x34 each
LEAFS = SCRATCH + 0x41000       # mleaf_t 0x3C each
PLANES = SCRATCH + 0x41C00      # mplane_t 0x14 each
SURFS = SCRATCH + 0x42000       # msurface_t 0x5C each
TEXI = SCRATCH + 0x46000        # mtexinfo_t 0x2C each
SAMP = SCRATCH + 0x48000        # light samples
G_WORLDMODEL = 0x778A68
def world(r, u, depth=4, nsurf=40, light=True):
    """a tree of 2^depth - 1 nodes over 2^depth leaves; every node owns a few of the nsurf surfaces"""
    u.mem_write(WORLD, b'\0' * 0x188)
    nn = (1 << depth) - 1; nl = 1 << depth
    for i in range(nl):
        a = LEAFS + 0x3C * i; u.mem_write(a, b'\0' * 0x3C); wr(u, a, 'ii', r.choice([-1, -2]), 0)
    for i in range(nn):
        a = NODES + 0x34 * i; p = PLANES + 0x14 * i
        t = r.randrange(4)
        if t < 3: n = [0.0, 0.0, 0.0]; n[t] = r.choice([1.0, -1.0])
        else:
            n = [r.uniform(-1, 1) for _ in range(3)]; l = sum(x * x for x in n) ** 0.5 or 1; n = [x / l for x in n]
        wr(u, p, '4f4B', *n, rf(r, -500, 500), min(t, 3), 0, 0, 0)
        kids = []
        for k in (2 * i + 1, 2 * i + 2):
            kids.append(NODES + 0x34 * k if k < nn else LEAFS + 0x3C * (k - nn))
        fs = r.randrange(0, nsurf); ns = r.choice([0, 1, 2, 4, 8])
        ns = min(ns, nsurf - fs)
        wr(u, a, 'ii6fIIIIHH', 0, 0, *([0.0] * 6), 0, p, kids[0], kids[1], fs, ns)
    for i in range(nsurf):
        a = SURFS + 0x5C * i; u.mem_write(a, b'\0' * 0x5C); ti = TEXI + 0x2C * (i % 16)
        ext = (r.randrange(0, 16) * 16, r.randrange(0, 16) * 16)
        smax, tmax = (ext[0] >> 4) + 1, (ext[1] >> 4) + 1
        styles = [r.choice([0, 1, 5, 63]) for _ in range(4)]; nst = r.choice([0, 1, 1, 2, 4])
        for k in range(nst, 4): styles[k] = 255
        samp = SAMP + 0x400 * i if light and r.random() < 0.9 else 0
        if samp: u.mem_write(samp, bytes(r.randrange(256) for _ in range(min(smax * tmax * 3 * max(nst, 1), 0x400))))
        wr(u, a + 8, 'i', r.choice([0, 0, 0, 0x20, 0x10, 0x4]))
        wr(u, a + 0x14, 'hhhh', r.randrange(-64, 64) * 16, r.randrange(-64, 64) * 16, *ext)
        wr(u, a + 0x2C, 'I', ti); u.mem_write(a + 0x3C, bytes(styles)); wr(u, a + 0x54, 'I', samp)
    for i in range(16):
        ti = TEXI + 0x2C * i
        v = [r.choice([0.0, 1.0, -1.0, r.uniform(-1, 1)]) for _ in range(6)]
        wr(u, ti, '8ffIi', *v[:3], rf(r, -100, 100), *v[3:], rf(r, -100, 100), 0.0, 0, 0)
    wr(u, WORLD + 0xA0, 'iI', nn, NODES); wr(u, WORLD + 0x88, 'iI', nl, LEAFS); wr(u, WORLD + 0xB0, 'iI', nsurf, SURFS)
    wr(u, WORLD + 0x17C, 'I', SAMP if light else 0)
    wr(u, G_WORLDMODEL, 'I', WORLD)
    return WORLD
def styles(r, u):
    wr(u, 0x6E7BA0, '256i', *[r.choice([0, 22, 256, 264, r.randrange(600)]) for _ in range(256)])
