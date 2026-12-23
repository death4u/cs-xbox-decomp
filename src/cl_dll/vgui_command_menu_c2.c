/* vgui_command_menu_c2.c - CCommandMenu, a column of buttons that may open further menus (hlsdk cl_dll/vgui_TeamFortressViewport.cpp) */
#include "vgui_viewport_c2.h"
#define SCREEN_BOTTOM 408

/* 1AF140: CCommandMenu_Construct */
CCommandMenu *CCommandMenu_Construct(CCommandMenu *self, CCommandMenu *pParentMenu, int iDirection, int x, int y, int wide, int tall)
{
    Button *button;
    Panel_Construct(self, x, y, wide, tall);
    self->vtbl = CCommandMenu_vtbl;
    self->m_pParentMenu = pParentMenu;
    button = malloc(sizeof(Button));
    if (button) Button_Construct(button, "^", x, y, 32, 32);
    self->m_pUnusedButton = button;
    V_Panel_setVisible(button, TRUE);
    self->m_iDirection = iDirection;
    self->m_iXOffset = x;
    self->m_iYOffset = y;
    self->m_iButtons = 0;
    return self;
}

/* 1AFC50: CMenuPanel_SetNextMenu - at the end of the chain */
void CMenuPanel_SetNextMenu(CMenuPanel *self, CMenuPanel *pNextPanel)
{
    while (self->m_pNextMenu) self = self->m_pNextMenu;
    self->m_pNextMenu = pNextPanel;
}

/* 1AFC80: CCommandMenu_AddButton - the first ten get the keys 1 to 9 and 0 */
void CCommandMenu_AddButton(CCommandMenu *self, CommandButton *pButton)
{
    if (self->m_iButtons >= MAX_BUTTONS) return;
    self->m_aButtons[self->m_iButtons] = pButton;
    self->m_iButtons++;
    V_Panel_setParent(pButton, self);
    V_Label_setFont_Scheme(pButton, sf_primary3);
    if (self->m_iButtons < 10) CommandButton_setBoundKey(pButton, '0' + self->m_iButtons);
    else if (self->m_iButtons == 10) CommandButton_setBoundKey(pButton, '0');
}

/* 1AFCE0: CCommandMenu_KeyInput - tries to find a button that has a key bound to the input, and presses it if found; true if the menu
 * is to be closed */
byte CCommandMenu_KeyInput(CCommandMenu *self, int keyNum)
{
    int i;
    for (i = 0; i < self->m_iButtons; i++) {
        CommandButton *button = self->m_aButtons[i];
        if (V_CommandButton_IsNotValid(button) || button->m_cBoundKey != keyNum) continue;
        if (button->m_pSubMenu) {            /* hit the button */
            CounterStrikeViewport_SetCurrentCommandMenu(gViewPort, button->m_pSubMenu);
            return FALSE;
        }
        V_Button_fireActionSignal(button);   /* run the button command */
        return TRUE;
    }
    return FALSE;
}

/* 1AFD70: CCommandMenu_ClearButtonsOfArmedState - returns the whole tree of buttons to normal */
void CCommandMenu_ClearButtonsOfArmedState(CCommandMenu *self)
{
    int i;
    for (i = 0; i < self->m_iButtons; i++) {
        V_Button_setArmed(self->m_aButtons[i], FALSE);
        if (self->m_aButtons[i]->m_pSubMenu) CCommandMenu_ClearButtonsOfArmedState(self->m_aButtons[i]->m_pSubMenu);
    }
}

/* 1AFDC0: CCommandMenu_FindButtonWithSubmenu */
CommandButton *CCommandMenu_FindButtonWithSubmenu(CCommandMenu *self, CCommandMenu *pSubMenu)
{
    int i;
    for (i = 0; i < self->m_iButtons; i++)
        if (self->m_aButtons[i]->m_pSubMenu == pSubMenu) return self->m_aButtons[i];
    return NULL;
}

