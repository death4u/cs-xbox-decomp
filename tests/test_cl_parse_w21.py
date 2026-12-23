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
            _snap[id(u)] = (bytes(u.mem_read(0x10000, 0x36C000 - 0x10000)), bytes(u.mem_read(0x10000000, __import__("w3lib").sym("_end") - 0x10000000)))  # the whole C image (code, rodata, data): it outgrew 2 MB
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
def sound(r, u):
    patch_printf(u); stub(u, 0x100F10, 'w21_dynsound'); stub(u, 0x1011C0, 'w21_statsound')
    u.mem_write(0x749D40, I(r.choice([900, 900, 10])))
    flags = r.randrange(512) if r.random() < 0.5 else r.choice([0, 0x10, 0x1F, 0x17, 0x08, 0x14])
    b = Bits().put(flags, 9)
    if flags & 1: b.put(r.randrange(256), 8)
    if flags & 2: b.put(r.randrange(256), 8)
    b.put(r.choice([6, 6, r.randrange(8)]), 3).put(r.randrange(2048) if r.random() < 0.3 else r.randrange(20), 11)
    num = r.choice([r.randrange(0x600), r.randrange(0x600, 0x10000), r.randrange(4)])
    b.put(num, 16 if flags & 4 else 8)
    data = b.bytes()[:-1] + bytes(r.randrange(256) for _ in range(12))
    if r.random() < 0.1: data = data[:r.randrange(len(data))]
    set_msg(u, data, bitreading=False); u.mem_write(0x748404, I(0))
    for k in range(4): u.mem_write(SCRATCH + 0x400 + 16 * k, b'snd%d\0' % k)
    for k in range(4): u.mem_write(0x772A2C + 4 * k, I(SCRATCH + 0x400 + 16 * k))
    for k in range(0, 0x600, 7): u.mem_write(0x5DF780 + 4 * k, I(SCRATCH + 0x400 + 16 * (k % 4)) if r.random() < 0.8 else I(0))
    return []
def userinfo(r, u):
    patch_printf(u, 0x040790, 0x05BC40); patch_log(u, 0x03D500, 2)
    slot = r.choice([0, 1, 16, 5, 3])
    kv = b''.join(b'\\' + k + b'\\' + v for k, v in r.sample([(b'name', r.choice([b'Bob', b'', b'x' * 40])), (b'model', b'gign'), (b'topcolor', b'12'),
        (b'bottomcolor', b'-3'), (b'*hltv', b'1'), (b'*tracker', b'777'), (b'rate', b'9999')], r.randrange(8)))
    data = bytes([slot]) + I(r.randrange(1 << 31)) + kv[:r.choice([len(kv)] * 3 + [300])] + b'\0' + bytes(r.randrange(256) for _ in range(16))
    if r.random() < 0.15: data = data[:r.randrange(6, len(data))]
    set_msg(u, data, bitreading=False)
    return []
from w4util import patch_log, CALLLOG
CASES += [
    dict(orig=0x02C7A0, new='CL_ParseStartSoundPacket', args=_fresh(sound), out=PRINTOUT + MSGOUT, n=400),
    dict(orig=0x02CA00, new='CL_UpdateUserinfo', args=_fresh(userinfo), out=PRINTOUT + MSGOUT + CALLLOG + [(0x7791F0, 0x24C * 17, 'bytes')], n=300),
]
SB = SCRATCH + 0x500
FNAMES = [b'maps/de_dust.bsp', b'../evil.cfg', b'server.cfg', b'sound/a.wav', b'models/x.mdl', b'a:b.txt', b'a\\b.txt', b'abc', b'a.b.c', b'x.dll', b'x.DLL', b'f.exe', b'g.vbs', b'h.com', b'i.bat', b'j.lst', b'k.cfg', b'l.bmp', b'gfx/m.tga', b'n.wavx', b'.wad', b'', b'x' * 300 + b'.wav']
def checkfile(r, u):
    patch_printf(u)
    u.mem_write(SB, I(0, 0, SCRATCH + 0x600, 0x400, r.choice([0, 5, 0x3F0])))
    u.mem_write(0x371B10, F(r.choice([0.0, 1.0, 1.0]))); u.mem_write(0x371B4C, F(r.choice([0.0, 1.0])))
    u.mem_write(0x7812E0, I(r.choice([5, 3, 4]))); u.mem_write(0x785788, I(r.choice([0, 0, 1]))); u.mem_write(0x785458, I(r.choice([0, 0, 1])))
    ret_imm(u, 0x03F500, r.choice([-1, -1, 0, 100]))
    u.mem_write(SCRATCH + 0x200, r.choice(FNAMES) + b'\0')
    return [SB, SCRATCH + 0x200]
