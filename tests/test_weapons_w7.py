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

# C4: arming, planting (server side: messages, bots, log), the map's C4 Use
AUTH, GRULES, BOTS, BOTSVT = SCRATCH + 0x24000, SCRATCH + 0x24100, SCRATCH + 0x24200, SCRATCH + 0x24300
def c4_setup(r, u):
    st = grenade_setup(r, u)
    for k, (a, args) in enumerate(((0x527B58, ['s0', 's1', 's2', 's3']), (0x527B60, ['s0']), (0x527B78, ['s0$']), (0x527B5C, []),
                                   (0x527B68, ['s0']), (0x527B6C, ['s0']), (0x527BBC, ['s0']), (0x527C38, ['s0', 's1']),
                                   (0x527C64, ['s0']), (0x527CDC, ['s0']))):
        eng(u, st, a, 10 + k, args=args, eax={0x527BBC: r.randrange(32), 0x527C64: r.randrange(1000), 0x527CDC: AUTH}.get(a, 0))
    u.mem_write(AUTH, b'STEAM_0:1:%d\0' % r.randrange(1000))
    wr(u, 0x5529EC, 'I', r.randrange(100))
    st.add(0x143920, ['s0$']); st.add(0xE4D30, [])
    st.add(0x15DFC0, ['eax', 's0', 's1', 's2', 's3', 's4', 's5'], eax=r.choice([0, SCRATCH + 0x24400]))
    st.add(0x14BC80, ['s0$', 's1$', 's2', 's3$'])
    st.add(0x119050, ['esi', 's0'], retn=4)
    st.add(0x119120, ['eax', 'ebx'])
    for i in range(0x10): wr(u, BOTSVT + 4 * i, 'I', fake(0x3C0 + i))
    wr(u, BOTS, 'I', BOTSVT); wr(u, 0x552A8C, 'I', BOTS); st.add(fake(0x3C0 + 9), ['ecx', 's0', 's1', 's2'], retn=0xC)
    wr(u, 0x552ADC, 'I', r.choice([0, GRULES])); wr(u, GRULES + 0x84, 'i', -5)
    wr(u, 0x552B9C, 'B', r.randrange(2)); wr(u, PL + 0x3DC, 'I', r.randrange(8))
    t = struct.unpack('<f', u.mem_read(GV, 4))[0]
    wr(u, W + 0x164, 'f', r.choice([0.0, t + 1, t - 1, t + 0.5, t + 0.75, t]))
    wr(u, WPEV + 0x1F8, 'f', r.choice([0.0, 0.0, 35.7, -3.2]))
    wr(u, PPEV + 0x1D0, 'I', r.randrange(0x100))
    return st
def c4(r, u):
    c4_setup(r, u); return [W]
CASES += [std(0x1C2930, 'CC4_PrimaryAttack', c4, ret=None, n=500)]

PL2, GRN = SCRATCH + 0x25000, SCRATCH + 0x26000   # player 1; grenades (0x400 each: object, pev at +0x200, edict at +0x300)
def c4_use(r, u):
    st = c4_setup(r, u)
    wr(u, W + 0xB0, 'I', r.choice([0, 0, 0, PL]))
    wr(u, GV + 0x90, 'i', r.choice([0, 1, 16, 16]))
    ed1 = ED + 0x800
    wr(u, 0x527BC0, 'I', fake(0x230)); st.add(fake(0x230), ['s0'], eax=r.choice([0, ed1, ed1, ed1]))
    wr(u, ed1, 'i', r.choice([0, 0, 0, 1])); wr(u, ed1 + 0x7C, 'I', r.choice([0, PL2, PL2]))
    wr(u, PL2 + 4, 'I', PPEV); wr(u, PL2 + 0x3E0, 'I', r.randrange(1 << 32))
    t = struct.unpack('<f', u.mem_read(GV, 4))[0]
    n = r.randrange(5); eds = []
    for i in range(n):
        g = GRN + 0x400 * i
        wr(u, g + 4, 'I', g + 0x200); wr(u, g + 0x200 + 0x208, 'I', g + 0x300); wr(u, g + 0x300 + 0x7C, 'I', r.choice([g, g, g, 0]))
        wr(u, g + 0x191, 'B', r.randrange(2)); wr(u, g + 0x1A8, 'f', r.choice([t, t + 1]))
        wr(u, g + 0x200 + 0x1C8, 'ii', -1, -1); eds.append(g + 0x300)
    def find(uc, rg, esp):
        start = struct.unpack('<I', uc.mem_read(esp + 4, 4))[0]
        if start == 0: return eds[0] if eds else 0
        return eds[eds.index(start) + 1] if start in eds and eds.index(start) + 1 < len(eds) else 0
    wr(u, 0x527AD8, 'I', fake(0x231)); st.add(fake(0x231), ['s0', 's1$', 's2$'], fn=find)
    wr(u, 0x527BB8, 'I', fake(0x232)); st.add(fake(0x232), ['s0'], eax=r.choice([1, 1, 1, 0]))
    st.add(0x14FBA0, ['ecx'])
    wr(u, WPEV + 0x1C8, 'I', r.randrange(1000)); wr(u, WPEV + 0x1EC, 'I', r.randrange(1000))
    return [W, 0, 0, 0, 0]
