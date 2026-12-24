/* launcher_c2.c - the menus in front of the game (FrontEndUI*.txt): the settings of a match and starting it.  The functions are console
 * commands (XboxUI_InitLauncher); a menu calls its ...Simulate command every frame to keep the settings consistent. */
#include "launcher_c2.h"

enum { OPTIONS_CUSTOM = 4 };                    /* the fifth of the presets */

static inline UITable *UI_GetTable(const char *screen) { return UI_FindDialog(screen)->table; }
/* a setting is the second cell of a row */
static inline UICell *UITable_Setting(UITable *table, int row) { return &table->rows.begin[row].cells.begin[1]; }
static inline void UICell_EnableChoices(UICell *cell, int first, int end, int enabled)
{
    for (; first < end; first++) cell->enabled[first] = enabled;
}
static inline void UIRow_Enable(UITable *table, int row, int enabled)
{
    if (enabled) table->rows.begin[row].flags &= ~UIROW_DISABLED;
    else table->rows.begin[row].flags |= UIROW_DISABLED;
}
/* images and texts are hidden by their alpha */
static inline void UIDialog_ShowImage(UIDialog *self, int image, int show) { self->backgroundImages[image]->image->color[3] = show; }
static inline void UIDialog_ShowText(UIDialog *self, int text) { self->backgroundText[text]->color[3] = 1; }

static inline void UITable_SetDefaults(UITable *table)
{
    int i, count = UITable_RowCount(table);
    for (i = 0; i < count; i++) UITable_Setting(table, i)->choice = UITable_Setting(table, i)->defaultChoice;
}

/* --- starting a level: the command line for the next program goes into a file */
static inline void UI_WriteLaunchCommand(const char *command)
{
    FILE *file;
    unlink_xb("T:\\releasemap.txt");
    file = fopen("Z:\\releasemap.txt", "wb");
    fwrite(command, strlen_(command) + 1, 1, file);
    fclose(file);
}

static inline void UI_LaunchMap(const char *command, int mode, int returnScreen)
{
    LaunchData launch;
    UI_WriteLaunchCommand(command);
    memset(&launch, 0, sizeof(launch));
    launch.mode = mode;
    launch.returnScreen = returnScreen;
    Sys_RelaunchGame(&launch);
}

/* 0E18B0: XUI_LaunchTrainingMap */
void XUI_LaunchTrainingMap(void)
{
    char command[256];
    if (!UI_GetTable("SuperLauncher_Training")->selection) {
        strcpy_(command, "+teampreference 2 +map cs_training +mp_startmoney 16000 +mp_roundtime 9 +mp_buytime 9");
        strcpy_(g_szLaunchMap, "cs_training");
    } else {
        strcpy_(command, "+teampreference 1 +map de_training +mp_startmoney 16000 +mp_roundtime 9 +mp_buytime 9");
        strcpy_(g_szLaunchMap, "de_training");
    }
    UI_LaunchMap(command, LAUNCH_TRAINING, 0);
}

/* --- the first screens */

/* 0E19C0: AttractMovie_Simulate (a film plays when nobody has touched the controller for 75 seconds) */
void AttractMovie_Simulate(void)
{
    if (g_pActiveScreen && g_pActiveScreen->modal >= 100) return;
    if (g_iAttractTime > 75000) {
        SoundSystem_SetVolume(g_SoundSystem, 3, 0);
        Movie_Play("D:\\Media\\Videos\\AttractMovie.xmv", TRUE, g_552309);
        SoundSystem_SetVolume(g_SoundSystem, 3, 50);
        UI_ResetClock();
        g_iAttractTime = 0;
        IN_Commands(FALSE);
        g_bAttractMovieEnded = TRUE;
        return;
    }
    g_iAttractTime += g_bUITimeRuns ? g_iUIFrameTime : 0;
    if (g_iUIAnyInput) g_iAttractTime = 0;
}

/* 0E1A70: XUI_StartScreenSimulate (the controller that presses Start is the player's; the press that ended the film does not count) */
void XUI_StartScreenSimulate(void)
{
    int i;
    byte pressed = FALSE, ignore;
    AttractMovie_Simulate();
    ignore = g_bAttractMovieEnded;
    for (i = 0; i < 4; i++)
        if (g_Gamepads[i].wButtons & XINPUT_GAMEPAD_START) {
            pressed = TRUE;
            if (ignore) return;
            g_iActiveGamepad = i;
            g_552309 = TRUE;
        }
    if (ignore && !pressed) g_bAttractMovieEnded = FALSE;
}

/* 0E1AC0: XUI_PrintProfileName */
void XUI_PrintProfileName(void)
{
    static const UIColor white = { 1, 1, 1, 1 };
    WString name;
    WString_Init(&name);
    WString_Set(&name, g_ProfileState.name);
    UI_DrawText(&name, g_pUIFont, 125, 75, white, 0.75f, 0.75f, 0, 300);
    WString_Free(&name);
}

/* 0E1BC0: XUI_MainMenuSimulate */
void XUI_MainMenuSimulate(void)
{
    UIDialog *screen = UI_FindDialog("SuperLauncher_MainScreen");
    if (screen) Live_GetStatusText(&screen->title->text, &screen->message->text);
    AttractMovie_Simulate();
}

/* 0E1BF0: XUI_PlayCredits */
void XUI_PlayCredits(void)
{
    long long count;
    SoundSystem_SetVolume(g_SoundSystem, 3, 0);
    Movie_Play("D:\\Media\\Videos\\Credits.xmv", TRUE, g_552309);
    SoundSystem_SetVolume(g_SoundSystem, 3, 50);
    if (g_bUITimeRuns) {
        QueryPerformanceCounter(&count);
        g_iUITime = g_iUILastTime = (int)((xreal)count * g_flUISecondsPerTick * 1000);
        g_iUIFrameTime = 0;
    }
    IN_Commands(FALSE);
}

/* --- a match against bots */

