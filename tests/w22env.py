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
