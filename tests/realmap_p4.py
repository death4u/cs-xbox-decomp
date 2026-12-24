"""realmap_p4.py (p4): which map the real-data difftests run on, and its files from the disc.
The map comes from the environment: REALMAP=de_dust2 (default de_aztec). Every *_real_* test reads its data through
here, so one set of tests covers all 22 maps (tools/real_maps.py runs them map by map, one process at a time).
Disc data stays in /home/claude/disc (read-only) and the extract cache /home/claude/sx_extract; never committed."""
import os, sys, struct
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = '/home/claude/sx_extract'
DISC = '/home/claude/disc'
MAP = os.environ.get('REALMAP', 'de_aztec')
ARCH = MAP + '.SXWad'
sys.path.insert(0, ROOT + '/tools')
def real(archive, name):
    """a file from a disc archive (cached); None when the archive or the entry is not there"""
    p = os.path.join(CACHE, archive + '__' + name.replace('\\', '_'))
    if not os.path.exists(p):
        import sxwad_extract
        if not os.path.exists(os.path.join(DISC, archive)): return None
        try: d = sxwad_extract.extract(os.path.join(DISC, archive), name)
        except KeyError: return None
        os.makedirs(CACHE, exist_ok=True)
        open(p, 'wb').write(d)
    return open(p, 'rb').read()
def entries(archive=ARCH):
    import sxwad_extract
    p = os.path.join(DISC, archive)
    return sxwad_extract.read_dir(p)[1] if os.path.exists(p) else []
def mapfile(name):
    """a file of this map's archive"""
    return real(ARCH, name)
BSP = mapfile('maps\\%s.bsp' % MAP)
XPR_NAME = 'd:\\media\\textures\\%s.xpr' % MAP
NAV_NAME = 'D:\\cstrike\\maps\\%s.nav' % MAP
DETAIL_NAME = 'd:\\shared\\%s_detail.txt' % MAP
def lump(i):
    o, l = struct.unpack_from('<ii', BSP, 4 + 8 * i); return BSP[o:o + l]
def entity_models():
    """the studio models and sprites the entity lump names ("model" and the other keys whose value is a .mdl/.spr
    file), in the archive's spelling; brush submodels (*N) are left out"""
    if not BSP: return [], []
    import re
    txt = lump(0).split(b'\0')[0].decode('latin1')
    names = set()
    for k, v in re.findall(r'"([^"]*)"\s*"([^"]*)"', txt):
        v = v.strip().replace('/', '\\').lower()
        if v.endswith('.mdl') or v.endswith('.spr'): names.add(v)
    have = {e[0].lower(): e[0] for e in entries() if e[1] != 0xFFFFFFFF}
    mdl = sorted(have.get(n, n) for n in names if n.endswith('.mdl'))
    spr = sorted(have.get(n, n) for n in names if n.endswith('.spr'))
    return mdl, spr
# a separate region for the whole .bsp (up to 5 MB): the hunk (bump heap from 0x0C400000) then has up to 12 MB
BIG = 0x20000000
BIG_SIZE = 0x00800000
def map_big(u):
    try: u.mem_map(BIG, BIG_SIZE)
    except Exception: pass
HEAP = 0x0C400000
HEAP_SIZE = 0x0D000000 - HEAP
def clear_heap(u):
    """the whole hunk area to zero, so that nothing one side left there can pass for the other side's output"""
    u.mem_write(HEAP, b'\0' * HEAP_SIZE)
def heap_used(u):
    p = struct.unpack('<I', u.mem_read(0x0C00FFF4, 4))[0]
    return p - HEAP if p else 0
