"""test_load_real_p4.py (p4): more of the load path (map: REALMAP, default de_aztec; tests/realmap_p4.py) on the disc's real files, original vs C (round 9). The files come
from /home/claude/disc through tools/sxwad_extract.py (cached in /home/claude/sx_extract, never committed); without
the disc there are no cases.
  - Mod_LoadTextures on the map's real textures lump, the bundle's texture names from the map's real .xpr
    (XPR_FindTexture answers from its tag table) - every texture, the +0~/+a animation chains
  - COM_LoadFile / COM_LoadFileForMe through the engine's file system (w34util.FakeFS, the IFileSystem vtable) on real
    files: playermodels.txt, config.cfg, skill.cfg, MAP_detail.txt, MAP-light.cfg, sentences.txt, delta.lst, titles.txt
  - DELTA_Load on the real delta.lst (every description of the game)
  - DT_ParseDetailList and DetailTexture_LoadMap on the map's real MAP_detail.txt (from the language archive, and from
    the disc through CreateFile/ReadFile)"""
import os, struct, sys
from w10env import *
import w10env as _w10
def run(m, c, rng):
    """w10env.run with no silent truncation: whole-map loads need more than difftest's default 50M instructions, and
    a call that stops at the limit is an error here, not a result"""
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    M.FATAL.clear()
    try: bad = _w10.run(m, c, rng)
    finally: m.__dict__.pop("limit", None); m.strict = old   # back to difftest's default limit
    M.check_fatal()                  # (a Sys_Error on real data is an error, whatever the comparison says)
    return bad
from w3lib import cstr
import realmap_p4 as M
import test_model_w10 as T
import test_model_real_p4 as R
import realmap_p4 as M
CASES = []
BSP = R.BSP
def xpr_names():
    d = M.mapfile(M.XPR_NAME)
    if not d: return set()
    n = struct.unpack_from('<I', d, 12)[0]; out = set()
    for i in range(n):
        no, ro = struct.unpack_from('<II', d, 16 + 8 * i)
        out.add(d[12 + no:12 + no + 64].split(b'\0')[0].lower())
    return out
XPR = xpr_names() if BSP else set()
def texture_stubs(s, u, world=False):
    """Mod_LoadTextures' callees: XPR_FindTexture answers from the map's real .xpr tag table, GL_LoadXboxTexture
    counts; no .wad on the disc (a texture not in the bundle is dropped). world: _world already stubs 0AC240 and free"""
    if not world: s.add(0x0AC240, [], st0=0.0); s.add(0x22C609, ['s0'])
    s.add(0x03F160, ['edi$'], eax=0)
    def xpr(uc, regs, esp): return 1 if cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]).lower() in XPR else 0
    s.add(0x0C4C20, ['edi', 's0$'], retn=4, fn=xpr)
    k = {'n': 0}
    def glx(uc, regs, esp): k['n'] += 1; return 100 + k['n']
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], fn=glx)
    s.add(0x014040, ['s0$', 's1']); s.add(0x0AFD60, ['ecx$']); s.add(0x0B02F0); s.add(0x0B00C0)
    s.add(0x0B0130, ['ecx$', 's0'], eax=0)                        # no .wad on the disc: a texture not in the bundle is dropped
    s.add(0x043CF0, ['eax', 's0$'], eax=3); s.add(0x043790, ['ecx', 's0'], eax=0)
    s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7*16', 's8'], eax=7)
    wr(u, 0x551988, 'ii', 1, 0); wr(u, 0x3773B8, 'f', 0.0)
def _textures(r, u):
    s = T._base(r, u, 1); R.kernel_locks(u)
    texture_stubs(s, u)
    wr(u, 0x723268, 'i', 3); wr(u, 0x551980, 'I', AUX + 0xA000); u.mem_write(AUX + 0xA000, wadkey() + b'\0')
    M.setup(u)
    d = R.lump_of(2); u.mem_write(R.BIG, d); wr(u, LUMP, 'ii', 0, len(d)); wr(u, G_MODBASE, 'I', R.BIG)
    return [LUMP]
def wadkey():
    """the worldspawn "wad" value of the map's entity lump (what Mod_LoadEntities leaves in wadpath)"""
    import re
    m = re.search(rb'"wad"\s*"([^"]*)"', R.lump_of(0))
    return m.group(1) if m else b''