CASES += [dict(std(0x1C3020, 'CC4_Use', c4_use, ret=None, n=400,
                   out=OBJ + [(PL2, 0x400, 'bytes'), (GRN, 0x1400, 'bytes'), (GRULES, 0x100, 'bytes')]))]

# client HUD (ammo.cpp)
MSG, SLOTOUT = SCRATCH + 0x27000, SCRATCH + 0x28000
def weaponlist(r, u):
    st = Stubs(u); st.add(0x1AAB50, ['esi'])
    name = r.choice([b'weapon_ak47', b'weapon_xyz', b'w', b''])
    wid = r.choice([4, 6, 29, 1, 17, 31, 0])
    body = bytes([r.randrange(256), r.choice([255, 30, 90]), r.randrange(256), r.choice([255, 1]), r.randrange(256), r.randrange(256), wid, r.randrange(256)])
    msg = name + b'\0' + body
    size = r.choice([len(msg)] * 4 + [len(name) + 1 + 6, len(name) + 1 + 7, len(name) + 3])
    u.mem_write(MSG, msg)
    sid = wid if size > len(name) + 1 + 6 else -1
    def canon(u):
        a = 0x545B08 + sid * 0x14C
        b = bytearray(u.mem_read(a, 0x14C)); n = b.index(0) if 0 in b[:128] else 128
        b[n:128] = bytes(128 - n); b[0x9C:0xA0] = bytes(4); b[0xA8:] = bytes(0x14C - 0xA8)
        u.mem_write(SLOTOUT, bytes(b))
    post(canon)
    return [0, size, MSG]
def crosshair(r, u):
    wr(u, W + 0x4C, '4i', 1, 2, 3, r.randrange(-2, 7)); return [W]
CASES += [dict(orig=0x1ABF30, new='CHudAmmo_MsgFunc_WeaponList', args=weaponlist, orig_regs={'edx': 1, 'ecx': 2},
               out=[(SLOTOUT, 0x14C, 'bytes'), (0x548F3C, 16, 'bytes'), logout(4)], ret='eax', n=200),
          dict(orig=0x1AC3F0, new='CHudCrosshair_NextColor', args=crosshair, orig_regs={'eax': 0}, out=[(W + 0x4C, 16, 'bytes')], n=50)]

