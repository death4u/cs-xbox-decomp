"""test_brushtex_real_p4.py (p4): Mod_LoadBrushModel on the whole real map .bsp WITH its textures lump (map: REALMAP,
default de_aztec; tests/realmap_p4.py), original vs C. test_model_real_p4's whole-map case empties the textures lump;
here Mod_LoadTextures runs inside the load with test_load_real_p4's stubs (the bundle's names from the map's real .xpr
tag table, GL_LoadXboxTexture counted), so Mod_LoadTexinfo and Mod_LoadFaces see the real texture list, and the wad
path comes from the map's own entity lump (Mod_LoadEntities runs first). All hunk memory (12 MB) is compared."""
import struct
from w10env import *
from w3lib import cstr
import test_model_w10 as T
import test_model_real_p4 as R
import test_load_real_p4 as L
import realmap_p4 as M
def _brush_tex(r, u):
    s = T._world(r, u); R.kernel_locks(u); M.map_big(u); M.clear_heap(u)
    # Mod_LoadTextures' callees as in test_load_real_p4._textures (0x0AC240 and free are already stubbed by _world)
    s.add(0x03F160, ['edi$'], eax=0)
    def xpr(uc, regs, esp): return 1 if cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]).lower() in L.XPR else 0
    s.add(0x0C4C20, ['edi', 's0$'], retn=4, fn=xpr)
    k = {'n': 0}
    def glx(uc, regs, esp): k['n'] += 1; return 100 + k['n']
    s.add(0x0725E0, ['s0$', 's1', 's2', 's3', 's4'], fn=glx)
    s.add(0x014040, ['s0$', 's1']); s.add(0x0AFD60, ['ecx$']); s.add(0x0B02F0); s.add(0x0B00C0)
    s.add(0x0B0130, ['ecx$', 's0'], eax=0)
    s.add(0x043CF0, ['eax', 's0$'], eax=3); s.add(0x043790, ['ecx', 's0'], eax=0)
    s.add(0x048880, ['s0$', 's1', 's2', 's3', 's4', 's5', 's6', 's7*16', 's8'], eax=7)
    wr(u, 0x551988, 'ii', 1, 0); wr(u, 0x3773B8, 'f', 0.0); wr(u, 0x723268, 'i', 3); wr(u, 0x551980, 'I', 0)
    u.mem_write(M.BIG, M.BSP)
    return [MOD, M.BIG]
OUT = [(MOD, 0x188, 'bytes'), logout(200), (0x552324, 8, 'bytes'), (G_MOD_KNOWN, 0x188 * 6, 'bytes'), (G_MOD_NUMKNOWN, 4, 'bytes'),
       (G_LOADMODEL, 4, 'bytes'), (0x723264, 4, 'bytes'), (0x723268, 4, 'bytes'), (0x377784, 8, 'bytes'), (0x551D6C, 4, 'bytes'),
       (0x551980, 8, 'bytes'), (M.HEAP, M.HEAP_SIZE, 'bytes')]
CASES = []
if M.BSP and L.XPR:
    CASES.append(dict(orig=0x04ABE0, new='Mod_LoadBrushModel', args=_brush_tex, orig_regs={'ecx': 1}, out=OUT, n=1, run=R.run, insns=True, label=M.MAP + ' with textures'))
