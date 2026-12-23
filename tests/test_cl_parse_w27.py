"""w27: client message parsing (cl_parse.c) continued"""
import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
from w4util import jmp, sym
from test_cl_parse_w21 import _fresh, I, F, HEAPOUT
import w18util
from w18util import clear_trace, stubc, TRACEOUT, fld1
st = w18util.stub
NC = SCRATCH + 0x5000      # cls.netchan.message data
NCOUT = [(0x781344, 0x14, 'bytes'), (NC, 0x400, 'bytes')]
def netchan_msg(u, cur=0):
    u.mem_write(0x781344, I(0x1234, 0, NC, 0x400, cur)); u.mem_write(NC, bytes(0x400))
def fakeobj(u, at, slots):
    """an object at `at` whose vtable entries (slot: (id, logs, pops)) are traced stubs"""
    vt = at + 0x10; u.mem_write(at, I(vt)); u.mem_write(vt, bytes(0xC0))
    for k, (id, logs, pops) in slots.items():
        code = at + 0x200 + 0x10 * k; u.mem_write(vt + 4 * k, I(code)); st(u, code, id, logs=logs, pops=pops)
def s0(b): return b + b'\0'
LEVELS = [b'maps/de_dust.bsp', b'maps/cs_office.BSP', b'de_aztec', b'maps\\as_oilrig.bsp', b'a/b/c.bsp', b'x.bsp', b'/', b'q' * 50 + b'.bsp', b'maps/.bsp']
def serverinfo(r, u):
    clear_trace(u); patch_printf(u, 0x040790); fld1(u, 0x0AC240)
    st(u, 0x05BAB0, 1, logs=('r:ecx',)); st(u, 0x028E60, 2); st(u, 0x01CAC0, 3); st(u, 0x0421F0, 4, logs=('z0', 's1'))
    st(u, 0x02E2A0, 5); st(u, 0x02E2E0, 6, logs=('eax',)); st(u, 0x03D500, 7, logs=('s0', 's1')); st(u, 0x02E3A0, 8, logs=('r:esi',))
    st(u, 0x110280, 9, logs=('r:ebx',))
    u.mem_write(0x0C3E90, b'\x89\xc1'); st(u, 0x0C3E92, 10, logs=('r:ecx',))   # eax = the map name
    jmp(u, 0x02E440, sym('w27_preload')); st(u, 0x22C609, 12, logs=('s0',))
    st(u, 0x02CE20, 13, rets=(r.choice([0, 1, 1, 1]),)); st(u, 0x0B24E0, 19, logs=('ecx',)); st(u, 0x028F20, 20)
    fakeobj(u, SCRATCH + 0x7000, {1: (14, ('z0',), 4), 6: (15, (), 0)}); u.mem_write(0x438C2C, I(SCRATCH + 0x7000))
    fakeobj(u, SCRATCH + 0x7800, {0x30 // 4: (16, ('s0',), 4), 0x98 // 4: (17, ('z0',), 4), 0xA4 // 4: (18, ('s0', 's1'), 8)}); u.mem_write(0x438C28, I(SCRATCH + 0x7800))
    u.mem_write(0x5EF184, I(sym('w27_receipt')))
    u.mem_write(0x371CDC, F(r.choice([0.0, 1.0]))); u.mem_write(0x37A5B8, I(r.randrange(-2, 2))); u.mem_write(0x785474, I(5))
    u.mem_write(0x785458, I(r.choice([0, 0, 0, 1]))); u.mem_write(0x551D98, I(0x777)); u.mem_write(0x785470, I(r.choice([0, 0x4321])))
    u.mem_write(0x7481E0, s0(r.choice([b'D:\\cstrike', b'cstrike'])))
    u.mem_write(0x3772F8 + 0xC, F(r.choice([4096.0, 100.0, 50.0]))); u.mem_write(0x37730C + 0xC, F(r.choice([4096.0, 100.0, 300.0])))
    u.mem_write(0x7812E0, I(7)); u.mem_write(0x5518A8, b'\x09'); u.mem_write(0x785798, I(0x55)); u.mem_write(0x7493E0, bytes(16))
    h = bytes(r.randrange(256) for _ in range(16))
    u.mem_write(0x43EB9C, h + I(r.choice([0, 1, 1])))
    netchan_msg(u, r.choice([0, 0, 7]))
    key = bytes(r.randrange(256) for _ in range(r.choice([0, 1, 5, 20, 200])))
    data = I(r.choice([46, 46, 46, 45]), r.randrange(1 << 31), r.randrange(-1 << 31, 1 << 31)) + bytes(r.randrange(256) for _ in range(16))
    data += bytes([r.choice([1, 16, 17, 2, 0, 18, 255]), r.randrange(17), r.randrange(256)])
    data += s0(r.choice([b'cstrike', b'valve'])) + s0(b'Host name') + s0(r.choice(LEVELS)) + s0(r.choice([b'de_dust de_aztec', b'nope', b'', b'zz']))
    data += bytes([r.choice([0, 1, 1, 1])]) + bytes([len(key)]) + key + (h if r.random() < 0.6 else bytes(r.randrange(256) for _ in range(16)))
    if r.random() < 0.15: data = data[:r.randrange(len(data))]
    set_msg(u, data, bitreading=False)
    return []
CASES = [
    dict(orig=0x02E780, new='CL_ParseServerInfo', args=_fresh(serverinfo), out=PRINTOUT + MSGOUT + TRACEOUT + NCOUT + [
        (0x74A058, 4, 'bytes'), (0x551D98, 4, 'bytes'), (0x7791CC, 20, 'bytes'), (0x778A5C, 4, 'bytes'), (0x771224, 4, 'bytes'), (0x778A60, 4, 'bytes'),
        (0x778A34, 40, 'bytes'), (0x7812E0, 4, 'bytes'), (0x785798, 4, 'bytes'), (0x5518A8, 1, 'bytes'), (0x7493E0, 16, 'bytes'), (0x37A5B8, 4, 'bytes'),
        (0x526AE8, 64, 'bytes'), (0x785474, 4, 'bytes')], n=400),
]
def statsnd(r, u, replay=False):
    patch_printf(u); stub(u, 0x1011C0, 'w21_statsound')
    for k in range(4): u.mem_write(SCRATCH + 0x400 + 16 * k, b'snd%d\0' % k)
    for k in range(-1, 4): u.mem_write(0x772A2C + 4 * k, I(SCRATCH + 0x400 + 16 * (k % 4)))
    for k in range(-1, 0x600, 7): u.mem_write(0x5DF780 + 4 * k, I(SCRATCH + 0x400 + 16 * (k % 4)))
    u.mem_write(0x5518A4, I(r.choice([0, 0, 1]))); n = r.choice([0, 3, 49, 50]); u.mem_write(0x5518B0, I(n))
    u.mem_write(0x749400, bytes(r.randrange(256) for _ in range(0x24 * 51)))
    for i in range(51):
        u.mem_write(0x749400 + 0x24 * i + 0xC, I(r.choice([0, 1, 2, 3, 7, 14])))
        u.mem_write(0x749400 + 0x24 * i + 0x10, F(r.uniform(0, 1), r.uniform(0, 4)))
    data = b''.join(I(r.randrange(65536))[:2] for _ in range(3)) + bytes([r.choice([0, 1, 2, 3, 7, 14]), 0, r.randrange(256), r.randrange(256)])
    data += I(r.randrange(65536))[:2] + bytes([r.randrange(256), r.choice([0, 0x10, r.randrange(256)])])
    if r.random() < 0.1: data = data[:r.randrange(len(data))]
    set_msg(u, data, bitreading=False)
    return []
CASES += [
    dict(orig=0x02F160, new='CL_ParseStaticSound', args=_fresh(statsnd), out=PRINTOUT + MSGOUT + [(0x749400, 0x24 * 51, 'bytes'), (0x5518B0, 4, 'bytes')], n=400),
    dict(orig=0x02F420, new='CL_StartQueuedStaticSounds', args=_fresh(statsnd), out=PRINTOUT + MSGOUT + [(0x749400, 0x24 * 51, 'bytes'), (0x5518B0, 4, 'bytes')], n=100),
]
def movevars(r, u):
    clear_trace(u); st(u, 0x0421F0, 4, logs=('z0', 's1'))
    u.mem_write(0x377528 + 0xC, F(r.choice([4096.0, 100.0]))); u.mem_write(0x3774C4 + 0xC, F(r.choice([0.0, 5.0])))
    u.mem_write(0x551890, I(r.choice([0, SCRATCH + 0x1000]))); u.mem_write(0x6A9500, bytes(0x84))
    fl = [r.choice([4096.0, 100.0, 0.0, 5.0, r.uniform(-1e4, 1e4)]) for _ in range(16)]
    data = F(*fl) + bytes([r.randrange(256)]) + F(*[r.uniform(-1e3, 1e3) for _ in range(8)]) + s0(r.choice([b'desert', b'', b'x' * 40]))
    if r.random() < 0.1: data = data[:r.randrange(len(data))]
    set_msg(u, data, bitreading=False)
    return []
def soundfade(r, u):
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1e5)))
    data = bytes(r.randrange(256) for _ in range(4))
    set_msg(u, data[:r.choice([4, 4, 4, 0, 1, 2, 3])], bitreading=False)
    return []
