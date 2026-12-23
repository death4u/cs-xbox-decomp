/* vgui_viewport_c2.c - gViewPort, the panel that holds all windows of the client DLL, and the messages for it (hlsdk
 * cl_dll/vgui_TeamFortressViewport.cpp; most windows are screens of the Xbox menus here) */
#include "vgui_viewport_c2.h"
#include "../ui/xboxui_parse_c2.h"
#include "../ui/ui_c2.h"
GLOBAL(CVoiceStatus, g_ClientVoiceMgr);
GLOBAL(team_info_t, g_TeamInfo[]);
GLOBAL(hostage_info_t, g_HostageInfo[5]);
GLOBAL(int, cl_intermission);                /* 74A27C */
GLOBAL(int, g_fOnlineGame); GLOBAL(int, g_fLinkGame); GLOBAL(int, g_iGameMode);
GLOBAL(int, g_IsSpectator[]);                /* 548750: by client number */
GLOBAL(char, g_szPrelocalisedMenuString[512]);       /* 549148: menu.cpp */
GLOBAL(char, g_szMenuString[512]);           /* 549350 */
GLOBAL(char, g_szDuckText[128]);             /* 5BDC00 */
GLOBAL(client_textmessage_t, g_DuckMessage); /* 5BDBD0 */
void ScorePanel_Initialize(ScorePanel *self); void ScorePanel_Open(ScorePanel *self); void ScorePanel_Update(ScorePanel *self); void ScorePanel_RebuildTeams(ScorePanel *self);
ScorePanel *ScorePanel_Construct(ScorePanel *self, int x, int y, int wide, int tall);
void SpectatorPanel_Initialize(SpectatorPanel *self); void SpectatorPanel_ShowMenu(void *self, int isVisible); void SpectatorPanel_Update(SpectatorPanel *self);
CSchemeManager *CSchemeManager_Construct(CSchemeManager *self, int xRes); int CSchemeManager_getSchemeHandle(CSchemeManager *self, const char *schemeName);
void CHudSpectator_CheckSettings(CHudSpectator *self); void CHudMessage_MessageAdd(void *self, client_textmessage_t *msg);
int UTIL_ReplaceKeyBindings(const char *pszText, char **ppszResult); void HUD_FileBase(const char *in, char *out); const float *GetClientColor(int clientIndex);
UIDialog *UI_FindDialog(const char *name); int UI_IsDialogActive(const char *name); int UI_OpenGameMenu(int iMenu); void ClientUI_Command(const char *command);
const wchar16 *UI_Localize(const char *text); WString *WString_AssignText(WString *self, const wchar16 *text);
int swprintf(wchar16 *, const wchar16 *, ...); wchar16 *wcscpy(wchar16 *, const wchar16 *); int _snprintf(char *, unsigned, const char *, ...);
char *strchr(const char *, int); char *strncat(char *, const char *, unsigned);
void CounterStrikeViewport_HideScoreBoard(CounterStrikeViewport *self); void *memmove(void *, const void *, unsigned);
void VGui_ViewportPaintBackground(int extents[4]);

/* the fonts and colours of a scheme; the first one for a wrong number */
static inline const CScheme *getSafeScheme(const CSchemeManager *schemes, int handle)
{
    return handle < schemes->m_iNumSchemes ? &schemes->m_pSchemeList[handle] : schemes->m_pSchemeList;
}

static inline void AppendText(char *text, const char *more) { strcpy(text + strlen_(text), more); }

static inline void StopSquelchMode(void)
{
    g_ClientVoiceMgr.m_bInSquelchMode = FALSE;
    V_IVoiceStatusHelper_UpdateCursorState(g_ClientVoiceMgr.m_pHelper);
}

/* TeamFortressViewport::SetCurrentMenu: always that of gViewPort */
static inline void SetCurrentMenu(CMenuPanel *pMenu)
{
    gViewPort->m_pCurrentMenu = pMenu;
    if (pMenu && !gEngfuncs.pDemoAPI->IsPlayingback()) V_CMenuPanel_Open(gViewPort->m_pCurrentMenu);     /* don't open menus in demo playback */
}

