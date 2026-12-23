/* xboxui_client_c2.c - the menu client: loading and opening the screens, moving through their tables */
#include "xboxui_client_c2.h"
#include "ui_c2.h"

/* --- loaded images: their pixels are looked up by name in the export lists of the sound and texture packages */
typedef struct UITexture_s { char *name; int texture; struct UITexture_s *next; } UITexture;
typedef struct { void *data; char m_x4[0x28]; } UITextureData;
GLOBAL(UITexture *, g_pUITextures);             /* 552354 */
GLOBAL(UITextureData, g_UITextureData[]);       /* 452E24: gltextures[].data */
GLOBAL(byte, g_ExportPrecacheList[]);
void *ExportPrecacheList_Find(void *self, const char *name);

GLOBAL(int, g_LaunchSetting0);                  /* 5523B8: the maps of the content download are installed */
GLOBAL(int, g_LaunchSetting1);
GLOBAL(int, g_fOnlineGame); GLOBAL(int, g_fLinkGame);
GLOBAL(int, g_iUILiveSession);                  /* 525BE4 */
GLOBAL(int, g_bLauncherUI);                     /* 551854: the menus in front of the game */
GLOBAL(byte, g_bPlayerMapVoting);               /* 552492 */
GLOBAL(byte, g_PlayerMapVotes[21]);             /* 526FC0 */
GLOBAL(cvar_t, xbui_threshold);                 /* 37A910 */
void UI_StartClock(void);
void UI_ClearTextures(void);
typedef struct { byte map[0x20]; } LanguageMap;
GLOBAL(LanguageMap, g_LangNames);               /* 553850: std::map<int, std::string> */
CString *LanguageMap_Get(LanguageMap *self, const int *language);
void xbui_f(void);
void LiveAware_f(void);
void InGame_Root_Simulate_f(void);

/* 0D71E0: UI_FindDialog */
UIDialog *UI_FindDialog(const char *name)
{
    UIDialog *screen;
    for (screen = g_pScreens; screen; screen = screen->next)
        if (!stricmp(name, screen->name)) return screen;
    return NULL;
}

/* 0D7220: UI_FindOpenDialog */
UIDialog *UI_FindOpenDialog(const char *name)
{
    UIDialog *screen;
    for (screen = g_pActiveScreen; screen; screen = screen->below)
        if (!stricmp(name, screen->name)) return screen;
    return NULL;
}

/* 0D7260: UI_JoinTeam (presses the buttons of the team menu: the waits are for the menu to open) */
void UI_JoinTeam(int team)
{
    g_bXboxUILauncher = TRUE;
    switch (team) {
    case 1: ClientUI_Command("!slot1; wait; wait; wait; wait; wait; wait; wait; wait; wait; wait; wait; xbui open TeamSelect_T\n"); break;
    case 2: ClientUI_Command("!slot2; wait; wait; wait; wait; wait; wait; wait; wait; wait; wait; wait; xbui open TeamSelect_CT\n"); break;
    case 3: ClientUI_Command("!slot4\n"); break;
    default: UI_FatalError("XBoxUIClient_TeamSelectOverride : illegal team #%d\n", team); break;
    }
}

/* 0D72A0: UI_OpenScreen */
void UI_OpenScreen(const char *name, byte swap)
{
    UIDialog *screen;
    g_iUISelectedTexture = -1;
    screen = UI_FindDialog(name);
    if (!screen) return;
    if (!stricmp(screen->menuType, "spectator")) UI_CloseAll();
    if (g_flUITeamOverride > 0) {
        if (!stricmp(screen->menuType, "teamselectroot")) {
            UI_JoinTeam((int)g_flUITeamOverride);
            return;
        }
    } else if (g_iUITeamOverride > 0) {
        if (!stricmp(screen->menuType, "teamselectroot")) {
            UI_JoinTeam(g_iUITeamOverride);
            return;
        }
    }
    if (g_pPreviousScreen) UI_FreeScreenResources(g_pPreviousScreen->name);
    g_pPreviousScreen = g_pActiveScreen;
    if (g_pActiveScreen) {
        if (g_pActiveScreen->table && g_pActiveScreen->table->resetRow) g_pActiveScreen->table->selection = 0;
        UI_StorePlayerData();
    }
    if (!stricmp(screen->menuType, "superlauncher") || !stricmp(screen->menuType, "generic") || FStrEq(screen->menuType, "tutorial")) UI_PauseGame(TRUE);
    UI_LoadScreenResources(screen->name);
    UIDialog_LoadImages(screen);
    if (swap) UI_SwapScreen(screen);
    else UI_PushScreen(screen);
    UI_ScreenOpened();
}

