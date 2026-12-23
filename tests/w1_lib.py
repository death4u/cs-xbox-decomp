"""w1_lib.py: builders for engine world/physics tests (edicts, brush models, BSP trees, area nodes, call recorders)."""
from difftest import SCRATCH
import struct, math
EDICT_SIZE = 0x318
SV_MODELS, SV_WORLDMODEL, SV_EDICTS, SV_TIME, GV_TIME = 0x620110, 0x5EF8F0, 0x62B420, 0x5EF7D0, 0x63B000
PR_STRINGS, GROUPOP, AREANODES, NUMAREANODES, ENTITY_IFACE = 0x3791EC, 0x551ECC, 0x5E0F80, 0x5E1380, 0x5EF1A0
LOGP = SCRATCH + 0xFFF0      # recorder write pointer
LOG = SCRATCH + 0xE000       # recorder log (up to 0x1FF0 bytes)
STUBS = SCRATCH + 0xFE00
def f2i(x): return struct.unpack('<I', struct.pack('<f', x))[0]
def wr_f(u, a, *v): u.mem_write(a, struct.pack('<%df' % len(v), *v))
def wr_i(u, a, *v): u.mem_write(a, struct.pack('<%di' % len(v), *v))
def wr_u(u, a, *v): u.mem_write(a, struct.pack('<%dI' % len(v), *[x & 0xFFFFFFFF for x in v]))
def rd_u(u, a): return struct.unpack('<I', bytes(u.mem_read(a, 4)))[0]
# entvars offsets (edict-relative)
V = 0x80
O = dict(classname=V, origin=V + 8, oldorigin=V + 0x14, velocity=V + 0x20, basevelocity=V + 0x2C, angles=V + 0x50,
         avelocity=V + 0x5C, modelindex=V + 0xB4, model=V + 0xB8, absmin=V + 0xC4, absmax=V + 0xD0, mins=V + 0xDC,
         maxs=V + 0xE8, size=V + 0xF4, ltime=V + 0x100, nextthink=V + 0x104, movetype=V + 0x108, solid=V + 0x10C,
         skin=V + 0x110, aiment=V + 0x194, owner=V + 0x198, groundentity=V + 0x19C, flags=V + 0x1A4, groupinfo=V + 0x240)
def recorder(u, nargs, idx=0):
    """a cdecl stub that appends its nargs dword arguments to LOG; returns its address"""
    a = STUBS + idx * 0x40
    code = b'\xA1' + struct.pack('<I', LOGP)
    for i in range(nargs):
        code += bytes([0x8B, 0x4C, 0x24, 4 + 4 * i]) + bytes([0x89, 0x48, 4 * i])
    code += bytes([0x83, 0xC0, 4 * nargs]) + b'\xA3' + struct.pack('<I', LOGP) + b'\xC3'
    u.mem_write(a, code); wr_u(u, LOGP, LOG)
    return a
def rand_planes(r, u, at, n, axial_only=False):
    for i in range(n):
        t = r.randrange(3 if axial_only else 6)
        if t < 3: nrm = [0.0, 0.0, 0.0]; nrm[t] = 1.0
        else:
            nrm = [r.uniform(-1, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in nrm)) or 1; nrm = [x / l for x in nrm]
        sb = sum(1 << j for j in range(3) if nrm[j] < 0)
        u.mem_write(at + 0x14 * i, struct.pack('<4fBBxx', *nrm, r.uniform(-300, 300), t, sb))
def rand_clip_hull(r, u, hull, cn, pl, n=30):
    """a random clipping hull: hull_t at `hull`, clipnodes at cn, 24 planes at pl"""
    rand_planes(r, u, pl, 24)
    nodes = []
    for i in range(n):
        ch = [r.randrange(i + 1, n) if i + 1 < n and r.random() < 0.7 else r.choice([-1, -1, -2, -2, -3]) for _ in range(2)]
        nodes.append(struct.pack('<ihh', r.randrange(24), *ch))
    u.mem_write(cn, b''.join(nodes))
    u.mem_write(hull, struct.pack('<IIii6f', cn, pl, 0, n - 1, *[r.uniform(-32, 0) for _ in range(3)], *[r.uniform(0, 32) for _ in range(3)]))
