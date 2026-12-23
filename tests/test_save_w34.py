"""w34: host_cmd.c's save game code (save directory, SaveInit / SaveExit, SaveGameSlot, directory copy helpers)"""
import struct
from difftest import SCRATCH
from w3lib import wr, logout, fake, cstr, sym
from w8util import W8Stubs
from w14util import Strs
from w26util import printf_stub, PBUF_OUT
from w34util import FakeFS, Heap, WBUF_OUT, HEAP, HEAP_OUT, zero
CASES = []
def own(st, addr, args, name, **k):
    try: sym(name)
    except KeyError: return st.add(addr, args, **{a: b for a, b in k.items() if a != 'cargs'})
    return st.own(addr, args, name, **k)
BUF = SCRATCH + 0x5000
SAVEDIR = (0x43E110, 0x104, 'bytes')
CASES.append(dict(orig=0x0607A0, new='Host_SaveGameDirectory', args=lambda r, u: (u.mem_write(0x43E110, b'\x11' * 0x104), [])[1],
                  ret='eax', out=[SAVEDIR], n=5))
NAMES = ['a.sav', 'HLSave.sav', 'hlsave.SAV', '', 'quick.sav', 'x' * 40 + '.sav', 'autosave01.sav', 'HLSave.sav2']
def _recent(r, u):
    st = W8Stubs(u); k = r.randrange(0, 6)
    find = [r.choice(NAMES) for _ in range(k)]
    times = {'SAVE/' + n: r.choice([0, -1, 5, 100, 100, 7000]) for n in NAMES}
    FakeFS(st, u, find=find, times=times)
    st.add(0x0AC090, ['s0$'])
    wr(u, 0x379D40, 'i', r.choice([-1, -1, -1, 3])); zero(u, BUF, 0x200)
    return [BUF]
CASES.append(dict(orig=0x060290, new='Host_FindRecentSave', args=_recent, ret='eax', out=[(BUF, 0x200, 'bytes'), (0x379D40, 4, 'bytes'), SAVEDIR, logout(0x20)], n=200))
MAPS = ['c0a0', 'C0A0e', 't0a0', 'c1a1', 'cs_office', 'de_dust', '', 'c4a1b']
def _comment(r, u):
    s = Strs(u); st = W8Stubs(u)
    msg = SCRATCH + 0x6000
    wr(u, msg + 0x28, 'I', s.add(r.choice(['Title', 'Line1\nLine2', 'x' * 90, '\rabc', ''])))
    st.add(0x0B0E40, ['s0$'], fn=lambda uc, rg, esp: r.choice([0, msg, msg]))
    base = SCRATCH + 0x20000; wr(u, 0x3791EC, 'I', base)
    m = s.add(r.choice(MAPS)); wr(u, 0x63B00C, 'i', m - base)
    u.mem_write(0x778A34, r.choice([b'\0', b'levelname\0']))
    wr(u, 0x5EF7D0, 'd', r.choice([0.0, 59.99, 61.5, r.uniform(0, 8000), 3599.9]))
    zero(u, BUF, 0x100)
    return [BUF]
CASES.append(dict(orig=0x0607D0, new='Host_SavegameComment', args=_comment, out=[(BUF, 0x100, 'bytes'), logout(0x10)], n=200))
def _agelist(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u)
    st.add(0x22CBBB, ['s0$', 's1$'])
    return [s.add(r.choice(['quick', 'autosave', 'my/save', 'a' * 300])), r.choice([0, 1, 2, 5, -1])]
CASES.append(dict(orig=0x060930, new='Host_SaveAgeList', args=_agelist, orig_regs={'ebx': 0, 'ecx': 1}, out=[SAVEDIR, logout(0x10)], n=60))
CL = SCRATCH + 0x100000
ED = SCRATCH + 0x120000
def _valid(r, u):
    st = W8Stubs(u); printf_stub(st, u, 0x040790)
    wr(u, 0x748648, 'i', r.choice([1, 1, 1, 1, 0])); wr(u, 0x5EF7C0, 'i', r.choice([1, 1, 1, 0]))
    wr(u, 0x636CE8, 'i', r.choice([1, 1, 1, 2])); wr(u, 0x7812E0, 'i', r.choice([5, 5, 5, 4])); wr(u, 0x784800, 'i', r.choice([2, 2, 2, 1]))
    wr(u, 0x74A27C, 'i', r.choice([0, 0, 0, 1])); wr(u, 0x636CE4, 'I', CL); wr(u, CL, 'i', r.choice([0, 1, 1]))
    wr(u, CL + 0x4B9C, 'I', ED); wr(u, ED + 0x1E0, 'f', r.choice([0.0, -0.0, 1.0, -5.0, 100.0, float('nan')]))
    return []
CASES.append(dict(orig=0x060AF0, new='Host_ValidSave', args=_valid, ret='eax', out=[PBUF_OUT, logout(4)], n=150))
def _init(r, u):
    st = W8Stubs(u); Heap(st, u, 0x8000 + 0x574 + 0x18 * 40)
    wr(u, 0x62B418, 'i', r.choice([0, 1, 5, 40])); wr(u, 0x62B420, 'I', ED)
    wr(u, 0x63B000, 'f', r.uniform(0, 100)); wr(u, 0x551DFC, 'fff', 1.5, 2.5, -3.0)
    wr(u, 0x63B09C, 'I', 0x1234)
    return [r.choice([0, -5, 0x100, 0x8000])]
