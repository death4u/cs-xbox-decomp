from pm_w2_env import *
import struct, math
def _pm(r, u, nan=True):
    e = Env(r, u); env_sounds(e); e.w(0x4B9A4, 'I', 0x6A9500)
    mv = [800, 100, 320, 500, 5.5, 10, 10, 4, 2, 1, 1, 1, 18, 2000, 4096, 0]
    u.mem_write(0x6A9500, struct.pack('<16fi', *[x * r.choice([1, 1, 0.5]) for x in mv], 1))
    e.w(0x10, 'f', r.choice([0.01, 0.016, 0.05, 0.1]))
    e.w(0x5C, '3f', *[r.choice([0, r.uniform(-300, 300), r.uniform(-2500, 2500)]) for _ in range(3)])
    e.w(0x74, '3f', *[r.choice([0, 0, r.uniform(-100, 100)]) for _ in range(3)])
    e.w(0x38, '3f', *[r.uniform(-200, 200) for _ in range(3)])
    e.w(0xC0, 'ff', r.choice([0, 1, 0.5]), r.choice([1, 0.8]))
    e.w(0xCC, 'f', r.choice([0, 0, 0, 1.5]))
    if nan and r.random() < 0.05: e.w(0x5C + 4 * r.randrange(3), 'I', 0x7FC00000)
    if nan and r.random() < 0.05: e.w(0x38 + 4 * r.randrange(3), 'I', 0xFF800000)
    return e
PMOUT = [(PM + 0x38, 0x48, 'f32')]
def _noargs(r, u): _pm(r, u); return []
def _clip(r, u):
    n = [r.uniform(-1, 1) for _ in range(3)]
    if r.random() < 0.3: n[2] = 0.0
    if r.random() < 0.2: n = [0.0, 0.0, 1.0]
    l = math.sqrt(sum(x * x for x in n)) or 1; n = [x / l for x in n]
    v = [r.uniform(-300, 300) for _ in range(3)]
    if r.random() < 0.3: v = [x * 0.001 for x in v]
    u.mem_write(VEC, struct.pack('<6f', *v, *n))
    return [VEC, VEC + 12, OUT, f2i(r.choice([1.0, 1.0001, 2.0, 0.5]))]
CASES = [
    dict(orig=0x1A1E30, new='PM_CheckVelocity', args=_noargs, out=PMOUT, n=300),
    dict(orig=0x1A1F10, new='PM_AddCorrectGravity', args=_noargs, out=PMOUT, n=300),
    dict(orig=0x1A1F80, new='PM_FixupGravityVelocity', args=_noargs, out=PMOUT, n=300),
    dict(orig=0x0A3CD0, new='PM_ClipVelocity', args=_clip, orig_regs={'esi': 0, 'ecx': 1, 'edx': 2}, out=[(OUT, 12, 'f32')], ret='eax', n=500),
]
def _world(r, u):
    e = _pm(r, u, False)
    e.world(r.randrange(1, 5)); e.w(0xBC, 'i', r.randrange(4))
    e.w(0x4BA34, 'I', 0x076030); e.w(0x4BA28, 'I', 0x0750B0); e.w(0x4BA10, 'I', 0x075690)
    e.w(0xDC, 'i', r.choice([3, 3, 5, 6])); e.w(0xE0, 'i', r.choice([-1, 0])); e.w(0x41940, 'i', 0)
    if r.random() < 0.5: e.w(0x5C, '3f', *[r.uniform(-400, 400) for _ in range(3)])
    e.w(0x10, 'f', r.choice([0.05, 0.1, 0.5, 1.0]))
    return e
def _flymove(r, u): _world(r, u); return []
MOVEOUT = PMOUT + [(PM + 0x41940, 4, 'bytes'), (PM + 0x41944, 0x44 * 3, 'f32')]
CASES += [dict(orig=0x1A1FF0, new='PM_FlyMove', args=_flymove, out=MOVEOUT, ret='eax', n=600)]
def _accel(r, u):
    e = _pm(r, u, False); e.w(0xD0, 'i', r.choice([0, 0, 0, 1]))
    n = [r.uniform(-1, 1) for _ in range(3)]; l = math.sqrt(sum(x * x for x in n)); n = [x / l for x in n]
    u.mem_write(VEC, struct.pack('<3f', *n))
    return [f2i(r.choice([r.uniform(0, 400), 250.0, 0.0])), f2i(r.choice([5.5, 10.0, 100.0])), VEC]
