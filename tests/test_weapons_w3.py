"""weapon tests (agent w3): see tests/w3lib.py for the stub/objects helpers"""
from w3lib import *
CLASS_OFF = 0x0
SETMODEL, PRECM, PRECS, PREVT, CREATE, ALLOC = 0x527AA8, 0x527AA0, 0x527AA4, 0x527C88, 0x527AF4, 0x527B9C
def eng(u, st, addr, k, **kw):
    """point the engine function pointer at addr to a fake address and stub it"""
    wr(u, addr, 'I', fake(0x100 + k)); st.add(fake(0x100 + k), **kw)
def w_fields(r, u):
    """random weapon / player state"""
    wr(u, W + 0xB8, 'iiiffff', r.randrange(30), r.randrange(2), r.randrange(2), *[r.uniform(-2, 2) for _ in range(4)])
    wr(u, W + 0xD8, 'i', r.choice([0, 0, 1, 5, 30]))
    wr(u, W + 0x110, 'Bxxxiiffi', r.randrange(2), r.randrange(3), r.randrange(2), r.uniform(0, 1.2), r.uniform(-5, 5), r.randrange(-1, 20))
    t = struct.unpack('<f', u.mem_read(GV, 4))[0]
    wr(u, W + 0xD0, 'ii', r.randrange(12), r.randrange(12))
    wr(u, W + 0x14C, 'i', r.randrange(32))
    wr(u, PPEV + 0x1C0, 'i', r.choice([0, 0, 1, 3]))
    wr(u, W + 0xE8, 'i', r.randrange(3))
    wr(u, W + 0xC4, 'f', r.choice([0.0, -0.1, 0.3, r.uniform(-2, 2)]))
    if r.random() < 0.5: wr(u, W + 0x164, 'f', r.choice([0.0, -0.3, 0.4]))
    if r.random() < 0.3: wr(u, W + 0xD8, 'i', r.choice([0, 8, 7]))
    wr(u, PL + 0x620, '32i', *[r.choice([0, 0, 1, 2, 30]) for _ in range(32)])
    wr(u, W + 0x78, 'ff', r.choice([0.0, 0.0, r.uniform(-5, 5)]), r.choice([0.0, -1.0, r.uniform(-5, 5)]))
    wr(u, W + 0xCC, 'f', r.choice([0.0, -0.5, r.uniform(-2, 2)]))
    wr(u, PPEV + 0x8, '3f', *[r.uniform(-3000, 3000) for _ in range(3)])
    wr(u, PPEV + 0x174, '3f', *[r.uniform(-30, 60) for _ in range(3)])
    wr(u, 0x3A23E8, 'i', r.randrange(12)); wr(u, 0x3A2548, 'i', r.randrange(12))
    wr(u, W + 0x120, 'f', r.choice([0.0, t - r.uniform(0, 2), t - r.uniform(0, 0.3), r.uniform(-5, 5)]))
    wr(u, W + 0x160, 'iii', r.randrange(100), r.randrange(100), r.randrange(65536))
    wr(u, PL + 0x28, '20i', *[r.choice([0, 0, 1, 30, 90]) for _ in range(20)])
    wr(u, PL + 0x190, 'i', r.randrange(1 << 30)); wr(u, PL + 0x5E0, 'i', r.choice([90, 90, 40, 15, 10]))
    wr(u, PPEV + 0x1A4, 'I', r.choice([0, 0x200, 0x4000, 0x4200, 0x200 | 0x40]))
    wr(u, PPEV + 0x20, '3f', *[r.choice([0.0, r.uniform(-300, 300)]) for _ in range(3)])
    wr(u, PPEV + 0x68, '6f', *[r.uniform(-30, 30) for _ in range(6)])
    wr(u, PPEV + 0x214, 'f', r.choice([90.0, 90.0, 40.0, 10.0]))
    wr(u, PPEV + 0x118, 'I', r.randrange(16))