/* 1AFE00: CCommandMenu_RecalculateVisibles - recalculate the visible buttons; false if none is */
byte CCommandMenu_RecalculateVisibles(CCommandMenu *self, int iYOffset, byte bHideAll)
{
    int i, iCurrentY = 0, iVisibleButtons = 0;
    /* cycle through all the buttons in this menu, and see which will be visible */
    for (i = 0; i < self->m_iButtons; i++) {
        CommandButton *button = self->m_aButtons[i];
        if ((button->m_iPlayerClass && button->m_iPlayerClass != g_iPlayerClass) || V_CommandButton_IsNotValid(button) || bHideAll) {
            V_Panel_setVisible(button, FALSE);
            if (button->m_pSubMenu) CCommandMenu_RecalculateVisibles(button->m_pSubMenu, 0, TRUE);
        } else if (button->m_pSubMenu && !CCommandMenu_RecalculateVisibles(button->m_pSubMenu, 0, FALSE)) {
            V_Panel_setVisible(button, FALSE);       /* if all the buttons in the submenu are invisible, don't show the parent button */
        } else {
            V_Panel_setVisible(button, TRUE);
            iVisibleButtons++;
        }
    }
    V_Panel_setSize(self, self->_size[0], (int)(((xreal)self->m_flButtonSizeY - 1.0f) * iVisibleButtons + 1.0f));
    if (iYOffset) self->m_iYOffset = iYOffset;
    for (i = 0; i < self->m_iButtons; i++) {
        CommandButton *button = self->m_aButtons[i];
        if (!V_Panel_isVisible(button)) continue;
        if (button->m_pSubMenu) CCommandMenu_RecalculateVisibles(button->m_pSubMenu, iCurrentY + self->m_iYOffset, FALSE);
        /* make sure it's at the right Y position */
        if (self->m_iDirection)
            V_Panel_setPos(button, 0, (int)(((xreal)self->m_flButtonSizeY - 1.0f) * (iVisibleButtons - 1) - iCurrentY));
        else
            V_Panel_setPos(button, 0, iCurrentY);
        iCurrentY = (int)((xreal)self->m_flButtonSizeY - 1.0f + iCurrentY);
    }
    return iVisibleButtons != 0;
}

/* 1AFFD0: CCommandMenu_RecalculatePositions - make sure all submenus can fit on the screen */
void CCommandMenu_RecalculatePositions(CCommandMenu *self, int iYOffset)
{
    int i, iNewYPos, iAdjust = 0;
    self->m_iYOffset += iYOffset;
    iNewYPos = self->m_iDirection ? SCREEN_BOTTOM - self->_size[1] - self->m_iYOffset : self->m_iYOffset;
    if (iNewYPos < 0) iNewYPos = 0;
    if (iNewYPos + self->_size[1] > SCREEN_BOTTOM) {         /* if we aren't on the bottom of the screen, move up by whole buttons */
        while (iAdjust < iNewYPos + self->_size[1] - SCREEN_BOTTOM)
            iAdjust = (int)((xreal)self->m_flButtonSizeY - 1.0f + iAdjust);
        iNewYPos -= iAdjust;
        if (iNewYPos < 0) {
            iAdjust += iNewYPos;
            iNewYPos = 0;
        }
    }
    V_Panel_setPos(self, self->_pos[0], iNewYPos);           /* we need to force all menus below us to update their positions also */
    for (i = 0; i < self->m_iButtons; i++)
        if (self->m_aButtons[i]->m_pSubMenu) CCommandMenu_RecalculatePositions(self->m_aButtons[i]->m_pSubMenu, iAdjust);
}

/* 1B00A0: CCommandMenu_MakeVisible - make this menu and all menus above it in the chain visible */
void CCommandMenu_MakeVisible(CCommandMenu *self)
{
    V_Panel_setVisible(self, TRUE);
    for (self = self->m_pParentMenu; self; self = self->m_pParentMenu) V_Panel_setVisible(self, TRUE);
}

