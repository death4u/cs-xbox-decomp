/* xboxui_commands_c2.c - the sub-commands of the console command "xbui" (g_UICommands): buttons of the menus run them */
#include "xboxui_client_c2.h"
#include "ui_c2.h"
typedef struct { const char *name; void (*function)(void); } UICommand;
GLOBAL(const UICommand, g_UICommands[]);        /* 37A928; ends with a NULL */
GLOBAL(byte, g_bUIDebug);                       /* 5523E0 */
GLOBAL(int, g_iUIPassCodeLength);
GLOBAL(int, g_iUIPassCode[4]);                  /* 526D60 */
GLOBAL(byte, g_bTutorialBoughtPrimary); GLOBAL(byte, g_bTutorialBoughtEquipment);

void UI_OpenBuyMenu(void);
void UI_ShowMainMenu(void);
void UI_CloseScreen(const char *button);
void UI_DelayCommand(const char *command);
void UITable_PlayVolume(UITable *self);
void UI_FreeScreens(void);
void UI_Restart(void);
void UI_PlayBuyFailure(void);

/* 0D7450: xbui_f */
void xbui_f(void)
{
    int i;
    if (Cmd_Argc() == 1) return;
    for (i = 0; g_UICommands[i].name; i++)
        if (!stricmp(g_UICommands[i].name, Cmd_Argv(1))) {
            g_UICommands[i].function();
            return;
        }
}

/* --- open, back, list ... */

/* 0D9440: XUICmd_Open */
void XUICmd_Open(void)
{
    if (Cmd_Argc() == 2) return;
    UI_OpenScreen(Cmd_Argv(2), FALSE);
}

/* 0D9490: XUICmd_SilentOpen */
void XUICmd_SilentOpen(void)
{
    g_bUIOpenSound = FALSE;
    XUICmd_Open();
    g_bUIOpenSound = TRUE;
}

/* 0D94B0: XUICmd_Swap */
void XUICmd_Swap(void)
{
    if (Cmd_Argc() == 2) return;
    UI_OpenScreen(Cmd_Argv(2), TRUE);
}

/* 0D9500: XUICmd_Back */
void XUICmd_Back(void) { UI_CloseScreen(Cmd_Argv(2)); }

/* 0D93B0: XUICmd_List (the messages have been removed) */
void XUICmd_List(void)
{
    const UIDialog *screen;
    if (Cmd_Argc() == 3 && UI_FindDialog(Cmd_Argv(2))) return;
    for (screen = g_pScreens; screen; screen = screen->next) ;
}

/* 0D9410: XUICmd_Stack (the messages have been removed) */
void XUICmd_Stack(void)
{
    const UIDialog *screen;
    if (Cmd_Argc() != 2) return;
    for (screen = g_pActiveScreen; screen; screen = screen->below) ;
}

/* 0D9550: XUICmd_Restart */
void XUICmd_Restart(void) { UI_Restart(); }

/* 0D81D0: XUICmd_Exit */
void XUICmd_Exit(void) { UI_CloseAll(); }

/* 0D81E0: XUICmd_Debug */
void XUICmd_Debug(void) { g_bUIDebug = !g_bUIDebug; }

/* 0D8250: XUICmd_MainMenu */
void XUICmd_MainMenu(void) { UI_ShowMainMenu(); }

/* 0D8260: XUICmd_DelayedCommand (runs the rest of the line once the menus are closed) */
void XUICmd_DelayedCommand(void)
{
    char command[1024] = "";
    int count = Cmd_Argc(), i;
    if (count < 3) return;
    for (i = 2; i < count; i++) {
        const char *word = Cmd_Argv(i);
        strcpy_(command + strlen_(command), word);
        strcpy_(command + strlen_(command), " ");
    }
    strcpy_(command + strlen_(command), "\n");
    UI_DelayCommand(command);
}

/* 0D8750: XUICmd_SetAppearance (does nothing any more) */
void XUICmd_SetAppearance(void)
{
    if (Cmd_Argc() < 3) return;
    atoi(Cmd_Argv(2));
}

/* 0D87B0: XUICmd_EnterPassCode */
void XUICmd_EnterPassCode(void)
{
    int i;
    g_iUIPassCodeLength = 1;
    for (i = 0; i < 4; i++) g_iUIPassCode[i] = 0;
}

/* --- the buy menu */

/* 0D81F0: XUICmd_BuyMenu */
void XUICmd_BuyMenu(void) { UI_OpenBuyMenu(); }

typedef struct { const char *name; int m_x4, price, teams, m_x10, isPrimary, impulse; } UIBuyItem;
GLOBAL(const UIBuyItem, g_BuyItems[]);          /* 37ABA8; ends with a NULL */
byte UI_CanBuy(const UIBuyItem *item);