CASES += [dict(orig=0x1A2570, new='PM_Accelerate', args=_accel, orig_regs={'edx': 2}, out=PMOUT, n=400)]
def _walk(r, u):
    e = _world(r, u)
    e.w(0x20C, 'f', r.choice([0, 0, 500, 1300]))
    e.w(0x4190C + 0x10, 'ff', r.choice([0, 250, -250, 400]), r.choice([0, 250, -250]))
    a = r.uniform(0, 6.28); p = r.uniform(-1, 1)
    e.w(0x14, '6f', math.cos(a) * math.cos(p), math.sin(a) * math.cos(p), math.sin(p), math.sin(a), -math.cos(a), r.uniform(-0.3, 0.3))
    e.w(0x1F4, 'f', r.choice([250, 230, 100]))
    e.w(0xE4, 'i', r.choice([0, 0, 1])); e.w(0xD0, 'i', 0)
    if r.random() < 0.3: e.w(0x5C, '3f', *[r.uniform(-1, 1) for _ in range(3)])
    return []
WALKOUT = MOVEOUT + [(PM + 0x14, 0x24, 'f32')]
def _vn(r, u):
    v = [r.choice([0.0, r.uniform(-500, 500)]) for _ in range(3)]
    u.mem_write(VEC, struct.pack('<3f', *v)); return [VEC]
CASES += [dict(orig=0x1A2600, new='PM_WalkMove', args=_walk, out=WALKOUT, n=600),
          dict(orig=0x1BA870, new='VectorNormalize', args=_vn, orig_regs={'ecx': 0}, out=[(VEC, 12, 'f32')], n=200)]
def _fric(r, u):
    e = _world(r, u)
    if r.random() < 0.2: e.w(0x5C, '3f', *[r.uniform(-0.06, 0.06) for _ in range(3)])
    return []
CASES += [dict(orig=0x1A2A90, new='PM_Friction', args=_fric, out=MOVEOUT, n=500),
          dict(orig=0x1A2C30, new='PM_AirAccelerate', args=lambda r, u: (lambda a: [f2i(r.choice([10.0, 29.0, 30.0, 250.0, 0.0])), a[1], a[2]])(_accel(r, u)), orig_regs={'edx': 2}, out=PMOUT, n=400)]
def _water(r, u):
    _walk(r, u); e = None
    u.mem_write(PM + 0x4190C + 0x18, struct.pack('<f', r.choice([0, 0, 200, -100])))
    if r.random() < 0.3: u.mem_write(PM + 0x4190C + 0x10, struct.pack('<3f', 0, 0, 0))
    return []
CASES += [dict(orig=0x1A2CF0, new='PM_WaterMove', args=_water, out=WALKOUT, n=500)]
CASES += [dict(orig=0x1A3010, new='PM_AirMove', args=_walk, out=WALKOUT, n=500)]
def _water_world(r, u):
    e = _world(r, u)
    # some water brush entities and current contents in the world hull
    for i in range(1, struct.unpack('<i', u.mem_read(PM + 0x240, 4))[0]):
        if r.random() < 0.5: u.mem_write(PHYSENTS + 0xD4 * i + 0x60, struct.pack('<ii', 0, r.choice([-3, -4, -5, -9, -12, -14])))
    if r.random() < 0.5:
        m = struct.unpack('<I', u.mem_read(PHYSENTS + 0x30, 4))[0]
        cn = struct.unpack('<I', u.mem_read(m + 0xD0, 4))[0]
        for k in range(24):
            for s in range(2):
                a = cn + 8 * k + 4 + 2 * s
                if struct.unpack('<h', u.mem_read(a, 2))[0] == -3: u.mem_write(a, struct.pack('<h', r.choice([-3, -9, -10, -11, -12, -13, -14, -4])))
    e.w(0x80, '3f', 0, 0, r.choice([17, 28, 12]))
    return e
CASES += [dict(orig=0x1A3130, new='PM_CheckWater', args=lambda r, u: (_water_world(r, u), [])[1], out=PMOUT + [(PM + 0xE4, 8, 'bytes')], ret='eax', n=500)]
def _catpos(r, u):
    e = _water_world(r, u)
    if r.random() < 0.6: e.w(0x64, 'f', r.choice([0.0, -10.0, 100.0, 180.0, 181.0]))
    return []
