import struct
from difftest import SCRATCH
from w18util import stub, stubc, clear_trace, TRACEOUT, fld1
I = lambda *v: struct.pack('<%di' % len(v), *v)
F = lambda *v: struct.pack('<%df' % len(v), *v)
D = lambda *v: struct.pack('<%dd' % len(v), *v)
def cvar(u, addr, v): u.mem_write(addr + 12, F(v))
def filtertime(r, u):
    clear_trace(u)
    cvar(u, 0x377D84, r.choice([0.0, 0.0, -1.0, 0.01, r.uniform(0, 0.1)]))      # host_framerate
    cvar(u, 0x377CF4, r.choice([1.0, 1.0, 0.5, r.uniform(0, 3)]))              # sys_timescale
    cvar(u, 0x377CE0, r.choice([0.0, -1.0, 60.0, r.uniform(0, 200)]))          # sys_ticrate
    cvar(u, 0x377D08, r.choice([0.0, 0.2, 60.0, 100.0, 150.0, 10.0, r.uniform(0, 200)]))   # fps_max
    cvar(u, 0x377D1C, r.choice([0.0, 0.0, 30.0, r.uniform(-5, 200)]))          # fps_modem
    cvar(u, 0x377DC0, r.choice([0.0, 0.0, 1.0]))                               # developer
    u.mem_write(0x5EF7C0, I(r.choice([0, 1])))
    u.mem_write(0x5EF7C4, I(r.choice([0, 1, 7])))
    u.mem_write(0x636CE8, I(r.choice([1, 2])))
    u.mem_write(0x778A5C, I(r.choice([0, 1, 2, 16])))
    u.mem_write(0x785458, I(r.choice([0, 0, 1])))
    u.mem_write(0x78545C, I(r.choice([0, 0, 1])))
    u.mem_write(0x5EF670, I(r.choice([0, 0, 1])))
    u.mem_write(0x7812E0, I(r.choice([0, 1, 2, 3, 4, 5])))
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt))
    u.mem_write(0x6CDFF0, D(rt - r.choice([0.0, 0.0001, 0.002, 0.01, 0.03, 0.5, r.uniform(0, 0.1)])))
    u.mem_write(0x6CE0E0, D(r.uniform(-1, 1)))
    return [struct.unpack('<I', F(r.choice([0.0, 0.001, 0.016, 0.05, r.uniform(0, 0.5)])))[0]]
CASES = [
    dict(orig=0x05CD00, new='Host_FilterTime', args=filtertime, ret='eax', out=[(0x6CE040, 8, 'bytes'), (0x6CDFF0, 8, 'bytes'), (0x6CE0E0, 8, 'bytes')], n=2000),
]
from w5util import patch_printf, PRINTOUT, patch_reglog
TIMES = SCRATCH + 0x100
EDICTS = SCRATCH + 0x1000
def speeds(r, u):
    clear_trace(u)
    t = r.uniform(0, 1000); ts = []
    for i in range(6):
        ts.append(t); t += r.choice([0.0, 1e-5, r.uniform(0, 0.02), r.uniform(0, 0.2)])
    u.mem_write(TIMES, D(*ts))
    cvar(u, 0x377D98, r.choice([0.0, 1.0, 1.0])); cvar(u, 0x3718F0, r.choice([0.0, 1.0]))
    n = r.randrange(0, 20); u.mem_write(0x62B418, I(n)); u.mem_write(0x62B420, I(EDICTS))
    for i in range(n): u.mem_write(EDICTS + 0x318 * i, I(r.choice([0, 1])))
    patch_printf(u); patch_reglog(u, 0x022170, 1)
    return [TIMES]
