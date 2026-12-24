"""test_studiohull_real_p4.py (p4, round 3): hit-box hulls and traces against them on the real player models of a map
(REALMAP, default de_aztec), original vs C bit for bit. Each model is loaded by the original Mod_LoadStudioModel (as
test_model_real_p4). The bones come from the game DLL's original SV_StudioSetupBones (132680) on both sides, wired
as the engine wires it (the original Server_GetBlendingInterface, Mod_Extradata answering the loaded header). The C
SV_StudioSetupBones is not compared here: test_animation_c22 shows it agrees within 3e-5 only (the C's acos / sin
round to double), by design. Compared:
  - Mod_HullForStudio: every sequence of the model, frames 0-255, yaw any, pitch small, origins anywhere, sizes 0 and
    the player hulls' halves, with and without the shield box: all hulls, planes and hit groups
  - SV_RecursiveHullCheck through each hit box hull of the original's result: bullets toward the model's bones from
    around it, rays grazing the boxes, axis-aligned rays."""
import struct, random, os, math
from w10env import *
import test_model_w10 as T
import test_model_real_p4 as R
import realmap_p4 as M
from difftest import REG
from w3lib import Stubs, wr
G_HULL, G_PLANES, G_CLIP, G_HITGROUP, G_API, G_CACHEVAL, G_BONES, G_ROT = 0x4C9558, 0x4C3538, 0x4A48A0, 0x4C7148, 0x378CAC, 0x378AD4, 0x6A61E0, 0x6A61A0
A = SCRATCH + 0x100; API = SCRATCH + 0x800; NH = SCRATCH + 0x9000; TR = SCRATCH + 0x400; P1 = SCRATCH + 0x300; P2 = SCRATCH + 0x310
HULL_OUT = [(G_HULL, 0x28 * 128), (G_PLANES, 0x78 * 128), (G_HITGROUP, 4 * 128), (NH, 4)]
SIZES = [(0, 0, 0), (16, 16, 36), (32, 32, 32), (16, 16, 18)]
def f32(x): return struct.unpack('<f', struct.pack('<f', x))[0]
def load(m, name):
    """the model loaded by the original at MOD / BIG; the blending interface wired"""
    r = random.Random(1); m.reset()
    a = R._studio_of(name)(r, m.u)
    m.call(0x0668A0, a)
    M.check_fatal()
    u = m.u; s = Stubs(u)
    s.add(0x048D60, ['s0'], eax=R.BIG)                           # Mod_Extradata: the loaded header
    u.mem_write(API, struct.pack('<4I', 0, 0, 0, 0x048D60))      # server_studio_api_t: Mod_Extradata
    m.call(0x131B20, [1, A, API, G_ROT, G_BONES])               # Server_GetBlendingInterface (the original)
    wr(u, G_API, 'I', struct.unpack('<I', u.mem_read(A, 4))[0]); wr(u, G_CACHEVAL, 'f', 0.0)
    hdr = R.BIG
    nseq, seqi = struct.unpack('<ii', u.mem_read(hdr + 0xA4, 8)); nbox, = struct.unpack('<i', u.mem_read(hdr + 0x9C, 4))
    # the sequences whose animation is in the model itself (group 0): the others are in models\NAME01.mdl ...,
    # loaded through the studio interface's LoadCacheFile, which the disc's archives do not carry for the hostages
    # (cs_havana's latina.mdl: sequences 33-110 in latina01/02.mdl); only the group-0 sequences are tested
    own = [k for k in range(nseq) if struct.unpack('<i', u.mem_read(hdr + seqi + 0xB0 * k + 0x9C, 4))[0] == 0]
    return own, nbox
def pose(r, seqs):
    return dict(frame=r.choice([0.0, 255.0, r.uniform(0, 255), float(r.randrange(256))]), seq=r.choice(seqs),
                ang=[r.uniform(-15, 15), r.uniform(-180, 180), 0.0],
                org=[f32(r.uniform(-3000, 3000)), f32(r.uniform(-3000, 3000)), f32(r.uniform(-500, 500))],
                size=list(r.choice(SIZES)), ctl=bytes(r.randrange(256) for _ in range(4)), bl=bytes(r.randrange(256) for _ in range(2)),
                skip=r.choice([0, 0, 1]))
def put(u, p):
    wr(u, A + 0x10, '3f', *p['ang']); wr(u, A + 0x1C, '3f', *p['org']); wr(u, A + 0x28, '3f', *p['size'])
    u.mem_write(A + 0x34, p['ctl'] + p['bl']); u.mem_write(NH, b'\0' * 4)
def hull_call(m, which, p):
    args = [MOD, struct.unpack('<I', struct.pack('<f', p['frame']))[0], p['seq'], A + 0x10, A + 0x1C, A + 0x28, A + 0x34, A + 0x38, NH, 0, p['skip']]
    if which == 'orig':
        regs = {REG['esi']: args[5]}; return m.call(0x08B310, args[:5] + args[6:], regs)
    return m.call(m.sym['Mod_HullForStudio'], args)