TX_OUT = [(MOD, 0x188, 'bytes'), (HEAP, M.HEAP_SIZE, 'bytes'), logout(80), (0x552324, 8, 'bytes'), (0x723268, 4, 'bytes'), (0x377784, 8, 'bytes'), (0x551D6C, 4, 'bytes'), (0x551988, 8, 'bytes'), (R.BIG, 0x1000, 'bytes')]
if BSP and XPR:
    CASES.append(dict(orig=0x0491F0, new='Mod_LoadTextures', args=_textures, orig_regs={'eax': 0}, out=TX_OUT, n=1, run=run, insns=True, label=M.MAP))

# ---- COM_LoadFile / DELTA_Load through the engine's file system
import test_delta_w40 as D40
from w34util import FakeFS, HEAP_OUT
from w38util import Heap38
from w14util import Strs
FILES = {}
if BSP:
    for arch, name, key in [(M.ARCH, 'playermodels.txt', 'playermodels.txt'), (M.ARCH, 'config.cfg', 'config.cfg'),
                            (M.ARCH, 'skill.cfg', 'skill.cfg'), (M.ARCH, M.DETAIL_NAME, 'detail.txt'),
                            (M.ARCH, '%s-light.cfg' % M.MAP, 'light.cfg'),
                            (M.ARCH, 'sound\\sentences.txt', 'sound/sentences.txt'), ('FrontEnd.SXWad', 'delta.lst', 'delta.lst'),
                            ('FrontEnd.SXWad', 'titles.txt', 'titles.txt')]:
        d = R.real(arch, name)
        if d: FILES[key] = d
BIGH = 0x8000
def _loadfile(r, u):
    s = Strs(u); st = D40.stubs(u); Heap38(st, u)
    FakeFS(st, u, files=FILES)
    wr(u, 0x3785FC, 'I', D40.HOOK); st.add(D40.HOOK, [])
    for a, v in [(0x0C8EE0, 0x1100), (0x0C8FA0, 0x1200), (0x0C8E90, 0x1300), (0x0C9130, 0x1400)]:
        st.add(a, ['eax', 'ebx', 's0'], eax=D40.D + v)
    wr(u, 0x747DA0, 'I', 0x5555); wr(u, 0x748520, 'I', D40.D + 0x1500); wr(u, 0x74852C, 'i', 0x100)
    wr(u, D40.P, 'i', 0x77)
    return [s.add(r.choice(sorted(FILES))), r.choice([5, 5, 5, 0, 1]), D40.P]
def _forme(r, u):
    s = Strs(u); st = D40.stubs(u); Heap38(st, u)
    FakeFS(st, u, files=FILES)
    wr(u, 0x3785FC, 'I', D40.HOOK); st.add(D40.HOOK, []); wr(u, D40.P, 'i', 0x77)
    return [s.add(r.choice(sorted(FILES))), D40.P]
def _delta(r, u):
    s = Strs(u); st = D40.stubs(u); Heap38(st, u); D40.mkdefs(r, u, s, 6); D40.mkdeflist(r, u, s); wr(u, 0x5518F4, 'i', 0)
    FakeFS(st, u, files={'delta.lst': FILES['delta.lst']})
    wr(u, 0x3785FC, 'I', D40.HOOK); st.add(D40.HOOK, [])
    wr(u, D40.P, 'I', 0x4444)
    return [s.add(r.choice(['entity_state_t', 'entity_state_player_t', 'custom_entity_state_t', 'usercmd_t', 'weapon_data_t', 'clientdata_t', 'event_t'])), D40.P, s.add('delta.lst')]
if FILES:
    CASES += [
        dict(orig=0x03FD30, new='COM_LoadFileForMe', args=_forme, ret='eax', out=[(D40.P, 4, 'bytes'), HEAP_OUT(0x18000), D40.PBUF_OUT, logout(30)], n=3 * len(FILES)),
        dict(orig=0x045DA0, new='DELTA_Load', args=_delta, ret='eax', out=[(D40.P, 4, 'bytes'), HEAP_OUT(0x18000), D40.PBUF_OUT, logout(30)], n=21),
    ]

# ---- the detail-texture list: the real d:\shared\MAP_detail.txt in test_detail_load_w50's harness
import test_detail_load_w50 as DL
def _real_text(r, eof=True):
    return FILES['detail.txt'] + b'\xff\0'                  # as the loaders terminate it (0xFF, then the harness's 0)
def _with_real(fn):
    def args(r, u):
        old = DL.text; DL.text = _real_text
        try: return fn(r, u)
        finally: DL.text = old
    return args