/* 0E1C70: XUI_SinglePlayerMatchOptionsAccept */
void XUI_SinglePlayerMatchOptionsAccept(void)
{
    if (UITable_Setting(UI_GetTable("SuperLauncher_SinglePlayerMatchOptions"), 3)->choice == OPTIONS_CUSTOM) Cmd_ExecuteString(1, "xbui open SuperLauncher_SinglePlayerMatchCustomOptions");
    else Cmd_ExecuteString(1, "xbui open SuperLauncher_SinglePlayerMatchMapList");
}

/* 0E1CC0: XUI_SinglePlayerMatchOptionsReset */
void XUI_SinglePlayerMatchOptionsReset(void) { UITable_SetDefaults(UI_GetTable("SuperLauncher_SinglePlayerMatchOptions")); }

/* 0E1D10: XUI_SinglePlayerMatchOptionsSimulate */
void XUI_SinglePlayerMatchOptionsSimulate(void)
{
    UITable *table = UI_GetTable("SuperLauncher_SinglePlayerMatchOptions");
    UICell *bots = UITable_Setting(table, 0);
    int limited = UITable_Setting(table, 2)->choice != 0;
    if (limited && bots->choice >= 8) bots->choice = 7;
    UICell_EnableChoices(bots, 8, 15, !limited);
}

/* 0E1D90: XUI_SinglePlayerMatchCustomOptionsReset */
void XUI_SinglePlayerMatchCustomOptionsReset(void) { UITable_SetDefaults(UI_GetTable("SuperLauncher_SinglePlayerMatchCustomOptions")); }

/* rows of the custom options */
enum { CUSTOM_MAXROUNDS = 1, CUSTOM_WINLIMIT = 2, CUSTOM_ROUNDTIME = 3, CUSTOM_C4TIMER = 8, CUSTOM_ROWS = 9 };
static inline void UI_SimulateCustomOptions(UITable *table, int custom)
{
    UICell *timer, *wins = UITable_Setting(table, CUSTOM_WINLIMIT);
    int i, rounds;
    for (i = 0; i < CUSTOM_ROWS; i++) UIRow_Enable(table, i, custom);
    timer = UITable_Setting(table, CUSTOM_C4TIMER);
    if (UITable_Setting(table, CUSTOM_ROUNDTIME)->choice == 0) {        /* the bomb has to go off within the round */
        if (timer->choice >= 4) timer->choice = 3;
        UICell_EnableChoices(timer, 4, 7, FALSE);
    } else UICell_EnableChoices(timer, 4, 7, TRUE);
    rounds = UITable_Setting(table, CUSTOM_MAXROUNDS)->choice;
    if (rounds > 0) {                                                   /* not more wins than rounds */
        int most = 2 * rounds - 1;
        if (wins->choice > most) wins->choice = most;
        for (i = 0; i < 12; i++) wins->enabled[i] = i <= most;
    } else UICell_EnableChoices(wins, 0, 12, TRUE);
}

/* 0E1DE0: XUI_SinglePlayerMatchCustomOptionsSimulate */
void XUI_SinglePlayerMatchCustomOptionsSimulate(void)
{
    UITable *options = UI_GetTable("SuperLauncher_SinglePlayerMatchOptions");
    UI_SimulateCustomOptions(UI_GetTable("SuperLauncher_SinglePlayerMatchCustomOptions"), UITable_Setting(options, 3)->choice == OPTIONS_CUSTOM);
}

/* 0E1FB0: XUI_SinglePlayerMatchBotOptionsRecord */
void XUI_SinglePlayerMatchBotOptionsRecord(void)
{
    UITable *table = UI_GetTable("SuperLauncher_SinglePlayerMatchBotOptions");
    int i, count = UITable_RowCount(table);
    for (i = 0; i < count; i++) g_iBotOptions[i] = UITable_Setting(table, i)->choice;
}

/* 0E2000: XUI_SinglePlayerMatchBotOptionsRestore */
void XUI_SinglePlayerMatchBotOptionsRestore(void)
{
    UITable *table = UI_GetTable("SuperLauncher_SinglePlayerMatchBotOptions");
    int i, count = UITable_RowCount(table);
    for (i = 0; i < count; i++) UITable_Setting(table, i)->choice = g_iBotOptions[i];
}

/* 0E2050: XUI_SinglePlayerMatchBotOptionsReset */
void XUI_SinglePlayerMatchBotOptionsReset(void) { UITable_SetDefaults(UI_GetTable("SuperLauncher_SinglePlayerMatchBotOptions")); }

/* 0E20A0: XUI_ControllerSetupSimulate (the picture shows what the selected row changes) */
void XUI_ControllerSetupSimulate(void)
{
    static const char *const sticks[4] = { "ContThumbsticks_RHanded_Final", "ContThumbsticks_LHanded_Final", "ContThumbsticks_RHanded_Mix_Final", "ContThumbsticks_LHanded_Mix_Final" };
    UIDialog *screen = UI_FindDialog("SuperLauncher_ControllerSetup");
    UITable *table = UI_GetTable("SuperLauncher_ControllerSetup");
    UIImage *picture = screen->backgroundImages[0]->image;
    const char *name;
    if (!table->selection) {
        unsigned layout = UITable_Setting(table, 0)->choice;
        name = sticks[layout > 3 ? 0 : layout];
    } else name = UITable_Setting(table, table->selection)->choice == 1 ? "ContButtons_LHanded" : "ContButtons_RHanded";
    strcpy_(picture->name, name);
    picture->texture = UI_LoadTexture(name);
}

