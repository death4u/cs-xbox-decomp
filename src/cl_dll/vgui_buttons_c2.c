/* vgui_buttons_c2.c - the buttons of the command menus and the signals they send (hlsdk cl_dll/vgui_TeamFortressViewport.h) */
#include "vgui_viewport_c2.h"
#define BUILDSTATE_HASBUILDING 1             /* data is building ID */
#define BUILDSTATE_BUILDING 2
#define BUILDSTATE_BASE 4
#define BUILDSTATE_CANBUILD 8                /* data is building ID */
#define BS_BUILDING 1
#define BS_HAS_DISPENSER 2
#define BS_HAS_SENTRYGUN 4
#define BS_CANB_DISPENSER 8
#define BS_CANB_SENTRYGUN 16
enum { DISPENSER, SENTRYGUN };
void CHudSpectator_FindPlayer(CHudSpectator *self, const char *name);

/* 1AF0A0: SpectButton_Construct */
SpectButton *SpectButton_Construct(SpectButton *self, const char *text, int x, int y, int wide, int tall)
{
    CommandButton_Construct_NoFlat(self, text, x, y, wide, tall, FALSE);
    self->vtbl = SpectButton_vtbl;
    CommandButton_init(self);
    strncpy(self->m_sMainText, text, MAX_BUTTON_SIZE);
    self->m_sMainText[MAX_BUTTON_SIZE - 1] = 0;
    CommandButton_RecalculateText(self);
    return self;
}

static inline void SetSpectatorColor(void *button)
{
    if (V_Button_isArmed(button)) V_Panel_setFgColor_RGBA(button, 194, 202, 54, 0);
    else V_Panel_setFgColor_RGBA(button, 143, 143, 54, 15);
}

/* 1AF0F0: SpectButton_paint */
void SpectButton_paint(SpectButton *self)
{
    SetSpectatorColor(self);
    Label_paint((Label *)self);
}

/* 1AF200: CMenuHandler_StringCommand_Construct */
CMenuHandler_StringCommand *CMenuHandler_StringCommand_Construct(CMenuHandler_StringCommand *self, const char *pszCommand)
{
    self->vtbl = CMenuHandler_StringCommand_vtbl;
    strncpy(self->m_pszCommand, pszCommand, MAX_COMMAND_SIZE);
    self->m_pszCommand[MAX_COMMAND_SIZE - 1] = 0;
    self->m_iCloseVGUIMenu = FALSE;
    return self;
}

static inline void RunCommand(const CMenuHandler_StringCommand *self)
{
    gEngfuncs.pfnClientCmd(self->m_pszCommand);
    if (self->m_iCloseVGUIMenu) CounterStrikeViewport_HideTopMenu(gViewPort);
    else CounterStrikeViewport_HideCommandMenu(gViewPort);
}

/* 1AF230: CMenuHandler_StringCommand_actionPerformed */
void CMenuHandler_StringCommand_actionPerformed(CMenuHandler_StringCommand *self, Panel *panel) { RunCommand(self); }

/* 1AF270: CMenuHandler_StringCommandWatch_actionPerformed - this works the exact same as CMenuHandler_StringCommand, except it watches the string and updates the team number */
void CMenuHandler_StringCommandWatch_actionPerformed(CMenuHandler_StringCommand *self, Panel *panel)
{
    RunCommand(self);
    if (!strcmp(self->m_pszCommand, "jointeam 1")) g_iTeamNumber = 1;
    else if (!strcmp(self->m_pszCommand, "jointeam 2")) g_iTeamNumber = 2;
    else if (!strcmp(self->m_pszCommand, "jointeam 3")) g_iTeamNumber = 3;
    else if (!strcmp(self->m_pszCommand, "jointeam 4")) g_iTeamNumber = 4;
}

/* 1AF330: InputSignal_ignoreMove (folded: the cursorMoved of the signals that do nothing) */
void InputSignal_ignoreMove(void *self, int x, int y, Panel *panel) { }

/* 1AF340: CMenuHandler_PopupSubMenuInput_cursorEntered */
void CMenuHandler_PopupSubMenuInput_cursorEntered(CMenuHandler_PopupSubMenuInput *self, Panel *panel)
{
    CounterStrikeViewport_SetCurrentCommandMenu(gViewPort, self->m_pSubMenu);
    if (self->m_pButton) V_Button_setArmed(self->m_pButton, TRUE);
}