def _parse_real(r, u):
    a = _with_real(DL._parse)(r, u)
    u.mem_write(DL.TXT, FILES['detail.txt'] + b'\xff\0')      # (_parse writes text(r, False): the whole file)
    return a
def _loadmap_real(r, u):
    a = _with_real(DL._lm2)(r, u)
    u.mem_write(DL.NAMEBUF, M.MAP.encode() + b'\0')
    return [DL.NAMEBUF]
if 'detail.txt' in FILES:
    CASES += [
        dict(orig=0x0139A0, new='DT_ParseDetailList', args=_parse_real, out=[(0x552F68, 16, 'bytes'), (DL.VARR, 0x20, 'bytes'), logout(4)] + DL.HEAPOUT, n=20, insns=True, label=M.MAP),
        dict(orig=0x013C60, new='DetailTexture_LoadMap', args=_loadmap_real, out=[(0x552F50, 0x28, 'bytes'), (DL.HEADS, 0x80, 'bytes'), (DL.WAD + 0x230, 0x18, 'bytes'), logout(12)] + DL.HEAPOUT, n=60),
    ]

# ---- GL_BuildLightmaps on the map: the map loaded by the original (Mod_LoadBrushModel, in the setup), then the
# lightmap pages built from the real light samples (the .xpr's "lightmapsN" answered -1, so every page is built):
# AllocBlock, BuildSurfaceDisplayList and R_BuildLightMap run for real; the GL calls are stubs (test_gl_rlmap_w31)
import w9util
from difftest import RET as _RET
def call(u, addr, args, regs=None):
    """w9util.call for a whole-map load (more instructions), checked: it must have returned"""
    from unicorn.x86_const import UC_X86_REG_EIP
    import unicorn
    orig = unicorn.Uc.emu_start
    def emu(self, b, e, timeout=0, count=0): return orig(self, b, e, timeout=600_000_000, count=4_000_000_000)
    unicorn.Uc.emu_start = emu
    try: v = w9util.call(u, addr, args, regs)
    finally: unicorn.Uc.emu_start = orig
    if u.reg_read(UC_X86_REG_EIP) != _RET: raise RuntimeError('setup call %06X did not return' % addr)
    return v
from w22env import qgl, QFAKE
import test_gl_rlmap_w31 as LM
XHEAP = 0x0D000000                     # the lightmap pages need 8 MB: a second heap above the scratch area
def _lightmaps(r, u):
    try: u.mem_map(XHEAP, 0xE00000)
    except Exception: pass
    s = T._world(r, u); R.kernel_locks(u); M.setup(u)
    # the whole map with its textures (as test_brushtex_real_p4): without them, sky and water surfaces get lightmaps
    # too, and cs_miami's pages run out (AllocBlock: full)
    texture_stubs(s, u, world=True); wr(u, 0x723268, 'i', 3); wr(u, 0x551980, 'I', 0)
    u.mem_write(R.BIG, R.BSP)
    from unicorn.x86_const import UC_X86_REG_FPCW, UC_X86_REG_FPSW, UC_X86_REG_FPTAG
    u.reg_write(UC_X86_REG_FPCW, 0x027F); u.reg_write(UC_X86_REG_FPSW, 0); u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)   # as difftest's calls
    call(u, 0x04ABE0, [MOD], {'ecx': R.BIG})                     # the original loads the map (as in Mod_LoadBrushModel's case)
    if M.heap_used(u) > M.HEAP_SIZE: raise RuntimeError('the map needs %X bytes of hunk' % M.heap_used(u))
    wr(u, 0x0C00FFF4, 'I', XHEAP); u.mem_write(XHEAP, b'\0' * 0x900000)
    qgl(s, u, ['glBindTexture', 'glTexParameterf', 'glTexImage2D'])
    s.add(QFAKE + 0x800, ['s0', 's1', 's2', 's3', 's4', 's5'], retn=24); wr(u, 0x6A88D8, 'I', 0)
    s.add(QFAKE + 0x900, ['s0'], retn=4); wr(u, 0x5519AC, 'I', QFAKE + 0x900)
    s.add(0x02C200, ['edi'], fn=LM.stub_by_index); s.add(0x048F30, ['eax', 's0', 's1']); s.add(0x0C86F0, ['esi', 'edi'])
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], eax=-1); s.add(0x0C2FE0, ['s0$', 's1', 's2'])
    s.add(0x04FD80, ['s0', 'eax', 's1']); s.add(0x196160, ['s0'])
    u.mem_write(LM.PREC, b'\0' * 0x800); wr(u, LM.PREC + 4, 'I', MOD)
    for t in range(128): wr(u, 0x6D5B80 + 512 * t, 'i', 0)
    wr(u, 0x6E7A04, 'i', 0); wr(u, 0x377788, 'i', 200); wr(u, 0x3775B4 + 0xC, 'f', 0.0)
    wr(u, 0x3775DC, 'i', 0); wr(u, 0x37778C, 'i', 1); wr(u, 0x377790, 'ii', 0x835E, 0x835F)
    wr(u, 0x3729B8, 'i', 0x835E); wr(u, 0x372A24, 'i', 9); wr(u, 0x372A28, 'ii', 11, 12)
    wr(u, 0x372954, 'f', 0.0); wr(u, 0x372A20, 'i', -1); wr(u, 0x55199C, 'I', 0)
    wr(u, 0x5520B4, 'i', 1); wr(u, 0x37A5B8, 'i', 0); wr(u, 0x5520A8, 'i', 20)
    wr(u, 0x371CA8 + 0xC, 'f', 0.0); wr(u, 0x6E6380, 'i', 0)
    return []
