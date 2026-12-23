/* live_engine_c2.c - the connection to Xbox Live: signing in, the ready-made screens of UIX, headsets and what friends see (decompiled
 * from default.xbe).  Based on the CXBApplication of the Xbox samples. */
#include "net_session_c2.h"
enum { LOGON_TIMEOUT = 10000, SHUTDOWN_TRIES = 100, FRIENDS_CELL = 2, E_FAIL_ = 0x80004005 };
enum { LOGON_NORMAL, LOGON_SILENT, LOGON_FROM_LAUNCH };
enum { LOGON_E_KICKED = 0x80151005, LOGON_E_NO_USER = 0x80151080, LOGON_E_STATUS_5, LOGON_E_WRONG_PASSCODE };   /* names after what is shown */
void UI_CloseAll(void);
void LiveMatch_ResetAll(void);                       /* 0F7570 */
void LiveMatch_RegisterCommands(void);               /* 0F7640 */
void Live_JoinFriend(const void *friend_, int slotType);   /* 0F6CC0 */
void Live_UpdateFriends(void *list, int x);          /* 0FE880 */
void RecentPlayers_Open(void *self, const char *gamertag, int x);   /* 0FE380 */
LaunchData *GetLaunchData(void);
void DirtyDisc_ShowScreen(void);                     /* does not return */
void Cmd_AddCommand(const char *name, void (*function)(void));
void Con_Printf(const char *format, ...);
void S_Play2D(const char *name, int unused);
int GetLanguage_xb(void);
int GameSession_Init(GameSession *self);
int unlink_xb(const char *name);
typedef struct w_file FILE;
FILE *fopen(const char *, const char *);
unsigned fwrite(const void *, unsigned, unsigned, FILE *);
int fclose(FILE *);
int atoi(const char *);
int lstrcmpiA(const char *a, const char *b);
void CXBFont_Construct(XBFont *self);                 /* 0B9180 */
void XBFont_Destroy(XBFont *self);                   /* 0B92B0 */
int Font_GetTextExtent(XBFont *font, const wchar16 *text, float *width, float *height, int firstLineOnly);   /* 0B96A0 */
void Font_DrawText(XBFont *self, float x, float y, int color, const wchar16 *text, int flags, float maxWidth);   /* 0B9B20 */
const wchar16 *UI_LocalizeWide(WString text);        /* 0BA870: frees the text */
const wchar16 *UI_LocalizeText(const char *text);    /* 0BA690 */
CString *UI_GetLanguageName(CString *result);           /* 0D74E0 */
void UIRow_Destroy(UIRow *self);                     /* 0DC2D0 */
void LiveDownload_Start(LiveDownload *self);         /* 0E1770 */
int LiveDownload_Continue(LiveDownload *self);       /* 0E17D0 */
void Xbox_LaunchDownloader(void *launchData, int size, int pad);   /* 0E16C0 */
int SoundEngine_CreateUIXPlugin(void *engine, void **plugin);     /* 106E30 */
void D3DDevice_PersistDisplay(void);
typedef struct D3DResource_s { unsigned Common, Data, Lock, Format, Size; struct D3DResource_s *Parent; } D3DResource;
unsigned D3DResource_AddRef(D3DResource *resource);
typedef struct { char m_x0[0x1A14]; D3DResource *renderTarget; } D3DDevice;
GLOBAL(D3DDevice *, D3D__pDevice);                   /* 316FE8 */
enum { D3DCOMMON_REFCOUNT = 0xFFFF, D3DCOMMON_TYPE = 0x70000, D3DCOMMON_TYPE_SURFACE = 0x50000 };
enum { D3DFMT_X8R8G8B8_ = 6, D3DFMT_D24S8_ = 0x2A };
/* the plugins that let UIX use the fonts of the game */
typedef struct { const void *vtbl; XBFont *font; int color; } LiveFont;
typedef struct { const void *vtbl; int references; int m_x8[100]; XBFont *font; int m_x19C[10]; } LiveFontPlugin;
_Static_assert(__builtin_offsetof(LiveFontPlugin, font) == 0x198 && sizeof(LiveFontPlugin) == 0x1C4, "LiveFontPlugin");
GLOBAL(const XOnlineVtbl, XOnline_vtbl);             /* 340E18 */
GLOBAL(const void *const, XBApplication_vtbl[]);     /* 340E40 */
GLOBAL(const void *const, LiveFont_vtbl[]);          /* 340E2C */
GLOBAL(const void *const, LiveFontPlugin_vtbl[]);    /* 33E868 */
GLOBAL(void *, g_pD3D);                              /* 553614 */
GLOBAL(void *, g_pd3dDevice);                        /* 553618 */
GLOBAL(XBFont *, g_pMenuFont);                       /* 5523E8 */
GLOBAL(byte, g_552495);                              /* 552495: Live is not available in this program start */
GLOBAL(byte, g_553ED8[]);                            /* 553ED8: the sound engine */
GLOBAL(byte, g_bLastInputBlocked);                   /* 5BD9F8 */
GLOBAL(void *, g_hStatsTask);                        /* 5616AC */
GLOBAL(byte, g_InviteNote[2]);                       /* 385410 */
#pragma pack(push, 1)
typedef struct { unsigned packet; unsigned short buttons; unsigned analog[2]; short sticks[4]; } PadState;
#pragma pack(pop)
_Static_assert(sizeof(PadState) == 22, "XINPUT_STATE");
GLOBAL(PadState, g_PadStates[4]);                    /* 3852FC */
typedef struct { char m_x0[0xD4]; void *device; char m_xD8[8]; } Gamepad;
GLOBAL(Gamepad, g_Gamepads[4]);                      /* 384F78 */
GLOBAL(int, cmd_argc);                               /* 4253E8 */
GLOBAL(const char *, cmd_argv[]);                    /* 4251A8 */
GLOBAL(const char *, cmd_null_string);               /* 3720A8 */
typedef void (*CmdHook)(void);
typedef void (*CmdIndexHook)(unsigned *);
GLOBAL(CmdHook, g_pfnCmdArgcHook);                   /* 378558 */
GLOBAL(CmdIndexHook, g_pfnCmdArgvHook);              /* 37855C */
/* the label behind "friends" in the menus: the font has pictures at these numbers */
GLOBAL(const wchar16 *, g_LabelNothing);             /* 37AF80: a space */
GLOBAL(const wchar16 *, g_LabelGameInvite);          /* 37AF84: /140/ */
GLOBAL(const wchar16 *, g_LabelFriendRequest);       /* 37AF88: /141/ */

