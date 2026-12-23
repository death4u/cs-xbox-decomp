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
# ---- batch 2: 01D350-01DB50
def _loadmodel(r, u):
    hook(r, u, 0x3785B0); st = W8Stubs(u); st.add(0x02C200, ['edi'], eax=fake(7))
    names = ['models/player.mdl', 'sprites/a.spr', 'MODELS/W_AK47.MDL', 'x', 'models/w_ak47.mdl']
    k = r.randrange(0, 6); ptrs = strs(u, *names)
    for i in range(k): wr(u, 0x77222C + 4 * i, 'I', ptrs[i])
    wr(u, 0x77222C + 4 * k, 'I', 0)
    name = strs(u, *(names + [r.choice(['models/w_ak47.mdl', 'Models/Player.MDL', 'none', 'x', ''])]))[-1]
    wr(u, OUT, 'i', 1234)
    return [name, r.choice([OUT, 0])]
CASES.append(dict(orig=0x01D350, new='CL_LoadModel', args=_loadmodel, ret='eax', out=[(OUT, 4, 'bytes')] + LOGO, n=80))
def _visent(r, u):
    hook(r, u, 0x3785B4)
    wr(u, 0x749D20, 'i', r.choice([0, 5, 0x1FF, 0x200])); wr(u, 0x6A84C4, 'i', r.choice([0, 5, 0x3F, 0x40]))
    u.mem_write(0x7D6D4C, b'\x07\0\0\0')
    return [r.choice([0, 1, 3, 3, 5]), r.randrange(1 << 30)]
CASES.append(dict(orig=0x01D410, new='CL_CreateVisibleEntity', args=_visent, ret='eax', out=[(0x749D20, 4, 'bytes'), (0x6A84C4, 4, 'bytes'), (0x785BC0, 0x800, 'bytes'), (0x6A81C0, 0x100, 'bytes'), (0x7D6D4C, 4, 'bytes')] + LOGO, n=40))
def _sprptr(r, u):
    hook(r, u, 0x3785B8)
    u.mem_write(OUT, bytes(r.randrange(256) for _ in range(0x60)))
    wr(u, 0x551870, 'Ii', r.choice([OUT, OUT, 0]), r.randrange(0, 8))
    return [r.randrange(-1, 9)]
CASES.append(dict(orig=0x01D490, new='GetSpritePointer', args=_sprptr, ret='eax', out=LOGO, n=60))
def _precev(r, u):
    hook(r, u, 0x3785C0); st = W8Stubs(u)
    names = ['events/ak47.sc', 'events/usp.sc', 'EVENTS/M4A1.SC']
    k = r.randrange(0, 4); ptrs = strs(u, *names)
    for i in range(k): wr(u, 0x77123C + 0x10 * i, 'I', ptrs[i])
    wr(u, 0x77123C + 0x10 * k, 'I', 0)
    name = strs(u, *(names + [r.choice(['events/m4a1.sc', 'events/ak47.sc', 'nope'])]))[-1]
    return [r.randrange(3), name]
CASES.append(dict(orig=0x01D4D0, new='pfnPrecacheEvent', args=_precev, out=[(0x7D6D4C, 4, 'bytes')] + LOGO, n=60))
def _playev(r, u):
    hook(r, u, 0x3785C4); st = W8Stubs(u)
    st.add(0x031390, ['ebx', 's0', 's1', 's2*0x48'])
    st.add(0x020950, ['s0', 's1', 's2', 's3*0x48'])
    wr(u, 0x785454, 'i', r.choice([0, 1])); wr(u, 0x74A26C, 'i', r.choice([0, 1, 2]))
    u.mem_write(0x74A150, bytes(r.randrange(256) for _ in range(12))); wr(u, 0x771224, 'i', r.randrange(32))
    u.mem_write(OUT, bytes(r.randrange(256) for _ in range(24)))
    return [r.choice([0, 1, 0x20, 0x21, 2]), 0, r.randrange(1 << 20), f2i(r.uniform(0, 2)), OUT, OUT + 12] + [r.randrange(1 << 32) for _ in range(6)]
