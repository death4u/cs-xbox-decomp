/* xboxui_frame_c2.c - the menus at run time: clock, textures, the stack of open screens, buttons */
#include "xboxui_frame_c2.h"
int QueryPerformanceFrequency(long long *frequency);
void Sys_Error(const char *format, ...);
int vsnprintf(char *, unsigned, const char *, __builtin_va_list);
#ifdef DECOMP_TEST
#define UI_BREAK(message) __asm__("int3" : : "r"(message))
#else
#define UI_BREAK(message) Sys_Error("%s", message)
#endif
double floor(double);
int tolower(int);

/* 0C9A90: UI_Floor (passed to the C++ library) */
double UI_Floor(float x)
{
    return floor(x);
}

/* --- clock of the menus, in milliseconds */
GLOBAL(int, g_iUIStartTime);                    /* 552360 */
GLOBAL(int, g_iUIElapsedTime);                  /* 552364 */
static int UI_GetMilliseconds(void)
{
    long long ticks;
    QueryPerformanceCounter(&ticks);
    return (long long)((xreal)ticks * g_flUISecondsPerTick * 1000.0f);
}

/* 0C9AB0: UI_StartClock */
void UI_StartClock(void)
{
    long long frequency;
    if (g_bUITimeRuns) return;
    if (QueryPerformanceFrequency(&frequency)) g_flUISecondsPerTick = 1.0f / (xreal)frequency;
    g_iUIStartTime = g_iUITime = g_iUILastTime = UI_GetMilliseconds();
    g_iUIElapsedTime = 0;
    g_iUIFrameTime = 0;
    g_bUITimeRuns = TRUE;
}

/* 0C9B30: UI_ResetClock */
void UI_ResetClock(void)
{
    if (!g_bUITimeRuns) return;
    g_iUITime = g_iUILastTime = UI_GetMilliseconds();
    g_iUIFrameTime = 0;
}

/* 0C9B80: UI_UpdateClock */
void UI_UpdateClock(void)
{
    if (!g_bUITimeRuns) return;
    g_iUITime = g_iUILastTime;
    g_iUILastTime = UI_GetMilliseconds();
    g_iUIFrameTime = g_iUILastTime - g_iUITime;
    g_iUIElapsedTime = g_iUILastTime - g_iUIStartTime;
}

/* --- textures */
typedef struct UITexture_s { char *name; int texture; struct UITexture_s *next; } UITexture;
GLOBAL(UITexture *, g_pUITextures);             /* 552354 */
GLOBAL(int, numgltextures);                     /* 723268 */
GLOBAL(int, xpr_numtextures);                   /* 377788 */
int GL_LoadXboxTexture(const char *name, int a, int textureType, int texnum, int xprnum);
enum { MAX_GLTEXTURES = 1500 };

/* 0C9BE0: UI_ClearTextures */
void UI_ClearTextures(void)
{
    UITexture *entry;
    while ((entry = g_pUITextures)) {
        g_pUITextures = entry->next;
        if (entry->name) free(entry->name);
        free(entry);
    }
}

/* 0C9D10: UI_LoadTexture */
int UI_LoadTexture(const char *name)
{
    UITexture *entry;
    int texture;
    for (entry = g_pUITextures; entry; entry = entry->next)
        if (!stricmp(name, entry->name)) return entry->texture;
    texture = GL_LoadXboxTexture(name, 0, 4, numgltextures, xpr_numtextures);
    if (texture == -1) return -1;
    xpr_numtextures++;
    if (numgltextures + 1 >= MAX_GLTEXTURES) return -1;
    numgltextures++;
    entry = malloc(sizeof *entry);
    entry->name = UI_CopyString(name);
    entry->texture = texture;
    entry->next = g_pUITextures;
    g_pUITextures = entry;
    return texture;
}

