/* playerstats_c2.c - Xbox: the statistics of the local player, of the round and of the match */
#include "hud_c2.h"
#define MAX_STAT_WEAPONS 32
GLOBAL(void *, CPlayerStats_vtbl[]);         /* 361C40 */
GLOBAL(CPlayerStats *, g_pPlayerStats);
void Xbox_StartRoundEndFade(int iWinStatus, float flTime); void Xbox_StatsReport(int bFlush);
void CPlayerStats_ResetRound(CPlayerStats *self); void CPlayerStats_ResetMatch(CPlayerStats *self);

/* the value of one weapon, or of all of them (weapon < 0) */
static inline int SumOrOne(const int *values, int weapon)
{
    int i, sum = 0;
    if (weapon >= 0) return values[weapon];
    for (i = 0; i < MAX_STAT_WEAPONS; i++) sum += values[i];
    return sum;
}

/* 1B5B80: CreatePlayerStats */
CPlayerStats *CreatePlayerStats(void)
{
    CPlayerStats *stats = malloc(0x530);
    if (!stats) return NULL;
    stats->vtbl = CPlayerStats_vtbl;
    CPlayerStats_ResetMatch(stats);
    CPlayerStats_ResetRound(stats);
    return stats;
}

/* 1B5BB0: CPlayerStats_ResetMatch */
void CPlayerStats_ResetMatch(CPlayerStats *self)
{
    int i;
    for (i = 0; i < MAX_STAT_WEAPONS; i++)
        self->m_rgiMatchShots[i] = self->m_rgiMatchHits[i] = self->m_rgiMatchTeamHits[i] = self->m_rgiMatchDamage[i] = self->m_rgiMatchTeamDamage[i] = 0;
    self->m_iMatchHeadshots = 0;
    self->m_iMatchKills = 0;
    self->m_iTeamKills = 0;                  /* these two are of the round */
    self->m_iMatchTeamKills = 0;
    self->m_iMatchDeaths = 0;
    self->m_iSuicides = 0;
    self->m_iMatchSuicides = 0;
}

/* 1B5C10: CPlayerStats_ResetRound */
void CPlayerStats_ResetRound(CPlayerStats *self)
{
    int i;
    self->m_bSurvived = FALSE;
    for (i = 0; i < MAX_STAT_WEAPONS; i++)
        self->m_rgiShots[i] = self->m_rgiHits[i] = self->m_rgiTeamHits[i] = self->m_rgiDamage[i] = self->m_rgiTeamDamage[i] = 0;
    self->m_iHeadshots = 0;
    self->m_iKills = 0;
    self->m_iDeaths = 0;
    self->m_iTeamKills = 0;
    self->m_iSuicides = 0;
}

/* 1B5C60: CPlayerStats_OnShot */
void CPlayerStats_OnShot(CPlayerStats *self, int iWeapon, int iHits, int iTeamHits, int iDamage, int iTeamDamage)
{
    self->m_rgiShots[iWeapon]++;
    self->m_rgiMatchShots[iWeapon]++;
    self->m_rgiDamage[iWeapon] += iDamage;
    self->m_rgiMatchDamage[iWeapon] += iDamage;
    self->m_rgiTeamDamage[iWeapon] += iTeamDamage;
    self->m_rgiMatchTeamDamage[iWeapon] += iTeamDamage;
    if (iHits) {
        self->m_rgiHits[iWeapon]++;
        self->m_rgiMatchHits[iWeapon]++;
    }
    if (iTeamHits) {
        self->m_rgiTeamHits[iWeapon]++;
        self->m_rgiMatchTeamHits[iWeapon]++;
    }
}

/* 1B5D10: CPlayerStats_OnKill - we killed somebody */
void CPlayerStats_OnKill(CPlayerStats *self, int iVictim, byte bHeadshot)
{
    int iOurTeam = g_PlayerExtraInfo[gEngfuncs.GetLocalPlayer()->index].teamnumber;
    if (iOurTeam == g_PlayerExtraInfo[iVictim].teamnumber) {
        if (iVictim != gEngfuncs.GetLocalPlayer()->index) {
            self->m_iTeamKills++;
            self->m_iMatchTeamKills++;
        }
        return;
    }
    self->m_iKills++;
    self->m_iMatchKills++;
    if (bHeadshot) {
        self->m_iHeadshots++;
        self->m_iMatchHeadshots++;
    }
}

/* 1B5DA0: CPlayerStats_OnDeath - we died, or lived until the end of the round */
void CPlayerStats_OnDeath(CPlayerStats *self, int iKiller, int unused, byte bSurvived)
{
    if (bSurvived) {
        self->m_bSurvived = TRUE;
        Xbox_StartRoundEndFade(500, 5);
        Xbox_StatsReport(FALSE);
        return;
    }
    self->m_iDeaths++;
    self->m_iMatchDeaths++;
    if (iKiller == gEngfuncs.GetLocalPlayer()->index) {
        self->m_iSuicides++;
        self->m_iMatchSuicides++;
    }
}

/* 1B5E10: CPlayerStats_GetShots */
int CPlayerStats_GetShots(CPlayerStats *self, int iWeapon, byte bRound) { return SumOrOne(bRound ? self->m_rgiShots : self->m_rgiMatchShots, iWeapon); }

/* 1B5EA0: CPlayerStats_GetHits */
int CPlayerStats_GetHits(CPlayerStats *self, int iWeapon, byte bRound) { return SumOrOne(bRound ? self->m_rgiHits : self->m_rgiMatchHits, iWeapon); }