CASES.append(dict(orig=0x01D530, new='pfnPlaybackEvent', args=_playev, out=LOGO, n=60))
def _wanim(r, u):
    hook(r, u, 0x3785C8); st = W8Stubs(u); st.add(0x020530, ['s0', 's1'])
    wr(u, 0x785454, 'i', r.choice([0, 1])); u.mem_write(0x778CA8, b'\xEE' * 16)
    return [r.randrange(20), r.randrange(1 << 32)]
CASES.append(dict(orig=0x01D6D0, new='pfnWeaponAnim', args=_wanim, out=[(0x7791E0, 8, 'bytes'), (0x778CA8, 16, 'bytes')] + LOGO, n=20))
CASES.append(dict(orig=0x01D720, new='GetClientMaxspeed', args=_simple(0x378578, rnd(0x74A270, 4)), ret='st0', out=LOGO, n=5))
CASES.append(dict(orig=0x01D730, new='pfnGetGameDirectory', args=_simple(0x3785DC, lambda r, u: None), ret='eax', out=LOGO, n=2))
from w3lib import post
from unicorn.x86_const import UC_X86_REG_EAX
def _lvl(r, u):
    wr(u, 0x7812E0, 'i', r.randrange(6)); u.mem_write(0x778A34, b'de_dust\0')
    post(lambda u: u.mem_write(OUT, cstr(u, u.reg_read(UC_X86_REG_EAX)) + b'\0'))
CASES.append(dict(orig=0x01D740, new='pfnGetLevelName', args=_simple(0x3785E8, _lvl), out=[(OUT, 16, 'bytes')] + LOGO, n=20))
CASES.append(dict(orig=0x01D760, new='pfnGetScreenFade', args=_simple(0x3785EC, rnd(0x74A244, 24), lambda r: [OUT]), out=[(OUT, 24, 'bytes')] + LOGO, n=5))
CASES.append(dict(orig=0x01D7B0, new='pfnSetScreenFade', args=_simple(0x3785F0, rnd(OUT, 24), lambda r: [OUT]), out=[(0x74A244, 24, 'bytes')] + LOGO, n=5))
def _chk(r, u):
    hook(r, u, 0x37857C); st = W8Stubs(u)
    st.add(0x03F160, ['edi$'], eax=r.choice([0, 1, 3, 4, 5]))
    wr(u, 0x748528, 'i', r.choice([3, 5, 6])); wr(u, 0x7482E4, 'I', OUT + 0x100)
    for i in range(8): wr(u, OUT + 0x100 + 4 * i, 'I', fake(20 + i))
    wr(u, OUT, 'I', 0xDEAD)
    return strs(u, '-game') + [r.choice([OUT, 0])]
CASES.append(dict(orig=0x01D800, new='CheckParm', args=_chk, out=[(OUT, 4, 'bytes')] + LOGO, n=40))
def _expand(r, u):
    hook(r, u, 0x37862C); st = W8Stubs(u)
    def ex(uc, rg, esp):
        p = rg['esi']; s = bytes(uc.mem_read(p, 0x200)).split(b'\0')[0]
        uc.mem_write(p, b'd:/cstrike/' + s[:300] + b'\0'); return r.choice([0, 1, 1])
    st.add(0x03F490, ['esi$'], fn=ex)
    u.mem_write(OUT, b'\xAA' * 0x200)
    name = r.choice(['maps/de_dust.bsp', '', 'a/b/c', 'x' * 600])
    return strs(u, name) + [OUT, r.choice([1, 8, 40, 0x100])]
CASES.append(dict(orig=0x01D880, new='pfnCOM_ExpandFilename', args=_expand, ret='eax', out=[(OUT, 0x200, 'bytes')] + LOGO, n=40))
def _pikey(r, u):
    hook(r, u, 0x378630); st = W8Stubs(u); n = players(r, u)
    st.add(0x065290, ['s0', 's1$'], eax=fake(2))
    return [r.randrange(-1, n + 2)] + strs(u, 'model')
CASES.append(dict(orig=0x01D9A0, new='PlayerInfo_ValueForKey', args=_pikey, ret='eax', out=LOGO, n=40))
def _pisetkey(r, u):
    hook(r, u, 0x378634); st = W8Stubs(u); st.add(0x065760, ['s0', 's1$', 's2$', 's3'])
    return strs(u, 'name', 'bob')