/* --- texts */
/* 0C9C20: UI_LocalizeString */
WString *UI_LocalizeString(WString *result, const CString *text)
{
    const wchar16 *wide = UI_Localize(CString_Text(text));
    WString_Init(result);
    WString_Assign(result, wide, wcslen(wide));
    return result;
}

/* 0C9C70: WString_ToString - an empty string if it is too long */
CString *WString_ToString(CString *result, const WString *text)
{
    char narrow[1024];
    unsigned i;
    CString_Init(result);
    if (text->size >= 1023) {
        StdString_Assign(result, "", 0);
        return result;
    }
    for (i = 0; i <= text->size; i++) narrow[i] = WString_Text(text)[i];
    StdString_Assign(result, narrow, strlen_(narrow));
    return result;
}

/* 0C9E60: UI_FatalError */
void UI_FatalError(const char *format, ...)
{
    char text[2048], message[2052];
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    vsnprintf(text, sizeof text, format, arguments);
    __builtin_va_end(arguments);
    sprintf(message, "=== XBOX USER INTERFACE ERROR ===\n%s\n", text);
    Sys_Error("%s", message);
}

/* 0C9EE0: UI_ParseError */
void UI_ParseError(const char *format, ...)
{
    char text[2048], message[2052];
    __builtin_va_list arguments;
    __builtin_va_start(arguments, format);
    vsnprintf(text, sizeof text, format, arguments);
    __builtin_va_end(arguments);
    sprintf(message, "=== XBOX USER INTERFACE PARSE ERROR ===\n%s\n\nParse error on line %d, near:\n\n%30.30s\n", text, g_iUIParseLine, g_pszUIParse);
    UI_BREAK(message);                          /* the message is only for the debugger */
}

/* 0C9F50: stristr_ - strstr without case */
char *stristr_(const char *string, const char *find)
{
    int first = tolower(*(const signed char *)find), length = strlen_(find);
    while (string && *string) {
        while (*string && tolower(*(const signed char *)string) != first) string++;
        if (!*string) break;
        if (!strnicmp(string, find, length)) return (char *)string;
        string++;
    }
    return NULL;
}

/* --- delayed commands: one is carried out in each frame */
typedef struct UIDelayedCommand_s { char *command; struct UIDelayedCommand_s *next; } UIDelayedCommand;
GLOBAL(UIDelayedCommand *, g_pUIDelayedCommands);       /* 5523E4 */

/* 0C9E00: UIDelayedCommand_Construct */
UIDelayedCommand *UIDelayedCommand_Construct(UIDelayedCommand *self, const char *command)
{
    self->command = UI_CopyString(command);
    self->next = NULL;
    return self;
}

/* 0CD6F0: UI_DelayCommand */
void UI_DelayCommand(const char *command)
{
    UIDelayedCommand **end = &g_pUIDelayedCommands, *entry;
    while (*end) end = &(*end)->next;
    entry = malloc(sizeof *entry);
    *end = entry ? UIDelayedCommand_Construct(entry, command) : NULL;
}

/* 0CD760: UI_RunDelayedCommand */
void UI_RunDelayedCommand(void)
{
    char text[1024];
    UIDelayedCommand *entry = g_pUIDelayedCommands;
    if (!entry) return;
    g_pUIDelayedCommands = entry->next;
    sprintf(text, "xbui %s\n", entry->command);
    Cbuf_AddText(text);
    free(entry->command);
    free(entry);
}

/* --- open and close */
/* 0C9FC0: UI_PauseGame - true: it was changed (only in a local game) */
int UI_PauseGame(byte pause)
{
    enum { ALL_SOUNDS = 0xFF };
    if (g_74A27C || !UI_IsLocalGame()) return FALSE;
    if (pause) {
        if (g_bUIPausedGame) return FALSE;
        if (!g_GamePaused) Cbuf_AddText("pause\n");
        g_pForceFeedback->paused = TRUE;
        g_bUIPausedGame = TRUE;
        ForceFeedbackPlayer_StopAll(g_pForceFeedback->player);
        SoundSystem_Pause(g_SoundSystem, ALL_SOUNDS);
    } else {
        if (!g_bUIPausedGame) return FALSE;
        if (g_GamePaused) Cbuf_AddText("pause\n");
        g_bUIPausedGame = FALSE;
        g_pForceFeedback->paused = FALSE;
        SoundSystem_Resume(g_SoundSystem, ALL_SOUNDS);
    }
    return TRUE;
}

