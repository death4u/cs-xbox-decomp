from botlib_c24 import *
def thing(e, cls='CBaseEntity', **pev): x = e.ent(cls, size=0x240, **pev); e.virtual(x, 'CBaseEntity', 'TakeDamage', 1); e.virtual(x, 'CBaseEntity', 'IsPlayer', flip(e) * 1); return x
def _factory(e): x = e.ent(); (e.wu(e.edict(x) + 0x7C, 0) if flip(e, 0.7) else 0); e.engine('PvAllocEntPrivateData', e.alloc(0x240)); e.engine('CreateEntity', e.edict(x)); return [e.pev(x) if flip(e, 0.7) else 0]
def _touch(e): p = thing(e, 'CPendulum', dmg=e.r.choice([0.0, 5.0, 10.0]), speed=uni(e, -200, 200)); o = thing(e, takedamage=e.r.choice([0.0, 1.0, 2.0]), origin=vec(e)); e.stub('VecBModelOrigin', lambda a: a[1], lambda e, a: e.u.mem_write(a[1], struct.pack('<3f', 5, 6, 7))); return [p, o]
def _rope(e): p = thing(e, 'CPendulum'); o = thing(e, velocity=vec(e), movetype=3); e.set(e.pev(p), 'entvars_t', enemy=e.r.choice([0, e.edict(o)])); return [p, o]
def _shot(e): b = thing(e); a = thing(e); e.virtual(b, 'CBaseEntity', 'Use'); return [b, 0, e.pev(a), 5.0, 2]
API = {'SetEndOfFile_xb': 1, 'CopyFile_xb': 1, 'CloseHandle_xb': 1}
def xapi(e, p=0.93):
    for n, r in API.items(): e.stub(n, r)
    e.stub('XCalculateSignatureBegin', 0x77 if flip(e, p) else 0xFFFFFFFF); e.stub('XCalculateSignatureUpdate', 0 if flip(e, p) else 5); e.stub('XCalculateSignatureEnd', 0 if flip(e, p) else 5, lambda e, a: e.u.mem_write(a[1], struct.pack('<5I', 1, 2, 3, 4, 5)))
def _write(e): xapi(e); e.stub('XCreateSaveGame', 0 if flip(e, 0.9) else 3, lambda e, a: e.u.mem_write(a[4], b'U:\\ABC\\\0')); e.stub('CreateFileA', 0x55 if flip(e, 0.9) else 0xFFFFFFFF); e.stub('WriteFile_xb', lambda a: int(e.rs.random() < 0.8)); return [e.alloc(8), e.alloc(16), 9]
def _find(e, d=0):
    k = [0]; hit = e.r.choice([1, 2, 9])
    def f(e, a): e.u.mem_write(a[1] + 0x140, b'U:\\XYZ\\\0'); e.u.mem_write(a[1] + 0x244, b'n\0m\0\0\0')
    e.stub('XFindFirstSaveGame', 0x66 if flip(e, 0.9) else 0, f); e.stub('XFindNextSaveGame', lambda a: int(e.rs.random() < 0.8), f); e.stub('XFindClose', 1); e.stub('UI_Localize', e.alloc(8)); e.stub('wcscmp_xb', lambda a: int(e.rs.random() < 0.6)); return [e.cstr('Career'), e.alloc(260)]
def _data(e):
    from test_nav_area_c24 import mal
    mal(e); xapi(e); e.stub('CreateFileA', 0x55 if flip(e, 0.95) else 0); e.stub('GetFileSize', e.r.choice([50, 50, 50, 29, 30])); g = flip(e, 0.8); n = [0]; e.stub('ReadFile', lambda a: int(e.rs.random() < 0.95), lambda e, a: e.u.mem_write(a[1], struct.pack('<5I', 1, 2, 3, 4, 5 if g else 6)) if a[2] == 20 else None); return [e.cstr('U:\\XYZ\\')]
def _read(e): e.stub('SaveGame_FindDirectory', flip(e) * 1, lambda e, a: e.u.mem_write(a[1], b'U:\\XYZ\\\0')); e.stub('SaveGame_LoadData', 0x99); return [e.cstr('Career')]
def _pman(e): e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], e.alloc(12) if flip(e, 0.8) else 0); m = e.alloc(12); e.wu(m, V(e)); e.stub('CParticleMan_CParticleMan', m if flip(e, 0.9) else 0); e.wu(0x543290, e.fn('GetGravity', 'f', '', val=800.0)); e.f(0x562454, 1, 2, 3); return []
def V(e): t = e.alloc(32); e.wu(t + 4, e.fn('pm_SetUp', 'v', 'p', conv='t')); e.wu(t + 12, e.fn('pm_SetVariables', 'v', 'ffff', conv='t')); e.wu(t + 24, e.fn('pm_AddClassSize', 'v', 'i', conv='t')); return t
def _frame(e): e.wi(0x552CA8, flip(e) * 1); e.wu(0x552C70, e.r.choice([0, 0x5000])); e.stub('CHudServers_Think'); e.stub('CVoiceStatus_Frame'); e.stub('ForceFeedbackSystem_Think'); return [12.5]
def _voice(e): e.wu(0x543178, e.fn('GetMaxClients', 'i', '', val=32)); e.f(0x562438, 9.0); e.stub('CVoiceStatus_UpdateSpeakerStatus'); return [e.r.choice([-1, 0, 5, 31, 32]), flip(e) * 1]
def _yaw(e): a = uni(e, -30, 390); return [a, e.r.choice([a, a + uni(e, -2, 2), uni(e, -10, 370)])]
CASES = [case('GetClassPtr_' + n, _factory, n=15) for n in 'CFuncWall CFuncWallToggle CFuncConveyor CFuncIllusionary CFuncMonsterClip CFuncRotating CPendulum CEnvGlobal CMultiSource CBaseButton CRotButton CMomentaryRotButton CEnvSpark CButtonTarget'.split()] + [
    case('CPendulum_Blocked', lambda e: [thing(e, 'CPendulum'), 0], n=5), case('CPendulum_Touch', _touch, n=60), case('CPendulum_RopeTouch', _rope, n=30), case('CButtonTarget_ObjectCaps', lambda e: [thing(e, spawnflags=e.r.randrange(4))], n=10), case('CButtonTarget_TakeDamage', _shot, n=10), case('CHostage_BloodColor', lambda e: [0], n=2),
    case('SaveGame_WriteFile', _write, n=80), case('SaveGame_FindDirectory', _find), case('SaveGame_LoadData', _data, n=200), case('SaveGame_ReadFile', _read, n=10),
    case('HUD_GetHullBounds', lambda e: [e.r.randrange(5), V3(e), V3(e)], n=20), case('HUD_ConnectionlessPacket', lambda e: [0, 0, 0, e.alloc(4)], n=3), case('CL_LoadParticleMan', _pman, n=30), case('HUD_Frame', _frame, n=20), case('HUD_VoiceStatus', _voice, n=40), case('SmoothYaw', _yaw, n=200)]
