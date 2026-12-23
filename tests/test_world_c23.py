"""tests of world.cpp, monsters.cpp, observer.cpp and the Xbox buy menu (agent 3)"""
from c23lib import *
from test_combat_c23 import mon, world, tr, _fac, spf
size(a159DD0=9, a15A100=9, a15A660=9, a15B540=406, a15B3D0=78)
GS, HEADQ = 0x562318, 0x5425E0
def _dspawn(e): e.f(e.globals + 0x14, e.r.choice([0.0, 1.0])); return [e.ent(skin=e.r.choice([-1, 0, 5]), spawnflags=e.r.choice([0, 0x800]), targetname=e.r.choice([0, e.string('t')]))]
def _decal(use):
    def f(e):
        client(e); s = e.ent(origin=vec(e), skin=5); w = e.ent(modelindex=1); o = e.ent(modelindex=7); tr(e, [w, o, o]); e.engine('IndexOfEdict', lambda a: 0 if a[0] == e.edict(w) else 0x10003 if B(e, .1) else 5)
        k = e.r.choice([0, 0x10000, 4]); e.engine('IndexOfEdict', lambda a: 0 if a[0] == e.edict(w) else 5 + k); return [s] + ([0, 0, 3, 1.0] if use else [])
    return f
def kvd(e, keys, vals): k = e.alloc(16); e.wi(k, 0, e.cstr(e.r.choice(keys + ['zzz'])), e.cstr(e.r.choice(vals)), 5); return k
def _dkv(e): e.engine('DecalIndex', e.r.choice([-1, 0, 9])); return [e.ent(), kvd(e, ['texture', 'texture'], ['{blood1'])]
def _initq(e): l = [e.alloc(0x324) for _ in range(32)]; e.engine('CreateNamedEntity', l); return []
def que(e, n=4):
    l = [e.ent(model=9, modelindex=8) for _ in range(n)]
    for a, b in zip(l, l[1:] + l[:1]): e.set(e.pev(a), 'entvars_t', owner=e.edict(b))
    e.wi(HEADQ, e.edict(l[0])); return l
def _copyq(e): client(e); que(e); p = e.ent(effects=e.r.choice([0, 1, 0x80]), angles=vec(e), velocity=vec(e), origin=vec(e), mins=vec(e), maxs=vec(e), frame=3.0, sequence=4, animtime=5.0, model=66, modelindex=6, colormap=7, deadflag=2); return [e.pev(p)]
def _clearq(e):
    l = que(e, e.r.choice([1, 4]))
    if B(e, .2): e.wi(HEADQ, 0)
    if B(e, .2): e.set(e.pev(l[-1]), 'entvars_t', owner=0)
    return []
NM = ['door1', 'door12', 'x', 'lift']
def glob(e, at=None):
    s = at or e.alloc(8); l = [e.alloc(0x68) for _ in range(e.r.randrange(4))]
    for i, a in enumerate(l): e.w(a, NM[i].encode() + b'\0'); e.w(a + 0x40, b'c1a0\0'); e.wi(a + 0x60, e.r.randrange(3), l[i + 1] if i + 1 < len(l) else 0)
    e.wi(s, l[0] if l else 0, len(l) + (e.r.random() < .1)); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')]); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], [e.alloc(0x68) for _ in range(5)]); return s
def _find(e): return [glob(e), e.r.choice([0, e.string('door12'), e.string('x'), e.string('door'), e.string('none')])]
def _dump(e): return [glob(e)]
def _eadd(e): return [glob(e), e.string('lift2'), e.string('c1a3'), 1]
def _gsave(e): e.stub('CSave_WriteFields', [B(e, .85) for _ in range(5)]); return [glob(e), e.alloc(16)]
def _rf(e):
    k = [0]; n = e.r.randrange(4); r = [B(e, .9) for _ in range(6)]
    def f(e, a):
        if e.cs(a[1]) == b'GLOBAL': e.wi(a[2] + 4, n)
        else: e.u.mem_write(a[2], b'ent%d\0' % k[0]); e.u.mem_write(a[2] + 0x40, b'map%d\0' % k[0]); e.u.mem_write(a[2] + 0x60, b'\1\0\0\0'); k[0] += 1
    e.stub('CRestore_ReadFields', r, f)