OBJ = [(W, 0x180, 'bytes'), (WPEV, 0x2A4, 'bytes'), (PL, 0x900, 'bytes'), (PPEV, 0x2A4, 'bytes')]

def spawn(name):
    def a(r, u):
        objects(r, u); st = Stubs(u)
        st.add(fake(2), ['ecx']); eng(u, st, SETMODEL, 0, args=['s0', 's1$'])
        st.add(0x1372B0, ['esi'])
        post(lambda u: canon_s(u, WPEV, STRBASE))
        return [W]
    return a
def precache(r, u):
    objects(r, u); st = Stubs(u)
    eng(u, st, PRECM, 0, args=['s0$'], eax=r.randrange(1000)); eng(u, st, PRECS, 1, args=['s0$'], eax=r.randrange(1000))
    eng(u, st, PREVT, 2, args=['s0', 's1$'], eax=r.randrange(1 << 32)); st.add(0x1D4D0, ['s0', 's1$'], eax=r.randrange(1 << 32))
    return [W]
def iteminfo(r, u):
    objects(r, u); w_fields(r, u); wr(u, WPEV, 'I', r.randrange(0x1000))
    u.mem_write(SCRATCH + 0x8000, bytes(r.randrange(256) for _ in range(0x2C)))
    post(lambda u: canon(u, SCRATCH + 0x8008, SCRATCH + 0x8010))
    return [W, SCRATCH + 0x8000]