CASES.append(dict(orig=0x01DA00, new='PlayerInfo_SetValueForKey', args=_pisetkey, out=LOGO, n=5))
def _uid(r, u):
    hook(r, u, 0x378638); n = players(r, u)
    for i in range(32):
        if r.random() < 0.3: u.mem_write(PL + 0x24C * i + 4, b'\0')
    u.mem_write(OUT, b'\xBB' * 16)
    return [r.randrange(-1, n + 2), OUT]
CASES.append(dict(orig=0x01DA30, new='GetPlayerUniqueID', args=_uid, ret='eax', out=[(OUT, 16, 'bytes')] + LOGO, n=60))
def _tid(r, u):
    hook(r, u, 0x37863C); players(r, u)
    for i in range(32):
        if r.random() < 0.3: u.mem_write(PL + 0x24C * i + 4, b'\0')
    return [r.randrange(1, 33)]
CASES.append(dict(orig=0x01DAA0, new='GetTrackerIDForPlayer', args=_tid, ret='eax', out=LOGO, n=60))
def _fortid(r, u):
    hook(r, u, 0x378640); players(r, u)
    ids = []
    for i in range(32):
        if r.random() < 0.3: u.mem_write(PL + 0x24C * i + 4, b'\0')
        t = r.randrange(5); wr(u, PL + 0x24C * i + 0x248, 'i', t)
    return [r.randrange(6)]
CASES.append(dict(orig=0x01DAE0, new='GetPlayerForTrackerID', args=_fortid, ret='eax', out=LOGO, n=60))
CASES.append(dict(orig=0x01DB30, new='GetFirstCvarPtr', args=_simple(0, rnd(0x551924, 4)), ret='eax', n=3))
CASES.append(dict(orig=0x01DB40, new='GetFirstCmdFunctionHandle', args=_simple(0, rnd(0x5518E4, 4)), ret='eax', n=3))
CASES.append(dict(orig=0x01DB50, new='GetNextCmdFunctionHandle', args=_simple(0, rnd(OUT, 8), lambda r: [OUT]), ret='eax', n=3))
# ---- ClientDLL_* (01C5D0-01CC10)
CLF = 0x7D6CA0
FN = lambda k: fake(40 + k)
def clfuncs(r, u, slots):
    """cl_funcs: the given slots (offset -> stub args, retn, eax/fn) point to stubs at fake addresses, or are 0"""
    st = W8Stubs(u)
    u.mem_write(CLF, bytes(0xAC))
    for i, (off, args, kw) in enumerate(slots):
        if kw.pop('always', False) or r.random() < 0.85:
            st.add(FN(i), args, **kw); wr(u, CLF + off, 'I', FN(i))
    return st
CLOUT = [(CLF, 0xAC, 'bytes'), (0x55184C, 8, 'bytes'), (0x7D6D4C, 4, 'bytes')]
def _loadfuncs(r, u):
    u.mem_write(CLF, bytes(r.randrange(256) for _ in range(0xAC))); wr(u, 0x551850, 'i', 5); return []
CASES.append(dict(orig=0x01C6F0, new='ClientDLL_LoadFuncs', args=_loadfuncs, out=CLOUT, n=2))
def _init(r, u):
    st = clfuncs(r, u, [(0x00, ['s0', 's1'], dict(always=True)), (0x1C, ['s0'], {})])
    st.own(0x01CA40, [], 'ClientDLL_Shutdown').own(0x01C6F0, [], 'ClientDLL_LoadFuncs')
    st.add(0x03F490, ['esi$']).add(0x02C690, ['s0$', 's1']).add(0x02B910, [])
    wr(u, 0x55184C, 'i', r.choice([0, 1])); wr(u, 0x785794, 'i', 9)
    return []
CASES.append(dict(orig=0x01C5D0, new='ClientDLL_Init', args=_init, out=CLOUT + [(0x785794, 4, 'bytes')] + LOGO, n=20))
def _postrun(r, u):
    st = clfuncs(r, u, [(0x64, ['s0', 's1', 's2', 's3', 's4', 's5', 's6'], {})])
    st.add(0x0421F0, ['s0$', 's1'])
    wr(u, 0x371C50, 'f', r.choice([0.0, 1.0, -0.0]))
    return [r.randrange(1 << 30) for _ in range(4)] + [r.randrange(1 << 32), r.randrange(1 << 32), r.randrange(1 << 32)]