def run(m, c, rng):
    old = m.strict; m.limit = (600_000_000, 4_000_000_000); m.strict = True
    try: return _run(m, c, rng)
    finally: m.__dict__.pop('limit', None); m.strict = old
def _run(m, c, rng):
    from inscount import InsCount
    N = int(os.environ.get('REALSWEEP_N', c.get('ncase', 300))); total = 0
    players = [n for n in R.STUDIOS if '\\player\\' in n.lower() or '\\hostages\\' in n.lower()]
    for name in players:
        try: return_ = _one(m, name, N); total += return_
        except Exception as x:
            print('  %-40s ERROR %s at %08X' % (name, x, m.u.reg_read(__import__('unicorn').x86_const.UC_X86_REG_EIP))); total += 1
    return total
def _one(m, name, N):
    from inscount import InsCount
    total = 0
    if True:
        nseq, nbox = load(m, name); u = m.u; ic = InsCount(u); r = random.Random(hash(name) & 0xFFFF)
        bad = [0, 0]; cost = [0, 0, 0, 0]; ntr = 0; first = None; hits = 0
        for i in range(N):
            p = pose(r, nseq); res = {}
            for which in ('orig', 'new'):
                put(u, p); u.mem_write(G_HULL, b'\0' * 0x28 * 128); u.mem_write(G_PLANES, b'\0' * 0x78 * 128)
                ic.start(); eax = hull_call(m, which, p); cost[which == 'new'] += ic.stop()
                res[which] = (eax, b''.join(bytes(u.mem_read(a, k)) for a, k in HULL_OUT))
            if res['orig'] != res['new']:
                bad[0] += 1
                if first is None: first = ('Mod_HullForStudio', p['seq'], p['frame'], p['skip'])
            # the original's hulls stay (the C's are equal when it matched): traces through each hit box hull
            nh, = struct.unpack('<i', u.mem_read(NH, 4))
            bones = [struct.unpack('<12f', u.mem_read(G_BONES + 48 * b, 48)) for b in range(32)]
            for k in range(3):
                h = r.randrange(max(nh, 1)); bt = r.choice(bones); tgt = [bt[3], bt[7], bt[11]]
                kind = r.random()
                if kind < 0.5:
                    d = [r.uniform(-1, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in d)) or 1
                    a = [f32(tgt[j] + d[j] / l * r.choice([64, 512, 4096])) for j in range(3)]; b = [f32(tgt[j] - d[j] / l * 64) for j in range(3)]
                elif kind < 0.8:
                    j = r.randrange(3); a = [f32(x) for x in tgt]; b = list(a); a[j] -= 256; b[j] += 256
                    q = (j + 1) % 3; off = r.choice([0.0, 1.0, 4.0, 8.0, 12.0]); a[q] = f32(a[q] + off); b[q] = f32(b[q] + off)
                else:
                    a = [f32(p['org'][j] + r.uniform(-200, 200)) for j in range(3)]; b = [f32(x) for x in tgt]
                rr = {}
                for which in ('orig', 'new'):
                    u.mem_write(P1, struct.pack('<3f', *a)); u.mem_write(P2, struct.pack('<3f', *b))
                    u.mem_write(TR, struct.pack('<5i', 1, 0, 0, 0, 0x3F800000) + struct.pack('<3f', *b) + b'\0' * 0x20)
                    hull = G_HULL + 0x28 * h; first_node = struct.unpack('<i', u.mem_read(hull + 8, 4))[0]
                    ic.start()
                    eax = m.call(0x0B7E80 if which == 'orig' else m.sym['SV_RecursiveHullCheck'], [hull, first_node, 0, 0x3F800000, P1, P2, TR])
                    cost[2 + (which == 'new')] += ic.stop()
                    rr[which] = (eax, bytes(u.mem_read(TR, 0x38)))
                ntr += 1; hits += struct.unpack('<f', rr['orig'][1][0x10:0x14])[0] < 1.0
                if rr['orig'] != rr['new']:
                    bad[1] += 1
                    if first is None: first = ('trace', h, a, b, rr['orig'], rr['new'])
        total += sum(bad)
        print('  %-40s %3d seq %2d boxes: Mod_HullForStudio %4d cases %3d differ (insns orig %6.0f C %6.0f); hull traces %4d (%d hit), %3d differ (insns %4.0f / %4.0f)' %
              (name, len(nseq), nbox, N, bad[0], cost[0] / N, cost[1] / N, ntr, hits, bad[1], cost[2] / ntr, cost[3] / ntr))
        if first: print('    first: %s' % (first,))
    return total
CASES = []
if M.BSP:
    CASES.append(dict(orig=0x08B310, new='Mod_HullForStudio', args=None, n=1, run=run, label=M.MAP + ' player hit boxes'))
