"""helpers of the engine tests of 0x0C0000-0x0CFFFF"""
from xui21lib import *
def syserr(e):
    """Sys_Error returns here; its thunk passes the format string only"""
    e.stub('Sys_Error')
def cmd(e, *argv):
    """the tokens of the current console command (Cmd_Argc, Cmd_Argv)"""
    e.wu(0x378558, e.fn('argc')); e.wu(0x37855C, e.fn('argv', args='p')); e.wu(0x3720A8, e.cstr(''))
    e.wi(0x4253E8, len(argv)); e.wu(0x4251A8, *[e.cstr(a) for a in argv])
LISTS = 0x55231C
def blocks(e, l, n, sizes=(0, 1, 4, 16, 100, 1500, 4000)):
    """n blocks in memory list l; returns them (cache blocks have a user that points back)"""
    s = [e.r.choice(sizes) for _ in range(n)]; b = [e.alloc(16 + max(k, 4)) for k in s]
    for i, p in enumerate(b):
        u = e.alloc(4) if l == 2 else 0
        if u: e.wu(u, p + 16)
        e.wu(p, s[i], u, b[i + 1] if i + 1 < n else 0, b[i - 1] if i else 0)
    e.wu(LISTS + 8 * l, b[0] if n else 0, b[-1] if n else 0); return b
def escape(e, addr, name, nargs=0, after=1, sym=None, pop=0):
    """a function that never returns (ExitThread, an endless Sleep loop): the after-th call ends the test case; pop: stack arguments that
    the tested original takes off itself"""
    st = {'n': 0}
    def cb(u):
        sp = u.reg_read(UC_X86_REG_ESP); st['n'] += 1; a = struct.unpack('<%dI' % (nargs + 1), u.mem_read(sp, 4 * nargs + 4)); e.log.append((name, [('i', x) for x in a[1:]]))
        if st['n'] < after: u.reg_write(UC_X86_REG_ESP, sp + 4 + 4 * nargs); u.reg_write(UC_X86_REG_EIP, a[0]); return
        p = STK1 - 0x1000 - 4                    # the return address of the tested function is the topmost one
        while struct.unpack('<I', u.mem_read(p, 4))[0] != RET: p -= 4
        u.reg_write(UC_X86_REG_ESP, p + 4 + (pop if e.side == 'orig' else 0)); u.reg_write(UC_X86_REG_EAX, 0); u.reg_write(UC_X86_REG_EIP, RET)
    e.mc.hook(addr, cb)
    if sym and sym in e.mc.sym: e.mc.hook(e.mc.sym[sym], cb)
