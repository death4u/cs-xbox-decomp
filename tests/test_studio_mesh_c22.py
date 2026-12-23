from d3dc22 import *
BATCHES, MESHES, BONES = 0x56D564, 0x56D574, 0x56D584
def studio(e, parts=None):
    """a studio header: textures, body parts, models with meshes of strips and fans"""
    r = e.r; h = e.alloc(0x6000); top = [h + 0x100]; e.hdr = h
    def sub(n): a = top[0]; top[0] = a + n + 3 & ~3; assert top[0] < h + 0x6000; return a
    nt = r.randrange(1, 4); tx = sub(0x50 * nt); e.wi(h + 0xB4, nt, tx - h); refs = r.randrange(nt, 6); sk = sub(2 * refs); e.wi(h + 0xC8, sk - h); e.h(sk, *[r.randrange(nt) for i in range(refs)])
    for i in range(nt): e.wi(tx + 0x50 * i + 0x40, r.choice([0, 2, 0x40, 0x42]), r.choice([1, 64, 128, 100]), r.choice([1, 64, 256, 50]), r.randrange(1, 90) | r.randrange(3) << 16)
    np = parts if parts is not None else r.choice([0, 1, 1, 2, 3]); bp = sub(0x4C * np); e.wi(h + 0xCC, np, bp - h); big = chance(e, .2); e.nmodels = []; e.tris = []
    for p in range(np):
        nm = r.choice([0, 1, 1, 2]) if parts is None else r.randrange(1, 3); m = sub(0x70 * nm); e.wi(bp + 0x4C * p + 0x40, nm, 1, m - h); e.nmodels.append(nm)
        for k in range(nm):
            a = m + 0x70 * k; nv = 40 if big else r.randrange(3, 9); nb = 25 if big else 3; ns = r.randrange(0, 4); flat = chance(e, .1); far = chance(e, .02)
            vb = sub(nv); e.b(vb, *[r.randrange(nb) + (230 if far else 0) for i in range(nv)]); ve = sub(12 * nv); no = sub(12 * nv); me = sub(20 * ns); e.f(ve, *[7.0 if flat and i % 3 == 1 else r.uniform(-50, 50) for i in range(3 * nv)]); e.f(no, *[r.uniform(-1, 1) for i in range(3 * nv)])
            e.wi(a + 0x48, ns, me - h); e.wi(a + 0x50, nv, vb - h, ve - h, nv); e.wi(a + 0x64, no - h)
            for q in range(ns):
                cmds = []
                for z in range(r.randrange(0, 4)):
                    n = r.choice([1, 2, 3, 4, 5, 6] + [30] * big); cmds.append(r.choice([n, -n]))
                    for w in range(n): t = [r.randrange(nv), r.randrange(nv if chance(e, .3) else 2), r.randrange(-3, 130) if chance(e, .5) else 5, r.randrange(-3, 90) if chance(e, .3) else 9]; cmds += t; e.tris.append(t)
                c = sub(2 * len(cmds) + 2); e.h(c, *cmds, 0); e.wi(me + 20 * q, 0, c - h, r.randrange(refs))
    return h
_keyblocks = []
def libc(e):
    """malloc / free; remembers the blocks of the vertex key vector (allocated by its InsertN, 19A210): the two bytes after `texture` are
    padding that the original copies uninitialized, keypad() clears them on both sides"""
    e.blocks = []
    if e.side == 'orig': _keyblocks.clear()
    def al(a):
        n = len(e.blocks); e.blocks.append((e.alloc(a[0]), a[0])); ret = e.ru(e.u.reg_read(UC_X86_REG_ESP))
        if e.side == 'orig' and 0x19A210 <= ret < 0x19A210 + 646: _keyblocks.append(n)
        return e.blocks[-1][0]
    e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], al); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')])
def keypad(e):
    for p, n in [e.blocks[i] for i in _keyblocks] + getattr(e, 'keys0', []):
        for q in range(p, p + n - 19, 20): e.h(q + 10, 0)
def bounds(e, a, wide=False):
    """studiomesh_t with bounds, some of them without extent"""
    hi = [50, 50, 50, 2, 2]; e.f(a + 8, *[x if wide else e.r.uniform(-x, x) if chance(e, .3) else x for x in hi]); e.f(a + 0x1C, *[-x if wide else e.r.uniform(-x, x) if chance(e, .3) else -x for x in hi])
    if not wide and chance(e, .5): k = e.r.randrange(5); e.f(a + 0x1C + 4 * k, e.rf(a + 8 + 4 * k) - e.r.choice([0, 1, 1]) * (0.0 if chance(e) else 5e-8 if k > 2 else 0.0))
    return a
def _expand(e):
    h = studio(e, 2); m = e.alloc(0x38); p = e.r.randrange(2)
    if chance(e): e.f(m + 8, *[-1e20] * 5, *[1e20] * 5)
    else: bounds(e, m)
    return [h, p, e.r.randrange(e.nmodels[p]), m]
