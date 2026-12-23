import struct
from difftest import SCRATCH
from w11util import *
from w5util import patch_printf, PRINTOUT
I = lambda *v: struct.pack('<%di' % len(v), *v)
NODES = SCRATCH + 0x1000
def rbytes(r, n): return bytes(r.randrange(256) for _ in range(n))
def adr(r):
    t = r.choice([1, 3, 3, 3, 2, 0])
    return I(t) + bytes(r.choice([10, 20, 30]) for _ in range(4)) + rbytes(r, 12)
def masters(r, u, n=None):
    """the master server list (551D80): n nodes; net_from equal to one of them or not"""
    n = r.randrange(0, 5) if n is None else n
    adrs = [adr(r) for _ in range(n)]
    for i in range(n):
        u.mem_write(NODES + 0x40 * i, rbytes(r, 0x18) + adrs[i] + I(NODES + 0x40 * (i + 1) if i + 1 < n else 0))
    u.mem_write(0x551D80, I(NODES if n else 0))
    u.mem_write(0x6BA5E0, r.choice(adrs) if adrs and r.random() < 0.7 else adr(r))
def text(r):
    return bytes(r.choice(b'ab\r\n\r\n x') for _ in range(r.randrange(0, 40)))
def motd(r, u):
    masters(r, u)
    data = b''.join(text(r) + b'\0' for _ in range(r.randrange(0, 5)))
    if r.random() < 0.7: data += b'\0'
    set_msg(u, data, bitreading=False)
    patch_printf(u)
    return []
CASES = [
    dict(orig=0x026AB0, new='CL_ParseMOTD', args=motd, out=PRINTOUT + [(0x748404, 8, 'bytes'), (0x748524, 4, 'bytes')], n=300),
]
def svlist(r, u):
    masters(r, u, 1)
    data = bytes([r.randrange(256)])
    for _ in range(r.randrange(0, 5)):
        data += ('%d.%d.%d.%d:%d' % (r.randrange(256), 1, 2, 3, r.randrange(65536))).encode() * r.choice([1, 1, 20]) + b'\0'
        data += str(r.randrange(-5, 1000)).encode() + b'\0' + str(r.randrange(100)).encode() + b'\0'
    data += r.choice([b'end-of-list\0', b'MORE-in-list\0', b'more-in-list\0', b'', b'x\0', b'\0'])
    set_msg(u, data[:r.choice([len(data), len(data), r.randrange(len(data) + 1)])], bitreading=False)
    patch_printf(u); clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    return []
CASES += [
    dict(orig=0x026BF0, new='CL_ParseServerList', args=svlist, out=PRINTOUT + LOGOUT + [(0x748404, 8, 'bytes'), (0x748524, 4, 'bytes')], n=300),
]
def userlist(r, u):
    masters(r, u, 1)
    data = bytes([r.randrange(256)]) + I(r.choice([0, r.randrange(1 << 31)]), r.choice([0, r.randrange(1 << 31)]))
    data += bytes(r.randrange(256) for _ in range(r.choice([0, 6, 12, 30, r.randrange(40)])))
    set_msg(u, data[:r.choice([len(data), len(data), r.randrange(len(data) + 1)])], bitreading=False)
    u.mem_write(0x371CE4, I(r.randrange(100)))
    patch_printf(u); clear_log(u); stub(u, 0x06CC70, 'w15_sendpacket')
    return []
CASES += [
    dict(orig=0x026EB0, new='CL_ParseUserList', args=userlist, out=PRINTOUT + LOGOUT + [(0x748404, 8, 'bytes'), (0x748524, 4, 'bytes'), (0x371CE4, 4, 'bytes')], n=300),
]