CASES.append(dict(orig=0x060BB0, new='SaveInit', args=_init, ret='eax', out=[HEAP_OUT(0x574 + 0x18 * 40 + 0x100), (0x63B09C, 4, 'bytes'), logout(4)], n=40))
def _exit(r, u):
    st = W8Stubs(u); Heap(st, u)
    p = HEAP + 0x100; zero(u, p, 0x574); wr(u, p + 0x14, 'iI', 0xFFF, r.choice([0, 0x4321])); wr(u, 0x63B09C, 'I', p)
    return [p]
CASES.append(dict(orig=0x060CE0, new='SaveExit', args=_exit, orig_regs={'esi': 0}, out=[(HEAP + 0x100, 0x574, 'bytes'), (0x63B09C, 4, 'bytes'), logout(4)], n=10))
# ---- the directory helpers
def files(r):
    return {'SAVE\\' + n: bytes(r.randrange(256) for _ in range(r.choice([0, 3, 1024, 1500, 2100]))) for n in ('c0a0.HL1', 'c0a0.HL2', 'c1a0.HL3')}
def _copy(r, u):
    st = W8Stubs(u); f = files(r)
    f['big'] = bytes(r.randrange(256) for _ in range(4200))
    fs = FakeFS(st, u, files=f)
    fs.h[0x201] = ['big', r.choice([0, 0, 5])]
    return [0x300, 0x201, r.choice([0, 1, 5, 1024, 1025, 3000])]
CASES.append(dict(orig=0x062EA0, new='FileCopy', args=_copy, orig_regs={'ebx': 1, 'ecx': 2}, out=[WBUF_OUT, logout(0x10)], n=40))
def _dcopy(r, u):
    s = Strs(u); st = W8Stubs(u); f = files(r)
    FakeFS(st, u, files=f, find=r.sample(['c0a0.HL1', 'c0a0.HL2', 'c1a0.HL3', 'none.HL1'], r.randrange(0, 4)))
    st.add(0x0AC090, ['s0$']); wr(u, 0x379D40, 'i', r.choice([-1, -1, 2]))
    return [s.add('SAVE\\*.HL?'), 0x300]
CASES.append(dict(orig=0x062F20, new='DirectoryCopy', args=_dcopy, out=[WBUF_OUT, (0x379D40, 4, 'bytes'), SAVEDIR, logout(0x40)], n=60))
def _dext(r, u):
    st = W8Stubs(u); n = r.randrange(0, 4); data = b''
    for i in range(n):
        d = bytes(r.randrange(256) for _ in range(r.choice([0, 10, 1500])))
        data += ('f%d.HL%d' % (i, i)).encode().ljust(0x104, b'\0') + struct.pack('<i', len(d)) + d
    fs = FakeFS(st, u, files={'in.sav': data}); fs.h[0x201] = ['in.sav', 0]
    return [0x201, r.choice([0, n, n, -1])]
CASES.append(dict(orig=0x063100, new='DirectoryExtract', args=_dext, orig_regs={'ecx': 0}, out=[WBUF_OUT, SAVEDIR, logout(0x40)], n=40))
def _dcount(r, u):
    s = Strs(u); st = W8Stubs(u)
    FakeFS(st, u, find=['a'] * r.randrange(0, 5)); st.add(0x0AC090, ['s0$']); wr(u, 0x379D40, 'i', r.choice([-1, -1, 2]))
    return [s.add('SAVE\\*.HL?')]
CASES.append(dict(orig=0x063220, new='DirectoryCount', args=_dcount, ret='eax', out=[(0x379D40, 4, 'bytes'), logout(0x10)], n=30))
# ---- SaveGameSlot and the commands
def slotstate(r, u, st):
    Heap(st, u, 0x10000)
    s = Strs(u)
    wr(u, 0x62B418, 'i', r.choice([0, 3])); wr(u, 0x62B420, 'I', ED)
    u.mem_write(0x5EF7F0, r.choice([b'c0a0\0', b'x' * 40 + b'\0']))
    ntok = r.choice([0, 3, 0xFFF])
    def gstate(uc, rg, esp):
        p = HEAP_SAVE[0]
        return p
    def wf(uc, rg, esp):
        sd = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        tok = struct.unpack('<I', uc.mem_read(sd + 0x18, 4))[0]
        strs = [s.add(r.choice(['classname', 'targetname', 'x' * 30])) for _ in range(4)]
        for i in range(min(ntok, 0xFFF)):
            if r.random() < 0.3: wr(uc, tok + 4 * i, 'I', strs[i % 4])
        wr(uc, sd + 8, 'i', r.choice([0, 100, 0x7FFF0]))
        pc = struct.unpack('<I', uc.mem_read(sd + 4, 4))[0]; wr(uc, sd + 4, 'I', pc + r.choice([0, 100]))
    st.add(fake(5), ['s0', 's1$', 's2$', 's2+0x20$', 's2+0x70*4', 's3', 's4'], fn=None).add(fake(6), ['s0'], fn=wf)
    wr(u, 0x5EF1C8, 'I', fake(5)); wr(u, 0x5EF1D0, 'I', fake(6))
    st.add(0x0AC090, ['s0$']); printf_stub(st, u, 0x040790)
    st.add(0x22CBBB, ['s0$', 's1$'])
    FakeFS(st, u, files=files(r), find=r.sample(['c0a0.HL1', 'c0a0.HL2', 'c1a0.HL3'], r.randrange(0, 4)))