static inline void UIImage_Load(UIImage *image)
{
    const UITexture *t;
    if (image->texture == -1 && (image->texture = UI_LoadTexture(image->name)) == -1) return;
    for (t = g_pUITextures; t && t->texture != image->texture; t = t->next) ;
    g_UITextureData[image->texture].data = ExportPrecacheList_Find(g_ExportPrecacheList, t ? t->name : NULL);
}

/* 0DA890: UIDialog_LoadImages */
void UIDialog_LoadImages(UIDialog *self)
{
    int i;
    for (i = 0; i < self->backgroundImageCount; i++)
        if (self->backgroundImages[i]->image) UIImage_Load(self->backgroundImages[i]->image);
    for (i = 0; i < self->cachedImageCount; i++) UIImage_Load(self->cachedImages[i]);
    for (i = 0; i < UISCREEN_SELECTBOXES; i++)
        if (self->selectBoxes[i]) UIImage_Load(self->selectBoxes[i]);
    for (i = 0; i < self->pieceCount; i++) {
        UIPiece *piece = self->pieces[i];
        if (piece->normal.name) UIImage_Load(&piece->normal);
        if (piece->highlight.name) UIImage_Load(&piece->highlight);
        if (piece->background) UIImage_Load(piece->background->image);
    }
    if (self->table)
        for (i = 0; i < UITable_RowCount(self->table); i++)
            if (self->table->rows.begin[i].highlightImage) UIImage_Load(self->table->rows.begin[i].highlightImage->image);
}

/* 0D74E0: UI_GetLanguageName */
CString *UI_GetLanguageName(CString *result)
{
    int language = GetLanguage_xb();
    const CString *name = LanguageMap_Get(&g_LangNames, &language);
    CString_Init(result);
    MStr_AssignSub(result, name, 0, ~0u);
    return result;
}

enum { VOTEMAP_INFERNO = 9, VOTEMAP_OFFICE = 13 };

/* 0D7710: XboxUI_Init (reads the menus; those for downloaded maps have files of their own) */
void XboxUI_Init(void)
{
    int maps;
    Cmd_AddCommand("xbui", xbui_f);
    Cmd_AddCommand("stuffPlayerDataToUI", UI_FetchPlayerData);
    Cmd_AddCommand("stuffUItoPlayerData", UI_StorePlayerData);
    Cmd_AddCommand("LiveAware", LiveAware_f);
    Cmd_AddCommand("InGame_Root_Simulate", InGame_Root_Simulate_f);
    Cvar_RegisterVariable(&xbui_threshold);
    if (g_fOnlineGame || g_fLinkGame || !g_iUILiveSession) {
        XCONTENT_FIND_DATA content;
        void *find = XFindFirstContent("T:\\", 0, &content);
        if (find != INVALID_HANDLE_VALUE_) {
            if (wcsstr(content.szDisplayName, u"Office")) g_LaunchSetting0 = 1;
            if (wcsstr(content.szDisplayName, u"Inferno")) g_LaunchSetting1 = 1;
            if (XFindNextContent(find, &content)) {
                if (wcsstr(content.szDisplayName, u"Office")) g_LaunchSetting0 = 1;
                if (wcsstr(content.szDisplayName, u"Inferno")) g_LaunchSetting1 = 1;
            }
            XFindClose(find);
        }
    }
    maps = (g_LaunchSetting0 ? 1 : 0) + (g_LaunchSetting1 ? 2 : 0);
    if (g_bLauncherUI) {
        static const char *const files[4] = { "FrontEndUI.txt", "FrontEndUI_CS.txt", "FrontEndUI_DE.txt", "FrontEndUI_CS_DE.txt" };
        UI_LoadScreens(files[maps]);
    } else {
        static const char *const files[4] = { "InGameUI.txt", "InGameUI_CS.txt", "InGameUI_DE.txt", "InGameUI_CS_DE.txt" };
        UI_LoadScreens(files[maps]);
    }
    if (g_bPlayerMapVoting) {                               /* the votes from before the level change */
        UITable *table = UI_FindDialog("PlayerMapVoting")->table;
        int all = (g_LaunchSetting0 && g_LaunchSetting1) || UITable_RowCount(table) == 21, i, row = 0;
        for (i = 0; i < 21; i++) {
            if (!all && ((i == VOTEMAP_INFERNO && !g_LaunchSetting1) || (i == VOTEMAP_OFFICE && !g_LaunchSetting0))) continue;
            table->rows.begin[row++].cells.begin[1].choice = g_PlayerMapVotes[i];
        }
    }
    g_pActiveScreen = NULL;
    UI_StartClock();
}

