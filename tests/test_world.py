from difftest import SCRATCH
import struct, math
H, CN, PL, P, TR = SCRATCH, SCRATCH + 0x1000, SCRATCH + 0x4000, SCRATCH + 0x8000, SCRATCH + 0x9000
def make_hull(r, u, n=40):
    planes = []
    for i in range(24):
        t = r.randrange(6)
        if t < 3: nrm = [0.0, 0.0, 0.0]; nrm[t] = 1.0
        else:
            nrm = [r.uniform(-1, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in nrm)) or 1; nrm = [x / l for x in nrm]
        planes.append(struct.pack('<4fBBxx', *nrm, r.uniform(-300, 300), t, 0))
    u.mem_write(PL, b''.join(planes))
    nodes = []
    for i in range(n):
        ch = [r.randrange(i + 1, n) if i + 1 < n and r.random() < 0.7 else r.choice([-1, -1, -2, -2, -15, -3]) for _ in range(2)]
        nodes.append(struct.pack('<ihh', r.randrange(24), *ch))
    u.mem_write(CN, b''.join(nodes))
    u.mem_write(H, struct.pack('<IIii6f', CN, PL, 0, n - 1, *[0.0] * 6))
def _contents(r, u):
    make_hull(r, u); u.mem_write(P, struct.pack('<3f', *[r.uniform(-400, 400) for _ in range(3)]))
    return [H, 0, P]
def _trace(r, u):
    make_hull(r, u)
    p1 = [r.uniform(-400, 400) for _ in range(3)]; p2 = [r.uniform(-400, 400) for _ in range(3)]
    u.mem_write(P, struct.pack('<6f', *p1, *p2))
    u.mem_write(TR, struct.pack('<iiiif3f4fIi', 1, 0, 0, 0, 1.0, *p2, 0, 0, 0, 0, 0, 0))
    f = lambda x: struct.unpack('<I', struct.pack('<f', x))[0]
    return [H, 0, f(0.0), f(1.0), P, P + 12, TR]
CASES = [
    dict(orig=0x0B7B80, new='SV_HullPointContents', args=_contents, orig_regs={'edi': 0, 'eax': 1, 'ebx': 2}, ret='eax', n=400),
    dict(orig=0x0B7E80, new='SV_RecursiveHullCheck', args=_trace, out=[(TR, 0x38, 'f32')], ret='eax', n=400),
]
def _zero_box(r, u):
    u.mem_write(0x525670, b'\0' * 0x180)
    return []
CASES += [dict(orig=0x0B72C0, new='SV_InitBoxHull', args=_zero_box, out=[(0x525670, 0x180, 'bytes')], n=3)]
