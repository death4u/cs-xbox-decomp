/* ingame_c2.c - the menus over the game: team selection, scoreboard, buy button, statistics (console commands, registered at 0E8610) */
#include "launcher_c2.h"
#include "ingame_c2.h"

static inline UITable *UI_GetTable(const char *screen) { return UI_FindDialog(screen)->table; }

/* a number as a translated text; "value" keeps its memory from one call to the next */
static inline void WString_SetTranslated(WString *value, const char *text)
{
    CString string;
    WString label;
    CString_Init(&string);
    StdString_Assign(&string, text, strlen_(text));
    WString_Copy(value, UI_LocalizeString(&label, &string));
    WString_Free(&label);
    CString_Free(&string);
}
static inline WString *UITable_Label(UITable *table, int row, int column) { return &table->rows.begin[row].cells.begin[column].labels.begin[0]; }

/* --- the number of players beside the teams */
enum { UITEAM_T = 1, UITEAM_CT, UITEAM_SPECTATOR };

static inline void UI_ShowTeamCounts(UITable *table)
{
    const SessionPlayer *player;
    int terrorists = 0, counterTerrorists = 0, spectators = 0;
    char ctText[8], tText[8], spectatorText[8];
    WString ct, t, spectator;
    for (player = g_SessionPlayers.begin; player != g_SessionPlayers.end; player++)
        switch (player->team) {
        case UITEAM_T: terrorists++; break;
        case UITEAM_CT: counterTerrorists++; break;
        case UITEAM_SPECTATOR:                              /* a dedicated server does not count itself */
            spectators++;
            if ((g_bDedicatedSession || mp_dedicated_server.value > 0) && FStrEq(g_szHostName, player->name)) spectators--;
            break;
        }
    WString_Init(&ct);
    WString_Init(&t);
    WString_Init(&spectator);
    _itoa(counterTerrorists, ctText, 10);
    _itoa(terrorists, tText, 10);
    _itoa(spectators, spectatorText, 10);
    WString_SetTranslated(&t, tText);
    WString_SetTranslated(&ct, ctText);
    WString_SetTranslated(&spectator, spectatorText);
    WString_Copy(UITable_Label(table, 1, 2), &ct);
    WString_Copy(UITable_Label(table, 2, 2), &t);
    WString_Copy(UITable_Label(table, 3, 2), &spectator);
    WString_Free(&spectator);
    WString_Free(&ct);
    WString_Free(&t);
}

static inline void UI_ShowTeamCountsSinglePlayer(UITable *table)
{
    const SessionPlayer *player;
    int terrorists = 0, counterTerrorists = 0;
    char ctText[8], tText[8];
    WString ct, t;
    for (player = g_SessionPlayers.begin; player != g_SessionPlayers.end; player++)
        if (player->team == UITEAM_T) terrorists++;
        else if (player->team == UITEAM_CT) counterTerrorists++;
    WString_Init(&ct);
    WString_Init(&t);
    _itoa(counterTerrorists, ctText, 10);
    _itoa(terrorists, tText, 10);
    WString_SetTranslated(&t, tText);
    WString_SetTranslated(&ct, ctText);
    WString_Copy(UITable_Label(table, 1, 2), &ct);
    WString_Copy(UITable_Label(table, 2, 2), &t);
    WString_Free(&ct);
    WString_Free(&t);
}

/* 0E5370: XUI_TeamSelectRootSimulate */
void XUI_TeamSelectRootSimulate(void) { UI_ShowTeamCounts(UI_GetTable("TeamSelect_Root")); }

/* 0E5770: XUI_TeamSelectRootSinglePlayerSimulate */
void XUI_TeamSelectRootSinglePlayerSimulate(void) { UI_ShowTeamCountsSinglePlayer(UI_GetTable("TeamSelect_RootSinglePlayer")); }

/* 0E59E0: XUI_TeamSelectStartSimulate */
void XUI_TeamSelectStartSimulate(void) { UI_ShowTeamCounts(UI_GetTable("TeamSelect_StartMenu")); }

/* 0E5DE0: XUI_TeamSelectStartSinglePlayerSimulate */
void XUI_TeamSelectStartSinglePlayerSimulate(void) { UI_ShowTeamCountsSinglePlayer(UI_GetTable("TeamSelect_StartMenuSinglePlayer")); }

/* --- statistics */

