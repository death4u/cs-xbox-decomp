from d3dc22 import *
import c2lib
BATCHES, MESHES, WORLD, SURFS = 0x56D594, 0x5693A4, 0x569398, 0x5693C4
MODEL = 0xC0
def textures(e, n=3):
    """texture_t: plain ones and an animated chain with an alternative"""
    t = [e.alloc(0x40) for i in range(n + 2)]; ids = list(range(1, 90)); e.r.shuffle(ids)
    for i, a in enumerate(t): e.w(a, b'wall'); e.wi(a + 0x10, 64, 64, ids[i])
    a, b = t[-2:]; e.w(a, b'+0a\0'); e.w(b, b'+1a\0'); e.wi(a + 0x20, 20, 0, 10, b); e.wi(b + 0x20, 20, 10, 20, a); e.wi(t[0] + 0x30, a if chance(e) else 0); e.wi(0x6E7FA4, 0); return t
def surface(e, s, tx, flags=None, scale=100.0, line=0):
    r = e.r; f = flags if flags is not None else r.choice([0, 0, 0, 2, 0x20, 0x20, 4, 0x10, 0x80] if chance(e, .3) else [0, 2, 0x20, 0x60]); ti = e.alloc(0x28); e.wi(ti + 0x24, r.choice(tx)); n = r.choice([3, 4, 4, 5, 7]) if chance(e, .95) else r.randrange(3); p = e.alloc(0x14); v = e.alloc(28 * n + 4)
    e.wi(s + 8, f); e.wi(s + 0x2C, ti); e.wi(s + 0x24, p); e.wi(s + 0x38, r.randrange(3)); e.wi(p + 8, n); e.wi(p + 0x10, v)
    for i in range(n): e.f(v + 28 * i, *[7.0 if line and k == 1 else r.uniform(-scale, scale) for k in range(3)], r.uniform(-4, 4), r.uniform(-4, 4), r.uniform(0, 1), r.uniform(0, 1))
def model(e, name=None, n=None):
    m = e.alloc(MODEL); e.w(m, (name or '*%d' % e.r.randrange(99)).encode()); n = n if n is not None else e.r.choice([1, 2, 4, 6, 9, 30]); f = e.r.randrange(3); s = e.alloc(0x5C * (f + n)); e.wi(m + 0x70, f, n); e.wi(m + 0xB4, s); tx = textures(e); line = chance(e, .2)
    for i in range(n): surface(e, s + 0x5C * (f + i), tx, line=line)
    e.wi(0x6E7A04, e.r.choice([1000, 1000, 0x20400])); return m
def batches(e, l=None): heapvec(e, BATCHES, l or [struct.pack('<4I', *[e.r.randrange(99) for j in range(4)]) for i in range(e.r.randrange(4))], 16, e.r.choice([0, 0, 40]))
def _build(e): d3d(e); buffers(e); m = model(e); batches(e); a = e.alloc(0x4C); e.wi(0x552BC4, 100, 200); return [m, a]
def meshlist(e, m, own):
    """g_brushMeshes with other models around m; own: the bytes of m's mesh or None"""
    l = []
    for k in sorted({e.r.choice([m - 64, m - 128, m + 64, 5, 0xF0000000]) for i in range(e.r.randrange(5))} | ({m} if own else set())): l.append(struct.pack('<I', k) + (own if k == m else b'\0' * 0x4C))
    heapvec(e, MESHES, l, 0x50, e.r.choice([0, 0, 20]))
def pad(e):
    """the three bytes behind `complete` and the bounds before BrushMesh_Build fills them are copied uninitialized by the original"""
    p, q = e.ru(MESHES + 4), e.ru(MESHES + 8)
    while p and p < q: e.b(p + 0x4D, 0, 0, 0); p += 0x50
def meshbytes(e, first, n):
    a = e.alloc(0x4C); e.wi(a, res(e), res(e) * chance(e, .8)); e.f(a + 8, *[e.r.uniform(0, 90) for i in range(7)], *[e.r.uniform(-90, 0) for i in range(7)]); e.wi(a + 0x40, first, n, chance(e, .8)); return e.rd(a, 0x4C)
def res(e): a = e.alloc(16); e.wi(a, e.r.choice([0x1010001, 0x1090001, 0x1090000, 0x1110000]), 0x2000000, 0); return a
def _pre(e): d3d(e); buffers(e); m = model(e, e.r.choice([None, None, None, None, 'maps/a.bsp', 'maps/A.BSP']), e.r.choice([None, None, None, 0])); batches(e); meshlist(e, m, meshbytes(e, 0, 1) if chance(e, .2) else None); s = e.ru(m + 0xB4) + 0x5C * e.ru(m + 0x70); e.wi(s + 0x24, e.ru(s + 0x24) * chance(e, .85)) if e.ru(m + 0x74) else 0; return [m]
def texsize(e):
    """the bound texture of both units: linear (size in texels) or swizzled"""
    for u in (0, 1):
        e.wi(0x45280C + 4 * u, 3 + u); t = e.alloc(0x20); e.wi(t + 0x10, chance(e, .7)); e.wi(0x452E24 + 0x2C * (3 + u), t); e.wi(0x452E00 + 0x2C * (3 + u), e.r.choice([128, 1024, 64, 0x80000000 + 512]), e.r.choice([128, 256, 0x90000000]))
