/* xbox_util_c2.c - small helpers of the Xbox version: select() on one socket, a stopwatch, the "controller unplugged" screens */
#include "../ui/ingame_c2.h"

typedef struct { unsigned count; int sockets[64]; } SocketSet;      /* fd_set */
int select_xb(int unused, SocketSet *readable, SocketSet *writable, SocketSet *failed, const int *timeout);
int QueryPerformanceFrequency(long long *frequency);

static void SocketSet_Add(SocketSet *set, int s)                    /* FD_ZERO, FD_SET */
{
    memset(set, 0, sizeof *set);
    set->sockets[0] = s;
    set->count = 1;
}

/* 0C80C0: Socket_Select - what is possible with the socket now, without waiting (each result may be NULL); returns the sum of select's answers */
int Socket_Select(int *readable, const int *s, int *writable, int *failed)
{
    static const int noWait[2];
    SocketSet set;
    int result = 0, answer;
    if (readable) {
        SocketSet_Add(&set, *s);
        result = answer = select_xb(0, &set, NULL, NULL, noWait);
        *readable = answer == 1;
    }
    if (writable) {
        SocketSet_Add(&set, *s);
        result += answer = select_xb(0, NULL, &set, NULL, noWait);
        *writable = answer == 1;
    }
    if (failed) {
        SocketSet_Add(&set, *s);
        result += answer = select_xb(0, NULL, NULL, &set, noWait);
        *failed = answer == 1;
    }
    return result;
}

/* 0C8230: CStopwatch_Construct */
void CStopwatch_Construct(UIStopwatch *self)
{
    long long frequency;
    self->secondsPerTick = 0;
    self->start = 0;
    self->elapsed = 0;
    self->running = FALSE;
    QueryPerformanceFrequency(&frequency);
    self->secondsPerTick = 1.0f / (xreal)frequency;
}

/* 0C8260: CStopwatch_Start - from zero */
void CStopwatch_Start(UIStopwatch *self)
{
    self->elapsed = 0;
    QueryPerformanceCounter(&self->start);
    self->running = TRUE;
}

/* 0C8290: CStopwatch_Stop */
void CStopwatch_Stop(UIStopwatch *self)
{
    long long now;
    if (!self->running) return;
    QueryPerformanceCounter(&now);
    self->elapsed += now - self->start;
    self->start = 0;
    self->running = FALSE;
}

/* 0C82E0: CStopwatch_GetSeconds */
float CStopwatch_GetSeconds(UIStopwatch *self)
{
    long long ticks = self->elapsed, now;
    if (self->running) {
        QueryPerformanceCounter(&now);
        ticks += now - self->start;
    }
    return ticks * (xreal)self->secondsPerTick;
}

/* --- controllers */
GLOBAL(byte, g_bControllerUnplugged);           /* 55230A: the screen below is shown */
GLOBAL(byte, g_bControllerPluggedIn);           /* 55230C: a controller took over */
GLOBAL(byte, s_bAllControllersIn);              /* 5BD994 */
GLOBAL(byte, s_bUnpluggedScreen);               /* 5BD995 */
GLOBAL(int, g_bUIPausesGame);                   /* 551CBC */
GLOBAL(int, g_bLauncherUI);                     /* 551854 */
GLOBAL(int, g_bShutdownHook);                   /* 55184C: the client DLL's mouse functions may be called */
GLOBAL(int, g_iMouseButtons);                   /* 526D44 */
typedef void (*MouseEventFn)(int buttons);
GLOBAL(MouseEventFn, cl_funcs_pIN_MouseEvent);  /* 7D6CCC */
typedef struct { char m_x0[0x108]; gamepad_t pads[4]; } GamepadInput;
GLOBAL(GamepadInput, g_InputState);             /* 384E70 */
void XBInput_GetInput(GamepadInput *input);
int Xbox_IsTraining(void);
LaunchData *GetLaunchData(void);
void UI_BackIfNotPaused(void);
enum { GAMEMODE_TRAINING = 2, GAMEMODE_SINGLEPLAYER = 3, UISCREEN_MODAL = 1000, UISCREEN_PAUSES = 500 };

/* 0C8330: Controller_ShowUnplugged - opens or closes the screen that asks for controller 1 to 4;
 * anyController: nobody has chosen one yet */
