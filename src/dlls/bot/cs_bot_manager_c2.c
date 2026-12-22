/* cs_bot_manager_c2.c - CCSBotManager, the manager of the Counter-Strike bots (decompiled from default.xbe; ReGameDLL cs_bot_manager.cpp) */
#include "cs_bot_c2.h"

/* 171FC0: CCSBotManager_GetRandomZone */
BotZone *CCSBotManager_GetRandomZone(CCSBotManager *self)
{
    if (!self->m_zoneCount) return NULL;
    return &self->m_zone[g_engfuncs.pfnRandomLong(0, self->m_zoneCount - 1)];
}

/* 171FE0: CCSBotManager_AllowFriendlyFireDamage */
bool CCSBotManager_AllowFriendlyFireDamage(void) { return mp_friendlyfire.value > 0; }