def _grest(e): _rf(e); return [glob(e), e.alloc(16)]
def _eupd(e): return _find(e) + [e.string('c2a5')]
def _sgs(e): glob(e, GS); e.stub('CSave_WriteFields', [B(e, .9) for _ in range(5)]); return [e.alloc(0x100)]
def _rgs(e): glob(e, GS); _rf(e); return [e.alloc(0x100)]
def _reset(e): glob(e, GS); return []
def _wspawn(e):
    e.set(e.globals, 'globalvars_t', mapname=e.string('de_dust')); b = e.cstr('Mission text' * 60); c = e.r.choice; e.b(0x527890, *[7] * 512)
    e.engine('LoadFileForMe', [c([0, b, b]), c([0, b, b])], lambda e, a, n=[c([0, 5]), c([0, 5])]: e.wi(a[1], n[0])); e.engine('CVarGetFloat', 1.0); return [e.ent()]
def _wpre(e):
    client(e, .2); e.stub_addr(0x22C609, 'free', 'v', 'c', [('s', 'p')]); e.wi(G_GAMERULES, e.r.choice([0, e.gamerules()])); e.stub('InstallGameRules', e.alloc(16)); s = e.ent('CSoundEnt'); e.stub('GetClassPtr_CSoundEnt', s)
    for n in ('InitBodyQue', 'SENTENCEG_Init', 'TEXTURETYPE_Init', 'W_Precache', 'ClientPrecache'): e.stub(n)
    e.engine('CVarGetFloat', e.r.choice([0.0, 1.0, 2.0])); e.stub('CBaseEntity_Create', e.r.choice([0, e.ent()])); return [e.ent(speed=e.r.choice([0.0, 8192.0, -4.0]), netname=e.r.choice([0, e.string('Chapter')]), spawnflags=e.r.randrange(8))]
WK = ['skyname', 'sounds', 'WaveHeight', 'MaxRange', 'chaptertitle', 'startdark', 'newunit', 'gametitle', 'mapteams', 'defaultteam']
def _wkv(e): return [e.ent(spawnflags=0), kvd(e, WK, ['0', '1', '4.5', 'x'])]
# --- buying
BI = 0x37ABA8
def err(e):   # logs the text with its arguments
    m = e.alloc(256); e.w(m, b'?')
    def f(e, a):
        sp = e.u.reg_read(UC_X86_REG_ESP) + 12; o = []
        for c in re.findall(rb'%([ds])', e.cs(a[1])): v = e.ru(sp); o.append(e.cs(v) if c == b's' else str(v).encode()); sp += 4
        e.u.mem_write(m, b'|'.join(o)[:255] + b'\0')
    e.stub('BuyErrorMessage', fn=f)