def safefile(r, u):
    u.mem_write(SCRATCH + 0x200, r.choice(FNAMES) + b'\0')
    return [r.choice([SCRATCH + 0x200] * 9 + [0])]
def crcs(r, u):
    u.mem_write(0x0AC240, b'\xd9\xe8\xc3'); u.mem_write(0x371CDC, F(r.choice([0.0, 1.0])))
    u.mem_write(0x37A5B8, I(r.randrange(-3, 3))); u.mem_write(0x5EF7C0, I(r.randrange(2)))
    return []
RES = SCRATCH + 0x2000
def bspmodels(r, u):
    patch_printf(u)
    n = r.randrange(0, 8); nodes = [RES + 0x90 * k for k in range(n)]; ring = [0x749D44] + nodes
    for k, a in enumerate(nodes):
        nm = r.choice([b'*1', b'*12', b'models/a.mdl', b'*3']) + b'\0'
        u.mem_write(a, nm); u.mem_write(a + 0x40, I(r.choice([2, 2, 1]), r.randrange(512))); u.mem_write(a + 0x4C, bytes([r.randrange(4)]))
    for k, a in enumerate(ring):
        u.mem_write(a + 0x80, I(ring[(k + 1) % len(ring)], ring[k - 1]))
    patch_reglog(u, 0x048E40, 1, 'eax'); stub(u, 0x03DF70, 'w21_explain_log'); patch_reglog(u, 0x028F20, 0)
    patch_reglog(u, 0x048F30, 2, 'eax', ret=r.choice([0, 0x5555, 0x5555]))
    u.mem_write(SCRATCH + 0x200, r.choice(FNAMES[:5] + [b'MAPS/x.bsp', b'maps/x.bs']) + b'\0')
    return [r.choice([SCRATCH + 0x200] * 9 + [0])]
CASES += [
    dict(orig=0x02CBE0, new='CL_CheckFile', args=_fresh(checkfile), orig_regs={'edi': 0, 'ecx': 1}, ret='eax', out=PRINTOUT + [(SB, 0x14, 'bytes'), (SCRATCH + 0x600, 0x400, 'bytes')], n=300),
    dict(orig=0x02CD20, new='CL_IsSafeFileToDownload', args=_fresh(safefile), orig_regs={'edi': 0}, ret='eax', n=300),
    dict(orig=0x02CE20, new='CL_CheckCRCs', args=_fresh(crcs), ret='eax', out=[(0x526AE8, 256, 'bytes'), (0x37A5B8, 4, 'bytes'), (0x77F7C0, 4, 'bytes')], n=50),
    dict(orig=0x02CED0, new='CL_PrecacheBSPModels', args=_fresh(bspmodels), orig_regs={'eax': 0}, out=PRINTOUT + [(0x772228, 0x800, 'bytes')], n=300),
]
def mapname(r, u):
    u.mem_write(0x7812E0, I(r.choice([1, 3, 5])))
    u.mem_write(0x778A34, r.choice([b'maps/de_dust.bsp', b'maps\\cs_office.bsp', b'de_aztec', b'/a/b/c.d.e', b'a/', b'', b'x.y']) + b'\0')
    return [SCRATCH + 0x200, r.choice([0, 4, 40])]
