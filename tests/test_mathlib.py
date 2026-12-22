from difftest import SCRATCH
import struct
def _vecs(n4):
    def g(r, u):
        v = [r.uniform(-4096, 4096) for _ in range(4)]; m = [r.uniform(-2, 2) for _ in range(16)]
        u.mem_write(SCRATCH + 0x100, struct.pack('<4f', *v)); u.mem_write(SCRATCH + 0x200, struct.pack('<16f', *m))
        return [SCRATCH, SCRATCH + 0x100, SCRATCH + 0x200]
    return g
CASES = [
    dict(orig=0x240220, new='Vec3TransformRowMat4', args=_vecs(3), out=[(SCRATCH, 16, 'f32')], ret='eax'),
    dict(orig=0x2402AB, new='Vec4TransformRowMat4', args=_vecs(4), out=[(SCRATCH, 16, 'f32')], ret='eax'),
]
def _angles(r, u):
    a = [r.uniform(-400, 400) for _ in range(3)]
    u.mem_write(SCRATCH + 0x100, struct.pack('<3f', *a))
    return [SCRATCH + 0x100, SCRATCH, SCRATCH + 0x10, SCRATCH + 0x20]
CASES += [
    dict(orig=0x067330, new='AngleVectors', args=_angles, out=[(SCRATCH, 0x30, 'f32')]),
    dict(orig=0x067600, new='NormalizeAngles', args=lambda r, u: (u.mem_write(SCRATCH + 0x100, struct.pack('<3f', *[r.uniform(-500, 500) for _ in range(3)])), [SCRATCH + 0x100])[1],
         orig_regs={'ecx': 0}, out=[(SCRATCH + 0x100, 12, 'f32')]),
]
def _interp(r, u):
    u.mem_write(SCRATCH + 0x100, struct.pack('<6f', *[r.uniform(-400, 400) for _ in range(6)]))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, SCRATCH, struct.unpack('<I', struct.pack('<f', r.uniform(0, 1)))[0]]
def _xform(r, u):
    u.mem_write(SCRATCH + 0x100, struct.pack('<3f', *[r.uniform(-4096, 4096) for _ in range(3)]))
    u.mem_write(SCRATCH + 0x200, struct.pack('<12f', *[r.uniform(-2, 2) for _ in range(12)]))
    return [SCRATCH + 0x100, SCRATCH + 0x200, SCRATCH]
def _cmp(r, u):
    a = [r.choice([0.0, 1.5, -2.0]) for _ in range(6)]
    u.mem_write(SCRATCH + 0x100, struct.pack('<6f', *a)); return [SCRATCH + 0x100, SCRATCH + 0x10C]
def _box(r, u):
    import math
    mins = [r.uniform(-500, 500) for _ in range(3)]; maxs = [m + r.uniform(0, 300) for m in mins]
    n = [r.uniform(-1, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in n)) or 1; n = [x / l for x in n]
    sb = sum((1 << i) for i in range(3) if n[i] < 0)
    u.mem_write(SCRATCH + 0x100, struct.pack('<3f', *mins) + struct.pack('<3f', *maxs))
    u.mem_write(SCRATCH + 0x200, struct.pack('<4fBBxx', *n, r.uniform(-600, 600), 3, sb))
    return [SCRATCH + 0x100, SCRATCH + 0x10C, SCRATCH + 0x200]
CASES += [
    dict(orig=0x0676A0, new='InterpolateAngles', args=_interp, orig_regs={'esi': 0, 'edx': 1, 'edi': 2}, out=[(SCRATCH, 12, 'f32'), (SCRATCH + 0x100, 24, 'f32')]),
    dict(orig=0x067780, new='VectorTransform', args=_xform, orig_regs={'ecx': 0, 'eax': 1, 'edx': 2}, out=[(SCRATCH, 12, 'f32')]),
    dict(orig=0x0677D0, new='VectorCompare', args=_cmp, orig_regs={'eax': 0, 'ecx': 1}, ret='eax_lo8'),
    dict(orig=0x066AC0, new='BoxOnPlaneSide', args=_box, orig_regs={'ecx': 0, 'eax': 1, 'esi': 2}, ret='eax_lo8'),
]