/* 1AF380: CMenuHandler_TextWindow_actionPerformed */
void CMenuHandler_TextWindow_actionPerformed(CMenuHandler_TextWindow *self, Panel *panel)
{
    if (self->m_iState == 0) {
        CounterStrikeViewport_HideTopMenu(gViewPort);
        return;
    }
    CounterStrikeViewport_HideCommandMenu(gViewPort);
    CounterStrikeViewport_ShowVGUIMenu(gViewPort, self->m_iState);
}

/* 1AF3C0: CMenuHandler_ToggleCvar_actionPerformed */
void CMenuHandler_ToggleCvar_actionPerformed(CMenuHandler_ToggleCvar *self, Panel *panel)
{
    self->m_cvar->value = self->m_cvar->value != 0 ? 0.0f : 1.0f;
    CounterStrikeViewport_HideCommandMenu(gViewPort);        /* hide the menu */
    CounterStrikeViewport_UpdateSpectatorPanel(gViewPort);
}

/* 1AF400: CMenuHandler_SpectateFollow_actionPerformed */
void CMenuHandler_SpectateFollow_actionPerformed(CMenuHandler_SpectateFollow *self, Panel *panel)
{
    CHudSpectator_FindPlayer(&gHUD.m_Spectator, self->m_szplayer);
    CounterStrikeViewport_HideCommandMenu(gViewPort);
}

/* CommandButton::cursorExited: only clear ourselves if we have do not have a containing menu; only stay armed if we have a sub menu
 * (the buttons only unarm themselves if they do not have a sub-menu) */
static inline void CommandButton_cursorExited(CommandButton *self)
{
    if (!self->m_pParentMenu || !self->m_pSubMenu) V_Button_setArmed(self, FALSE);
}

/* 1AF420: CHandler_CommandButtonHighlight_cursorEntered */
void CHandler_CommandButtonHighlight_cursorEntered(CHandler_CommandButtonHighlight *self, Panel *panel) { CommandButton_cursorEntered(self->m_pCommandButton); }

/* 1AF460: CHandler_CommandButtonHighlight_cursorExited */
void CHandler_CommandButtonHighlight_cursorExited(CHandler_CommandButtonHighlight *self, Panel *panel) { CommandButton_cursorExited(self->m_pCommandButton); }

/* 1AF490: ClassButton_Construct */
ClassButton *ClassButton_Construct(ClassButton *self, int iPlayerClass, const char *text, int x, int y, int wide, int tall, byte bNoHighlight)
{
    CommandButton_Construct_NoFlat(self, text, x, y, wide, tall, bNoHighlight);
    self->m_iClass = iPlayerClass;
    self->vtbl = ClassButton_vtbl;
    return self;
}

/* 1AF4C0: TeamButton_IsNotValid */
int TeamButton_IsNotValid(TeamButton *self)
{
    int iTeams = gViewPort->m_iNumberOfTeams;
    if (iTeams == 1) return TRUE;            /* never valid if there's only 1 team */
    if (self->m_iTeamNumber == 5) return FALSE;      /* auto team's always visible */
    if (iTeams < self->m_iTeamNumber || self->m_iTeamNumber == g_iTeamNumber) return TRUE;
    return FALSE;
}

/* 1AF4F0: FeignButton_Construct */
FeignButton *FeignButton_Construct(FeignButton *self, int iState, const char *text, int x, int y, int wide, int tall)
{
    CommandButton_Construct_NoFlat(self, text, x, y, wide, tall, FALSE);
    self->vtbl = FeignButton_vtbl;
    self->m_iFeignState = iState;
    return self;
}

/* 1AF520: FeignButton_IsNotValid */
int FeignButton_IsNotValid(FeignButton *self)
{
    if (g_iPlayerClass != PC_SPY) return TRUE;       /* only visible for spies */
    return self->m_iFeignState != gViewPort->m_iIsFeigning;
}

/* 1AF550: SpectateButton_IsNotValid - only visible if the server allows it */
int SpectateButton_IsNotValid(CommandButton *self) { return gViewPort->m_iAllowSpectators == 0; }

/* 1AF570: DisguiseButton_Construct */
DisguiseButton *DisguiseButton_Construct(DisguiseButton *self, int iValidTeamNumsBits, const char *text, int x, int y, int wide, int tall)
{
    CommandButton_Construct_NoFlat(self, text, x, y, wide, tall, FALSE);
    self->vtbl = DisguiseButton_vtbl;
    self->m_iValidTeamsBits = iValidTeamNumsBits;
    return self;
}