CASES += [dict(orig=0x1A32E0, new='PM_CategorizePosition', args=_catpos, out=MOVEOUT + [(PM + 0xCC, 4, 'f32'), (PM + 0xE0, 12, 'bytes')], n=500)]
TIME = SCRATCH + 0xFC00
def _stuck(r, u):
    e = _world(r, u)
    pi = r.randrange(4); e.w(0, 'i', pi); e.w(4, 'i', r.choice([0, 1]))
    u.mem_write(TIME, struct.pack('<d', r.uniform(10, 20))); u.mem_write(TIME + 8, b'\xdd\x05' + struct.pack('<I', TIME) + b'\xc3')
    e.w(0x4BA20, 'II', TIME + 8, STUB)
    u.mem_write(0x545958, struct.pack('<64i', *[r.randrange(100) for _ in range(64)]))
    u.mem_write(0x5459E0, struct.pack('<16f', *[r.choice([0, 15, 19.99, 25]) for _ in range(16)]))
    e.w(0x4190C + 0x1E, 'H', r.choice([0, 1, 2, 4, 8]))
    u.mem_write(0x5456D0, struct.pack('<162f', *[r.uniform(-40, 40) for _ in range(162)]))
    n = struct.unpack('<i', u.mem_read(PM + 0x240, 4))[0]
    for i in range(1, n): u.mem_write(PHYSENTS + 0xD4 * i + 0x20, struct.pack('<i', r.choice([0, 1])))
    return []
CASES += [dict(orig=0x1A33F0, new='PM_CheckStuck', args=_stuck, out=PMOUT + [(0x545958, 0x100, 'bytes'), (0x5459E0, 0x40, 'f32')], ret='eax', n=500)]
def _spec(r, u):
    _walk(r, u)
    u.mem_write(PM + 0x4190C + 0x18, struct.pack('<f', r.choice([0, 0, 200, -100])))
    u.mem_write(PM + 0x1FC, struct.pack('<ii', r.choice([3, 3, 3, 1, 4]), r.choice([-1, 0, 3, 6, 9])))
    u.mem_write(0x7D6D4C, struct.pack('<i', r.choice([0, 1]))); u.mem_write(0x5D8EBC, struct.pack('<i', r.choice([0, 0, 1])))
    u.mem_write(0x543A94, struct.pack('<6f', *[r.uniform(-100, 100) for _ in range(6)]))
    return []
CASES += [dict(orig=0x1A3740, new='PM_SpectatorMove', args=_spec, out=WALKOUT + [(0x5D8EBC, 4, 'bytes')], n=500)]
def _duck(r, u):
    e = _water_world(r, u)
    e.w(0x4190C + 0x10, '3f', *[r.choice([0, 250, -250]) for _ in range(3)])
    e.w(0x4190C + 0x1E, 'H', r.choice([0, 4, 4, 5, 1]))
    e.w(0xC8, 'i', r.choice([0, 4, 1]))
    e.w(0xB8, 'i', r.choice([0, 0x4000, 0x200]))
    e.w(0x8C, 'fi', r.choice([1000, 700, 600, 400, 0, 999]), r.choice([0, 1]))
    e.w(0xD0, 'i', r.choice([0, 0, 0, 1]))
    e.w(0xE0, 'i', r.choice([-1, 0, 0]))
    return []
DUCKOUT = MOVEOUT + [(PM + 0x80, 0x18, 'f32'), (PM + 0xB8, 8, 'bytes'), (PM + 0xC8, 4, 'bytes'), (PM + 0x4190C + 0x10, 12, 'f32')]
CASES += [dict(orig=0x1A3A90, new='PM_FixPlayerCrouchStuck', args=lambda r, u: (_world(r, u), [r.choice([1, -1])])[1], out=PMOUT, n=200),
          dict(orig=0x1A3B20, new='PM_Duck', args=_duck, out=DUCKOUT, n=600)]
def _ladder(r, u):
    e = _world(r, u)
    # PM_TraceModel leaves the trace uninitialized: wrap it with an initializer so both sides see the same trace
    stub = (b'\x57\x8b\x7c\x24\x14\x31\xc0\xb9\x0e\x00\x00\x00\xf3\xab\x8b\x7c\x24\x14\xc7\x07\x01\x00\x00\x00'
            b'\xc7\x47\x10\x00\x00\x80\x3f\x5f\xb8\xa0\x4d\x07\x00\xff\xe0')
    u.mem_write(SCRATCH + 0xFB00, stub)
    e.w(0x4BA48, 'II', 0x074E50, 0x075290); e.w(0x4BA50, 'I', SCRATCH + 0xFB00)
    e.w(0xDC, 'i', r.choice([3, 3, 8, 5])); e.w(0xC0, 'f', 1.0)
    e.w(0x44, '3f', r.uniform(-89, 89), r.uniform(-180, 180), 0)
    e.w(0x4190C + 0x1E, 'H', r.choice([0, 8, 0x10, 0x18, 0x200, 0x400, 0x208, 2, 0x418]))
    lad = e.model()
    e.physent(PHYSENTS, 1, model=lad, origin=tuple(r.uniform(-50, 50) for _ in range(3)), solid=0, skin=-16)
    if struct.unpack('<i', u.mem_read(PM + 0x240, 4))[0] < 2: e.w(0x240, 'i', 2)
    return [PHYSENTS + 0xD4]