/* 0E2270: XUI_SinglePlayerStartSession */
void XUI_SinglePlayerStartSession(void)
{
    static const char *const matches[4] = {
    "+mp_match_option_preset 1 +wait +bot_quota 7 +bot_difficulty 0 +bot_allow_rogues 0 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60"
        " +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime 12 +mp_buytime 9999 +mp_startmoney 6000 +mp_friendlyfire 0 +mp_c4timer 45",
    "+mp_match_option_preset 2 +wait +bot_quota 7 +bot_difficulty 1 +bot_allow_rogues 1 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60"
        " +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime 6 +mp_buytime 1.5 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 45",
    "+mp_match_option_preset 3 +wait +bot_quota 9 +bot_difficulty 2 +bot_allow_rogues 1 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60"
        " +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime 10 +mp_buytime 0.25 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 35",
    "+mp_match_option_preset 4 +wait +bot_quota 11 +bot_difficulty 3 +bot_allow_rogues 1 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60"
        " +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime 6 +mp_buytime 0.25 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 35",
    };
    static const char *const presets[4] = {
    "+mp_match_option_preset 1 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60 +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime"
        " 12 +mp_buytime 9999 +mp_startmoney 6000 +mp_friendlyfire 0 +mp_c4timer 45",
    "+mp_match_option_preset 2 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60 +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime 6"
        " +mp_buytime 1.5 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 45",
    "+mp_match_option_preset 3 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60 +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime"
        " 10 +mp_buytime 0.25 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 35",
    "+mp_match_option_preset 4 +mp_player_voting 0 +mp_dedicated_server 0 +mp_timelimit 60 +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime"
        " 6 +mp_buytime 0.25 +mp_startmoney 800 +mp_friendlyfire 0 +mp_c4timer 35",
    };
    char map[256], options[4096], preset[4096], bots[4096], command[4096], matchOptions[4096], customOptions[4096];
    UITable *match = UI_GetTable("SuperLauncher_SinglePlayerMatch"), *maps;
    UICell mapCell;
    if ((unsigned)match->selection <= 3) strcpy_(options, matches[match->selection]);
    else {
        UITable *table = UI_GetTable("SuperLauncher_SinglePlayerMatchOptions");
        unsigned choice;
        sprintf(matchOptions, "%s", UITable_CollectValues(table, 1, TRUE));
        sprintf(bots, "%s", UITable_CollectValues(UI_GetTable("SuperLauncher_SinglePlayerMatchBotOptions"), 1, TRUE));
        choice = UITable_Setting(table, 3)->choice;
        if (choice == OPTIONS_CUSTOM) {
            sprintf(customOptions, "%s", UITable_CollectValues(UI_GetTable("SuperLauncher_SinglePlayerMatchCustomOptions"), 1, TRUE));
            sprintf(options, "%s %s %s", matchOptions, customOptions, bots);
        } else {
            preset[0] = 0;                                  /* not set in the original */
            if (choice <= 3) strcpy_(preset, presets[choice]);
            sprintf(options, "%s %s %s", matchOptions, preset, bots);
        }
    }
    maps = UI_GetTable("SuperLauncher_SinglePlayerMatchMapList");
    UICell_CopyConstruct(&mapCell, maps->rows.begin[maps->selection].cells.begin);
    strcpy_(map, CString_Text(&mapCell.values.begin[0]));
    strcpy_(g_szLaunchMap, map);
    sprintf(command, "+map %s %s +bot_auto_vacate 0", map, options);
    UI_LaunchMap(command, LAUNCH_SINGLEPLAYER, match->selection == 4 ? 4 : 0);
    UICell_Destroy(&mapCell);
}

/* --- System Link */

/* 0E2620: XUI_LocalServerOptionsAccept */
void XUI_LocalServerOptionsAccept(void)
{
    if (UITable_Setting(UI_GetTable("SuperLauncher_LocalServerOptions"), 5)->choice == OPTIONS_CUSTOM) Cmd_ExecuteString(1, "xbui open SuperLauncher_LocalServerCustomOptions");
    else Cmd_ExecuteString(1, "xbui open SuperLauncher_LocalServerMapList");
}

/* 0E2670: XUI_LocalServerOptionsReset */
void XUI_LocalServerOptionsReset(void) { UITable_SetDefaults(UI_GetTable("SuperLauncher_LocalServerOptions")); }

/* Choice i of the number of players stands for i + 2.  Of the bots 0 means as many as players.  When the sum is too high, the
 * number that was not changed last gives way.  Returns the players and, by way of "bots", the bots. */
static inline int UI_BalanceBots(UITable *table, int botsRow, int limit, int lastPlayers, int *bots)
{
    UICell *playersCell = UITable_Setting(table, 1), *botsCell = UITable_Setting(table, botsRow);
    int players = playersCell->choice + 2, count = botsCell->choice, match = FALSE;
    if (players > 8) players = 8;
    if (!count) {
        count = players;
        match = TRUE;
    }
    if (lastPlayers != players) {
        while (count + players > limit) {
            if (match) {
                count = limit / 2;
                match = FALSE;
            } else count--;
            if (!count) UITable_Setting(table, 0)->choice = 0;
        }
    } else {
        while (count + players > limit) {
            players--;
            if (match) count--;
        }
    }
    playersCell->choice = players - 2;
    botsCell->choice = match ? 0 : count;
    UICell_EnableChoices(playersCell, 7, 15, FALSE);
    *bots = count;
    return players;
}

/* rows of the server options */
enum { SERVER_BOTS = 0, SERVER_PLAYERS = 1 };
enum { DEDICATED_NO, DEDICATED_YES };

/* 0E26C0: XUI_LocalServerOptionsSimulate */
void XUI_LocalServerOptionsSimulate(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LocalServerOptions");
    UICell *players = UITable_Setting(table, SERVER_PLAYERS);
    int withBots = UITable_Setting(table, SERVER_BOTS)->choice == 1, limited, i;
    for (i = 2; i <= 4; i++) UIRow_Enable(table, i, withBots);
    UIRow_Enable(table, 7, UITable_Setting(table, 6)->choice == 0);
    limited = UITable_Setting(table, 6)->choice == 1;
    if (limited && players->choice + 2 > 10) players->choice = 8;
    UICell_EnableChoices(players, 9, 15, !limited);
    if (withBots) {
        int bots;
        s_iLanPlayers = UI_BalanceBots(table, 2, UITable_Setting(table, 6)->choice == 0 ? 16 : 12, s_iLanPlayers, &bots);
        s_iLanBots = bots;
    } else {
        UICell_EnableChoices(players, 7, limited ? 9 : 15, TRUE);
        s_iLanPlayers = players->choice + 2;
        s_iLanBots = UITable_Setting(table, 2)->choice;
    }
}

