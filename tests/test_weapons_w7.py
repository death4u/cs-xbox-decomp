"""weapon tests (agent w7; continues tests/test_weapons_w3.py, whose helpers it uses).  ONLY=name,name runs a subset."""
import os
from w3lib import *
from test_weapons_w3 import (eng, w_fields, OBJ, spawn, precache, iteminfo, deploy, std, II, fire_setup, fire, fire_caller,
                             fact, maxspeed, reload_zoom, grenade_setup, grenade, grenade_arg, weapon_basics, rifle, rifle2,
                             deploy_rnd, msg_setup)
CASES = []
def fire_semi(r, u):
    """fire() with the shot counter mostly at 0 (semi-automatic weapons fire only the first shot of a pull)"""
    a = fire(r, u); wr(u, W + 0x124, 'i', r.choice([-1, 0, 0, 0, 3])); wr(u, W + 0xD8, 'i', r.choice([0, 1, 2, 7])); return a
def fire4b(r, u):
    a = fire4(r, u); wr(u, W + 0x124, 'i', r.choice([-1, 0, 0, 3])); wr(u, W + 0xD8, 'i', r.choice([0, 1, 2, 7])); return a
def semi(c): return dict(c, args=fire_semi, n=300)
def fire4(r, u):
    fire_setup(r, u)
    return [W, f2i(r.uniform(0, 0.5)), f2i(r.choice([0.1, 0.0825, 0.25])), r.choice([0, 1, 1, 2])]

CASES += weapon_basics('CFamas', 0x1C73C0, 0x1C75A0, 0x1C7600, 0x1C7660, 0x1C7D20, 0x1C7440) + [
    std(0x1C76B0, 'CFamas_SecondaryAttack', msg_setup, ret=None),
    std(0x1C7770, 'CFamas_PrimaryAttack', fire_caller, ret=None),
    dict(std(0x1C7850, 'CFamas_FamasFire', fire4, ret=None), orig_regs={}),
    std(0x1C7CB0, 'CFamas_Reload', reload_zoom, ret=None),
]

CASES += weapon_basics('CM4A1', 0x1C7D80, 0x1C7F80, 0x1C7FE0, 0x1C8060, 0x1C8900, 0x1C7E00) + rifle('CM4A1', 0x1C8160, 0x1C8270, 0x1C8820) + [
    std(0x1C80D0, 'CM4A1_SecondaryAttack', grenade, ret=None), std(0x1C8890, 'CM4A1_WeaponIdle', grenade, ret=None)]

CASES += weapon_basics('CDEAGLE', 0x1C8960, 0x1C8AE0, 0x1C8B80, 0x1C8B40, 0x1C9060, 0x1C89D0) + rifle2('CDEAGLE', 0x1C8BC0, 0x1C8C70, 0x1C8FE0, 0x1C9030)
CASES += [semi(c) for c in CASES if c['new'] == 'CDEAGLE_DEAGLEFire']

# knife: traces, the hit entity, lag compensation, multi-damage
ENT, ENTVT, LAG, LAGVT, ED2 = SCRATCH + 0x20000, SCRATCH + 0x20800, SCRATCH + 0x21000, SCRATCH + 0x21800, SCRATCH + 0x22000
OBJK = [(W, 0x1A0, 'bytes')] + OBJ[1:]
def trace_setup(r, u, st, hit=None):
    """trace stubs: every trace writes a random result (fraction 1 or not, end position, pHit)"""
    res = []
    for _ in range(40):
        frac = r.choice([1.0, 1.0, 0.5, 0.25, r.uniform(0, 1)])
        res.append((frac, [r.uniform(-100, 100) for _ in range(3)], r.choice([0, ED2, ED2]) if hit is None else hit))
    k = [0]
    def put(uc, p):
        f, e, h = res[k[0] % 40]; k[0] += 1
        uc.mem_write(p, struct.pack('<4i f 3f f 3f I i', *[r.randrange(2) for _ in range(4)], f, *e, 0.5, 0, 0, 1, h, 3))
    def sp(n): return lambda uc, rg, esp: put(uc, struct.unpack('<I', uc.mem_read(esp + 4 + 4 * n, 4))[0])
    wr(u, 0x527B1C, 'I', fake(0x210)); st.add(fake(0x210), ['s0*12', 's1*12', 's2', 's3'], fn=sp(4))
    wr(u, 0x527B28, 'I', fake(0x211)); st.add(fake(0x211), ['s0*12', 's1*12', 's2', 's3', 's4'], fn=sp(5))
    st.add(0x18E020, ['ebx*12', 'edx*12'], fn=lambda uc, rg, esp: put(uc, rg['eax']))
    client = struct.unpack('<I', u.mem_read(G_CLIENT, 4))[0]
    wr(u, 0x527BB4, 'I', fake(0x212)); st.add(fake(0x212), ['s0'], eax=r.choice([0, ED2]) if client else ED2)