HEAP_SAVE = [0]
def _slot(r, u):
    s = Strs(u); st = W8Stubs(u); slotstate(r, u, st)
    ok = r.choice([0, 1, 1, 1])
    def gs(uc, rg, esp):
        if not ok: return 0
        p = SCRATCH + 0x60000; zero(uc, p, 0x574); wr(uc, p + 0x14, 'iI', 0xFFF, SCRATCH + 0x68000); return p
    own(st, 0x061680, [], 'SaveGamestate', fn=gs)
    return [s.add(r.choice(['quick', 'autosave', 'mysave', 'slot.sav'])), s.add(r.choice(['comment', 'y' * 100]))]
CASES.append(dict(orig=0x060D20, new='SaveGameSlot', args=_slot, orig_regs={'ecx': 1}, ret='eax',
                  out=[WBUF_OUT, HEAP_OUT(0x2000), (0x63B09C, 4, 'bytes'), (0x379D40, 4, 'bytes'), PBUF_OUT, logout(0x40)], n=100))
def cmdline(u, s, argv):
    wr(u, 0x4253E8, 'I', len(argv))
    for i, a in enumerate(argv): wr(u, 0x4251A8 + 4 * i, 'I', s.add(a))
def _savef(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.own(0x060AF0, [], 'Host_ValidSave', eax=r.choice([0, 1, 1]))
    st.own(0x0607D0, ['f:s0'], 'Host_SavegameComment', cargs=['f:s0'], fn=lambda uc, rg, esp: uc.mem_write(struct.unpack('<I', uc.mem_read(esp + 4, 4))[0], b'comment\0'))
    st.own(0x060D20, ['s0$', 'ecx$'], 'SaveGameSlot', cargs=['s0$', 's1$'])
    st.own(0x02B710, ['ecx$'], 'CL_HudMessage', cargs=['s0$'])
    st.add(fake(7), []); st.add(fake(8), ['s0*4']); wr(u, 0x378558, 'II', fake(7), fake(8))
    cmdline(u, s, r.choice([['save'], ['save', 'quick'], ['save', '../x'], ['save', 'a', 'b']]))
    return []
CASES.append(dict(orig=0x061140, new='Host_Savegame_f', args=_savef, out=[logout(0x10)], n=60))
def _autof(r, u):
    s = Strs(u); st = W8Stubs(u)
    st.own(0x060AF0, [], 'Host_ValidSave', eax=r.choice([0, 1]))
    st.own(0x0607D0, ['f:s0'], 'Host_SavegameComment', cargs=['f:s0'], fn=lambda uc, rg, esp: uc.mem_write(struct.unpack('<I', uc.mem_read(esp + 4, 4))[0], b'comment\0'))
    st.own(0x060D20, ['s0$', 'ecx$'], 'SaveGameSlot', cargs=['s0$', 's1$'])
    return []
CASES.append(dict(orig=0x0611E0, new='Host_AutoSave_f', args=_autof, out=[logout(0x10)], n=10))
# ---- loading
def savefile(r, tag=None, ver=None, ntok=None, exact=False):
    toks = [r.choice([b'', b'classname', b'info_player_start', b'x' * 20]) for _ in range(ntok if ntok is not None else r.choice([0, 3, 10]))]
    tl = b''.join(t + b'\0' for t in toks)
    body = bytes(r.randrange(256) for _ in range(r.choice([0, 16, 300])))
    hdr = struct.pack('<iiiii', tag if tag is not None else r.choice([0x5641534A] * 5 + [0x12345678]), ver if ver is not None else r.choice([0x71] * 5 + [0x70]),
                      len(body), len(toks), len(tl) if exact else r.choice([len(tl), len(tl), 0]))
    return hdr + tl + body
def hdrstubs(st, u, r):
    def rf(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 12, 4))[0]; uc.mem_write(p, b'c1a0\0'.ljust(32, b'\0') + b'comment\0'.ljust(80, b'\0') + struct.pack('<i', r.choice([0, 1, 2])))
    st.add(fake(9), ['s0', 's1$', 's3', 's4'], fn=rf).add(fake(10), ['s0']); wr(u, 0x5EF1CC, 'I', fake(9)); wr(u, 0x5EF1D4, 'I', fake(10))
def _readhdr(r, u):
    st = W8Stubs(u); Heap(st, u); hdrstubs(st, u, r)
    fs = FakeFS(st, u, files={'s.sav': savefile(r)}); fs.h[0x201] = ['s.sav', 0]
    zero(u, BUF, 0x80)
    return [0x201, BUF, r.choice([0, 1])]
CASES.append(dict(orig=0x061220, new='SaveReadHeader', args=_readhdr, orig_regs={'ebx': 0}, ret='eax',
                  out=[HEAP_OUT(0x1000), (BUF, 0x80, 'bytes'), (0x63B09C, 4, 'bytes'), logout(0x20)], n=100))