void Controller_ShowUnplugged(byte anyController, byte unplugged)
{
    static const char *const screens[4][2] = {
        { "xbui open ControllerUnpluggedOne\n", "xbui open ControllerUnpluggedOneSP\n" },
        { "xbui open ControllerUnpluggedTwo\n", "xbui open ControllerUnpluggedTwoSP\n" },
        { "xbui open ControllerUnpluggedThree\n", "xbui open ControllerUnpluggedThreeSP\n" },
        { "xbui open ControllerUnpluggedFour\n", "xbui open ControllerUnpluggedFourSP\n" } };
    int singlePlayer = FALSE;
    if (anyController) return;
    if (!g_bLauncherUI && !g_fOnlineGame && !g_fLinkGame && (g_iGameMode == GAMEMODE_SINGLEPLAYER || g_iGameMode == GAMEMODE_TRAINING)) singlePlayer = TRUE;
    if (g_74A27C) singlePlayer = FALSE;
    if (unplugged) {
        if (s_bUnpluggedScreen) {
            if (g_pActiveScreen && g_pActiveScreen->modal >= UISCREEN_MODAL) return;
            s_bUnpluggedScreen = FALSE;         /* something else closed it: open it again */
        }
        if ((unsigned)g_iActiveGamepad < 4) Cbuf_AddText(screens[g_iActiveGamepad][singlePlayer]);
        g_bUIPausesGame = TRUE;
        g_bControllerUnplugged = TRUE;
        s_bUnpluggedScreen = TRUE;
        return;
    }
    if (!s_bUnpluggedScreen) return;
    g_bUIPausesGame = FALSE;
    g_bControllerPluggedIn = TRUE;
    s_bUnpluggedScreen = FALSE;
    if (g_pActiveScreen && g_pActiveScreen->below && g_pActiveScreen->below->modal == UISCREEN_PAUSES) g_bUIPausesGame = TRUE;
    Cbuf_AddText("xbui back\n");
    if (!g_bLauncherUI && UI_FindOpenDialog("Scoreboard")) UI_BackIfNotPaused();
    if (singlePlayer) Cbuf_AddText(Xbox_IsTraining() ? "xbui open InGame_RootTutorial\n" : "xbui open InGame_RootSinglePlayer\n");
    g_bControllerUnplugged = FALSE;
}

/* 0C84D0: Controller_Update - reads the controllers and watches the one that is played with */
void Controller_Update(void)
{
    int i;
    if (!g_bXboxUILauncher) return;
    XBInput_GetInput(&g_InputState);
    if (g_bLauncherUI && !g_552309) {
        /* in the menus any controller will do until one was chosen */
        int missing = 0;
        for (i = 0; i < 4; i++) if (!g_Gamepads[i].hDevice) missing++;
        if (!s_bAllControllersIn && missing < 4) s_bAllControllersIn = TRUE;
    } else {
        gamepad_t *pad = &g_Gamepads[g_iActiveGamepad];
        if (pad->bRemoved) {
            if (!g_bControllerUnplugged) Controller_ShowUnplugged(FALSE, TRUE);
        } else if (g_bControllerUnplugged) {
            if (pad->hDevice) Controller_ShowUnplugged(FALSE, FALSE);
        } else if (!pad->hDevice && !g_bControllerPluggedIn) {
            if (!g_bLauncherUI) Controller_ShowUnplugged(FALSE, TRUE);
            else {
                const LaunchData *launch = GetLaunchData();
                if (launch && launch->mode == LAUNCH_MENU) {
                    g_iActiveGamepad = launch->controller;
                    Controller_ShowUnplugged(FALSE, TRUE);
                } else {
                    /* not back from a game: take the first controller */
                    int count = 0, first = -1;
                    for (i = 3; i >= 0; i--)
                        if (g_Gamepads[i].hDevice) {
                            first = i;
                            count++;
                        }
                    if (count > 0) {
                        g_iActiveGamepad = first;
                        g_bControllerPluggedIn = TRUE;
                    }
                }
            }
        }
    }
    if (g_bShutdownHook && cl_funcs_pIN_MouseEvent) cl_funcs_pIN_MouseEvent(g_iMouseButtons);
    if (g_bControllerUnplugged) Controller_ShowUnplugged(g_bLauncherUI && !g_552309, TRUE);
}

/* --- copying the maps to the hard disk in the background (cache_copy_c2.c) */
GLOBAL(byte, g_bCacheReady552D68);              /* 552D68: everything is copied */
GLOBAL(byte, g_bCacheCopyStarted);              /* 552D69 */
GLOBAL(void *, g_hCacheCopyThread);             /* 552D6C */
GLOBAL(UIStopwatch, g_CacheCopyTime);           /* 552D70 */
int GetExitCodeThread(void *thread, int *code);

/* 0C5E70: CacheCopy_CheckDone */
void CacheCopy_CheckDone(void)
{
    int code = 0;
    if (g_bCacheReady552D68 || !g_bCacheCopyStarted || !g_hCacheCopyThread) return;
    GetExitCodeThread(g_hCacheCopyThread, &code);
    if (code == 1) {
        g_bCacheReady552D68 = TRUE;
        CStopwatch_GetSeconds(&g_CacheCopyTime);        /* was logged once */
    }
}