def buyer(e): client(e, .1); p = e.player(armorvalue=e.r.choice([0.0, 99.0, 100.0])); e.set(p, 'CBasePlayer', m_iKevlar=e.r.randrange(3), m_iAccount=e.r.choice([100, 349, 350, 649, 650, 999, 1000, 2750, 16000]), m_iTeam=e.r.choice([0, 1, 2, 2]), m_rgpPlayerItems=0); e.stub('CBasePlayer_GiveNamedItem'); e.stub('CBasePlayer_AddAccount'); return p
def _err(e): client(e, .1); return [e.player(), e.cstr(e.r.choice(['plain text', 'x' * 2000]))]
def _drop(e): p = buyer(e); e.stub('CBasePlayer_DropPlayerItem'); w = e.ent(classname='weapon_ak47'); e.wi(p + 0x600, e.r.choice([0, w]), e.r.choice([0, w])); return [p, e.r.randrange(5)]
def _armor(e): p = buyer(e); err(e); return [p, BI + 28 * e.r.choice([25, 26])]
def _blist(e): p = buyer(e); err(e); [e.stub(n, r) for n, r in (('IsBuyItemAllowed', B(e, .9)), ('CBasePlayer_CanBuyMoreWeapons', B(e, .8)), ('CBasePlayer_CanPlayerBuy', B(e, .9)), ('BuyArmor', 0), ('DropWeaponOfSlot', 0), ('DropSecondary', 0), ('DropPrimary', 0), ('CBasePlayer_HasShieldFn', B(e)), ('CBasePlayer_CountWeaponPurchase', 0))]; return [p, BI + 28 * e.r.choice([*range(33), 32, 32])]
def _bcode(e): p = buyer(e); err(e); e.stub('BuyItem'); e.stub('BuyListItem'); return [p, e.r.choice([19, 20, 33, 50, 50, 52, 53])]
def _allow(e): g = rules(e, m_bMapHasBombZone=B(e), m_iMapHasVIPSafetyZone=e.r.randrange(3)); i = BI + 28 * e.r.randrange(33); i = i if B(e, .9) else (e.wi(k := e.alloc(28), 1, 50, 5, 3, 3), k)[1]; return [i, e.r.randrange(4)]
# --- monsters
def _yaw(e): return [mon(e), 5]
def _dead(e): client(e); e.f(0x552EC8, 0, 0, 0); e.stub('CBaseAnimating_InitBoneControllers'); e.stub('CBaseAnimating_ResetSequenceInfo'); return [mon(e)]
def _mkv(e): return [mon(e), kvd(e, ['lip', 'wait', 'delay'], ['5'])]
def _rel(e): a, b = mon(e), mon(e); [e.virtual(x, 'CBaseEntity', 'Classify', e.r.randrange(14)) for x in (a, b)]; return [a, b]
def _look(e):
    m = mon(e); l = [mon(e) for _ in range(5)] + [m]; e.r.shuffle(l); e.set(m, 'CBaseMonster', m_afConditions=e.r.getrandbits(32)); x = e.edict(l[0]); e.wi(m + 0x15C, x, e.ru(x + 4) + B(e, .2)); [e.wi(q + 0xC, 0x99) for q in l]
    e.virtual(m, 'CBaseMonster', 'IRelationship', lambda a: (-2 + (a[1] >> 8) % 6)); e.virtual(m, 'CBaseMonster', 'FInViewConeEntity', B(e, .9)); e.virtual(m, 'CBaseEntity', 'FVisible', B(e, .9))
    e.stub('UTIL_EntitiesInBox', len(l), lambda e, a: e.u.mem_write(a[0], struct.pack('<%dI' % len(l), *l))); return [m, 1024]
# --- observer
def cams(e): e.f(0x37D710, e.r.choice([0.0, 0.0, 0.0, 1.0])); a, b = e.r.choice([0.0, 0.0, 1.0, 2.0]), e.r.choice([0.0, 1.0, 2.0]); e.engine('CVarGetFloat', lambda x: a if e.cs(x[0]) == b'mp_forcechasecam' else b)
def _cam(e): cams(e); return []
def obs(e, valid=.7):
    client(e, .1); cams(e); c = e.r.choice; l = players(e, slots=6, kinds=['ok', 'ok', 'ok', 'ok', 'free', 'nopriv']); l = l or [e.player()]
    for p in l: e.set(e.pev(p), 'entvars_t', iuser1=c([0, 0, 0, 2]), effects=c([0, 0, 0, 0x80]), origin=vec(e), deadflag=c([0, 0, 2, 3])); w = e.ent(); e.wi(w + 0xB8, e.r.randrange(30)); e.set(p, 'CBasePlayer', m_iTeam=c([1, 2]), m_bHasDisconnected=B(e, .1), m_fDeadTime=now(e) - c([0, 1, 2, 3]), m_iFOV=c([90, 40]), m_bHasC4=B(e), m_bHasDefuser=B(e), m_signals=[0, c([0, 2])], m_pActiveItem=c([0, w, w]))
    s = c(l); e.set(e.pev(s), 'entvars_t', iuser1=c([1, 2, 3, 4, 4, 5]), iuser2=9, iuser3=9); t = e.edict(c(l)); e.set(s, 'CBasePlayer', m_iTeam=c([1, 2, 3]), m_iObserverWeapon=c([0, 5]), m_iObserverC4State=c([0, 1, 2]), m_bObserverHasDefuser=B(e), m_flNextObserverInput=now(e) + c([-1, 0, 1]), m_afButtonPressed=c([0, 1, 2, 0x800, 0x803]), m_iFOV=c([90, 40]))
    e.wi(s + 0x1A0, *c([[0, 0], [t, e.ru(t + 4)], [t, e.ru(t + 4)], [t, 1 + e.ru(t + 4)]])); e.stub('CBasePlayer_SetProgressBarTime'); return s