/* 0E8AF0: Live_SignedInXuid */
const XUID_ *Live_SignedInXuid(const XOnline *online)
{
    for (int i = 0; i < LIVE_LOGON_USERS; i++)
        if (online->accounts[i].signedIn && !online->accounts[i].guest) return &online->accounts[i].xuid;
    return NULL;
}

/* 0E8B30: Live_SignedInUserIndex */
byte Live_SignedInUserIndex(const XOnline *online)
{
    for (int i = 0; i < LIVE_LOGON_USERS; i++)
        if (online->accounts[i].signedIn && !online->accounts[i].guest) return i;
    return 0;
}

static void CloseTask(void **task)
{
    if (!*task) return;
    XOnlineTaskClose(*task);
    *task = NULL;
}
static void CloseEngineTask(void **task)
{
    if (!*task) return;
    LiveEngineTask_Close(*task);
    *task = NULL;
}

/* 0F2A10: LiveDownload_Stop */
void LiveDownload_Stop(LiveDownload *self)
{
    CloseTask(&self->task);
    CloseTask(&self->task2);
    self->state = 0;
}

/* 0F29C0: XOnline_Destruct */
void XOnline_Destruct(XOnline *self)
{
    LiveDownload_Stop(&self->download);
    XBFont_Destroy(&self->font);
}

/* 0F4770: XBApplication_Construct */
XOnline *XBApplication_Construct(XOnline *self)
{
    self->d3d = self->device = NULL;
    self->backBuffer = NULL;
    memset(self->m_x54, 0, sizeof self->m_x54);
    self->m_x70 = 0;
    self->vtbl = (const XOnlineVtbl *)XBApplication_vtbl;
    memset(&self->display, 0, sizeof self->display);
    self->m_x9C = self->m_xA0 = 0;
    self->display.width = 640;
    self->display.height = 480;
    self->display.format = D3DFMT_X8R8G8B8_;
    self->display.backBuffers = 1;
    self->display.swapEffect = 1;
    self->display.autoDepthStencil = TRUE;
    self->display.depthFormat = D3DFMT_D24S8_;
    return self;
}

static void Live_SetInGame(XOnline *online, int inGame)
{
    online->inLiveGame = inGame;
    LiveEngine_SetProperty(online->engine, UIX_PROPERTY_IN_LIVE_GAME, inGame);
}

/* 0F2AD0: Cmd_EnterLive */
void Cmd_EnterLive(void)
{
    UI_CloseAll();
    LiveMatch_ResetAll();
    Live_Init(&g_XOnline);
    GameSession_F1770(TRUE, &g_GameSession, TRUE);
    if (g_XOnline.signedOn) {
        if (g_XOnline.engine) Live_SetInGame(&g_XOnline, TRUE);
        if (g_XOnline.fromLauncher) ClientUI_Command("open SuperLauncher_Live");
        return;
    }
    if (g_XOnline.fromLauncher) S_Play2D("menu/buy_submenu.wav", 0);
    Live_StartLogon(&g_XOnline, LOGON_NORMAL, NULL);
}

/* 0F2B60: Cmd_SilentLogon */
void Cmd_SilentLogon(void) { Live_StartLogon(&g_XOnline, LOGON_SILENT, NULL); }

/* 0F2B80: Cmd_DownloadContent */
void Live_LaunchDownloader(XOnline *online);
void Cmd_DownloadContent(void)
{
    if (g_XOnline.fromLauncher) S_Play2D("menu/buy_submenu.wav", 0);
    Live_LaunchDownloader(&g_XOnline);
}