/* 1B03B0: CounterStrikeViewport_Construct */
CounterStrikeViewport *CounterStrikeViewport_Construct(CounterStrikeViewport *self, int x, int y, int wide, int tall)
{
    CSchemeManager *schemes = &self->m_SchemeManager;
    const CScheme *scheme;
    Scheme *pScheme;
    CCommandMenu *menu;
    void **signal;
    float flLabelSize;
    int handle, i, width;
    Panel_Construct(self, x, y, wide, tall);
    self->vtbl = CounterStrikeViewport_vtbl;
    CSchemeManager_Construct(schemes, wide);
    gViewPort = self;
    self->m_iInitialized = FALSE;
    self->m_pTeamMenu = NULL;
    self->m_pClassMenu = NULL;
    self->m_pScoreBoard = NULL;
    self->m_pSpectatorPanel = NULL;
    self->m_pCurrentMenu = NULL;
    self->m_pCurrentCommandMenu = NULL;
    for (i = 0; i < 8; i++) self->m_pBuyMenus[i] = NULL;
    CVAR_CREATE("hud_classautokill", "1", FCVAR_ARCHIVE);        /* controls whether or not to suicide immediately on TF class switch */
    CounterStrikeViewport_Initialize(self);
    signal = malloc(8);
    if (signal) signal[0] = CViewPortInputHandler_vtbl;
    Panel_addInputSignal((Panel *)self, (InputSignal *)signal);

    pScheme = V_App_getScheme(App_instance);         /* set up the colours and fonts of the scheme from the file */
    handle = CSchemeManager_getSchemeHandle(schemes, "Primary Button Text");
    scheme = getSafeScheme(schemes, handle);
    V_Scheme_setFont(pScheme, sf_primary1, scheme->font);
    V_Scheme_setColor(pScheme, sc_primary1, scheme->fgColor[0], scheme->fgColor[1], scheme->fgColor[2], scheme->fgColor[3]);     /* sc_primary1 is non-transparent orange */
    V_Scheme_setColor(pScheme, sc_primary3, scheme->bgColor[0], scheme->bgColor[1], scheme->bgColor[2], scheme->bgColor[3]);
    V_Scheme_setColor(pScheme, sc_secondary2, scheme->armedFgColor[0], scheme->armedFgColor[1], scheme->armedFgColor[2], scheme->armedFgColor[3]);
    V_Scheme_setColor(pScheme, sc_primary2, scheme->armedBgColor[0], scheme->armedBgColor[1], scheme->armedBgColor[2], scheme->armedBgColor[3]);
    V_Scheme_setColor(pScheme, sc_secondary1, 178, 118, 0, 0);       /* the border color */
    scheme = getSafeScheme(schemes, CSchemeManager_getSchemeHandle(schemes, "Scoreboard Text"));
    V_Scheme_setFont(pScheme, sf_primary2, scheme->font);
    scheme = getSafeScheme(schemes, CSchemeManager_getSchemeHandle(schemes, "CommandMenu Text"));
    V_Scheme_setFont(pScheme, sf_primary3, scheme->font);
    V_App_setScheme(App_instance, pScheme);

    CounterStrikeViewport_CreateSpectatorMenu(self);
    CounterStrikeViewport_CreateScoreBoard(self);
    self->m_iNumMenus = 0;
    self->m_iUser3 = self->m_iUser2 = self->m_iUser1 = 0;
    self->m_iCurrentTeamNumber = 0;
    self->m_StandardMenu = CounterStrikeViewport_CreateCommandMenu(self, "commandmenu.txt", 0, BUTTON_SIZE_Y * 4, FALSE, CMENU_SIZE_X, BUTTON_SIZE_Y, 0);
    self->m_SpectatorOptionsMenu = CounterStrikeViewport_CreateCommandMenu(self, "spectatormenu.txt", 1, 64 /* PANEL_HEIGHT */, TRUE, CMENU_SIZE_X, BUTTON_SIZE_Y / 2, 0);
    width = XRES(200);
    self->m_SpectatorCameraMenu = CounterStrikeViewport_CreateCommandMenu(self, "spectcammenu.txt", 1, 64, TRUE, width, BUTTON_SIZE_Y / 2, 529 - width);

    self->m_PlayerMenu = self->m_iNumMenus;          /* the list of the players to watch: filled by UpdatePlayerMenu */
    self->m_iNumMenus++;
    flLabelSize = 529 - XRES(39) - XRES(164) - XRES(200);
    menu = malloc(sizeof(CCommandMenu));
    if (menu) CCommandMenu_Construct(menu, NULL, 1, XRES(157), 64, (int)flLabelSize, 300);
    self->m_pCommandMenus[self->m_PlayerMenu] = menu;
    V_Panel_setParent(self->m_pCommandMenus[self->m_PlayerMenu], self);
    V_Panel_setVisible(self->m_pCommandMenus[self->m_PlayerMenu], FALSE);
    self->m_pCommandMenus[self->m_PlayerMenu]->m_flButtonSizeY = BUTTON_SIZE_Y / 2;
    self->m_pCommandMenus[self->m_PlayerMenu]->m_iSpectCmdMenu = 1;
    CounterStrikeViewport_UpdatePlayerMenu(self, self->m_PlayerMenu);
    return self;
}

static inline void InitializeMenu(CMenuPanel *menu) { if (menu) V_CMenuPanel_Initialize(menu); }

/* 1B09A0: CounterStrikeViewport_Initialize - called everytime a new level is started; viewport clears out it's data */
void CounterStrikeViewport_Initialize(CounterStrikeViewport *self)
{
    App *app;
    int i;
    InitializeMenu(self->m_pTeamMenu);       /* force each menu to initialize */
    InitializeMenu(self->m_pClassMenu);
    InitializeMenu(self->m_pBuyMenus[6]);
    for (i = 0; i < 6; i++) InitializeMenu(self->m_pBuyMenus[i]);
    InitializeMenu(self->m_pBuyMenus[7]);
    if (self->m_pScoreBoard) {
        ScorePanel_Initialize(self->m_pScoreBoard);
        CounterStrikeViewport_HideScoreBoard(self);
    }
    if (self->m_pSpectatorPanel) V_Panel_setVisible(self->m_pSpectatorPanel, FALSE);        /* spectator menu doesn't need initializing */
    CounterStrikeViewport_HideVGUIMenu(self);        /* make sure all menus are hidden */
    CounterStrikeViewport_HideCommandMenu(self);
    self->m_iGotAllMOTD = TRUE;              /* clear out some data */
    self->m_iRandomPC = FALSE;
    self->m_flScoreBoardLastUpdated = 0;
    self->m_flSpectatorPanelLastUpdated = 0;
    self->m_sMapName[0] = 0;                 /* reset player info */
    self->m_szServerName[0] = 0;
    for (i = 0; i < 5; i++) {
        self->m_iValidClasses[i] = 0;
        self->m_sTeamNames[i][0] = 0;
    }
    g_iPlayerClass = 0;
    g_iTeamNumber = 0;
    app = App_instance;
    V_App_setCursorOveride(app, V_Scheme_getCursor(V_App_getScheme(app), scu_none));
}

/* 1B3930: CounterStrikeViewport_ShowCommandMenu */
void CounterStrikeViewport_ShowCommandMenu(CounterStrikeViewport *self, int menuIndex)
{
    int i;
    if (!self->m_iInitialized) return;
    if (self->m_pCurrentMenu) return;        /* don't open menus while another one is up */
    if (self->m_pCurrentCommandMenu == self->m_pCommandMenus[menuIndex]) {
        CounterStrikeViewport_HideCommandMenu(self);
        return;
    }
    if (gHUD.m_iIntermission) return;        /* not visible while in intermission */
    CounterStrikeViewport_UpdateCommandMenu(self, menuIndex);        /* recalculate visible menus */
    CounterStrikeViewport_HideVGUIMenu(self);
    CounterStrikeViewport_SetCurrentCommandMenu(self, self->m_pCommandMenus[menuIndex]);
    self->m_flMenuOpenTime = gHUD.m_flTime;
    for (i = 2; i < gEngfuncs.Cmd_Argc(); i++) {     /* get command menu parameters */
        const char *param = gEngfuncs.Cmd_Argv(i - 1);
        if (param && CCommandMenu_KeyInput(self->m_pCurrentCommandMenu, param[0])) CounterStrikeViewport_HideCommandMenu(self);
    }
}