def _draw(e):
    d3d(e); buffers(e); texsize(e); m = model(e); en = e.alloc(0x74C); e.wi(en + 0x226, e.r.choice([0, 0, 0, 0, 4, 4, 4, 1, 5])); e.wi(en + 0x70C, m); n = e.r.randrange(5); d = [e.r.randrange(1, 40) for i in range(3)]
    batches(e, [struct.pack('<4I', e.r.randrange(90), e.r.choice([0, 3, 30, 31, 6, 6]), e.r.choice(d), e.r.choice([1000, 1001])) for i in range(n + 1)]); meshlist(e, m, meshbytes(e, 1, n) if chance(e, .7) else None); e.wi(DEV + 0x7A0, res(e) * chance(e, .7)); dt = [0, 0, 0x5000, 0x6000]
    e.stub('DT_GetDetailTexture', lambda a: dt[a[0] % 4], fn=lambda e, a: (e.u.mem_write(a[1], struct.pack('<f', 1.5 + a[0])), e.u.mem_write(a[2], struct.pack('<f', 2.5))) if a[0] % 4 > 1 else None); e.stub('DT_ResetTextureStage'); e.stub('R_SetBrushPixelShader'); return [en]
class Tree:
    """builds a red-black tree of the 7.1 library from sorted keys: perfectly balanced, the deepest level red"""
    def __init__(s, e, a, size, flag): s.e, s.size, s.flag = e, size, flag; s.head = e.alloc(size); e.b(s.head + flag - 1, 1, 1); e.wi(s.head, s.head, s.head, s.head); e.wi(a + 4, s.head, 0); s.a = a
    def fill(s, keys, value=None):
        e = s.e; keys = sorted(keys); nodes = []; depth = len(keys).bit_length()
        def mk(l, parent, d):
            if not l: return s.head
            i = len(l) // 2; n = e.alloc(s.size); L = mk(l[:i], n, d + 1); nodes.append(n); R = mk(l[i + 1:], n, d + 1); e.wi(n, L, parent, R, l[i]); e.b(n + s.flag - 1, 0 if d == depth and d > 1 else 1, 0)
            if value: value(n + 0x10, l[i])
            return n
        t = mk(keys, s.head, 1); e.wi(s.head, nodes[0] if nodes else s.head, t, nodes[-1] if nodes else s.head); e.wi(s.a + 8, len(keys)); return nodes
def surfs(e, own=0): t = Tree(e, SURFS, 0x14, 0x11); t.fill({e.r.choice([0x1000, 0xF0000000]) + 0x5C * e.r.randrange(40) for i in range(e.r.choice([0, 1, 3, 7, 12]))} | ({own} if own else set())); return t
def worldsurf(e): gl(e); libc(e); texsize(e); s = e.alloc(0x5C); surface(e, s, textures(e), e.r.choice([0, 0, 0, 0, 2, 0x60, 4, 0x10, 0x80])); e.wi(0x6E7A04, 1000); surfs(e, s if chance(e, .1) else 0); return s
def lim(e, lo, hi, sc=1): e.f(0x552BCC, *[hi] * 3, *[4.5] * 2, *[1.0 * sc] * 2); e.f(0x552BE8, *[lo] * 3, *[-4.5] * 2, 0.0, 0.0)
def _exp(e):
    s = worldsurf(e); lim(e, 1e20, -1e20) if chance(e) else lim(e, -50.0, 50.0)
    if chance(e, .5): e.f(0x552BCC, *[-1e20] * 7, *[1e20] * 7)
    return [s]
def world(e, tex=(), lm=()):
    """g_worldMeshes: some textures, each with some lightmaps with some vertices"""
    def mesh(a, k): heapvec(e, a, [bytes(e.r.randrange(256) for j in range(16)) for i in range(e.r.randrange(4))], 16, e.r.choice([0, 9])); heapvec(e, a + 16, [b'ab'] * e.r.randrange(5), 2, e.r.choice([0, 40]))
    def lights(a, k): Tree(e, a, 0x34, 0x31).fill(set(e.r.sample([999, 1000, 1001, 1002, 1003], e.r.randrange(4))), mesh)
    Tree(e, WORLD, 0x20, 0x1D).fill({e.r.randrange(90) for i in range(e.r.choice([0, 1, 4, 9]))} | set(tex), lights)
def _add(e): s = worldsurf(e); t = e.ru(e.ru(s + 0x2C) + 0x24); world(e, [e.ru(t + 0x18)] if chance(e) else []); lim(e, -100.0, 100.0, 1100); e.f(0x552BCC, *[e.r.uniform(100, 130) for i in range(3)])
    u = 0x2C * (3 + e.ru(0x45281C)); big = [float(e.ru(0x452E00 + u + 4 * k)) if e.ru(e.ru(0x452E24 + u) + 0x10) else 1.0 for k in (0, 1)]; e.f(0x552BE0, *big); return [s]     # as the first pass leaves them: the size of the lightmap texture
def _clear(e): libc(e); surfs(e); return []
def _dtor(e): libc(e); surfs(e); return [SURFS]
def _mdtor(e): libc(e); world(e); return [WORLD]
CASES = [case('BrushMesh_Build', _build, setup_after=gpu_after), case('BrushMesh_Precache', _pre, setup_after=lambda e: (pad(e), gpu_after(e))), case('BrushMesh_Draw', _draw, n=400, setup_after=lambda e: (pad(e), gpu_after(e))),
    case('WorldMeshMap_dtor', _mdtor, n=60), case('SurfaceSet_dtor', _dtor, n=40), case('WorldMesh_ExpandBounds', _exp), case('WorldMesh_ClearSurfaces', _clear, n=40), case('WorldMesh_AddSurface', _add, n=400)]
