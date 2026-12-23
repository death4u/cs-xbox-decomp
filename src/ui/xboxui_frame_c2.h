#ifndef XBOXUI_FRAME_C2_H
#define XBOXUI_FRAME_C2_H
/* xboxui_frame_c2.h - the menus at run time: the stack of open screens, the buttons, drawing */
#include "ingame_c2.h"
/* pieces lie around the middle of the screen like the slices of a pie; the stick points at one */
typedef struct {
    byte mayPick, mayPickNone;                  /* the button was released since the screen opened */
    byte active;
    int count;
    float firstAngle, sliceAngle;
} UIPie;
GLOBAL(UIPie, g_UIPie);                         /* 385410; followed by the picked piece (-1: none) and the stick */
#define g_iUIPickedPiece g_iUISelectedTexture
GLOBAL(float, g_UILeftStick[2]);                /* 552DD0: x, y */
GLOBAL(int, g_iUIOldButtons);                   /* 5523C4 */
GLOBAL(byte, g_bUIBlocksGame);                  /* 5523F0: the game gets no input */
GLOBAL(byte, g_bUIPausedGame);                  /* 552345: the pause comes from the menu */
GLOBAL(byte, g_bUIPrimaryAmmoDown); GLOBAL(byte, g_bUISecondaryAmmoDown);     /* 5523F8, 5523F7: triggers of the buy menu */
GLOBAL(byte, g_bUIButtonUpArmed);               /* 37ABA0: no command yet for this change of the buttons */
GLOBAL(int, g_iUIPassCodeLength);               /* 5523EC: 1 + digits so far; 0: not asked */
GLOBAL(int, g_iUIPassCode[4]);                  /* 526D60: button masks */
GLOBAL(byte, g_bUIDebug);                       /* 5523E0 */
GLOBAL(UIDialog *, g_pClosedBuyMenu);           /* 552348: the screen that was closed last */
GLOBAL(byte, g_x55234C);                        /* 55234C */
GLOBAL(byte, g_bInBuyZone);                     /* 552346 */
GLOBAL(int, g_iLocalMoney);                     /* 552C74 */
GLOBAL(int, g_iTrainingTeam);                   /* 548740 */
GLOBAL(byte, g_bTutorialBoughtPrimary); GLOBAL(byte, g_bTutorialBoughtAmmo); GLOBAL(byte, g_bTutorialBoughtEquipment);
GLOBAL(int, g_bEngineBusy);                     /* 5EF7C4: sv.paused */
GLOBAL(cvar_t, mp_dedicated_server);            /* 377720 */
GLOBAL(int, g_bLauncherUI);                     /* 551854 */
GLOBAL(int, g_bHasSuit);                        /* 552C94 */
#define g_GamePaused g_bEngineBusy
typedef struct { const char *name; int id, price, teams, m_x10, isPrimary, impulse; } UIBuyItem;
typedef void (*GetViewAnglesFn)(float *angles);
GLOBAL(GetViewAnglesFn, cl_pfnGetViewAngles);   /* 543170 */
GLOBAL(float, g_flAimYaw); GLOBAL(float, g_flAimPitch);                       /* 552C10, 552C14 */
enum { GAMETYPE_TRAINING = 2, GAMETYPE_SINGLEPLAYER, GAMETYPE_SYSTEMLINK, GAMETYPE_LIVE };
static inline int UI_IsLocalGame(void)
{
    return !g_fOnlineGame && !g_fLinkGame && (g_iGameMode == GAMETYPE_SINGLEPLAYER || g_iGameMode == GAMETYPE_TRAINING);
}
static inline void UITable_ResetSelection(UITable *table) { if (table && table->resetRow) table->selection = 0; }
static inline int UIDialog_IsType(const UIDialog *screen, const char *type) { return !stricmp(screen->menuType, type); }

UIDialog *UI_PopScreen(void);
void UI_CheckTutorial(void);
void UI_LeaveMenus(void);
void UI_ScaleToScreen(float *result, const float *point);
int UI_IsDialogOpen(const char *name);
void UI_OpenBuyMenu(void);
byte UI_CanBuy(const UIBuyItem *item);
byte UI_CanBuyAmmo(int slot);
byte UIPiece_IsGreyedOut(const UIPiece *piece);
const UIBuyItem *UI_FindBuyItem(const char *name);
void UI_CommandOfNoPiece(void); void UI_CommandOfPiece(void); void UI_HighlightPiece(void);
void UI_OpenTeamMenu(void);
void UI_UpdateClock(void);
void UIDialog_Draw(UIDialog *self);
void UIProfileList_ReadProfiles(UIProfileList *self);
void UIDialog_ResetProfileList(UIDialog *self);
void UIDialog_DrawProfileList(UIDialog *self);
void UIDialog_DrawStatusBox(UIDialog *self);
void UIDialog_ResetEditBox(UIDialog *self);
void UIDialog_ResetKeyboard(UIDialog *self);
void ForceFeedbackPlayer_StopAll(void *self);
void SoundSystem_Pause(SoundSystem *self, int categories);
void SoundSystem_Resume(SoundSystem *self, int categories);
#endif