/* 0DEC60: UI_FindBuyItem */
const UIBuyItem *UI_FindBuyItem(const char *name)
{
    int i;
    for (i = 0; g_BuyItems[i].name; i++)
        if (!stricmp(g_BuyItems[i].name, name)) return &g_BuyItems[i];
    return NULL;
}

/* 0D8060: UI_Buy */
void UI_Buy(const char *name)
{
    char command[1024];
    const UIBuyItem *item;
    if (!g_pActiveScreen || !g_pActiveScreen->menuType || stricmp(g_pActiveScreen->menuType, "buymenu")) return;
    item = UI_FindBuyItem(name);
    if (!item) {
        UI_FatalError("Attempted to buy non-existent item \"%s\"\n", name);
        return;
    }
    if (!UI_CanBuy(item)) {
        UI_PlayBuyFailure();
        return;
    }
    if (item->isPrimary == 1) g_bTutorialBoughtPrimary = TRUE;
    if (FStrEq(name, "item_kevlar") || FStrEq(name, "item_assaultsuit")) g_bTutorialBoughtEquipment = TRUE;
    item = UI_FindBuyItem(name);
    sprintf(command, "impulse %d\n", item ? item->impulse : 0);
    Cbuf_AddText(command);
    Cbuf_AddText("xbui back\n");
}

/* 0D8180: XUICmd_Buy */
void XUICmd_Buy(void)
{
    if (Cmd_Argc() == 2) return;
    UI_Buy(Cmd_Argv(2));
}

/* 0D8200: XUICmd_CanBuy (impulse 53: the game opens the buy menu if the player may buy) */
void XUICmd_CanBuy(void)
{
    char command[1024];
    sprintf(command, "impulse %d\n", 53);
    Cbuf_AddText(command);
}

/* --- tables */
static inline UITable *UI_ActiveTable(void) { return g_pActiveScreen ? g_pActiveScreen->table : NULL; }

/* 0D8480: XUICmd_TableMoveUp */
void XUICmd_TableMoveUp(void) { UITable_MoveSelection(-1); }

/* 0D8490: XUICmd_TableMoveDown */
void XUICmd_TableMoveDown(void) { UITable_MoveSelection(1); }

/* 0D84A0: XUICmd_TableIncreaseValue */
void XUICmd_TableIncreaseValue(void)
{
    UITable *table = UI_ActiveTable();
    if (table) UITable_NextChoice(table, table->selection);
}

/* 0D84C0: XUICmd_TableDecreaseValue */
void XUICmd_TableDecreaseValue(void)
{
    UITable *table = UI_ActiveTable();
    if (table) UITable_PreviousChoice(table, table->selection);
}

/* 0D8630: XUICmd_SoundTableIncreaseValue */
void XUICmd_SoundTableIncreaseValue(void)
{
    UITable *table = UI_ActiveTable();
    if (!table) return;
    UITable_NextChoice(table, table->selection);
    UITable_PlayVolume(table);
}

/* 0D8660: XUICmd_SoundTableDecreaseValue */
void XUICmd_SoundTableDecreaseValue(void)
{
    UITable *table = UI_ActiveTable();
    if (!table) return;
    UITable_PreviousChoice(table, table->selection);
    UITable_PlayVolume(table);
}

/* 0D8690: XUICmd_TableIncreaseFontSize */
void XUICmd_TableIncreaseFontSize(void)
{
    if (g_pActiveScreen) g_flUITextScale = g_flUITextScale + 0.01f;
}

/* 0D86B0: XUICmd_TableDecreaseFontSize */
void XUICmd_TableDecreaseFontSize(void)
{
    xreal scale;
    if (!g_pActiveScreen) return;
    scale = (xreal)g_flUITextScale - 0.01f;
    g_flUITextScale = scale;
    if (scale < 0.1f) g_flUITextScale = 0.1f;
}

static inline void UI_ToggleRowFlag(int flag)
{
    UITable *table = UI_ActiveTable();
    if (table && table->selection >= 0) table->rows.begin[table->selection].flags ^= flag;
}

/* 0D86F0: XUICmd_TableToggleRowDisable */
void XUICmd_TableToggleRowDisable(void) { UI_ToggleRowFlag(UIROW_DISABLED); }

/* 0D8720: XUICmd_TableToggleRowHighlight */
void XUICmd_TableToggleRowHighlight(void) { UI_ToggleRowFlag(UIROW_HIDDEN); }