CASES += [dict(orig=0x1A3E40, new='PM_LadderMove', args=_ladder, orig_regs={'edi': 0}, out=PMOUT + [(PM + 0xC0, 4, 'f32'), (PM + 0xDC, 4, 'bytes')], n=600)]
MOVEENTS = PM + 0x1F328
def _ladderfind(r, u):
    e = _world(r, u)
    e.w(0x4BA44, 'II', 0x074E80, 0x074E50); e.w(0x4BA4C, 'I', 0x075290); e.w(0x4BA30, 'I', 0x074F70)
    n = r.randrange(0, 4); e.w(0x1F324, 'i', n)
    for i in range(n):
        e.physent(MOVEENTS, i, model=e.model(r.choice([0, 0, 0, 3])) if r.random() < 0.9 else 0, origin=tuple(r.uniform(-50, 50) for _ in range(3)), solid=0, skin=r.choice([-16, -16, -3]))
    return []
def _wj(r, u):
    e = _pm(r, u, False)
    e.w(0xCC, 'f', r.choice([0, 20000, 10000, 3, 50, 9999.5])); e.w(0x4190E, 'B', r.randrange(0, 60))
    e.w(0xE4, 'i', r.choice([0, 1, 2])); e.w(0xB8, 'i', r.choice([0x800, 0xFFFF])); e.w(0x68, '3f', *[r.uniform(-100, 100) for _ in range(3)])
    return []
def _push(r, u):
    e = _world(r, u); u.mem_write(VEC, struct.pack('<3f', *[r.uniform(-60, 60) for _ in range(3)])); return [OUT, VEC]
CASES += [dict(orig=0x1A4210, new='PM_Ladder', args=_ladderfind, ret='eax', n=400),
          dict(orig=0x1A42E0, new='PM_WaterJump', args=_wj, out=PMOUT + [(PM + 0xB8, 4, 'bytes'), (PM + 0xCC, 4, 'f32')], n=300),
          dict(orig=0x1A4380, new='PM_AddGravity', args=_noargs, out=PMOUT, n=300),
          dict(orig=0x1A43D0, new='PM_PushEntity', args=_push, orig_regs={'ebx': 0, 'ecx': 1}, out=MOVEOUT + TRACE_OUT(OUT), ret='eax', n=400)]
def _toss(r, u):
    e = _water_world(r, u)
    e.w(0xDC, 'i', r.choice([5, 6, 9, 10, 11, 10, 11]))
    if r.random() < 0.2: e.w(0x5C, '3f', 0, 0, 0); e.w(0x74, '3f', 0, 0, 0)
    return []
CASES += [dict(orig=0x1A4490, new='PM_Physics_Toss', args=_toss, out=MOVEOUT + [(PM + 0xE0, 12, 'bytes')], n=600),
          dict(orig=0x1A4740, new='PM_NoClip', args=_water, out=WALKOUT, n=300)]
def _bunny(r, u):
    e = _pm(r, u, False); e.w(0x1F4, 'f', r.choice([250, 0, 100, -5])); return []