def globs(e):
    heapvec(e, BATCHES, [struct.pack('<6I', *[e.r.randrange(99) for j in range(6)]) for i in range(e.r.randrange(4))], 24, e.r.choice([0, 0, 40])); heapvec(e, BONES, [struct.pack('<I', e.r.randrange(30)) for i in range(e.r.randrange(4))], 4, e.r.choice([0, 0, 200]))
def _model(e):
    libc(e); h = studio(e, 2); p = e.r.randrange(2); m = e.r.randrange(e.nmodels[p]); globs(e); v = [e.alloc(16) for i in range(4)]; le = e.alloc(4); e.wi(le, v[2])
    ks = sorted({(*e.r.choice(e.tris), e.r.randrange(3), e.r.randrange(4)) for i in range(e.r.choice([0, 0, 20]))}) if e.tris else []; num = list(range(len(ks))); e.r.shuffle(num); keys = [0] * len(ks)
    for i, k in zip(num, ks): keys[i] = struct.pack('<5hxxIi', *k, i)
    c = e.r.choice([0, 0, 200]); e.keys0 = [(heapvec(e, v[2], keys, 20, c), max(c, len(keys)) * 20)]; heapvec(e, v[3], [struct.pack('<I', i) for i in num], 4); heapvec(e, v[0], [b'v' * 12] * len(ks), 12, e.r.choice([0, 0, 200])); heapvec(e, v[1], [b'\1\0'] * e.r.randrange(5), 2, e.r.choice([0, 0, 900]))
    return [p, h, m, bounds(e, e.alloc(0x38)), v[0], v[1], v[2], le, v[3]]
def entry(e, p, m, h, b=0, n=0): a = e.alloc(0x44); e.wi(a, p, m, h); bounds(e, a + 0xC, True); e.wi(a + 0xC, 0, 0); e.wi(a + 0x3C, b, n); return e.rd(a, 0x44)
def meshes(e, h, own):
    ks = {(e.r.randrange(4), e.r.randrange(3), e.r.choice([h - 64, h + 64, 5, 0xF0000000])) for i in range(e.r.randrange(6))} | set(own); return [entry(e, *k) for k in sorted(ks)]
def _build(e):
    d3d(e); buffers(e); libc(e); h = studio(e); globs(e); own = [(p, m, h) for p, n in enumerate(e.nmodels) for m in range(n) if chance(e, .5)] if chance(e, .4) else []; l = meshes(e, h, own); heapvec(e, MESHES, l, 0x44, e.r.choice([0, 0, 40])); e.wi(0x552BBC, 100, 200); return [h]
def res(e): a = e.alloc(16); e.wi(a, e.r.choice([0x1010001, 0x1090001, 0x1090000, 0x1110000]), 0x2000000, 0); return a
def _draw(e):
    d3d(e); r = e.r; h = e.alloc(16); nb = r.randrange(0, 5); bat = []; bones = []
    for i in range(nb + 2): n = r.choice([0, 3, 5, 14, 15, 20]); bat.append(struct.pack('<6I', r.randrange(1, 60) | r.randrange(3) << 16, r.choice([0, 2, 0x40, 0x42, 1]), r.randrange(50), r.choice([0, 3, 30, 31]), len(bones), n)); bones += [r.randrange(128) for _ in range(n)]
    heapvec(e, BATCHES, bat, 24); heapvec(e, BONES, [struct.pack('<I', b) for b in bones], 4); own = [(1, 1, h)] if chance(e, .85) else []; ks = sorted({(r.randrange(4), r.randrange(3), r.choice([h - 64, h + 64, 5, 0xF0000000])) for i in range(r.randrange(6))} | set(own)); l = []
    for k in ks: x = bytearray(entry(e, *k, 1, nb)); struct.pack_into('<II', x, 0xC, res(e), res(e) * chance(e, .8)); l.append(bytes(x))
    heapvec(e, MESHES, l, 0x44); e.wi(0x69DFC4, r.choice([0, 0, 0, 2])); e.wi(DEV + 0x7A0, res(e) * chance(e, .7)); e.wi(0x5D34D0, r.choice([0, 1])); e.f(0x5BDA70, *range(1, 9)); e.f(0x69DFC0, r.uniform(0, 255)); e.f(0x6A384C, r.uniform(0, 255)); e.f(0x6E7AE0, *vec(e, 1)); e.f(0x69DFE0, *vec(e, 1)); n = r.randrange(4); e.wi(0x6A3844, n)
    for i in range(3): a = e.alloc(12); e.f(a, *vec(e)); e.wi(0x69DFD0 + 4 * i, a); e.f(0x6A0800 + 4 * i, r.uniform(0, 9999)); e.wi(0x6A3860 + 12 * i, *[r.randrange(1024) for j in range(3)])
    e.f(0x6A61E0, *[r.uniform(-99, 99) for i in range(12 * 128)]); return [r.choice([1, 1, 1, 1, 1, 0, 3]), r.choice([1, 1, 1, 1, 1, 0, 2]), h]
CASES = [case('StudioMesh_ExpandBounds', _expand), case('StudioMesh_BuildModel', _model, n=300, setup_after=keypad), case('StudioMesh_Build', _build, setup_after=lambda e: (keypad(e), gpu_after(e))), case('StudioMesh_Draw', _draw)]
