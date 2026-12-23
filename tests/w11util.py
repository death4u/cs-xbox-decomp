"""w11util.py: helpers for w11's client tests"""
import struct
from difftest import SCRATCH
from w4util import sym, jmp
NETMSG = 0x6BA580
BITS = SCRATCH + 0x9000                      # message data
def set_msg(u, data, bitreading=True):
    """net_message = data; bit reading started at its first byte (as MSG_StartBitReading with msg_readcount 0)"""
    u.mem_write(BITS, data + b'\0' * 16)
    u.mem_write(NETMSG + 8, struct.pack('<I', BITS)); u.mem_write(NETMSG + 0xC, struct.pack('<I', len(data) + 16))
    u.mem_write(NETMSG + 0x10, struct.pack('<I', len(data)))
    u.mem_write(0x748404, struct.pack('<I', 0)); u.mem_write(0x748524, struct.pack('<I', 0))
    if bitreading: u.mem_write(0x42FFF8, struct.pack('<6I', 1, NETMSG, 0, 0, 0, BITS))
MSGOUT = [(0x42FFF8, 24, 'bytes'), (0x748404, 4, 'bytes'), (0x748524, 4, 'bytes')]
def ret_imm(u, addr, v): u.mem_write(addr, b'\xb8' + struct.pack('<I', v & 0xFFFFFFFF) + b'\xc3')
def ret_ecx(u, addr): u.mem_write(addr, b'\x89\xc8\xc3')
# the w11 transcript (stubs in src/test/stubs_w11.c): 0x0C0A0000.., length at 0x0C0AFFFC
LOG = 0x0C0A0000
def clear_log(u): u.mem_write(LOG, b'\0' * 0x4000); u.mem_write(LOG + 0xFFFC, b'\0' * 4)
LOGOUT = [(LOG, 0x4000, 'bytes'), (LOG + 0xFFFC, 4, 'bytes')]
def stub(u, addr, name): jmp(u, addr, sym(name))
def reglog(u, addr, nargs, regs='', ret=0):
    """w5's patch_reglog with the transcript cleared first (it lies outside the area difftest resets)"""
    from w5util import patch_reglog
    u.mem_write(0x0C010000, b'\0' * 0x1000); u.mem_write(0x0C010FFC, b'\0' * 4)
    patch_reglog(u, addr, nargs, regs, ret)
class Bits:
    """an LSB-first bit writer (MSG_WriteBits order)"""
    def __init__(self): self.v = 0; self.n = 0
    def put(self, val, nbits): self.v |= (val & ((1 << nbits) - 1)) << self.n; self.n += nbits; return self
    def bytes(self): return self.v.to_bytes((self.n + 7) // 8 + 1, 'little')