/* only the buy menu and the spectator's menu leave the player in control */
static void UI_UpdateBlocksGame(void)
{
    g_bUIBlocksGame = g_pActiveScreen && !UIDialog_IsType(g_pActiveScreen, "buymenu") && !UIDialog_IsType(g_pActiveScreen, "spectator");
}
static void UIDialog_ResetParts(UIDialog *self)
{
    if (self->editBox) UIDialog_ResetEditBox(self);
    if (self->keyboard) UIDialog_ResetKeyboard(self);
    if (self->profileList) UIDialog_ResetProfileList(self);
}

/* 0CA0B0: UI_CloseAll */
void UI_CloseAll(void)
{
    if (g_pPreviousScreen) {
        UI_FreeScreenResources(g_pPreviousScreen->name);
        if (g_pPreviousScreen) UITable_ResetSelection(g_pPreviousScreen->table);
    }
    g_pPreviousScreen = g_pActiveScreen;
    if (g_pActiveScreen) UITable_ResetSelection(g_pActiveScreen->table);
    g_UIPie.active = FALSE;
    g_UIPie.mayPick = g_UIPie.mayPickNone = FALSE;
    g_iUIPickedPiece = -1;
    g_pActiveScreen = NULL;
    UI_PauseGame(FALSE);
    UI_CheckTutorial();
    g_bUIBlocksGame = FALSE;
}

/* 0CA150: UI_LeaveMenus */
void UI_LeaveMenus(void)
{
    vec3_t angles;
    S_Play2D("menu/buy_exit.wav", 0);
    cl_pfnGetViewAngles(angles);
    g_flAimYaw = angles[1];
    g_flAimPitch = angles[0];
}

/* 0CA190: UI_PushScreen - on top, but below screens that are more important */
void UI_PushScreen(UIDialog *screen)
{
    UIDialog *other;
    for (other = g_pActiveScreen; other; other = other->below) if (other == screen) return;
    other = g_pActiveScreen;
    if (other && other->modal && screen->modal < other->modal) {
        while (other->below && screen->modal < other->below->modal) other = other->below;
        screen->below = other->below;
        other->below = screen;
        return;
    }
    screen->below = g_pActiveScreen;
    g_pActiveScreen = screen;
    UIDialog_ResetParts(screen);
    UI_UpdateBlocksGame();
}

/* 0CA2A0: UI_SwapScreen - in place of the topmost screen that is not a message */
void UI_SwapScreen(UIDialog *screen)
{
    enum { MODAL_MESSAGE = 100 };
    UIDialog *other, *above = NULL;
    if (!g_pActiveScreen) {
        UI_FatalError("Couldn't swap top menu in stack: stack was empty! (no menu open)\n");
        return;
    }
    for (other = g_pActiveScreen; other; other = other->below)
        if (other == screen) {
            UI_FatalError("Tried to swap-open pie \"%s\"; that menu is already open on the stack!\n", screen->name);
            return;
        }
    for (other = g_pActiveScreen; other->modal >= MODAL_MESSAGE; other = other->below) above = other;
    screen->below = other->below;
    other->below = NULL;
    if (above) above->below = screen;
    else g_pActiveScreen = screen;
    UIDialog_ResetParts(screen);
    UI_UpdateBlocksGame();
}

