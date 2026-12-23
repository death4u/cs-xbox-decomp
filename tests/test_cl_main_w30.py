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
def resend(r, u):
    clear_trace(u); clear_log(u); patch_printf(u)
    stub(u, 0x06CC70, 'w15_sendpacket'); jmp(u, 0x06B7F0, sym('w30_strtoadr'))
    st(u, 0x03F160, 1, logs=('r:edi',), rets=(r.choice([0, 1]),)); st(u, 0x029310, 2); st(u, 0x0421F0, 3, logs=('z0', 's1'))
    st(u, 0x03DF70, 4, logs=('s0', 'z1'))
    u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 2, 2, 3]))); u.mem_write(0x5EF7C0, I(r.choice([0, 1])))
    u.mem_write(0x785788, I(r.choice([0, 0, 1]))); u.mem_write(0x7847CC, I(r.choice([0, 5])))
    u.mem_write(0x6CE040, struct.pack('<d', rt := r.uniform(0, 1e4)))
    u.mem_write(0x7847C0, struct.pack('<d', rt - r.choice([0.0, 1.0, 1.5, 5.0, 25.0, 30.0, 31.0, 100.0])))
    u.mem_write(0x371AE8, F(r.choice([0.5, 1.5, 3.0, 20.0, 25.0, float('nan')])))
    u.mem_write(0x7847C8, I(r.choice([0, 1, 3, 4, 7])))
    u.mem_write(0x784804, s0(r.choice([b'local', b'localhost', b'192.168.0.1:27015', b'xbox', b'x' * 300, b'host'])))
    return []
CASES += [
    dict(orig=0x0298F0, new='CL_CheckForResend', args=_fresh(resend), out=PRINTOUT + LOGOUT + TRACEOUT + [(0x7847C0, 12, 'bytes'), (0x7812E0, 4, 'bytes'), (0x7847D0, 1, 'bytes'),
         (0x784804, 260, 'bytes'), (0x785788, 4, 'bytes'), (0x551F9C, 4, 'bytes')], n=500),
]
def rcon(r, u):
    clear_trace(u); clear_log(u); patch_printf(u)
    stub(u, 0x0694C0, 'w15_oobprint'); jmp(u, 0x06B7F0, sym('w30_strtoadr')); st(u, 0x06CFD0, 1); st(u, 0x06D150, 2)
    u.mem_write(SCRATCH + 0x100, s0(r.choice([b'pass', b''])))
    u.mem_write(0x379604, I(r.choice([0, SCRATCH + 0x100, SCRATCH + 0x100, SCRATCH + 0x100])))
    u.mem_write(SCRATCH + 0x200, s0(r.choice([b'status', b'', b'kick x' * 300])))
    u.mem_write(0x5518E0, I(r.choice([0, SCRATCH + 0x200, SCRATCH + 0x200, SCRATCH + 0x200])))
    u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 3, 4, 5])))
    u.mem_write(SCRATCH + 0x300, s0(r.choice([b'', b'10.0.0.1:27015', b'xbad', b'host'])))
    u.mem_write(0x371AB8, I(SCRATCH + 0x300))
    u.mem_write(0x371AD4, F(r.choice([0.0, 27015.0, 65536.0, 1.5, 70000.0])))
    u.mem_write(0x7812EC, rnd(r, 20)); u.mem_write(0x3AEB88, rnd(r, 20)); u.mem_write(0x3AE680, rnd(r, 0x400))
    u.mem_write(0x448ABC, I(r.choice([0, 1, 2]))); u.mem_write(0x551E1C, I(r.choice([0, 1]))); u.mem_write(0x378854, I(r.choice([0, 1])))
    u.mem_write(0x551E6C, I(0))
    return []