/* 0E2900: XUI_LocalServerCustomOptionsReset */
void XUI_LocalServerCustomOptionsReset(void) { UITable_SetDefaults(UI_GetTable("SuperLauncher_LocalServerCustomOptions")); }

/* 0E2950: XUI_LocalServerCustomOptionsSimulate */
void XUI_LocalServerCustomOptionsSimulate(void)
{
    UITable *options = UI_GetTable("SuperLauncher_LocalServerOptions");
    UI_SimulateCustomOptions(UI_GetTable("SuperLauncher_LocalServerCustomOptions"), UITable_Setting(options, 5)->choice == OPTIONS_CUSTOM);
}

/* 0E2B20: UI_AddMaxPlayers (behind "maxhumanplayers N" comes "+maxplayers" with the bots and the place of a dedicated server) */
void UI_AddMaxPlayers(char *command)
{
    char copy[4096], number[4], *rest;
    const char *quota;
    int players, bots;
    strcpy_(copy, command);
    rest = strstr(copy, "maxhumanplayers") + 16;
    number[0] = rest[0];
    number[1] = rest[1];
    number[2] = 0;
    players = bots = atoi(number);
    quota = strstr(copy, "bot_quota");
    if (!quota) return;
    if (!strstr(copy, "bot_quota_match")) {
        number[0] = quota[10];
        number[1] = quota[11];
        number[2] = 0;
        bots = atoi(number);
    }
    bots += players;
    if (strstr(command, "dedicated_server")) bots++;
    _itoa(bots, number, 10);
    rest += players > 9 ? 2 : 1;
    *rest++ = 0;
    strcpy_(command, copy);
    strcpy_(command + strlen_(command), " +maxplayers ");
    strcpy_(command + strlen_(command), number);
    strcpy_(command + strlen_(command), " ");
    strcpy_(command + strlen_(command), rest);
}

/* 0E2D20: XUI_SystemLinkStartSession */
void XUI_SystemLinkStartSession(void)
{
    static const char *const presets[4] = {
    "+mp_match_option_preset 1 +mp_timelimit 60 +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime 12 +mp_buytime 9999 +mp_startmoney 6000"
        " +mp_friendlyfire 0 +mp_c4timer 45",
    "+mp_match_option_preset 2 +mp_timelimit 60 +mp_maxrounds 7 +mp_winlimit 4 +mp_roundtime 5 +mp_freezetime 6 +mp_buytime 1.5 +mp_startmoney 800"
        " +mp_friendlyfire 0 +mp_c4timer 45",
    "+mp_match_option_preset 3 +mp_timelimit 60 +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime 10 +mp_buytime 0.25 +mp_startmoney 800"
        " +mp_friendlyfire 0 +mp_c4timer 35",
    "+mp_match_option_preset 4 +mp_timelimit 60 +mp_maxrounds 12 +mp_winlimit 7 +mp_roundtime 3 +mp_freezetime 6 +mp_buytime 0.25 +mp_startmoney 800"
        " +mp_friendlyfire 0 +mp_c4timer 35",
    };
    char map[128], options[4096], preset[4096], settings[4096], command[4096], random[128];
    UITable *table = UI_GetTable("SuperLauncher_LocalServerOptions");
    const char *rules = preset;
    UICell mapCell;
    unsigned choice;
    sprintf(options, "%s", UITable_CollectValues(table, 1, FALSE));
    choice = UITable_Setting(table, 5)->choice;
    if (choice == OPTIONS_CUSTOM) rules = UITable_CollectValues(UI_GetTable("SuperLauncher_LocalServerCustomOptions"), 1, TRUE);
    else {
        preset[0] = 0;                                      /* not set in the original */
        if (choice <= 3) strcpy_(preset, presets[choice]);
    }
    sprintf(settings, "%s %s", options, rules);
    table = UI_GetTable("SuperLauncher_LocalServerMapList");
    UICell_CopyConstruct(&mapCell, table->rows.begin[table->selection].cells.begin);
    strcpy_(map, CString_Text(&mapCell.values.begin[0]));
    strcpy_(g_szLaunchMap, map);
    if (strstr(map, "random")) {                            /* "random_" tells the game to go on with random maps */
        MapCycle_PickRandom("", random);
        strcpy_(map, "random_");
        strcpy_(map + strlen_(map), random);
        strcpy_(g_szLaunchMap, random);
    }
    sprintf(options, "+map %s %s", map, settings);
    UI_AddMaxPlayers(options);
    sprintf(command, "%s\r\n", options);
    UI_LaunchMap(command, LAUNCH_SYSTEMLINK, 0);
    UICell_Destroy(&mapCell);
}

/* the arrows beside a list that does not fit on the screen */
static inline void UIDialog_ShowArrows(UIDialog *screen, int up)
{
    int last, visible;
    UIDialog_ShowImage(screen, up, FALSE);
    UIDialog_ShowImage(screen, up + 1, FALSE);
    UITable_GetVisibleRows(screen->table, g_iUIFontHeight, screen->table->textScale, &last, &visible);
    if (screen->table->rows.begin && (unsigned)(screen->table->rows.end - screen->table->rows.begin) > (unsigned)visible) {
        UIDialog_ShowImage(screen, up, TRUE);
        UIDialog_ShowImage(screen, up + 1, TRUE);
    }
}

/* the texts of the browser */
enum { BROWSE_BOMB = 1, BROWSE_HOSTAGE, BROWSE_RANDOM, BROWSE_DEDICATED, BROWSE_NOT_DEDICATED, BROWSE_TIME, BROWSE_NO_TIME, BROWSE_ROUNDS, BROWSE_NO_ROUNDS, BROWSE_PRESET,
    BROWSE_CUSTOM = 14, BROWSE_FRIENDLY_FIRE, BROWSE_NO_FRIENDLY_FIRE };

