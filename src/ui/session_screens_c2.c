/* session_screens_c2.c - messages of the network session on the screen, the list of local servers, the watch over the network cable
 * (decompiled from default.xbe) */
#include "net_session_c2.h"
enum { CABLE_CHECK_TIME = 500, REFRESH_TIME = 500, LATENCY_TIME_MAX = 2000, ADDRESS_TIME_MAX = 5000, SCREEN_FRAMES = 5, MODAL_PAUSES = 1000 };
#define LATENCY_MAX 0.35f                            /* seconds */
#define BUSYLOOP_TIME 35                             /* milliseconds */
void HostRestartMap(void);
int Xbox_IsSinglePlayer(void);
int Xbox_IsTraining(void);
void LoadScreen_Progress(const char *text, int step, int x);
GLOBAL(byte, g_552309);                              /* 552309: the menus take commands */
GLOBAL(int, loadscreen_max);                         /* 5520A8 */
GLOBAL(int, loadscreen_count);                       /* 37A5B8 */
GLOBAL(Stopwatch, g_BusyLoopTimer);                  /* 5D3538 */
GLOBAL(byte, g_bBusyLoopTimerMade);                  /* 5D3558 */
GLOBAL(unsigned, g_CableCheckTime);                  /* 5BD9D0 */
GLOBAL(int, g_ServerRefreshTime);                    /* 5BD9D4 */
GLOBAL(int, g_LatencyCheckTime);                     /* 5BD9C8 */
GLOBAL(int, g_LatencyTime);                          /* 5BD9CC: how long it has been too high */

/* 0E8B60: BusyLoop_Tick - keeps the loading bar moving while the program waits for the network */
void BusyLoop_Tick(void)
{
    if (!(g_bBusyLoopTimerMade & 1)) {
        g_bBusyLoopTimerMade |= 1;
        CStopwatch_Construct(&g_BusyLoopTimer);
    }
    if (!g_BusyLoopTimer.running) Stopwatch_Restart(&g_BusyLoopTimer);
    if (CStopwatch_GetSeconds(&g_BusyLoopTimer) * 1000 < BUSYLOOP_TIME) return;
    Stopwatch_Restart(&g_BusyLoopTimer);
    if (loadscreen_off) return;
    if (loadscreen_count < 0) loadscreen_count = 0;
    loadscreen_count++;
    if (loadscreen_count > loadscreen_max) loadscreen_max = loadscreen_count;
    LoadScreen_Progress("busyloop", loadscreen_count, 0);
}

static void ServerBrowser_AddStatusCell(UIRow *row, const wchar16 *text)
{
    WString s;
    WString_ConstructText(&s, text);
    UIRow_AddLabel(row, g_ColorTableText, &s, g_ColorTableBack);
    WString_Destroy(&s);
}
/* one row that says that the console is searching; the row object itself was never freed */
void ServerBrowser_ShowStatus(UITable *table, const wchar16 *lastCell)
{
    UIRow *row;
    UITable_Clear(table);
    row = malloc(sizeof *row);
    if (row) UIRow_Construct(row);
    ServerBrowser_AddStatusCell(row, u"Please wait");
    ServerBrowser_AddStatusCell(row, u". . . .");
    ServerBrowser_AddStatusCell(row, lastCell);
    UIRowVector_PushBack(&table->rows, row);
}
static void HostVector_Free(HostVector *self)
{
    if (self->begin) free(self->begin);
    self->begin = self->end = self->capacity = NULL;
}
static void ServerBrowser_ForgetHosts(GameSession *session)
{
    HostVector_Free(&session->m_foundHosts);
    HostVector_Free(&session->m_hosts);
    g_bBrowseStatusShown = g_bBrowseListEmpty = TRUE;
}

/* 0E8E00: ServerBrowser_Reset */
void ServerBrowser_Reset(void)
{
    Stopwatch_Restart(&g_GameSession.m_browseTimer);
    ServerBrowser_ShowStatus(ServerBrowser_Table(), u"Searching");
    ServerBrowser_ForgetHosts(&g_GameSession);
}

/* 0F12F0: GameSession_StartBrowse */
void GameSession_StartBrowse(GameSession *self)
{
    GameSession_SendFindGame(self);
    Stopwatch_Restart(&self->m_browseTimer);
    self->m_state = SESSION_BROWSING;
    ServerBrowser_ShowStatus(ServerBrowser_Table(), u"Searching");
    ServerBrowser_ForgetHosts(self);
}