def brush_model(r, u, at, cn, pl, typ=0):
    """model_t at `at` with 4 random clip hulls sharing clipnodes/planes"""
    u.mem_write(at, b'\0' * 0x170)
    wr_i(u, at + 0x44, typ)
    rand_clip_hull(r, u, at + 0xD0, cn, pl)
    for h in range(1, 4):
        u.mem_write(at + 0xD0 + 0x28 * h, bytes(u.mem_read(at + 0xD0, 0x10)) + struct.pack('<6f', *[r.uniform(-32, 0) for _ in range(3)], *[r.uniform(0, 32) for _ in range(3)]))
def bsp_tree(r, u, model, nodes, leafs, planes, nnodes=25, nleafs=30):
    """a random render BSP tree (mnode_t/mleaf_t) for sv.worldmodel; returns nothing"""
    rand_planes(r, u, planes, 16)
    for i in range(nnodes):
        ch = []
        for _ in range(2):
            if i + 1 < nnodes and r.random() < 0.6: ch.append(nodes + 0x34 * r.randrange(i + 1, nnodes))
            else: ch.append(leafs + 0x3C * r.randrange(nleafs))
        u.mem_write(nodes + 0x34 * i, struct.pack('<ii6fIIII', 0, 0, *[0.0] * 6, 0, planes + 0x14 * r.randrange(16), *ch) + b'\0' * 4)
    for i in range(nleafs):
        u.mem_write(leafs + 0x3C * i, struct.pack('<i', r.choice([-1, -1, -2, -3])) + b'\0' * 0x38)
    wr_u(u, model + 0x8C, leafs); wr_u(u, model + 0xA4, nodes)
def edict(r, u, at, origin=None, size=None):
    u.mem_write(at, b'\0' * EDICT_SIZE)
    o = origin or [r.uniform(-300, 300) for _ in range(3)]
    s = size or [r.uniform(4, 40) for _ in range(3)]
    mins = [-x / 2 for x in s]; maxs = [x / 2 for x in s]
    wr_f(u, at + O['origin'], *o); wr_f(u, at + O['mins'], *mins); wr_f(u, at + O['maxs'], *maxs)
    wr_f(u, at + O['absmin'], *[o[i] + mins[i] for i in range(3)]); wr_f(u, at + O['absmax'], *[o[i] + maxs[i] for i in range(3)])
    return at
def clear_link(u, a): wr_u(u, a, a, a)
def insert_before(u, l, before):
    prev = rd_u(u, before)
    wr_u(u, l, prev, before); wr_u(u, prev + 4, l); wr_u(u, before, l)
def area_tree(r, u, base=AREANODES, depth=2, mins=(-400, -400, -400), maxs=(400, 400, 400)):
    """area nodes like SV_CreateAreaNode builds, at sv_areanodes; returns list of node addresses"""
    out = []
    def mk(d, mn, mx):
        a = base + 0x20 * len(out); out.append(a)
        clear_link(u, a + 0x10); clear_link(u, a + 0x18)
        if d == depth: wr_i(u, a, -1); wr_u(u, a + 8, 0, 0); return a
        axis = 0 if mx[0] - mn[0] > mx[1] - mn[1] else 1
        dist = (mn[axis] + mx[axis]) * 0.5
        mn2 = list(mn); mx1 = list(mx); mn2[axis] = dist; mx1[axis] = dist
        wr_i(u, a, axis); wr_f(u, a + 4, dist)
        c0 = mk(d + 1, mn2, mx); c1 = mk(d + 1, mn, mx1)
        wr_u(u, a + 8, c0, c1); return a
    mk(0, mins, maxs)
    wr_i(u, NUMAREANODES, len(out))
    return out
def init_box_hull(u):
    """what SV_InitBoxHull leaves in box_hull / box_clipnodes / box_planes / beam_hull"""
    BOX_HULL, BOX_CN, BOX_PL, BEAM_HULL, BEAM_PL = 0x525740, 0x525710, 0x525768, 0x525670, 0x525698
    cn = b''; pl = b''; bpl = b''
    for i in range(6):
        side = i & 1; ch = [0, 0]; ch[side] = -1; ch[side ^ 1] = i + 1 if i != 5 else -2
        cn += struct.pack('<ihh', i, *ch)
        nrm = [0.0] * 3; nrm[i >> 1] = 1.0
        pl += struct.pack('<4fBBxx', *nrm, 0.0, i >> 1, 0); bpl += struct.pack('<4fBBxx', 0, 0, 0, 0, 5, 0)
    u.mem_write(BOX_CN, cn); u.mem_write(BOX_PL, pl); u.mem_write(BEAM_PL, bpl)
    u.mem_write(BOX_HULL, struct.pack('<IIii6f', BOX_CN, BOX_PL, 0, 5, *[0.0] * 6))
    u.mem_write(BEAM_HULL, struct.pack('<IIii6f', BOX_CN, BEAM_PL, 0, 5, *[0.0] * 6))