/* 0E6480: XUI_InGameStatsDisplayInit (the second column: of this game, the third: of all games) */
void XUI_InGameStatsDisplayInit(void)
{
    static const byte lines[7] = { 4, 6, 8, 10, 12, 20, 22 };       /* the numbers of rows 0 to 6 */
    PlayerStats stats;
    UITable *table;
    WString value;
    char text[260];
    int row, column;
    UTIL_GetPlayerStats(&stats);
    table = UI_FindDialog("InGame_StatsDisplay")->passiveTable;
    WString_Init(&value);
    for (row = 0; row < 7; row++)
        for (column = 0; column < 2; column++) {
            sprintf(text, "%d", stats.all[lines[row] + column]);
            WString_SetTranslated(&value, text);
            WString_Copy(UITable_Label(table, row, 1 + column), &value);
        }
    for (column = 0; column < 2; column++) {
        unsigned shots = stats.shots[column], hits = stats.hits[column];
        if (!shots) {
            WString none;
            WString_Init(&none);
            WString_Set(&none, UI_LocalizeText("No Shots"));
            WString_Copy(&value, &none);
            WString_Free(&none);
        } else {
            sprintf(text, "%.2f%%", (double)((xreal)hits * 100.0 / shots));
            WString_SetTranslated(&value, text);
        }
        WString_Copy(UITable_Label(table, 7, 1 + column), &value);
    }
    for (column = 0; column < 2; column++) {
        sprintf(text, "%d", stats.all[18 + column]);
        WString_SetTranslated(&value, text);
        WString_Copy(UITable_Label(table, 8, 1 + column), &value);
    }
    /* favourite weapons, chosen from lists */
    for (row = 0; row < 2; row++)
        for (column = 0; column < 2; column++) table->rows.begin[9 + row].cells.begin[1 + column].choice = stats.all[2 * row + column];
    WString_Free(&value);
}

/* --- scoreboard */
static inline void UIText_Set(UIText *text, const wchar16 *string) { WString_Set(&text->text, string); }

/* 0E5000: XUI_ScoreboardSimulate (at the end of a map its first line changes between the messages 1 and 2) */
void XUI_ScoreboardSimulate(void)
{
    UIDialog *screen;
    wchar16 text[256];
    ScorePanel_Simulate(*(void **)((char *)gViewPort + 0xA5C));
    if (!(g_bIntermissionTimeInit & 1)) {
        g_bIntermissionTimeInit |= 1;
        CStopwatch_Construct(&g_IntermissionTime);
    }
    screen = UI_FindDialog("Scoreboard");
    screen->title->align = 0x12;
    if (g_74A27C) {
        UIText_Set(screen->backgroundText[3], u" ");
        UIText_Set(screen->backgroundText[4], u" ");
        if (!g_bIntermissionShown) {
            CStopwatch_Start(&g_IntermissionTime);
            WString_Copy(&screen->title->text, &screen->message->text);
        }
        g_bIntermissionShown = TRUE;
        if (CStopwatch_GetSeconds(&g_IntermissionTime) > 10 && !g_bIntermissionSecond) {
            g_bIntermissionSecond = TRUE;
            WString_Copy(&screen->title->text, &screen->backgroundText[2]->text);
        }
        return;
    }
    UIText_Set(screen->title, u" ");
    if (mp_dedicated_server.value == 0) {
        UIText_Set(screen->backgroundText[3], u" ");
        UIText_Set(screen->backgroundText[4], u" ");
        return;
    }
    screen->backgroundText[3]->align = 0;
    screen->backgroundText[4]->align = 1;
    if (g_bMapTitleChanged) {
        g_bMapTitleChanged = FALSE;
        WString_AppendText(&screen->backgroundText[3]->text, g_wszMapTitle, wcslen(g_wszMapTitle));
    }
    if (g_bIntermissionShown) {
        UI_PopScreen();
        g_bIntermissionShown = FALSE;
        WString_AppendText(&screen->backgroundText[3]->text, g_wszMapTitle, wcslen(g_wszMapTitle));
    }
    {
        int seconds = (int)GetRoundTimeLeft();
        swprintf(text, u"%d:%02d", seconds / 60, seconds % 60);
    }
    UIText_Set(screen->backgroundText[4], text);
}

/* --- the buy button: a short press opens the buy menu, or closes it */

/* 0E6280: XUI_BuyButtonDown */
void XUI_BuyButtonDown(void) { CStopwatch_Start(&g_BuyMenuButtonTime); }