/* 0E9000: Cmd_SystemLinkRefreshServerList */
void Cmd_SystemLinkRefreshServerList(void)
{
    int now;
    ServerBrowser_Reset();
    if (!g_ServerRefreshTime) g_ServerRefreshTime = GetTickCount();
    now = GetTickCount();
    if (now - g_ServerRefreshTime > REFRESH_TIME) {
        GameSession_SendFindGame(&g_GameSession);
        Stopwatch_Restart(&g_GameSession.m_browseTimer);
    }
    g_ServerRefreshTime = now;
}

/* 0E90A0: Cmd_SystemLinkStopBrowseRequest */
void Cmd_SystemLinkStopBrowseRequest(void)
{
    Stopwatch_Restart(&g_GameSession.m_browseTimer);
    g_GameSession.m_state = SESSION_IDLE;
}

/* 0E9090: Cmd_SystemLinkSendBrowseRequest */
void Cmd_SystemLinkSendBrowseRequest(void) { GameSession_StartBrowse(&g_GameSession); }

/* 0E8DF0: Cmd_SystemLinkConnect */
void Cmd_SystemLinkConnect(void) { GameSession_ConnectSelected(&g_GameSession); }

/* 0E90F0: Cmd_SystemLinkSetup */
void Cmd_SystemLinkSetup(void) { GameSession_F1770(FALSE, &g_GameSession, TRUE); }

/* 0E9110: Cmd_HostRestart */
void Cmd_HostRestart(void) { HostRestartMap(); }

/* 0E9120: GameSession_WaitForAddress */
const XNetAddr *GameSession_WaitForAddress(void)
{
    int end = GetTickCount() + ADDRESS_TIME_MAX;
    while (!g_GameSession.m_haveAddress) {
        GameSession_PollAddress(&g_GameSession);
        if (GetTickCount() >= end) SessionScreen_NetworkNotFound();
    }
    return &g_GameSession.m_address;
}

/* 0E9170: NetCable_UpdateDialog */
void NetCable_UpdateDialog(void)
{
    if (!g_GameSession.m_cableNeeded || !g_552309) return;
    if (!UI_IsDialogOpen("NetworkCableUnplugged")) {
        if (g_GameSession.m_cableConnected) return;
        Cbuf_AddText("xbui open NetworkCableUnplugged\n");
        g_bUIPausesGame = TRUE;
    } else if (g_GameSession.m_cableConnected) {
        Cbuf_AddText("xbui back NetworkCableUnplugged\n");
        g_bUIPausesGame = g_pActiveScreen && g_pActiveScreen->modal == MODAL_PAUSES;
        if (!g_bLauncherUI && Xbox_IsSinglePlayer() && !cl_intermission)
            Cbuf_AddText(Xbox_IsTraining() ? "xbui open InGame_RootTutorial\n" : "xbui open InGame_RootSinglePlayer\n");
    }
}

/* 0E9240: NetCable_Check */
void NetCable_Check(unsigned time)
{
    unsigned elapsed;
    if (!g_GameSession.m_cableConnected && UI_IsDialogOpen("SuperLauncher_SystemLink")) g_GameSession.m_cableNeeded = TRUE;
    if (g_CableCheckTime) g_CableCheckTime = GetTickCount() - (CABLE_CHECK_TIME + 1);     /* so it is always checked */
    elapsed = time - g_CableCheckTime;
    if (time < g_CableCheckTime) elapsed--;
    if (elapsed <= CABLE_CHECK_TIME) return;
    g_CableCheckTime = time;
    g_GameSession.m_cableConnected = XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE;
    if (g_GameSession.m_cableConnected) g_GameSession.m_cableNeeded = TRUE;
    NetCable_UpdateDialog();
}

static void Session_LiveFrame(void)
{
    Live_Frame(&g_XOnline);
    Scr_F4CD0();
    Session_F79F0(g_XObj5590A8);
}
/* the program goes on with the message only; it is left through a restart */
static void Session_ShowFrame(void)
{
    SCR_UpdateScreen(TRUE);
    Cbuf_Execute();
    Controller_Update();
    IN_Commands(TRUE);
}
static void Session_ShowMessageForever(void)
{
    g_bUIPausesGame = loadscreen_off = TRUE;
    for (;;) {
        NetCable_Check(GetTickCount());
        g_bInputBlocked = FALSE;
        Session_ShowFrame();
    }
}
static void Session_ShowMessageFrames(void)
{
    g_bUIPausesGame = loadscreen_off = TRUE;
    for (int i = 0; i < SCREEN_FRAMES; i++) {
        Session_LiveFrame();
        SCR_UpdateScreen(TRUE);
        Cbuf_Execute();
    }
}

