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