def deploy(r, u):
    objects(r, u); w_fields(r, u); st = Stubs(u)
    st.add(fake(0x1AC // 4), ['ecx'], eax=r.choice([0, 1, 7]))
    st.add(0x138A70, ['edi', 'eax$', 's0$', 's1', 's2$', 's3'], retn=0x10, eax=r.randrange(3))
    st.add(0x18D690, ['esi', 's0$', 's1', 's2'], retn=0xC, eax=r.randrange(3))
    return [W]
def std(orig, new, args, n=100, out=None, ret='eax'):
    return dict(orig=orig, new=new, args=args, orig_regs={'ecx': 0}, out=(out if out is not None else OBJ) + [logout()], ret=ret, n=n)
II = (SCRATCH + 0x8000, 0x2C, 'bytes')
CASES = [
    std(0x1BD5F0, 'CUMP45_Spawn', spawn('ump45'), ret=None),
    std(0x1BD660, 'CUMP45_Precache', precache, ret=None),
    std(0x1BD750, 'CUMP45_GetItemInfo', iteminfo, out=OBJ + [II]),
    std(0x1BD7B0, 'CUMP45_Deploy', deploy),
    std(0x1BD800, 'CUMP45_DeployViewModel', deploy),
]

GV2 = SCRATCH + 0x7400
def fire_setup(r, u):
    """state + stubs for the XXXFire functions (and the callers that end in them)"""
    objects(r, u); w_fields(r, u); st = Stubs(u)
    wr(u, 0x552B94, 'I', GV2)
    for g in (GV, GV2): wr(u, g + 0x28, '9f', *[r.uniform(-1, 1) for _ in range(9)])
    wr(u, 0x37C6E8, 'f', r.choice([0.0, 1.0, 0.5]))
    st.add(0x122950, ['eax', 's0'], retn=4)
    st.add(fake(0x170 // 4), ['ecx'])
    st.add(fake(0x178 // 4), ['ecx'])
    st.add(0x11A340, ['ecx', 's0'], retn=4)
    wr(u, 0x543148, 'I', fake(0x200)); st.add(fake(0x200), ['s0*12', 's1', 's2', 's3'])
    gp = [r.uniform(-50, 50) for _ in range(3)]
    st.add(fake(0x80 + 0x154 // 4), ['ecx'], retn=4, fn=lambda uc, rg, esp: wr(uc, struct.unpack('<I', uc.mem_read(esp + 4, 4))[0], '3f', *gp))
    wr(u, 0x527C0C, 'I', fake(0x201)); st.add(fake(0x201), ['s0', 's1'], st0=r.choice([r.uniform(-0.1, 0.1), r.uniform(0, 1), 0.3, 0.6]))
    do = [r.uniform(-1, 1) for _ in range(3)]
    st.add(0x156310, ['eax', 's0', 's1*0x38', 's1+0x44*12'], retn=8, fn=lambda uc, rg, esp: wr(uc, struct.unpack('<I', uc.mem_read(esp + 8, 4))[0] + 0x38, '3f', *do))
    st.add(0x18E0F0, ['s0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 'ebx*12', 'edi*12', 'esi', 'edx'])
    st.add(0x137C30, ['esi', 's0', 's1', 's2', 's3', 's4', 's5', 's6'], retn=0x1C)
    st.add(0x14AB30, ['edx', 's0', 's1'], st0=r.uniform(-2, 2))
    st.add(0x14AAD0, ['ecx', 'esi', 'eax'], eax=r.randrange(3, 11))
    wr(u, 0x527C08, 'I', fake(0x202)); st.add(fake(0x202), ['s0', 's1'], eax=r.randrange(32))
    wr(u, W + 0x128, '3f', *[r.uniform(-1, 1) for _ in range(3)])
    st.add(0x138D60, ['ecx', 'eax', 'ebx', 's0'], retn=4, eax=r.choice([0, 1]))
    return st
def fire(r, u):
    fire_setup(r, u)
    return [W, f2i(r.uniform(0, 0.5)), f2i(r.choice([0.1, 0.0875, 0.25]))]
def fire_caller(r, u):
    fire_setup(r, u); return [W]
CASES += [
    dict(std(0x1BD880, 'CUMP45_UMP45Fire', fire, ret=None), orig_regs={}),
    std(0x1BD840, 'CUMP45_PrimaryAttack', fire_caller, ret=None),
    std(0x1BDC70, 'CUMP45_Reload', fire_caller, ret=None),
]

OBJ_ALLOC = SCRATCH + 0x9000
def factory(r, u):
    objects(r, u); st = Stubs(u)
    pev = r.choice([0, WPEV])
    wr(u, ED + 0x7C, 'I', r.choice([0, 0, SCRATCH + 0x9800]))
    wr(u, WPEV + 0x208, 'I', r.choice([ED, ED, 0]))
    eng(u, st, CREATE, 3, eax=ED)   # (a failing CREATE_ENTITY makes the original read through a null pev)
    eng(u, st, ALLOC, 4, args=['s0', 's1'], eax=OBJ_ALLOC)
    return [pev]
def fact(orig, new):
    return dict(orig=orig, new=new, args=factory, orig_regs={'eax': 0}, out=[(OBJ_ALLOC, 8, 'bytes'), logout(4)], ret='eax', n=60)
def maxspeed(orig, new):
    def a(r, u):
        objects(r, u); w_fields(r, u); ftramp(u, orig, new); return [W]
    return dict(orig=FT_O, new='w3_ftramp', name=new, args=a, orig_regs={'ecx': 0}, out=[(OUTF, 4, 'bytes')], n=20)
def reload_zoom(r, u):
    st = fire_setup(r, u); st.add(fake(0x194 // 4), ['ecx']); return [W]
CASES += [
    std(0x1BD090, 'CSG550_PrimaryAttack', fire_caller, ret=None),
    dict(std(0x1BD140, 'CSG550_SG550Fire', fire, ret=None), orig_regs={}),
    std(0x1BD4E0, 'CSG550_Reload', reload_zoom, ret=None),
    maxspeed(0x1BD570, 'CSG550_GetMaxSpeed'),
    fact(0x1BD590, 'weapon_sg550'),
]

def grenade_setup(r, u):
    st = fire_setup(r, u)
    st.add(fake(0x80 + 0x6C // 4), ['ecx', 's0'], retn=4)
    st.add(fake(0x144 // 4), ['ecx'])
    st.add(0x152960, ['s0', 's1', 'esi$', 's2', 's3', 'ebx', 'edi'])
    st.add(0x117250, ['ebx', 's0$', 's1$', 's2'], retn=0xC)
    st.add(0x15DB90, ['edi', 's0', 's1', 's2', 's3', 's4', 's5', 's6'])
    st.add(0x15E200, ['edi', 's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7'])
    st.add(0x15DA30, ['edi', 's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 's8'])
    wr(u, 0x3A2AE8, 'i', r.randrange(12)); wr(u, PL + 0x1E0, 'i', r.randrange(3))
    st.add(fake(0x180 // 4), ['ecx', 's0', 's1'], retn=8)
    st.add(fake(0x1AC // 4), ['ecx'], eax=r.choice([0, 1, 7]))
    st.add(fake(0x1A0 // 4), ['ecx'])
    st.add(fake(0x198 // 4), ['ecx'])
    st.add(fake(0x80 + 0x128 // 4), ['ecx'])
    st.add(0x119120, ['eax', 'ebx'])
    wr(u, W + 0x160, 'BB', r.randrange(3), r.randrange(3))
    return st
def grenade(r, u):
    grenade_setup(r, u); return [W]
def grenade_arg(r, u):
    grenade_setup(r, u); return [W, r.randrange(2)]
def weapon_basics(cls, spawn_a, gii, dep, dvm, fac, pre=None):
    out = [std(spawn_a, cls + '_Spawn', spawn(cls), ret=None), std(gii, cls + '_GetItemInfo', iteminfo, out=OBJ + [II]),
           std(dep, cls + '_Deploy', deploy), fact(fac, 'weapon_' + cls[1:].lower())]
    if dvm: out.append(std(dvm, cls + '_DeployViewModel', deploy))
    if pre: out.append(std(pre, cls + '_Precache', precache, ret=None))
    return out
CASES += [fact(0x1BDCD0, 'weapon_ump45')]
CASES += weapon_basics('CFlashbang', 0x1BDD30, 0x1BDE10, 0x1BDE80, 0x1BDEC0, 0x1BE390, 0x1BDDB0) + [
    std(0x1BDF00, 'CFlashbang_Holster', grenade_arg, ret=None),
    std(0x1BDFA0, 'CFlashbang_WeaponIdle', grenade, ret=None, n=300),
    std(0x1BE340, 'CFlashbang_CanDeploy', grenade),
]

def rifle(cls, pa, fire_, rel, idle=None, extra=()):
    out = [std(pa, cls + '_PrimaryAttack', fire_caller, ret=None), dict(std(fire_, cls + '_' + cls[1:] + 'Fire', fire, ret=None), orig_regs={}),
           std(rel, cls + '_Reload', reload_zoom, ret=None)]
    if idle: out.append(std(idle, cls + '_WeaponIdle', grenade, ret=None))
    return out
CASES += weapon_basics('CG3SG1', 0x1BE3F0, 0x1BE560, 0x1BE5C0, 0x1BE600, 0x1BEB70, 0x1BE450) + rifle('CG3SG1', 0x1BE630, 0x1BE6E0, 0x1BEA80, 0x1BEB10)

CASES += weapon_basics('CSmokeGrenade', 0x1BEBD0, 0x1BECE0, 0x1BED50, 0x1BED90, 0x1BF2D0, 0x1BEC50) + [
    std(0x1BEDD0, 'CSmokeGrenade_Holster', grenade_arg, ret=None),
    std(0x1BEE70, 'CSmokeGrenade_PrimaryAttack', grenade, ret=None),
    std(0x1BEEE0, 'CSmokeGrenade_WeaponIdle', grenade, ret=None, n=300),
    std(0x1BF280, 'CSmokeGrenade_CanDeploy', grenade),
]

CASES += weapon_basics('CSCOUT', 0x1BF330, 0x1BF4E0, 0x1BF540, 0x1BF570, 0x1BF9C0, 0x1BF3D0) + rifle('CSCOUT', 0x1BF590, 0x1BF600, 0x1BF930) + [
    maxspeed(0x1BF9A0, 'CSCOUT_GetMaxSpeed')]
CASES += weapon_basics('CAUG', 0x1BFA20, 0x1BFBC0, 0x1BFC20, 0x1BFC70, 0x1C0240, 0x1BFA90) + rifle('CAUG', 0x1BFD20, 0x1BFDD0, 0x1C01D0) + [
    std(0x1BFCB0, 'CAUG_SecondaryAttack', fire_caller, ret=None)]

def rifle2(cls, pa, fire_, rel, idle=None):
    out = rifle(cls, pa, fire_, rel)
    if idle: out.append(std(idle, cls + '_WeaponIdle', grenade, ret=None))
    return out
CASES += weapon_basics('CUSP', 0x1C02A0, 0x1C0490, 0x1C04F0, 0x1C0560, 0x1C0D70, 0x1C0310) + rifle2('CUSP', 0x1C0680, 0x1C07E0, 0x1C0CA0, 0x1C0D00) + [
    std(0x1C05C0, 'CUSP_SecondaryAttack', grenade, ret=None)]

CASES += weapon_basics('CM3', 0x1C0DD0, 0x1C0F80, 0x1C0FE0, 0x1C1010, 0x1C15D0, 0x1C0E70) + [
    std(0x1C1030, 'CM3_PrimaryAttack', grenade, ret=None, n=300),
    std(0x1C13A0, 'CM3_Reload', grenade, ret=None, n=300),
    std(0x1C14C0, 'CM3_WeaponIdle', grenade, ret=None, n=300)]

CASES += weapon_basics('CAWP', 0x1C1630, 0x1C1830, 0x1C1890, 0x1C18C0, 0x1C1E40, 0x1C16D0) + rifle('CAWP', 0x1C19B0, 0x1C1A60, 0x1C1DB0) + [
    std(0x1C18E0, 'CAWP_SecondaryAttack', grenade, ret=None)]

CASES += weapon_basics('CXM1014', 0x1C1EA0, 0x1C1FE0, 0x1C2040, 0x1C2070, 0x1C2610, 0x1C1F00) + [
    std(0x1C2090, 'CXM1014_PrimaryAttack', grenade, ret=None, n=300),
    std(0x1C23A0, 'CXM1014_Reload', grenade, ret=None, n=300),
    std(0x1C2500, 'CXM1014_WeaponIdle', grenade, ret=None, n=300)]

def c4_spawn(r, u):
    a = spawn('c4')(r, u)
    st = Stubs.__new__(Stubs); st.u = u; st.n = 40
    eng(u, st, 0x527B08, 5, args=['s0'])
    wr(u, WPEV + 0x1CC, 'I', r.choice([0, 0, 77]))
    return a
KV = SCRATCH + 0x8800
def c4_kv(r, u):
    objects(r, u); st = Stubs(u)
    key = r.choice([b'detonatedelay', b'detonatetarget', b'defusetarget', b'other', b'detonatedelayx'])
    val = r.choice([b'12.5', b'3', b'target_1'])
    u.mem_write(KV + 0x100, key + b'\0'); u.mem_write(KV + 0x200, val + b'\0')
    wr(u, KV, 'IIIi', 0, KV + 0x100, KV + 0x200, 7)
    eng(u, st, 0x527BAC, 6, args=['s0$'], eax=r.randrange(1000))
    return [W, KV]
CASES += weapon_basics('CC4', 0x1C2670, 0x1C2790, 0x1C2800, 0x1C2850, 0x1C3200, 0x1C2740)[1:] + [
    std(0x1C2670, 'CC4_Spawn', c4_spawn, ret=None),
    std(0x1C2890, 'CC4_Holster', grenade_arg, ret=None),
    std(0x1C2E70, 'CC4_WeaponIdle', grenade, ret=None, n=300),
    std(0x1C2F60, 'CC4_KeyValue', c4_kv, ret=None, out=OBJ + [(KV, 0x10, 'bytes'), logout()]),
]

CASES += weapon_basics('CSG552', 0x1C3260, 0x1C33E0, 0x1C3440, 0x1C3490, 0x1C3A20, 0x1C32D0) + rifle('CSG552', 0x1C34D0, 0x1C3580, 0x1C3980) + [
    maxspeed(0x1C3A00, 'CSG552_GetMaxSpeed')]

CASES += weapon_basics('CTMP', 0x1C3A80, 0x1C3BC0, 0x1C3C20, 0x1C3C70, 0x1C4130, 0x1C3B00) + rifle('CTMP', 0x1C3CC0, 0x1C3D00, 0x1C40D0)

CASES += weapon_basics('CShieldGun', 0x1C4190, 0x1C4320, 0x1C4390, 0x1C43F0, 0x1C4AC0, 0x1C4210) + [
    std(0x1C4A10, 'CShieldGun_Reload', fire_caller, ret=None), std(0x1C4A70, 'CShieldGun_WeaponIdle', grenade, ret=None)]

CASES += weapon_basics('CAK47', 0x1C4B20, 0x1C4CA0, 0x1C4D00, 0x1C4D50, 0x1C5280, 0x1C4B90) + rifle('CAK47', 0x1C4D90, 0x1C4E30, 0x1C5220)
CASES += weapon_basics('CP228', 0x1C52E0, 0x1C5460, 0x1C54C0, 0x1C5500, 0x1C5A10, 0x1C5350) + rifle2('CP228', 0x1C5540, 0x1C55F0, 0x1C5960, 0x1C59B0)
CASES += weapon_basics('CMAC10', 0x1C5A70, 0x1C5BD0, 0x1C5C30, 0x1C5C80, 0x1C61B0, 0x1C5AE0) + rifle2('CMAC10', 0x1C5CC0, 0x1C5D00, 0x1C6100, 0x1C6160)

def deploy_rnd(r, u):
    st = grenade_setup(r, u)
    st.add(0x138A70, ['edi', 'eax$', 's0$', 's1', 's2$', 's3'], retn=0x10, eax=r.randrange(3))
    st.add(0x18D690, ['esi', 's0$', 's1', 's2'], retn=0xC, eax=r.randrange(3))
    return [W]
def msg_setup(r, u):
    st = grenade_setup(r, u)
    for k, (a, args) in enumerate(((0x527B58, ['s0', 's1', 's2', 's3']), (0x527B60, ['s0']), (0x527B78, ['s0$']), (0x527B5C, []))):
        eng(u, st, a, 10 + k, args=args)
    wr(u, 0x5529EC, 'I', r.randrange(100))
    return [W]
CASES += weapon_basics('CGLOCK18', 0x1C6210, 0x1C6410, 0x1C6470, 0x1C6500, 0x1C6C40, 0x1C6290)[:2] + weapon_basics('CGLOCK18', 0x1C6210, 0x1C6410, 0x1C6470, 0x1C6500, 0x1C6C40, 0x1C6290)[3:4] + [
    std(0x1C6290, 'CGLOCK18_Precache', precache, ret=None),
    std(0x1C6470, 'CGLOCK18_Deploy', deploy_rnd), std(0x1C6500, 'CGLOCK18_DeployViewModel', deploy_rnd),
    std(0x1C6580, 'CGLOCK18_SecondaryAttack', msg_setup, ret=None),
    std(0x1C6B30, 'CGLOCK18_Reload', grenade, ret=None), std(0x1C6B90, 'CGLOCK18_WeaponIdle', grenade, ret=None, n=300)]

CASES += weapon_basics('CHEGrenade', 0x1C6CA0, 0x1C6DD0, 0x1C6E40, 0x1C6E80, 0x1C7360, 0x1C6D10) + [
    std(0x1C6EC0, 'CHEGrenade_CanHolster', grenade), std(0x1C6EE0, 'CHEGrenade_Holster', grenade_arg, ret=None),
    std(0x1C6F80, 'CHEGrenade_WeaponIdle', grenade, ret=None, n=300), std(0x1C7310, 'CHEGrenade_CanDeploy', grenade)]