/* 1B39F0: CounterStrikeViewport_HideCommandMenu */
void CounterStrikeViewport_HideCommandMenu(CounterStrikeViewport *self)
{
    int i;
    if (!self->m_iInitialized) return;
    if (self->m_pCommandMenus[self->m_StandardMenu]) CCommandMenu_ClearButtonsOfArmedState(self->m_pCommandMenus[self->m_StandardMenu]);
    if (self->m_pCommandMenus[self->m_SpectatorOptionsMenu]) CCommandMenu_ClearButtonsOfArmedState(self->m_pCommandMenus[self->m_SpectatorOptionsMenu]);
    if (self->m_pCommandMenus[self->m_SpectatorCameraMenu]) CCommandMenu_ClearButtonsOfArmedState(self->m_pCommandMenus[self->m_SpectatorCameraMenu]);
    if (self->m_pCommandMenus[self->m_PlayerMenu]) CCommandMenu_ClearButtonsOfArmedState(self->m_pCommandMenus[self->m_PlayerMenu]);
    self->m_flMenuOpenTime = 0;
    for (i = 0; i < self->m_iNumMenus; i++) V_Panel_setVisible(self->m_pCommandMenus[i], FALSE);
    self->m_pCurrentCommandMenu = NULL;
}

/* 1B3AA0: ShowFinalScoreBoard - at the end of a match */
void ShowFinalScoreBoard(void)
{
    if (!gViewPort) return;
    if (gViewPort->m_pScoreBoard && gEngfuncs.GetMaxClients() > 1) ScorePanel_Open(gViewPort->m_pScoreBoard);
    cl_intermission = 1;
}

/* 1B3AE0: CounterStrikeViewport_ShowScoreBoard - no scoreboard in single-player */
void CounterStrikeViewport_ShowScoreBoard(CounterStrikeViewport *self)
{
    if (self->m_pScoreBoard && gEngfuncs.GetMaxClients() > 1) ScorePanel_Open(self->m_pScoreBoard);
}

/* 1B3B10: CounterStrikeViewport_HideScoreBoard */
void CounterStrikeViewport_HideScoreBoard(CounterStrikeViewport *self)
{
    if (gHUD.m_iIntermission || !self->m_pScoreBoard) return;        /* prevent removal of scoreboard during intermission */
    V_Panel_setVisible(self->m_pScoreBoard, FALSE);
    StopSquelchMode();
}

/* 1B3B40: CounterStrikeViewport_SetCurrentCommandMenu - set the submenu of the command menu */
void CounterStrikeViewport_SetCurrentCommandMenu(CounterStrikeViewport *self, CCommandMenu *pNewMenu)
{
    int i;
    for (i = 0; i < self->m_iNumMenus; i++) V_Panel_setVisible(self->m_pCommandMenus[i], FALSE);
    self->m_pCurrentCommandMenu = pNewMenu;
    if (pNewMenu) CCommandMenu_MakeVisible(pNewMenu);
}

/* 1B3BA0: CounterStrikeViewport_UpdateCommandMenu */
void CounterStrikeViewport_UpdateCommandMenu(CounterStrikeViewport *self, int menuIndex)
{
    if (menuIndex == self->m_PlayerMenu) {   /* if its the player menu update the player list */
        CCommandMenu *menu = self->m_pCommandMenus[menuIndex];
        V_Panel_removeAllChildren(menu);     /* CCommandMenu::RemoveAllButtons */
        menu->m_iButtons = 0;
        CounterStrikeViewport_UpdatePlayerMenu(self, self->m_PlayerMenu);
    }
    CCommandMenu_RecalculateVisibles(self->m_pCommandMenus[menuIndex], 0, FALSE);
    CCommandMenu_RecalculatePositions(self->m_pCommandMenus[menuIndex], 0);
}

/* 1B3C00: CounterStrikeViewport_UpdatePlayerMenu - a button for each player that can be watched */
void CounterStrikeViewport_UpdatePlayerMenu(CounterStrikeViewport *self, int menuIndex)
{
    float flLabelSize = 529 - XRES(39) - XRES(164) - XRES(200);
    int i;
    CounterStrikeViewport_GetAllPlayersInfo(gViewPort);
    for (i = 1; i <= MAX_PLAYERS; i++) {
        cl_entity_t *pEnt = gEngfuncs.GetEntityByIndex(i);
        SpectButton *pButton;
        CMenuHandler_SpectateFollow *signal;
        if (!pEnt || !pEnt->player || !pEnt->curstate.solid || pEnt == gEngfuncs.GetLocalPlayer()) continue;
        if (!g_PlayerInfoList[pEnt->index].name) continue;
        pButton = malloc(sizeof(SpectButton));
        if (pButton)
            SpectButton_Construct(pButton, g_PlayerInfoList[pEnt->index].name, XRES(157), 64 + (i - 1) * CMENU_SIZE_X, (int)flLabelSize, BUTTON_SIZE_Y / 2);
        CommandButton_setBoundKey((CommandButton *)pButton, 255);
        V_Label_setContentAlignment(pButton, a_center);
        CCommandMenu_AddButton(self->m_pCommandMenus[menuIndex], (CommandButton *)pButton);
        pButton->m_pParentMenu = self->m_pCommandMenus[menuIndex];
        V_Label_setFont_Scheme(pButton, sf_primary3);        /* override font in the command menu */
        signal = malloc(sizeof(*signal));
        if (signal) {
            signal->vtbl = CMenuHandler_SpectateFollow_vtbl;
            strncpy(signal->m_szplayer, g_PlayerInfoList[pEnt->index].name, MAX_COMMAND_SIZE);
            signal->m_szplayer[MAX_COMMAND_SIZE - 1] = 0;
        }
        V_Button_addActionSignal(pButton, signal);
        V_Panel_addInputSignal(pButton, new_PopupSubMenuInput(pButton, self->m_pCommandMenus[menuIndex]));   /* create an input signal that'll popup the current menu */
    }
}

