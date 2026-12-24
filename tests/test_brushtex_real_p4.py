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
    s = T._world(r, u); R.kernel_locks(u); M.setup(u)
    L.texture_stubs(s, u, world=True)                 # Mod_LoadTextures' callees (as test_load_real_p4._textures)
    wr(u, 0x723268, 'i', 3); wr(u, 0x551980, 'I', 0)
    u.mem_write(M.BIG, M.BSP)
    return [MOD, M.BIG]
OUT = [(MOD, 0x188, 'bytes'), logout(200), (0x552324, 8, 'bytes'), (G_MOD_KNOWN, 0x188 * 6, 'bytes'), (G_MOD_NUMKNOWN, 4, 'bytes'),
       (G_LOADMODEL, 4, 'bytes'), (0x723264, 4, 'bytes'), (0x723268, 4, 'bytes'), (0x377784, 8, 'bytes'), (0x551D6C, 4, 'bytes'),
       (0x551980, 8, 'bytes'), (M.HEAP, M.HEAP_SIZE, 'bytes')]
CASES = []
if M.BSP and L.XPR:
    CASES.append(dict(orig=0x04ABE0, new='Mod_LoadBrushModel', args=_brush_tex, orig_regs={'ecx': 1}, out=OUT, n=1, run=L.run, insns=True, label=M.MAP + ' with textures'))