CASES.append(dict(orig=0x01C8A0, new='ClientDLL_PostRunCmd', args=_postrun, orig_regs={'edx': 3, 'ecx': 6}, out=CLOUT + LOGO, n=30))
def _addent(r, u):
    st = clfuncs(r, u, [(0x50, ['s0', 's1', 's2$'], dict(eax=r.choice([0, 1, 1])))])
    hook(r, u, 0x378620, zero=True)
    E, M, W = OUT, OUT + 0x800, OUT + 0x900
    u.mem_write(E, bytes(0x710)); wr(u, E + 0x70C, 'I', r.choice([M, M, 0]))
    u.mem_write(E + 0x206, bytes([r.choice([0, 0xC])])); wr(u, E + 0x6C0, 'fff', *[r.uniform(-500, 500) for _ in range(3)])
    wr(u, M + 0x54, '6f', *[r.uniform(-50, 50) for _ in range(6)])
    wr(u, 0x778A68, 'I', W); wr(u, W + 0xA4, 'I', fake(5))
    wr(u, 0x78578C, 'i', r.choice([0, 1])); st.add(0x0335F0, [], eax=r.choice([0, 1]))
    st.add(0x0779E0, ['s0', 's1*12', 's2*12'], eax=r.choice([0, 1]))
    wr(u, 0x749D20, 'i', r.choice([0, 5, 0x200])); wr(u, 0x6A84C4, 'i', r.choice([0, 5, 0x40]))
    return [r.choice([0, 1, 2, 3, 3]), E]
CASES.append(dict(orig=0x01C910, new='ClientDLL_AddEntity', args=_addent, orig_regs={'edi': 0, 'esi': 1}, ret='eax',
                  out=[(0x749D20, 4, 'bytes'), (0x6A84C4, 4, 'bytes'), (0x785BC0, 0x20, 'bytes'), (0x6A81C0, 0x20, 'bytes')] + LOGO, n=200))
def _shutdown(r, u):
    st = clfuncs(r, u, [(0x68, [], {})])
    for a in (0x067C40, 0x067C70, 0x022C50, 0x042400): st.add(a, [])
    st.add(0x03C990, ['ebx']).add(0x22C609, ['s0'])
    n = r.randrange(0, 4)
    for i in range(n): wr(u, OUT + 0x40 * i + 0x18, 'I', OUT + 0x40 * (i + 1) if i < n - 1 else 0)
    wr(u, 0x5518AC, 'I', OUT if n else 0); wr(u, 0x55184C, 'ii', 1, 1)
    return []
CASES.append(dict(orig=0x01CA40, new='ClientDLL_Shutdown', args=_shutdown, out=CLOUT + [(0x5518AC, 4, 'bytes')] + LOGO, n=20))
def _vidinit(r, u):
    st = clfuncs(r, u, [(0x08, [], dict(always=True))]); heap(st, u)
    st.add(0x0AC090, ['s0$', 's1'])
    wr(u, 0x551870, 'IiI', r.choice([0, fake(8)]), 3, 7); wr(u, 0x7D6170, 'i', 4)
    return []
CASES.append(dict(orig=0x01CAC0, new='ClientDLL_HudVidInit', args=_vidinit, out=CLOUT + [(0x551870, 12, 'bytes'), (0x7D6170, 4, 'bytes'), (HEAP, 0x620, 'bytes')] + LOGO, n=20))
def _hudinit(r, u):
    st = clfuncs(r, u, [(0x04, [], dict(always=True)), (0x9C, ['s0', 's1', 's2'], dict(eax=r.choice([0, 1])))])
    st.add(0x0AC090, ['s0$', 's1']); st.add(0x041F20, ['s0$'], eax=fake(9))
    wr(u, 0x55184C, 'i', r.choice([0, 1])); wr(u, 0x378C90, 'I', 0x1234)
    return []
CASES.append(dict(orig=0x01CB40, new='ClientDLL_HudInit', args=_hudinit, out=CLOUT + [(0x378C90, 4, 'bytes'), (0x551ED8, 4, 'bytes')] + LOGO, n=20))
def _frame(r, u):
    clfuncs(r, u, [(0x84, ['s0', 's1'], {})]); wr(u, 0x55184C, 'i', r.choice([0, 1]))
    return [r.randrange(1 << 32), r.randrange(1 << 32)]
