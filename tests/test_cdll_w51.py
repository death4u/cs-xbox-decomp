"""w51: the engine's cl_enginefunc_t entries (01BE90-01D340)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, sym, f2i
from w8util import W8Stubs
from w5util import patch_printf, PRINTOUT
S = SCRATCH + 0x10000           # strings
OUT = SCRATCH + 0x20000
HEAP = SCRATCH + 0x40000
LOGO = [logout(12)] + PRINTOUT
def strs(u, *ss):
    a = S; r = []
    for s in ss:
        if isinstance(s, str): s = s.encode()
        u.mem_write(a, s + b'\0'); r.append(a); a += (len(s) + 4) & ~3
    return r
def hook(r, u, *addrs, zero=False):
    patch_printf(u)
    for a in addrs: wr(u, a, 'I', r.choice([0x1141E0, sym('w5_hook0_log' if zero else 'w5_hook_log')]))
def heap(st, u):
    wr(u, HEAP, 'I', HEAP + 0x10)
    def m(uc, regs, esp):
        n = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        p = struct.unpack('<I', uc.mem_read(HEAP, 4))[0]
        uc.mem_write(HEAP, struct.pack('<I', p + ((n + 15) & ~15))); return p
    st.add(0x22D86A, ['s0'], fn=m)
CASES = []
def _scrinfo(r, u):
    hook(r, u, 0x3784F0); st = W8Stubs(u); st.add(0x046A00, ['edx'], eax=r.randrange(5, 30))
    u.mem_write(OUT, bytes(r.randrange(256) for _ in range(0x220)))
    wr(u, OUT, 'I', r.choice([0x214, 0x214, 0x213, 0]))
    wr(u, 0x6CE2BC, 'ii', r.randrange(2000), r.randrange(2000))
    return [r.choice([OUT, OUT, OUT, 0])]
CASES.append(dict(orig=0x01BE90, new='pfnGetScreenInfo', args=_scrinfo, ret='eax', out=[(OUT, 0x220, 'bytes')] + LOGO, n=40))
def _regvar(r, u):
    hook(r, u, 0x3784F8); st = W8Stubs(u); heap(st, u)
    st.add(0x0C8690, ['ecx', 's0$', 's1', 's2']).add(0x0422A0, ['s0*20'])
    wr(u, 0x552318, 'I', r.randrange(100))
    return strs(u, 'hud_x', '1.5') + [r.randrange(1 << 16)]
CASES.append(dict(orig=0x01BEF0, new='pfnRegisterVariable', args=_regvar, ret='eax', out=[(0x552318, 4, 'bytes'), (HEAP, 0x40, 'bytes')] + LOGO, n=20))
def _cvar(hk):
    def f(r, u):
        hook(r, u, hk); st = W8Stubs(u)
        wr(u, OUT, 'IIIfI', 0, S + 0x100, 0, r.uniform(-100, 100), 0)
        st.add(0x041F20, ['s0$'], eax=r.choice([0, OUT]))
        return strs(u, 'cl_x')
    return f
CASES.append(dict(orig=0x01BF70, new='pfnGetCvarFloat', args=_cvar(0x3784FC), ret='st0', out=LOGO, n=20))
CASES.append(dict(orig=0x01BFA0, new='pfnGetCvarString', args=_cvar(0x378500), ret='eax', out=LOGO, n=20))
def _addcmd(r, u):
    hook(r, u, 0x378504); st = W8Stubs(u); st.add(0x03C8C0, ['edi$', 's0', 's1'])
    return strs(u, '+attack') + [r.randrange(1 << 30)]
CASES.append(dict(orig=0x01BFD0, new='pfnAddCommand', args=_addcmd, ret='eax', out=LOGO, n=10))
def _srvcmd(hk):
    def f(r, u):
        hook(r, u, hk); st = W8Stubs(u)
        st.add(0x03C620, ['eax$']).add(0x03CB30, ['ebx'], eax=r.randrange(2))
        return strs(u, r.choice(['say hi', 'x' * 3000, '']))
    return f
CASES.append(dict(orig=0x01C000, new='pfnServerCmd', args=_srvcmd(0x37850C), ret='eax', out=LOGO, n=20))
CASES.append(dict(orig=0x01C070, new='pfnServerCmdUnreliable', args=_srvcmd(0x378644), ret='eax', out=LOGO, n=20))
def _clcmd(r, u):
    hook(r, u, 0x378510); st = W8Stubs(u); st.add(0x03B970, ['edi$'])
    return [r.choice([0, strs(u, 'echo hi')[0]])]
CASES.append(dict(orig=0x01C0E0, new='pfnClientCmd', args=_clcmd, ret='eax', out=LOGO, n=20))
def _hookmsg(r, u):
    hook(r, u, 0x378508); st = W8Stubs(u); st.add(0x02C690, ['s0$', 's1'], eax=r.choice([0, 1, 7]))
    return strs(u, 'Health') + [r.randrange(1 << 30)]
CASES.append(dict(orig=0x01C120, new='pfnHookUserMsg', args=_hookmsg, ret='eax', out=LOGO, n=20))
PL = 0x7791F0
def players(r, u):
    n = r.randrange(0, 33); wr(u, 0x778A5C, 'i', n)
    for i in range(32):
        b = bytearray(r.randrange(256) for _ in range(0x24C))
        b[0:4] = struct.pack('<i', r.randrange(10))
        if r.random() < 0.3: b[0x104] = 0
        u.mem_write(PL + 0x24C * i, bytes(b))
    wr(u, 0x771224, 'i', r.randrange(-1, 33))
    return n
def _findpl(r, u):
    players(r, u); return [r.randrange(12)]
CASES.append(dict(orig=0x01C150, new='CL_FindPlayerByUserID', args=_findpl, orig_regs={'esi': 0}, ret='eax', n=100))
def _plinfo(r, u):
    hook(r, u, 0x378514); n = players(r, u)
    u.mem_write(OUT, bytes(r.randrange(256) for _ in range(0x20)))
    return [r.randrange(-1, n + 2), OUT]
CASES.append(dict(orig=0x01C180, new='pfnGetPlayerInfo', args=_plinfo, out=[(OUT, 0x20, 'bytes')] + LOGO, n=100))
def snd(r, u):
    st = W8Stubs(u)
    st.add(0x100CF0, ['s0$', 's1'], eax=r.choice([0, fake(3)]))
    st.add(0x100F10, ['s0', 's1', 's2', 'ecx', 's3', 's4', 's5', 's6'])
    wr(u, 0x5526B4, 'i', r.choice([0, 1, 1])); wr(u, 0x37B100, 'f', r.choice([0.0, 0.0, 1.0, -0.0]))
    wr(u, 0x778A64, 'i', r.randrange(32))
    return st
def vol(r): return f2i(r.choice([0.0, -0.5, 0.3, 1.0, 1.5, r.uniform(-1, 2), float('nan')]))
def _sndname(ext):
    def f(r, u):
        hook(r, u, 0x378518); snd(r, u)
        return strs(u, 'weapons/ak47-1.wav') + [vol(r)] + ([r.randrange(3)] if ext else [])
    return f
CASES.append(dict(orig=0x01C2A0, new='pfnPlaySoundByNameEx', args=_sndname(1), out=LOGO, n=60))
CASES.append(dict(orig=0x01C3E0, new='pfnPlaySoundByName', args=_sndname(0), out=LOGO, n=30))
def _sndidx(ext):
    def f(r, u):
        hook(r, u, 0x37851C); snd(r, u)
        u.mem_write(0x772A2C, bytes(r.randrange(256) for _ in range(0x804)))
        return [r.choice([-1, 0, 5, 0x200, 0x201, r.randrange(0x200)]), vol(r)] + ([r.randrange(3)] if ext else [])
    return f
CASES.append(dict(orig=0x01C350, new='pfnPlaySoundByIndexEx', args=_sndidx(1), out=LOGO, n=60))
CASES.append(dict(orig=0x01C400, new='pfnPlaySoundByIndex', args=_sndidx(0), out=LOGO, n=30))
def _sndloc(r, u):
    hook(r, u, 0x3785BC); st = W8Stubs(u)
    st.add(0x100F10, ['s0', 's1', 's2$', 's2+64*8', 'ecx', 's3', 's4', 's5', 's6'])
    wr(u, 0x778A64, 'i', r.randrange(32))
    return strs(u, r.choice(['a.wav', 'player/pl_step1.wav'])) + [vol(r), OUT]
CASES.append(dict(orig=0x01C420, new='pfnPlaySoundByNameAtLocation', args=_sndloc, out=LOGO, n=40))
def _strlen(r, u):
    hook(r, u, 0x378534); st = W8Stubs(u)
    st.add(0x0BB6A0, ['ebx$'], eax=fake(4)).add(0x0BC900, [])
    wr(u, OUT + 0x100, 'I', fake(6))
    st.add(0x0BCD60, ['ecx', 'eax*4'], eax=OUT + 0x100)
    w, h = r.uniform(0, 500), r.uniform(0, 40)
    def ext(uc, rg, esp):
        a, b = struct.unpack('<II', uc.mem_read(esp + 8, 8)); uc.mem_write(a, struct.pack('<f', w)); uc.mem_write(b, struct.pack('<f', h)); return 1
    st.add(0x0B96A0, ['s0', 'eax', 's3'], retn=0x10, fn=ext)
    u.mem_write(0x552049, bytes([r.choice([0, 1])]))
    return strs(u, '#Cstrike_x') + [OUT, OUT + 4]
CASES.append(dict(orig=0x01C4D0, new='pfnDrawConsoleStringLen', args=_strlen, out=[(OUT, 8, 'bytes')] + LOGO, n=30))
def _conprint(r, u):
    hook(r, u, 0x378538); st = W8Stubs(u); st.add(0x040790, ['s0$', 's1$'])
    return strs(u, 'hello %s\n')
CASES.append(dict(orig=0x01C590, new='pfnConsolePrint', args=_conprint, out=LOGO, n=10))
def _cenprint(r, u):
    hook(r, u, 0x378538); st = W8Stubs(u); st.add(0x055180, ['esi$'])
    return strs(u, 'centre')
CASES.append(dict(orig=0x01C5B0, new='pfnCenterPrint', args=_cenprint, out=LOGO, n=10))
def _parsef(r, u):
    hook(r, u, 0x378600); st = W8Stubs(u)
    tok = r.choice([b'', b'abc', b'x' * 60])
    def p(uc, rg, esp): uc.mem_write(0x747DC0, tok + b'\0'); return rg['eax'] + 3 if r.random() < 0.8 else 0
    st.add(0x03EF80, ['eax'], fn=p)
    u.mem_write(OUT, b'\xAA' * 0x80)
    return [S, OUT]
CASES.append(dict(orig=0x01CDD0, new='COM_ParseFile', args=_parsef, ret='eax', out=[(OUT, 0x80, 'bytes')] + LOGO, n=20))
def _simple(hk, setup, argf=lambda r: []):
    def f(r, u):
        hook(r, u, hk, zero=not argf(r)) if hk else None
        setup(r, u)
        return argf(r)
    return f
rnd = lambda a, n: (lambda r, u: u.mem_write(a, bytes(r.randrange(256) for _ in range(n))))
CASES.append(dict(orig=0x01D160, new='GetWindowCenterX', args=_simple(0x378540, rnd(0x6CE220, 4)), ret='eax', out=LOGO, n=5))
CASES.append(dict(orig=0x01D170, new='GetWindowCenterY', args=_simple(0x378544, rnd(0x6CE204, 4)), ret='eax', out=LOGO, n=5))
CASES.append(dict(orig=0x01D180, new='GetViewAngles', args=_simple(0x378548, rnd(0x74A120, 12), lambda r: [OUT]), out=[(OUT, 12, 'bytes')] + LOGO, n=5))
CASES.append(dict(orig=0x01D1C0, new='SetViewAngles', args=_simple(0x37854C, rnd(OUT, 12), lambda r: [OUT]), out=[(0x74A120, 12, 'bytes')] + LOGO, n=5))
CASES.append(dict(orig=0x01D1F0, new='GetMaxClients', args=_simple(0x378550, rnd(0x778A5C, 4)), ret='eax', out=LOGO, n=5))
def _info(hk):
    def f(r, u):
        hook(r, u, hk); st = W8Stubs(u); st.add(0x065290, ['s0', 's1$'], eax=fake(2)); return strs(u, 'sv_x')
    return f
CASES.append(dict(orig=0x01D200, new='PhysInfo_ValueForKey', args=_info(0x378570), ret='eax', out=LOGO, n=5))
CASES.append(dict(orig=0x01D220, new='ServerInfo_ValueForKey', args=_info(0x378574), ret='eax', out=LOGO, n=5))
CASES.append(dict(orig=0x01D240, new='GetMousePosition', args=_simple(0x378584, lambda r, u: None, lambda r: [OUT, OUT + 4]), out=[(OUT, 8, 'bytes')] + LOGO, n=5))
def _noclip(r, u):
    hook(r, u, 0x378588, zero=True)
    m, p = r.randrange(64), r.randrange(32)
    wr(u, 0x74A064, 'ii', m, 0); wr(u, 0x771224, 'i', p)
    u.mem_write(0x74A2C0 + m * 0x1B60 + p * 0xFB, bytes([r.choice([8, 8, 2, 0])]))
    return []
CASES.append(dict(orig=0x01D270, new='IsNoClipping', args=_noclip, ret='eax', out=LOGO, n=20))
def _ents(r, u):
    wr(u, 0x551890, 'I', r.choice([0, 0x01000000])); wr(u, 0x771224, 'i', r.randrange(32)); wr(u, 0x749D40, 'i', r.randrange(0, 900))
CASES.append(dict(orig=0x01D2B0, new='GetLocalPlayer', args=_simple(0x37858C, _ents), ret='eax', out=LOGO, n=10))
CASES.append(dict(orig=0x01D2E0, new='GetViewModel', args=_simple(0x378590, _ents), ret='eax', out=LOGO, n=3))
CASES.append(dict(orig=0x01D2F0, new='GetEntityByIndex', args=_simple(0x378594, _ents, lambda r: [r.choice([-1, 0, 5, 899, 900, 1000])]), ret='eax', out=LOGO, n=30))
CASES.append(dict(orig=0x01D320, new='GetClientTime', args=_simple(0x378598, rnd(0x74A290, 8)), ret='st0', out=LOGO, n=10))
CASES.append(dict(orig=0x01D330, new='hudGetClientOldTime', args=_simple(0, rnd(0x74A298, 8)), ret='st0', n=10))
CASES.append(dict(orig=0x01D340, new='hudGetServerGravityValue', args=_simple(0, rnd(0x379A04, 4)), ret='st0', n=10))