/* 0D87E0: XUICmd_RowSelect */
void XUICmd_RowSelect(void)
{
    UITable *table = UI_ActiveTable();
    if (table) ClientUI_Command(table->rows.begin[table->selection].command);
}

/* --- free space on the hard disk, in blocks of 16 KB */
static inline unsigned UI_FreeBlocks(void)
{
    unsigned long long available;
    GetDiskFreeSpaceExA("T:\\", &available, NULL, NULL);
    return available >> 14;
}

/* 0D8810: UI_LaunchDashboard (its memory screen, to free so many blocks more) */
void UI_LaunchDashboard(int blocks)
{
    LD_LAUNCH_DASHBOARD launch;
    memset(launch.Reserved, 0, sizeof(launch.Reserved));
    launch.dwReason = XLD_LAUNCH_DASHBOARD_MEMORY;
    launch.dwContext = 0;
    launch.dwParameter1 = 'T';
    launch.dwParameter2 = UI_FreeBlocks() + blocks;
    XLaunchNewImageA(NULL, &launch);
}

/* 0D88A0: XUICmd_DashboardFree1Block */
void XUICmd_DashboardFree1Block(void) { UI_LaunchDashboard(1); }

/* 0D88B0: XUICmd_DashboardFree2Blocks */
void XUICmd_DashboardFree2Blocks(void) { UI_LaunchDashboard(2); }

/* 0D88C0: XUICmd_DashboardFree3Blocks */
void XUICmd_DashboardFree3Blocks(void) { UI_LaunchDashboard(3); }

/* 0D88D0: XUICmd_DashboardFree4Blocks */
void XUICmd_DashboardFree4Blocks(void) { UI_LaunchDashboard(4); }

/* --- player profiles */
static inline int UI_FileExists(const char *name)
{
    WIN32_FILE_ATTRIBUTE_DATA data;
    return GetFileAttributesExA(name, 0, &data) && data.nFileSizeLow != 0 && data.nFileSizeLow != ~0u;
}

/* 0D88E0: XUICmd_InitialLoadPlayerProfile (at start: is there space for a profile, is there a profile) */
void XUICmd_InitialLoadPlayerProfile(void)
{
    wchar16 names[1][16];
    XGAME_FIND_DATA find;
    void *handle;
    unsigned blocks = UI_FileExists("T:\\CurrentProfile.dat") ? 3 : 4;
    int result;
    handle = XFindFirstSaveGame("U:\\", &find);
    if (handle != INVALID_HANDLE_VALUE_) {
        char directory[260], path[260];
        blocks -= 2;
        XCreateSaveGame("U:\\", find.szSaveGameName, OPEN_EXISTING_, 0, directory, sizeof(directory));
        strcpy_(path, directory);
        strcpy_(path + strlen_(path), "data.bin");
        if (UI_FileExists("T:\\CurrentProfile.dat")) blocks--;  /* the original builds "path", but then asks for this file again */
        XFindClose(handle);
    }
    if (blocks > 0) {
        unsigned free = UI_FreeBlocks();
        if (blocks > free) {
            static const char *const commands[4] = { "open Initial_Need1Block", "open Initial_Need2Blocks", "open Initial_Need3Blocks", "open Initial_Need4Blocks" };
            ClientUI_Command(commands[blocks - free - 1]);
            return;
        }
    }
    result = Profile_LoadCurrent();
    if (!result) result = Profile_LoadData(&g_ProfileState);
    if (!result) g_bProfileLoaded = TRUE;
    else if (result == 1 || result == 2) ClientUI_Command(Profile_ListNames(names, 1) ? "open Initial_SelectProfile" : "open Initial_CreateProfile");
}

/* 0D8B50: XUICmd_InitialCreateDefaultPlayerProfile */
void XUICmd_InitialCreateDefaultPlayerProfile(void)
{
    int result;
    lstrcpynW(g_ProfileState.name, u"Default", UIPROFILE_NAME);
    result = Profile_LoadData(&g_ProfileState);
    if (result) {
        if (result < 1 || result > 2) return;
        lstrcpynW(g_ProfileState.name, u"Default", UIPROFILE_NAME);
        Profile_Save(&g_ProfileState);
    }
    Profile_MakeCurrent();
    g_bProfileLoaded = TRUE;
}

/* 0D8BA0: UI_IsNotBlank */
byte UI_IsNotBlank(const wchar16 *text)
{
    for (; *text; text++)
        if (*text != ' ') return TRUE;
    return FALSE;
}

/* the text of the edit box, in a string of its own */
static inline int UI_GetEditText(WString *text)
{
    if (!g_pActiveScreen || !g_pActiveScreen->editBox) return FALSE;
    WString_Init(text);
    WString_Copy(text, &g_pActiveScreen->editBox->text);
    return TRUE;
}