def _loadf(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790)
    st.own(0x061450, ['ecx$'], 'Host_Load', cargs=['s0$'], eax=r.choice([0, 1]))
    st.add(fake(7), []); st.add(fake(8), ['s0*4']); wr(u, 0x378558, 'II', fake(7), fake(8))
    wr(u, 0x748648, 'i', r.choice([1, 1, 0]))
    cmdline(u, s, r.choice([['load'], ['load', 'quick'], ['load', 'a', 'b']]))
    return []
CASES.append(dict(orig=0x0613E0, new='Host_Loadgame_f', args=_loadf, out=[PBUF_OUT, logout(0x10)], n=40))
def _load(r, u):
    s = Strs(u); st = W8Stubs(u); Heap(st, u); hdrstubs(st, u, r); printf_stub(st, u, 0x040790)
    f = savefile(r, ntok=2, exact=True)
    for i in range(3): f += ('c%d.HL1' % i).encode().ljust(0x104, b'\0') + struct.pack('<i', 5) + b'abcde'
    names = ['SAVE\\quick.sav', 'SAVE\\Half-Life-3.sav', 'SAVE\\Half-Life-12.sav', 'SAVE\\x.sav']
    FakeFS(st, u, files={n: f for n in names if r.random() < 0.8})
    st.add(0x106380, ['ebx']).add(fake(11), []); wr(u, 0x5EF1D8, 'I', fake(11))
    own(st, 0x05E0A0, [], 'Host_InitializeGameDLL')
    st.add(0x03B970, ['edi$']); own(st, 0x0A18A0, [], 'SV_InactivateClients'); own(st, 0x055CB0, [], 'SCR_BeginLoadingPlaque')
    st.own(0x0421F0, ['s0$', 's1'], 'Cvar_SetValue'); own(st, 0x028F20, [], 'CL_Disconnect')
    st.own(0x05F520, ['s0', 'eax$', 's1$', 's2'], 'Host_Map', cargs=['s0', 's1$', 's2$', 's3'])
    wr(u, 0x636CE0, 'i', r.choice([0, 1])); wr(u, 0x785250, 'i', 5); wr(u, 0x551F98, 'i', 0)
    return [r.choice([0, s.add(''), s.add('quick'), s.add('_3'), s.add('_12'), s.add('_13'), s.add('_0'), s.add('_x'), s.add('_000003'), s.add('x.sav'), s.add('_3abc')])]
CASES.append(dict(orig=0x061450, new='Host_Load', args=_load, orig_regs={'ecx': 0}, ret='eax',
                  out=[(0x785250, 4, 'bytes'), (0x551F98, 4, 'bytes'), WBUF_OUT, PBUF_OUT, logout(0x40)], n=150))
# ---- SaveGamestate and its helpers
SDLOG = SCRATCH + 0x50000
def sdlog_init(u): zero(u, SDLOG, 0x4000); wr(u, SDLOG, 'I', 4)
def sdlog(uc, b):
    cur = struct.unpack('<I', uc.mem_read(SDLOG, 4))[0]
    if cur + len(b) < 0x4000: uc.mem_write(SDLOG + cur, b); wr(uc, SDLOG, 'I', cur + len(b))
SDLOG_OUT = (SDLOG, 0x4000, 'bytes')
def writefields(r):
    def fn(uc, rg, esp):
        sd, nm, base, desc, n = struct.unpack('<IIIII', uc.mem_read(esp + 4, 20)); name = cstr(uc, nm)
        if name == b'Save Header':
            b = bytes(uc.mem_read(base, 0x74)); rec = b[4:0x1C] + cstr(uc, base + 0x1C) + b'|' + cstr(uc, base + 0x3C) + b'|' + b[0x5C:0x74]
        elif name == b'LIGHTSTYLE':
            rec = bytes(uc.mem_read(base, 4)) + cstr(uc, base + 4)
        else:
            rec = bytes(uc.mem_read(base, 0x50))
        sdlog(uc, name + b':' + rec + struct.pack('<II', desc, n))
        k = r.choice([0, 4, 12]); pc = struct.unpack('<I', uc.mem_read(sd + 4, 4))[0]
        uc.mem_write(pc, bytes([0x40 + k] * k)); wr(uc, sd + 4, 'I', pc + k)
        wr(uc, sd + 8, 'i', struct.unpack('<i', uc.mem_read(sd + 8, 4))[0] + k)
    return fn
def edicts(r, u, n):
    zero(u, ED, 0x318 * max(n, 1))
    for i in range(n): wr(u, ED + 0x318 * i, 'i', r.choice([0, 0, 1])); wr(u, ED + 0x318 * i + 0x7C, 'I', r.choice([0, 0x777]))
    wr(u, 0x62B418, 'i', n); wr(u, 0x62B420, 'I', ED)
def _pwrite(r, u):
    s = Strs(u); st = W8Stubs(u); FakeFS(st, u)
    sd = SCRATCH + 0x60000; zero(u, sd, 0x574); tab = SCRATCH + 0x61000; n = r.choice([0, 1, 5, 20])
    for i in range(n): wr(u, tab + 0x18 * i, 'iIiiIi', i, 0, 0, 0, r.choice([0, 0x40000000, 0x80000000, 0xC0000000]), 0)
    wr(u, sd + 0x20, 'i', n); wr(u, sd + 0x28, 'I', tab)
    return [sd, s.add(r.choice(['c1a0', 'x' * 300]))]