/* 0F2BB0: Cmd_LogoffLive */
void Cmd_LogoffLive(void)
{
    Live_LogOff(&g_XOnline);
    ClientUI_Command("open SuperLauncher_MainScreen");
}

/* 0F2BD0: Cmd_ManageFriends */
void Cmd_ManageFriends(void) { Live_ManageFriends(&g_XOnline); }

/* 0F2BE0: Cmd_LaunchCSWithLive */
void Cmd_LaunchCSWithLive(void)
{
    LaunchData launch;
    char command[256];
    FILE *file;
    memset(&launch, 0, sizeof launch);
    sprintf(command, "+map de_fastline +server\n");
    unlink_xb("T:\\releasemap.txt");
    file = fopen("Z:\\releasemap.txt", "wb");
    fwrite(command, strlen_(command) + 1, 1, file);
    fclose(file);
    launch.mode = LAUNCH_MODE_LIVE;
    launch.hasHost = FALSE;
    Sys_RelaunchGame(&launch);
}

/* 0F2CA0: Cmd_LaunchLauncherWithLive */
void Cmd_LaunchLauncherWithLive(void)
{
    LaunchData launch;
    memset(&launch, 0, sizeof launch);
    launch.mode = LAUNCH_MODE_LIVE;
    Sys_RelaunchGame(&launch);
}

static void Live_RunFrame(void)
{
    Live_Frame(&g_XOnline);
    Scr_F4CD0();
    Session_F79F0(g_XObj5590A8);
    Live_Render(&g_XOnline);
}

/* 0F2CF0: GameSession_F2CF0 - signs in again after a restart.  TRUE: the game goes over Live */
byte GameSession_F2CF0(void)
{
    UI_CloseAll();
    LiveMatch_ResetAll();
    Live_Init(&g_XOnline);
    if (!Launch_HasData()) return FALSE;
    if (g_LaunchInfo.signedOn) {
        int end;
        UI_CloseAll();
        LiveMatch_ResetAll();
        Live_Init(&g_XOnline);
        Live_StartLogon(&g_XOnline, LOGON_FROM_LAUNCH, g_LaunchInfo.logonState);
        end = GetTickCount() + LOGON_TIMEOUT;
        Live_RunFrame();
        while (!g_XOnline.signedOn && g_XOnline.busy) {
            BusyLoop_Tick();
            Sleep_xb(16);
            Live_RunFrame();
            if (GetTickCount() >= end) {
                if (g_LaunchInfo.mode == LAUNCH_MODE_LIVE) g_552495 = TRUE;
                g_XOnline.busy = FALSE;
                return FALSE;
            }
        }
    }
    if (g_XOnline.engine) Live_SetInGame(&g_XOnline, g_LaunchInfo.mode == LAUNCH_MODE_LIVE);
    return g_LaunchInfo.mode == LAUNCH_MODE_LIVE && g_XOnline.signedOn == TRUE;
}

/* 0F2E50: Live_AddFriend */
void Live_AddFriend(const XUID_ *player) { XOnlineFriendsRequest(Live_SignedInUserIndex(&g_XOnline), *player); }

/* 0F2EA0: Cmd_PrintUserInfo */
void Cmd_PrintUserInfo(void)
{
    const XUID_ *xuid = Live_SignedInXuid(&g_XOnline);
    Con_Printf("user id %I64x\n", (unsigned long long)xuid->qwUserIDHigh << 32 | xuid->qwUserIDLow);
    Con_Printf("user flags %d\n", xuid->dwUserFlags);
}

static const char *Cmd_Argv(unsigned index)
{
    g_pfnCmdArgvHook(&index);
    return index < (unsigned)cmd_argc ? cmd_argv[index] : cmd_null_string;
}

/* 0F2EE0: Cmd_AddFriend */
void Cmd_AddFriend(void)
{
    XUID_ player;
    g_pfnCmdArgcHook();
    if (cmd_argc != 4) return;
    player.qwUserIDHigh = atoi(Cmd_Argv(1));
    player.qwUserIDLow = atoi(Cmd_Argv(2));
    player.dwUserFlags = atoi(Cmd_Argv(3));
    Live_AddFriend(&player);
}

/* CXBFont, as far as it is used here: the height of a line and the scale */
typedef struct { int m_x0[3]; float lineHeight, scaleX, scaleY; } FontScale;

/* 0F2FC0: LiveFont_SetHeight */
int LiveFont_SetHeight(LiveFont *self, unsigned height)
{
    FontScale *font = (FontScale *)self->font;
    font->scaleX = font->scaleY = (xreal)height / font->lineHeight;
    return 0;
}

/* 0F2FF0: LiveFont_SetColor */
int LiveFont_SetColor(LiveFont *self, int color)
{
    self->color = color;
    return 0;
}

/* 0F3000: LiveFont_DrawText */
int LiveFont_DrawText(LiveFont *self, const wchar16 *text, unsigned x, unsigned y, unsigned maxWidth)
{
    enum { XBFONT_TRUNCATED = 8 };
    if (maxWidth == 0) Font_DrawText(self->font, x, y, self->color, text, 0, 0);
    else Font_DrawText(self->font, x, y, self->color, text, XBFONT_TRUNCATED, maxWidth);
    return 0;
}

