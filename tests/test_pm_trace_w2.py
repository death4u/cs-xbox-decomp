from pm_w2_env import *
import struct
def _setup(r, u, n=None):
    e = Env(r, u); e.w(0xBC, 'i', r.randrange(4)); e.world(n); return e
def _trace(r, u):
    e = _setup(r, u)
    e.vec(VEC); 
    if r.random() < 0.5: e.vec(VEC + 12)
    else: u.mem_write(VEC + 12, bytes(u.mem_read(VEC, 12))); e.vec(VEC + 12, 20) if r.random() < 0.5 else None
    flags = r.choice([0, 0, 4, 8, 1, 2])
    return [OUT, VEC, VEC + 12, flags, struct.unpack('<i', u.mem_read(PM + 0x240, 4))[0], PHYSENTS, r.choice([-1, -1, 0, 1, 2]), 0]
def _trace2(r, u):
    a = _trace(r, u); return [a[0], a[1], a[2], a[3], a[6]]
def _testpos(r, u):
    e = _setup(r, u); e.vec(VEC); e.vec(PM + 0x38, 100)
    u.mem_write(0x49EEA4, b'\0' * 4)
    return [VEC, 0, OUT]
def _contents(r, u):
    e = _setup(r, u); e.vec(VEC)
    return [VEC, OUT if r.random() < 0.7 else 0]
def _link(r, u):
    a = _contents(r, u); u.mem_write(OUT, b'\x55' * 4); return [a[1], a[0]]
def _traceline(r, u):
    e = _setup(r, u); e.world(None, VISENTS, 0x22828)
    e.vec(VEC); e.vec(VEC + 12)
    return [VEC, VEC + 12, r.choice([0, 1, 2]), r.randrange(4), r.choice([-1, -1, 0, 1, 2])]
def _tracelineex(r, u):
    a = _traceline(r, u); a[4] = 0; return a
def _hullforbsp(r, u):
    e = _setup(r, u); return [PHYSENTS + 0xD4 * r.randrange(struct.unpack('<i', u.mem_read(PM + 0x240, 4))[0]) if False else PHYSENTS, OUT]
def _tracemodel(r, u):
    e = _setup(r, u); e.vec(VEC); e.vec(VEC + 12)
    return [PHYSENTS, VEC, VEC + 12, OUT]
def _stuck(r, u):
    e = _setup(r, u); e.w(4, 'i', r.choice([0, 1])); e.vec(PM + 0x5C)
    nt = r.randrange(4); e.w(0x41940, 'i', nt)
    for k in range(nt): u.mem_write(PM + 0x41944 + 0x44 * k + 0x30, struct.pack('<i', r.randrange(5)))
    u.mem_write(0x62B41C, struct.pack('<i', 100))
    u.mem_write(OUT, struct.pack('<4i4f8fi3fi', *[r.randrange(3) for _ in range(4)], *[r.uniform(-9, 9) for _ in range(12)], r.randrange(5), 0, 0, 0, 7))
    return [0, OUT]
def _touched(r, u):
    _stuck(r, u); e = None
    w = list(struct.unpack('<17I', u.mem_read(OUT, 0x44)))
    return w + [PM + 0x5C]
def _box(r, u):
    u.mem_write(VEC, struct.pack('<6f', *[r.uniform(-50, 50) for _ in range(6)])); return [VEC, VEC + 12]
def _init(r, u):
    u.mem_write(0x6A9400, b'\0' * 0xF8); Env(r, u); return [PM]