/* 0CA3D0: UI_CheckTutorial - in the training mission the buy menu opens again until everything was bought */
void UI_CheckTutorial(void)
{
    const char *next;
    if (!g_pClosedBuyMenu) return;
    if (FStrEq(g_pClosedBuyMenu->menuType, "buymenu")) g_x55234C = FALSE;
    if (!g_pszLevelName || strncmp(g_pszLevelName + 3, "training", 8) || !FStrEq(g_pClosedBuyMenu->menuType, "buymenu")) return;
    if (!g_bTutorialBoughtPrimary) next = "!impulse 101;xbui open Tutorial_BuyPrimary";
    else if (!g_bTutorialBoughtAmmo) next = "!impulse 101;xbui open Tutorial_BuyAmmo";
    else if (!g_bTutorialBoughtEquipment) next = "!impulse 101;xbui open Tutorial_BuyKevlar";
    else {
        if (g_iTrainingTeam == 1) ClientUI_Command("open Tutorial_T_Objective");
        else if (g_iTrainingTeam == 2) ClientUI_Command("open Tutorial_CT_Objective");
        return;
    }
    if (g_iTrainingTeam == 1) ClientUI_Command("open T_BuyMenuRoot");
    else if (g_iTrainingTeam == 2) ClientUI_Command("open CT_BuyMenuRoot");
    ClientUI_Command(next);
}

/* 0CA550: UI_PopScreen */
UIDialog *UI_PopScreen(void)
{
    UIDialog *screen = g_pActiveScreen;
    if (!screen) {
        UI_FatalError("Couldn't back up / pop menu stack: stack was empty! (no menu open)\n");
        return NULL;
    }
    g_pActiveScreen = screen->below;
    screen->below = NULL;
    g_pClosedBuyMenu = screen;
    UI_UpdateBlocksGame();
    return screen;
}

/* 0CA5E0: UI_PopScreen_ (jumps to UI_PopScreen) */
UIDialog *UI_PopScreen_(void)
{
    return UI_PopScreen();
}

/* 0CA5F0: UI_ScaleToScreen - the menus are made for 640 x 480 and stay in the middle of a bigger picture */
GLOBAL(float, g_flUISize[2]); GLOBAL(float, g_flUIDesignSize[2]);       /* 385400, 385408 */
void UI_ScaleToScreen(float *result, const float *point)
{
    float width = g_flUISize[0] - g_flUIDesignSize[0], height = g_flUISize[1] - g_flUIDesignSize[1];
    result[0] = width * 0.5f + point[0];
    result[1] = height * 0.5f + point[1];
}

/* 0CA670: UI_SetLeftStick - the pad moves the selection as well where there is something to select */
void UI_SetLeftStick(float x, float y)
{
    g_UILeftStick[0] = x;
    g_UILeftStick[1] = y;
    if (!g_pActiveScreen || (!g_pActiveScreen->table && !g_pActiveScreen->keyboard && !g_pActiveScreen->profileList)) return;
    if (g_iUIButtons & 1 << UIBUTTON_DPAD_N) g_UILeftStick[1] = 1.0f;
    else if (g_iUIButtons & 1 << UIBUTTON_DPAD_S) g_UILeftStick[1] = -1.0f;
    else if (g_iUIButtons & 1 << UIBUTTON_DPAD_W) g_UILeftStick[0] = -1.0f;
    else if (g_iUIButtons & 1 << UIBUTTON_DPAD_E) g_UILeftStick[0] = 1.0f;
}

/* 0CA6F0: ClientUI_Command - "xbui command"; with an exclamation mark any command of the console */
void ClientUI_Command(const char *command)
{
    char text[1028];
    if (!command) return;
    if (*command == '!') sprintf(text, "%s\n", command + 1);
    else sprintf(text, "xbui %s\n", command);
    Cbuf_AddText(text);
}