LM_OUT = [(XHEAP, 0x900000, 'bytes'), (HEAP, M.HEAP_SIZE, 'bytes'), (0x6E7A04, 12, 'bytes'), (0x377788, 4, 'bytes'), (0x3729AC, 4, 'bytes'),
          (0x55199C, 4, 'bytes'), (0x723268, 4, 'bytes'), (0x6D5B80, 512 * 128, 'bytes'), (0x6E7800, 512, 'bytes'), logout(0x60)]
if BSP:
    CASES.append(dict(orig=0x0529C0, new='GL_BuildLightmaps', args=_lightmaps, out=LM_OUT, n=1, run=run, insns=True, label=M.MAP))

# ---- GL_LoadXboxTexture on the map .xpr's real texture headers: ExportPrecacheList_Find answers from the bundle's real
# tag table (the header of each texture in the bundle's system-memory part, as CXBPackedResource_Create leaves it),
# D3DTexture_GetLevelDesc is the original D3D code decoding the real Format / Size words (not a stub)
import test_xgl_w46 as XG
from w3lib import Stubs
XPRDATA = M.mapfile(M.XPR_NAME) if BSP else None
SYSMEM = 0x0CB00000                                  # the bundle's system-memory part (headers + tag table)
def _xpr_tags():
    n = struct.unpack_from('<I', XPRDATA, 12)[0]; out = []
    for i in range(n):
        no, ro = struct.unpack_from('<II', XPRDATA, 16 + 8 * i)
        out.append((XPRDATA[12 + no:12 + no + 64].split(b'\0')[0], ro))
    return out
TAGS = _xpr_tags() if XPRDATA else []
TAGOF = {n.lower(): o for n, o in TAGS}
def _lxt_real(r, u):
    s = Stubs(u); XG.rnd_tex(r, u); XG.rnd_glt(r, u)
    hdr = struct.unpack_from('<I', XPRDATA, 8)[0]
    u.mem_write(SYSMEM, XPRDATA[12:hdr])            # sysmem = the file after the 12-byte XPR header (as Create reads it)
    def find(uc, regs, esp):
        nm = cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]).lower()
        return SYSMEM + TAGOF[nm] if nm in TAGOF else 0
    s.add(0x0C4C20, ['edi', 's0$'], retn=4, fn=find)
    s.add(0x0C2FE0, ['s0$', 's1', 's2'])
    wr(u, 0x5520B4, 'i', 1); wr(u, 0x37A5B8, 'i', 0); wr(u, 0x5520A8, 'i', 10)
    wr(u, 0x551E74, 'B', 0); wr(u, 0x3A3FE0, 'i', -1); wr(u, 0x45281C, 'i', 0)
    wr(u, 0x551D98, 'i', 100); wr(u, 0x3729B0, 'ii', r.choice([0x2600, 0x2703]), r.choice([0x2600, 0x2601]))
    name = r.choice(TAGS)[0] if r.random() < 0.95 else b'not_in_the_bundle'
    u.mem_write(SCRATCH + 0x200, name + b'\0')
    return [SCRATCH + 0x200, r.choice([0, 1]), r.choice([0, 1, 4, 5]), r.randrange(8), r.randrange(8)]
if TAGS:
    CASES.append(dict(orig=0x0725E0, new='GL_LoadXboxTexture', args=_lxt_real, out=XG.LOUT + [(SYSMEM, 0x2000, 'bytes')], ret='eax', n=400))
