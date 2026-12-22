"""pm_w2_env.py: a playermove_t world in the scratch area for the w2 movement tests."""
from difftest import SCRATCH
import struct, math
PMOVE_PTR = 0x552C34
PM = SCRATCH + 0x100000          # playermove_t (0x4BA84 bytes)
STUB = SCRATCH + 0xFFF0          # 'ret' for the engine callbacks
MODELS = SCRATCH + 0x20000       # model_t's, 0x200 apart
CLIP = SCRATCH + 0x40000         # clipnodes / planes for the hulls
OUT = SCRATCH + 0x9000
VEC = SCRATCH + 0x8000
PHYSENTS, VISENTS, NUMVIS = PM + 0x244, PM + 0x2282C, PM + 0x22828
f2i = lambda x: struct.unpack('<I', struct.pack('<f', x))[0]
TRACE_OUT = lambda a: [(a, 16, 'bytes'), (a + 16, 0x20, 'f32'), (a + 0x30, 4, 'bytes'), (a + 0x34, 12, 'f32'), (a + 0x40, 4, 'bytes')]

class Env:
    def __init__(self, r, u):
        self.r, self.u, self.clip = r, u, CLIP
        u.mem_write(STUB, b'\xc3')
        u.mem_write(PMOVE_PTR, struct.pack('<I', PM))
        u.mem_write(PM, b'\0' * 0x244)
        u.mem_write(PM + 0x41900, b'\0' * 0x50)
        u.mem_write(PM + 0x4B9A4, b'\0' * (0x4BA84 - 0x4B9A4))
        u.mem_write(PM + 0x4BA08, struct.pack('<31I', *[STUB] * 31))
        self.nmodels = 0
    def w(self, off, fmt, *v): self.u.mem_write(PM + off, struct.pack('<' + fmt, *v))
    def hull(self, n=24, nplanes=16, spread=200):
        r, u = self.r, self.u
        cn, pl = self.clip, self.clip + 8 * n
        planes = []
        for i in range(nplanes):
            t = r.randrange(6)
            if t < 3: nrm = [0.0, 0.0, 0.0]; nrm[t] = 1.0
            else:
                nrm = [r.uniform(-1, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in nrm)) or 1; nrm = [x / l for x in nrm]
            planes.append(struct.pack('<4fBBxx', *nrm, r.uniform(-spread, spread), t, 0))
        nodes = []
        for i in range(n):
            ch = [r.randrange(i + 1, n) if i + 1 < n and r.random() < 0.7 else r.choice([-1, -1, -2, -2, -3]) for _ in range(2)]
            nodes.append(struct.pack('<ihh', r.randrange(nplanes), *ch))
        u.mem_write(cn, b''.join(nodes)); u.mem_write(pl, b''.join(planes))
        self.clip = pl + 20 * nplanes + 16
        cm = [r.choice([-16.0, -32.0, 0.0, r.uniform(-40, 0)]) for _ in range(3)]
        return struct.pack('<IIii6f', cn, pl, 0, n - 1, *cm, *[-x for x in cm])
    def model(self, typ=0, flags=0):
        a = MODELS + 0x200 * self.nmodels; self.nmodels += 1
        r = self.r
        self.u.mem_write(a, b'\0' * 0x200)
        self.u.mem_write(a + 0x44, struct.pack('<i', typ))
        self.u.mem_write(a + 0x50, struct.pack('<i', flags))
        self.u.mem_write(a + 0x54, struct.pack('<6f', *[r.uniform(-50, 50) for _ in range(6)]))
        self.u.mem_write(a + 0xD0, b''.join(self.hull() for _ in range(4)))
        return a
    def physent(self, base, i, model=0, origin=(0, 0, 0), solid=4, skin=0, angles=(0, 0, 0), mins=(0, 0, 0), maxs=(0, 0, 0), info=0, rendermode=0, studiomodel=0):
        a = base + 0xD4 * i
        b = bytearray(0xD4)
        struct.pack_into('<3fII6fi3fiii', b, 0x24, *origin, model, studiomodel, *mins, *maxs, info, *angles, solid, skin, rendermode)
        self.u.mem_write(a, bytes(b))
        return a
    def world(self, n=None, base=PHYSENTS, numoff=0x240):
        """physents[0] = world brush model, then brush entities (some rotated, some water) and boxes"""
        r = self.r
        n = n if n is not None else r.randrange(1, 7)
        self.physent(base, 0, model=self.model(), solid=4)
        for i in range(1, n):
            k = r.random()
            org = tuple(r.uniform(-100, 100) for _ in range(3))
            if k < 0.4:
                ang = tuple(r.choice([0.0, 0.0, r.uniform(-180, 180)]) for _ in range(3))
                self.physent(base, i, model=self.model(), origin=org, solid=r.choice([4, 4, 0, 3]), skin=r.choice([0, -3, -4]), angles=ang, info=i * 3, rendermode=r.choice([0, 0, 2]))
            else:
                mn = tuple(r.uniform(-40, 0) for _ in range(3)); mx = tuple(r.uniform(0, 40) for _ in range(3))
                self.physent(base, i, origin=org, solid=r.choice([2, 3, 0]), mins=mn, maxs=mx, info=i * 3, rendermode=r.choice([0, 0, 2]))
        self.w(numoff, 'i', n)
        return n
    def vec(self, a, spread=150):
        v = [self.r.uniform(-spread, spread) for _ in range(3)]
        self.u.mem_write(a, struct.pack('<3f', *v)); return v