CASES.append(dict(orig=0x01CBD0, new='ClientDLL_Frame', args=_frame, out=CLOUT + LOGO, n=10))
def _ucd(r, u):
    def upd(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        uc.mem_write(p + 0xC, bytes(r.randrange(256) for _ in range(20))); return r.choice([0, 1])
    st = clfuncs(r, u, [(0x10, ['s0*0x20', 's1'], dict(fn=upd))])
    st.add(0x020490, ['s0*0x20'])
    wr(u, 0x551854, 'i', r.choice([0, 1])); wr(u, 0x7812E0, 'i', r.choice([4, 5])); wr(u, 0x785458, 'i', r.choice([0, 0, 1]))
    wr(u, 0x785454, 'i', r.choice([0, 1])); u.mem_write(0x74A120, bytes(r.randrange(256) for _ in range(12)))
    wr(u, 0x551890, 'I', r.choice([0, OUT])); wr(u, 0x778A64, 'i', r.randrange(3))
    u.mem_write(OUT, bytes(r.randrange(256) for _ in range(0x74C * 3)))
    u.mem_write(0x377668, bytes(r.randrange(256) for _ in range(4))); wr(u, 0x74A0E8, 'i', r.randrange(1 << 30))
    wr(u, 0x74A290, 'd', r.uniform(0, 1000))
    return []
CASES.append(dict(orig=0x01CC10, new='ClientDLL_UpdateClientData', args=_ucd, out=CLOUT + [(0x74A120, 12, 'bytes'), (0x377668, 4, 'bytes')] + LOGO, n=100))
def _addapp(r, u):
    hook(r, u, 0x378628); st = W8Stubs(u)
    FS, VT = OUT + 0x100, OUT + 0x200
    wr(u, 0x438C28, 'I', FS); wr(u, FS, 'I', VT); wr(u, VT + 0x10, 'I', FN(9))
    st.add(FN(9), ['ecx', 's0$', 's1$'], retn=8)
    return strs(u, 'cstrike', 'app')
CASES.append(dict(orig=0x01D850, new='COM_AddAppDirectoryToSearchPath', args=_addapp, out=LOGO, n=5))
def _sprlist(r, u):
    hook(r, u, 0x3784E8); st = W8Stubs(u); heap(st, u)
    wr(u, 0x3785FC, 'I', r.choice([0x1141E0, sym('w5_hook_log')]))
    n = r.randrange(0, 5)
    txt = '%d\n' % (n + r.choice([0, 0, 1])) + ''.join('%s %d %s %d %d %d %d\n' % (r.choice(['ammo', 'x' * 70, 'crosshair']), r.choice([320, 640]),
          r.choice(['640hud1', 'y' * 80]), r.randrange(256), r.randrange(256), r.randrange(64), r.randrange(64)) for _ in range(n))
    if r.random() < 0.1: txt = '0\n'
    data = txt.encode()
    FS, VT, BUF = OUT + 0x100, OUT + 0x200, HEAP + 0x8000
    wr(u, 0x438C28, 'I', FS); wr(u, FS, 'I', VT)
    for off, k in ((0x2C, 10), (0x3C, 11), (0x54, 12), (0x30, 13)): wr(u, VT + off, 'I', FN(k))
    st.add(FN(10), ['ecx', 's0$', 's1$', 's2'], retn=12, eax=0 if r.random() < 0.1 else fake(3))
    st.add(FN(11), ['s0'], retn=4, eax=len(data))
    def rd(uc, rg, esp):
        p, nn = struct.unpack('<II', uc.mem_read(esp + 4, 8)); uc.mem_write(p, data[:nn]); return nn
    st.add(FN(12), ['s1', 's2'], retn=12, fn=rd)
    st.add(FN(13), ['s0'], retn=4)
    st.add(0x0C8FA0, ['s0'], eax=0 if r.random() < 0.05 else BUF)
    st.add(0x0AC090, ['s0$', 's1$'])
    wr(u, OUT, 'i', -7)
    return strs(u, 'sprites/hud.txt') + [r.choice([OUT, 0])]
CASES.append(dict(orig=0x01CE10, new='SPR_GetList', args=_sprlist, ret='eax', out=[(OUT, 4, 'bytes'), (HEAP, 0x400, 'bytes')] + LOGO, n=100))
