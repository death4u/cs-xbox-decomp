"""w26: host_cmd.c (Host_InitCommands and the command handlers)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, f2i, cstr, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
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
    s = Strs(u); st = W8Stubs(u); st.add(0x03CB30, ['ebx']); printf_stub(st, u, 0x05C460, also=[sym('SV_BroadcastPrintf')])
    st.add(fake(0), ['s0'])
    client(r, u); edict(r, u)
    wr(u, 0x3791EC, 'I', s.add('names:') - 0x40); wr(u, ED + 0x250, 'i', 0x40 + 6 * r.choice([0, 0, 1]))
    wr(u, ED + 0x1E0, 'f', r.choice([0.0, -1.0, 1.0, 100.0, -0.0]))
    wr(u, 0x5EF1E4, 'I', fake(0)); wr(u, 0x5EF7D0, 'd', r.uniform(0, 1000)); wr(u, 0x63B000, 'f', -1.0)
    wr(u, 0x748648, 'i', r.choice([0, 1, 0, 0])); wr(u, 0x377E30, 'f', r.choice([0.0, 1.0, 1.0]))
    wr(u, 0x5EF7C4, 'i', r.choice([0, 1])); u.mem_write(0x778A34, r.choice([b'\0', b'de_dust']))
    wr(u, 0x62C3E4, 'IHHIii', 0, 0, 0, RD, 0x100, r.choice([0, 7])); u.mem_write(RD, b'\0' * 0x100)
    return []
PAUSE = CLOUT + [(0x5EF7C4, 4, 'bytes'), (0x63B000, 4, 'bytes'), (0x62C3E4, 0x14, 'bytes'), (RD, 0x100, 'bytes'), logout(8), PBUF_OUT]
for a, n in ((0x063B20, 'Host_Kill_f'), (0x063B80, 'Host_TogglePause_f'), (0x063C30, 'Host_Pause_f'), (0x063CA0, 'Host_Unpause_f')):
    CASES.append(dict(orig=a, new=n, args=_pause, out=PAUSE, n=80))
# ---- the viewthing commands
EDS = SCRATCH + 0x50000
MODEL = SCRATCH + 0x58000
HDR = SCRATCH + 0x59000
def _view(r, u):
    s = Strs(u); st = W8Stubs(u)
    n = r.choice([0, 1, 3, 5]); base = s.add('worldspawn\0viewthing\0viewthingx\0view')
    wr(u, 0x3791EC, 'I', base)
    u.mem_write(EDS, b'\0' * 0x318 * 6)
    for i in range(6):
        wr(u, EDS + 0x318 * i + 0x80, 'i', r.choice([0, 0, 11, 21, 32]) if i else 0)
        wr(u, EDS + 0x318 * i + 0x134, 'i', r.randrange(0, 4))
        wr(u, EDS + 0x318 * i + 0x1B0, 'f', r.choice([0.0, 1.0, 2.5, -0.5, 7.0, 3.0, r.uniform(-3, 9)]))
    wr(u, 0x62B418, 'i', n); wr(u, 0x62B420, 'I', EDS)
    u.mem_write(MODEL, b'\0' * 0x200); wr(u, MODEL + 0x48, 'i', r.choice([1, 4, 8])); wr(u, MODEL + 0x184, 'I', r.choice([0, HDR]))
    u.mem_write(HDR, bytes(r.randrange(32, 127) if (k % 40) < 30 else 0 for k in range(0x200)))
    for i in range(4): wr(u, 0x772228 + 4 * i, 'I', 0x5555)
    argv = OUT + 0x100; words = ['viewmodel', r.choice(['models/x.mdl', '3', '0', '-2', '100'])][:r.choice([1, 2, 2])]
    for i, w in enumerate(words): wr(u, argv + 4 * i, 'I', s.add(w))
    u.mem_write(0x4251A8, struct.pack('<%dI' % len(words), *[struct.unpack('<I', u.mem_read(argv + 4 * i, 4))[0] for i in range(len(words))]))
    wr(u, 0x4253E8, 'i', len(words))
    hit = r.choice([0, MODEL, MODEL])
    printf_stub(st, u, 0x040790); st.add(0x0AC090, ['s0$'])
    st.add(0x048E40, ['eax$', 's0'], eax=hit).add(0x048F30, ['eax', 's0', 's1'], fn=lambda uc, rg, esp: rg['eax'])
    st.add(0x02C200, ['edi'], eax=MODEL).add(0x0C9080, ['s0'], fn=lambda uc, rg, esp: struct.unpack('<I', uc.mem_read(MODEL + 0x184, 4))[0] if r.random() < 0.5 else 0)
    wr(u, 0x378AC4, 'i', r.choice([0, 1, 5]))
    return []
VIEW = [(EDS, 0x318 * 6, 'bytes'), (0x772228, 16, 'bytes'), (0x378AC4, 4, 'bytes'), logout(8), PBUF_OUT]
CASES.append(dict(orig=0x0641C0, new='FindViewthing', args=_view, ret='eax', out=VIEW, n=60))
for a, n in ((0x064230, 'Host_Viewmodel_f'), (0x064300, 'Host_Viewframe_f'), (0x0643E0, 'Host_Viewnext_f'), (0x064450, 'Host_Viewprev_f'), (0x0644B0, 'Host_Interp_f')):
    CASES.append(dict(orig=a, new=n, args=_view, out=VIEW, n=150))
def _pfn(r, u):
    _view(r, u); return [r.choice([0, MODEL, MODEL]), r.randrange(0, 5)]
CASES.append(dict(orig=0x064380, new='PrintFrameName', args=_pfn, orig_regs={'edi': 0, 'ebx': 1}, out=VIEW, n=60))
# ---- demo loop, voice, misc
def argv(r, u, s, words):
    a = [s.add(w) for w in words]
    u.mem_write(0x4251A8, struct.pack('<%dI' % len(a), *a)); wr(u, 0x4253E8, 'i', len(a))
DEMOS = [(0x785250, 4 + 16 * 32, 'bytes'), (0x6CE278, 4, 'bytes'), logout(12), PBUF_OUT]
def _demos(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    st.add(0x055CB0, []).add(0x03B9D0, ['eax$']).add(0x028F20, []).add(0x05C9D0, ['s0']).add(0x020C70, [])
    u.mem_write(0x785254, bytes(r.choice([0, 0x41, 0x62]) for _ in range(16 * 32)))
    for i in range(32):
        if r.random() < 0.5: u.mem_write(0x785254 + 16 * i, b'demo%d\0' % i)
    wr(u, 0x785250, 'i', r.choice([-1, 0, 1, 5, 31, 32]))
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 1, 5])); wr(u, 0x5EF7C0, 'i', r.choice([0, 0, 1])); wr(u, 0x785458, 'i', r.choice([0, 0, 1]))
    wr(u, 0x6CE278, 'i', 7)
    words = ['startdemos'] + [r.choice(['a', 'demo1', 'x' * 14, 'y' * 15, 'z' * 16, 'w' * 40, '']) for _ in range(r.choice([0, 1, 3, 31, 32, 33, 40]))]
    argv(r, u, s, words)
    return []
for a, n in ((0x0644E0, 'Host_NextDemo'), (0x0645A0, 'Host_Startdemos_f'), (0x0646C0, 'Host_Demos_f'), (0x064700, 'Host_Stopdemo_f')):
    CASES.append(dict(orig=a, new=n, args=_demos, out=DEMOS, n=200))
def _voice(r, u):
    st = W8Stubs(u); st.add(0x102250, ['s0$', 's1$', 'eax$']).add(0x102350, []).add(0x05D120, ['s0'])
    wr(u, 0x7812E0, 'i', r.choice([0, 4, 5, 5])); wr(u, 0x377E5C, 'f', r.choice([0.0, 0.5, 1.0, -1.0, 2.0])); wr(u, 0x377E70, 'f', r.choice([0.0, 0.9, 1.0]))
    wr(u, 0x5526F0, 'i', r.choice([0, 1, 1])); u.mem_write(0x5526B8, bytes([r.choice([0, 0, 1])]))
    return []
CASES.append(dict(orig=0x0649D0, new='Host_VoiceRecordStart_f', args=_voice, out=[logout(4)], n=60))
CASES.append(dict(orig=0x064A20, new='Host_VoiceRecordStop_f', args=_voice, out=[logout(4)], n=60))
def _cert(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); st.add(fake(1), [], eax=r.choice([0, 1])); wr(u, 0x5EF15C, 'I', fake(1))
    return []
CASES.append(dict(orig=0x064B90, new='Host_GetCertificate_f', args=_cert, out=[PBUF_OUT, logout(4)], n=10))
def _rend(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.add(0x22E14B, ['s0$', 's1$'], fn=lambda uc, rg, esp: r.choice([0, 1]))
    st.add(fake(2), ['s0*4']); wr(u, 0x37855C, 'I', fake(2)); st.add(fake(3), []); wr(u, 0x378558, 'I', fake(3))
    wr(u, 0x7812E0, 'i', r.choice([0, 1, 1]))
    argv(r, u, s, ['x', 'gl', 'windowed', 'w', 'z'][:r.randrange(1, 6)])
    return []
CASES.append(dict(orig=0x064BD0, new='Host_SetRenderer_f', args=_rend, out=[logout(0x20)], n=80))
CASES.append(dict(orig=0x064D00, new='Host_SetVideoMode_f', args=_rend, out=[logout(0x20)], n=80))
def _fade(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    nums = ['0', '50', '100', '101', '-5', '255', '256', '1000', 'x', '-300']
    argv(r, u, s, ['soundfade'] + [r.choice(nums) for _ in range(r.choice([0, 1, 2, 2, 3, 4, 4, 5]))])
    u.mem_write(0x785630, b'\x77' * 0x20); wr(u, 0x6CE040, 'd', r.uniform(0, 1e4))
    return []
CASES.append(dict(orig=0x0647F0, new='Host_SoundFade_f', args=_fade, out=[(0x785630, 0x20, 'bytes'), PBUF_OUT], n=200))
def _shut(r, u):
    st = W8Stubs(u); st.add(0x028F20, []).add(0x06D380, ['edi'])
    st.add(0x05C9D0, ['s0'], fn=lambda uc, rg, esp: uc.mem_write(0x7812E0, struct.pack('<i', r.choice([0, 1]))))
    wr(u, 0x7812E0, 'i', r.choice([0, 1])); wr(u, 0x5EF7C0, 'i', r.choice([0, 1]))
    return []
CASES.append(dict(orig=0x064980, new='Host_ShutdownServer_f', args=_shut, out=[logout(4)], n=40))
def _ver(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790); st.own(0x01BDE0, [], 'build_number', eax=r.randrange(5000))
    u.mem_write(0x7481C0, b'1.1.2.5/2.0.0.0\0')
    return []
CASES.append(dict(orig=0x063500, new='Host_Version_f', args=_ver, out=[PBUF_OUT], n=5))
BIG = SCRATCH + 0x100000
FS = OUT + 0x3000
def fakefs(r, u, st, data, fh):
    vt = FS + 0x10; wr(u, FS, 'I', vt)
    for k in range(0x34): wr(u, vt + 4 * k, 'I', fake(16 + k))
    def rd(uc, rg, esp):
        p, n = struct.unpack('<II', uc.mem_read(esp + 4, 8)); uc.mem_write(p, data[:n]); return min(n, len(data))
    st.add(fake(16 + 0x2C // 4), ['ecx', 's0$', 's1$', 's2'], retn=12, eax=fh).add(fake(16 + 0x30 // 4), ['ecx', 's0'], retn=4)
    st.add(fake(16 + 0x3C // 4), ['ecx', 's0'], retn=4, eax=len(data))
    st.add(fake(16 + 0x54 // 4), ['ecx', 's1', 's2'], retn=12, fn=rd)
    wr(u, 0x438C28, 'I', FS)
def heap(st, u, size=0x10000):
    u.mem_write(BIG, b'\xAB' * size); p = [BIG]
    def m(uc, rg, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]; a = p[0]; p[0] = (a + n + 15) & ~15; return a
    st.add(0x22D86A, ['s0'], fn=m).add(0x22C609, ['s0'])
def _motd(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); heap(st, u)
    data = r.choice([b'', b'hello', b'line1\nline2\n', b'\n\n\nx', b'a\nb\nc' * 20]).replace(b'\0', b'')
    fakefs(r, u, st, data, r.choice([0, 0x4444, 0x4444]))
    wr(u, 0x379808 + 4, 'I', s.add('motd.txt'))
    return []
CASES.append(dict(orig=0x05E1E0, new='Host_Motd_f', args=_motd, out=[PBUF_OUT, logout(12), (BIG, 0x400, 'bytes')], n=60))
def fakefs_w(r, u, st, fh):
    vt = FS + 0x10; wr(u, FS, 'I', vt)
    for k in range(0x34): wr(u, vt + 4 * k, 'I', fake(16 + k))
    st.add(fake(16 + 0x2C // 4), ['ecx', 's0$', 's1$', 's2'], retn=12, eax=fh).add(fake(16 + 0x30 // 4), ['ecx', 's0'], retn=4)
    st.add(fake(16 + 0x58 // 4), ['ecx', 's0$', 's1', 's2'], retn=12)
    wr(u, 0x438C28, 'I', FS)
def _motdw(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    fakefs_w(r, u, st, r.choice([0, 0x4444, 0x4444]))
    wr(u, 0x379808 + 4, 'I', s.add('motd.txt'))
    t = ''.join(r.choice(['ab', '\\n', '\\', 'n', ' ', '\\\\n']) for _ in range(r.choice([0, 3, 20, 600])))
    wr(u, 0x5518E0, 'I', s.add(t))
    return []
CASES.append(dict(orig=0x05E2D0, new='Host_Motd_Write_f', args=_motdw, out=[PBUF_OUT, logout(12)], n=80))
CLS = SCRATCH + 0x100000
NAMES = ['Player', 'player', 'Bob', 'x' * 31, '']
def clients(r, u, n):
    u.mem_write(CLS, b'\0' * (0x5010 * n + 16))
    for i in range(n):
        c = CLS + 0x5010 * i
        wr(u, c, 'iii', r.choice([0, 1, 1]), r.choice([0, 1, 1]), 1); wr(u, c + 0x2548, 'i', r.choice([0, 0, 1]))
        u.mem_write(c + 0x4D10, r.choice(NAMES).encode() + b'\0')
    wr(u, 0x636CE4, 'I', CLS); wr(u, 0x636CE8, 'i', n)
def _ping(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x05C3E0, also=[sym('SV_ClientPrintf')]); st.add(0x03CB30, ['ebx'])
    st.add(0x09C900, ['s0'], fn=lambda uc, rg, esp: r.randrange(0, 999))
    clients(r, u, r.choice([0, 1, 4])); wr(u, 0x748648, 'i', r.choice([0, 0, 1]))
    return []
CASES.append(dict(orig=0x05F4B0, new='Host_Ping_f', args=_ping, out=[PBUF_OUT, logout(8)], n=40))
def _tell(r, u):
    s = Strs(u); st = W8Stubs(u); st.add(0x03CB30, ['ebx'])
    n = r.choice([1, 4]); clients(r, u, n); wr(u, 0x6CDFEC, 'I', CLS + 0x5010 * r.randrange(n)); wr(u, 0x748648, 'i', r.choice([0, 0, 0, 1]))
    target = r.choice(NAMES + ['nobody'])
    args = r.choice(['hello there', '"quoted text"', target + ' hi ' + target, 'z' * 80, '"' + 'q' * 70 + '"'])
    argv(r, u, s, ['tell', target] + args.split()[:r.choice([0, 1, 5])])
    a = OUT + 0x800; u.mem_write(a, args.encode() + b'\0'); wr(u, 0x5518E0, 'I', r.choice([a, a, 0]))
    return []
CASES.append(dict(orig=0x0639A0, new='Host_Tell_f', args=_tell, out=[(OUT + 0x800, 0x80, 'bytes'), (0x6CDFEC, 4, 'bytes'), logout(4)], n=200))
# ---- broadcast / stufftext / kick by userid
CLB = SCRATCH + 0x100000
def bclients(r, u, n):
    u.mem_write(CLB, b'\0' * (0x5010 * n + 16))
    for i in range(n):
        c = CLB + 0x5010 * i; buf = SCRATCH + 0x70000 + 0x400 * i
        wr(u, c, 'ii', r.choice([0, 1, 1]), r.choice([0, 1])); wr(u, c + 0x2548, 'i', r.choice([0, 0, 1])); wr(u, c + 0x4BA4, 'i', r.randrange(1, 4))
        wr(u, c + 0x7C, 'IHHIii', 0, 0, 0, buf, 0x400, r.choice([0, 9])); u.mem_write(buf, b'\0' * 0x400)
    wr(u, 0x636CE4, 'I', CLB); wr(u, 0x636CE8, 'i', n)
BOUT = [(SCRATCH + 0x70000, 0x400 * 4, 'bytes'), (CLB, 0x5010 * 4, 'bytes')]
def _bcast(r, u):
    s = Strs(u); bclients(r, u, r.choice([0, 1, 4]))
    return [s.add(r.choice(['%s paused the game\n', 'x' * 700 + '%s', ''])), s.add(r.choice(['Bob', 'y' * 200]))]
CASES.append(dict(orig=0x05C460, new='SV_BroadcastPrintf', args=_bcast, out=BOUT, n=60))
def _stuff(r, u):
    s = Strs(u); client(r, u)
    return [s.add(r.choice(['cmd %s\n', 'reconnect\n'])), s.add('abc')]
CASES.append(dict(orig=0x05C540, new='Host_ClientCommands', args=_stuff, out=CLOUT, n=40))
def _kick(r, u):
    st = W8Stubs(u); st.add(0x05C600, ['s0', 's1', 's2$']); bclients(r, u, r.choice([0, 1, 4]))
    return [r.randrange(0, 4)]
CASES.append(dict(orig=0x05C5C0, new='SV_KickUserID', args=_kick, orig_regs={'ebx': 0}, out=[logout(8)], n=60))