/* 1B00D0: CounterStrikeViewport_CreateSubMenu - the menu that a button opens, and the arrow on the button */
CCommandMenu *CounterStrikeViewport_CreateSubMenu(CounterStrikeViewport *self, CommandButton *pButton, CCommandMenu *pParentMenu, int iYOffset)
{
    int iXPos = 0, iYPos = 0, iWide = CMENU_SIZE_X, iDirection = 0, x, y;
    CCommandMenu *pMenu;
    CImageLabel *pLabel;
    void *pISignal;
    if (pParentMenu) {
        iXPos = self->m_pCurrentCommandMenu->m_iXOffset + iWide - 1;
        iDirection = pParentMenu->m_iDirection;
        iYPos = self->m_pCurrentCommandMenu->m_iYOffset + iYOffset;
    }
    pMenu = malloc(sizeof(CCommandMenu));
    if (pMenu) CCommandMenu_Construct(pMenu, pParentMenu, iDirection, iXPos, iYPos, iWide, 0);
    V_Panel_setParent(pMenu, self);
    pButton->m_pSubMenu = pMenu;             /* create the submenu, under the button */
    V_Button_setMouseClickEnabled(pButton, MOUSE_LEFT, FALSE);
    V_Label_setFont_Scheme(pButton, sf_primary3);            /* override font in the command menu */
    pMenu->m_flButtonSizeY = self->m_pCurrentCommandMenu->m_flButtonSizeY;
    pISignal = new_PopupSubMenuInput(pButton, pMenu);        /* create an input signal that'll popup the submenu */
    V_Panel_addInputSignal(pButton, pISignal);

    pLabel = malloc(0xD4);                   /* put a > to show it's a submenu */
    if (pLabel) {
        int width = CMENU_SIZE_X;
        y = YRES(BUTTON_SIZE_Y / 6);
        x = XRES(width - width / 8);
        CImageLabel_Construct(pLabel, "arrowright", x, y);
    }
    V_Panel_setParent(pLabel, pButton);
    V_Panel_addInputSignal(pLabel, pISignal);
    V_Panel_getPos(pLabel, &x, &y);
    x = V_CImageLabel_getImageWide(pLabel);
    V_Panel_setPos(pLabel, V_Panel_getWide(pButton) - x - 4, -4);    /* at the right end */
    if (!pButton->m_bNoHighlight) {          /* create the mouse off signal for the label too */
        CHandler_CommandButtonHighlight *signal = malloc(sizeof(*signal));
        if (signal) {
            signal->m_pButton = (Button *)pButton;
            signal->vtbl = CHandler_CommandButtonHighlight_vtbl;
            signal->m_pCommandButton = pButton;
        }
        V_Panel_addInputSignal(pLabel, signal);
    }
    return pMenu;
}

/* 1B0390: CViewPortInputHandler_mousePressed - click on the background: close the menu */
void CViewPortInputHandler_mousePressed(void *self, int code, Panel *panel)
{
    if (code != MOUSE_LEFT) gEngfuncs.pfnClientCmd("ForceCloseCommandMenu\n");
}

/* 1B0B90: CounterStrikeViewport_CreateCommandMenu - load the command menu from a file; returns its number.  A line of the file is
 *   [CUSTOM | MAP name | TEAMn | TOGGLE | class] "key" "text" "command", or { for a submenu that ends with } */