/* 0D7FB0: UI_FreeScreens */
void UI_FreeScreens(void)
{
    UI_CloseAll();
    while (g_pScreens) {
        UIDialog *screen = g_pScreens;
        g_pScreens = screen->next;
        UIDialog_Delete(screen);
    }
}

GLOBAL(const char *, g_pszUIFile);              /* 37AA90 */

/* 0D7FE0: UI_Restart */
void UI_Restart(void)
{
    if (g_pActiveScreen) UI_FreeScreenResources(g_pActiveScreen->name);
    if (g_pPreviousScreen && g_pPreviousScreen != g_pActiveScreen) UI_FreeScreenResources(g_pPreviousScreen->name);
    UI_FreeScreens();
    UI_ClearTextures();
    UI_LoadScreens(g_pszUIFile);
}

/* 0D8040: UI_PlayBuyFailure */
void UI_PlayBuyFailure(void)
{
    if (g_pActiveScreen && g_pActiveScreen->buyFailureSound) S_Play2D(g_pActiveScreen->buyFailureSound, 0);
}

/* 0D8360: UITable_MoveSelection (skips disabled rows; false if nothing changed) */
byte UITable_MoveSelection(int delta)
{
    UITable *table;
    int rows, visible, last, old, selection, first;
    if (!g_pActiveScreen) return FALSE;
    table = g_pActiveScreen->table;
    if (!table) return FALSE;
    rows = UITable_RowCount(table);
    UITable_GetVisibleRows(table, g_iUIFontHeight, table->textScale, &last, &visible);
    old = table->selection;
    selection = old + delta;
    first = table->firstVisible;
    if (table->verticalWrap && selection > rows - 1) selection = first = 0;
    else {
        int toEnd = selection > rows - 1;
        if (selection < 0) {
            if (table->verticalWrap) toEnd = TRUE;
            else {
                selection = first = 0;
                toEnd = selection > rows - 1;
            }
        }
        if (toEnd) {
            selection = rows > 0 ? rows - 1 : 0;
            first = selection - visible;
            if (first < 0) first = 0;
        }
    }
    if (selection - first > visible) {
        first = selection - visible;
        if (first < 0) first = 0;
    }
    if (selection < first) first = selection;
    if (selection == old) return FALSE;
    table->selection = selection;
    if (table->rows.begin[selection].flags & UIROW_DISABLED) {
        if (UITable_MoveSelection(delta)) return TRUE;
        table->selection = old;
        return FALSE;
    }
    table->firstVisible = first;
    return TRUE;
}

typedef struct SoundSystem_s SoundSystem;
GLOBAL(byte, g_553ED8[]);
#define g_SoundSystem ((SoundSystem *)g_553ED8)
void SoundSystem_SetVolume(SoundSystem *self, int category, byte volume);