/* a value to the right of a caption */
static inline void UI_DrawBesideText(const UIText *caption, const char *text)
{
    static const UIColor blue = { 54 / 255.0f, 83 / 255.0f, 107 / 255.0f, 1 };
    wchar16 wide[256] = { 0 };                              /* not cleared in the original, nor the text terminated */
    WString value;
    float width = 0, height = 0, x, y;
    g_pUIFont->scaleX = 0.75f;
    g_pUIFont->scaleY = 0.75f;
    Font_GetTextExtent(g_pUIFont, WString_Text(&caption->text), &width, &height, TRUE);
    g_pUIFont->scaleX = 1;
    g_pUIFont->scaleY = 1;
    x = (int)((xreal)width + caption->rect.left + 3);
    y = (int)caption->rect.top;
    MultiByteToWideChar(0, 0, text, strlen_(text), wide, 255);
    WString_Init(&value);
    WString_Set(&value, wide);
    UI_DrawText(&value, g_pUIFont, x, y, blue, 0.75f, 0.75f, 0, 300);
    WString_Free(&value);
}

/* 0E3040: XUI_LocalServerBrowseServersSimulate (details of the selected game) */
void XUI_LocalServerBrowseServersSimulate(void)
{
    static const wchar16 *const hostageMaps[] = { u"Havana", u"Italy", u"Miami", u"Militia", u"Office" };
    static const wchar16 *const bombMaps[] = { u"Airstrip", u"Aztec", u"Chateau", u"Cobble", u"Corruption", u"Dust", u"Dust 2", u"Fastline", u"Inferno",
        u"Piranesi", u"Prodigy", u"Stadium", u"Tides", u"Truth", u"Vostok" };
    UIDialog *screen = UI_FindDialog("SuperLauncher_BrowseForLocalServers");
    UITable *table = screen->table;
    LanGame game;
    char text[128];
    unsigned i;
    int kind = 0;
    if (!UITable_RowCount(table)) return;
    UIDialog_ShowImage(screen, 2, !g_bNoLanGames);
    UIDialog_ShowArrows(screen, 3);
    for (i = 1; (int)i < screen->backgroundTextCount; i++) screen->backgroundText[i]->color[3] = 0;
    if (!g_LanGames.begin || g_LanGames.begin == g_LanGames.end) return;
    game = g_LanGames.begin[table->selection];
    for (i = 0; i < sizeof(bombMaps) / sizeof(bombMaps[0]); i++)
        if (!wcscmp(game.mapTitle, bombMaps[i])) kind = BROWSE_BOMB;
    for (i = 0; i < sizeof(hostageMaps) / sizeof(hostageMaps[0]); i++)
        if (!wcscmp(game.mapTitle, hostageMaps[i])) kind = BROWSE_HOSTAGE;
    if (!wcscmp(game.mapTitle, u"Random")) kind = BROWSE_RANDOM;
    if (kind) UIDialog_ShowText(screen, kind);
    UIDialog_ShowText(screen, game.dedicated ? BROWSE_DEDICATED : BROWSE_NOT_DEDICATED);
    if (game.secondsLeft >= 0) {
        UIDialog_ShowText(screen, BROWSE_TIME);
        sprintf(text, "%d:%02d", game.secondsLeft / 60, game.secondsLeft % 60);
        UI_DrawBesideText(screen->backgroundText[BROWSE_TIME], text);
    } else UIDialog_ShowText(screen, BROWSE_NO_TIME);
    if (game.roundsLeft != 255) {
        UIDialog_ShowText(screen, BROWSE_ROUNDS);
        sprintf(text, "%d", game.roundsLeft);
        UI_DrawBesideText(screen->backgroundText[BROWSE_ROUNDS], text);
    } else UIDialog_ShowText(screen, BROWSE_NO_ROUNDS);
    if (!game.optionPreset) UIDialog_ShowText(screen, BROWSE_CUSTOM);
    else if (game.optionPreset <= 4) UIDialog_ShowText(screen, BROWSE_PRESET + game.optionPreset - 1);
    UIDialog_ShowText(screen, game.friendlyFire ? BROWSE_FRIENDLY_FIRE : BROWSE_NO_FRIENDLY_FIRE);
}

/* 0E4CD0: LanGameVector_Size */
unsigned LanGameVector_Size(const LanGameVector *self) { return self->begin ? self->end - self->begin : 0; }

/* --- Xbox Live */

/* 0E3930: XUI_LiveMainScreenSimulate */
void XUI_LiveMainScreenSimulate(void)
{
    UIDialog *screen = UI_FindDialog("SuperLauncher_Live");
    if (screen) Live_GetStatusText(&screen->title->text, &screen->message->text);
}

/* 0E3960: XUI_LiveServerOptionsInit (the upstream bandwidth limits the number of players) */
void XUI_LiveServerOptionsInit(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LiveServerOptions");
    UICell *players;
    int most;
    (void)UI_FindDialog("SuperLauncher_LiveServerCustomOptions");
    (void)UI_FindDialog("SuperLauncher_LiveServerMapList");
    if (g_LiveQos.flags != LIVEQOS_COMPLETE || g_LiveQos.upBitsPerSecond < 96000) most = 2;
    else if (g_LiveQos.upBitsPerSecond < 128000) most = 4;
    else if (g_LiveQos.upBitsPerSecond < 256000) most = 6;
    else most = 14;
    if (most < 14) g_bLiveBadQos = TRUE;
    else {
        g_bLiveBadQos = FALSE;
        g_bLiveBadQosShown = FALSE;
    }
    g_iLiveMaxPlayers = most + 2;
    players = UITable_Setting(table, SERVER_PLAYERS);
    UICell_EnableChoices(players, 0, most + 1, TRUE);
    UICell_EnableChoices(players, most + 1, 15, FALSE);
    if (most < (signed char)g_ProfileState.livePlayers) players->choice = most;
}

/* 0E3A50: XUI_LiveServerOptionsAccept */
void XUI_LiveServerOptionsAccept(void)
{
    if (UITable_Setting(UI_GetTable("SuperLauncher_LiveServerOptions"), 6)->choice == OPTIONS_CUSTOM) Cmd_ExecuteString(1, "xbui open SuperLauncher_LiveServerCustomOptions");
    else Cmd_ExecuteString(1, "xbui open SuperLauncher_LiveServerMapList");
}