/* 0CA770: UI_ScreenOpened */
void UI_ScreenOpened(void)
{
    UITable *table;
    if (!g_pActiveScreen) return;
    g_UIPie.mayPick = g_UIPie.mayPickNone = FALSE;
    if (g_bUIOpenSound) S_Play2D(g_pActiveScreen->enterSound, 0);
    table = g_pActiveScreen->table;
    if (table) {
        if (table->selection > UITable_RowCount(table) - 1) table->selection = UITable_RowCount(table) - 1;
        if (table->selection < 0) table->selection = 0;
    }
    if (g_pActiveScreen->onEntry) ClientUI_Command(g_pActiveScreen->onEntry);
    if (g_pActiveScreen->commandSimulate1) ClientUI_Command(g_pActiveScreen->commandSimulate1);
    if (g_pActiveScreen->commandSimulate2) ClientUI_Command(g_pActiveScreen->commandSimulate2);
}

/* 0CA830: UI_OpenBuyMenu - or closes it */
GLOBAL(byte, g_x55234D);                        /* 55234D: never read */
GLOBAL(byte, s_bBuyTutorialShown);              /* 5BD9A0 */
void UI_OpenBuyMenu(void)
{
    if (UI_IsDialogOpen("spectator") || !g_bInBuyZone) return;
    if (g_pActiveScreen && UIDialog_IsType(g_pActiveScreen, "buymenu")) {
        S_Play2D("menu/buy_previous.wav", 0);
        UI_CloseAll();
        return;
    }
    g_x55234C = FALSE;
    g_x55234D = TRUE;
    if (g_iTrainingTeam == 1) ClientUI_Command("open T_BuyMenuRoot");
    else if (g_iTrainingTeam == 2) ClientUI_Command("open CT_BuyMenuRoot");
    else return;
    if (!s_bBuyTutorialShown && !strncmp(g_pszLevelName + 3, "training", 8)) {
        ClientUI_Command("!xbui open Tutorial_Buymenu");
        s_bBuyTutorialShown = TRUE;
    }
}

/* 0CA8F0: UI_ShowMainMenu - the menu of the Start button; depends on the kind of game */
GLOBAL(byte, g_bDedicatedSession);              /* 554344 */
GLOBAL(byte, g_554345[2]);                      /* 554345: this console plays on a dedicated one; 554346: may vote for a map */
GLOBAL(cvar_t, cv_bot_quota); GLOBAL(cvar_t, cv_bot_quota_match);
GLOBAL(int, g_x37CA8C);                         /* 37CA8C: milliseconds until the match can be restarted (again) */
void UI_ShowMainMenu(void)
{
    const LaunchData *start = g_fOnlineGame || g_fLinkGame ? NULL : (const LaunchData *)&g_iGameMode;     /* 5259E0: how the program was started */
    const char *open, *name;
    UITable *table;
    int checkVoting = FALSE, i;
    switch (start ? start->mode : GAMETYPE_SINGLEPLAYER) {
    case GAMETYPE_TRAINING: open = "open InGame_RootTutorial"; break;
    case GAMETYPE_SINGLEPLAYER: open = "open InGame_RootSinglePlayer"; break;
    case GAMETYPE_SYSTEMLINK:
        checkVoting = start->isClient || !(mp_dedicated_server.value > 0);
        if (start->isClient) open = g_bDedicatedSession && g_554345[0] ? "open InGame_RootDedicatedClient" : "open InGame_RootClient";
        else open = mp_dedicated_server.value > 0 ? "open InGame_RootDedicatedHost" : "open InGame_RootHost";
        break;
    case GAMETYPE_LIVE:
        checkVoting = start->isClient || !(mp_dedicated_server.value > 0);
        if (start->isClient) open = g_bDedicatedSession && g_554345[0] ? "open InGame_RootDedicatedLiveClient" : "open InGame_RootLiveClient";
        else open = mp_dedicated_server.value > 0 ? "open InGame_RootDedicatedLiveHost" : "open InGame_RootLiveHost";
        break;
    default: return;
    }
    ClientUI_Command(open);
    name = open + 5;
    table = UI_FindDialog(name)->table;
    if (checkVoting) {
        UIRow *bots = &table->rows.begin[2];
        bots->flags &= ~UIROW_DISABLED;
        if (cv_bot_quota.value > 0 || cv_bot_quota_match.value > 0 || g_554345[1]) table->rows.begin[2].flags |= UIROW_DISABLED;
    }
    if (!table) return;
    for (i = 0; i < UITable_RowCount(table); i++)
        if (!lstrcmpiA("open InGame_ConfirmRestartMatch", table->rows.begin[i].command)) {
            table->rows.begin[i].flags &= ~UIROW_DISABLED;
            if (g_x37CA8C) table->rows.begin[i].flags |= UIROW_DISABLED;
            return;
        }
}

