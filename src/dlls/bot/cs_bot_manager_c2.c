/* cs_bot_manager_c2.c - CCSBotManager, the manager of the Counter-Strike bots (decompiled from default.xbe; ReGameDLL cs_bot_manager.cpp) */
#include "cs_bot_c2.h"
GLOBAL(vec3_t, s_zonePos);                        /* 5CBBCC */
GLOBAL(int, s_zonePosInit);                       /* 5CBBD8: guard of the static */

/* 171FC0: CCSBotManager_GetRandomZone */
BotZone *CCSBotManager_GetRandomZone(CCSBotManager *self)
{
    if (!self->m_zoneCount) return NULL;
    return &self->m_zone[g_engfuncs.pfnRandomLong(0, self->m_zoneCount - 1)];
}

/* 171FE0: CCSBotManager_AllowFriendlyFireDamage */
bool CCSBotManager_AllowFriendlyFireDamage(void) { return mp_friendlyfire.value > 0; }

/* 162D60: CCSBotManager_GetClosestZone - by the distance to its center */
BotZone *CCSBotManager_GetClosestZone(CCSBotManager *self, const float *pos)
{
    BotZone *closest = NULL;
    xreal closestRangeSq = 1.0e9f;
    for (int i = 0; i < self->m_zoneCount; i++) {
        const float *center = self->m_zone[i].m_center;
        xreal x = (xreal)center[0] - pos[0], y = (xreal)center[1] - pos[1], z = (xreal)center[2] - pos[2];
        xreal rangeSq = z * z + x * x + y * y;
        if (rangeSq < closestRangeSq) {
            closestRangeSq = (float)rangeSq;
            closest = &self->m_zone[i];
        }
    }
    return closest;
}

/* 162F10: BotZone_GetRandomPosition */
float *BotZone_GetRandomPosition(BotZone *self)
{
    s_zonePosInit |= 1;
    if (!self || !self->m_areaCount) return NULL;
    CNavArea *area = self->m_area[g_engfuncs.pfnRandomLong(0, self->m_areaCount - 1)];
    if (self->m_isLegacy) {
        CNavArea_GetClosestPointOnArea(area, self->m_center, s_zonePos);
        return s_zonePos;
    }
    /* the middle of the part of the area that is in the zone */
    float loX = area->m_lo[0] > self->m_lo[0] ? area->m_lo[0] : self->m_lo[0];
    float loY = area->m_lo[1] > self->m_lo[1] ? area->m_lo[1] : self->m_lo[1];
    float hiX = area->m_hi[0] < self->m_hi[0] ? area->m_hi[0] : self->m_hi[0];
    float hiY = area->m_hi[1] < self->m_hi[1] ? area->m_hi[1] : self->m_hi[1];
    s_zonePos[0] = ((xreal)hiX + loX) * 0.5f;
    s_zonePos[1] = ((xreal)hiY + loY) * 0.5f;
    s_zonePos[2] = CNavArea_GetZ(area, s_zonePos);
    return s_zonePos;
}

/* 162FF0: BotZone_GetRandomArea */
CNavArea *BotZone_GetRandomArea(BotZone *self) { return self->m_areaCount ? self->m_area[g_engfuncs.pfnRandomLong(0, self->m_areaCount - 1)] : NULL; }

/* 183310: CCSBotManager_IsBombPlantTime - not too early to plant? */
bool CCSBotManager_IsBombPlantTime(CCSBotManager *self) { return gpGlobals->time >= self->m_earliestBombPlantTimestamp; }

/* 187910: CCSBotManager_GetClosestZoneByTravel */
BotZone *CCSBotManager_GetClosestZoneByTravel(CCSBotManager *self, CNavArea *startArea, CCSBot *me, int route)
{
    PathCost cost = {me, route};
    BotZone *closest = NULL;
    float closeDist = 99999999.9f;
    if (!startArea) return NULL;
    for (int i = 0; i < self->m_zoneCount; i++) {
        if (!self->m_zone[i].m_areaCount) continue;
        xreal dist = NavAreaTravelDistance(startArea, self->m_zone[i].m_area[0], &cost);
        if (dist < closeDist) {
            closeDist = dist;
            closest = &self->m_zone[i];
        }
    }
    return closest;
}
