"""test_model_real_p4.py (p4): the model loaders of test_model_w10.py run on real disc data, original vs C.
The data comes from the disc image in /home/claude/disc (read-only, never committed): tools/sxwad_extract.py pulls the
files out of the .SXWad archives into /home/claude/sx_extract/ (a cache outside the repo). Cases are skipped (none
run) when the disc is not there.
The map is REALMAP (default de_aztec; tests/realmap_p4.py); tools/real_maps.py runs every map.
  - Mod_LoadEntities on the map's entity lump (the worldspawn "wad" key -> wadpath, eng_com_token)
  - the lump loaders one by one on the map's real lumps (vertexes, planes, edges, surfedges, submodels, clipnodes)
  - Mod_LoadBrushModel on the whole map .bsp (all lumps, all hunk allocations compared)
  - Mod_LoadStudioModel on real player/weapon models, Mod_LoadSpriteModel on real sprites"""
import os, struct, subprocess, sys
import realmap_p4 as M
from w10env import *
import w10env as _w10
def run(m, c, rng):
    """w10env.run with no silent truncation: whole-map loads need more than difftest's default 50M instructions, and
    a call that stops at the limit is an error here, not a result"""
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    M.FATAL.clear()
    try: bad = _w10.run(m, c, rng)
    finally: m.__dict__.pop("limit", None); m.strict = old   # back to difftest's default limit
    if c.get('fatal_ok'): M.FATAL.clear()
    else: M.check_fatal()            # (a Sys_Error on real data is an error, whatever the comparison says)
    return bad
import test_model_w10 as T
import realmap_p4 as M
real = M.real                        # (the map: REALMAP, default de_aztec; tests/realmap_p4.py)
BSP = M.BSP
BIG = M.BIG                          # the whole .bsp (up to 5 MB) in its own region: the bump heap (0x0C400000..) has 12 MB
HEAP_BIG = [(HEAP, M.HEAP_SIZE, 'bytes')]
lump_of = M.lump
def _real_lump(i, esize):
    def args(r, u):
        T._base(r, u); M.setup(u)
        d = lump_of(i)
        u.mem_write(BIG, d); wr(u, LUMP, 'ii', 0, len(d)); wr(u, G_MODBASE, 'I', BIG)
        return [LUMP]
    return args
def _ents(r, u):
    s = T._base(r, u); s.add(0x22C609, ['s0']); M.setup(u)
    wr(u, 0x551980, 'I', 0)
    d = lump_of(0); u.mem_write(BIG, d); wr(u, LUMP, 'ii', 0, len(d)); wr(u, G_MODBASE, 'I', BIG)
    return [LUMP]