/* 0CAB40: UI_OpenTeamMenu */
void UI_OpenTeamMenu(void)
{
    if (mp_dedicated_server.value != 0) {
        ClientUI_Command("open Scoreboard");
        UI_FindDialog("Scoreboard")->modal = 0;
    } else ClientUI_Command(UI_IsLocalGame() ? "open TeamSelect_RootSinglePlayer" : "open TeamSelect_Root");
}

/* 0CABB0: UI_CommandOfPiece - the picked piece was chosen */
void UI_CommandOfPiece(void)
{
    UIDialog *screen = g_pActiveScreen;
    const UIPiece *piece = screen->pieces[g_iUIPickedPiece];
    if (piece && UIPiece_IsGreyedOut(piece)) {
        int isHeld = g_iUIOldButtons & 1 << UIBUTTON_START || g_iUIOldButtons & 1 << UIBUTTON_A;
        if (g_pActiveScreen && g_pActiveScreen->buyFailureSound && !isHeld) S_Play2D(g_pActiveScreen->buyFailureSound, 0);
        return;
    }
    g_UIPie.mayPick = g_UIPie.mayPickNone = FALSE;
    S_Play2D(screen->selectSound, 0);
    ClientUI_Command(piece && piece->commandSelect ? piece->commandSelect : screen->commandSelect);
}

/* 0CAC40: UI_CommandOfNoPiece - the button was pressed while the stick was in the middle */
void UI_CommandOfNoPiece(void)
{
    if (!g_pActiveScreen || !g_pActiveScreen->commandSelect || g_pActiveScreen->keyboard) return;
    g_UIPie.mayPick = g_UIPie.mayPickNone = FALSE;
    S_Play2D(g_pActiveScreen->selectSound, 0);
    ClientUI_Command(g_pActiveScreen->commandSelect);
}

/* 0CAC90: UI_HighlightPiece */
void UI_HighlightPiece(void)
{
    const UIPiece *piece = g_pActiveScreen->pieces[g_iUIPickedPiece];
    if (piece->commandHighlight || piece->commandSelect) S_Play2D(g_pActiveScreen->highlightSound, 0);
    ClientUI_Command(piece->commandHighlight);
}

