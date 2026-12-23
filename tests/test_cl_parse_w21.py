"""w21: client message parsing (cl_parse.c)"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT, patch_reglog
from w4util import jmp, sym, patch_heap
I = lambda *v: struct.pack('<%di' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
import w5util
_snap = {}
def _fresh(f):
    """w15's isolation: restore code patched by an earlier case and flush unicorn's translations"""
    def g(r, u):
        if id(u) not in _snap:
            _snap[id(u)] = (bytes(u.mem_read(0x10000, 0x36C000 - 0x10000)), bytes(u.mem_read(0x10000000, 0x200000)))
        a, b = _snap[id(u)]
        u.mem_write(0x10000, a); u.mem_write(0x10000000, b)
        w5util._tramp.clear()
        u.mem_write(0x0E000000 - 0x4000, bytes(0x4000))   # the stack: uninitialised locals read the same in both
        res = f(r, u)
        u.ctl_flush_tb()
        return res
    return g
HEAPOUT = [(0x0C00C000, 0x800, 'bytes'), (0x0C00FFFC, 4, 'bytes')]
def getmodel(r, u):
    patch_printf(u); patch_reglog(u, 0x048F30, 2, 'eax')
    u.mem_write(0x0AC240, b'\xd9\xe8\xc3')
    i = r.randrange(512)
    m = SCRATCH + 0x100
    u.mem_write(m + 0x40, I(r.choice([0, 1, 1, 2])))
    u.mem_write(0x772228 + 4 * i, I(r.choice([0, m, m])))
    u.mem_write(0x371CB4, F(r.choice([0.0, 0.0, 1.0, -0.0])))
    return [i]
def entnum(r, u):
    patch_printf(u, 0x040790, 0x05BD30)
    u.mem_write(0x551890, I(SCRATCH + 0x1000))
    n = r.randrange(0, 20); u.mem_write(0x778A70, I(n)); u.mem_write(0x749D40, I(r.choice([20, 30, 5])))
    return [r.choice([r.randrange(0, 25), n, n - 1, n + 1])]
ENTOUT = [(SCRATCH + 0x1000, 0x74C * 26, 'bytes'), (0x778A70, 4, 'bytes')] + PRINTOUT
NAMES = [b'Health', b'HEALTH', b'Damage', b'ScoreInfo', b'TeamInfo', b'abcdefghijklmnop', b'Money', b'']
LIST = SCRATCH + 0x3000
def mklist(r, u):
    n = r.randrange(0, 8); hooks = [0, sym('w19_usermsg_log')]
    for k in range(n):
        nm = r.choice(NAMES)[:15] + b'\0'
        u.mem_write(LIST + 0x20 * k, I(r.choice([56, 60, 64 + k, 200, 100]), r.choice([-1, 0, 4, 10, 200])) + (nm + bytes(16))[:16]
                    + I(LIST + 0x20 * (k + 1) if k + 1 < n else 0, r.choice(hooks + [hooks[1]])))
    u.mem_write(0x5518AC, I(LIST if n else 0))
    patch_heap(u); patch_printf(u, 0x040790, 0x05BD30)
LISTOUT = [(LIST, 0x100, 'bytes'), (0x5518AC, 4, 'bytes')] + HEAPOUT + PRINTOUT
def newmsg(r, u):
    mklist(r, u)
    nm = (r.choice(NAMES) + bytes(16))[:16]
    if r.random() < 0.2: nm = bytes(r.randrange(1, 256) for _ in range(16))
    data = bytes([r.randrange(256), r.choice([255, 0, 8, r.randrange(256)])]) + nm
    set_msg(u, data[:r.choice([len(data)] * 4 + [r.randrange(len(data))])], bitreading=False)
    return []
def dispatch(r, u):
    mklist(r, u)
    data = bytes(r.randrange(256) for _ in range(250))
    set_msg(u, data[:r.choice([250, 250, r.randrange(250)])], bitreading=False)
    return [r.choice([56, 60, 64, 65, 200, 100, 55, 255, 300, r.randrange(256)])]
def direct(r, u):
    mklist(r, u)
    u.mem_write(SCRATCH + 0x200, r.choice(NAMES) + b'\0'); u.mem_write(SCRATCH + 0x300, bytes(range(64)))
    return [SCRATCH + 0x200, r.randrange(0, 64), SCRATCH + 0x300]
def hook(r, u):
    mklist(r, u)
    u.mem_write(SCRATCH + 0x200, r.choice(NAMES + [b'averyveryverylongname']) + b'\0')
    return [SCRATCH + 0x200, r.choice([0, sym('w19_usermsg_log'), 0x1234])]
CASES = [
    dict(orig=0x02C200, new='CL_GetModelByIndex', args=getmodel, orig_regs={'edi': 0}, ret='eax', out=PRINTOUT, n=100),
    dict(orig=0x02C270, new='CL_EntityNum', args=entnum, orig_regs={'esi': 0}, ret='eax', out=ENTOUT, n=200),
    dict(orig=0x02C2D0, new='CL_ParseNewUserMsg', args=newmsg, out=LISTOUT + MSGOUT, n=300),
    dict(orig=0x02C510, new='DispatchUserMsg', args=dispatch, orig_regs={'eax': 0}, out=LISTOUT + MSGOUT + [(0x3AEE20, 192, 'bytes')], n=300),
    dict(orig=0x02C5E0, new='DispatchDirectUserMsg', args=direct, ret='eax', out=LISTOUT, n=300),
    dict(orig=0x02C690, new='HookServerMsg', args=hook, ret='eax', out=LISTOUT, n=300),
]
for _c in CASES: _c['args'] = _fresh(_c['args'])
