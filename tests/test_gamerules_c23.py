from c23lib import *
ITEM = 0x527D40
def _ammo(e):
    client(e); p = e.player(); e.stub('CBasePlayer_GetAmmoIndex', e.r.choice([-1, 0, 5])); k = e.r.choice([-1, 0, 5]); m = e.r.randrange(0, 90)
    for i in (0, 5): e.wi(p + 0x620 + 4 * i, m + e.r.choice([-1, 0, 1]))
    return [rules(e), p, e.r.choice([0, e.cstr('9mm'), e.cstr('9mm')]), m]
def _spot(e): s = e.ent(origin=vec(e), angles=vec(e, 180)); e.stub('EntSelectSpawnPoint', e.edict(s)); p = e.player(velocity=vec(e), v_angle=vec(e), punchangle=vec(e)); e.f(G_VEC0, 0, 0, 0); return [rules(e), p]
G_VEC0 = 0x552EC8
def _have(e):
    g = rules(e); p = e.player(deadflag=e.r.choice([0, 0, 0, 1])); w = e.ent('CBasePlayerItem'); e.set(w, 'CBasePlayerItem', m_iId=7); e.wi(ITEM + 7 * 44 + 8, e.r.choice([0, e.cstr('9mm'), e.cstr('9mm')]), 120)
    e.virtual(g, RULES, 'CanHaveAmmo', B(e)); e.stub('CBasePlayer_HasPlayerItem', B(e)); return [g, p, w]
def _skill(e): e.engine('CVarGetFloat', lambda a: {b'skill': e.sk}.get(e.cs(a[0]), sum(e.cs(a[0])) * .25)); e.sk = e.r.choice([0.0, 1.0, 2.0, 3.0, 4.0]); return [rules(e)]
def _install(e):
    e.f(e.globals + 0x14, e.r.choice([0.0, 1.0])); e.stub_addr(0x22D86A, 'malloc', 'p', 'c', [('s', 'i')], lambda a: a_or0(e, e.alloc(0x400)))
    e.stub('CHalfLifeMultiplay_CHalfLifeMultiplay', lambda a: a[0]); e.stub('CHalfLifeTraining_CHalfLifeTraining', lambda a: a[0]); return []
def a_or0(e, a): return a if e.rs.random() < .8 else 0
def _left(e):
    n = int(now(e)); e.f(e.globals, float(n)); s = e.r.randrange(200); g = rules(e, m_iRoundTimeSecs=s, m_fRoundStartTime=float(n - s + e.r.choice([-5, -1, 0, 1, 30])), m_bRoundTerminating=B(e, .3)); e.virtual(g, RULES, 'IsMultiplayer', B(e, .8)); return []
CASES = [case('CGameRules_CanHaveAmmo', _ammo), case('CGameRules_GetPlayerSpawnSpot', _spot), case('CGameRules_CanHavePlayerItem', _have), case('CGameRules_RefreshSkillData', _skill, n=20),
    case('InstallGameRules', _install), case('GetRoundTimeLeft', _left)]