/* 0E92C0: SessionScreen_HostQuitting */
void SessionScreen_HostQuitting(void)
{
    if (UI_IsDialogOpen("HostQuiting")) return;
    Cbuf_AddText("xbui open HostQuiting\n");
    Session_ShowMessageFrames();
}

/* 0E9320: CL_OnDisconnect */
void CL_OnDisconnect(void)
{
    if (UI_IsDialogOpen("LostHost")) return;
    Cbuf_AddText("xbui open LostHost\n");
    if (g_bLauncherUI) return;
    g_bUIPausesGame = loadscreen_off = TRUE;
    for (;;) {
        NetCable_Check(GetTickCount());
        GameSession_ReceiveStreams(&g_GameSession);
        Session_LiveFrame();
        Session_ShowFrame();
    }
}

static void Session_ShowMessageOnline(void)
{
    g_bUIPausesGame = loadscreen_off = TRUE;
    for (;;) {
        NetCable_Check(GetTickCount());
        Session_LiveFrame();
        Session_ShowFrame();
    }
}

/* 0E93A0: SessionScreen_HostFull */
void SessionScreen_HostFull(void)
{
    if (UI_IsDialogOpen("HostFull")) return;
    Cbuf_AddText("xbui open HostFull\n");
    if (!g_bLauncherUI) Session_ShowMessageOnline();
}

/* 0E9420: SessionScreen_NetworkNotFound */
void SessionScreen_NetworkNotFound(void)
{
    if (UI_IsDialogOpen("NetworkNotFound")) return;
    Cbuf_AddText("xbui open NetworkNotFound\n");
    Session_ShowMessageForever();
}

/* 0E9480: SessionScreen_LiveConnectionLost */
void SessionScreen_LiveConnectionLost(void)
{
    if (UI_IsDialogOpen("LiveConnectionLost")) return;
    Cbuf_AddText("xbui open LiveConnectionLost\n");
    Session_ShowMessageForever();
}

/* 0E94E0: SessionScreen_LiveConnectionLostSurvivable */
void SessionScreen_LiveConnectionLostSurvivable(void)
{
    if (!UI_IsDialogOpen("LiveConnectionLostSurvivable")) Cbuf_AddText("xbui open LiveConnectionLostSurvivable\n");
}

/* 0E9500: SessionScreen_HostKicked */
void SessionScreen_HostKicked(void)
{
    if (UI_IsDialogOpen("HostKicked")) return;
    Cbuf_AddText("xbui open HostKicked\n");
    Session_ShowMessageOnline();
}

/* 0E9580: SessionScreen_HostChangeMap */
void SessionScreen_HostChangeMap(int changeMap)
{
    if ((byte)changeMap) {
        if (UI_IsDialogOpen("HostChangeMap")) return;
        Cbuf_AddText("xbui open HostChangeMap\n");
    } else {
        if (UI_IsDialogOpen("HostRebootingMap")) return;
        Cbuf_AddText("xbui open HostRebootingMap\n");
    }
    Session_ShowMessageFrames();
}

/* 0E9600: SessionScreen_HighLatency */
void SessionScreen_HighLatency(void)
{
    if (UI_IsDialogOpen("HighLatency")) return;
    Cbuf_AddText("xbui open HighLatency\n");
    Session_ShowMessageForever();
}

/* 0E9660: CL_CheckLatencyTimeout */
void CL_CheckLatencyTimeout(float latency)
{
    int now;
    if (!g_LatencyCheckTime) g_LatencyCheckTime = GetTickCount();
    if (latency <= LATENCY_MAX) {
        g_LatencyTime = 0;
        return;
    }
    now = GetTickCount();
    g_LatencyTime += now - g_LatencyCheckTime;
    g_LatencyCheckTime = now;
    if (g_LatencyTime > LATENCY_TIME_MAX) SessionScreen_HighLatency();
}


WString *WString_AppendSub(WString *self, const WString *from, unsigned position, unsigned count);
void WString_Reallocate(WString *self, unsigned size, unsigned oldLength);
/* 0E8790: WString_AppendText */
WString *WString_AppendText(WString *self, const wchar16 *text, unsigned length)
{
    unsigned size;
    wchar16 *own = (wchar16 *)WString_Text(self);
    if (text >= own && text < own + self->size) return WString_AppendSub(self, self, text - own, length);
    if (length == 0) return self;
    size = self->size + length;
    if (self->reserve < size) WString_Reallocate(self, size, self->size);
    own = (wchar16 *)WString_Text(self);
    if (size) memcpy(own + self->size, text, length * sizeof(wchar16));
    self->size = size;
    own[size] = 0;
    return self;
}