/* 0F3070: LiveFont_GetTextExtent */
int LiveFont_GetTextExtent(LiveFont *self, const wchar16 *text, int *width, int *height)
{
    float w, h;
    Font_GetTextExtent(self->font, text, &w, &h, FALSE);
    *width = (int)w;
    *height = (int)h;
    return 0;
}

/* 0F30B0: Cmd_LiveUIXReboot */
void Cmd_LiveUIXReboot(void) { LiveEngine_Reboot(g_XOnline.engine, 0); }

/* 0F30C0: Cmd_LiveUIXRebootCancel */
void Cmd_LiveUIXRebootCancel(void)
{
    Live_LogOff(&g_XOnline);
    if (g_XOnline.fromLauncher) {
        UI_CloseAll();
        ClientUI_Command("silentOpen SuperLauncher_MainScreen");
    }
    g_bUIPausesGame = FALSE;
}

/* 0F30F0: XOnline_Construct */
XOnline *XOnline_Construct(XOnline *self)
{
    XBApplication_Construct(self);
    self->vtbl = &XOnline_vtbl;
    CXBFont_Construct(&self->font);
    self->download.task = self->download.task2 = NULL;
    self->download.state = 0;
    self->friendsLabel = g_LabelNothing;
    self->m_x300 = FALSE;
    self->task = NULL;
    self->status = LIVE_NOT_SIGNED_IN;
    self->engine = NULL;
    self->inputBlocked = self->busy = self->rebootPending = FALSE;
    Live_LogOff(self);
    Cmd_AddCommand("enterLive", Cmd_EnterLive);
    Cmd_AddCommand("logoffLive", Cmd_LogoffLive);
    Cmd_AddCommand("silentLogon", Cmd_SilentLogon);
    Cmd_AddCommand("manageFriends", Cmd_ManageFriends);
    Cmd_AddCommand("launchCSWithLive", Cmd_LaunchCSWithLive);
    Cmd_AddCommand("launchLauncherWithLive", Cmd_LaunchLauncherWithLive);
    Cmd_AddCommand("downloadContent", Cmd_DownloadContent);
    Cmd_AddCommand("printUserInfo", Cmd_PrintUserInfo);
    Cmd_AddCommand("addFriend", Cmd_AddFriend);
    Cmd_AddCommand("LiveUIXReboot", Cmd_LiveUIXReboot);
    Cmd_AddCommand("LiveUIXRebootCancel", Cmd_LiveUIXRebootCancel);
    LiveMatch_RegisterCommands();
    return self;
}

/* the program may have been started because the player accepted an invitation: whose? */
static void Live_ReadInvite(XOnline *self)
{
    LiveUserInfo users[LIVE_USERS_STORED];
    unsigned count;
    XOnlineGetUsers(users, &count);
    self->hasInvite = XOnlineFriendsGetAcceptedGameInvite(&self->invite) == 0;
    self->m_x317 = FALSE;
    self->invitedName[0] = '?';
    self->invitedName[1] = 0;
    if (!self->hasInvite) return;
    for (int i = 0; i < LIVE_LOGON_USERS; i++) {
        const XUID_ *player = &self->invite.player[i];
        if (!player->qwUserIDLow && !player->qwUserIDHigh) continue;
        for (unsigned k = 0; k < count; k++) {
            if (XUID_SameUser(player, &users[k].xuid)) {
                strcpy_(self->invitedName, users[k].name);
                break;
            }
        }
    }
}

enum { XDEVICE_ENUMERATION_BUSY = 1 };
int XGetDeviceEnumerationStatus_xb(void);

/* 0F3250: Live_Init */
int Live_Init(XOnline *self)
{
    CString language;
    LiveFont *unused;
    LiveFontPlugin *fontPlugin;
    void *audioPlugin;
    int id, result = 0;
    if (self->device) return 0;
    self->d3d = g_pD3D;
    self->device = g_pd3dDevice;
    self->signedOn = FALSE;
    self->workFlags = 0;
    self->status = LIVE_NOT_SIGNED_IN;
    self->fromLauncher = g_bLauncherUI != 0;
    self->silent = FALSE;
    UI_GetLanguageName(&language);                      /* not used */
    self->font = *g_pMenuFont;
    while (XGetDeviceEnumerationStatus_xb() == XDEVICE_ENUMERATION_BUSY) ;
    XOnlineStartup(NULL);
    Live_ReadInvite(self);
    id = GetLanguage_xb();
    if (id != 1 && (id < 4 || id > 7)) id = 1;       /* English, or German, French, Spanish, Italian */
    if (UIXCreateLiveEngine(self->fromLauncher ? "d:\\media\\CounterStrike.uix" : "d:\\media\\InGame.uix", id, &self->engine) < 0) DirtyDisc_ShowScreen();
    unused = malloc(sizeof *unused);
    if (unused) {
        unused->vtbl = LiveFont_vtbl;
        unused->font = &self->font;
        unused->color = -1;
    }
    fontPlugin = malloc(sizeof *fontPlugin);
    if (fontPlugin) {
        fontPlugin->vtbl = LiveFontPlugin_vtbl;
        memset(fontPlugin->m_x8, 0, sizeof fontPlugin->m_x8);
        fontPlugin->references++;
        fontPlugin->font = &self->font;
    }
    if (SoundEngine_CreateUIXPlugin(g_553ED8, &audioPlugin) < 0) result = E_FAIL_;
    else {
        LiveEngine_SetFontPlugin(self->engine, fontPlugin);
        LiveEngine_SetAudioPlugin(self->engine, audioPlugin);
        LiveEngine_EnableFeature(self->engine, UIX_LOGON_FEATURE);
        LiveEngine_EnableFeature(self->engine, UIX_FRIENDS_FEATURE);
    }
    CString_Free(&language);
    return result;
}