int CounterStrikeViewport_CreateCommandMenu(CounterStrikeViewport *self, const char *menuFile, int direction, int yOffset, int flatDesign, float flButtonSizeX, float flButtonSizeY, int xOffset)
{
    int newIndex = self->m_iNumMenus, i;
    char token[1024], szLastButtonText[32] = "file start", *pfile;
    CCommandMenu *pMenu = malloc(sizeof(CCommandMenu));      /* first, create the menu */
    if (pMenu) CCommandMenu_Construct(pMenu, NULL, direction, xOffset, yOffset, (int)flButtonSizeX, 300);
    self->m_pCommandMenus[newIndex] = pMenu;
    V_Panel_setParent(pMenu, self);
    V_Panel_setVisible(pMenu, FALSE);
    pMenu->m_flButtonSizeY = flButtonSizeY;
    pMenu->m_iSpectCmdMenu = direction;
    self->m_iNumMenus++;

    pfile = (char *)gEngfuncs.COM_LoadFile(menuFile, 5, NULL);       /* read command menu from the txt file */
    if (!pfile) {
        gEngfuncs.Con_DPrintf("Unable to open %s\n", menuFile);
        for (i = 0; i < self->m_iNumMenus; i++) V_Panel_setVisible(self->m_pCommandMenus[i], FALSE);
        self->m_pCurrentCommandMenu = NULL;
        return newIndex;
    }
    SetLocalisedText("#DetpackSet_For5Seconds", self->m_sDetpackStrings[0], MAX_BUTTON_SIZE);
    SetLocalisedText("#DetpackSet_For20Seconds", self->m_sDetpackStrings[1], MAX_BUTTON_SIZE);
    SetLocalisedText("#DetpackSet_For50Seconds", self->m_sDetpackStrings[2], MAX_BUTTON_SIZE);

    self->m_pCurrentCommandMenu = self->m_pCommandMenus[newIndex];   /* start parsing the menu structure */
    pfile = gEngfuncs.COM_ParseFile(pfile, token);
    while (token[0] && self->m_iNumMenus < MAX_MENUS) {
        while (token[0] != '}' && token[0]) {        /* keep looping until we hit the end of this menu */
            char cText[32] = "", cBoundKey[32] = "", cCustom[32] = "", cCommand[128] = "", szMap[MAX_MAPNAME] = "";
            int iPlayerClass = 0, iCustom = FALSE, iTeamOnly = -1, iToggle = FALSE, iButtonY;
            byte bGetExtraToken = TRUE;
            CommandButton *pButton = NULL;
            if (!self->m_pCurrentCommandMenu) {      /* we should never be here without a command menu */
                gEngfuncs.Con_Printf("Error in %s file after '%s'.\n", menuFile, szLastButtonText);
                self->m_iInitialized = FALSE;
                return newIndex;
            }
            strncpy(cCustom, token, sizeof(cCustom));        /* token should already be the bound key, or the custom name */
            cCustom[31] = 0;
            if (!strcmp(cCustom, "CUSTOM")) {        /* see if it's a custom button */
                iCustom = TRUE;
                pfile = gEngfuncs.COM_ParseFile(pfile, token);
            } else if (!strcmp(cCustom, "MAP")) {    /* see if it's a map */
                pfile = gEngfuncs.COM_ParseFile(pfile, token);
                strncpy(szMap, token, sizeof(szMap));
                szMap[MAX_MAPNAME - 1] = 0;
                pfile = gEngfuncs.COM_ParseFile(pfile, token);
            } else if (!strncmp(cCustom, "TEAM", 4)) {       /* TEAM1, TEAM2, TEAM3, TEAM4 */
                iTeamOnly = atoi(cCustom + 4);
                pfile = gEngfuncs.COM_ParseFile(pfile, token);
            } else if (!strncmp(cCustom, "TOGGLE", 6)) {
                iToggle = TRUE;
                pfile = gEngfuncs.COM_ParseFile(pfile, token);
            } else {                                 /* see if it's a class */
                for (i = 1; i <= PC_ENGINEER; i++)
                    if (!strcmp(token, sTFClasses[i])) {
                        iPlayerClass = i;
                        pfile = gEngfuncs.COM_ParseFile(pfile, token);
                        break;
                    }
            }
            strncpy(cBoundKey, token, sizeof(cBoundKey));    /* get the button bound key */
            pfile = gEngfuncs.COM_ParseFile(pfile, token);   /* get the button text */
            strncpy(cText, token, sizeof(cText));
            cText[31] = 0;
            strcpy(szLastButtonText, cText);         /* save off the last button text we've come across (for error reporting) */
            pfile = gEngfuncs.COM_ParseFile(pfile, token);   /* get the button command */
            strncpy(cCommand, token, sizeof(cCommand));
            cCommand[127] = 0;
            iButtonY = (int)(((xreal)flButtonSizeY - 1.0f) * self->m_pCurrentCommandMenu->m_iButtons);

            if (iCustom) {                           /* custom button handling */
                pButton = CounterStrikeViewport_CreateCustomButton(self, cText, cCommand, iButtonY);
                pfile = gEngfuncs.COM_ParseFile(pfile, token);       /* get the next token to see if we're a menu */
                if (token[0] == '{') strcpy(cCommand, token);
                else bGetExtraToken = FALSE;
            } else if (szMap[0]) {                   /* create a map button */
                MapButton *button = malloc(sizeof(MapButton));
                if (button) {
                    CommandButton_Construct_NoFlat(button, cText, xOffset, iButtonY, (int)flButtonSizeX, (int)flButtonSizeY, FALSE);
                    button->vtbl = MapButton_vtbl;
                    sprintf(button->m_szMapName, "maps/%s.bsp", szMap);
                }
                pButton = (CommandButton *)button;
            } else if (iTeamOnly != -1) {            /* button that only shows up if the player is on team iTeamOnly */
                TeamOnlyCommandButton *button = malloc(sizeof(TeamOnlyCommandButton));
                if (button) {
                    CommandButton_Construct(button, cText, xOffset, iButtonY, (int)flButtonSizeX, (int)flButtonSizeY, FALSE, flatDesign);
                    button->vtbl = TeamOnlyCommandButton_vtbl;
                    button->m_iTeamNum = iTeamOnly;
                }
                pButton = (CommandButton *)button;
            } else if (iToggle && direction == 0) {
                ToggleCommandButton *button = malloc(sizeof(ToggleCommandButton));
                if (button) ToggleCommandButton_Construct(button, cCommand, cText, xOffset, iButtonY, (int)flButtonSizeX, (int)flButtonSizeY, flatDesign);
                pButton = (CommandButton *)button;
            } else if (direction == 1) {
                if (iToggle) {
                    SpectToggleButton *button = malloc(sizeof(SpectToggleButton));
                    if (button) SpectToggleButton_Construct(button, cCommand, cText, xOffset, iButtonY, (int)flButtonSizeX, (int)flButtonSizeY, flatDesign);
                    pButton = (CommandButton *)button;
                } else {
                    SpectButton *button = malloc(sizeof(SpectButton));
                    if (button) SpectButton_Construct(button, cText, xOffset, iButtonY, (int)flButtonSizeX, (int)flButtonSizeY);
                    pButton = (CommandButton *)button;
                }
            } else {                                 /* create the button */
                pButton = malloc(sizeof(CommandButton));
                if (pButton) CommandButton_Construct_Class(pButton, iPlayerClass, cText, xOffset, iButtonY, (int)flButtonSizeX, (int)flButtonSizeY, flatDesign);
            }
            if (pButton) {                           /* add the button into the command menu */
                CCommandMenu_AddButton(self->m_pCurrentCommandMenu, pButton);
                CommandButton_setBoundKey(pButton, cBoundKey[0]);
                pButton->m_pParentMenu = self->m_pCurrentCommandMenu;
                V_Label_setFont_Scheme(pButton, sf_primary3);        /* override font in the command menu */
            }
            if (cCommand[0] == '{') {                /* find out if it's a submenu or a button we're dealing with */
                if (self->m_iNumMenus >= MAX_MENUS) {
                    gEngfuncs.Con_Printf("Too many menus in %s past '%s'\n", menuFile, szLastButtonText);
                } else {                             /* create the menu */
                    CCommandMenu *menu = CounterStrikeViewport_CreateSubMenu(self, pButton, self->m_pCurrentCommandMenu, iButtonY);
                    self->m_pCommandMenus[self->m_iNumMenus] = menu;
                    self->m_pCurrentCommandMenu = self->m_pCommandMenus[self->m_iNumMenus];
                    self->m_iNumMenus++;
                }
            } else if (!iCustom) {                   /* create the button and attach it to the current menu */
                void *signal;
                if (iToggle) {
                    CMenuHandler_ToggleCvar *toggle = malloc(sizeof(*toggle));
                    if (toggle) {
                        toggle->vtbl = CMenuHandler_ToggleCvar_vtbl;
                        toggle->m_cvar = gEngfuncs.pfnGetCvarPointer(cCommand);
                        toggle->m_x8 = 1;
                    }
                    signal = toggle;
                } else {
                    signal = new_StringCommand(cCommand);
                }
                V_Button_addActionSignal(pButton, signal);
                /* create an input signal that'll popup the current menu */
                V_Panel_addInputSignal(pButton, new_PopupSubMenuInput(pButton, self->m_pCurrentCommandMenu));
            }
            if (bGetExtraToken) pfile = gEngfuncs.COM_ParseFile(pfile, token);       /* get the next token */
        }
        self->m_pCurrentCommandMenu = self->m_pCurrentCommandMenu->m_pParentMenu;    /* move back up a menu */
        pfile = gEngfuncs.COM_ParseFile(pfile, token);
    }
    self->m_pCurrentMenu = NULL;
    for (i = 0; i < self->m_iNumMenus; i++) V_Panel_setVisible(self->m_pCommandMenus[i], FALSE);
    self->m_pCurrentCommandMenu = NULL;
    gEngfuncs.COM_FreeFile(pfile);
    self->m_iInitialized = TRUE;
    return newIndex;
}