/* the list of profiles is to select this one */
static inline void UI_SelectProfileLater(const WString *name)
{
    g_bUIProfileListChanged = TRUE;
    lstrcpynW(g_wszUIProfileToSelect, WString_Text(name), UIPROFILE_NAME);
}

static inline void UI_CreateProfile(const WString *name)
{
    UIProfile profile = g_DefaultProfile;
    ClientUI_Command("back");
    lstrcpynW(profile.name, WString_Text(name), UIPROFILE_NAME);
    if (Profile_Save(&profile)) {
        ClientUI_Command("open ProfileCreateError");
        return;
    }
    g_ProfileState = profile;
    Profile_MakeCurrent();
    UI_SelectProfileLater(name);
    g_bProfileLoaded = TRUE;
}

/* 0D8BD0: XUICmd_CreatePlayerProfile */
void XUICmd_CreatePlayerProfile(void)
{
    WString name;
    UIProfile old;
    if (!UI_GetEditText(&name)) return;
    if (!UI_IsNotBlank(WString_Text(&name))) {
        ClientUI_Command("open ProfileCreateBadName");
    } else {
        lstrcpynW(old.name, WString_Text(&name), UIPROFILE_NAME);
        if (Profile_LoadData(&old) != 1) ClientUI_Command("open ProfileCreateExists");
        else UI_CreateProfile(&name);
    }
    WString_Free(&name);
}

/* 0D8D50: XUICmd_CreatePlayerProfile2 (over an existing one) */
void XUICmd_CreatePlayerProfile2(void)
{
    WString name;
    if (!UI_GetEditText(&name)) return;
    UI_CreateProfile(&name);
    WString_Free(&name);
}

/* the profile that was picked in the list, or the one in use */
static inline void UI_GetProfileToRename(UIProfile *profile)
{
    if (g_wszProfileName[0]) {
        lstrcpynW(profile->name, g_wszProfileName, UIPROFILE_NAME);
        Profile_LoadData(profile);
    } else *profile = g_ProfileState;
}

static inline void UI_RenameProfile(UIProfile *from, UIProfile *to, const WString *name)
{
    ClientUI_Command("back");
    Profile_Delete(from);
    Profile_Save(to);
    if (Profile_LoadData(&g_ProfileState)) {                /* it was the profile in use */
        g_ProfileState = *to;
        Profile_MakeCurrent();
    }
    UI_SelectProfileLater(name);
}

/* 0D8E70: XUICmd_RenamePlayerProfile */
void XUICmd_RenamePlayerProfile(void)
{
    WString name;
    UIProfile from, to, old;
    if (!UI_GetEditText(&name)) return;
    if (!UI_IsNotBlank(WString_Text(&name))) {
        ClientUI_Command("open ProfileRenameBadName");
        WString_Free(&name);
        return;
    }
    UI_GetProfileToRename(&to);
    from = to;
    lstrcpynW(to.name, WString_Text(&name), UIPROFILE_NAME);
    if (!lstrcmpW(from.name, to.name)) ClientUI_Command("back");
    else {
        old = to;
        if (Profile_LoadData(&old) != 1) ClientUI_Command("open ProfileRenameExists");
        else UI_RenameProfile(&from, &to, &name);
    }
    WString_Free(&name);
}

/* 0D9060: XUICmd_RenamePlayerProfile2 (over an existing one) */
void XUICmd_RenamePlayerProfile2(void)
{
    WString name;
    UIProfile from, to;
    if (!UI_GetEditText(&name)) return;
    UI_GetProfileToRename(&to);
    from = to;
    lstrcpynW(to.name, WString_Text(&name), UIPROFILE_NAME);
    UI_RenameProfile(&from, &to, &name);
    WString_Free(&name);
}

static inline UIProfileList *UI_ActiveProfileList(void) { return g_pActiveScreen ? g_pActiveScreen->profileList : NULL; }

/* 0D91C0: XUICmd_ChangePlayerProfile */
void XUICmd_ChangePlayerProfile(void)
{
    UIProfileList *list = UI_ActiveProfileList();
    if (!list) return;
    if (!UIProfileList_LoadSelected(list, &g_ProfileState)) {
        ClientUI_Command("open ProfileCorrupted");
        return;
    }
    Profile_MakeCurrent();
    ClientUI_Command("back");
    g_bProfileLoaded = TRUE;
}

/* 0D9210: XUICmd_CancelChangePlayerProfile */
void XUICmd_CancelChangePlayerProfile(void)
{
    if (UI_ActiveProfileList()) ClientUI_Command("back");
}