def reslist(r, u, n=None):
    """two rings (749D44 on hand, 749DCC needed) of resources at RES"""
    for head, base in ((0x749D44, RES), (0x749DCC, RES + 0x1000)):
        k = r.randrange(0, 4) if n is None else n
        nodes = [base + 0x90 * i for i in range(k)]; ring = [head] + nodes
        for i, a in enumerate(nodes): u.mem_write(a + 0x4C, bytes([r.randrange(4)]))
        for i, a in enumerate(ring): u.mem_write(a + 0x80, I(ring[(i + 1) % len(ring)], ring[i - 1]))
RESOUT = [(RES, 0x400, 'bytes'), (RES + 0x1000, 0x400, 'bytes'), (0x749D44, 0x110, 'bytes')]
def addres(r, u):
    patch_printf(u, 0x040790, 0x0AC090); reslist(r, u)
    p = RES + 0x800
    u.mem_write(p + 0x80, I(r.choice([0, 0, 0x111]), r.choice([0, 0, 0x222])))
    if r.random() < 0.1: u.mem_write(0x749D44 + 0x80, I(0, 0))
    return [p, r.choice([0x749D44, 0x749DCC])]
def remres(r, u):
    patch_printf(u, 0x040790, 0x0AC090); reslist(r, u, r.randrange(1, 4))
    return [r.choice([RES, RES + 0x1000, RES + 0x90])] if r.random() < 0.95 else [0x749D44]
def hascust(r, u):
    for pl in range(17):
        n = r.randrange(0, 4); base = SCRATCH + 0x2000 + pl * 0x400
        u.mem_write(0x7791F0 + 0x24C * pl + 0x234, I(base if n else 0))
        for i in range(n): u.mem_write(base + 0xA8 * i + 0x44, I(r.randrange(4))); u.mem_write(base + 0xA8 * i + 0xA0, I(base + 0xA8 * (i + 1) if i + 1 < n else 0))
    return [r.randrange(17), r.randrange(5)]
def reqmissing(r, u):
    patch_printf(u, 0x040790, 0x0AC090); reslist(r, u)
    u.mem_write(0x785590, I(r.choice([0, 0, 1]))); u.mem_write(0x785610, I(r.choice([0, 1]))); u.mem_write(0x7812E0, I(r.choice([4, 4, 3])))
    return []
def freeents(r, u):
    patch_heap(u); u.mem_write(0x551890, I(r.choice([0, 0x1111]))); u.mem_write(0x551EF4, I(r.choice([0, 0x2222]))); u.mem_write(0x551EF0, I(5))
    return []
CASES += [
    dict(orig=0x02D290, new='CL_GetMapBaseName', args=_fresh(mapname), orig_regs={'edi': 0}, ret='eax', out=[(SCRATCH + 0x200, 64, 'bytes')], n=100),
    dict(orig=0x02D490, new='CL_AddToResourceList', args=_fresh(addres), orig_regs={'eax': 0, 'ecx': 1}, out=PRINTOUT + RESOUT + [(RES + 0x800, 0x90, 'bytes')], n=200),
    dict(orig=0x02D500, new='CL_RemoveFromResourceList', args=_fresh(remres), orig_regs={'esi': 0}, out=PRINTOUT + RESOUT, n=200),
    dict(orig=0x02DE70, new='CL_PlayerHasCustomization', args=_fresh(hascust), orig_regs={'eax': 0, 'ecx': 1}, ret='eax', n=200),
    dict(orig=0x02E230, new='CL_RequestMissingResources', args=_fresh(reqmissing), ret='eax', out=PRINTOUT + RESOUT + [(0x785590, 4, 'bytes'), (0x785610, 4, 'bytes')], n=200),
    dict(orig=0x02E2A0, new='CL_FreeEntities', args=_fresh(freeents), out=[(0x551890, 4, 'bytes'), (0x551EF0, 8, 'bytes'), (0x0C00B000, 16, 'bytes'), (0x0C00BFFC, 4, 'bytes')], n=20),
]