CASES += [dict(orig=0x1A47F0, new='PM_PreventMegaBunnyJumping', args=_bunny, out=PMOUT, n=300)]
def _jump(r, u):
    e = _pm(r, u, False); env_sounds(e)
    e.w(0xD0, 'i', r.choice([0, 0, 0, 0, 1])); e.w(0xCC, 'f', r.choice([0, 0, 0, 0, 30, 5]))
    e.w(0x4190E, 'B', r.randrange(0, 60)); e.w(0xE4, 'ii', r.choice([0, 0, 0, 1, 2, 3]), r.choice([-3, -4, -5]))
    e.w(0xAC, 'f', r.choice([0, 10, -1])); e.w(0xE0, 'i', r.choice([-1, 0, 0, 0]))
    e.w(0xC8, 'i', r.choice([0, 0, 2, 4])); e.w(0x1F4, 'f', r.choice([250, 100]))
    e.w(0x1F0, 'B', ord(r.choice('CMDVGTS'))); e.w(0x20C, 'f', r.choice([0, 0, 500, 1300]))
    e.w(0x4B8A4, '8s', r.choice([b'\\slj\\1\0', b'\\slj\\0\0', b'\0']))
    e.w(0x4BA08, 'I', 0x065290)
    e.w(0x90, 'i', r.choice([0, 1])); e.w(0xB8, 'i', r.choice([0, 0x4000])); e.w(0x4190C + 0x1E, 'H', r.choice([0, 4]))
    e.w(0x8C, 'f', r.choice([0, 100])); e.w(0x14, '3f', 0.6, 0.8, 0)
    return []
CASES += [dict(orig=0x1A4870, new='PM_Jump', args=_jump, out=PMOUT + [(PM + 0x94, 4, 'bytes'), (PM + 0xA0, 16, 'f32'), (PM + 0xC8, 8, 'bytes'), (PM + 0xE0, 4, 'bytes'), (PM + 0x20C, 4, 'f32')] + REC_OUT, n=600)]
def _cwj(r, u):
    _walk(r, u); e = Env.__new__(Env); e.u = u
    e.w(0xCC, 'f', r.choice([0, 0, 0, 5])); e.w(0xC8, 'i', r.choice([0, 1]))
    if r.random() < 0.3: e.w(0x64, 'f', r.choice([-200, -180, -100]))
    # some walls: axial planes make vertical normals likely
    return []
CASES += [dict(orig=0x1A4C10, new='PM_CheckWaterJump', args=_cwj, out=PMOUT + [(PM + 0xB8, 8, 'bytes'), (PM + 0xC8, 8, 'bytes')], n=600)]
def _fall(r, u):
    _jump(r, u)
    u.mem_write(PM + 0x9C, struct.pack('<f', r.choice([0, 249, 250, 280, 300, 349, 351, 500, 600])))
    u.mem_write(PM + 0xA0, struct.pack('<f', r.choice([0, 9, 7])))
    u.mem_write(PM + 0xE4, struct.pack('<i', r.choice([0, 0, 1])))
    u.mem_write(PM + 0xEC, struct.pack('<i', r.choice([0, 1])))
    return []
FALLOUT = PMOUT + [(PM + 0x94, 12, 'bytes'), (PM + 0xA0, 12, 'f32')] + REC_OUT
CASES += [dict(orig=0x1A4EB0, new='PM_CheckFalling', args=_fall, out=FALLOUT, n=500),
          dict(orig=0x1A5010, new='PM_PlayWaterSounds', args=_fall, out=REC_OUT, n=200)]
def _params(r, u):
    e = _pm(r, u, False)
    e.w(0x4190C + 4, '3f', r.uniform(-89, 89), r.uniform(-180, 360), r.choice([0, r.uniform(-20, 20)]))
    e.w(0x4190C + 0x10, '3f', *[r.choice([0, 250, -400, 800]) for _ in range(3)])
    e.w(0x1F4, 'ff', r.choice([250, 320]), r.choice([0, 0, 100, 400]))
    e.w(0xB8, 'i', r.choice([0, 0, 0x1000, 0x1000000])); e.w(0xD0, 'i', r.choice([0, 0, 0, 1]))
    e.w(0xA0, '3f', *[r.choice([0, r.uniform(-15, 15)]) for _ in range(3)])
    e.w(0x50, '3f', *[r.uniform(-90, 90) for _ in range(3)])
    u.mem_write(0x6A9500 + 0x64, struct.pack('<ff', r.choice([0, 2]), r.choice([200, 0.5])))
    return []
PARAMOUT = [(PM + 0x38, 0x18, 'f32'), (PM + 0x80, 12, 'f32'), (PM + 0xA0, 12, 'f32'), (PM + 0x1F4, 8, 'f32'), (PM + 0x4190C + 0x10, 12, 'f32')]
CASES += [dict(orig=0x1A5190, new='PM_CheckParameters', args=_params, out=PARAMOUT, n=500)]
def _timers(r, u):
    e = _pm(r, u, False); e.w(0x4190E, 'B', r.randrange(0, 80))
    e.w(0x94, 'i', r.choice([0, -5, 10, 100])); e.w(0x8C, 'f', r.choice([0, 10.5, 1000])); e.w(0xAC, 'f', r.choice([0, 3, 50]))
    e.w(0x20C, 'f', r.choice([0, 1315.789429, 20.25])); return []