/* 1B3F50: CounterStrikeViewport_ShowDuckMessage */
void CounterStrikeViewport_ShowDuckMessage(const char *text)
{
    client_textmessage_t *msg = &g_DuckMessage;
    strncpy(g_szDuckText, text, sizeof(g_szDuckText));
    msg->effect = 2;
    msg->r1 = 255; msg->g1 = 200; msg->b1 = 0; msg->a1 = 200;
    msg->r2 = 0; msg->g2 = 255; msg->b2 = 0; msg->a2 = 200;
    msg->x = -1;
    msg->y = -1;
    msg->fadein = 0.01f;
    msg->fadeout = 0.7f;
    msg->holdtime = 6;
    msg->fxtime = 0.07f;
    msg->pName = "DUCK_MSG";
    msg->pMessage = g_szDuckText;
    CHudMessage_MessageAdd(&gHUD.m_Message, msg);
}

/* the text of a cell of the screen "Spectator" */
static inline WString *CellLabel(const UITable *table, int row, int cell) { return table->rows.begin[row].cells.begin[cell].labels.begin; }

/* 1B4000: CounterStrikeViewport_UpdateSpectatorPanel */
void CounterStrikeViewport_UpdateSpectatorPanel(CounterStrikeViewport *self)
{
    SpectatorPanel *panel = self->m_pSpectatorPanel;
    UIDialog *screen;
    self->m_iUser1 = g_iUser1;
    self->m_iUser2 = g_iUser2;
    self->m_iUser3 = g_iUser3;
    if (!panel) return;
    if (!g_fOnlineGame && !g_fLinkGame && g_iGameMode == 2) return;  /* the tutorial */
    screen = UI_FindDialog("Spectator");
    if (g_iUser1 && gHUD.m_pCvarDraw->value != 0 && !gHUD.m_iIntermission) {  /* check if spectator combinations are still valid */
        char bottomText[128], tempString[128], header[64];
        char title[112];
        wchar16 name[32];
        int player = 0, shown, time, i, r = 143, g = 143, b = 54;
        const char *playerName;
        byte foundT = FALSE, foundCT = FALSE;
        CHudSpectator_CheckSettings(&gHUD.m_Spectator);
        if (!V_Panel_isVisible(panel)) {
            V_Panel_setVisible(panel, TRUE);         /* show spectator panel, but */
            SpectatorPanel_ShowMenu(panel, FALSE);   /* dsiable all menus/buttons */
        }
        if (!UI_IsDialogActive(screen->name)) ClientUI_Command("open spectator");
        sprintf(title, "#Spec_Mode%d", g_iUser1);
        sprintf(bottomText, "#Spec_Mode%d", g_iUser1);
        if (gEngfuncs.IsSpectateOnly()) AppendText(bottomText, "-HLTV");
        /* check if we're locked onto a target, show the player's name; else the one under the crosshair */
        if (g_iUser2 > 0 && g_iUser2 <= gEngfuncs.GetMaxClients() && g_iUser1 != OBS_ROAMING) {
            player = g_iUser2;
        } else {
            shown = gHUD.m_iHealthPlayer;
            if (gHUD.m_flTime < (xreal)g_PlayerExtraInfo[shown].showhealth - 0.5) player = shown;
        }
        if (g_iUser1 == OBS_MAP_FREE && gHUD.m_Spectator.m_pip->value == INSET_OFF) playerName = NULL;
        else playerName = g_PlayerInfoList[player].name;
        name[0] = 0;                                 /* not set in the original: the label shows what was on the stack */
        if (player && playerName) {
            const extra_player_info_t *extra = &g_PlayerExtraInfo[player];
            if (extra->health > 0) {
                const wchar16 *who = UI_Localize(playerName);
                swprintf(name, u"%ls: %ls", UI_LocalizeText(extra->teamnumber == g_iTeamNumber ? "Friend" : "Enemy"), who);
            } else {
                wcscpy(name, u" ");
            }
        }
        WString_AssignText(CellLabel(screen->passiveTable, 0, 0), name);
        WString_AssignText(CellLabel(screen->passiveTable, 1, 0), u" ");
        if (player && g_PlayerExtraInfo[player].health > 0) {
            swprintf(name, u"%ls: %d", UI_LocalizeText("Health"), g_PlayerExtraInfo[player].health);
            WString_AssignText(CellLabel(screen->passiveTable, 1, 0), name);
        }
        /* in first person mode colorize player names */
        if (g_iUser1 == OBS_IN_EYE && player) {
            const float *color = GetClientColor(player);
            r = (int)((xreal)color[0] * 255.0f);
            g = (int)((xreal)color[1] * 255.0f);
            b = (int)((xreal)color[2] * 255.0f);
        }
        V_Panel_setFgColor_RGBA(panel->m_BottomMainLabel, r, g, b, 0);
        V_Panel_setFgColor_RGBA(panel->m_BottomMainButton, r, g, b, 0);
        if (gHUD.m_Spectator.m_autoDirector->value != 0) {    /* add sting auto if we are in auto directed mode (the result is not shown) */
            sprintf(tempString, "#Spec_Auto %s", bottomText);
            strcpy(bottomText, tempString);
        }
        Label_setTextf(panel->m_BottomMainLabel, BufferedLocaliseText(title));
        V_CommandButton_setText_Main(panel->m_BottomMainButton, BufferedLocaliseText(title));
        /* update extra info field */
        if (gEngfuncs.IsSpectateOnly()) {            /* in HLTV mode show number of spectators */
            _snprintf(header, 63, "%s: %d", BufferedLocaliseText("#Spectators"), gHUD.m_Spectator.m_iSpectatorNumber);
        } else if (g_iTeamNumber == 1 || g_iTeamNumber == 2) {
            _snprintf(header, 63, " $ %d", gHUD.m_AccountBalance.m_iAccount);
        } else {                                     /* otherwise show map name */
            HUD_FileBase(gEngfuncs.pfnGetLevelName(), tempString);
            _snprintf(header, 63, "%s: %s", BufferedLocaliseText("#Spec_Map"), tempString);
        }
        header[63] = 0;
        Label_setTextf(panel->m_ExtraInfo, header);
        time = (int)((xreal)gHUD.m_flRoundEnd - gHUD.m_flTime);      /* the round timer */
        if (time < 0) time = 0;
        _snprintf(header, 63, "%d:%02d\n", time / 60, time % 60);
        header[63] = 0;
        WString_AssignText(CellLabel(screen->table, 1, 1), UI_Localize(header));
        Label_setTextf(panel->m_CurrentTime, header);
        for (i = 0; i < 17; i++) {                   /* update team scores */
            if (!stricmp(g_TeamInfo[i].name, "TERRORIST")) {
                _snprintf(header, 63, "%d", g_TeamInfo[i].frags);
                header[63] = 0;
                Label_setTextf(panel->m_TeamScores[0], header);
                foundT = TRUE;
                WString_Set(CellLabel(screen->table, 1, 2), UI_Localize(header));
            } else if (!stricmp(g_TeamInfo[i].name, "CT")) {
                _snprintf(header, 63, "%d", g_TeamInfo[i].frags);
                header[63] = 0;
                Label_setTextf(panel->m_TeamScores[1], header);
                foundCT = TRUE;
                WString_AssignText(CellLabel(screen->table, 1, 0), UI_Localize(header));
            }
            if (foundT == TRUE && foundCT == TRUE) break;
        }
        SpectatorPanel_Update(gViewPort->m_pSpectatorPanel);
    } else if (V_Panel_isVisible(panel)) {
        ClientUI_Command("back spectator");
        V_Panel_setVisible(self->m_pSpectatorPanel, FALSE);
        SpectatorPanel_ShowMenu(self->m_pSpectatorPanel, FALSE);     /* dsiable all menus/buttons */
    }
    self->m_flSpectatorPanelLastUpdated = (xreal)gHUD.m_flTime + 1.0;        /* update every second */
}