/* 0F3500: Live_LogOff */
void Live_LogOff(XOnline *self)
{
    if (self->engine) {
        self->m_x300 = FALSE;
        CloseEngineTask(&self->task);
        if (self->signedOn) {
            const byte no = FALSE;
            for (int i = 0; i < LIVE_LOGON_USERS; i++) {
                XNetId nowhere = { 0, 0 };
                if (self->accounts[i].signedIn && !self->accounts[i].guest) Live_SetPresence(&no, &no, &no, &no, self, i, &nowhere);
            }
            LiveEngine_LogOff(self->engine);
        }
    }
    self->signedOn = FALSE;
    self->status = LIVE_NOT_SIGNED_IN;
    self->silent = FALSE;
    self->m_x2F9 = TRUE;
    self->m_x301 = FALSE;
    CloseEngineTask(&g_hStatsTask);
    self->microphones = self->headphones = 0;
    memset(self->accounts, 0, sizeof self->accounts);
}

/* 0F3610: Live_Shutdown */
void Live_Shutdown(XOnline *self)
{
    if (!self->engine) return;
    if (self->signedOn) {
        void *task = NULL;
        if (LiveEngine_StartLogOffTask(self->engine, Live_SignedInUserIndex(self), &task) >= 0) {
            for (int i = 0; !LiveEngineTask_Continue(task) && i < SHUTDOWN_TRIES; i++) {
                self->vtbl->Frame(self);
                self->vtbl->Render(self);
                Sleep_xb(16);
            }
            LiveEngineTask_Close(task);
        }
    }
    LiveEngine_Release(self->engine);
    self->engine = NULL;
}

static void Live_SetStatusText(WString *status, const wchar16 *text)
{
    WString s;
    WString_ConstructText(&s, text);
    WString_Set(status, UI_LocalizeWide(s));
}

/* 0F36B0: Live_GetStatusText - for the menus: what goes on, and the gamertag */
void Live_GetStatusText(WString *status, WString *name)
{
    WString_Set(name, u"");
    switch (g_XOnline.status) {
    case LIVE_SIGNING_IN: Live_SetStatusText(status, u"Signing in to XBox Live"); break;
    case LIVE_SIGNED_IN:
        Live_SetStatusText(status, u"Signed In:");
        WString_Set(name, UI_Localize(Live_FindSignedInUser(&g_XOnline)));
        break;
    case LIVE_SIGN_IN_FAILED: Live_SetStatusText(status, u"Sign In failed"); break;
    case LIVE_NOT_SIGNED_IN: WString_Set(status, UI_LocalizeText("Not Signed In")); break;
    case LIVE_NEEDS_PASSCODE: WString_Set(status, UI_LocalizeText("Not Signed In: Passcode Required")); break;
    case LIVE_STATUS_5: WString_Set(status, u" "); break;
    }
}

/* 0F3820: Live_OpenMainScreen */
void Live_OpenMainScreen(XOnline *self)
{
    if (!self->fromLauncher) return;
    UI_CloseAll();
    ClientUI_Command("silentOpen SuperLauncher_MainScreen");
}

/* the row of a menu that has one of two commands */
static UIRow *UITable_FindCommand(UITable *table, const char *command, const char *other)
{
    for (int i = 0; i < UITable_RowCount(table); i++) {
        UIRow *row = &table->rows.begin[i];
        if (lstrcmpiA(command, row->command) == 0 || (other && lstrcmpiA(other, row->command) == 0)) return row;
    }
    return NULL;
}

/* the controllers go to UIX, except to a screen of the game that is in front */
static void Live_UpdateInput(XOnline *self)
{
    int wasBlocked, active = (self->workFlags & UIX_DOWORK_INPUT) || (self->busy && !self->silent);
    self->inputBlocked = active && !g_bUIPausesGame;
    wasBlocked = g_bLastInputBlocked == self->inputBlocked;
    g_bLastInputBlocked = self->inputBlocked;
    if (self->silent) {
        LiveEngine_SetInput(self->engine, 0, &g_PadStates[g_iActiveGamepad]);
        return;
    }
    for (int i = 0; i < LIVE_LOGON_USERS; i++) {
        PadState *pad = &g_PadStates[i];
        if (!g_Gamepads[i].device || g_iActiveGamepad != i) memset(pad, 0, sizeof *pad);
        if (!self->inputBlocked || !wasBlocked) {            /* also in the first frame: no button that is still held */
            pad->analog[0] = pad->analog[1] = 0;
            pad->buttons = 0;
        }
        LiveEngine_SetInput(self->engine, i, pad);
    }
}

