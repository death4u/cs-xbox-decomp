/* player_icons_c2.c - status icons of the map zones (decompiled from default.xbe; ReGameDLL player.cpp) */
#include "cbase_c2.h"

/* 119250: BuyZoneIcon_Set */
void BuyZoneIcon_Set(CBasePlayer *player)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(player->pev));
    WRITE_BYTE(1);
    WRITE_STRING("buyzone");
    WRITE_BYTE(0);
    WRITE_BYTE(160);
    WRITE_BYTE(0);
    MESSAGE_END();
}

/* 1192B0: BuyZoneIcon_Clear */
void BuyZoneIcon_Clear(CBasePlayer *player)
{
    MESSAGE_BEGIN(MSG_ONE, gmsgStatusIcon, NULL, ENT(player->pev));
    WRITE_BYTE(0);
    WRITE_STRING("buyzone");
    MESSAGE_END();
    if (player->m_iMenu >= 4 && player->m_iMenu <= 10) g_engfuncs.pfnClientCommand(ENT(player->pev), "slot10\n");
}