/* 1B4730: CounterStrikeViewport_CreateScoreBoard */
void CounterStrikeViewport_CreateScoreBoard(CounterStrikeViewport *self)
{
    ScorePanel *board = malloc(sizeof(ScorePanel));
    self->m_pScoreBoard = board ? ScorePanel_Construct(board, 64, 48, 512, 384) : NULL;
    V_Panel_setParent(self->m_pScoreBoard, self);
    V_Panel_setVisible(self->m_pScoreBoard, FALSE);
}

/* 1B47C0: CounterStrikeViewport_CreateTextWindow - loads the texts, but the Xbox has screens of its own for them: returns NULL */
CMenuPanel *CounterStrikeViewport_CreateTextWindow(CounterStrikeViewport *self, int iTextToShow)
{
    char sz[256], cTitle[32], *ch;
    byte *pfile;
    if (iTextToShow == SHOW_MOTD) {
        if (self->m_szServerName[0]) strncpy(cTitle, self->m_szServerName, sizeof(cTitle));
    } else if (iTextToShow == SHOW_MAPBRIEFING) {    /* get the current mapname, and open it's map briefing text */
        if (self->m_sMapName[0]) {
            strcpy(sz, "maps/");
            AppendText(sz, self->m_sMapName);
            AppendText(sz, ".txt");
        } else {
            const char *level = gEngfuncs.pfnGetLevelName();
            if (!level) return NULL;
            strcpy(sz, level);
            ch = strchr(sz, '.');
            *ch = 0;
            AppendText(sz, ".txt");
            strcpy(self->m_sMapName, level);         /* pull out the map name */
            ch = strchr(self->m_sMapName, '.');
            if (ch) *ch = 0;
            ch = strchr(self->m_sMapName, '/');
            if (ch) memmove(self->m_sMapName, ch + 1, strlen_(ch) + 1);      /* move the string back over the '/' */
        }
        pfile = gEngfuncs.COM_LoadFile(sz, 5, NULL);
        if (!pfile) return NULL;
        strncpy(cTitle, self->m_sMapName, sizeof(cTitle));
        cTitle[31] = 0;
        gEngfuncs.COM_FreeFile(pfile);
    } else if (iTextToShow == SHOW_CLASSDESC) {
        static const char *const help[] = { NULL, "#Help_scout", "#Help_sniper", "#Help_soldier", "#Help_demoman", "#Help_medic", "#Help_hwguy", "#Help_pyro",
            "#Help_spy", "#Help_engineer", NULL, "#Help_civilian" };
        static const char *const title[] = { NULL, "#Title_scout", "#Title_sniper", "#Title_soldier", "#Title_demoman", "#Title_medic", "#Title_hwguy", "#Title_pyro",
            "#Title_spy", "#Title_engineer", NULL, "#Title_civilian" };
        if (g_iPlayerClass < PC_SCOUT || g_iPlayerClass > PC_CIVILIAN || g_iPlayerClass == PC_RANDOM) return NULL;
        BufferedLocaliseText(help[g_iPlayerClass]);
        SetLocalisedText(title[g_iPlayerClass], cTitle, sizeof(cTitle));
        if (g_iPlayerClass == PC_CIVILIAN) sprintf(sz, "classes/long_civilian.txt");
        else sprintf(sz, "classes/long_%s.txt", sTFClassSelection[g_iPlayerClass]);
        gEngfuncs.COM_LoadFile(sz, 5, NULL);         /* never freed */
    } else if (iTextToShow == SHOW_SPECHELP) {
        SetLocalisedText("#Spec_Help_Title", cTitle, sizeof(cTitle));
        SetLocalisedText("#Spec_Help_Text", g_szLocalisedText, 1024);
    }
    return NULL;
}

