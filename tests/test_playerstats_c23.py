from hud23lib import *
size(a1B6000=434, a1B61C0=23)
def st(e): o = e.alloc(0x530); [e.wi(o + 4 * i, e.r.choice([0, e.r.randrange(40), e.r.randrange(400)])) for i in range(1, 0x14B)]; e.b(o + 0x52C, B(e)); return o
def _self(e): return [st(e)]
def _new(e): heap(e); return []
def _shot(e): return [st(e), e.r.randrange(32), B(e) * 3, B(e) * 2, e.r.randrange(200), e.r.randrange(100)]
def _kill(e): cl(e); infos(e); clset(e, 'GetLocalPlayer', cent(e, 3)); return [st(e), e.r.randrange(1, 6), B(e)]
def _death(e): cl(e); clset(e, 'GetLocalPlayer', cent(e, 3)); e.stub('Xbox_StartRoundEndFade'); e.stub('Xbox_StatsReport'); return [st(e), e.r.choice([2, 3]), 5, B(e)]
def _r(e): return [st(e), B(e)]
def _best(e): o = st(e); [e.wi(o + a + 4 * i, 0) for a in (0x18, 0x2AC) for i in range(e.r.choice([0, 1, 20, 32]))]; return [o, B(e)]
def _w(e): o = st(e); [e.wi(o + a + 4 * i, 0) for a in (0x18, 0x2AC) for i in range(e.r.choice([0, 32]))]; return [o, e.r.choice([-1, 0, 5, 31]), B(e)]
def _loc(e): cl(e); clset(e, 'GetLocalPlayer', cent(e, 3)); return [st(e)]
def _get(e): o = obj(e, 'CPlayerStats', 0x530, 24); e.wu(G['g_pPlayerStats'], o); [e.virtual(o, 'CPlayerStats', c[3], e.r.randrange(100)) for c in c2lib.VIRTUALS if c[0] == 'CPlayerStats' and c[2] in 'ib']; return [e.alloc(0x64) * B(e, .8)]
N = 'CPlayerStats_'
CASES = [case('CreatePlayerStats', _new, n=2), case(N + 'ResetMatch', _self, n=5), case(N + 'ResetRound', _self, n=5), case(N + 'OnShot', _shot, n=40), case(N + 'OnKill', _kill, n=60), case(N + 'OnDeath', _death, n=30)] + [case(N + n, _r, n=10) for n in ('GetKills', 'GetTeamKills', 'GetSuicides', 'GetDeaths', 'GetHeadshots', 'GetFavouriteWeapon')] + \
        [case(N + 'GetBestWeapon', _best, n=300)] + [case(N + n, _w, n=40) for n in ('GetShots', 'GetHits', 'GetAccuracy', 'GetDamage')] + [case(N + 'FindMostUsed', _loc, n=3), case(N + 'HasSurvived', _self, n=5), case('UTIL_GetPlayerStats', _get, n=20)]