CASES += [
    dict(orig=0x02A280, new='CL_Rcon_f', args=_fresh(rcon), out=PRINTOUT + LOGOUT + TRACEOUT + [(0x3AE680, 0x400, 'bytes'), (0x3AEB88, 20, 'bytes'),
         (0x448ABC, 4, 'bytes'), (0x378854, 4, 'bytes'), (0x551E6C, 4, 'bytes')], n=400),
]
def clinit(r, u):
    clear_trace(u); patch_printf(u)
    st(u, 0x0422A0, 1, logs=('s0',)); st(u, 0x03C760, 2, logs=('z0',)); st(u, 0x065760, 3, logs=('s0', 'z1', 'z2', 's3'))
    st(u, 0x033DE0, 4); st(u, 0x22C609, 5, logs=('s0',)); st(u, 0x03F540, 6, logs=('z0', 's1'), rets=(r.choice([0, 0x1234]),))
    st(u, 0x0B0A30, 7, logs=('s0',)); st(u, 0x01B8A0, 8, logs=('r:esi', 's0')); st(u, 0x0D7710, 9); st(u, 0x01CB40, 10); st(u, 0x045F70, 11, logs=('r:eax',))
    u.mem_write(0x552084, I(r.choice([0, 1]))); u.mem_write(0x552080, I(r.choice([0, 1]))); u.mem_write(0x5259E0, I(r.choice([2, 2, 1])))
    u.mem_write(0x552FA8, bytes([r.choice([0, 1])])); u.mem_write(0x551EFC, I(r.choice([0, 1]))); u.mem_write(0x551FF8, I(r.choice([0, 0x5000])))
    u.mem_write(0x749D40, rnd(r, 0x400)); u.mem_write(0x783808, rnd(r, 0x14)); u.mem_write(0x371A48, F(30.0))
    return []
CASES += [
    dict(orig=0x02BA10, new='CL_Init', args=_fresh(clinit), out=PRINTOUT + TRACEOUT + [(0x749D40, 0x37088, 'bytes'), (0x78380C, 0x10, 'bytes'), (0x785BA0, 8, 'bytes'),
         (0x551E0C, 8, 'bytes'), (0x551FF8, 4, 'bytes'), (0x371A48, 4, 'bytes')], n=40),
]
from w5util import set_args
def sens(r, u):
    u.mem_write(0x380944, F(r.choice([1.0, 2.0, 1.95, 1.91, 0.5, 0.52, 0.51, 0.3, 3.0, float('nan'), r.uniform(0, 3)]))); return []
def joy(r, u):
    u.mem_write(0x543A0C, I(SCRATCH + 0x100)); u.mem_write(SCRATCH + 0x100, rnd(r, 0x14)); return []
def cmdargs(r, u):
    clear_trace(u); patch_printf(u)
    st(u, 0x028F20, 1); st(u, 0x05C9D0, 2, logs=('s0',)); st(u, 0x02E3A0, 3, logs=('r:esi',))
    u.mem_write(0x5EF7C0, I(r.choice([0, 1]))); u.mem_write(0x749E58, rnd(r, 512)); u.mem_write(0x781310, struct.pack('<d', r.uniform(0, 1e4)))
    set_args(u, r.choice([['x'], ['x', r.choice(['cstrike', 'a' * 700, '', '0', '999', '1000', '20000', '20001', '5e3', 'abc', '1500.25'])], ['x', '1', '2']]))
    return []
def rate(r, u):   # the range message passes ints to %f: its second value is whatever follows on the stack, so only the format is logged
    cmdargs(r, u); st(u, 0x040790, 9, logs=('z0',)); return []
CASES += [
    dict(orig=0x029EA0, new='CL_IncreaseSensitivity_f', args=_fresh(sens), out=[(0x380944, 4, 'bytes')], n=100),
    dict(orig=0x029ED0, new='CL_DecreaseSensitivity_f', args=_fresh(sens), out=[(0x380944, 4, 'bytes')], n=100),
    dict(orig=0x029F00, new='CL_SetNormalJoystickMode_f', args=_fresh(joy), out=[(SCRATCH + 0x100, 0x14, 'bytes')], n=5),
    dict(orig=0x029F10, new='CL_SetInvertedJoystickMode_f', args=_fresh(joy), out=[(SCRATCH + 0x100, 0x14, 'bytes')], n=5),
    dict(orig=0x02B740, new='CL_FullServerinfo_f', args=_fresh(cmdargs), out=PRINTOUT + [(0x749E58, 512, 'bytes')], n=100),
    dict(orig=0x02B850, new='CL_GameDir_f', args=_fresh(cmdargs), out=PRINTOUT + TRACEOUT, n=100),
    dict(orig=0x02B950, new='CL_Rate_f', args=_fresh(rate), out=TRACEOUT + [(0x781310, 8, 'bytes')], n=200),
]