/* 1AF5A0: DisguiseButton_IsNotValid */
int DisguiseButton_IsNotValid(DisguiseButton *self)
{
    if (g_iPlayerClass != PC_SPY) return TRUE;       /* only visible for spies */
    if (!self->m_iValidTeamsBits) return FALSE;      /* if it's not tied to a specific team, then always show (for spies) */
    /* if we're tied to a team make sure we can change to that team */
    return !(self->m_iValidTeamsBits & (1 << ((gViewPort->m_iNumberOfTeams - 1) & 31)));
}

/* 1AF5E0: DetpackButton_Construct */
DetpackButton *DetpackButton_Construct(DetpackButton *self, int iState, const char *text, int x, int y, int wide, int tall)
{
    CommandButton_Construct_NoFlat(self, text, x, y, wide, tall, FALSE);
    self->vtbl = DetpackButton_vtbl;
    self->m_iDetpackState = iState;
    return self;
}

/* 1AF610: DetpackButton_IsNotValid */
int DetpackButton_IsNotValid(DetpackButton *self)
{
    if (g_iPlayerClass != PC_DEMOMAN) return TRUE;   /* only visible for demomen */
    return self->m_iDetpackState != gViewPort->m_iIsSettingDetpack;
}

/* 1AF640: BuildButton_Construct */
BuildButton *BuildButton_Construct(BuildButton *self, int iState, int iData, const char *text, int x, int y, int wide, int tall)
{
    CommandButton_Construct_NoFlat(self, text, x, y, wide, tall, FALSE);
    self->m_iBuildData = iData;
    self->vtbl = BuildButton_vtbl;
    self->m_iBuildState = iState;
    return self;
}

/* 1AF680: BuildButton_IsNotValid */
int BuildButton_IsNotValid(BuildButton *self)
{
    int state;
    if (g_iPlayerClass != PC_ENGINEER) return TRUE;  /* only visible for engineers */
    state = gViewPort->m_iBuildState;
    /* if this isn't set, it's only active when they're not building */
    if (self->m_iBuildState & BUILDSTATE_BUILDING) {
        if (!(state & BS_BUILDING)) return TRUE;     /* make sure the player's building */
    } else {
        if (state & BS_BUILDING) return TRUE;        /* make sure the player's not building */
    }
    if (self->m_iBuildState & BUILDSTATE_BASE)       /* only appear if we've got enough metal to build something, or something already built */
        return !(state & (BS_HAS_SENTRYGUN | BS_HAS_DISPENSER | BS_CANB_SENTRYGUN | BS_CANB_DISPENSER));
    if (self->m_iBuildState & BUILDSTATE_HASBUILDING) {
        if (self->m_iBuildData == DISPENSER && !(state & BS_HAS_DISPENSER)) return TRUE;
        if (self->m_iBuildData == SENTRYGUN && !(state & BS_HAS_SENTRYGUN)) return TRUE;
    }
    if (self->m_iBuildState & BUILDSTATE_CANBUILD) { /* make sure they've got the ammo and don't have one already */
        if (self->m_iBuildData == DISPENSER && (state & BS_CANB_DISPENSER)) return FALSE;
        if (self->m_iBuildData == SENTRYGUN && (state & BS_CANB_SENTRYGUN)) return FALSE;
        return TRUE;
    }
    return FALSE;
}

/* 1AF710: MapButton_IsNotValid - does it match the current map name? */
int MapButton_IsNotValid(MapButton *self)
{
    const char *level = gEngfuncs.pfnGetLevelName();
    if (!level) return TRUE;
    return strcmp(self->m_szMapName, level) != 0;
}

/* 1AF780: TeamOnlyCommandButton_IsNotValid */
int TeamOnlyCommandButton_IsNotValid(TeamOnlyCommandButton *self) { return g_iTeamNumber != self->m_iTeamNum; }

static inline CImageLabel *AddMark(void *button, const char *image)
{
    CImageLabel *label = malloc(0xD4);
    if (label) CImageLabel_Construct(label, image, 0, 0);
    V_Panel_setParent(label, button);
    return label;
}