def _next(e): return [obs(e), e.r.choice([0, 1])]
def _btn(e): s = obs(e); e.stub('CBasePlayer_Observer_SetMode'); e.stub('CBasePlayer_Observer_FindNextPlayer'); return [s]
def _chk(e): s = obs(e); e.stub('CBasePlayer_Observer_FindNextPlayer'); return [s]
def _prop(e):
    s = obs(e)
    if B(e): e.set(e.pev(s), 'entvars_t', iuser1=4)
    return [s]
def _mode(e): s = obs(e); spf(e); e.stub('CBasePlayer_Observer_FindNextPlayer'); return [s, e.r.choice([0, 1, 2, 3, 3, 4, 5, 6, 7])]
D, G, W, M, O = 'CDecal_', 'CGlobalState_', 'CWorld_', 'CBaseMonster_', 'CBasePlayer_Observer_'
CASES = [case(n, _fac(0x94), n=20) for n in ('infodecal', 'bodyque', 'worldspawn')] + [case('GetClassPtr_' + n, _fac(0x94), n=20) for n in ('CDecal', 'CCorpse', 'CWorld')] + [case(D + 'Spawn', _dspawn, n=60), case(D + 'TriggerDecal', _decal(1), n=60), case(D + 'StaticDecal', _decal(0), n=60), case(D + 'KeyValue', _dkv, n=30), case('InitBodyQue', _initq, n=3),
    case('CopyToBodyQue', _copyq, n=40), case('ClearBodyQue', _clearq, n=40), case(G + 'Find', _find), case(G + 'DumpGlobals', _dump, n=30), case(G + 'EntityAdd', _eadd, n=20), case(G + 'Save', _gsave), case(G + 'Restore', _grest), case(G + 'EntityUpdate', _eupd, n=60), case('SaveGlobalState', _sgs, n=30), case('RestoreGlobalState', _rgs, n=30), case('ResetGlobalState', _reset, n=20),
    case(W + 'Spawn', _wspawn, n=60), case(W + 'Precache', _wpre, n=80), case(W + 'KeyValue', _wkv, n=300), case('BuyErrorMessage', _err, n=20), case('DropWeaponOfSlot', _drop, n=60), case('BuyArmor', _armor, n=600), case('BuyListItem', _blist, n=800), case('XboxUIServer_BuyItemCode', _bcode, n=40), case('IsBuyItemAllowed', _allow, n=300),
    case(M + 'ChangeYaw', _yaw, n=3), case(M + 'MonsterInitDead', _dead, n=20), case(M + 'KeyValue', _mkv, n=20), case(M + 'IRelationship', _rel), case(M + 'Look', _look, n=400), case('GetForceCamera', _cam, n=40), case(O + 'FindNextPlayer', _next, n=800), case(O + 'HandleButtons', _btn), case(O + 'CheckTarget', _chk, n=500), case(O + 'CheckProperties', _prop, n=500), case(O + 'SetMode', _mode, n=800)]