VP, VMENU, VMENUVT = SCRATCH + 0x29000, SCRATCH + 0x2A000, SCRATCH + 0x2A100
def hud_setup(r, u):
    st = Stubs(u)
    wr(u, 0x552B7C, 'I', r.choice([0, VP, VP])); wr(u, VP + 0xA20, 'I', r.choice([0, VMENU]))
    for i in range(0x100): wr(u, VMENUVT + 4 * i, 'I', fake(0x400 + (i & 0x3F)))
    wr(u, VMENU, 'I', VMENUVT); st.add(fake(0x400 + (0x208 // 4 & 0x3F)), ['ecx', 's0'], retn=4, eax=r.choice([0, 0, 0x100, 1]))
    wr(u, 0x563ACC, 'i', r.choice([0, 0, 0, 1])); st.add(0x1D7E00, ['esi', 'edx'])
    wr(u, 0x563F8C, 'B', r.choice([0, 0, 0, 1])); wr(u, 0x562464, 'i', r.choice([0, 0, 0, 1, 2, 4]))
    wr(u, 0x563F88, 'I', r.choice([0x80000000 | r.randrange(1 << 31), 0x80000000 | r.randrange(1 << 31), 0x80000000, r.randrange(1 << 31)]))
    # GetCvarFloat: a different value per call (the stub's st0 slot is rewritten before each return)
    vals = [r.choice([0.0, 1.0, 0.5, 3.0]) for _ in range(4)]; cnt = [0]; k = st.n
    def cv(uc, rg, esp):
        uc.mem_write(TRAMP + 0x20 * k + 0x18, struct.pack('<f', vals[cnt[0] % 4])); cnt[0] += 1
    wr(u, 0x543124, 'I', fake(0x240)); st.add(fake(0x240), ['s0$'], st0=0.0, fn=cv)
    wr(u, 0x543134, 'I', fake(0x241)); st.add(fake(0x241), ['s0$'])
    wr(u, 0x543140, 'I', fake(0x242)); st.add(fake(0x242), ['s0$', 's1'])
    wpns = [0x545B08 + 0x14C * i for i in range(32)]
    for i, a in enumerate(wpns):
        u.mem_write(a, b'weapon_%d\0' % i); wr(u, a + 0x90, 'ii', r.randrange(6), r.randrange(22)); wr(u, a + 0xA0, 'i', i)
    for sl in range(5):
        for pos in range(22): wr(u, 0x548488 + 4 * (sl * 22 + pos), 'I', r.choice([0, 0, 0, r.choice(wpns)]))
    wr(u, 0x548730, 'I', r.choice([0, 1, r.choice(wpns), r.choice(wpns)]))
    wr(u, 0x552C78, 'if', -1, -1.0); wr(u, 0x562460, 'i', r.randrange(4)); wr(u, 0x5BDAA8, 'f', r.uniform(0, 100))
    return st
def slot_in(r, u):
    hud_setup(r, u); return [r.choice([0, 1, 2, 3, 4, 5, 6])]
def slot_pos(r, u):
    hud_setup(r, u); return [r.choice([0, 1, 2, 3, 4, 5, 6]), r.randrange(22)]
HUDOUT = [(0x548730, 4, 'bytes'), (0x552C78, 8, 'bytes'), logout(8)]
CASES += [dict(orig=0x1AC1A0, new='CHudAmmo_SlotInput', args=slot_in, orig_regs={'eax': 0}, out=HUDOUT, n=400),
          dict(orig=0x1AC320, new='CHudAmmo_SlotInputPos', args=slot_pos, orig_regs={'eax': 0}, out=HUDOUT, n=300)]

HUDAMMO = SCRATCH + 0x2B000
def next_weapon(r, u):
    st = hud_setup(r, u)
    names = [b'weapon_flashbang', b'weapon_hegrenade', b'weapon_smokegrenade', b'weapon_c4', b'weapon_ak47', b'weapon_c4x']
    for i in range(32):
        if r.random() < 0.5: u.mem_write(0x545B08 + 0x14C * i, r.choice(names) + b'\0')
        wr(u, 0x545B08 + 0x14C * i, 'I', struct.unpack('<I', u.mem_read(0x545B08 + 0x14C * i, 4))[0])
    # HasAmmo reads the weapon's ammo fields and the ammo counts
    for i in range(32): wr(u, 0x545B08 + 0x14C * i + 0x80, 'iiii', r.randrange(-1, 4), 0, r.choice([-1, 30]), 0); wr(u, 0x545B08 + 0x14C * i + 0xA4, 'i', r.randrange(-1, 3))
    wr(u, 0x545B08 + 0x2B90, '32i', *[r.randrange(3) for _ in range(32)])
    wr(u, HUDAMMO + 0x1C, 'I', r.choice([0, 0x545B08 + 0x14C * r.randrange(32)]))
    t = struct.unpack('<f', u.mem_read(GV, 4))[0]
    wr(u, 0x5BDAA8, 'f', r.choice([t - 0.5, t - 5, t]))
    wr(u, G_GLOBALS, 'I', GV)
    return [HUDAMMO]
CASES += [dict(orig=0x1AC490, new='CHudAmmo_NextWeapon', args=next_weapon, out=HUDOUT + [(0x563ACC, 4, 'bytes'), (0x5BDAA8, 4, 'bytes')], n=500)]

_only = os.environ.get('ONLY')
if _only: CASES = [c for c in CASES if any(k.lower() in c.get('name', c['new']).lower() for k in _only.split(','))]