/* 0E62C0: BuyMenu_ButtonUp */
void BuyMenu_ButtonUp(void)
{
    float time = CStopwatch_GetSeconds(&g_BuyMenuButtonTime);
    const gamepad_t *pad = &g_Gamepads[g_iActiveGamepad];
    if (time > 0.5 || time < 0.05) return;
    if (pad->fX1 > 0.4f || pad->fX1 < -0.4f || pad->fY1 > 0.4f || pad->fY1 < -0.4f) return;       /* the stick was meant, not its button */
    CStopwatch_Start(&g_BuyMenuButtonTime);
    if (g_pActiveScreen && FStrEq(g_pActiveScreen->menuType, "buymenu")) {
        g_pClosedBuyMenu = g_pActiveScreen;
        ClientUI_Command("exit");
    } else ClientUI_Command("canbuy");
}

/* --- leaving, the next map, the next team */

/* 0E6160: XUI_AllowInputPolling */
void XUI_AllowInputPolling(void) { g_bXboxUILauncher = TRUE; }

/* 0E6430: XUI_SystemLinkHostEndSession */
void XUI_SystemLinkHostEndSession(void) { GameSession_SendHostQuit(g_GameSession, TRUE); }

/* 0E6440: XUI_SystemLinkClientEndSession */
void XUI_SystemLinkClientEndSession(void)
{
    if (!g_fOnlineGame && !g_fLinkGame && (g_iGameMode == LAUNCH_TRAINING || g_iGameMode == LAUNCH_SINGLEPLAYER)) XUI_SystemLinkEndSession();
    else GameSession_SendLeaving(g_GameSession);
}

/* 0E6FE0: XUI_SetNextMap */
void XUI_SetNextMap(void)
{
    if (Cmd_Argc() == 2) strcpy_(g_szChosenNextMap, Cmd_Argv(1));
}

/* the map that is played cannot be chosen */
static inline void UI_DisableCurrentMap(UITable *table)
{
    static const wchar16 *const maps[20] = { u"Airstrip", u"Aztec", u"Chateau", u"Cobble", u"Corruption", u"Dust", u"Dust 2", u"Fastline", u"Havana", u"Inferno", u"Italy",
        u"Miami", u"Militia", u"Office", u"Piranesi", u"Prodigy", u"Stadium", u"Tides", u"Truth", u"Vostok" };
    enum { INFERNO = 9, OFFICE = 13 };                      /* only in some games: rows without them move up */
    int i, row = 0, all;
    for (i = 0; i < UITable_RowCount(table); i++) table->rows.begin[i].flags &= ~UIROW_DISABLED;
    all = (g_LaunchSetting0 && g_LaunchSetting1) || UITable_RowCount(table) == 21;
    for (i = 0; i < 20; i++) {
        if (!all && ((i == INFERNO && !g_LaunchSetting1) || (i == OFFICE && !g_LaunchSetting0))) continue;
        if (!wcscmp(g_wszMapTitle, maps[i])) {
            table->rows.begin[row].flags |= UIROW_DISABLED;
            return;
        }
        row++;
    }
}

/* 0E7220: XUI_ChangeMapsOnEntry */
void XUI_ChangeMapsOnEntry(void) { UI_DisableCurrentMap(UI_GetTable("ChangeMaps")); }

/* 0E7C90: XUI_VoteMapOnEntry */
void XUI_VoteMapOnEntry(void) { UI_DisableCurrentMap(UI_GetTable("PlayerMapVoting")); }

/* 0E7BA0: XUI_SetNextTeam */
void XUI_SetNextTeam(void)
{
    if (Cmd_Argc() == 2) strcpy_(g_szNextTeam, Cmd_Argv(1));
}

/* 0E7C00: XUI_ChangeTeamsConfirmed */
void XUI_ChangeTeamsConfirmed(void)
{
    if (FStrEq(g_szNextTeam, "Auto")) Cbuf_AddText("switch_to_auto;xbui exit");
    else if (FStrEq(g_szNextTeam, "CT")) Cbuf_AddText("switch_to_counter_terrorist;xbui exit");
    else if (FStrEq(g_szNextTeam, "T")) Cbuf_AddText("switch_to_terrorist;xbui exit");
    else if (FStrEq(g_szNextTeam, "Spectator")) Cbuf_AddText("switch_to_spectator;xbui exit");
}