CASES += [
    dict(orig=0x05CFF0, new='Host_Speeds', args=speeds, orig_regs={'esi': 0}, out=PRINTOUT, n=500),
]
from w18util import stub, stubc, clear_trace, TRACEOUT, fld1
def idle(r, u):
    clear_trace(u)
    u.mem_write(0x5EF7C0, I(r.choice([0, 0, 0, 1]))); u.mem_write(0x7812E0, I(r.choice([0, 0, 0, 1])))
    u.mem_write(0x5EF7A0, I(r.choice([0, 1, 3]))); u.mem_write(0x551D7C, I(r.choice([0, 1, 1])))
    n = r.randrange(0, 6)
    u.mem_write(0x6BA588, I(SCRATCH + 0x200)); u.mem_write(SCRATCH + 0x200, I(r.choice([-1, 0])))
    stub(u, 0x06C7C0, 1, ['s0'], [1] * n + [0]); stubc(u, 0x09C4D0, 'SV_FilterPacket', 2, [], [r.randrange(2) for _ in range(n)] + [0])
    stubc(u, 0x09C590, 'SV_SendBan', 3); stubc(u, 0x0A1B00, 'SV_ConnectionlessPacketIdle', 4)
    return []
SVF = [(0x0A1BD0, 'SV_CheckCmdTimes'), (0x09C680, 'SV_ReadPackets'), (0x0A6470, 'SV_Physics'), (0x096DA0, 'SV_096DA0'),
       (0x0A7C50, 'SV_RequestMissingResourcesFromClients'), (0x0B6F20, 'SV_0B6F20'), (0x09C860, 'SV_CheckTimeouts'),
       (0x0A6FF0, 'SV_0A6FF0'), (0x09E3F0, 'SV_SendClientMessages'), (0x094F00, 'SV_094F00')]
def svframe(r, u):
    clear_trace(u)
    for a in (0x5EF7C0, 0x5EF7C4, 0x551DF0): u.mem_write(a, I(r.choice([0, 1])))
    u.mem_write(0x636CE8, I(r.choice([1, 2]))); u.mem_write(0x7812E0, I(r.choice([0, 1, 5])))
    u.mem_write(0x6CE0E0, D(r.uniform(0, 0.1))); u.mem_write(0x5EF7D0, D(r.uniform(0, 100)))
    rt = r.uniform(0, 1000); u.mem_write(0x6CE040, D(rt)); u.mem_write(0x551F70, D(rt - r.choice([0, 4.99, 5.0, 6, 1e9])))
    for i, (a, nm) in enumerate(SVF): stubc(u, a, nm, 10 + i, ['d:0x5EF7D0', 'm:0x63B004', 'd:0x5EF7D8'])
    stub(u, 0x0AC240, 99, [], [0], fpu='fld1')
    return []
CASES += [
    dict(orig=0x0A1CC0, new='SV_ReadPacketsIdle', args=idle, out=TRACEOUT, n=300),
    dict(orig=0x0A1D20, new='SV_Frame', args=svframe, out=TRACEOUT + [(0x5EF7D0, 16, 'bytes'), (0x551F70, 8, 'bytes'), (0x63B004, 4, 'bytes')], n=300),
]
from w11util import set_msg
from w4util import patch_heap
def idlepkt(r, u):
    clear_trace(u); patch_heap(u)   # Cmd_TokenizeString allocates its argv copies
    s = r.choice([b'getchallenge', b'getchallenge x', b'getchallengex', b'challenge 1 2', b'CHALLENGEabc', b'challeng', b'rcon pw status', b'rcon', b'rconx', b'r', b'', b'info'])
    set_msg(u, b'\xff\xff\xff\xff' + s + r.choice([b'\n', b'\0']), bitreading=False)
    stub(u, 0x099D90, 1); stub(u, 0x09A150, 2); stub(u, 0x09BBC0, 3, ['edi']); stub(u, 0x0AC240, 9, [], [0], fpu='fld1')
    return []
CASES += [dict(orig=0x0A1B00, new='SV_ConnectionlessPacketIdle', args=idlepkt, out=TRACEOUT + [(0x748404, 4, 'bytes'), (0x4253E8, 4, 'bytes')], n=300)]