/* 0CACD0: UI_CloseScreen - the button: a name of the screen, "" for the topmost one */
void UI_CloseScreen(const char *name)
{
    UIDialog *screen, *above;
    if (!g_pActiveScreen) return;
    if (g_pActiveScreen->menuType && UIDialog_IsType(g_pActiveScreen, "teamselectroot")) {
        if (!g_bHasSuit) return;                /* no team yet: the player has to choose */
        ClientUI_Command("!slot10\n");
    }
    if (g_pActiveScreen) {
        if (FStrEq(g_pActiveScreen->name, "SuperLauncher_Root") || FStrEq(g_pActiveScreen->name, "SuperLauncher_MainScreen")) return;
        if (FStrEq(g_pActiveScreen->name, "Scoreboard") && mp_dedicated_server.value > 0) return;
        if (!strncmp(g_pActiveScreen->name, "InGame_Root", 11)) UI_PauseGame(FALSE);
        if (FStrEq(g_pActiveScreen->menuType, "tutorial")) UI_PauseGame(FALSE);
    }
    screen = NULL;
    if (*name) {
        if (!stricmp(g_pActiveScreen->name, name)) {
            screen = g_pActiveScreen;
            g_pActiveScreen = screen->below;
            screen->below = NULL;
            g_pClosedBuyMenu = screen;
        } else for (above = g_pActiveScreen; above->below; above = above->below)
            if (!stricmp(above->below->name, name)) {
                screen = above->below;
                above->below = screen->below;   /* sic: "below" of the closed screen stays */
                g_pClosedBuyMenu = screen;
                break;
            }
    }
    if (!screen) screen = UI_PopScreen();
    if (g_pPreviousScreen != g_pActiveScreen) {
        if (g_pPreviousScreen) UI_FreeScreenResources(g_pPreviousScreen->name);
        if (g_pActiveScreen) UI_LoadScreenResources(g_pActiveScreen->name);
    }
    g_pPreviousScreen = screen;
    if (!screen) return;
    if (!g_bLauncherUI) S_Play2D("menu/buy_previous.wav", 0);
    if (screen->table) UITable_RunCommands(screen->table);
    if (!g_pActiveScreen) UI_CloseAll();
    UITable_ResetSelection(screen->table);
    if (!g_pActiveScreen) {
        UI_LeaveMenus();
        return;
    }
    UI_FetchPlayerData();
    UI_ScreenOpened();
    if (FStrEq(g_pActiveScreen->menuType, "tutorial")) UI_PauseGame(TRUE);
}

/* --- buttons */
/* 0CAF60: UI_BuyPrimaryAmmo */
void UI_BuyPrimaryAmmo(void)
{
    if (!g_pActiveScreen || !g_pActiveScreen->menuType || !UIDialog_IsType(g_pActiveScreen, "buymenu")) return;
    Cbuf_AddText("buyammo1\n");
    g_bTutorialBoughtAmmo = TRUE;
}

/* 0CAFA0: UI_BuySecondaryAmmo */
void UI_BuySecondaryAmmo(void)
{
    if (!g_pActiveScreen || !g_pActiveScreen->menuType || !UIDialog_IsType(g_pActiveScreen, "buymenu")) return;
    Cbuf_AddText("buyammo2\n");
    g_bTutorialBoughtAmmo = TRUE;
}

/* 0CAFE0: UI_GetButtonLetter */
char UI_GetButtonLetter(int button)
{
    switch (button) {
    case 1 << UIBUTTON_A: return 'A';
    case 1 << UIBUTTON_B: return 'B';
    case 1 << UIBUTTON_X: return 'X';
    case 1 << UIBUTTON_Y: return 'Y';
    case 1 << UIBUTTON_BLACK: return 'k';
    case 1 << UIBUTTON_WHITE: return 'w';
    case 1 << UIBUTTON_LT: return 'L';
    case 1 << UIBUTTON_RT: return 'R';
    case 1 << UIBUTTON_DPAD_N: return 'N';
    case 1 << UIBUTTON_DPAD_S: return 'S';
    case 1 << UIBUTTON_DPAD_W: return 'W';
    case 1 << UIBUTTON_DPAD_E: return 'E';
    case 1 << UIBUTTON_START: return 's';
    case 1 << UIBUTTON_BACK: return 'b';
    default: return '?';
    }
}

/* 0CB0C0: UI_PassCodeEntered (the text was printed in the debug build) */
void UI_PassCodeEntered(void)
{
    char text[1024];
    sprintf(text, "Set passcode: %c%c%c%c\n", UI_GetButtonLetter(g_iUIPassCode[0]), UI_GetButtonLetter(g_iUIPassCode[1]),
        UI_GetButtonLetter(g_iUIPassCode[2]), UI_GetButtonLetter(g_iUIPassCode[3]));
}

