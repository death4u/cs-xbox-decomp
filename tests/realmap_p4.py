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
# Sys_Error (0AC090) is a stub that returns in these harnesses; on real data a call means the game would stop there,
# so the real-data cases watch it (setup calls included) and report it as an error instead of comparing on
FATAL = []
def watch_fatal(u, addr=0x0AC090):
    from unicorn import UC_HOOK_CODE
    from unicorn.x86_const import UC_X86_REG_ESP
    import w3lib
    def cb(uc, a, size, ud):
        esp = uc.reg_read(UC_X86_REG_ESP)
        FATAL.append(w3lib.cstr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]).decode('latin1'))
    w3lib._hooks.append(u.hook_add(UC_HOOK_CODE, cb, begin=addr, end=addr))
def check_fatal():
    if FATAL:
        from collections import Counter
        msg = '; '.join('%dx %r' % (n, f) for f, n in Counter(FATAL).most_common(4)); FATAL.clear()
        raise RuntimeError('Sys_Error on real data: ' + msg)
def setup(u):
    """the common part of every whole-file case: the .bsp region, an empty hunk, Sys_Error watched"""
    map_big(u); clear_heap(u); watch_fatal(u)