/* 1B5F30: CPlayerStats_FindMostUsed - looks for the most shots of a weapon, and does nothing with it */
void CPlayerStats_FindMostUsed(CPlayerStats *self) { gEngfuncs.GetLocalPlayer(); }

/* 1B5F70: CPlayerStats_GetFavouriteWeapon - the one with the most shots */
int CPlayerStats_GetFavouriteWeapon(CPlayerStats *self, byte bRound)
{
    const int *shots = bRound ? self->m_rgiShots : self->m_rgiMatchShots;
    int i, best = 0, most = 0;
    for (i = 0; i < MAX_STAT_WEAPONS; i++)
        if (shots[i] > most) {
            best = i;
            most = shots[i];
        }
    return best;
}

/* 1B6000: CPlayerStats_GetBestWeapon - the one with the most damage to enemies less that to our team; 0 if nothing was fired.  (The number of
 * shots is that of the match from the second change on.) */
int CPlayerStats_GetBestWeapon(CPlayerStats *self, byte bRound)
{
    int i, best = 0, most = 0, shots = bRound ? self->m_rgiShots[0] : self->m_rgiMatchShots[0];
    for (i = 0; i < MAX_STAT_WEAPONS; i++) {
        int fired = bRound ? self->m_rgiShots[i] : self->m_rgiMatchShots[i];
        int damage = bRound ? self->m_rgiDamage[i] - self->m_rgiTeamDamage[i] : self->m_rgiMatchDamage[i] - self->m_rgiMatchTeamDamage[i];
        if (!shots && fired > 0) {
            shots = fired;
            best = i;
            most = damage;
        } else if (damage > most) {
            shots = self->m_rgiMatchShots[i];
            best = i;
            most = damage;
        }
    }
    return shots ? best : 0;
}

/* 1B61C0: CPlayerStats_GetKills */
int CPlayerStats_GetKills(CPlayerStats *self, byte bRound) { return bRound ? self->m_iKills : self->m_iMatchKills; }

/* 1B61E0: CPlayerStats_GetTeamKills */
int CPlayerStats_GetTeamKills(CPlayerStats *self, byte bRound) { return bRound ? self->m_iTeamKills : self->m_iMatchTeamKills; }

/* 1B6200: CPlayerStats_GetSuicides */
int CPlayerStats_GetSuicides(CPlayerStats *self, byte bRound) { return bRound ? self->m_iSuicides : self->m_iMatchSuicides; }

/* 1B6220: CPlayerStats_GetDeaths */
int CPlayerStats_GetDeaths(CPlayerStats *self, byte bRound) { return bRound ? self->m_iDeaths : self->m_iMatchDeaths; }

/* 1B6240: CPlayerStats_GetHeadshots */
int CPlayerStats_GetHeadshots(CPlayerStats *self, byte bRound) { return bRound ? self->m_iHeadshots : self->m_iMatchHeadshots; }

/* 1B6260: CPlayerStats_GetAccuracy - percent; -1 without shots */
float CPlayerStats_GetAccuracy(CPlayerStats *self, int iWeapon, byte bRound)
{
    int shots = SumOrOne(bRound ? self->m_rgiShots : self->m_rgiMatchShots, iWeapon);
    int hits = SumOrOne(bRound ? self->m_rgiHits : self->m_rgiMatchHits, iWeapon);
    int teamHits = SumOrOne(bRound ? self->m_rgiTeamHits : self->m_rgiMatchTeamHits, iWeapon);
    return shots > 0 ? (hits - teamHits) * 100.0f / shots : -1;
}

/* 1B63F0: CPlayerStats_GetDamage */
int CPlayerStats_GetDamage(CPlayerStats *self, int iWeapon, byte bRound) { return SumOrOne(bRound ? self->m_rgiDamage : self->m_rgiMatchDamage, iWeapon); }

/* 1B6480: CPlayerStats_HasSurvived */
byte CPlayerStats_HasSurvived(CPlayerStats *self) { return self->m_bSurvived; }

/* 1B6490: UTIL_GetPlayerStats - all of them, for the menus: first the round, then the match */
void UTIL_GetPlayerStats(PlayerStatsSummary *s)
{
    int i;
    if (!s) return;
    for (i = 0; i < 2; i++) {
        int bRound = !i;
        s->favouriteWeapon[i] = V_CPlayerStats_GetFavouriteWeapon(g_pPlayerStats, bRound);
        s->bestWeapon[i] = V_CPlayerStats_GetBestWeapon(g_pPlayerStats, bRound);
        s->kills[i] = V_CPlayerStats_GetKills(g_pPlayerStats, bRound);
        s->teamKills[i] = V_CPlayerStats_GetTeamKills(g_pPlayerStats, bRound);
        s->suicides[i] = V_CPlayerStats_GetSuicides(g_pPlayerStats, bRound);
        s->deaths[i] = V_CPlayerStats_GetDeaths(g_pPlayerStats, bRound);
        s->headshots[i] = V_CPlayerStats_GetHeadshots(g_pPlayerStats, bRound);
        s->accuracy[i] = V_CPlayerStats_GetAccuracy(g_pPlayerStats, -1, bRound);
        s->damage[i] = V_CPlayerStats_GetDamage(g_pPlayerStats, -1, bRound);
        s->shots[i] = V_CPlayerStats_GetShots(g_pPlayerStats, -1, bRound);
        s->hits[i] = V_CPlayerStats_GetHits(g_pPlayerStats, -1, bRound);
    }
    s->survived = V_CPlayerStats_HasSurvived(g_pPlayerStats) != 0;
}