TOUCH = [(PM + 0x41940, 4 + 0x44 * 5, 'bytes')]
CASES = [
    dict(orig=0x0747D0, new='PM_StuckTouch', args=_stuck, out=TOUCH, n=100),
    dict(orig=0x074830, new='PM_Init', args=_init, out=[(0x6A9400, 0xF8, 'bytes'), (PM + 0x4B9A4, 0x64, 'bytes')], n=3),
    dict(orig=0x074DA0, new='PM_TraceModel', args=_tracemodel, out=[(OUT, 0x38, 'f32')], ret=None, n=200),
    dict(orig=0x074F30, new='PM_HullForBox', args=_box, orig_regs={'eax': 0, 'ecx': 1}, out=[(0x6A9400, 0xF8, 'bytes')], ret='eax', n=20),
    dict(orig=0x075000, new='PM_LinkContents', args=_link, orig_regs={'edi': 1}, out=[(OUT, 4, 'bytes')], ret='eax', n=300),
    dict(orig=0x0750B0, new='PM_PointContents', args=_contents, out=[(OUT, 4, 'bytes')], ret='eax', n=300),
    dict(orig=0x075140, new='PM_WaterEntity', args=_contents, ret='eax', n=300),
    dict(orig=0x0751B0, new='PM_TruePointContents', args=_contents, ret='eax', n=100),
    dict(orig=0x075290, new='PM_HullForBsp', args=_hullforbsp, out=[(OUT, 12, 'f32')], ret='eax', n=100),
    dict(orig=0x075330, new='PM_TestPlayerPositionExt', args=_testpos, orig_regs={'eax': 2}, out=TRACE_OUT(OUT) + [(0x49EEA4, 4, 'bytes')], ret='eax', n=300),
    dict(orig=0x0756D0, new='PM_PlayerTraceExt', args=_trace, out=TRACE_OUT(OUT), n=500),
    dict(orig=0x076030, new='PM_PlayerTrace', args=lambda r, u: [OUT] + _trace2(r, u)[1:], out=TRACE_OUT(OUT), n=100),
    dict(orig=0x0760D0, new='PM_TraceLine', args=_traceline, out=TRACE_OUT(0x49EE60) + [(PM + 0xBC, 4, 'bytes')], ret='eax', n=200),
    dict(orig=0x0761F0, new='PM_TraceLineEx', args=_tracelineex, out=TRACE_OUT(0x49EE18) + [(PM + 0xBC, 4, 'bytes')], n=200),
    dict(orig=0x1A1D90, new='PM_AddToTouched', args=_touched, orig_regs={'eax': 17}, out=TOUCH, ret='eax', n=100),
]
def _avt(r, u):
    u.mem_write(VEC, struct.pack('<3f', *[r.uniform(-360, 360) for _ in range(3)])); u.mem_write(OUT, b'\0' * 36)
    return [VEC, OUT, OUT + 12, OUT + 24]
CASES += [dict(orig=0x067460, new='AngleVectorsTranspose', args=_avt, orig_regs={'eax': 0, 'ecx': 1, 'edx': 2, 'esi': 3}, out=[(OUT, 36, 'f32')], n=300)]
def _mb(r, u):
    e = Env(r, u); m = e.model(r.randrange(4)); u.mem_write(OUT, b'\0' * 24); return [m, OUT, OUT + 12]
CASES += [dict(orig=0x074E50, new='PM_GetModelBounds', args=_mb, out=[(OUT, 24, 'f32')], n=50),
          dict(orig=0x074E80, new='PM_GetModelType', args=lambda r, u: _mb(r, u)[:1], ret='eax', n=50),
          dict(orig=0x074E90, new='PM_InitBoxHull', args=lambda r, u: (u.mem_write(0x6A9400, b'\0' * 0xF8), [])[1], out=[(0x6A9400, 0xF8, 'bytes')], n=3),]
CASES += [dict(orig=0x075690, new='PM_TestPlayerPosition', args=lambda r, u: (lambda a: [a[0], a[2]])(_testpos(r, u)), out=TRACE_OUT(OUT), ret='eax', n=100),
          dict(orig=0x0756B0, new='PM_TestPlayerPositionEx', args=lambda r, u: (lambda a: [a[0], a[2], 0])(_testpos(r, u)), out=TRACE_OUT(OUT), ret='eax', n=100),
          dict(orig=0x076080, new='PM_PlayerTraceEx', args=lambda r, u: (lambda a: [a[0], a[1], a[2], a[3], 0])(_trace(r, u)), out=TRACE_OUT(OUT), n=100)]