/* 0E3AA0: XUI_LiveServerOptionsReset */
void XUI_LiveServerOptionsReset(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LiveServerOptions");
    UITable_SetDefaults(table);
    UITable_Setting(table, SERVER_PLAYERS)->choice = g_iLiveMaxPlayers - 2;
}

/* 0E3B00: XUI_LiveServerOptionsSimulate */
void XUI_LiveServerOptionsSimulate(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LiveServerOptions");
    UICell *players = UITable_Setting(table, SERVER_PLAYERS), *privateSlots = UITable_Setting(table, 2);
    int withBots = UITable_Setting(table, SERVER_BOTS)->choice == 1, dedicated = UITable_Setting(table, 8)->choice, most = g_iLiveMaxPlayers, i, count, last;
    for (i = 3; i <= 5; i++) UIRow_Enable(table, i, withBots);
    UIRow_Enable(table, 7, !withBots);                      /* no ranking with bots */
    if (withBots) UITable_Setting(table, 7)->choice = 1;
    UIRow_Enable(table, 9, !dedicated);
    if (players->choice < 4) UIRow_Enable(table, 7, FALSE);
    if (dedicated == DEDICATED_YES) {
        if (players->choice + 2 > 10) players->choice = 8;
        UICell_EnableChoices(players, 9, 15, FALSE);
    } else UICell_EnableChoices(players, 9, most - 1, TRUE);
    if (withBots) {
        int bots, limit = dedicated ? 12 : 16;
        if (limit > most) limit = most;
        s_iLivePlayers = UI_BalanceBots(table, 3, limit, s_iLivePlayers, &bots);
        s_iLiveBots = bots;
    } else {
        int limit = dedicated == DEDICATED_YES ? 10 : 16;
        if (limit > most) limit = most;
        UICell_EnableChoices(players, 7, limit - 1, TRUE);
        s_iLivePlayers = players->choice + 2;
        s_iLiveBots = UITable_Setting(table, 3)->choice;
    }
    count = players->choice + 2;                            /* private slots; on a dedicated server one has to stay public */
    last = dedicated ? count - 1 : count;
    if (privateSlots->choice > last) privateSlots->choice = last;
    for (i = 0; i < 17; i++) privateSlots->enabled[i] = i <= last;
    if (g_LiveQos.flags != LIVEQOS_COMPLETE) ClientUI_Command("open SuperLauncher_LiveServerTestingQOS");
    else if (g_bLiveBadQos && !g_bLiveBadQosShown) {
        ClientUI_Command("open SuperLauncher_LiveServerBadQOS");
        g_bLiveBadQosShown = TRUE;
    }
}

/* 0E3EA0: XUI_LiveServerQOSSimulate */
void XUI_LiveServerQOSSimulate(void)
{
    if (g_LiveQos.flags == LIVEQOS_COMPLETE) ClientUI_Command("back");
}

/* 0E3EC0: XUI_LiveServerCustomOptionsReset */
void XUI_LiveServerCustomOptionsReset(void) { UITable_SetDefaults(UI_GetTable("SuperLauncher_LiveServerCustomOptions")); }

/* 0E3F10: XUI_LiveServerCustomOptionsSimulate */
void XUI_LiveServerCustomOptionsSimulate(void)
{
    UITable *options = UI_GetTable("SuperLauncher_LiveServerOptions");
    UI_SimulateCustomOptions(UI_GetTable("SuperLauncher_LiveServerCustomOptions"), UITable_Setting(options, 6)->choice == OPTIONS_CUSTOM);
}

/* 0E40E0: XUI_LiveBrowseServersSimulate */
void XUI_LiveBrowseServersSimulate(void)
{
    UIDialog *screen = UI_FindDialog("SuperLauncher_LiveBrowseSessions");
    UITable *table = screen->table;
    if (!UITable_RowCount(table)) return;
    UIDialog_ShowImage(screen, 2, wcscmp(WString_Text(&UITable_Setting(table, table->selection)->labels.begin[0]), u"....") != 0);
    UIDialog_ShowArrows(screen, 3);
    LiveBrowse_ShowDetails();
}

/* 0E41E0: XUI_LiveOptiMatchOptionsAccept */
void XUI_LiveOptiMatchOptionsAccept(void)
{
    static const int presets[5] = { 3, 0, 1, 4, 2 };
    UITable *table = UI_GetTable("SuperLauncher_LiveOptiMatchOptions");
    int choice[7], i;
    for (i = 0; i < 7; i++) {
        choice[i] = UITable_Setting(table, i)->choice;
        g_ProfileState.optiMatch[i] = choice[i];
    }
    Profile_Save(&g_ProfileState);
    /* the first choice of each is "any" */
    LiveBrowse_Search(choice[0] ? choice[0] + 1 : -1, choice[1], choice[2] ? choice[2] - 1 : -1, choice[3] ? choice[3] - 1 : -1,
        choice[4] ? presets[choice[4] - 1] : -1, choice[5] ? choice[5] - 1 : -1, choice[6] ? choice[6] - 1 : -1);
}

/* 0E4340: XUI_LiveOptiMatchOptionsInit */
void XUI_LiveOptiMatchOptionsInit(void) { LiveOptiMatch_LoadOptions(); }

/* 0E4350: XUI_LiveOptiMatchOptionsReset */
void XUI_LiveOptiMatchOptionsReset(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LiveOptiMatchOptions");
    int i;
    UITable_Setting(table, 0)->choice = 15;
    UITable_Setting(table, 1)->choice = 1;
    for (i = 2; i < 7; i++) UITable_Setting(table, i)->choice = 0;
}