/* the sign behind "download" in the main menu of Live */
static void Live_UpdateDownload(XOnline *self)
{
    UIDialog *dialog;
    UIRow *row;
    if (self->download.state != 1) return;
    LiveDownload_Continue(&self->download);
    dialog = UI_FindDialog("SuperLauncher_Live");
    if (!dialog || (self->download.state != 2 && self->download.state != 3)) return;
    dialog = UI_FindDialog("SuperLauncher_Live");
    row = UITable_FindCommand(dialog->table, "!downloadContent", NULL);
    if (row) WString_Set(row->cells.begin[FRIENDS_CELL].labels.begin, self->download.state == 2 ? u"/148/" : u" ");
}

/* 0F3840: Live_Frame */
void Live_HandleExit(XOnline *self);
void Live_SetFriendsLabel(const wchar16 *text, XOnline *self);
void Live_UpdateHeadsets(XOnline *self);
int Live_Frame(XOnline *self)
{
    unsigned notifications = 0;
    if (!self->engine) return 0;
    Live_UpdateInput(self);
    LiveEngine_DoWork(self->engine, &self->workFlags);
    if (self->workFlags & UIX_DOWORK_EXIT) Live_HandleExit(self);
    if (self->signedOn) LiveEngine_GetNotifications(self->engine, Live_SignedInUserIndex(self), 0, &notifications);
    if (notifications & (UIX_NOTIFY_FRIEND_REQUEST | UIX_NOTIFY_GAME_INVITE)) {
        Live_SetFriendsLabel(notifications & UIX_NOTIFY_GAME_INVITE ? g_LabelGameInvite : g_LabelFriendRequest, self);
        self->m_x301 = FALSE;
    } else if (!self->m_x301) Live_SetFriendsLabel(g_LabelNothing, self);
    if (self->workFlags & UIX_DOWORK_REBOOT) {
        LiveEngine_Reboot(g_XOnline.engine, 0);
        UI_IsDialogOpen(g_XOnline.fromLauncher ? "SuperLauncher_LiveUIXReboot" : "InGame_LiveUIXReboot");
    }
    if (self->signedOn) Live_UpdateHeadsets(self);
    Live_UpdateDownload(self);
    Live_UpdateFriends(g_LivePlayerName, 0);
    return 0;
}

static const char *Live_FriendsMenu(const XOnline *self)
{
    const LaunchData *launch = Launch_HasData() ? &g_LaunchInfo : NULL;
    int dedicatedClient = g_GameSession.m_dedicated && g_GameSession.m_playerVoting;
    if (self->fromLauncher) return "SuperLauncher_Live";
    switch (launch ? launch->mode : LAUNCH_MODE_SINGLE_PLAYER) {
    case LAUNCH_MODE_TRAINING: return "InGame_RootTutorial";
    case LAUNCH_MODE_SINGLE_PLAYER: return "InGame_RootSinglePlayer";
    case LAUNCH_MODE_SYSTEM_LINK_CLIENT:
        if (launch->hasHost) return dedicatedClient ? "InGame_RootDedicatedClient" : "InGame_RootClient";
        return mp_dedicated_server.value > 0 ? "InGame_RootDedicatedHost" : "InGame_RootHost";
    case LAUNCH_MODE_LIVE:
        if (launch->hasHost) return dedicatedClient ? "InGame_RootDedicatedLiveClient" : "InGame_RootLiveClient";
        return mp_dedicated_server.value > 0 ? "InGame_RootDedicatedLiveHost" : "InGame_RootLiveHost";
    }
    return NULL;
}

/* 0F3B30: Live_SetFriendsLabel */
void Live_SetFriendsLabel(const wchar16 *text, XOnline *self)
{
    const char *menu;
    UITable *table;
    UIRow *row;
    if (self->friendsLabel == text) return;
    self->friendsLabel = text;
    menu = Live_FriendsMenu(self);
    if (!menu) return;
    table = UI_FindDialog(menu)->table;
    if (!table) return;
    row = UITable_FindCommand(table, "!manageFriends", "!LiveAware");
    if (row) WString_Set(row->cells.begin[FRIENDS_CELL].labels.begin, self->friendsLabel);
}

static void Live_SetAccount(XOnline *self, int index, const LiveUserInfo *user)
{
    LiveAccount *account = &self->accounts[index];
    account->xuid = user->xuid;
    account->signedIn = user->xuid.qwUserIDLow || user->xuid.qwUserIDHigh;
    account->headset = FALSE;
    account->guest = (user->xuid.dwUserFlags & XONLINE_USER_GUEST_MASK) != 0;
    if (!account->signedIn) memset(account, 0, sizeof *account);
    else {
        lstrcpyn_xb(account->name, user->name, 16);
        if (!account->guest) {
            byte joinable = FALSE, online = TRUE, playing = FALSE, voice = FALSE;
            account->headset = !(user->xuid.dwUserFlags & XONLINE_USER_VOICE_NOT_ALLOWED) && (self->microphones & 1 << index) && (self->headphones & 1 << index);
            if (account->headset) voice = TRUE;
            if (!g_ProfileState[PROFILE_ONLINE]) online = FALSE;
            Live_SetPresence(&joinable, &online, &playing, &voice, self, index, NULL);
        }
    }
}

