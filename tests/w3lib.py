"""w3lib: helpers for the weapon tests (agent w3).

Callee stubs: Stubs(u).add(addr, args=[...], retn=N, eax=V, st0=F) intercepts every call to `addr` (an original
function, or a fake vtable slot / engine function pointer in the scratch area), writes a log record of the arguments
into the scratch LOG (compared by the test like any output) and returns.  Argument tokens: 'eax','ecx','edx','ebx',
'esi','edi','ebp' (register), 's0','s1'.. (stack dword N after the return address), with '*n' to log n bytes at that
pointer instead of the pointer itself ('s2*12', 's2+0x10*12' for 12 bytes at s2 + 0x10), '$' to log the CRC of the string at that pointer ('s0$'); 'f:s0' logs nothing but is accepted for documentation.
Hooks are removed by Machine.reset, so they never leak into other tests."""
import struct, sys, zlib
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import *
from difftest import SCRATCH
LOG = SCRATCH + 0xC000          # dword count, then 0x80-byte records
LOGSZ = 0x80
TRAMP = SCRATCH + 0xB0000        # stub return trampolines (0x20 each)
FAKE = SCRATCH + 0xA0000         # fake addresses for vtable slots / engine pointers (0x10 each)
FT_O = SCRATCH + 0xF800          # float-return trampoline for the original
OUTF = SCRATCH + 0xF900          # st0 result
SAVE = SCRATCH + 0xF904
TGT = SCRATCH + 0xF908           # target of w3_ftramp (C side)
R = {'eax': UC_X86_REG_EAX, 'ecx': UC_X86_REG_ECX, 'edx': UC_X86_REG_EDX, 'ebx': UC_X86_REG_EBX,
     'esi': UC_X86_REG_ESI, 'edi': UC_X86_REG_EDI, 'ebp': UC_X86_REG_EBP}
_hooks = []
_patched = {}
_main = sys.modules['__main__']
if hasattr(_main, 'Machine') and not getattr(_main.Machine, '_w3', False):
    _reset = _main.Machine.reset
    def reset(self):
        while _hooks: self.u.hook_del(_hooks.pop())
        for a, b in _patched.items(): self.u.mem_write(a, b); flush(self.u, a, 5)
        _patched.clear()
        _reset(self)
    _call = _main.Machine.call
    def call(self, *a, **k):
        global _post
        # every call starts from a clean x87 state (a stack left unbalanced by an earlier case changes the results)
        self.u.reg_write(UC_X86_REG_FPCW, 0x37F); self.u.reg_write(UC_X86_REG_FPSW, 0); self.u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        e = _call(self, *a, **k)
        if FPCHECK:
            sw, cw = self.u.reg_read(UC_X86_REG_FPSW), self.u.reg_read(UC_X86_REG_FPCW)
            if (sw >> 11) & 7 or cw != 0x37F: print('  x87 after call: top %d cw %x' % ((sw >> 11) & 7, cw))
        p, _post = _post, None
        if p: p(self.u)
        return e
    _main.Machine.reset = reset; _main.Machine.call = call; _main.Machine._w3 = True
_post = None
FPCHECK = False
def post(fn):
    """run fn(u) after this case's call returns (e.g. canon() on string pointers in the outputs)"""
    global _post; _post = fn
def cstr(u, a):
    if not a: return b''
    return bytes(u.mem_read(a, 256)).split(b'\0')[0]
def canon(u, *addrs):
    """replace the string pointers stored at addrs by the CRC32 of the strings"""
    for a in addrs:
        v = struct.unpack('<I', u.mem_read(a, 4))[0]
        u.mem_write(a, struct.pack('<I', zlib.crc32(cstr(u, v)) if v else 0))
def flush(u, a, n):
    """drop translated code of [a, a+n) (unicorn may keep running stale translations of rewritten code)"""
    u.ctl_remove_cache(a & ~0xFFF, (a + n + 0xFFF) & ~0xFFF)
_syms = None
def sym(name):
    global _syms
    if _syms is None:
        from difftest import syms, ROOT
        _syms = syms(ROOT + '/build/decomp.elf')
    return _syms[name]