CASES += [
    dict(orig=0x02F500, new='CL_ParseMovevars', args=_fresh(movevars), out=MSGOUT + TRACEOUT + [(0x6A9500, 0x84, 'bytes'), (SCRATCH + 0x1000, 0x800, 'bytes')], n=300),
    dict(orig=0x02FA10, new='CL_ParseSoundFade', args=_fresh(soundfade), out=MSGOUT + [(0x785630, 0x20, 'bytes')], n=100),
]
from w4util import patch_heap
def deltadesc(r, u):
    clear_trace(u); patch_printf(u, 0x05BD30); patch_heap(u)
    u.mem_write(SCRATCH + 0x40, I(r.choice([0, 0x5550])))
    st(u, 0x046070, 1, logs=('r:ecx',), rets=(r.choice([SCRATCH + 0x40] * 5 + [0]),)); st(u, 0x045670, 2, logs=('esi',))
    stub(u, 0x0448F0, 'w24_parsedelta')
    b = Bits().put(n := r.randrange(0, 20), 16)
    for j in range(n): b.put(r.randrange(256), 8)
    nm = r.choice([b'entity_state_t', b'', b'x' * 300])
    data = s0(nm) + b.bytes() + bytes(4)
    if r.random() < 0.1: data = data[:r.randrange(len(data))]
    set_msg(u, data, bitreading=False)
    return []
