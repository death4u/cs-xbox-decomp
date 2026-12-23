/* scoreboard_c2.c - the scoreboard and what is known of the players (CS: vgui_ScorePanel.cpp) */
#include "hud_c2.h"
#include "../ui/vgui_c2.h"
typedef struct { char id[16]; } playerid_t;
GLOBAL(byte, g_bUsePlayerIDTable);           /* 552CA4: the ids come from the table below, not from the engine */
GLOBAL(playerid_t, g_PlayerIDs[]);           /* 548918: by client number */
GLOBAL(byte, g_bPlayerIDValid[]);            /* 548D40 */

/* 1B92A0: HACK_GetPlayerUniqueID */
byte HACK_GetPlayerUniqueID(int iPlayer, char *playerID)
{
    if (!g_bUsePlayerIDTable)
        return gEngfuncs.GetPlayerUniqueID(iPlayer, playerID) != 0;
    if (!g_bPlayerIDValid[iPlayer])
        return FALSE;
    *(playerid_t *)playerID = g_PlayerIDs[iPlayer];
    return TRUE;
}