REC = SCRATCH + 0xE000            # sound stub records: [kind, fvol, channel..] + sample text at +16
def sound_stub(u, at, kind):
    code = (b'\x56\x57\x8b\x74\x24\x10\xbf' + struct.pack('<I', REC + 16) + b'\xac\xaa\x84\xc0\x75\xfa'
            + b'\x8b\x44\x24\x14\xa3' + struct.pack('<I', REC + 4) + b'\xc7\x05' + struct.pack('<II', REC, kind)
            + b'\x8b\x44\x24\x0c\xa3' + struct.pack('<I', REC + 8) + b'\x5f\x5e\xc3')
    u.mem_write(at, code)
def ret_stub(u, at, value):
    u.mem_write(at, b'\xb8' + struct.pack('<I', value) + b'\xc3')
def env_sounds(e):
    """PM_PlaySound / PM_PlaySoundAlt record into REC; RandomLong / RandomFloat are the engine's"""
    sound_stub(e.u, SCRATCH + 0xFE00, 1); sound_stub(e.u, SCRATCH + 0xFE80, 2)
    e.w(0x4BA68, 'II', SCRATCH + 0xFE00, SCRATCH + 0xFE80)
    e.w(0x4BA3C, 'II', 0x07AB40, 0x07AAF0)
    e.u.mem_write(REC, b'\0' * 48)
REC_OUT = [(REC, 16, 'bytes'), (REC + 16, 24, 'bytes')]

# The harness does not reset the x87 state between calls: a function returning on st0 (VectorNormalize,
# PM_TraceModel, ...) leaves a value behind each call, and after 8 the stack overflows and later results become
# NaN on both sides (comparing equal).  Start every call with an empty x87 stack.
import difftest as _dt
from unicorn.x86_const import UC_X86_REG_FPSW, UC_X86_REG_FPTAG, UC_X86_REG_FPCW
if not getattr(_dt.Machine, '_w2_fpu_reset', False):
    _orig_call = _dt.Machine.call
    def _call(self, addr, args, regs=None):
        self.u.reg_write(UC_X86_REG_FPSW, 0); self.u.reg_write(UC_X86_REG_FPTAG, 0xFFFF)
        return _orig_call(self, addr, args, regs)
    _dt.Machine.call = _call
    _dt.Machine._w2_fpu_reset = True