/* 0D9230: XUICmd_DeletePlayerProfileRequested */
void XUICmd_DeletePlayerProfileRequested(void)
{
    UIProfileList *list = UI_ActiveProfileList();
    if (list && list->count) ClientUI_Command("open ProfileDeleteConfirm");
}

/* 0D9260: XUICmd_CreatePlayerProfileRequested */
void XUICmd_CreatePlayerProfileRequested(void)
{
    UIProfileList *list = UI_ActiveProfileList();
    if (list) ClientUI_Command(list->count == UIPROFILE_MAX ? "open ProfileCreateTooMany" : "open SuperLauncher_CreateProfile");
}

/* 0D9290: XUICmd_RenamePlayerProfileRequested */
void XUICmd_RenamePlayerProfileRequested(void)
{
    UIProfileList *list = UI_ActiveProfileList();
    if (list && list->count) ClientUI_Command("open SuperLauncher_RenameProfile");
}

/* 0D92C0: XUICmd_DeletePlayerProfile */
void XUICmd_DeletePlayerProfile(void)
{
    UIProfileList *list;
    if (!g_pActiveScreen) return;
    list = g_pActiveScreen->profileList;
    if (!list) {
        UIProfile profile;
        if (!g_wszProfileName[0]) return;
        lstrcpynW(profile.name, g_wszProfileName, UIPROFILE_NAME);
        if (Profile_Delete(&profile)) g_bUIProfileListChanged = TRUE;
        else ClientUI_Command("open ProfileDeleteError");
        return;
    }
    if (!list->count) return;
    lstrcpynW(list->selectedName, list->names[list->selection], UIPROFILE_NAME);
    if (!UIProfileList_DeleteSelected(list)) ClientUI_Command("open ProfileDeleteError");
    else if (list->count && list->selection == list->current && g_bUIAllProfilesCorrupt) ClientUI_Command("open AllProfilesCorruptedError");
}

/* --- Xbox Live in the menus over the game */
GLOBAL(byte, g_XOnline5616D0[]);                /* the Xbox Live task object */
GLOBAL(int, g_bLiveAwareActive);                /* 561A98 */
GLOBAL(int, g_iLiveAwareState);                 /* 561AA4: 1 = signed out */
void LiveAware_Restart(void *self);
void LiveAware_Start(void *self, int mode, int unused);
void LiveAware_GetStatusText(WString *title, WString *message);

/* 0D7520: LiveAware_f */
void LiveAware_f(void)
{
    if (g_bLiveAwareActive) LiveAware_Restart(g_XOnline5616D0);
    else LiveAware_Start(g_XOnline5616D0, 0, 0);
}

GLOBAL(byte, g_bNetworkCable);                  /* 5BD996 */
GLOBAL(unsigned, g_uNetworkCableTime);          /* 5D0E18: static in InGame_Root_Simulate_f */
GLOBAL(byte, g_bNetworkCableTimeInit);          /* 5D0E1C */
GLOBAL(int, g_fOnlineGame); GLOBAL(int, g_fLinkGame); GLOBAL(int, g_iGameMode);

/* 0D7550: InGame_Root_Simulate_f (the row for Xbox Live is disabled without a network) */
void InGame_Root_Simulate_f(void)
{
    UIDialog *screen = g_pActiveScreen;
    unsigned now, elapsed;
    int i;
    if (!screen || !strstr(screen->name, "InGame_Root")) return;
    now = GetTickCount();
    if (!(g_bNetworkCableTimeInit & 1)) {
        g_bNetworkCableTimeInit |= 1;
        g_uNetworkCableTime = now - 501;
    }
    elapsed = now - g_uNetworkCableTime;
    if (now < g_uNetworkCableTime) elapsed--;               /* the counter went over */
    if (elapsed > 500) {
        g_uNetworkCableTime = now;
        g_bNetworkCable = XNetGetEthernetLinkStatus() != 0;
    }
    for (i = 0; i < UITable_RowCount(screen->table); i++) {
        UIRow *row = &screen->table->rows.begin[i];
        if (lstrcmpiA("!LiveAware", row->command)) continue;
        if (!g_bNetworkCable || (!g_fOnlineGame && !g_fLinkGame && g_iGameMode == 4 && g_iLiveAwareState != 1)) row->flags |= UIROW_DISABLED;
        else row->flags &= ~UIROW_DISABLED;
    }
    if (g_bNetworkCable) LiveAware_GetStatusText(&screen->title->text, &screen->message->text);
    else {
        WString_Set(&screen->title->text, u" ");
        WString_Set(&screen->message->text, u" ");
    }
}