static void Live_OnSignedIn(XOnline *self, const LiveUserInfo *users)
{
    int info[16];
    self->busy = FALSE;
    self->status = LIVE_SIGNED_IN;
    self->hasServiceInfo = XOnlineGetServiceInfo(6, info) >= 0;
    self->signedOn = TRUE;
    self->microphones = XGetDevices_xb(XDEVICE_TYPE_VOICE_MICROPHONE_);
    self->headphones = XGetDevices_xb(XDEVICE_TYPE_VOICE_HEADPHONE_);
    for (int i = 0; i < LIVE_LOGON_USERS; i++) Live_SetAccount(self, i, &users[i]);
    if (!self->silent && self->fromLauncher) ClientUI_Command("open SuperLauncher_Live");
    if (g_iActiveGamepad != Live_SignedInUserIndex(self)) self->silent = TRUE;
    if (Launch_HasData()) {
        Live_SetInGame(self, g_LaunchInfo.mode == LAUNCH_MODE_LIVE);
        if (g_LaunchInfo.mode == LAUNCH_MODE_LIVE || g_LaunchInfo.mode == LAUNCH_MODE_SYSTEM_LINK_CLIENT) GameSession_Init(&g_GameSession);
    }
    if (g_bLauncherUI) LiveDownload_Start(&self->download);
    RecentPlayers_Open(g_RecentPlayers, Live_FindSignedInUser(self), self->m_x2F9);
    GameSession_StartMuteList(&g_GameSession);
    self->m_x300 = TRUE;
}

static void Live_OnSignInFailed(XOnline *self, const LiveExitInfo *info)
{
    const LaunchData *launch = GetLaunchData();
    int wasSilent, needsLive = UI_IsDialogOpen("SuperLauncher_Live") != 0;
    if (launch && launch->mode == LAUNCH_MODE_LIVE) needsLive = TRUE;
    if (self->signedOn && needsLive && info->result != (int)LOGON_E_KICKED) {
        self->signedOn = FALSE;
        if (!launch || launch->mode == 1 || launch->mode == LAUNCH_MODE_LIVE) SessionScreen_LiveConnectionLost();
        else SessionScreen_LiveConnectionLostSurvivable();
    }
    wasSilent = self->silent;
    self->busy = FALSE;
    self->signedOn = FALSE;
    Live_LogOff(self);
    if (info->feature == UIX_LOGON_FEATURE) {
        switch ((unsigned)info->result) {
        case LOGON_E_NO_USER: self->status = LIVE_NOT_SIGNED_IN; break;
        case LOGON_E_STATUS_5: self->status = LIVE_STATUS_5; break;
        case LOGON_E_WRONG_PASSCODE: self->status = LIVE_NEEDS_PASSCODE; break;
        default: self->status = LIVE_SIGN_IN_FAILED;
        }
    }
    if (!self->fromLauncher) {
        if (launch && launch->mode == LAUNCH_MODE_LIVE) g_552495 = TRUE;
    } else if (!wasSilent || needsLive) Live_OpenMainScreen(self);
}

static void Live_OnSignedOut(XOnline *self)
{
    self->busy = FALSE;
    self->signedOn = FALSE;
    Live_LogOff(self);
    Live_OpenMainScreen(self);
}

/* 0F3CE0: Live_HandleExit - the player has left a screen of UIX */
void Live_HandleExit(XOnline *self)
{
    LiveExitInfo info;
    g_InviteNote[0] = g_InviteNote[1] = 0;
    LiveEngine_GetExitInfo(self->engine, &info);
    switch (info.reason) {
    case UIX_EXIT_LOGON_SUCCEEDED: Live_OnSignedIn(self, info.data); break;
    case UIX_EXIT_LOGON_FAILED: Live_OnSignInFailed(self, &info); break;
    case UIX_EXIT_LOGON_REBOOT:
        Live_OnSignedOut(self);
        if (self->rebootPending) {
            ClientUI_Command(g_XOnline.fromLauncher ? "open SuperLauncher_LiveUIXReboot" : "open InGame_LiveUIXReboot");
            self->rebootPending = FALSE;
        }
        break;
    case UIX_EXIT_CANCELLED: self->busy = FALSE; break;
    case UIX_EXIT_JOIN_FRIEND:
        self->busy = FALSE;
        Live_JoinFriend(info.data, SLOT_PRIVATE);
        break;
    case UIX_EXIT_QUIT_GAME:
        GameSession_SendHostQuit(&g_GameSession, FALSE);
        self->busy = FALSE;
        break;
    case UIX_EXIT_SIGNED_OUT:
        GameSession_SendHostQuit(&g_GameSession, FALSE);
        Live_OnSignedOut(self);
        break;
    }
}