/* 1B1670: CounterStrikeViewport_CreateDisguiseSubmenu - creates all the class choices under a spy's disguise menus */
CCommandMenu *CounterStrikeViewport_CreateDisguiseSubmenu(CounterStrikeViewport *self, CommandButton *pButton, CCommandMenu *pParentMenu, const char *commandText, int iYOffset)
{
    CCommandMenu *pMenu = CounterStrikeViewport_CreateSubMenu(self, pButton, pParentMenu, iYOffset);
    int i;
    self->m_pCommandMenus[self->m_iNumMenus] = pMenu;
    self->m_iNumMenus++;
    for (i = PC_SCOUT; i <= PC_ENGINEER; i++) {      /* create the class choice buttons */
        char sz[256];
        CommandButton *pDisguiseButton = malloc(sizeof(CommandButton));
        if (pDisguiseButton) {
            SetLocalisedText(sLocalisedClasses[i], g_szLocalisedText, 1024);
            CommandButton_Construct_NoFlat(pDisguiseButton, g_szLocalisedText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y, FALSE);
        }
        sprintf(sz, "%s %d", commandText, i);
        V_Button_addActionSignal(pDisguiseButton, new_StringCommand(sz));
        CCommandMenu_AddButton(pMenu, pDisguiseButton);
    }
    return pMenu;
}

