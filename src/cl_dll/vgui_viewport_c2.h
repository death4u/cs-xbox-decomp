#ifndef VGUI_VIEWPORT_C2_H
#define VGUI_VIEWPORT_C2_H
/* vgui_viewport_c2.h - the windows of the client DLL: gViewPort, the command menus (commandmenu.txt) and their buttons
 * (hlsdk cl_dll/vgui_TeamFortressViewport.h).  The class layouts are in src/dlls/fields_c23.txt. */
#include "hud_c2.h"
#include "../ui/vgui_c2.h"
#define MAX_MENUS 50
#define MAX_BUTTONS 100
#define MAX_BUTTON_SIZE 32
#define MAX_COMMAND_SIZE 256
#define MAX_MAPNAME 256
#define MAX_TEAMNAME_SIZE 64
enum { MENU_TEAM = 2, MENU_CLASS, MENU_MAPBRIEFING, MENU_INTRO, MENU_CLASSHELP, MENU_CLASSHELP2, MENU_REPEATHELP, MENU_SPECHELP };
enum { SHOW_MAPBRIEFING = 1, SHOW_CLASSDESC, SHOW_MOTD, SHOW_SPECHELP };
/* the classes of Team Fortress; Counter-Strike has their buttons, but does not use them */
enum { PC_UNDEFINED, PC_SCOUT, PC_SNIPER, PC_SOLDIER, PC_DEMOMAN, PC_MEDIC, PC_HVYWEAP, PC_PYRO, PC_SPY, PC_ENGINEER, PC_RANDOM, PC_CIVILIAN };
_Static_assert(sizeof(Button) == 0xF0 && sizeof(CommandButton) == 0x130 && sizeof(CCommandMenu) == 0x26C && sizeof(CMenuPanel) == 0xD4 && sizeof(CounterStrikeViewport) == 0xA84
    && sizeof(ToggleCommandButton) == 0x140 && sizeof(SpectToggleButton) == 0x13C && sizeof(MapButton) == 0x230 && sizeof(SpectatorPanel) == 0x100, "viewport classes");