/* 1AF7A0: ToggleCommandButton_Construct */
ToggleCommandButton *ToggleCommandButton_Construct(ToggleCommandButton *self, const char *cvarname, const char *text, int x, int y, int wide, int tall, byte flat)
{
    int textwide, texttall;
    CommandButton_Construct(self, text, x, y, wide, tall, FALSE, flat);
    self->vtbl = ToggleCommandButton_vtbl;
    self->vtblInputSignal = ToggleButton_InputSignal_vtbl;
    self->m_cvar = gEngfuncs.pfnGetCvarPointer(cvarname);
    self->pLabelOn = AddMark(self, "checked");       /* a mark behind the text */
    V_Panel_addInputSignal(self->pLabelOn, &self->vtblInputSignal);
    self->pLabelOff = AddMark(self, "unchecked");
    V_Panel_setEnabled(self->pLabelOff, TRUE);
    V_Panel_addInputSignal(self->pLabelOff, &self->vtblInputSignal);
    V_Image_getSize(self->_textImage, &textwide, &texttall);
    /* reposition */
    V_Panel_setPos(self->pLabelOn, textwide, (tall - V_Panel_getTall(self->pLabelOn)) / 2);
    V_Panel_setPos(self->pLabelOff, textwide, (tall - V_Panel_getTall(self->pLabelOff)) / 2);
    Label_setFgColor_Scheme((Label *)self, sc_primary1);     /* set text color to orange */
    return self;
}

/* 1AF960: ToggleButton_cursorExited (InputSignal) */
void ToggleButton_cursorExited(void ***self, Panel *panel) { CommandButton_cursorExited(ToggleButton_FromInputSignal(self)); }

/* 1AF990: ToggleCommandButton_paint */
void ToggleCommandButton_paint(ToggleCommandButton *self)
{
    if (!self->m_cvar) {
        V_Panel_setVisible(self->pLabelOff, FALSE);
        V_Panel_setVisible(self->pLabelOn, FALSE);
    } else if (self->m_cvar->value != 0) {
        V_Panel_setVisible(self->pLabelOff, FALSE);
        V_Panel_setVisible(self->pLabelOn, TRUE);
    } else {
        V_Panel_setVisible(self->pLabelOff, TRUE);
        V_Panel_setVisible(self->pLabelOn, FALSE);
    }
    CommandButton_paint(self);
}

/* 1AFA00: SpectToggleButton_Construct */
SpectToggleButton *SpectToggleButton_Construct(SpectToggleButton *self, const char *cvarname, const char *text, int x, int y, int wide, int tall, byte flat)
{
    int textwide, texttall;
    CommandButton_Construct(self, text, x, y, wide, tall, FALSE, flat);
    self->vtbl = SpectToggleButton_vtbl;
    self->vtblInputSignal = ToggleButton_InputSignal_vtbl;
    self->m_cvar = gEngfuncs.pfnGetCvarPointer(cvarname);
    self->pLabelOn = AddMark(self, "checked");
    V_Panel_addInputSignal(self->pLabelOn, &self->vtblInputSignal);
    V_Image_getSize(self->_textImage, &textwide, &texttall);
    V_Panel_setPos(self->pLabelOn, textwide, (tall - V_Panel_getTall(self->pLabelOn)) / 2);
    return self;
}

/* 1AFB00: ToggleButton_cursorEntered (InputSignal) */
void ToggleButton_cursorEntered(void ***self, Panel *panel) { CommandButton_cursorEntered(ToggleButton_FromInputSignal(self)); }

/* 1AFB50: ToggleButton_mousePressed (InputSignal) */
void ToggleButton_mousePressed(void ***self, int code, Panel *panel) { V_Button_doClick(ToggleButton_FromInputSignal(self)); }

/* 1AFB70: SpectButton_paintBackground */
void SpectButton_paintBackground(SpectButton *self)
{
    if (V_Button_isArmed(self)) {
        V_Panel_drawSetColor_RGBA(self, 143, 143, 54, 125);
        V_Panel_drawFilledRect(self, 5, 0, self->_size[0] - 5, self->_size[1]);
    }
}

/* 1AFBC0: SpectToggleButton_paint */
void SpectToggleButton_paint(SpectToggleButton *self)
{
    SetSpectatorColor(self);
    V_Panel_setVisible(self->pLabelOn, self->m_cvar && self->m_cvar->value != 0);
    Label_paint((Label *)self);
}
