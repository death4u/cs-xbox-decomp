"""w26: host_cmd.c (Host_InitCommands and the command handlers)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, cstr, sym
from w8util import W8Stubs
from w14util import Strs
OUT = SCRATCH + 0x20000
CASES = []
def _initcmds(r, u):
    st = W8Stubs(u); st.add(0x03C760, ['s0$', 's1']).add(0x0422A0, ['s0'])
    return []
CASES.append(dict(orig=0x064D80, new='Host_InitCommands', args=_initcmds, out=[logout(0x80)], n=2))
# ---- server-side state: host_client / sv_player in scratch
CL = SCRATCH + 0x40000          # client_t (0x5010)
ED = SCRATCH + 0x48000          # edict_t (0x318)
MSGBUF = SCRATCH + 0x49000
def client(r, u, fake_=None):
    u.mem_write(CL, b'\0' * 0x5010)
    wr(u, CL + 0x2548, 'i', r.choice([0, 0, 0, 1]) if fake_ is None else fake_)
    wr(u, CL + 0x7C, 'IHHIii', 0, 0, 0, MSGBUF, 0x400, r.choice([0, 0, 5]))   # buffername, flags, (pad), data, maxsize, cursize
    u.mem_write(MSGBUF, b'\0' * 0x400)
    wr(u, 0x6CDFEC, 'I', CL)
def edict(r, u):
    u.mem_write(ED, bytes(r.randrange(256) for _ in range(0x318)))
    for o in range(0x88, 0xA0, 4): wr(u, ED + o, 'f', r.uniform(-4000, 4000))
    for o in range(0xF4, 0x100, 4): wr(u, ED + o, 'f', r.uniform(-180, 180))
    wr(u, ED + 0x188, 'i', r.choice([3, 5, 8, 8, 0]))
    wr(u, 0x5EF7A4, 'I', ED)
CLOUT = [(CL + 0x7C, 0x14, 'bytes'), (MSGBUF, 0x400, 'bytes')]
def _printf(r, u):
    s = Strs(u); client(r, u)
    fmt = r.choice(['godmode ON\n', '%s is %d\n', '%s', 'x' * 30 + '%s'])
    return [s.add(fmt), s.add(r.choice(['abc', 'y' * 900, ''])), r.randrange(-1000, 1000)]
CASES.append(dict(orig=0x05C3E0, new='SV_ClientPrintf', args=_printf, out=CLOUT, n=100))
def _quit(r, u):
    st = W8Stubs(u); st.add(0x028F20, []).add(0x05C9D0, ['s0'])
    wr(u, 0x4253E8, 'i', r.choice([1, 1, 2])); wr(u, 0x7812E0, 'i', r.choice([0, 1, 5]))
    wr(u, 0x5EF7A0, 'i', 7); wr(u, 0x551F98, 'i', 7)
    return []
GI = [(0x5EF7A0, 4, 'bytes'), (0x551F98, 4, 'bytes')]
CASES.append(dict(orig=0x05E740, new='Host_Quit_f', args=_quit, out=GI + [logout(4)], n=30))
CASES.append(dict(orig=0x05E7A0, new='Host_Quit_Restart_f', args=_quit, out=GI, n=3))
def _cheat(r, u):
    st = W8Stubs(u); st.add(0x03CB30, ['ebx']).add(0x0B7E10, ['eax'], fn=lambda uc, rg, esp: 1 if r.random() < 0.9 else 0)
    client(r, u); edict(r, u)
    wr(u, 0x748648, 'i', r.choice([0, 1, 0])); wr(u, 0x63B014, 'f', r.choice([0.0, 0.0, 1.0, -0.0]))
    wr(u, 0x638198, 'i', r.choice([0, 1, 1])); wr(u, 0x551D9C, 'i', 7)
    return []
CHEAT = CLOUT + [(ED, 0x318, 'bytes'), (0x551D9C, 4, 'bytes'), logout(0x40)]
for a, n in ((0x05F120, 'Host_God_f'), (0x05F190, 'Host_Notarget_f'), (0x05F440, 'Host_Fly_f')):
    CASES.append(dict(orig=a, new=n, args=_cheat, out=CHEAT, n=60))
def _noclip2(r, u):
    st = W8Stubs(u); st.add(0x03CB30, ['ebx'])
    st.add(0x0B7E10, ['eax'], fn=lambda uc, rg, esp: 1 if r.random() < 0.97 else 0)
    def av(uc, rg, esp):
        for k in range(1, 4):
            p = struct.unpack('<I', uc.mem_read(esp + 4 + 4 * k, 4))[0]
            uc.mem_write(p, struct.pack('<fff', r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-1, 1)))
    st.add(0x067330, ['s0', 's1', 's2', 's3'], fn=av)
    client(r, u); edict(r, u)
    wr(u, 0x748648, 'i', r.choice([0, 1, 0, 0])); wr(u, 0x63B014, 'f', r.choice([0.0, 0.0, 0.0, 1.0]))
    wr(u, 0x638198, 'i', r.choice([0, 1, 1, 1])); wr(u, 0x551D9C, 'i', 7)
    return []
CASES.append(dict(orig=0x05F280, new='Host_Noclip_f', args=_noclip2, out=CLOUT + [(ED, 0x318, 'bytes'), (0x551D9C, 4, 'bytes')], n=200))
def _passable(r, u):
    st = W8Stubs(u); st.add(0x0B7E10, ['eax'], fn=lambda uc, rg, esp: 1 if r.random() < 0.95 else 0)
    edict(r, u); d = OUT + 0x10; wr(u, d, 'fff', r.uniform(-1, 1), r.uniform(-1, 1), r.uniform(-1, 1))
    return [ED, d, f2i(r.choice([1.0, -1.0, 0.5]))]
CASES.append(dict(orig=0x05F200, new='FindPassableSpace', args=_passable, orig_regs={'esi': 0, 'edi': 1}, ret='eax', out=[(ED, 0x318, 'bytes'), logout(0x60)], n=100))
# ---- kill / pause
RD = SCRATCH + 0x4A000
def _pause(r, u):
    s = Strs(u); st = W8Stubs(u); st.add(0x03CB30, ['ebx']).add(0x05C460, ['s0$', 's1$'])
    st.add(fake(0), ['s0'])
    client(r, u); edict(r, u)
    wr(u, 0x3791EC, 'I', s.add('names:') - 0x40); wr(u, ED + 0x250, 'i', 0x40 + 6 * r.choice([0, 0, 1]))
    wr(u, ED + 0x1E0, 'f', r.choice([0.0, -1.0, 1.0, 100.0, -0.0]))
    wr(u, 0x5EF1E4, 'I', fake(0)); wr(u, 0x5EF7D0, 'd', r.uniform(0, 1000)); wr(u, 0x63B000, 'f', -1.0)
    wr(u, 0x748648, 'i', r.choice([0, 1, 0, 0])); wr(u, 0x377E30 + 12, 'f', r.choice([0.0, 1.0, 1.0]))
    wr(u, 0x5EF7C4, 'i', r.choice([0, 1])); u.mem_write(0x778A34, r.choice([b'\0', b'de_dust']))
    wr(u, 0x62C3E4, 'IHHIii', 0, 0, 0, RD, 0x100, r.choice([0, 7])); u.mem_write(RD, b'\0' * 0x100)
    return []
PAUSE = CLOUT + [(0x5EF7C4, 4, 'bytes'), (0x63B000, 4, 'bytes'), (0x62C3E4, 0x14, 'bytes'), (RD, 0x100, 'bytes'), logout(8)]
for a, n in ((0x063B20, 'Host_Kill_f'), (0x063B80, 'Host_TogglePause_f'), (0x063C30, 'Host_Pause_f'), (0x063CA0, 'Host_Unpause_f')):
    CASES.append(dict(orig=a, new=n, args=_pause, out=PAUSE, n=80))