def fake(k): return FAKE + 0x10 * k
def f2i(x): return struct.unpack('<I', struct.pack('<f', x))[0]
def i2f(x): return struct.unpack('<f', struct.pack('<I', x & 0xFFFFFFFF))[0]
def wr(u, a, fmt, *v): u.mem_write(a, struct.pack('<' + fmt, *v))
class Stubs:
    def __init__(self, u):
        self.u = u; self.n = 0
        u.mem_write(LOG, b'\0' * 4)
    def add(self, addr, args=(), retn=0, eax=0, st0=None, fn=None):
        """fn(u, regs) runs before returning (side effects; may return a new eax)."""
        u = self.u; k = self.n; self.n += 1
        t = TRAMP + 0x20 * k
        code = b'\xa1' + struct.pack('<I', t + 0x1C)                       # mov eax, [t+1C]
        if st0 is not None: code += b'\xd9\x05' + struct.pack('<I', t + 0x18)  # fld dword [t+18]
        code += (b'\xc2' + struct.pack('<H', retn)) if retn else b'\xc3'
        u.mem_write(t, code); u.mem_write(t + 0x18, struct.pack('<fI', st0 or 0.0, eax & 0xFFFFFFFF)); flush(u, t, 0x20)
        if addr not in _patched: _patched[addr] = bytes(u.mem_read(addr, 5))
        u.mem_write(addr, b'\xe9' + struct.pack('<i', t - (addr + 5))); flush(u, addr, 5)   # jmp t
        def cb(uc, address, size, ud):
            esp = uc.reg_read(UC_X86_REG_ESP)
            rec = struct.pack('<I', k + 1)
            for a in args:
                if a.startswith('f:'): continue
                n = None; st = a.endswith('$'); a = a.rstrip('$')
                if '*' in a: a, n = a.split('*'); n = int(n, 0)
                off = 0
                if '+' in a: a, off = a.split('+'); off = int(off, 0)
                v = uc.reg_read(R[a]) if a in R else struct.unpack('<I', uc.mem_read(esp + 4 + 4 * int(a[1:]), 4))[0]
                v += off
                rec += struct.pack('<I', zlib.crc32(cstr(uc, v))) if st else bytes(uc.mem_read(v, n)) if n else struct.pack('<I', v)
            cnt = struct.unpack('<I', uc.mem_read(LOG, 4))[0]
            if cnt < 0x60:
                uc.mem_write(LOG + 4 + LOGSZ * cnt, rec[:LOGSZ].ljust(LOGSZ, b'\0'))
            uc.mem_write(LOG, struct.pack('<I', cnt + 1))
            if fn:
                e = fn(uc, {r: uc.reg_read(R[r]) for r in R}, esp)
                if e is not None: uc.mem_write(t + 0x1C, struct.pack('<I', e & 0xFFFFFFFF))
        _hooks.append(u.hook_add(UC_HOOK_CODE, cb, begin=t, end=t))
        return self
def logout(n=0x30): return (LOG, 4 + LOGSZ * n, 'bytes')
def ftramp(u, orig, new):
    """Float-returning function: test with orig=FT_O, new='w3_ftramp', out=[(OUTF, 4, 'f32')]."""
    rel = orig - (FT_O + 6 + 5)
    code = b'\x8f\x05' + struct.pack('<I', SAVE) + b'\xe8' + struct.pack('<i', rel) + b'\xd9\x1d' + struct.pack('<I', OUTF) \
        + b'\xff\x35' + struct.pack('<I', SAVE) + b'\xc3'
    u.mem_write(FT_O, code); flush(u, FT_O, len(code)); wr(u, TGT, 'I', sym(new))

def canon_s(u, addr, base):
    """string_t at addr (offset from base) -> CRC32 of the string"""
    v = struct.unpack('<I', u.mem_read(addr, 4))[0]
    u.mem_write(addr, struct.pack('<I', zlib.crc32(cstr(u, (v + base) & 0xFFFFFFFF))))
# test objects: weapon, its pev, player, player pev, edicts, fake vtable
W, WPEV, PL, PPEV, ED, VT, PLVT = SCRATCH + 0x1000, SCRATCH + 0x2000, SCRATCH + 0x3000, SCRATCH + 0x4000, SCRATCH + 0x5000, SCRATCH + 0x6000, SCRATCH + 0x6800
STRBASE = 0x300000
G_CLIENT, G_STRBASE, G_GLOBALS, G_ENGFUNCS = 0x7D6D4C, 0x3791EC, 0x527CE8, 0x527AA0
GV = SCRATCH + 0x7000            # globalvars
def objects(r, u, client=None):
    """a weapon (W) owned by a player (PL), both with pevs; vtables of fake slots (FAKE + 0x10 * slot / 0x100 + slot)."""
    for i in range(0x80): wr(u, VT + 4 * i, 'I', fake(i)); wr(u, PLVT + 4 * i, 'I', fake(0x80 + i))
    wr(u, W, 'II', VT, WPEV); wr(u, PL, 'II', PLVT, PPEV)
    wr(u, W + 0xB0, 'I', PL)
    wr(u, WPEV + 0x208, 'I', ED); wr(u, PPEV + 0x208, 'I', ED + 0x400)
    wr(u, G_CLIENT, 'I', r.choice([0, 1]) if client is None else client)
    wr(u, G_STRBASE, 'I', STRBASE); wr(u, G_GLOBALS, 'I', GV)
    wr(u, GV, 'f', r.uniform(0, 1000))