/* 1B4B40: CounterStrikeViewport_ShowVGUIMenu */
void CounterStrikeViewport_ShowVGUIMenu(CounterStrikeViewport *self, int iMenu)
{
    CMenuPanel *pNewMenu;
    char cTitle[32];
    if (gEngfuncs.pDemoAPI->IsPlayingback()) return;         /* don't open menus in demo playback */
    for (pNewMenu = self->m_pCurrentMenu; pNewMenu; pNewMenu = pNewMenu->m_pNextMenu)
        if (iMenu == pNewMenu->m_iMenuID) return;    /* don't create one if it's already in the list */
    if (UI_OpenGameMenu(iMenu)) return;              /* Xbox: a screen shows it */
    switch (iMenu) {
    case MENU_MAPBRIEFING: pNewMenu = CounterStrikeViewport_CreateTextWindow(self, SHOW_MAPBRIEFING); break;
    case MENU_CLASSHELP: pNewMenu = CounterStrikeViewport_CreateTextWindow(self, SHOW_CLASSDESC); break;
    case MENU_INTRO:
        if (self->m_szServerName[0]) strncpy(cTitle, self->m_szServerName, sizeof(cTitle));
        return;
    case MENU_SPECHELP:
        SetLocalisedText("#Spec_Help_Title", cTitle, sizeof(cTitle));
        SetLocalisedText("#Spec_Help_Text", g_szLocalisedText, 1024);
        return;
    default: return;
    }
    if (!pNewMenu) return;
    CounterStrikeViewport_HideCommandMenu(self);     /* close the command menu if it's open */
    pNewMenu->m_iMenuID = iMenu;
    pNewMenu->m_iIsActive = FALSE;
    V_Panel_setParent(pNewMenu, self);
    if (self->m_pCurrentMenu) {              /* see if another menu is visible, and if so, cache this one for display once the other one's finished */
        CMenuPanel_SetNextMenu(self->m_pCurrentMenu, pNewMenu);
    } else {
        self->m_pCurrentMenu = pNewMenu;
        V_CMenuPanel_Open(pNewMenu);
    }
}

static inline void HideTopMenu(CounterStrikeViewport *self)
{
    if (self->m_pCurrentMenu) {              /* close the top one */
        V_CMenuPanel_Close(self->m_pCurrentMenu);
        SetCurrentMenu(self->m_pCurrentMenu->m_pNextMenu);   /* set it to the next menu */
    }
}

/* 1B4CE0: CounterStrikeViewport_HideVGUIMenu - removes all VGUI menus */
void CounterStrikeViewport_HideVGUIMenu(CounterStrikeViewport *self)
{
    while (self->m_pCurrentMenu) HideTopMenu(self);
}

/* 1B4D40: CounterStrikeViewport_HideTopMenu - remove the top VGUI menu, and bring up the next one */
void CounterStrikeViewport_HideTopMenu(CounterStrikeViewport *self) { HideTopMenu(self); }

/* 1B4D90: CounterStrikeViewport_CreateSpectatorMenu */
void CounterStrikeViewport_CreateSpectatorMenu(CounterStrikeViewport *self)
{
    SpectatorPanel *panel = malloc(sizeof(SpectatorPanel));
    if (panel) {
        Panel_Construct(panel, 16, 12, 576, 432);
        panel->vtbl = SpectatorPanel_vtbl;
    }
    self->m_pSpectatorPanel = panel;
    V_Panel_setParent(self->m_pSpectatorPanel, self);
    V_Panel_setVisible(self->m_pSpectatorPanel, FALSE);
    SpectatorPanel_Initialize(self->m_pSpectatorPanel);
}

/* 1B4E30: CounterStrikeViewport_GetAllPlayersInfo - fill the g_PlayerInfoList structure */
void CounterStrikeViewport_GetAllPlayersInfo(CounterStrikeViewport *self)
{
    int i;
    for (i = 1; i <= MAX_PLAYERS + 1; i++) {
        gEngfuncs.pfnGetPlayerInfo(i, &g_PlayerInfoList[i]);
        if (g_PlayerInfoList[i].thisplayer) self->m_pScoreBoard->m_iPlayerNum = i;   /* !!!HACK: this should be initialized elsewhere... maybe gotten from the engine */
    }
}

/* 1B4E70: CounterStrikeViewport_paintBackground */
void CounterStrikeViewport_paintBackground(CounterStrikeViewport *self)
{
    int extents[4], x, y;
    if (self->m_pScoreBoard) V_App_getCursorPos(V_Panel_getApp(self), &x, &y);
    if (g_iTeamNumber != self->m_iCurrentTeamNumber) {       /* see if the command menu is visible and needs recalculating due to some external change */
        CounterStrikeViewport_UpdateCommandMenu(self, self->m_StandardMenu);
        self->m_iCurrentTeamNumber = g_iTeamNumber;
    }
    if (g_iPlayerClass != self->m_iCurrentPlayerClass) {
        CounterStrikeViewport_UpdateCommandMenu(self, self->m_StandardMenu);
        self->m_iCurrentPlayerClass = g_iPlayerClass;
    }
    /* see if the spectator menu needs to be update */
    if (g_iUser1 != self->m_iUser1 || g_iUser2 != self->m_iUser2 || self->m_flSpectatorPanelLastUpdated < gHUD.m_flTime)
        CounterStrikeViewport_UpdateSpectatorPanel(self);
    /* update the scoreboard, if it's visible */
    if (V_Panel_isVisible(self->m_pScoreBoard) && self->m_flScoreBoardLastUpdated < gHUD.m_flTime) {
        ScorePanel_Update(self->m_pScoreBoard);
        self->m_flScoreBoardLastUpdated = (xreal)gHUD.m_flTime + 0.5;
    }
    V_Panel_getAbsExtents(self, &extents[0], &extents[1], &extents[2], &extents[3]);
    VGui_ViewportPaintBackground(extents);
}