/* 0E43F0: XUI_LiveOptiMatchOptionsSimulate */
void XUI_LiveOptiMatchOptionsSimulate(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LiveOptiMatchOptions");
    UICell *most = UITable_Setting(table, 0), *least = UITable_Setting(table, 1);
    int i;
    if (UITable_Setting(table, 5)->choice == 1 && most->choice > 9) most->choice = 9;
    if (UITable_Setting(table, 2)->choice == 2) {
        if (most->choice > 14) most->choice = 14;
        if (UITable_Setting(table, 6)->choice == 2) UITable_Setting(table, 6)->choice = 1;
    }
    if (most->choice && least->choice > most->choice) least->choice = most->choice;
    for (i = 1; i < 16; i++) least->enabled[i] = !most->choice || i <= most->choice;
}

/* 0E44D0: XUI_LivePlayersListSimulate */
void XUI_LivePlayersListSimulate(void)
{
    UIDialog *screen = UI_FindDialog("SuperLauncher_LivePlayersList");
    if (UITable_RowCount(screen->table)) UIDialog_ShowArrows(screen, 2);
}

/* 0E6050: XUI_InGameLivePlayersListSimulate */
void XUI_InGameLivePlayersListSimulate(void)
{
    UIDialog *screen = UI_FindDialog("InGame_LivePlayersList");
    if (UITable_RowCount(screen->table)) UIDialog_ShowArrows(screen, 1);
}

/* 0E4570: XUI_LiveLeaderboardOptionsInit */
void XUI_LiveLeaderboardOptionsInit(void) { Leaderboard_LoadOptions(); }

/* 0E4580: XUI_LiveLeaderboardOptionsAccept */
void XUI_LiveLeaderboardOptionsAccept(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LiveLeaderboardOptions");
    int i;
    for (i = 0; i < 3; i++) g_ProfileState.leaderboard[i] = UITable_Setting(table, i)->choice;
    Profile_Save(&g_ProfileState);
    Leaderboard_Request(FALSE, FALSE, TRUE, FALSE);
}

static inline void UIRow_AddWideLabel(UIRow *row, const wchar16 *text)
{
    WString label;
    WString_Init(&label);
    WString_Set(&label, text);
    UIRow_AddLabel(row, g_LeaderboardColor, &label, g_LeaderboardBackground);
    WString_Free(&label);
}

/* 0E4650: XUI_LiveLeaderboardDisplayInit */
void XUI_LiveLeaderboardDisplayInit(void)
{
    UITable *table = UI_GetTable("SuperLauncher_LiveLeaderboardDisplay");
    UIRow *row = table->rows.begin;
    table->selection = 0;
    if (row) {
        if (row->command) {
            free(row->command);
            row->command = NULL;
        }
        row->flags = 0;
        UICellVector_Destroy(&row->cells);
        UIRow_AddWideLabel(row, u"PLEASE WAIT");
        UIRow_AddWideLabel(row, u"....");
        UIRow_AddWideLabel(row, u"Retrieving");
        UIRow_AddWideLabel(row, u"....");
    }
    if (g_bLeaderboardFirstPage) {
        g_iLeaderboardState = 2;
        g_bLeaderboardFirstPage = FALSE;
        g_iLeaderboardRows = g_ProfileState.leaderboard[0] ? 11 : 1;
        UITable_MoveSelection(g_iLeaderboardSelection);
    }
}

/* 0E48B0: XUI_LiveLeaderboardDisplayTop */
void XUI_LiveLeaderboardDisplayTop(void) { Leaderboard_Request(FALSE, FALSE, FALSE, FALSE); }

/* 0E48D0: XUI_LiveLeaderboardDisplayFindMe */
void XUI_LiveLeaderboardDisplayFindMe(void) { Leaderboard_Request(FALSE, FALSE, FALSE, TRUE); }

/* 0E48F0: XUI_LiveLeaderboardDisplayDetails */
void XUI_LiveLeaderboardDisplayDetails(void)
{
    UI_FindDialog("SuperLauncher_LiveLeaderboardDisplay");      /* sic: the result is not used */
    Leaderboard_ShowDetails();
}

/* 0E4910: XUI_LiveLeaderboardDisplayStop */
void XUI_LiveLeaderboardDisplayStop(void)
{
    if (!g_hLeaderboardTask) return;
    XOnlineTaskClose_2(g_hLeaderboardTask);
    g_hLeaderboardTask = NULL;
}

/* 0E4930: XUI_LiveLeaderboardDisplayPageUp */
void XUI_LiveLeaderboardDisplayPageUp(void) { Leaderboard_Request(TRUE, FALSE, FALSE, FALSE); }

/* 0E4950: XUI_LiveLeaderboardDisplayPageDown */
void XUI_LiveLeaderboardDisplayPageDown(void) { Leaderboard_Request(FALSE, TRUE, FALSE, FALSE); }

/* 0E4970: XUI_LiveLeaderboardDisplaySimulate */
void XUI_LiveLeaderboardDisplaySimulate(void) { Leaderboard_Think(); }

/* --- options that take effect at once */

static inline void UI_SimulateVibration(UITable *table, byte *wasOn, int sample)
{
    if (!UITable_Setting(table, 4)->choice) {
        g_pForceFeedback->enabled = FALSE;
        *wasOn = FALSE;
    } else if (!*wasOn) {
        g_pForceFeedback->enabled = TRUE;
        ForceFeedbackSystem_StartEffect(g_pForceFeedback, 1, 1, sample);
        *wasOn = TRUE;
    }
}

/* 0E45E0: XUI_ControllerOptionsSimulate (the controller shakes when vibration is switched on) */
void XUI_ControllerOptionsSimulate(void) { UI_SimulateVibration(UI_GetTable("SuperLauncher_ControllerOptions"), &s_bVibrationOn, FALSE); }

/* 0E60F0: XUI_InGameControllerOptionsSimulate */
void XUI_InGameControllerOptionsSimulate(void) { UI_SimulateVibration(UI_GetTable("InGame_ControllerOptions"), &s_bInGameVibrationOn, TRUE); }