/* the buttons of CreateCustomButton that have a command and nothing else */
enum { BUTTON_FEIGN, BUTTON_DETPACK, BUTTON_BUILD };
static const struct { const char *name; int type, state, data; const char *command; } s_customButtons[] = {
    { "!FEIGN", BUTTON_FEIGN, FALSE, 0, "feign" },
    { "!FEIGNSILENT", BUTTON_FEIGN, FALSE, 0, "sfeign" },
    { "!FEIGNSTOP", BUTTON_FEIGN, TRUE, 0, "feign" },
    { "!DETPACKSTOP", BUTTON_DETPACK, 1, 0, "detstop" },
    { "!BUILDSENTRY", BUTTON_BUILD, 8 /* BUILDSTATE_CANBUILD */, 1 /* SENTRYGUN */, "build 2" },
    { "!BUILDDISPENSER", BUTTON_BUILD, 8, 0 /* DISPENSER */, "build 1" },
    { "!ROTATESENTRY180", BUTTON_BUILD, 1 /* BUILDSTATE_HASBUILDING */, 1, "rotatesentry180" },
    { "!ROTATESENTRY", BUTTON_BUILD, 1, 1, "rotatesentry" },
    { "!DISMANTLEDISPENSER", BUTTON_BUILD, 1, 0, "dismantle 1" },
    { "!DISMANTLESENTRY", BUTTON_BUILD, 1, 1, "dismantle 2" },
    { "!DETONATEDISPENSER", BUTTON_BUILD, 1, 0, "detdispenser" },
    { "!DETONATESENTRY", BUTTON_BUILD, 1, 1, "detsentry" },
    { "!BUILDSTOP", BUTTON_BUILD, 2 /* BUILDSTATE_BUILDING */, 0, "build" },
};

static CommandButton *new_CommandButton(const char *text, int y)
{
    CommandButton *button = malloc(sizeof(CommandButton));
    return button ? CommandButton_Construct_NoFlat(button, text, 0, y, CMENU_SIZE_X, BUTTON_SIZE_Y, FALSE) : NULL;
}
static void *new_ClassButton(int iPlayerClass, const char *text, int y)
{
    ClassButton *button = malloc(sizeof(ClassButton));
    return button ? ClassButton_Construct(button, iPlayerClass, text, 0, y, CMENU_SIZE_X, BUTTON_SIZE_Y, FALSE) : NULL;
}
static void *new_TeamButton(int iTeam, const char *text)
{
    TeamButton *button = malloc(sizeof(TeamButton));
    if (!button) return NULL;
    if (!text) {
        SetLocalisedText("#Team_AutoAssign", g_szLocalisedText, 1024);
        text = g_szLocalisedText;
    }
    CommandButton_Construct_NoFlat(button, text, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y, FALSE);
    button->vtbl = TeamButton_vtbl;
    button->m_iTeamNumber = iTeam;
    return button;
}
static void *new_DisguiseButton(int iValidTeamsBits, const char *text)
{
    DisguiseButton *button = malloc(sizeof(DisguiseButton));
    return button ? DisguiseButton_Construct(button, iValidTeamsBits, text, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y) : NULL;
}
static CCommandMenu *AddSubMenu(CounterStrikeViewport *self, void *pButton, int iYOffset)
{
    CCommandMenu *pMenu = CounterStrikeViewport_CreateSubMenu(self, pButton, self->m_pCurrentCommandMenu, iYOffset);
    self->m_pCommandMenus[self->m_iNumMenus] = pMenu;
    self->m_iNumMenus++;
    return pMenu;
}