TRACE_OUT = lambda a: [(a, 0x10, 'bytes'), (a + 0x10, 0x20, 'f32'), (a + 0x30, 8, 'bytes')]
def step_world(r, u, model, cn, pl):
    """a world hull of two floors split at x = x0 (heights h1 for x >= x0, h2 below): all 4 hulls share it"""
    x0, h1, h2 = r.uniform(-50, 50), r.uniform(-40, 40), r.uniform(-40, 40)
    if r.random() < 0.3: h2 = h1
    u.mem_write(pl, struct.pack('<4fBBxx', 1, 0, 0, x0, 0, 0) + struct.pack('<4fBBxx', 0, 0, 1, h1, 2, 0) + struct.pack('<4fBBxx', 0, 0, 1, h2, 2, 0))
    u.mem_write(cn, struct.pack('<ihh', 0, 1, 2) + struct.pack('<ihh', 1, -1, -2) + struct.pack('<ihh', 2, -1, -2))
    for h in range(4): u.mem_write(model + 0xD0 + 0x28 * h, struct.pack('<IIii6f', cn, pl, 0, 2, *[0.0] * 6))
    return x0, h1, h2
def box_model(u, model, cn, pl, mins, maxs, typ=0):
    """a brush model whose 4 clip hulls are the box mins..maxs (layout of SV_InitBoxHull)"""
    u.mem_write(model, b'\0' * 0x170); wr_i(u, model + 0x44, typ)
    c = b''; p = b''
    for i in range(6):
        side = i & 1; ch = [0, 0]; ch[side] = -1; ch[side ^ 1] = i + 1 if i != 5 else -2
        c += struct.pack('<ihh', i, *ch)
        nrm = [0.0] * 3; nrm[i >> 1] = 1.0
        p += struct.pack('<4fBBxx', *nrm, maxs[i >> 1] if side == 0 else mins[i >> 1], i >> 1, 0)
    u.mem_write(cn, c); u.mem_write(pl, p)
    for h in range(4): u.mem_write(model + 0xD0 + 0x28 * h, struct.pack('<IIii6f', cn, pl, 0, 5, *[0.0] * 6))
TRAMP, TRAMP_SAVE, TRAMP_FN = SCRATCH + 0xFD00, SCRATCH + 0xFD40, SCRATCH + 0xFD44
def st0_tramp(u, target, out):
    """code at TRAMP that calls target with the caller's stack arguments and registers, then stores st0 (80 bits) at out"""
    wr_u(u, TRAMP_FN, target)
    code = b'\x8F\x05' + struct.pack('<I', TRAMP_SAVE) + b'\xFF\x15' + struct.pack('<I', TRAMP_FN)
    code += b'\xDB\x3D' + struct.pack('<I', out) + b'\xFF\x35' + struct.pack('<I', TRAMP_SAVE) + b'\xC3'
    u.mem_write(TRAMP, code)
def water_world(r, u, model, cn, pl, cont=-3):
    """world hull: empty above z = hw, water (contents cont) between hf and hw, solid below hf"""
    hf, hw = r.uniform(-60, -20), r.uniform(-10, 60)
    u.mem_write(pl, struct.pack('<4fBBxx', 0, 0, 1, hw, 2, 0) + struct.pack('<4fBBxx', 0, 0, 1, hf, 2, 0))
    u.mem_write(cn, struct.pack('<ihh', 0, -1, 1) + struct.pack('<ihh', 1, cont, -2))
    for h in range(4): u.mem_write(model + 0xD0 + 0x28 * h, struct.pack('<IIii6f', cn, pl, 0, 1, *[0.0] * 6))
    return hf, hw