CASES += [
    dict(orig=0x02FAE0, new='CL_ParseDeltaDescription', args=_fresh(deltadesc), out=PRINTOUT + MSGOUT + TRACEOUT + HEAPOUT + [(SCRATCH + 0x40, 4, 'bytes')], n=300),
]
def dumpload(r, u):
    patch_printf(u)
    for i in range(64): u.mem_write(0x7492E0 + 4 * i, I(r.choice([0, 0, r.randrange(1000)]))); u.mem_write(0x749B20 + 4 * i, I(r.randrange(1 << 24)))
    u.mem_write(0x749C20, bytes(r.randrange(256) for _ in range(256)))
    return []
def resetframe(r, u):
    u.mem_write(SCRATCH + 0x1000, bytes(r.randrange(256) for _ in range(0x1B60)))
    u.mem_write(0x6CE040, struct.pack('<d', r.uniform(0, 1e5))); u.mem_write(0x74A280, struct.pack('<d', r.uniform(0, 1e5)))
    return [SCRATCH + 0x1000]
def usermsgs(r, u):
    n = r.randrange(0, 5); base = SCRATCH + 0x3000
    u.mem_write(0x5518AC, I(base if n else 0))
    for i in range(n):
        a = base + 0x20 * i
        u.mem_write(a, I(r.choice([56, 64, 70, 100 + i]), -1) + (r.choice([b'Health', b'', b'abcdefghijklmno']) + bytes(16))[:16] + I(a + 0x20 if i + 1 < n else 0, 0))
def msgname(r, u):
    usermsgs(r, u); u.mem_write(0x3AED20, bytes(r.randrange(256) for _ in range(256)))
    return [r.choice([0, 1, 7, 55, 56, 57, 64, 70, 100, 101, 102, r.randrange(-3, 300)])]