/* the value (a number) of the chosen label in the second column */
static inline int UITable_GetSetting(const UITable *self, int row)
{
    const UICell *cell = &self->rows.begin[row].cells.begin[1];
    return atoi(CString_Text(&cell->values.begin[cell->choice]));
}

/* 0D84E0: UITable_PlayVolume (the volume of the selected row takes effect, with an example) */
void UITable_PlayVolume(UITable *self)
{
    static const struct { int category; const char *sound; } sounds[4] = { { 0, "ui_fx.wav" }, { 1, "ui_voice.wav" }, { 2, "ui_ambient.wav" }, { 4, "ui_music.wav" } };
    int volume;
    if ((unsigned)self->selection >= (unsigned)UITable_RowCount(self) || UIRow_CellCount(&self->rows.begin[self->selection]) <= 1) return;
    volume = UITable_GetSetting(self, self->selection);
    if (self->selection > 3) return;
    SoundSystem_SetVolume(g_SoundSystem, sounds[self->selection].category, volume);
    S_Play2D(sounds[self->selection].sound, 0);
}

/* --- the settings of the profile in the menus */

/* 0DB6D0: UICell_FindValue */
int UICell_FindValue(const UICell *self, int number)
{
    char text[16];
    const CString *value;
    int i = 0;
    _itoa(number, text, 10);
    for (value = self->values.begin; value != self->values.end; value++, i++)
        if (FStrEq(text, CString_Text(value))) return i;
    return 0;
}

static inline void UITable_SetSetting(UITable *self, int row, signed char value)
{
    UICell *cell = &self->rows.begin[row].cells.begin[1];
    cell->choice = UICell_FindValue(cell, value);
}

static inline int UI_IsPlayerMapVoting(const UIDialog *screen) { return FStrEq(screen->name, "PlayerMapVoting"); }
GLOBAL(byte, g_bUIShakeText);                   /* 552048 */
GLOBAL(byte, g_bFastLookEnabled);               /* 380920 */
void SoundSystem_ShowSoundtracks(SoundSystem *self);

/* 0DAD40: UI_StorePlayerData */
void UI_StorePlayerData(void)
{
    byte choices[UIPROFILE_CHOICES];
    UIDialog *screen;
    UITable *table;
    UIProfile *profile = &g_ProfileState;
    int count = 1, i, k;
    if (!g_bUIHasPlayerData) return;
    memset(choices, 0, sizeof(choices));                    /* not cleared in the original */
    SoundSystem_ShowSoundtracks(g_SoundSystem);
    g_bUIShakeText = !wcscmp(u"!!UNDONE!!", profile->name);
    for (screen = g_pScreens; screen; screen = screen->next) {
        if (!screen->table || UI_IsPlayerMapVoting(screen)) continue;
        for (i = 0; i < UITable_RowCount(screen->table); i++) {
            const UIRow *row = &screen->table->rows.begin[i];
            for (k = 0; k < UIRow_CellCount(row); k++)
                if (UICell_ChoiceCount(&row->cells.begin[k]) > 1) choices[count++] = row->cells.begin[k].choice;
        }
    }
    choices[0] = count;
    if (g_bLauncherUI) {
        memcpy(profile->menuChoices, choices, sizeof(choices));
        table = UI_FindDialog("SuperLauncher_Sound")->table;
        profile->soundtrackMenu = UITable_GetSetting(table, 5);
        profile->soundtrackGame = UITable_GetSetting(table, 6);
        profile->effectsVolume = UITable_GetSetting(table, 0);
        profile->musicVolume = UITable_GetSetting(table, 3);
        profile->voiceVolume = UITable_GetSetting(table, 1);
        profile->soundRow4 = UITable_GetSetting(table, 4);
        profile->ambientVolume = UITable_GetSetting(table, 2);
        table = UI_FindDialog("SuperLauncher_OnlineOptions")->table;
        profile->online[0] = UITable_GetSetting(table, 1);
        profile->online[1] = UITable_GetSetting(table, 2);
        profile->online[2] = UITable_GetSetting(table, 0);
        profile->online[3] = UITable_GetSetting(table, 3);
        table = UI_FindDialog("SuperLauncher_ControllerOptions")->table;
        for (i = 0; i < 5; i++) profile->controller[i] = UITable_GetSetting(table, i);
        profile->showHints = UITable_GetSetting(table, 5);
        table = UI_FindDialog("SuperLauncher_ControllerSetup")->table;
        profile->stickLayout = UITable_GetSetting(table, 0);
        profile->buttonLayout = UITable_GetSetting(table, 1);
    } else {
        memcpy(profile->gameMenuChoices, choices, sizeof(choices));
        table = UI_FindDialog("InGame_OnlineOptions")->table;
        profile->online[0] = UITable_GetSetting(table, 1);
        profile->online[1] = UITable_GetSetting(table, 2);
        profile->online[2] = UITable_GetSetting(table, 0);
        profile->online[3] = UITable_GetSetting(table, 3);
        table = UI_FindDialog("InGame_ControllerOptions")->table;
        for (i = 0; i < 5; i++) profile->controller[i] = UITable_GetSetting(table, i);
        profile->showHints = UITable_GetSetting(table, 7);
        profile->stickLayout = UITable_GetSetting(table, 5);
        profile->buttonLayout = UITable_GetSetting(table, 6);
        UI_SendShowHints();
    }
    g_bFastLookEnabled = profile->controller[2] != 0;
    if (g_bProfileLoaded) Profile_Save(profile);
}