CASES += [dict(orig=0x1A53A0, new='PM_ReduceTimers', args=_timers, out=[(PM + 0x8C, 4, 'f32'), (PM + 0x94, 4, 'bytes'), (PM + 0xAC, 4, 'f32'), (PM + 0x20C, 4, 'f32')], n=300)]
def _full(r, u):
    _stuck(r, u); e = Env.__new__(Env); e.u = u; e.r = r; e.clip = SCRATCH + 0x60000; e.nmodels = 20
    _cat_like = None
    env_sounds(e)
    stub = (b'\x57\x8b\x7c\x24\x14\x31\xc0\xb9\x0e\x00\x00\x00\xf3\xab\x8b\x7c\x24\x14\xc7\x07\x01\x00\x00\x00'
            b'\xc7\x47\x10\x00\x00\x80\x3f\x5f\xb8\xa0\x4d\x07\x00\xff\xe0')
    u.mem_write(SCRATCH + 0xFB00, stub)
    e.w(0x4BA44, 'III', 0x074E80, 0x074E50, 0x075290); e.w(0x4BA50, 'I', SCRATCH + 0xFB00); e.w(0x4BA30, 'I', 0x074F70)
    e.w(0x4BA08, 'I', 0x065290); ret_stub(u, SCRATCH + 0xFD00, 0); e.w(0x4BA70, 'I', SCRATCH + 0xFD00)
    e.w(0x4BA64, 'i', 1)
    e.w(0x4190C + 2, 'B', r.choice([10, 16, 33, 50]))
    e.w(0x4190C + 4, '3f', r.uniform(-60, 60), r.uniform(-180, 180), 0)
    e.w(0x4190C + 0x10, '3f', r.choice([0, 250, -250]), r.choice([0, 250]), r.choice([0, 100]))
    e.w(0x4190C + 0x1E, 'H', r.choice([0, 2, 4, 8, 0x10, 2 | 8]))
    e.w(0xDC, 'i', r.choice([3, 3, 3, 3, 5, 6, 8, 10, 0, 7])); e.w(0xD0, 'i', r.choice([0, 0, 0, 1]))
    e.w(0xD8, 'i', r.choice([0, 0, 0, 1])); e.w(0x1FC, 'iii', r.choice([0, 0, 3]), r.choice([0, 3]), r.choice([0, 1]))
    e.w(0xE4, 'i', r.choice([0, 0, 1, 2, 3])); e.w(0xCC, 'f', r.choice([0, 0, 0, 300]))
    e.w(0x1F4, 'ff', 250, r.choice([0, 250])); e.w(0xC0, 'ff', r.choice([0, 1]), 1)
    e.w(0x8C, 'fi', r.choice([0, 1000, 500]), r.choice([0, 1])); e.w(0xB8, 'i', r.choice([0, 0x4000, 0x200]))
    e.w(0x1F324, 'i', 0)
    return []
FULLOUT = [(PM + 0x10, 4, 'f32'), (PM + 0x38, 0x48, 'f32'), (PM + 0x80, 16, 'f32'), (PM + 0x90, 12, 'bytes'), (PM + 0x9C, 0x14, 'f32'),
           (PM + 0xB8, 8, 'bytes'), (PM + 0xC8, 4, 'bytes'), (PM + 0xCC, 4, 'f32'), (PM + 0xDC, 0x14, 'bytes'), (PM + 0x41940, 4, 'bytes')] + REC_OUT
CASES += [dict(orig=0x1A5490, new='PM_PlayerMove', args=lambda r, u: (_full(r, u), [r.choice([0, 1])])[1], orig_regs={'ecx': 0}, out=FULLOUT, n=800)]
CASES += [dict(orig=0x1A5B20, new='PM_Move', args=lambda r, u: (_full(r, u), [PM, r.choice([0, 1, 5])])[1], out=FULLOUT + [(PM + 4, 8, 'bytes'), (PM + 0xC4, 4, 'f32')], n=300)]
def _stucktable(r, u): u.mem_write(0x5456D0, bytes(r.randrange(256) for _ in range(648))); return []
CASES += [dict(orig=0x1A5850, new='PM_CreateStuckTable', args=_stucktable, out=[(0x5456D0, 648, 'bytes')], n=3)]