def fakefs(u):
    clear_trace(u); patch_printf(u)
    fakeobj(u, SCRATCH + 0x7800, {0x30 // 4: (16, ('s0',), 4)}); u.mem_write(0x438C28, I(SCRATCH + 0x7800))
    u.mem_write(SCRATCH + 0x7810 + 0x2C, I(sym('w27_fsopen'))); u.mem_write(SCRATCH + 0x7810 + 0x58, I(sym('w27_fswrite')))
    st(u, 0x03F450, 1, logs=('r:edi',))
def errmsg(r, u):
    fakefs(u); n = r.randrange(0, 40)
    u.mem_write(SCRATCH + 0x100, I(0, 0, SCRATCH + 0x200, 0x100, n)); u.mem_write(SCRATCH + 0x200, bytes(r.randrange(256) for _ in range(n)))
    return [SCRATCH + 0x100, r.randrange(1000), r.randrange(1000)]
def history(r, u):
    fakefs(u); usermsgs(r, u)
    u.mem_write(0x3AEBA0, b''.join(I(r.choice([0, 3, 55, 56, 64, 70, 100, r.randrange(256)]), r.randrange(4000), r.randrange(10000)) for _ in range(32)))
    u.mem_write(0x5518B4, I(r.randrange(1000))); u.mem_write(0x377DC0 + 0xC, F(r.choice([0.0, 1.0])))
    set_msg(u, bytes(r.randrange(256) for _ in range(r.randrange(1, 30))), bitreading=False); u.mem_write(0x748404, I(r.randrange(0, 30)))
    return [r.randrange(100), r.choice([0, 3, 55, 56, 64, 70, 100, r.randrange(256)])]
CASES += [
    dict(orig=0x02FEA0, new='CL_DumpMessageLoad_f', args=_fresh(dumpload), out=PRINTOUT, n=50),
    dict(orig=0x02FF50, new='CL_AddFrameMessageData', args=_fresh(dumpload), out=[(0x749B20, 256, 'bytes')], n=20),
    dict(orig=0x02FFB0, new='CL_ResetFrame', args=_fresh(resetframe), orig_regs={'eax': 0}, out=[(SCRATCH + 0x1000, 0x1B60, 'bytes')], n=20),
    dict(orig=0x030010, new='CL_MsgName', args=_fresh(msgname), orig_regs={'eax': 0}, ret='eax', out=[(0x3AED20, 256, 'bytes')], n=300),
    dict(orig=0x0300C0, new='CL_WriteErrorMessage', args=_fresh(errmsg), orig_regs={'ebx': 0}, out=PRINTOUT + TRACEOUT, n=50),
    dict(orig=0x0301B0, new='CL_WriteMessageHistory', args=_fresh(history), out=PRINTOUT + TRACEOUT + [(0x3AED20, 256, 'bytes')], n=200),
]
def consumer(u, addr, k, id, logs=()):
    """code at addr: msg_readcount += k, then a traced stub"""
    u.mem_write(addr, b'\x83\x05' + I(0x748404) + bytes([k])); st(u, addr + 7, id, logs=logs)
def servermsg(r, u):
    clear_trace(u); patch_printf(u, 0x040790, 0x05BD30)
    tab = SCRATCH + 0xA000; st(u, tab, 1, logs=('eax',))
    for c in range(56):
        if c >= 2 and r.random() < 0.9:
            a = tab + 0x20 * (c + 1); u.mem_write(0x371CF8 + 12 * c + 8, I(a))
            u.mem_write(a, b'\x83\x05' + I(0x748404) + bytes([r.choice([0, 1, 3])]) + b'\xb8' + I(100 + c)); jmp(u, a + 12, tab)
        else: u.mem_write(0x371CF8 + 12 * c + 8, I(0))
    if 0x02C510 not in w18util._saved: w18util._saved[0x02C510] = bytes(u.mem_read(0x02C510, 12))
    consumer(u, 0x02C510, r.choice([0, 2]), 2, logs=('eax',))
    st(u, 0x020B80, 3, logs=('s0', 'ebx')); st(u, 0x020D20, 4, logs=('s0', 'ebx'))
    u.mem_write(0x371A50 + 0xC, F(r.choice([0.0, 1.0, 2.0, 2.0]))); u.mem_write(0x377DC0 + 0xC, F(0.0))
    u.mem_write(0x371CF0, I(4)); u.mem_write(0x781320, I(r.randrange(1 << 20))); u.mem_write(0x74A064, I(r.randrange(4)))
    u.mem_write(0x74A2A0, bytes(r.randrange(256) for _ in range(0x1B60 * 4)))
    u.mem_write(0x7812E0, I(r.choice([5, 5, 3]))); u.mem_write(0x785628, I(r.randrange(-100, 1000)))
    u.mem_write(0x785458, I(r.choice([0, 0, 1]))); u.mem_write(0x785454, I(r.choice([0, 1]))); u.mem_write(0x785474, I(r.choice([0, 1])))
    u.mem_write(0x6CE048, I(r.randrange(1000))); u.mem_write(0x5518B4, I(r.randrange(1000))); u.mem_write(0x7492E0, bytes(r.randrange(256) for _ in range(0x540)))
    usermsgs(r, u)
    data = bytes(r.choice([1, 2, 3, 6, 15, 21, 23, 40, 41, r.randrange(2, 56), r.randrange(56, 256), 0 if r.random() < 0.05 else 1]) for _ in range(r.randrange(0, 30)))
    set_msg(u, data, bitreading=False); u.mem_write(0x748404, I(0))
    return [r.choice([0, 1])]
CASES += [
    dict(orig=0x030260, new='CL_ParseServerMessage', args=_fresh(servermsg), out=PRINTOUT + MSGOUT + TRACEOUT + [(0x74A2A0, 0x1B60 * 4, 'bytes'), (0x7492E0, 0x540, 'bytes'), (0x3AEBA0, 0x180, 'bytes'), (0x5518B4, 4, 'bytes')], n=400),
]
def rnd(r, k): return bytes(r.randrange(256) for _ in range(k))
def svc(r, u):
    """common state for the svc_ handlers of batch 2"""
    clear_trace(u); patch_printf(u, 0x040790, 0x05BD30, 0x0AC090)
    for a in (0x78578C, 0x784800, 0x6CE240, 0x6CE278, 0x6CE288, 0x638198, 0x7791C4, 0x7791C8, 0x7791E0, 0x7791E4): u.mem_write(a, I(0x55))
    u.mem_write(0x784800, I(r.randrange(0, 4))); u.mem_write(0x5EF7C0, I(r.choice([0, 1])))
    st(u, 0x06B7F0, 1, logs=('r:ecx', 's0')); st(u, 0x041F90, 2, logs=('s0', 'z1')); st(u, 0x046770, 3, logs=('esi',))
    st(u, 0x028F20, 4); st(u, 0x05C9D0, 5, logs=('s0',)); st(u, 0x029F20, 6); st(u, 0x0430C0, 7, logs=('eax', 'r:ecx')); st(u, 0x0421F0, 8, logs=('z0', 's1'))
    u.mem_write(0x543170, I(sym('w27_aim'))); u.mem_write(0x7481E0, r.choice([b'\0', b'cstrike\0']))
    u.mem_write(0x7863E0, rnd(r, 0x44 * 70))
SVCOUT = PRINTOUT + MSGOUT + TRACEOUT + [(0x78578C, 4, 'bytes'), (0x784800, 4, 'bytes'), (0x6CE240, 4, 'bytes'), (0x6CE278, 4, 'bytes'), (0x6CE288, 4, 'bytes'),
    (0x785760, 20, 'bytes'), (0x638198, 4, 'bytes'), (0x74A120, 12, 'bytes'), (0x552C10, 8, 'bytes'), (0x74A138, 8, 'bytes'), (0x7863E0, 0x44 * 70, 'bytes'),
    (0x7791C4, 8, 'bytes'), (0x7791E0, 8, 'bytes'), (0x778CAE, 4, 'bytes')]
def svcmsg(r, u):
    svc(r, u)
    data = r.choice([bytes([r.choice([0, 1, 2, 3, 255])]) + rnd(r, 20), bytes([2]) + b'127.0.0.1:27015\0', bytes([r.choice([0, 1, 5, 63, 64, 66, 200])]) + b'abcdefgh\0',
                     b'cstrike\0' + rnd(r, 1), rnd(r, 6), b'\0', bytes([r.randrange(256), r.randrange(256)]) + b'x' * 70 + b'\0'])
    set_msg(u, data[:r.choice([len(data)] * 4 + [r.randrange(len(data) + 1)])], bitreading=False)
    return []
for a, n in [(0x030650, 'CL_ParseHLTV'), (0x030960, 'CL_ParseSendExtraInfo'), (0x030AB0, 'CL_ParseSetAngle'), (0x030BF0, 'CL_ParseCrosshairAngle'),
             (0x030C90, 'CL_ParseLightStyle'), (0x030DE0, 'CL_ParseSignonNum'), (0x030E60, 'CL_ParseCDTrack'), (0x030EE0, 'CL_ParseWeaponAnim'),
             (0x030F60, 'CL_ParseDecalName'), (0x030FB0, 'CL_ParseRoomType'), (0x031B70, 'CL_Parse_VoiceInit')]:
    CASES.append(dict(orig=a, new=n, args=_fresh(svcmsg), out=SVCOUT, n=150))
CLOCKOUT = [(0x5518B8, 8, 'bytes'), (0x371960, 0x14, 'bytes'), (0x74A280, 0x20, 'bytes'), (0x748404, 4, 'bytes')]
def clock(r, u):
    D = lambda v: struct.pack('<d', v)
    u.mem_write(0x5518B8, D(r.choice([0.0, 0.0005, -0.0005, r.uniform(-0.1, 0.1), r.uniform(-2, 2), 1e-3, -0.0123])))
    u.mem_write(0x371960 + 0xC, F(r.choice([0.0, -1.0, 7.5, 1.0, 100.0, 0.3])))
    u.mem_write(0x371A00 + 0xC, F(r.choice([0.1, 1.0, 0.0])))
    t = r.uniform(0, 100); u.mem_write(0x74A280, D(r.uniform(0, 100)) + D(0) + D(t) + D(t + r.uniform(-0.1, 0.1)))
    u.mem_write(0x778A5C, I(r.choice([1, 16])))
    set_msg(u, F(r.choice([t, t + r.uniform(-0.05, 0.05), t + r.uniform(-3, 3)])), bitreading=False)
    return []
CASES += [
    dict(orig=0x030700, new='CL_AdjustClock', args=_fresh(clock), out=CLOCKOUT, n=500),
    dict(orig=0x030820, new='CL_ParseTime', args=_fresh(clock), out=CLOCKOUT, n=500),
]
def wrap(r, u):
    clear_trace(u)
    for k, (a, n) in enumerate([(0x023D10, 'CL_ParseClientdata'), (0x083750, 'R_ParseParticleEffect'), (0x02EF00, 'CL_ParseBaseline'), (0x0386A0, 'CL_ParseTEnt'),
            (0x02F160, 'CL_ParseStaticSound'), (0x02C2D0, 'CL_ParseNewUserMsg'), (0x02CA00, 'CL_UpdateUserinfo'), (0x02DC00, 'CL_ParseResourceList'),
            (0x02F500, 'CL_ParseMovevars'), (0x02B5E0, 'CL_SendResourceListBlock'), (0x02DFE0, 'CL_ParseCustomization'), (0x02FA10, 'CL_ParseSoundFade'),
            (0x030650, 'CL_ParseHLTV')]):
        stubc(u, a, n, 10 + k)
    return []
for a, n in [(0x030900, 'CL_Parse_ClientData'), (0x030D70, 'CL_Parse_Particle'), (0x030D80, 'CL_Parse_SpawnBaseline'), (0x030D90, 'CL_Parse_TempEntity'),
             (0x030E50, 'CL_Parse_SpawnStaticSound'), (0x031010, 'CL_Parse_NewUserMsg'), (0x031020, 'CL_Parse_UpdateUserinfo'), (0x031120, 'CL_Parse_ResourceList'),
             (0x031130, 'CL_Parse_NewMovevars'), (0x031140, 'CL_Parse_ResourceRequest'), (0x031150, 'CL_Parse_Customization'), (0x031160, 'CL_Parse_SoundFade'),
             (0x031A90, 'CL_Parse_HLTV')]:
    CASES.append(dict(orig=a, new=n, args=_fresh(wrap), out=TRACEOUT, n=3))