/* 1B4F90: CounterStrikeViewport_SlotInput - direct the input to the current menu */
byte CounterStrikeViewport_SlotInput(CounterStrikeViewport *self, int iSlot)
{
    return self->m_pCurrentMenu ? V_CMenuPanel_SlotInput(self->m_pCurrentMenu, iSlot) : FALSE;
}

/* 1B4FB0: CounterStrikeViewport_KeyInput - direct key input; 0 if the key was used here */
int CounterStrikeViewport_KeyInput(CounterStrikeViewport *self, int down, int keynum, const char *pszCurrentBinding)
{
    if (self->m_pCurrentMenu && !gEngfuncs.Con_IsVisible()) {        /* enter gets out of the text windows, escape of the team and class menus */
        int iMenuID = self->m_pCurrentMenu->m_iMenuID;
        if (iMenuID == MENU_TEAM || iMenuID == MENU_CLASS) {         /* get number keys as input for team/class menus */
            if (keynum == 27 && ((iMenuID == MENU_TEAM && g_iTeamNumber) || (iMenuID == MENU_CLASS && g_iPlayerClass))) {
                CounterStrikeViewport_HideTopMenu(self);     /* escape gets you out of team/class menus if the cancel button is visible */
                return 0;
            }
            if (pszCurrentBinding && down && !strncmp(pszCurrentBinding, "slot", 4)) {
                CounterStrikeViewport_SlotInput(self, atoi(pszCurrentBinding + 4));
                return 0;
            }
        }
        if (down && (keynum == 13 || keynum == ' ' || keynum == 27 || keynum == 0xA9 || keynum == 0xCB || keynum == 0xD6 || keynum == 0xDB)
            && (iMenuID == MENU_MAPBRIEFING || iMenuID == MENU_INTRO || iMenuID == MENU_CLASSHELP)) {
            CounterStrikeViewport_HideTopMenu(self);         /* grab enter keys to close text windows */
            return 0;
        }
        if (pszCurrentBinding && down && !strcmp(pszCurrentBinding, "+jump") && iMenuID == MENU_TEAM) {
            V_CMenuPanel_SlotInput(self->m_pTeamMenu, 5);    /* grab jump key on team menu as autoassign */
            return 0;
        }
    }
    if (down && self->m_pCurrentCommandMenu) {       /* if we're in a command menu, try hit one of it's buttons */
        if (keynum == 27) {                  /* escape hides the command menu */
            CounterStrikeViewport_HideCommandMenu(self);
            return 0;
        }
        if (keynum >= '0' && keynum <= '9') {        /* only trap the number keys */
            if (CCommandMenu_KeyInput(self->m_pCurrentCommandMenu, keynum)) CounterStrikeViewport_HideCommandMenu(self);
            return 0;
        }
    }
    return 1;
}

/* 1B5140: CounterStrikeViewport_MsgFunc_ValClass */
int CounterStrikeViewport_MsgFunc_ValClass(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    int i;
    BEGIN_READ(pbuf, iSize);
    for (i = 0; i < 5; i++) self->m_iValidClasses[i] = READ_SHORT();
    CounterStrikeViewport_UpdateCommandMenu(self, self->m_StandardMenu);     /* force the menu to update */
    return 1;
}

/* 1B52C0: CounterStrikeViewport_MsgFunc_TeamNames */
int CounterStrikeViewport_MsgFunc_TeamNames(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    int i;
    BEGIN_READ(pbuf, iSize);
    self->m_iNumberOfTeams = READ_BYTE();
    for (i = 0; i < self->m_iNumberOfTeams; i++) {
        char *name = self->m_sTeamNames[i + 1];
        SetLocalisedText(READ_STRING(), name, MAX_TEAMNAME_SIZE);
        if (self->m_pTeamButtons[i]) V_CommandButton_setText_Main(self->m_pTeamButtons[i], name);            /* set the team name buttons */
        if (self->m_pDisguiseButtons[i]) V_CommandButton_setText_Main(self->m_pDisguiseButtons[i], name);    /* range check this value... */
    }
    if (self->m_pTeamMenu) V_CMenuPanel_Update(self->m_pTeamMenu);   /* update the team menu */
    return 1;
}

/* 1B5380: CounterStrikeViewport_MsgFunc_Feign */
int CounterStrikeViewport_MsgFunc_Feign(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_iIsFeigning = READ_BYTE();
    CounterStrikeViewport_UpdateCommandMenu(self, self->m_StandardMenu);
    return 1;
}

/* 1B53E0: CounterStrikeViewport_MsgFunc_Detpack */
int CounterStrikeViewport_MsgFunc_Detpack(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_iIsSettingDetpack = READ_BYTE();
    CounterStrikeViewport_UpdateCommandMenu(self, self->m_StandardMenu);
    return 1;
}

/* 1B5440: CounterStrikeViewport_MsgFunc_VGUIMenu - a menu with a text menu (ShowMenu) as its substitute */
int CounterStrikeViewport_MsgFunc_VGUIMenu(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    int iMenu, bitsValidSlots, DisplayTime, NeedMore;
    char *temp = NULL;
    BEGIN_READ(pbuf, iSize);
    iMenu = READ_BYTE();
    if (iMenu == MENU_MAPBRIEFING) {         /* map briefing includes the name of the map (because it's sent down before the client knows what map it is) */
        strncpy(self->m_sMapName, READ_STRING(), sizeof(self->m_sMapName));
        self->m_sMapName[63] = 0;
    }
    CounterStrikeViewport_ShowVGUIMenu(self, iMenu);         /* bring up the menu6 */
    bitsValidSlots = READ_SHORT();
    gHUD.m_bitsValidSlots = bitsValidSlots;
    DisplayTime = READ_CHAR();
    NeedMore = READ_BYTE();
    gHUD.m_flShutoffTime = DisplayTime > 0 ? (float)((xreal)DisplayTime + gHUD.m_flTime) : -1.0f;
    if (bitsValidSlots) {
        if (!gHUD.m_fWaitingForMore)         /* this is the start of a new menu */
            strncpy(g_szPrelocalisedMenuString, READ_STRING(), sizeof(g_szPrelocalisedMenuString));
        else                                 /* append to the current menu string */
            strncat(g_szPrelocalisedMenuString, READ_STRING(), sizeof(g_szPrelocalisedMenuString) - strlen_(g_szPrelocalisedMenuString));
        g_szPrelocalisedMenuString[511] = 0; /* ensure null termination (strncat/strncpy does not) */
        if (!NeedMore) {                     /* we have the whole string, so we can localise it now */
            SetLocalisedText(g_szPrelocalisedMenuString, g_szLocalisedText, 1024);
            strcpy(g_szMenuString, g_szLocalisedText);
            if (UTIL_ReplaceKeyBindings(g_szMenuString, &temp)) {
                strcpy(g_szMenuString, temp);
                free(temp);
            }
        }
        gHUD.m_fMenuDisplayed = 1;
        gHUD.m_Menu.m_iFlags |= HUD_ACTIVE;
    } else {
        gHUD.m_fMenuDisplayed = 0;           /* no valid slots means that the menu should be turned off */
        gHUD.m_Menu.m_iFlags &= ~HUD_ACTIVE;
    }
    gHUD.m_fWaitingForMore = NeedMore;
    return 1;
}