/* 0DB770: UI_FetchPlayerData */
void UI_FetchPlayerData(void)
{
    UIDialog *screen;
    UITable *table;
    const UIProfile *profile = &g_ProfileState;
    const signed char *choices;
    int i, k;
    g_bUIHasPlayerData = TRUE;
    SoundSystem_ShowSoundtracks(g_SoundSystem);
    g_bUIShakeText = !wcscmp(u"!!UNDONE!!", profile->name);
    choices = (const signed char *)(g_bLauncherUI ? profile->menuChoices : profile->gameMenuChoices);
    if (choices[0]) {
        int count = 1;
        for (screen = g_pScreens; screen; screen = screen->next) {
            if (!screen->table || UI_IsPlayerMapVoting(screen)) continue;
            for (i = 0; i < UITable_RowCount(screen->table); i++) {
                const UIRow *row = &screen->table->rows.begin[i];
                for (k = 0; k < UIRow_CellCount(row); k++)
                    if (UICell_ChoiceCount(&row->cells.begin[k]) > 1) count++;
            }
        }
        if (choices[0] == count) {                          /* else the menus have changed since */
            count = 1;
            for (screen = g_pScreens; screen; screen = screen->next) {
                if (!screen->table || UI_IsPlayerMapVoting(screen)) continue;
                for (i = 0; i < UITable_RowCount(screen->table); i++) {
                    const UIRow *row = &screen->table->rows.begin[i];
                    for (k = 0; k < UIRow_CellCount(row); k++)
                        if (UICell_ChoiceCount(&row->cells.begin[k]) > 1) row->cells.begin[k].choice = choices[count++];
                }
            }
        }
    }
    if (g_bLauncherUI) {
        table = UI_FindDialog("SuperLauncher_Sound")->table;
        UITable_SetSetting(table, 5, profile->soundtrackMenu);
        UITable_SetSetting(table, 6, profile->soundtrackGame);
        UITable_SetSetting(table, 0, profile->effectsVolume);
        UITable_SetSetting(table, 2, profile->ambientVolume);
        UITable_SetSetting(table, 3, profile->musicVolume);
        UITable_SetSetting(table, 1, profile->voiceVolume);
        UITable_SetSetting(table, 4, profile->soundRow4);
        table = UI_FindDialog("SuperLauncher_OnlineOptions")->table;
        UITable_SetSetting(table, 1, profile->online[0]);
        UITable_SetSetting(table, 2, profile->online[1]);
        UITable_SetSetting(table, 3, profile->online[3]);
        UITable_SetSetting(table, 0, profile->online[2]);
        table = UI_FindDialog("SuperLauncher_ControllerOptions")->table;
        for (i = 0; i < 5; i++) UITable_SetSetting(table, i, profile->controller[i]);
        UITable_SetSetting(table, 5, profile->showHints);
        table = UI_FindDialog("SuperLauncher_ControllerSetup")->table;
        UITable_SetSetting(table, 0, profile->stickLayout);
        UITable_SetSetting(table, 1, profile->buttonLayout);
    } else {
        table = UI_FindDialog("InGame_OnlineOptions")->table;
        UITable_SetSetting(table, 1, profile->online[0]);
        UITable_SetSetting(table, 2, profile->online[1]);
        UITable_SetSetting(table, 3, profile->online[3]);
        UITable_SetSetting(table, 0, profile->online[2]);
        table = UI_FindDialog("InGame_ControllerOptions")->table;
        for (i = 0; i < 5; i++) UITable_SetSetting(table, i, profile->controller[i]);
        UITable_SetSetting(table, 5, profile->stickLayout);
        UITable_SetSetting(table, 6, profile->buttonLayout);
        UITable_SetSetting(table, 7, profile->showHints);
    }
    g_bFastLookEnabled = profile->controller[2] != 0;
}

