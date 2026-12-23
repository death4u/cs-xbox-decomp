/* xboxui_init_c2.c - the console commands of the menus over the game (decompiled from default.xbe) */
#include "net_session_c2.h"
void Cmd_AddCommand(const char *name, void (*function)(void));
void XUI_SystemLinkHostEndSession(void), XUI_SystemLinkClientEndSession(void), XUI_SystemLinkEndSession(void), UI_BackIfNotPaused(void), XUI_ScoreboardSimulate(void),
    XUI_BuyButtonDown(void), BuyMenu_ButtonUp(void), UI_SendPlayerName(void), XUI_TeamSelectRootSimulate(void), XUI_TeamSelectRootSinglePlayerSimulate(void),
    XUI_TeamSelectStartSimulate(void), XUI_TeamSelectStartSinglePlayerSimulate(void), XUI_InGameLivePlayersListSimulate(void), XUI_InGameStatsDisplayInit(void),
    XUI_SetNextMap(void), XUI_ChangeMapsOnEntry(void), XUI_SetNextTeam(void), XUI_ChangeTeamsConfirmed(void), XUI_VoteMapOnEntry(void),
    XUI_SetCurrentOnlineOptions(void), XUI_SetCurrentControllerOptions(void), XUI_InGameControllerOptionsSimulate(void), XUI_AllowInputPolling(void);

void XUI_InGameDoNothing(void) {}                     /* 1141E0 (the same code as all empty functions) */

/* 0E8610: XboxUI_InitGame */
void XboxUI_InitGame(void)
{
    static const struct { const char *name; void (*function)(void); } commands[] = {
        { "SystemLinkHostEndSession", XUI_SystemLinkHostEndSession },
        { "SystemLinkClientEndSession", XUI_SystemLinkClientEndSession },
        { "SystemLinkEndSession", XUI_SystemLinkEndSession },
        { "scoreboardClose", UI_BackIfNotPaused },
        { "ScoreboardSimulate", XUI_ScoreboardSimulate },
        { "BuyButtonDown", XUI_BuyButtonDown },
        { "BuyButtonUp", BuyMenu_ButtonUp },
        { "AnnounceArrival", UI_SendPlayerName },
        { "TeamSelectRootSimulate", XUI_TeamSelectRootSimulate },
        { "TeamSelectRootSinglePlayerSimulate", XUI_TeamSelectRootSinglePlayerSimulate },
        { "TeamSelectStartSimulate", XUI_TeamSelectStartSimulate },
        { "TeamSelectStartSinglePlayerSimulate", XUI_TeamSelectStartSinglePlayerSimulate },
        { "InGameLivePlayersListSimulate", XUI_InGameLivePlayersListSimulate },
        { "InGameStatsDisplayInit", XUI_InGameStatsDisplayInit },
        { "SetNextMap", XUI_SetNextMap },
        { "ChangeMapsOnEntry", XUI_ChangeMapsOnEntry },
        { "SetNextTeam", XUI_SetNextTeam },
        { "ChangeTeamsConfirmed", XUI_ChangeTeamsConfirmed },
        { "VoteMapOnEntry", XUI_VoteMapOnEntry },
        { "SetCurrentOnlineOptions", XUI_SetCurrentOnlineOptions },
        { "SetCurrentControllerOptions", XUI_SetCurrentControllerOptions },
        { "ControllerOptionsSimulate", XUI_InGameControllerOptionsSimulate },
        { "AllowInputPolling", XUI_AllowInputPolling },
        { "InGameDoNothing", XUI_InGameDoNothing },
    };
    g_bXboxUILauncher = FALSE;
    for (unsigned i = 0; i < sizeof commands / sizeof commands[0]; i++) Cmd_AddCommand(commands[i].name, commands[i].function);
}
