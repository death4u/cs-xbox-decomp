"""p4: GpuMem_StaticInit (src/engine/static_ctors_c2.c), alone in its file: the original's SEH frame needs a GDT and FS,
which the emulator keeps for the rest of the process"""
from botlib_c24 import *
import re
from c2lib import R as _R
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EBP
R = dict(_R, esp=UC_X86_REG_ESP, ebp=UC_X86_REG_EBP)
_FS = {'hooked': False, 'fs0': 0xFFFFFFFF}
def _seh(e):
    """the original's SEH frames (mov reg, fs:[0] / mov fs:[0], reg): emulated by a code hook on fs-prefixed moves
    (the emulator has no usable FS segment in 32-bit mode)"""
    from unicorn import UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_EIP
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = False
    _FS['fs0'] = 0xFFFFFFFF
    if _FS['hooked']: return []
    _FS['hooked'] = True
    def hook(u, addr, size, ud):
        if u.mem_read(addr, 1)[0] != 0x64: return
        ins = next(md.disasm(bytes(u.mem_read(addr, 16)), addr))
        m = re.fullmatch(r'(e[a-z]{2}), dword ptr fs:\[0\]', ins.op_str)
        if ins.mnemonic == 'mov' and m: u.reg_write(R[m.group(1)], _FS['fs0'])
        else:
            m = re.fullmatch(r'dword ptr fs:\[0\], (e[a-z]{2})', ins.op_str)
            if ins.mnemonic != 'mov' or not m: raise RuntimeError('fs instruction %s %s' % (ins.mnemonic, ins.op_str))
            _FS['fs0'] = u.reg_read(R[m.group(1)])
        u.reg_write(UC_X86_REG_EIP, addr + ins.size)
    e.u.hook_add(UC_HOOK_CODE, hook)
    return []
def _gpu(e):
    e.stub('atexit'); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: e.alloc(max(a[0], 4))); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
    return _seh(e)
def _unseh(e):
    from unicorn.x86_const import UC_X86_REG_FS
    e.u.reg_write(UC_X86_REG_FS, 0)
CASES = [case('GpuMem_StaticInit', _gpu, n=3)]