/* 0E6170: XUI_SetCurrentOnlineOptions */
void XUI_SetCurrentOnlineOptions(void)
{
    signed char output;
    GameSession_SetVoiceMask(g_GameSession, (signed char)g_ProfileState.online[0]);
    output = g_ProfileState.online[1];
    g_iVoiceOutput = output;
    g_iVoiceOption = (signed char)g_ProfileState.online[3];
    switch (output) {
    case 0: GameSession_SetVoiceOutput(g_GameSession, FALSE); break;
    case 1: GameSession_SetVoiceOutput(g_GameSession, TRUE); break;
    case 2: GameSession_SetVoiceOutput(g_GameSession, !g_bHeadsetConnected); break;
    }
    Live_SetOnlineStatus(g_ProfileState.online[2] != 0);
}

/* 0E61F0: XUI_SetCurrentControllerOptions */
void XUI_SetCurrentControllerOptions(void)
{
    joypitchinvert->value = g_ProfileState.controller[0] ? 1 : 0;
    r_righthand->value = g_ProfileState.controller[3] ? 0 : 1;
    g_pForceFeedback->enabled = (signed char)g_ProfileState.controller[4];
    IN_SetSensitivityLevel(g_ProfileState.controller[1]);
    JoystickConfig_Load(g_ProfileState.stickLayout, g_ProfileState.buttonLayout);
}

/* 0E6370: XUI_SystemLinkEndSession (back to the menu the game was started from) */
void XUI_SystemLinkEndSession(void)
{
    LaunchData launch;
    memset(&launch, 0, sizeof(launch));
    launch.mode = LAUNCH_MENU;
    if (!g_fOnlineGame && !g_fLinkGame) {
        if (g_iLaunchReturnScreen) launch.returnScreen = g_iLaunchReturnScreen;
        else switch (g_iGameMode) {
        case LAUNCH_TRAINING: launch.returnScreen = 2; break;
        case LAUNCH_SINGLEPLAYER: launch.returnScreen = 3; break;
        case LAUNCH_SYSTEMLINK: launch.returnScreen = 6; break;
        case 5: launch.returnScreen = 5; break;
        }
    }
    Sys_RelaunchGame(&launch);
}

/* --- messages of the training maps */
static inline int UI_IsTraining(void) { return !strncmp(g_pszLevelName + 3, "training", 8); }
/* opened after a while (the client looks at the stopwatch) */
static inline void UI_OpenLater(const char *command)
{
    strcpy_(g_szDelayedMenu, command);
    g_DelayedMenuTime.elapsed = 0;
    QueryPerformanceCounter(&g_DelayedMenuTime.start);
    g_DelayedMenuTime.running = TRUE;
}

/* 0E4D00: Tutorial_FoundHostage */
void Tutorial_FoundHostage(void) { if (UI_IsTraining()) ClientUI_Command("open Tutorial_CT_Found_Hostage"); }

/* 0E4D30: Training_BombPlanted */
void Training_BombPlanted(void) { if (UI_IsTraining()) ClientUI_Command("open Tutorial_T_PostBomb"); }

/* 0E4D60: Tutorial_HostageStay */
void Tutorial_HostageStay(void) { if (UI_IsTraining()) ClientUI_Command("open Tutorial_CT_Hostage_Stay"); }

/* 0E4D90: Training_OnHostagesRescued */
void Training_OnHostagesRescued(void) { if (UI_IsTraining()) UI_OpenLater("open Tutorial_CT_Hostage_Win"); }

/* 0E4E00: Training_OnHostagesNotRescuedInTime */
void Training_OnHostagesNotRescuedInTime(void) { if (UI_IsTraining()) ClientUI_Command("open Tutorial_CT_Hostage_Lose"); }

/* 0E4E30: Training_OnTerroristsWin */
void Training_OnTerroristsWin(void) { if (UI_IsTraining()) UI_OpenLater("open Tutorial_CT_Hostage_Lose_Dead"); }

/* 0E4EA0: Training_OnHostagesNotRescued */
void Training_OnHostagesNotRescued(void) { if (UI_IsTraining()) ClientUI_Command("open Tutorial_CT_Hostage_Lose_NoHostage"); }

/* 0E4ED0: Training_OnTargetBombed */
void Training_OnTargetBombed(void) { if (UI_IsTraining()) UI_OpenLater("open Tutorial_T_Win"); }

/* 0E4F60: Training_OnTargetSaved */
void Training_OnTargetSaved(void) { if (UI_IsTraining()) ClientUI_Command("open Tutorial_T_Lose"); }

/* 0E4F90: Training_OnCTsWin */
void Training_OnCTsWin(void) { if (UI_IsTraining()) UI_OpenLater("open Tutorial_T_Lose_Dead"); }

/* 0E6260: UI_BackIfNotPaused */
void UI_BackIfNotPaused(void)
{
    if (!g_74A27C) ClientUI_Command("back");
}

/* 0E52F0: UI_SendPlayerName (gamertag on Xbox Live, else the name of the profile) */
void UI_SendPlayerName(void)
{
    char name[256];
    if (g_bLiveSession) {
        const char *user = Live_FindSignedInUser(g_XOnline5616D0);
        if (!user) return;
        strcpy_(name, user);
    } else WideCharToMultiByte(0, 0, g_ProfileState.name, -1, name, 255, NULL, NULL);
    GameSession_SendPlayerName(g_GameSession, name);
}

/* 0E7040: Xbox_LoadMap (the program starts again with the old options and another map) */
void Xbox_LoadMap(char *map)
{
    char command[4096], random[256], *old, *rest;
    int isRandom = FALSE;
    if (strstr(map, "random")) {
        MapCycle_PickRandom(strlen_(map) > 7 ? map + 7 : "", random);       /* not the one of last time */
        strcpy_(map, "random_");
        strcpy_(map + strlen_(map), random);
        isRandom = TRUE;
    }
    old = strstr(g_pszLaunchCmd, "+map") + 5;
    *old = 0;
    rest = strstr(old + 1, "+");
    strcpy_(command, g_pszLaunchCmd);
    strcpy_(command + strlen_(command), map);
    strcpy_(command + strlen_(command), " ");
    strcpy_(command + strlen_(command), rest);
    UI_WriteLaunchCommand(command);
    NetGame_ChangeMap(g_GameSession, 1, isRandom ? random : map);
}