/* 1B1910: CounterStrikeViewport_CreateCustomButton - the buttons that commandmenu.txt can name after CUSTOM; NULL for an unknown one */
CommandButton *CounterStrikeViewport_CreateCustomButton(CounterStrikeViewport *self, const char *pButtonText, const char *pButtonName, int iYOffset)
{
    void *pButton = NULL;
    CCommandMenu *pMenu;
    char sz[256];
    unsigned i;
    if (!strcmp(pButtonName, "!CHANGETEAM")) {
        pButton = new_CommandButton(pButtonText, BUTTON_SIZE_Y * 2);
        pMenu = AddSubMenu(self, pButton, iYOffset);
        for (i = 0; i < 4; i++) {
            CMenuHandler_StringCommand *signal;
            sprintf(sz, "jointeam %d", i + 1);
            self->m_pTeamButtons[i] = new_TeamButton(i + 1, "teamname");
            signal = new_StringCommand(sz);
            if (signal) signal->vtbl = CMenuHandler_StringCommandWatch_vtbl;
            V_Button_addActionSignal(self->m_pTeamButtons[i], signal);
            CCommandMenu_AddButton(pMenu, self->m_pTeamButtons[i]);
        }
        self->m_pTeamButtons[4] = new_TeamButton(5, NULL);
        V_Button_addActionSignal(self->m_pTeamButtons[4], new_StringCommand("jointeam 5"));
        CCommandMenu_AddButton(pMenu, self->m_pTeamButtons[4]);
        self->m_pTeamButtons[5] = malloc(sizeof(CommandButton));
        if (self->m_pTeamButtons[5]) {
            SetLocalisedText("#Menu_Spectate", g_szLocalisedText, 1024);
            CommandButton_Construct_NoFlat(self->m_pTeamButtons[5], g_szLocalisedText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y, FALSE);
            self->m_pTeamButtons[5]->vtbl = SpectateButton_vtbl;
        }
        V_Button_addActionSignal(self->m_pTeamButtons[5], new_StringCommand("spectate"));
        CCommandMenu_AddButton(pMenu, self->m_pTeamButtons[5]);
    } else if (!strcmp(pButtonName, "!CHANGECLASS")) {
        pButton = new_ClassButton(-1, pButtonText, BUTTON_SIZE_Y);
        pMenu = AddSubMenu(self, pButton, iYOffset);
        for (i = PC_SCOUT; i <= PC_RANDOM; i++) {
            CommandButton *pClassButton;
            CMenuHandler_StringCommand *signal;
            SetLocalisedText(sLocalisedClasses[i], sz, sizeof(sz));
            pClassButton = new_ClassButton(i, sz, BUTTON_SIZE_Y);
            sprintf(sz, "%s", sTFClassSelection[i]);
            signal = new_StringCommand(sz);
            if (signal) signal->vtbl = CMenuHandler_StringCommandClassSelect_vtbl;
            V_Button_addActionSignal(pClassButton, signal);
            CCommandMenu_AddButton(pMenu, pClassButton);
        }
    } else if (!strcmp(pButtonName, "!MAPBRIEFING")) {
        pButton = new_CommandButton(pButtonText, BUTTON_SIZE_Y * self->m_pCurrentCommandMenu->m_iButtons);
        V_Button_addActionSignal(pButton, new_TextWindow(MENU_MAPBRIEFING));
        V_Panel_addInputSignal(pButton, new_PopupSubMenuInput(pButton, self->m_pCurrentCommandMenu));
    } else if (!strcmp(pButtonName, "!CLASSDESC") || !strcmp(pButtonName, "!SERVERINFO")) {
        pButton = new_ClassButton(0, pButtonText, BUTTON_SIZE_Y * self->m_pCurrentCommandMenu->m_iButtons);
        V_Button_addActionSignal(pButton, new_TextWindow(pButtonName[1] == 'C' ? MENU_CLASSHELP : MENU_INTRO));
        V_Panel_addInputSignal(pButton, new_PopupSubMenuInput(pButton, self->m_pCurrentCommandMenu));
    } else if (!strcmp(pButtonName, "!SPY")) {
        pButton = new_DisguiseButton(0, pButtonText);
    } else if (!strcmp(pButtonName, "!DISGUISEENEMY")) {     /* active only if there are 2 teams */
        pButton = new_DisguiseButton(2, pButtonText);
        CounterStrikeViewport_CreateDisguiseSubmenu(self, pButton, self->m_pCurrentCommandMenu, "disguise_enemy", iYOffset);
    } else if (!strcmp(pButtonName, "!DISGUISEFRIENDLY")) {  /* active only if there are 1 or 2 teams */
        pButton = new_DisguiseButton(1 | 2, pButtonText);
        CounterStrikeViewport_CreateDisguiseSubmenu(self, pButton, self->m_pCurrentCommandMenu, "disguise_friendly", iYOffset);
    } else if (!strcmp(pButtonName, "!DISGUISE")) {
        pButton = new_DisguiseButton(4 | 8, pButtonText);
        pMenu = AddSubMenu(self, pButton, iYOffset);
        for (i = 1; i <= 4; i++) {           /* only show the 4th disguise button if we have 4 teams */
            self->m_pDisguiseButtons[i] = new_DisguiseButton((i < 4 ? 4 : 0) | 8, "Disguise");
            CCommandMenu_AddButton(pMenu, self->m_pDisguiseButtons[i]);
            sprintf(sz, "disguise %d", i);
            CounterStrikeViewport_CreateDisguiseSubmenu(self, self->m_pDisguiseButtons[i], pMenu, sz, iYOffset);
        }
    } else if (!strcmp(pButtonName, "!DETPACKSTART")) {
        static const char *const times[3] = { "detstart 5", "detstart 20", "detstart 50" };
        DetpackButton *button = malloc(sizeof(DetpackButton));
        if (button) DetpackButton_Construct(button, 2, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y);
        pButton = button;
        pMenu = AddSubMenu(self, pButton, iYOffset);
        for (i = 0; i < 3; i++) {
            CommandButton *pDetButton = new_CommandButton(self->m_sDetpackStrings[i], BUTTON_SIZE_Y);
            V_Button_addActionSignal(pDetButton, new_StringCommand(times[i]));
            CCommandMenu_AddButton(pMenu, pDetButton);
        }
    } else if (!strcmp(pButtonName, "!BUILD")) {     /* only if they have built something or have enough metal to build */
        BuildButton *button = malloc(sizeof(BuildButton));
        if (button) BuildButton_Construct(button, 4 /* BUILDSTATE_BASE */, 0, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y);
        pButton = button;
    } else {
        for (i = 0; i < sizeof(s_customButtons) / sizeof(s_customButtons[0]); i++) {
            int state = s_customButtons[i].state;
            if (strcmp(pButtonName, s_customButtons[i].name)) continue;
            pButton = malloc(s_customButtons[i].type == BUTTON_BUILD ? sizeof(BuildButton) : sizeof(FeignButton));
            if (pButton) switch (s_customButtons[i].type) {
            case BUTTON_FEIGN: FeignButton_Construct(pButton, state, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y); break;
            case BUTTON_DETPACK: DetpackButton_Construct(pButton, state, pButtonText, 0, BUTTON_SIZE_Y, CMENU_SIZE_X, BUTTON_SIZE_Y); break;
            case BUTTON_BUILD: BuildButton_Construct(pButton, state, s_customButtons[i].data, pButtonText, 0, BUTTON_SIZE_Y * 2, CMENU_SIZE_X, BUTTON_SIZE_Y); break;
            }
            V_Button_addActionSignal(pButton, new_StringCommand(s_customButtons[i].command));
            /* create an input signal that'll popup the current menu */
            V_Panel_addInputSignal(pButton, new_PopupSubMenuInput(pButton, self->m_pCurrentCommandMenu));
            break;
        }
    }
    return pButton;
}