/* 1B5680: CounterStrikeViewport_MsgFunc_MOTD */
int CounterStrikeViewport_MsgFunc_MOTD(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    int room;
    if (self->m_iGotAllMOTD) self->m_szMOTD[0] = 0;
    BEGIN_READ(pbuf, iSize);
    self->m_iGotAllMOTD = READ_BYTE();
    room = sizeof(self->m_szMOTD) - 1 - strlen_(self->m_szMOTD);
    if (room < 0) room = 0;
    strncat(self->m_szMOTD, READ_STRING(), room);
    self->m_szMOTD[sizeof(self->m_szMOTD) - 1] = 0;
    if (self->m_iGotAllMOTD && !gEngfuncs.IsSpectateOnly()) CounterStrikeViewport_ShowVGUIMenu(self, MENU_INTRO);     /* don't show MOTD for HLTV spectators */
    return 1;
}

/* 1B5740: CounterStrikeViewport_MsgFunc_BuildSt */
int CounterStrikeViewport_MsgFunc_BuildSt(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_iBuildState = READ_BYTE();
    CounterStrikeViewport_UpdateCommandMenu(self, self->m_StandardMenu);
    return 1;
}

/* 1B57A0: CounterStrikeViewport_MsgFunc_ScoreInfo */
int CounterStrikeViewport_MsgFunc_ScoreInfo(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    short cl, frags, deaths, playerclass;
    BEGIN_READ(pbuf, iSize);
    cl = READ_BYTE();
    frags = READ_SHORT();
    deaths = READ_SHORT();
    playerclass = READ_SHORT();
    READ_SHORT();                            /* the team: comes with TeamInfo */
    if (cl > 0 && cl <= MAX_PLAYERS + 1) {
        g_PlayerExtraInfo[cl].frags = frags;
        g_PlayerExtraInfo[cl].deaths = deaths;
        g_PlayerExtraInfo[cl].playerclass = playerclass;
        if (self->m_pTeamMenu) V_CMenuPanel_Update(self->m_pTeamMenu);
        if (self->m_pScoreBoard) ScorePanel_Update(self->m_pScoreBoard);
    }
    return 1;
}

/* 1B58F0: CounterStrikeViewport_MsgFunc_TeamScore - if this message is never received, then scores will simply be the combined totals of
 * the players; "string: team name, short: teams kills" */
int CounterStrikeViewport_MsgFunc_TeamScore(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    const char *TeamName;
    int i;
    BEGIN_READ(pbuf, iSize);
    TeamName = READ_STRING();
    for (i = 1; i <= self->m_pScoreBoard->m_iNumTeams; i++)          /* find the team matching the name */
        if (!stricmp(TeamName, g_TeamInfo[i].name)) break;
    if (i > self->m_pScoreBoard->m_iNumTeams) return 1;
    g_TeamInfo[i].scores_overriden = TRUE;           /* use this new score data instead of combined player scoresw */
    g_TeamInfo[i].frags = READ_SHORT();
    return 1;
}

/* 1B59D0: CounterStrikeViewport_MsgFunc_TeamInfo - accepts two values: byte: client number, string: client team name */
int CounterStrikeViewport_MsgFunc_TeamInfo(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    short cl;
    if (!self->m_pScoreBoard) return 1;
    BEGIN_READ(pbuf, iSize);
    cl = READ_BYTE();
    if (cl > 0 && cl <= MAX_PLAYERS + 1) {           /* set the players team */
        extra_player_info_t *extra = &g_PlayerExtraInfo[cl];
        strncpy(extra->teamname, READ_STRING(), 16);
        extra->teamnumber = !stricmp(extra->teamname, "CT") ? 2 : !stricmp(extra->teamname, "TERRORIST") ? 1 : 0;
    }
    ScorePanel_RebuildTeams(self->m_pScoreBoard);    /* rebuild the list of teams */
    return 1;
}

/* 1B5A90: CounterStrikeViewport_MsgFunc_Spectator */
int CounterStrikeViewport_MsgFunc_Spectator(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    short cl;
    BEGIN_READ(pbuf, iSize);
    cl = READ_BYTE();
    if (cl > 0 && cl <= MAX_PLAYERS + 1) g_IsSpectator[cl] = READ_BYTE();
    return 1;
}

/* 1B5B10: CounterStrikeViewport_MsgFunc_AllowSpec */
int CounterStrikeViewport_MsgFunc_AllowSpec(CounterStrikeViewport *self, int iSize, void *pbuf)
{
    BEGIN_READ(pbuf, iSize);
    self->m_iAllowSpectators = READ_BYTE();
    CounterStrikeViewport_UpdateCommandMenu(self, self->m_StandardMenu);     /* force the menu to update */
    if (self->m_pTeamMenu) V_CMenuPanel_Update(self->m_pTeamMenu);   /* if the team menu is up, update it too */
    return 1;
}