typedef struct { int allowoverflow, overflowed; byte *data; int maxsize, cursize; } UINetBuffer;
GLOBAL(UINetBuffer, cls_netchan_message);       /* 781344 */
GLOBAL(char, cls_userinfo[256]);                /* 785148 */
GLOBAL(int, g_iGameMode);
void *SZ_GetSpace(void *buffer, int length);
void MSG_WriteString(void *buffer, const char *text);
void Info_SetValueForStarKey(char *info, const char *key, const char *value, int size);
char *va(const char *format, ...);
CBaseEntity *CBaseEntity_InstanceEdict(edict_t *pent);
enum { clc_stringcmd = 3, UI_GAMEMODE_TRAINING = 2 };

static inline CBasePlayer *UI_LocalPlayer(void)
{
    edict_t *ed;
    if (!gpGlobals || gpGlobals->maxClients < 1) return NULL;
    ed = g_engfuncs.pfnPEntityOfEntIndex(1);
    return ed && !ed->free ? (CBasePlayer *)CBaseEntity_InstanceEdict(ed) : NULL;
}

/* 0DBE70: UI_SendShowHints (user info key _ah: automatic help) */
void UI_SendShowHints(void)
{
    byte show;
    CBasePlayer *player;
    if (!cls_netchan_message.data) return;
    *(byte *)SZ_GetSpace(&cls_netchan_message, 1) = clc_stringcmd;
    show = (g_fOnlineGame || g_fLinkGame || g_iGameMode != UI_GAMEMODE_TRAINING) && g_ProfileState.showHints;
    player = UI_LocalPlayer();
    if (player) player->m_bShowHints = show;
    Info_SetValueForStarKey(cls_userinfo, "_ah", show ? "1" : "0", 256);
    MSG_WriteString(&cls_netchan_message, va(show ? "setinfo \"_ah\" \"1\"\n" : "setinfo \"_ah\" \"0\"\n"));
}

/* 0DEB20: UIFont_ConstructNamed */
UIFont *UIFont_ConstructNamed(UIFont *self, const char *name, const char *size)
{
    char path[1024];
    CXBFont_Construct(self);
    sprintf(path, "d:\\media\\fonts\\%s_%s.xpr", name, size);
    CXBFont_Create(self, path, 0);
    return self;
}

/* 0DEBC0: UI_DrawText */
void UI_DrawText(const WString *text, UIFont *font, float x, float y, UIColor color, float scaleX, float scaleY, int flags, float maxWidth)
{
    unsigned argb = (int)(color.alpha * 255) << 8;
    argb = (argb | (int)(color.red * 255)) << 8;
    argb = (argb | (int)(color.green * 255)) << 8;
    argb |= (int)(color.blue * 255);
    font->scaleX = scaleX;
    font->scaleY = scaleY;
    Font_DrawText(font, x, y, argb, WString_Text(text), flags, maxWidth);
    font->scaleX = 1;
    font->scaleY = 1;
}