/* places on a screen of 544 x 408 with a border of 24 and 17 */
static inline int XRES(float x) { return (int)((xreal)x * (544.0f / (xreal)(unsigned)g_iScreenWidth) + 24.5f); }
static inline int YRES(float y) { return (int)((xreal)y * (408.0f / (xreal)(unsigned)g_iScreenHeight) + 17.5f); }
#define BUTTON_SIZE_Y YRES(30)
#define CMENU_SIZE_X XRES(160)
/* the toggle buttons are input signals as well, as their second base */
#define ToggleButton_FromInputSignal(p) ((CommandButton *)((char *)(p) - __builtin_offsetof(ToggleCommandButton, vtblInputSignal)))
#define Label_setTextf(label, ...) ((void (*)(void *, const char *, ...))(*(void ***)(label))[128])(label, __VA_ARGS__)
/* action and input signals */
typedef struct { void **vtbl; char m_pszCommand[MAX_COMMAND_SIZE]; int m_iCloseVGUIMenu; } CMenuHandler_StringCommand;
typedef struct { void **vtbl; char m_szplayer[MAX_COMMAND_SIZE]; } CMenuHandler_SpectateFollow;
typedef struct { void **vtbl; int m_iState; } CMenuHandler_TextWindow;
typedef struct { void **vtbl; cvar_t *m_cvar; int m_x8; } CMenuHandler_ToggleCvar;
typedef struct { void **vtbl; CCommandMenu *m_pSubMenu; Button *m_pButton; } CMenuHandler_PopupSubMenuInput;
typedef struct { void **vtbl; Button *m_pButton; CommandButton *m_pCommandButton; } CHandler_CommandButtonHighlight;
_Static_assert(sizeof(CMenuHandler_StringCommand) == 0x108 && sizeof(CMenuHandler_SpectateFollow) == 0x104, "signals");
GLOBAL(void *, CommandButton_vtbl[]);        /* 364730 */
GLOBAL(void *, SpectButton_vtbl[]);          /* 35F578 */
GLOBAL(void *, ClassButton_vtbl[]);          /* 3601A0 */
GLOBAL(void *, TeamButton_vtbl[]);           /* 35FF38 */
GLOBAL(void *, FeignButton_vtbl[]);          /* 360FE0 */
GLOBAL(void *, SpectateButton_vtbl[]);       /* 35FAA8 */
GLOBAL(void *, DisguiseButton_vtbl[]);       /* 35F308 */
GLOBAL(void *, DetpackButton_vtbl[]);        /* 360D78 */
GLOBAL(void *, BuildButton_vtbl[]);          /* 360438 */
GLOBAL(void *, MapButton_vtbl[]);            /* 361250 */
GLOBAL(void *, TeamOnlyCommandButton_vtbl[]);        /* 3608A0 */
GLOBAL(void *, ToggleCommandButton_vtbl[]);  /* 35F810 */
GLOBAL(void *, SpectToggleButton_vtbl[]);    /* 360B10 */
GLOBAL(void *, ToggleButton_InputSignal_vtbl[]);     /* 35F7E0: both kinds */
GLOBAL(void *, CCommandMenu_vtbl[]);         /* 3606A0 */
GLOBAL(void *, CounterStrikeViewport_vtbl[]);        /* 35FD10 */
GLOBAL(void *, SpectatorPanel_vtbl[]);       /* 363F48 */
GLOBAL(void *, CMenuHandler_StringCommand_vtbl[]);   /* 35FA78 */
GLOBAL(void *, CMenuHandler_StringCommandWatch_vtbl[]);      /* 361248 */
GLOBAL(void *, CMenuHandler_StringCommandClassSelect_vtbl[]);        /* 360B08 */
GLOBAL(void *, CMenuHandler_SpectateFollow_vtbl[]);  /* 3614B8 */
GLOBAL(void *, CMenuHandler_TextWindow_vtbl[]);      /* 35F574 */
GLOBAL(void *, CMenuHandler_ToggleCvar_vtbl[]);      /* 35F570 */
GLOBAL(void *, CMenuHandler_PopupSubMenuInput_vtbl[]);       /* 360408 */
GLOBAL(void *, CHandler_CommandButtonHighlight_vtbl[]);      /* 35FA7C */
GLOBAL(void *, CViewPortInputHandler_vtbl[]);        /* 35FF0C */
GLOBAL(int, g_iPlayerClass);                 /* 54873C */
GLOBAL(const char *const, sTFClasses[]);      /* 380BCC */
GLOBAL(const char *const, sLocalisedClasses[]);      /* 380BF8 */
GLOBAL(const char *const, sTFClassSelection[]);      /* 380C28 */
GLOBAL(char, g_szLocalisedText[1024]);
int stricmp(const char *, const char *); int strcmp(const char *, const char *); int strncmp(const char *, const char *, unsigned); char *strcpy(char *, const char *);
int atoi(const char *);
void SetLocalisedText(const char *msg, char *dst_buffer, int buffer_size); char *BufferedLocaliseText(const char *msg);
/* vgui: Button; the parameters x, y, wide, tall as in hlsdk */
Button *Button_Construct(void *self, const char *text, int x, int y, int wide, int tall);
/* vgui_CustomObjects.cpp */
CommandButton *CommandButton_Construct_NoFlat(void *self, const char *text, int x, int y, int wide, int tall, byte bNoHighlight);
CommandButton *CommandButton_Construct_Class(void *self, int iPlayerClass, const char *text, int x, int y, int wide, int tall, byte bFlat);
CommandButton *CommandButton_Construct(void *self, const char *text, int x, int y, int wide, int tall, byte bNoHighlight, byte bFlat);
void CommandButton_init(void *self); void CommandButton_RecalculateText(void *self); void CommandButton_paint(void *self); void CommandButton_cursorEntered(void *self);
CImageLabel *CImageLabel_Construct(void *self, const char *pImageName, int x, int y);
void Label_paint(Label *self); void Label_setFgColor_Scheme(Label *self, int sc);
static inline void CommandButton_setBoundKey(CommandButton *self, char boundKey) { self->m_cBoundKey = boundKey; CommandButton_RecalculateText(self); }
/* vgui_buttons_c2.c */
SpectButton *SpectButton_Construct(SpectButton *self, const char *text, int x, int y, int wide, int tall);
ClassButton *ClassButton_Construct(ClassButton *self, int iPlayerClass, const char *text, int x, int y, int wide, int tall, byte bNoHighlight);
FeignButton *FeignButton_Construct(FeignButton *self, int iState, const char *text, int x, int y, int wide, int tall);
DisguiseButton *DisguiseButton_Construct(DisguiseButton *self, int iValidTeamNumsBits, const char *text, int x, int y, int wide, int tall);
DetpackButton *DetpackButton_Construct(DetpackButton *self, int iState, const char *text, int x, int y, int wide, int tall);
BuildButton *BuildButton_Construct(BuildButton *self, int iState, int iData, const char *text, int x, int y, int wide, int tall);
ToggleCommandButton *ToggleCommandButton_Construct(ToggleCommandButton *self, const char *cvarname, const char *text, int x, int y, int wide, int tall, byte flat);
SpectToggleButton *SpectToggleButton_Construct(SpectToggleButton *self, const char *cvarname, const char *text, int x, int y, int wide, int tall, byte flat);
CMenuHandler_StringCommand *CMenuHandler_StringCommand_Construct(CMenuHandler_StringCommand *self, const char *pszCommand);
static inline void *new_StringCommand(const char *command) { void *p = malloc(sizeof(CMenuHandler_StringCommand)); return p ? CMenuHandler_StringCommand_Construct(p, command) : NULL; }
static inline void *new_PopupSubMenuInput(void *pButton, CCommandMenu *pMenu)
{
    CMenuHandler_PopupSubMenuInput *p = malloc(sizeof(*p));
    if (p) { p->vtbl = CMenuHandler_PopupSubMenuInput_vtbl; p->m_pSubMenu = pMenu; p->m_pButton = pButton; }
    return p;
}
static inline void *new_TextWindow(int iState)
{
    CMenuHandler_TextWindow *p = malloc(sizeof(*p));
    if (p) { p->vtbl = CMenuHandler_TextWindow_vtbl; p->m_iState = iState; }
    return p;
}
/* vgui_command_menu_c2.c */
CCommandMenu *CCommandMenu_Construct(CCommandMenu *self, CCommandMenu *pParentMenu, int iDirection, int x, int y, int wide, int tall);
void CCommandMenu_AddButton(CCommandMenu *self, CommandButton *pButton);
byte CCommandMenu_KeyInput(CCommandMenu *self, int keyNum);
void CCommandMenu_ClearButtonsOfArmedState(CCommandMenu *self);
CommandButton *CCommandMenu_FindButtonWithSubmenu(CCommandMenu *self, CCommandMenu *pSubMenu);
byte CCommandMenu_RecalculateVisibles(CCommandMenu *self, int iYOffset, byte bHideAll);
void CCommandMenu_RecalculatePositions(CCommandMenu *self, int iYOffset);
void CCommandMenu_MakeVisible(CCommandMenu *self);
void CMenuPanel_SetNextMenu(CMenuPanel *self, CMenuPanel *pNextPanel);
/* vgui_viewport_c2.c */
CCommandMenu *CounterStrikeViewport_CreateSubMenu(CounterStrikeViewport *self, CommandButton *pButton, CCommandMenu *pParentMenu, int iYOffset);
void CounterStrikeViewport_Initialize(CounterStrikeViewport *self);
int CounterStrikeViewport_CreateCommandMenu(CounterStrikeViewport *self, const char *menuFile, int direction, int yOffset, int flatDesign, float flButtonSizeX, float flButtonSizeY, int xOffset);
CCommandMenu *CounterStrikeViewport_CreateDisguiseSubmenu(CounterStrikeViewport *self, CommandButton *pButton, CCommandMenu *pParentMenu, const char *commandText, int iYOffset);
CommandButton *CounterStrikeViewport_CreateCustomButton(CounterStrikeViewport *self, const char *pButtonText, const char *pButtonName, int iYOffset);
void CounterStrikeViewport_HideCommandMenu(CounterStrikeViewport *self);
void CounterStrikeViewport_SetCurrentCommandMenu(CounterStrikeViewport *self, CCommandMenu *pNewMenu);
void CounterStrikeViewport_UpdateCommandMenu(CounterStrikeViewport *self, int menuIndex);
void CounterStrikeViewport_UpdatePlayerMenu(CounterStrikeViewport *self, int menuIndex);
void CounterStrikeViewport_CreateScoreBoard(CounterStrikeViewport *self); void CounterStrikeViewport_CreateSpectatorMenu(CounterStrikeViewport *self);
CMenuPanel *CounterStrikeViewport_CreateTextWindow(CounterStrikeViewport *self, int iTextToShow);
void CounterStrikeViewport_HideVGUIMenu(CounterStrikeViewport *self); void CounterStrikeViewport_HideTopMenu(CounterStrikeViewport *self);
void CounterStrikeViewport_ShowVGUIMenu(CounterStrikeViewport *self, int iMenu); void CounterStrikeViewport_UpdateSpectatorPanel(CounterStrikeViewport *self);
void CounterStrikeViewport_GetAllPlayersInfo(CounterStrikeViewport *self); byte CounterStrikeViewport_SlotInput(CounterStrikeViewport *self, int iSlot);
#endif
