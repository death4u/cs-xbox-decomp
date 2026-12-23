"""w30: client main (cl_main.c)"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F
import w18util
from w18util import clear_trace, TRACEOUT, fld1
st = w18util.stub
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
def s0(b): return b + b'\0'
def connect(r, u):
    clear_trace(u); clear_log(u); patch_printf(u); fld1(u, 0x0AC240)
    stub(u, 0x06CC70, 'w15_sendpacket'); jmp(u, 0x06B7F0, sym('w30_strtoadr'))
    st(u, 0x03F160, 1, logs=('r:edi',), rets=(r.choice([0, 1, 1]),)); st(u, 0x0290D0, 2); st(u, 0x028F20, 3); st(u, 0x05C9D0, 4, logs=('s0',))
    st(u, 0x029220, 6, rets=(SCRATCH + 0x300,)); u.mem_write(SCRATCH + 0x300, s0(r.choice([b'0123456789abcdef0123456789abcdef', b'', b'k' * 200])))
    u.mem_write(0x371CDC, F(r.choice([0.0, 1.0]))); u.mem_write(0x551898, bytes(8))
    u.mem_write(0x784804, s0(r.choice([b'local', b'LOCAL', b'192.168.0.1:27015', b'xbox', b'x' * 300, b'host'])))
    u.mem_write(0x7847D0, bytes([r.choice([0, 1, 2, 3, 3, 4])])); u.mem_write(0x7847CC, I(r.randrange(1 << 31)))
    u.mem_write(0x785148, s0(r.choice([b'\\name\\player\\rate\\9999', b'', b'\\x\\' + b'y' * 600])))
    u.mem_write(0x785B9C, I(r.choice([0, 10, 800, 801, -1, 400]))); u.mem_write(0x78579C, rnd(r, 0x400))
    u.mem_write(0x5EF7C0, I(r.choice([0, 1]))); u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1e4)))
    st(u, SCRATCH + 0x7000, 5, rets=(r.choice([7, -1, 12345]),)); u.mem_write(0x5EF154, I(SCRATCH + 0x7000))
    u.mem_write(SCRATCH + 0x7100, b'\x8b\x44\x24\x08\xc7\x00' + I(r.choice([0, 5, 300, 600])) + b'\x8b\x44\x24\x04\xc7\x00' + I(0x01424344) + b'\xb8' + I(r.choice([0, 1, 1])) + b'\xc3')
    u.mem_write(0x5EF13C, I(SCRATCH + 0x7100))
    return []
CASES = [
    dict(orig=0x029310, new='CL_SendConnectPacket', args=_fresh(connect), out=PRINTOUT + LOGOUT + TRACEOUT + [(0x7847C0, 12, 'bytes'), (0x7812E0, 4, 'bytes'), (0x7847D0, 1, 'bytes'), (0x551898, 8, 'bytes')], n=400),
]