/* 0CB130: UI_AddPassCodeButton */
void UI_AddPassCodeButton(int button)
{
    if (g_iUIPassCodeLength < 1 || g_iUIPassCodeLength > 4) return;
    g_iUIPassCode[g_iUIPassCodeLength - 1] = button;
    if (++g_iUIPassCodeLength == 5) {
        g_iUIPassCodeLength = 0;
        UI_PassCodeEntered();
    }
}

/* the command of a button, once for each change of the buttons */
static void UI_RunButtonCommand(const char *command)
{
    ClientUI_Command(command);
    g_bUIButtonUpArmed = FALSE;
}
static void UI_PlayBuyFailure(int button)
{
    if (g_pActiveScreen && g_pActiveScreen->buyFailureSound && !(g_iUIOldButtons & 1 << button)) S_Play2D(g_pActiveScreen->buyFailureSound, 0);
}

/* 0CB170: UI_ButtonsDown */
void UI_ButtonsDown(int buttons)
{
    enum { PASSCODE_BUTTONS = 0xFCC };          /* X, Y, triggers, pad */
    int i;
    if (!g_pActiveScreen) return;
    if (g_pActiveScreen->cachedImageCount > 0 && g_pActiveScreen->cachedImages[0] && g_iUIPassCodeLength > 0 && buttons & PASSCODE_BUTTONS)
        UI_AddPassCodeButton(buttons);
    if (!g_pActiveScreen) return;
    if (g_pActiveScreen->menuType && UIDialog_IsType(g_pActiveScreen, "buymenu")) {
        if (buttons & 1 << UIBUTTON_RT) {
            if (UI_CanBuyAmmo(1)) g_bUIPrimaryAmmoDown = TRUE;
            else UI_PlayBuyFailure(UIBUTTON_RT);
            UI_BuyPrimaryAmmo();
        } else if (buttons & 1 << UIBUTTON_LT) {
            if (UI_CanBuyAmmo(2)) g_bUISecondaryAmmoDown = TRUE;
            else UI_PlayBuyFailure(UIBUTTON_LT);
            UI_BuySecondaryAmmo();
        }
    }
    if (!g_pActiveScreen) return;
    for (i = 0; i < UIBUTTONS; i++)
        if (g_pActiveScreen->onButtonDown[i] && g_bUIButtonUpArmed && buttons & 1 << i) UI_RunButtonCommand(g_pActiveScreen->onButtonDown[i]);
    if (((buttons & 1 << UIBUTTON_B && !g_pActiveScreen->onButtonDown[UIBUTTON_B]) || (buttons & 1 << UIBUTTON_BACK && !g_pActiveScreen->onButtonDown[UIBUTTON_BACK]))
        && g_bUIButtonUpArmed) UI_RunButtonCommand("back");
}

/* 0CB540: UI_ButtonsUp */
void UI_ButtonsUp(int buttons)
{
    int i;
    if (!g_pActiveScreen) return;
    if (buttons & 1 << UIBUTTON_RT) g_bUIPrimaryAmmoDown = FALSE;
    else if (buttons & 1 << UIBUTTON_LT) g_bUISecondaryAmmoDown = FALSE;
    for (i = 0; i < UIBUTTONS; i++)
        if (g_pActiveScreen->onButtonUp[i] && g_bUIButtonUpArmed && buttons & 1 << i) UI_RunButtonCommand(g_pActiveScreen->onButtonUp[i]);
}

/* 0CB810: UI_OpenGameMenu - the game DLL's ShowMenu; only the choice of the team is left */
typedef struct { int menu; const char *name; } UIMenuName;
GLOBAL(const UIMenuName, g_UIMenuNames[]);      /* 37A820: "MENU_DEFAULT" ..., for a message that is gone */
int UI_OpenGameMenu(int iMenu)
{
    const UIMenuName *entry;
    enum { MENU_TEAM = 2 };
    for (entry = g_UIMenuNames; entry->name && entry->menu != iMenu; entry++) ;
    if (iMenu == MENU_TEAM) UI_OpenTeamMenu();
    return TRUE;
}