def _clipnodes(r, u):
    a = _real_lump(9, 8)(r, u)
    wr(u, MOD + 0x58, 'iI', len(lump_of(1)) // 20, AUX)   # planes (only their address is stored)
    return a
KSTUB = SCRATCH + 0xFF00
def kernel_locks(u):
    """the CRT heap (205390, reached through the texture loads) takes a critical section through the kernel imports
    (IAT slots 0 and 1: RtlEnterCriticalSection, RtlLeaveCriticalSection, stdcall 1 argument): no-ops here"""
    u.mem_write(KSTUB, b'\xc2\x04\x00')
    wr(u, 0x3210C0, 'II', KSTUB, KSTUB)
    t = sym('w10_test_malloc')                       # __nh_malloc (operator new's path) -> the bump heap too
    u.mem_write(0x22D83E, b'\xe9' + struct.pack('<i', t - (0x22D83E + 5))); flush(u, 0x22D83E, 5)
    # XMemAlloc / XMemFree -> the w9 test allocator (else the XAPI heap raises through the kernel imports); code
    # patches persist across cases, so every case that needs them sets them itself
    for a, n in ((0x202E9A, 'w9_test_xmemalloc'), (0x202F3A, 'w9_test_xmemfree')):
        v = sym(n); u.mem_write(a, b'\xe9' + struct.pack('<i', v - (a + 5))); flush(u, a, 5)
def _brush(r, u):
    """the whole map .bsp, but with an empty textures lump (the whole load with the textures is test_brushtex_real_p4;
    with no textures, sky and water faces get the extents check, so cs_miami's "Bad surface extents" Sys_Error
    (which returns here) is expected: fatal_ok): the textures come from the map's .xpr through the CRT
    file functions, which the harness has no file system for (Mod_LoadTexinfo then takes r_notexture_mip)"""
    T._world(r, u); kernel_locks(u); M.setup(u)
    b = bytearray(BSP); struct.pack_into('<i', b, 4 + 8 * 2 + 4, 0)
    u.mem_write(BIG, bytes(b))
    return [MOD, BIG]
REAL_OUT = lambda: mod_out() + HEAP_BIG + [logout(8), (0x552324, 8, 'bytes')]
BR_OUT = [(MOD, 0x188, 'bytes'), logout(8), (0x552324, 8, 'bytes'), (G_MOD_KNOWN, 0x188 * 6, 'bytes'), (G_MOD_NUMKNOWN, 4, 'bytes'), (G_LOADMODEL, 4, 'bytes'), (0x723264, 4, 'bytes')] + HEAP_BIG
CASES = []
if BSP:
    CASES += [
        dict(orig=0x049900, new='Mod_LoadEntities', args=_ents, orig_regs={'esi': 0}, out=REAL_OUT() + [(0x551980, 4, 'bytes'), (0x747DC0, 64, 'bytes')], n=1, run=run, insns=True, label=M.MAP),
        dict(orig=0x0499B0, new='Mod_LoadVertexes', args=_real_lump(3, 12), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04AA60, new='Mod_LoadPlanes', args=_real_lump(1, 20), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x049C20, new='Mod_LoadEdges', args=_real_lump(12, 4), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04A9B0, new='Mod_LoadSurfedges', args=_real_lump(13, 4), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x049AF0, new='Mod_LoadSubmodels', args=_real_lump(14, 64), orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04A600, new='Mod_LoadClipnodes', args=_clipnodes, orig_regs={'eax': 0}, out=REAL_OUT(), n=1, run=run),
        dict(orig=0x04ABE0, new='Mod_LoadBrushModel', args=_brush, orig_regs={'ecx': 1}, out=BR_OUT, n=1, run=run, insns=True, label=M.MAP + ' no textures', fatal_ok=True),
    ]

# ---- COM_Parse over the real entity lump, from random places in it
def _parse(r, u):
    d = lump_of(0) + b'\0'; M.map_big(u)
    u.mem_write(BIG, d); wr(u, 0x5518F4, 'i', 0); wr(u, 0x5518F0, 'i', r.choice([0, 0, 1]))
    return [BIG + r.randrange(len(d))]
# ---- sprites and studio models from the map's archive: every one the entity lump names, the hostage models, and four
# the game always loads (one case per file)
DEFAULT_SPR = ['sprites\\voiceicon.spr', 'sprites\\zerogxplode.spr', 'sprites\\eexplo.spr', 'sprites\\bubble.spr']
DEFAULT_MDL = ['models\\v_awp.mdl', 'models\\w_kevlar.mdl', 'models\\grenade.mdl']
def _have():
    return {e[0].lower(): e[0] for e in M.entries() if e[1] != 0xFFFFFFFF}
HAVE = _have() if BSP else {}
_em, _es = M.entity_models()
STUDIOS = sorted({HAVE[n.lower()] for n in DEFAULT_MDL + _em if n.lower() in HAVE} |
                 {v for k, v in HAVE.items() if k.startswith('models\\hostages\\') and k.endswith('.mdl')} |
                 {v for k, v in HAVE.items() if k.startswith('models\\player\\') and k.endswith('.mdl')}) if BSP else []
SPRITES = sorted({HAVE[n.lower()] for n in DEFAULT_SPR + _es if n.lower() in HAVE}) if BSP else []
MISSING = sorted(n for n in _em + _es if n.lower() not in HAVE)       # named by the entity lump but not in the archive
def _sprite_of(name):
    def args(r, u):
        T._sprite_env(r, u); kernel_locks(u); M.setup(u)
        u.mem_write(BIG, real(M.ARCH, name))
        return [MOD, BIG]
    return args
def _studio_of(name):
    def args(r, u):
        s = T._base(r, u, 0); kernel_locks(u); M.setup(u); s.add(0x0C89E0, ['s0']); s.add(0x1948C0, ['s0'])
        s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8'], eax=r.randrange(1, 100))
        u.mem_write(MOD, name.replace('\\', '/').encode() + b'\0')
        wr(u, 0x3729B4, 'i', r.randrange(3))
        u.mem_write(BIG, real(M.ARCH, name))
        return [MOD, BIG]
    return args
if BSP:
    CASES += [
        dict(orig=0x03EF80, new='eng_COM_Parse', args=_parse, orig_regs={'eax': 0}, ret='eax', out=[(0x747DC0, 0x400, 'bytes'), (0x5518F4, 4, 'bytes')], n=500, run=run),
    ]
    CASES += [dict(orig=0x04B2E0, new='Mod_LoadSpriteModel', args=_sprite_of(n), out=[(MOD, 0x188, 'bytes'), logout(8)] + HEAP_BIG, n=3, run=run, label=n, insns=True)
              for n in SPRITES]
    CASES += [dict(orig=0x0668A0, new='Mod_LoadStudioModel', args=_studio_of(n), out=[(MOD, 0x188, 'bytes'), logout(8), (0x55232C, 8, 'bytes'), (BIG, (len(real(M.ARCH, n)) + 0xFFF) & ~0xFFF, 'bytes')] + HEAP_BIG, n=2, run=run, label=n, insns=True)
              for n in STUDIOS]