def knife_setup(r, u):
    st = grenade_setup(r, u)
    wr(u, W + 0x80, 'i', r.randrange(-3, 5))
    client = struct.unpack('<I', u.mem_read(G_CLIENT, 4))[0]
    trace_setup(r, u, st)   # (the server side dereferences the hit entity without a check: keep it valid there)
    wr(u, ED2 + 0x7C, 'I', r.choice([ENT, ENT, ENT, 0]) if client else ENT)
    for i in range(0x40): wr(u, ENTVT + 4 * i, 'I', fake(0x300 + i)); wr(u, LAGVT + 4 * i, 'I', fake(0x380 + i))
    wr(u, ENT, 'I', ENTVT); wr(u, LAG, 'I', LAGVT); wr(u, 0x552B08, 'I', LAG)
    st.add(fake(0x300 + 0x2C // 4), ['ecx'], eax=r.choice([0, 1, 2, 3]))
    st.add(fake(0x300 + 0x34 // 4), ['ecx', 's0', 's1', 's2', 's3', 's4', 's5*0x38', 's6'], retn=0x1C,
           fn=lambda uc, rg, esp: wr(uc, 0x5283D8, 'IfI', *r.choice([(0, 0.0, 0), (ENT, 15.0, 0x1002)])))
    st.add(fake(0x300 + 0x38 // 4), ['ecx', 's0', 's1', 's2', 's3'], retn=0x10)
    st.add(fake(0x300 + 0x98 // 4), ['ecx'], eax=r.choice([0, 1]))
    st.add(fake(0x300 + 0x9C // 4), ['ecx'], eax=r.choice([0, 1]))
    st.add(fake(0x380 + 2), ['ecx', 's0', 's1'], retn=8)
    st.add(fake(0x380 + 4), ['ecx'])
    st.add(0x152DD0, ['s0*0x38', 's1', 's2', 's3', 's4', 's5', 's6', 's7'], st0=0.5)
    wr(u, 0x527C08, 'I', fake(0x202)); st.add(fake(0x202), ['s0', 's1'], eax=r.randrange(5))
    wr(u, WPEV + 0x104, 'f', r.uniform(-1, 1)); wr(u, 0x5283D8, 'IfI', 7, 1.0, 2)
    return st
def knife(r, u):
    knife_setup(r, u); return [W]
def knife_arg(r, u):
    knife_setup(r, u); return [W, r.choice([0, 1])]
MD = (0x5283D8, 12, 'bytes')
def fhi(r, u):
    st = knife_setup(r, u)
    src, mins, maxs, tr = SCRATCH + 0x23000, SCRATCH + 0x23010, SCRATCH + 0x23020, SCRATCH + 0x23040
    wr(u, src, '3f', *[r.uniform(-100, 100) for _ in range(3)]); wr(u, mins, '3f', -16, -16, -18); wr(u, maxs, '3f', 16, 16, 32)
    wr(u, tr, '4i f 3f f 3f I i', 0, 0, 0, 0, 1.0, *[r.uniform(-100, 100) for _ in range(3)], 0, 0, 0, 0, 0, 0)
    return [src, tr, mins, maxs, r.choice([ED, 0])]
CASES += [
    std(0x1C90C0, 'CKnife_Spawn', spawn('knife'), ret=None), std(0x1C9120, 'CKnife_Precache', precache, ret=None),
    std(0x1C9280, 'CKnife_GetItemInfo', iteminfo, out=OBJ + [II]), fact(0x1CA1C0, 'weapon_knife'),
    std(0x1C92D0, 'CKnife_Deploy', deploy_rnd), std(0x1C9350, 'CKnife_DeployViewModel', deploy_rnd),
    dict(orig=0x1C93C0, new='FindHullIntersection', args=fhi, orig_regs={'edx': 0, 'eax': 2, 'ecx': 3},
         out=[(SCRATCH + 0x23040, 0x38, 'bytes'), logout()], ret=None, n=300),
    std(0x1C95F0, 'CKnife_Swing', knife_arg, out=OBJK + [MD], n=400) | {'orig_regs': {}},
    std(0x1C9C40, 'CKnife_Stab', knife_arg, out=OBJK + [MD], n=400) | {'orig_regs': {}},
    std(0x1C95C0, 'CKnife_PrimaryAttack', knife, out=OBJK + [MD], ret=None),
    std(0x1C95D0, 'CKnife_SecondaryAttack', knife, out=OBJK + [MD], ret=None),
]

CASES += weapon_basics('CMP5N', 0x1CA220, 0x1CA3A0, 0x1CA400, 0x1CA450, 0x1CA910, 0x1CA290)[:3] + [fact(0x1CA910, 'weapon_mp5navy'),
    std(0x1CA450, 'CMP5N_DeployViewModel', deploy), std(0x1CA290, 'CMP5N_Precache', precache, ret=None)] + rifle('CMP5N', 0x1CA490, 0x1CA4D0, 0x1CA8B0)

CASES += weapon_basics('CELITE', 0x1CA970, 0x1CAB50, 0x1CABB0, 0x1CAC10, 0x1CB300, 0x1CA9E0) + rifle2('CELITE', 0x1CAC60, 0x1CAD10, 0x1CB250) + [
    std(0x1CB2A0, 'CELITE_WeaponIdle', grenade, ret=None)]
CASES += [semi(c) for c in CASES if c['new'] == 'CELITE_ELITEFire']

CASES += weapon_basics('CP90', 0x1CB360, 0x1CB4F0, 0x1CB550, 0x1CB5A0, 0x1CBB30, 0x1CB3E0) + rifle('CP90', 0x1CB5F0, 0x1CB680, 0x1CBA60) + [
    std(0x1CBAC0, 'CP90_WeaponIdle', grenade, ret=None)]

CASES += weapon_basics('CGalil', 0x1CBB90, 0x1CBD00, 0x1CBD60, 0x1CBDB0, 0x1CC300, 0x1CBBF0) + rifle('CGalil', 0x1CBDF0, 0x1CBEB0, 0x1CC2A0)

CASES += [std(0x1C6640, 'CGLOCK18_PrimaryAttack', fire_caller, ret=None),
          dict(std(0x1C67A0, 'CGLOCK18_GLOCK18Fire', fire4, ret=None), orig_regs={}),
          dict(std(0x1C67A0, 'CGLOCK18_GLOCK18Fire', fire4b, ret=None), orig_regs={}, n=300)]

def shield_setup(r, u):
    st = grenade_setup(r, u); wr(u, PL + 0x5D8, 'I', r.randrange(1 << 32)); wr(u, PL + 0x868, '16s', bytes(r.randrange(256) for _ in range(16)))
    wr(u, W + 0x14C, 'i', r.randrange(64)); wr(u, PL + 0x8B0, 'I', r.randrange(1 << 32)); return st
def shield(r, u): shield_setup(r, u); return [W]
def shield_fire(r, u):
    a = fire_semi(r, u); wr(u, W + 0x14C, 'i', r.randrange(64)); wr(u, PL + 0x868, '16s', bytes(r.randrange(256) for _ in range(16))); return a
OBJS = [(W, 0x180, 'bytes'), (WPEV, 0x2A4, 'bytes'), (PL, 0x900, 'bytes'), (PPEV, 0x2A4, 'bytes')]
CASES += [std(0x1C4430, 'CShieldGun_PrimaryAttack', fire_caller, ret=None),
          std(0x1C4500, 'CShieldGun_SecondaryAttack', shield, ret=None),
          dict(std(0x1C4630, 'CShieldGun_ShieldGunFire', shield_fire, ret=None), orig_regs={}, n=300)]

_only = os.environ.get('ONLY')
if _only: CASES = [c for c in CASES if any(k.lower() in c.get('name', c['new']).lower() for k in _only.split(','))]