CASES.append(dict(orig=0x062340, new='EntityPatchWrite', args=_pwrite, orig_regs={'ebx': 0}, out=[WBUF_OUT, SAVEDIR, logout(0x10)], n=40))
def _pread(r, u):
    s = Strs(u); st = W8Stubs(u); ids = [r.randrange(0, 20) for _ in range(r.choice([0, 1, 4]))]
    FakeFS(st, u, files={'SAVE\\c1a0.HL3': struct.pack('<i', len(ids)) + b''.join(struct.pack('<i', i) for i in ids)})
    sd = SCRATCH + 0x60000; zero(u, sd, 0x574); tab = SCRATCH + 0x61000; zero(u, tab, 0x18 * 20); wr(u, sd + 0x28, 'I', tab)
    return [sd, s.add(r.choice(['c1a0', 'c2a0']))]
CASES.append(dict(orig=0x062490, new='EntityPatchRead', args=_pread, out=[(SCRATCH + 0x61000, 0x18 * 20, 'bytes'), SAVEDIR, logout(0x10)], n=30))
def decals(r, st, u):
    s = Strs(u); n = r.choice([0, 1, 3])
    names = [s.add(r.choice(['{scorch1', '{bigshot5'])) for _ in range(3)]
    def fn(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        for i in range(n): uc.mem_write(p + 0x14 * i, struct.pack('<IhBBfff', names[i], i * 7, i, 0x40, 1.5 * i, 2.0, -i))
        return n
    st.add(0x0536D0, [], fn=fn)
def _clsave(r, u):
    s = Strs(u); st = W8Stubs(u); decals(r, st, u)
    fs = FakeFS(st, u); nm = s.add('SAVE\\c1a0.HL2')
    if r.random() < 0.2: st.add(fake(40 + 0x2C // 4), ['s0$'], retn=12)
    return [nm]
CASES.append(dict(orig=0x061CA0, new='CL_Save', args=_clsave, out=[WBUF_OUT, logout(0x10)], n=30))
def _einit(r, u):
    s = Strs(u); st = W8Stubs(u); edicts(r, u, 1)
    st.add(0x0AC090, ['s0$']); st.add(0x22C609, ['s0']); st.add(fake(1), ['s0']); wr(u, 0x5EF4C0, 'I', r.choice([0, fake(1)]))
    base = SCRATCH + 0x20000; wr(u, 0x3791EC, 'I', base); u.mem_write(base + 0x100, b'monster_x\0')
    res = [r.choice([0, 0, fake(2)]) for _ in range(4)]
    st.add(fake(2), ['s0']); st.add(0x0C2690, ['s0$'], fn=lambda uc, rg, esp: res.pop(0))
    wr(u, 0x551FD0, 'i', r.choice([0, 1, 3]))
    return [ED, r.choice([0x100, 0x100, 0])]
CASES.append(dict(orig=0x061DC0, new='EntityInit', args=_einit, orig_regs={'ecx': 0, 'eax': 1}, out=[(ED, 0x318, 'bytes'), logout(0x10)], n=60))
def _sgs(r, u):
    s = Strs(u); st = W8Stubs(u); Heap(st, u, 0x10000); sdlog_init(u); decals(r, st, u)
    n = r.choice([0, 1, 4]); edicts(r, u, n)
    st.add(fake(3), []); wr(u, 0x5EF20C, 'I', r.choice([fake(3), fake(3), 0]))
    def save(uc, rg, esp):
        pent, sd = struct.unpack('<II', uc.mem_read(esp + 4, 8)); k = r.choice([0, 8])
        pc = struct.unpack('<I', uc.mem_read(sd + 4, 4))[0]; uc.mem_write(pc, bytes([0x33] * k)); wr(uc, sd + 4, 'I', pc + k)
        wr(uc, sd + 8, 'i', struct.unpack('<i', uc.mem_read(sd + 8, 4))[0] + k)
    st.add(fake(4), ['s0', 's1'], fn=save); wr(u, 0x5EF1BC, 'I', fake(4))
    st.add(fake(5), [], fn=writefields(r)); wr(u, 0x5EF1C8, 'I', fake(5))
    own(st, 0x01BDE0, [], 'build_number', eax=0x1234)
    printf_stub(st, u, 0x040790)
    for i in range(64): wr(u, 0x62B318 + 4 * i, 'I', s.add(r.choice(['m', 'abcdefghijklmnopqrstuvwxyz' * 3])) if r.random() < 0.1 else 0)
    u.mem_write(0x5EF7F0, r.choice([b'c1a0\0', b'x' * 40 + b'\0'])); wr(u, 0x5EF7D0, 'd', r.uniform(0, 1000))
    wr(u, 0x377DF4, 'f', r.choice([1.0, 2.7, 3.0])); wr(u, 0x379AEC, 'I', s.add(r.choice(['desert', 'y' * 40])))
    for a in (0x3798F0, 0x379904, 0x379918, 0x37992C, 0x379940, 0x379954): wr(u, a, 'f', r.uniform(-300, 300))
    wr(u, 0x636CE8, 'i', r.choice([1, 2]))
    fs = FakeFS(st, u)
    if r.random() < 0.2: fs.nowrite = True
    return []
def _sgs_out():
    return [HEAP_OUT(0x10000), SDLOG_OUT, WBUF_OUT, PBUF_OUT, (0x63B09C, 4, 'bytes'), SAVEDIR, logout(0x60)]
CASES.append(dict(orig=0x061680, new='SaveGamestate', args=_sgs, ret='eax', out=_sgs_out(), n=80))
# ---- loading levels
def hl1(r, tag=None, ver=None):
    toks = [r.choice([b'', b'classname', b'x' * 20]) for _ in range(r.choice([0, 3]))]
    tl = b''.join(t + b'\0' for t in toks); ntab = r.choice([0, 2, 5])
    tab = bytes(r.randrange(256) for _ in range(0x18 * ntab)); body = bytes(r.randrange(256) for _ in range(r.choice([0, 40])))
    return struct.pack('<iiiiii', tag if tag is not None else r.choice([0x564C4156] * 6 + [0x5641534A]), ver if ver is not None else r.choice([0x71, 0x71, 0x70, 0x72]),
                       len(body), ntab, len(toks), len(tl)) + tl + tab + body
def _lsd(r, u):
    s = Strs(u); st = W8Stubs(u); Heap(st, u); printf_stub(st, u, 0x040790)
    FakeFS(st, u, files={'SAVE\\c1a0.HL1': hl1(r)} if r.random() < 0.9 else {})
    return [s.add(r.choice(['c1a0', 'c1a0', 'x' * 40]))]
CASES.append(dict(orig=0x061E50, new='LoadSaveData', args=_lsd, ret='eax', out=[HEAP_OUT(0x1000), (0x63B09C, 4, 'bytes'), PBUF_OUT, logout(0x20)], n=80))
def readfields(r, nlight=None):
    def fn(uc, rg, esp):
        sd, nm, base, desc, n = struct.unpack('<IIIII', uc.mem_read(esp + 4, 20)); name = cstr(uc, nm)
        sdlog(uc, name + struct.pack('<II', desc, n))
        if name == b'ETABLE': uc.mem_write(base, struct.pack('<iIiiIi', r.randrange(0, 6), 0x9999, r.choice([0, 8]), r.choice([0, 4]), r.choice([0, 0x80000000, 0x40000000, 0x10000000, 1, 3]), r.choice([0, 0x100])))
        elif name == b'Save Header':
            uc.mem_write(base, struct.pack('<iiiiiif', 0, 1, 2, 0, r.choice([0, 1, 3]), nlight if nlight is not None else r.choice([0, 1, 3]), r.uniform(0, 99))
                         + b'c2a0'.ljust(32, b'\0') + r.choice([b'desert', b'']).ljust(32, b'\0') + struct.pack('<iiifff', 1, 2, 3, 0.5, -0.5, 1.0))
        elif name == b'ADJACENCY': uc.mem_write(base, r.choice([b'c1a0', b'c2a0', b'c3a0']).ljust(32, b'\0') + r.choice([b'lm1', b'lm2']).ljust(32, b'\0') + struct.pack('<Ifff', 0, r.uniform(-9, 9), 1.0, 2.0))
        elif name == b'LIGHTSTYLE': uc.mem_write(base, struct.pack('<i', r.randrange(0, 64)) + r.choice([b'a', b'abcdefg', b'mmnmmommommnonmmonqnmmo']) + b'\0')
    return fn
def _pst(r, u):
    st = W8Stubs(u); Heap(st, u); sdlog_init(u); st.add(0x0AC090, ['s0$'])
    st.add(fake(5), [], fn=readfields(r)); wr(u, 0x5EF1CC, 'I', fake(5))
    sd = SCRATCH + 0x60000; zero(u, sd, 0x574); tab = SCRATCH + 0x61000; zero(u, tab, 0x18 * 8); n = r.choice([0, 1, 5])
    wr(u, sd + 0x20, 'i', n); wr(u, sd + 0x28, 'I', tab); wr(u, sd + 4, 'I', SCRATCH + 0x62000)
    for i in range(64): wr(u, 0x62B318 + 4 * i, 'I', 0x1000 + i)
    wr(u, 0x552324, 'II', r.choice([0, SCRATCH + 0x63000]), SCRATCH + 0x63000); zero(u, SCRATCH + 0x63000, 0x10)
    zero(u, BUF, 0x80)
    return [sd, BUF, r.choice([0, 1])]
CASES.append(dict(orig=0x062110, new='ParseSaveTables', args=_pst, orig_regs={'esi': 0},
                  out=[(SCRATCH + 0x60000, 0x574, 'bytes'), (SCRATCH + 0x61000, 0x18 * 8, 'bytes'), (BUF, 0x80, 'bytes'), (0x62B318, 0x100, 'bytes'), (0x552324, 8, 'bytes'),
                       (SCRATCH + 0x63000, 0x10, 'bytes'), HEAP_OUT(0x200), SDLOG_OUT, logout(0x20)], n=80))
def _eit(r, u):
    s = Strs(u); sd = SCRATCH + 0x60000; zero(u, sd, 0x574); n = r.choice([0, 1, 4, 16])
    for i in range(16): u.mem_write(sd + 0x2C + 0x50 * i, r.choice([b'c1a0', b'c2a0', b'c1a0x', b'']).ljust(32, b'\0'))
    wr(u, sd + 0x24, 'i', n)
    return [sd, s.add(r.choice(['c1a0', 'c2a0', ''])), r.choice([-1, 0, 2, 20])]
CASES.append(dict(orig=0x062870, new='EntryInTable', args=_eit, orig_regs={'eax': 0, 'ebx': 1, 'ecx': 2}, ret='eax', n=80))
def _lmo(r, u):
    s = Strs(u); sd = SCRATCH + 0x60000; zero(u, sd, 0x574); n = r.choice([0, 1, 4, 16])
    for i in range(16): u.mem_write(sd + 0x4C + 0x50 * i, r.choice([b'lm1', b'lm2', b'']).ljust(32, b'\0') + struct.pack('<Ifff', 0, i, -i, float('nan') if i == 3 else 0.5))
    wr(u, sd + 0x24, 'i', n); u.mem_write(BUF, b'\x77' * 16)
    return [sd, BUF, s.add(r.choice(['lm1', 'lm2', '']))]
CASES.append(dict(orig=0x0628D0, new='LandmarkOrigin', args=_lmo, orig_regs={'edx': 2}, out=[(BUF, 16, 'bytes')], n=60))
def _eis(r, u):
    st = W8Stubs(u); zero(u, ED, 0x318 * 2); e2 = ED + 0x318
    wr(u, ED + 0x188, 'i', r.choice([12, 12, 0])); wr(u, ED + 0x214, 'I', r.choice([0, e2])); wr(u, e2 + 0x224, 'i', r.choice([0, 8]))
    wr(u, ED + 0x144, 'ffffff', *[r.uniform(-100, 100) for _ in range(6)]); wr(u, ED + 0x2C0, 'i', r.randrange(0, 9))
    wm = SCRATCH + 0x9000; wr(u, 0x5EF8F0, 'I', wm)
    st.add(0x0B7B80, ['edi', 'eax', 'ebx*12'], eax=r.choice([-1, -2, -9, -14, -15, -3, -8]))
    st.add(0x0B7C00, ['s0', 's1*12'], eax=r.choice([-1, -1, -2, -3]))
    return [ED]
CASES.append(dict(orig=0x062960, new='EntityInSolid', args=_eis, orig_regs={'eax': 0}, ret='eax', out=[(0x551EC8, 4, 'bytes'), logout(0x10)], n=120))
def tablestate(r, u, n, sd):
    tab = SCRATCH + 0x61000; zero(u, sd, 0x574); wr(u, sd + 0x20, 'i', n); wr(u, sd + 0x28, 'I', tab); wr(u, sd, 'I', SCRATCH + 0x62000)
    for i in range(n):
        wr(u, tab + 0x18 * i, 'iIiiIi', r.choice([0, 1, 2, 5, -1]), 0, r.choice([0, 16]), r.choice([0, 4]), r.choice([0, 0x80000000, 0x40000000, 0x10000000, 1, 2, 0x80000001, 0x10000002]), r.choice([0, 0x100, 0x200]))
    zero(u, CL, 0x5010 * 2)
    for i in range(2): wr(u, CL + 0x5010 * i, 'i', r.choice([0, 1])); wr(u, CL + 0x5010 * i + 0x4B9C, 'I', r.choice([0, ED + 0x318 * (i + 1)]))
    wr(u, 0x636CE4, 'I', CL); wr(u, 0x636CE8, 'i', 2); edicts(r, u, 4)
def entstubs(r, st, u):
    printf_stub(st, u, 0x0AC090)
    st.own(0x061DC0, ['ecx', 'eax'], 'EntityInit', cargs=['s0', 's1'])
    st.add(0x077F20, ['s0'], fn=lambda uc, rg, esp: r.choice([0, ED + 0x318 * 3, 0x12345678]))
    st.add(fake(6), ['s0', 's1', 's2', 'f:s1+8*8'], fn=lambda uc, rg, esp: r.choice([0, 1, -1])); wr(u, 0x5EF1C0, 'I', fake(6))
    st.add(0x07B4D0, ['esi']); st.add(0x0B79C0, ['esi', 's0'])
def _cel(r, u):
    st = W8Stubs(u); sd = SCRATCH + 0x60000; tablestate(r, u, r.choice([0, 1, 6]), sd); entstubs(r, st, u)
    own(st, 0x062960, ['eax'], 'EntityInSolid', cargs=['s0'], eax=r.choice([0, 1]))
    return [sd, r.choice([0, 1, 3, 0x80000000, -1])]
CASES.append(dict(orig=0x062A30, new='CreateEntityList', args=_cel, orig_regs={'edi': 0}, ret='eax',
                  out=[(SCRATCH + 0x60000, 0x574, 'bytes'), (SCRATCH + 0x61000, 0x18 * 6, 'bytes'), PBUF_OUT, logout(0x30)], n=200))
def _lgs(r, u):
    s = Strs(u); st = W8Stubs(u); Heap(st, u); sdlog_init(u)
    st.own(0x061E50, ['s0$'], 'LoadSaveData', fn=lambda uc, rg, esp: r.choice([0, SCRATCH + 0x60000, SCRATCH + 0x60000]))
    tablestate(r, u, r.choice([0, 1, 6]), SCRATCH + 0x60000); entstubs(r, st, u)
    st.own(0x062110, ['esi', 'f:s0', 's1'], 'ParseSaveTables', cargs=['s0', 'f:s1', 's2'], fn=lambda uc, rg, esp: readfields(r, 0)(uc, rg, esp) if False else
           uc.mem_write(struct.unpack('<I', uc.mem_read(esp + (4 if rg['esi'] == SCRATCH + 0x60000 else 8), 4))[0], struct.pack('<iiiiiif', 0, 1, 3, 0, 0, 0, 12.5)
                        + b'c2a0'.ljust(32, b'\0') + b'desert'.ljust(32, b'\0') + struct.pack('<iiifff', 1, 2, 3, 0.5, -0.5, 1.0)))
    st.own(0x062490, ['s0', 's1$'], 'EntityPatchRead')
    st.own(0x0421F0, ['s0$', 's1'], 'Cvar_SetValue'); st.add(0x041F20, ['s0$'], eax=r.choice([0, 0x1234])); st.add(0x041F90, ['s0', 's1$'])
    return [s.add('c2a0'), r.choice([0, 1])]
CASES.append(dict(orig=0x0625A0, new='LoadGamestate', args=_lgs, orig_regs={'ecx': 0}, ret='eax',
                  out=[(0x5EF7D0, 8, 'bytes'), (0x5EF7F0, 64, 'bytes'), (SCRATCH + 0x61000, 0x18 * 6, 'bytes'), (0x63B09C, 4, 'bytes'), PBUF_OUT, logout(0x40)], n=150))
def _lae(r, u):
    s = Strs(u); st = W8Stubs(u); Heap(st, u)
    maps = [r.choice([b'c1a0', b'c2a0', b'c3a0', b'c1a0b']) for _ in range(16)]; ncon = r.choice([0, 1, 3, 6])
    def pcl(uc, rg, esp):
        p = struct.unpack('<I', uc.mem_read(0x63B09C, 4))[0]; wr(uc, p + 0x24, 'i', ncon)
        for i in range(16): uc.mem_write(p + 0x2C + 0x50 * i, maps[i].ljust(32, b'\0') + r.choice([b'lm1', b'lm2']).ljust(32, b'\0') + struct.pack('<Ifff', 0, i, 2.5, -i))
    st.add(fake(3), [], fn=pcl); wr(u, 0x5EF20C, 'I', fake(3))
    sd = SCRATCH + 0x60000
    def lsd(uc, rg, esp):
        if r.random() < 0.2: return 0
        zero(uc, sd, 0x574); wr(uc, sd + 0x24, 'i', r.choice([0, 2, 4]))
        for i in range(4): uc.mem_write(sd + 0x2C + 0x50 * i, r.choice([b'c1a0', b'c2a0', b'x']).ljust(32, b'\0') + r.choice([b'lm1', b'lm2']).ljust(32, b'\0') + struct.pack('<Ifff', 0, 1.5, i, 3))
        return sd
    st.own(0x061E50, ['s0$'], 'LoadSaveData', fn=lsd)
    st.own(0x062110, ['esi', 'f:s0', 's1'], 'ParseSaveTables', cargs=['s0', 'f:s1', 's2'])
    st.own(0x062490, ['s0', 's1$'], 'EntityPatchRead')
    st.own(0x062A30, ['edi', 's0'], 'CreateEntityList', cargs=['s0', 's1'], fn=lambda uc, rg, esp: r.choice([0, 0, 2]))
    st.own(0x062340, ['ebx', 's0$'], 'EntityPatchWrite', cargs=['s0', 's1$'])
    u.mem_write(0x5EF7F0, r.choice([b'c2a0\0', b'c1a0\0'])); wr(u, 0x5EF7D0, 'd', r.uniform(0, 500))
    return [s.add(r.choice(['c1a0', 'c3a0'])), s.add(r.choice(['lm1', 'lm2', 'lm3']))]
CASES.append(dict(orig=0x062C30, new='LoadAdjacentEntities', args=_lae, out=[(SCRATCH + 0x60000, 0x574, 'bytes'), (0x63B09C, 4, 'bytes'), logout(0x60)], n=150))
def _endsec(r, u):
    s = Strs(u); st = W8Stubs(u); printf_stub(st, u, 0x040790); st.add(0x03B970, ['edi$'])
    for a in (0x5EF7A0, 0x5EF188, 0x551F98): wr(u, a, 'i', 9)
    return [r.choice([0, s.add(''), s.add('_oem_end_training'), s.add('_OEM_END_LOGO'), s.add('_oem_end_demo'), s.add('other')])]
CASES.append(dict(orig=0x064720, new='Host_EndSection', args=_endsec, out=[(0x5EF7A0, 4, 'bytes'), (0x5EF188, 4, 'bytes'), (0x551F98, 4, 'bytes'), PBUF_OUT, logout(4)], n=40))