/* 0F4190: Live_StartLogon */
void Live_StartLogon(XOnline *self, int mode, void *state)
{
    struct { int size, mode, m_x8, m_xC, m_x10, m_x14, m_x18, m_x1C[6]; void *state; int m_x38; } params = { sizeof params, mode, 1, 6, 4, 8, 7 };
    self->status = LIVE_SIGNING_IN;
    self->silent = mode == LOGON_SILENT;
    Live_SetInGame(self, mode != LOGON_SILENT);
    LiveEngine_SetProperty(self->engine, UIX_PROPERTY_SHOW, TRUE);
    if (mode == LOGON_FROM_LAUNCH) self->m_x2F9 = FALSE;
    params.state = state;
    if (LiveEngine_StartFeature(self->engine, UIX_LOGON_FEATURE, &params) >= 0) {
        self->busy = TRUE;
        return;
    }
    self->busy = FALSE;
    self->silent = FALSE;
    self->status = LIVE_SIGN_IN_FAILED;
    g_552495 = TRUE;
}

/* 0F42B0: Live_LaunchDownloader */
void Live_LaunchDownloader(XOnline *online)
{
    LaunchData launch;
    memset(&launch, 0, sizeof launch);
    launch.mode = 1;
    launch.previousMode = 5;                         /* back to the menu of Live */
    launch.pad = g_iActiveGamepad;
    D3DDevice_PersistDisplay();
    if (g_XOnline.signedOn) {
        launch.signedOn = TRUE;
        XOnlineGetLogonState(launch.logonState);
    }
    Xbox_LaunchDownloader(&launch, __builtin_offsetof(LaunchData, m_x340), (byte)g_iActiveGamepad);
}

/* 0F4340: Live_ManageFriends */
void Live_ManageFriends(XOnline *self)
{
    struct { int size, user, m_x8[4]; } params = { sizeof params };
    if (!self->engine) return;
    CloseEngineTask(&self->task);
    self->m_x300 = self->m_x301 = FALSE;
    if (!self->signedOn) {
        Live_StartLogon(self, LOGON_NORMAL, NULL);
        return;
    }
    params.user = self->silent ? 0 : g_iActiveGamepad;
    if (LiveEngine_StartFeature(self->engine, UIX_FRIENDS_FEATURE, &params) >= 0) self->busy = TRUE;
}

/* D3DDevice_GetRenderTarget: the caller gets a reference */
static D3DResource *RenderTarget_AddRef(void)
{
    D3DResource *surface = D3D__pDevice->renderTarget;
    if (!(surface->Common & D3DCOMMON_REFCOUNT) && (surface->Common & D3DCOMMON_TYPE) == D3DCOMMON_TYPE_SURFACE && surface->Parent) D3DResource_AddRef(surface->Parent);
    surface->Common++;
    return surface;
}

/* 0F4400: Live_Render */
int Live_Render(XOnline *self)
{
    if (!self->engine || !(self->workFlags & UIX_DOWORK_RENDER)) return 0;
    if (!self->backBuffer) self->backBuffer = RenderTarget_AddRef();
    LiveEngine_Render(self->engine, self->backBuffer);
    return 0;
}

/* 0F4470: Live_SetPresence - NULL: as before */
void Live_SetPresence(const byte *joinable, const byte *online, const byte *playing, const byte *voice, XOnline *live, int user, const XNetId *session)
{
    if (session) g_PresenceSession = *session;
    if (joinable) g_bPresenceJoinable = *joinable;
    if (online) g_bPresenceOnline = *online;
    if (playing) g_bPresencePlaying = *playing;
    if (voice) g_bPresenceVoice = *voice;
    Live_SendPresence(live, user);
}

/* 0F4530: Live_UpdateHeadsets */
void Live_UpdateHeadsets(XOnline *self)
{
    unsigned micIn, micOut, phoneIn, phoneOut;
    int mics = XGetDeviceChanges_xb(XDEVICE_TYPE_VOICE_MICROPHONE_, &micIn, &micOut);
    int phones = XGetDeviceChanges_xb(XDEVICE_TYPE_VOICE_HEADPHONE_, &phoneIn, &phoneOut);
    if (mics || phones) {
        self->microphones = (self->microphones & ~micOut) | micIn;
        self->headphones = (self->headphones & ~phoneOut) | phoneIn;
        for (int i = 0; i < LIVE_LOGON_USERS; i++) {
            LiveAccount *account = &self->accounts[i];
            unsigned bit = 1u << i;
            if (!account->signedIn || (account->xuid.dwUserFlags & XONLINE_USER_VOICE_NOT_ALLOWED) || account->guest) continue;
            g_bPresenceVoice = FALSE;
            if (account->headset) {
                if ((micOut | phoneOut) & bit) account->headset = FALSE;
            } else if ((self->microphones & bit) && (self->headphones & bit)) g_bPresenceVoice = account->headset = TRUE;
            Live_SendPresence(self, i);
        }
    }
    g_bPresenceVoice = self->accounts[Live_SignedInUserIndex(&g_XOnline)].headset == TRUE;
    Live_SendPresence(self, Live_SignedInUserIndex(&g_XOnline));
}
