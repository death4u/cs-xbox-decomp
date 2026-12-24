/* startup_w13.c - the start-up path after w8: CS_main's remaining callees (agent w13) */
#include "plat_stats.h"
#include "plat_svt.h"
#include "startup_w13.h"

/* 0BA550: Lang_Init (the language id -> name table; ids are XGetLanguage's) */
void Lang_Init(void)
{
    int id;
    Lang_Clear();
    id = 1; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "English", 7);
    id = 2; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "English", 7);
    id = 3; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "English", 7);
    id = 4; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "French", 6);
    id = 5; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "Spanish", 7);
    id = 6; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "Italian", 7);
    id = 7; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "Korean", 6);
    id = 8; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "English", 7);
    id = 9; MStr_AssignPtr(MapIS_Index(&g_LangNames, &id), "English", 7);
}

/* 0BABF0: Lang_SetGame (edx = game): remember the game directory and load "D:\<game><suffix>" (the "T:\" string is
 * built but unused) */
int Lang_SetGame(const char *game)
{
    msvc_string t, d, p, arg;
    unsigned n = 0;
    while (game[n]) n++;
    MStr_AssignPtr(&g_LangGame, game, n);
    MSTR_INIT(&t); MStr_AssignPtr(&t, "T:\\", 3);
    MSTR_INIT(&d); MStr_AssignPtr(&d, "D:\\", 3);
    MStr_Concat(&arg, MStr_Concat(&p, &d, &g_LangGame), &g_LangFileSuffix);
    n = Lang_LoadFile(arg);
    if (p.res >= 16 && p.bx.ptr) free(p.bx.ptr);
    if (d.res >= 16 && d.bx.ptr) free(d.bx.ptr);
    if (t.res >= 16 && t.bx.ptr) free(t.bx.ptr);
    return n;
}

/* 0C2710: LinkEntityTable_Init (enter the exports the engine looks up by name: the client's studio interface, the
 * server's blending interface and a few entity classes, which keeps them linked) */
void LinkEntityTable_Init(void)
{
    exptab_pair p;
    exptab_result r;
    p.name = "HUD_GetStudioModelInterface"; p.fn = (void *)HUD_GetStudioModelInterface; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "Server_GetBlendingInterface"; p.fn = (void *)Server_GetBlendingInterface; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "light"; p.fn = (void *)light; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "ammo_9mm"; p.fn = (void *)ammo_9mm; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "item_suit"; p.fn = (void *)item_suit; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "func_door"; p.fn = (void *)func_door; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "cycler_sprite"; p.fn = (void *)cycler_sprite; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "info_target"; p.fn = (void *)info_target; ExportTable_Insert(ExportTable_Get(), &p, &r);
    p.name = "env_beam"; p.fn = (void *)env_lightning; ExportTable_Insert(ExportTable_Get(), &p, &r);
}

/* 0BD7E0: Input_Init (XBInput_CreateGamepads of the XDK samples, with XInitDevices: open the inserted controllers
 * and take their first state; stdcall) */
void Input_Init(void *state)
{
    XBInput *in = state;
    DWORD mask, i, b;
    XInitDevices(in->ntypes, in->types);
    mask = XGetDevices(XDEVICE_TYPE_GAMEPAD);
    for (i = 0; i < 4; i++) {
        XBGAMEPAD *g = &in->gamepads[i];
        memset(&in->states[i], 0, sizeof(XINPUT_STATE));
        memset(g, 0, sizeof(XBGAMEPAD));
        if (!(mask & (1u << i))) continue;
        g->hDevice = XInputOpen(XDEVICE_TYPE_GAMEPAD, i, XDEVICE_NO_SLOT, &in->poll);
        if (!g->hDevice) continue;
        XInputGetCapabilities(g->hDevice, &g->caps);
        XInputGetState(g->hDevice, &in->states[i]);
        g->wLastButtons = in->states[i].Gamepad.wButtons;
        for (b = 0; b < 8; b++)
            g->bLastAnalogButtons[b] = in->states[i].Gamepad.bAnalogButtons[b] > XINPUT_GAMEPAD_MAX_CROSSTALK;
    }
}

/* 019820: Profile_LoadCurrent (the defaults, then the current profile's name from T:\CurrentProfile.dat; the
 * signature is computed and the stored one read, but they are not compared) */
int Profile_LoadCurrent(void)
{
    XCALCSIG_SIGNATURE sig, stored;
    DWORD got, pos;
    HANDLE h, calc;
    memcpy(g_ProfileState, g_DefaultProfile, PROFILE_SIZE);
    h = CreateFileA("T:\\CurrentProfile.dat", GENERIC_READ, 0, 0, OPEN_EXISTING, 0x8000080, 0);
    if (h == INVALID_HANDLE_VALUE) return 1;
    if (!ReadFile(h, g_ProfileState, 0x20, &got, 0) || got != 0x20) goto fail;
    calc = XCalculateSignatureBegin(0);
    if (calc == INVALID_HANDLE_VALUE) goto fail;
    if (XCalculateSignatureUpdate(calc, g_ProfileState, 0x20)) { XCalculateSignatureEnd(calc, &sig); goto fail; }
    if (XCalculateSignatureEnd(calc, &sig)) { XCalculateSignatureEnd(calc, &sig); goto fail; }
    if (!ReadFile(h, &stored, sizeof stored, &got, 0) || got != sizeof stored) goto fail;
    pos = SetFilePointer(h, 0, 0, FILE_CURRENT);
    if (GetFileSize(h, 0) != pos) goto fail;
    return CloseHandle(h) ? 0 : 2;
fail:
    CloseHandle(h);
    return 2;
}

/* 0191F0: Profile_LoadData (ebx = profile, whose name is set): the profile from the save game "Profile: <name>",
 * data.bin = version, profile, signature of both; anything wrong gives the defaults */
int Profile_LoadData(byte *profile)
{
    XCALCSIG_SIGNATURE sig, stored;
    DWORD got, version, pos;
    HANDLE h, calc;
    WCHAR name[16];
    WCHAR title[128] = { 'P', 'r', 'o', 'f', 'i', 'l', 'e', ':', ' ' };
    char dir[0x104], path[0x104], *e;
    int i;
    lstrcpynW(name, (const WCHAR *)profile, 16);
    lstrcpynW(title + 9, name, 119);
    if (XCreateSaveGame("U:\\", title, OPEN_EXISTING, 0, dir, 0x104)) {
        memcpy(profile, g_DefaultProfile, PROFILE_SIZE);
        return 1;
    }
    for (i = 0; (path[i] = dir[i]); i++) ;
    for (e = path; *e; e++) ;
    memcpy(e, "data.bin", 9);
    h = CreateFileA(path, GENERIC_READ, 0, 0, OPEN_EXISTING, 0x8000080, 0);
    if (h == INVALID_HANDLE_VALUE) goto defaults;
    if (!ReadFile(h, &version, 4, &got, 0) || got != 4 || version != PROFILE_VERSION) goto fail;
    if (!ReadFile(h, profile, PROFILE_SIZE, &got, 0) || got != PROFILE_SIZE) goto fail;
    calc = XCalculateSignatureBegin(0);
    if (calc == INVALID_HANDLE_VALUE) goto fail;
    if (XCalculateSignatureUpdate(calc, &version, 4) || XCalculateSignatureUpdate(calc, profile, PROFILE_SIZE)) {
        XCalculateSignatureEnd(calc, &sig);
        goto fail;
    }
    if (XCalculateSignatureEnd(calc, &sig)) { XCalculateSignatureEnd(calc, &sig); goto fail; }
    if (!ReadFile(h, &stored, sizeof stored, &got, 0) || got != sizeof stored) goto fail;
    pos = SetFilePointer(h, 0, 0, FILE_CURRENT);
    if (GetFileSize(h, 0) != pos) { CloseHandle(h); return 2; }
    if (!CloseHandle(h)) goto defaults;
    lstrcpynW((WCHAR *)profile, name, 16);
    for (i = 0; i < 20; i++)
        if (sig.Signature[i] != stored.Signature[i]) goto defaults;
    return 0;
fail:
    CloseHandle(h);
defaults:
    memcpy(profile, g_DefaultProfile, PROFILE_SIZE);
    return 2;
}

/* 0E4980: XboxUI_InitLauncher (the front end's commands; the ones of features the Xbox build dropped do nothing) */
void XboxUI_InitLauncher(void)
{
    g_bXboxUILauncher = 1;
    Cmd_AddCommand("StartScreenSimulate", XUI_StartScreenSimulate);
    Cmd_AddCommand("MainMenuSimulate", XUI_MainMenuSimulate);
    Cmd_AddCommand("PrintProfileName", XUI_PrintProfileName);
    Cmd_AddCommand("PlayCredits", XUI_PlayCredits);
    Cmd_AddCommand("LaunchTrainingMap", XUI_LaunchTrainingMap);
    Cmd_AddCommand("ResetProfileTrainingMode", XUI_Nop);
    Cmd_AddCommand("SinglePlayerMatchOptionsAccept", XUI_SinglePlayerMatchOptionsAccept);
    Cmd_AddCommand("SinglePlayerMatchOptionsReset", XUI_SinglePlayerMatchOptionsReset);
    Cmd_AddCommand("SinglePlayerMatchOptionsSimulate", XUI_SinglePlayerMatchOptionsSimulate);
    Cmd_AddCommand("SinglePlayerMatchCustomOptionsReset", XUI_SinglePlayerMatchCustomOptionsReset);
    Cmd_AddCommand("SinglePlayerMatchCustomOptionsSimulate", XUI_SinglePlayerMatchCustomOptionsSimulate);
    Cmd_AddCommand("SinglePlayerMatchBotOptionsRecord", XUI_SinglePlayerMatchBotOptionsRecord);
    Cmd_AddCommand("SinglePlayerMatchBotOptionsRestore", XUI_SinglePlayerMatchBotOptionsRestore);
    Cmd_AddCommand("SinglePlayerMatchBotOptionsReset", XUI_SinglePlayerMatchBotOptionsReset);
    Cmd_AddCommand("SetCurrentOnlineOptions", XUI_SetCurrentOnlineOptions);
    Cmd_AddCommand("ControllerSetupSimulate", XUI_ControllerSetupSimulate);
    Cmd_AddCommand("ControllerOptionsSimulate", XUI_ControllerOptionsSimulate);
    Cmd_AddCommand("SinglePlayerStartSession", XUI_SinglePlayerStartSession);
    Cmd_AddCommand("LocalServerOptionsAccept", XUI_LocalServerOptionsAccept);
    Cmd_AddCommand("LocalServerOptionsReset", XUI_LocalServerOptionsReset);
    Cmd_AddCommand("LocalServerOptionsSimulate", XUI_LocalServerOptionsSimulate);
    Cmd_AddCommand("LocalServerCustomOptionsReset", XUI_LocalServerCustomOptionsReset);
    Cmd_AddCommand("LocalServerCustomOptionsSimulate", XUI_LocalServerCustomOptionsSimulate);
    Cmd_AddCommand("SystemLinkStartSession", XUI_SystemLinkStartSession);
    Cmd_AddCommand("SystemLinkEndSession", XUI_SystemLinkEndSession);
    Cmd_AddCommand("LocalServerBrowseServersSimulate", XUI_LocalServerBrowseServersSimulate);
    Cmd_AddCommand("LiveMainScreenSimulate", XUI_LiveMainScreenSimulate);
    Cmd_AddCommand("LiveServerOptionsInit", XUI_LiveServerOptionsInit);
    Cmd_AddCommand("LiveServerOptionsAccept", XUI_LiveServerOptionsAccept);
    Cmd_AddCommand("LiveServerOptionsReset", XUI_LiveServerOptionsReset);
    Cmd_AddCommand("LiveServerOptionsSimulate", XUI_LiveServerOptionsSimulate);
    Cmd_AddCommand("LiveServerQOSSimulate", XUI_LiveServerQOSSimulate);
    Cmd_AddCommand("LiveServerCustomOptionsReset", XUI_LiveServerCustomOptionsReset);
    Cmd_AddCommand("LiveServerCustomOptionsSimulate", XUI_LiveServerCustomOptionsSimulate);
    Cmd_AddCommand("LiveOptiMatchOptionsInit", XUI_LiveOptiMatchOptionsInit);
    Cmd_AddCommand("LiveOptiMatchOptionsAccept", XUI_LiveOptiMatchOptionsAccept);
    Cmd_AddCommand("LiveOptiMatchOptionsReset", XUI_LiveOptiMatchOptionsReset);
    Cmd_AddCommand("LiveOptiMatchOptionsSimulate", XUI_LiveOptiMatchOptionsSimulate);
    Cmd_AddCommand("LivePlayersListSimulate", XUI_LivePlayersListSimulate);
    Cmd_AddCommand("LiveLeaderboardOptionsInit", XUI_LiveLeaderboardOptionsInit);
    Cmd_AddCommand("LiveLeaderboardOptionsAccept", XUI_LiveLeaderboardOptionsAccept);
    Cmd_AddCommand("LiveLeaderboardDisplayInit", XUI_LiveLeaderboardDisplayInit);
    Cmd_AddCommand("LiveLeaderboardDisplayTop", XUI_LiveLeaderboardDisplayTop);
    Cmd_AddCommand("LiveLeaderboardDisplayFindMe", XUI_LiveLeaderboardDisplayFindMe);
    Cmd_AddCommand("LiveLeaderboardDisplayDetails", XUI_LiveLeaderboardDisplayDetails);
    Cmd_AddCommand("LiveLeaderboardDisplayStop", XUI_LiveLeaderboardDisplayStop);
    Cmd_AddCommand("LiveLeaderboardDisplayPageUp", XUI_LiveLeaderboardDisplayPageUp);
    Cmd_AddCommand("LiveLeaderboardDisplayPageDown", XUI_LiveLeaderboardDisplayPageDown);
    Cmd_AddCommand("LiveLeaderboardDisplaySimulate", XUI_LiveLeaderboardDisplaySimulate);
    Cmd_AddCommand("LiveLeaderboardResetAllBoardsOpen", XUI_Nop);
    Cmd_AddCommand("LiveLeaderboardResetUserBoardsOpen", XUI_Nop);
    Cmd_AddCommand("LiveLeaderboardResetUserBoardOpen", XUI_Nop);
    Cmd_AddCommand("LiveBrowseServersSimulate", XUI_LiveBrowseServersSimulate);
    Cmd_AddCommand("DoNothing", XUI_Nop);
}

/* 0AD250: Sys_InitArgv (eax = cmdline): split the command line in place into host_parms.argv (argv[0] is the program
 * name), then COM_InitArgv takes them over */
void Sys_InitArgv(char *cmdline)
{
    signed char *s = (signed char *)cmdline;
    int argc = 1;
    host_parms.argc = 1;
    g_largv[0] = (char *)g_pszProgName;
    if (*s) {
        for (;;) {
            if (argc >= 100 || !*s) break;
            while (*s && (*s <= ' ' || *s > '~')) s++;
            if (!*s) break;
            g_largv[argc++] = (char *)s;
            host_parms.argc = argc;
            while (*s > ' ' && *s <= '~') s++;
            if (!*s) break;
            *s++ = 0;
            argc = host_parms.argc;
            if (!*s) break;
        }
    }
    host_parms.argv = g_largv;
    COM_InitArgv(g_largv, argc);
    host_parms.argc = com_argc;
    host_parms.argv = com_argv;
}

/* 0C2960: Launcher_C2960 (empty in the release build; RunEngine passes "xbox_cs_game") */
void Launcher_C2960(const char *name)
{
}

/* 0AF8B0: VideoMode_Create (the launcher's video mode object: 640x480x16) */
void VideoMode_Create(void)
{
    byte *v;
    g_bVideoMode = 1;
    v = malloc(0x23C);
    if (!v) { videomode = 0; return; }
    *(int *)(v + 0x190) = 0;
    *(int *)(v + 0x194) = 0;
    v[0x198] = 0;
    *(int *)(v + 0x184) = 640;
    *(int *)(v + 0x188) = 480;
    *(int *)(v + 0x18C) = 16;
    *(const void **)v = &g_CVideoMode_vtbl;
    v[0x22C] = 0;
    videomode = (w13_IObj *)v;
}

/* 0AFAF0: CGame_Init (thiscall): keep the instance, create the game's event */
byte CGame_Init(void *self, void *instance)
{
    byte *g = self;
    *(void **)(g + 0x10) = instance;
    *(HANDLE *)(g + 8) = CreateEventA(0, 0, 0, 0);
    return *(HANDLE *)(g + 8) != 0;
}

/* 0ACFA0: Live_FindSignedInUser (edx = the online state): the gamertag of the first of the four users who is signed
 * in (and not a guest) */
char *Live_FindSignedInUser(byte *online)
{
    int i;
    for (i = 0; i < 4; i++)
        if (*(int *)(online + 0x268 + 0x28 * i) && !*(int *)(online + 0x270 + 0x28 * i))
            return (char *)online + 0x24C + 0x28 * i;
    return 0;
}

/* 0AD8A0: RunEngine (ecx = basedir; the launcher's main): command line, file system, video mode, game and engine,
 * then the start-up movies and menus and the frame loop until the engine quits (1 = restart, 2 = failed) */
int RunEngine(const char *basedir, const char *instance, const char *cmdline, const char *launchcmd)
{
    msvc_string cachetree;
    char hd[16], dvd[16], name[16];
    int ret = 0, id;
    byte live, fromLive;
    void (*idle)(void);
    int *ld;
    w8_IFileSystem *fs;
    char *p;
    { const char *s = cmdline; char *d = g_szOrigCmdLine; while ((*d++ = *s++)) ; }
    CInitTracker_Init(&g_InitTracker, "Sys_InitArgv(orig_command)", "Sys_ShutdownArgv()", 0);
    Sys_InitArgv(g_szOrigCmdLine);
    eng->vtbl->SetQuitting(eng, 0);
    CInitTracker_Init(&g_InitTracker, "FileSystem_Init(basedir)", "FileSystem_Shutdown()", 0);
    { const char *s = basedir; char *d = g_szBaseDir; while ((*d++ = *s++)) ; }
    host_parms.basedir = g_szBaseDir;
    fs = malloc(0x60);
    if (fs) {
        fs = CFileSystem_Construct(fs);
        *(const void **)fs = &g_CFileSystemXbox_vtbl;
    }
    g_pFileSystem = fs;
    g_pFileSystemXbox = (w8_IFileCache *)&g_FileSystemXbox;
    if (fs) FileSystem_Init();
    Launcher_C2960("xbox_cs_game");
    VideoMode_Create();
    g_FrameRate379FA8 = 30;
    if (strstr(cmdline, "+mp_dedicated_server 1")) g_FrameRate379FA8 = 60;
    if (!videomode->vtbl->Init(videomode, (void *)instance)) goto fs_shutdown;
    live = GameSession_F2CF0();
    fromLive = live != 0;
    {
        byte flag = 0;
        if (!g_bLauncherUI) {
            if (live && !g_dwLaunchDataType) flag = 1;
            GameSession_F1770(flag, g_GameSession, 1);
            if ((!launchcmd || !strstr(launchcmd, "+map")) && g_554E78) GameSession_F0640(g_GameSession);
            else GameSession_ReadCvars(g_GameSession);
            fromLive = 0;
        }
        live = flag;
    }
    if (!w13_game->vtbl->Init(w13_game, (void *)instance)) goto vm_shutdown;
    if (!eng->vtbl->Load(eng, 0, basedir, cmdline)) { ret = 2; goto game_shutdown; }
    g_bEngineLoaded552488 = 1;
    if (g_552495) g_554214 = 11;
    GameSession_F04C0(g_GameSession);
    if (fromLive) {
        UI_CloseAll();
        ClientUI_Command("open SuperLauncher_Live");
        goto loop;
    }
    if (g_bLauncherUI) {
        ld = GetLaunchData();
        if (!ld) {
            idle = 0;
            id = XGetLanguage();
            MStr_ConcatCS(&cachetree, "D:\\CacheTree-", MapIS_Index(&g_LangNames, &id));
            if (!g_bRunningFromDVD && GetFileAttributesA(MSTR(&cachetree)) != INVALID_FILE_ATTRIBUTES) XQueryDriveD();
            else if (Cache_NeedsCopy(&g_bCacheReady552D68)) {
                idle = RunEngine_CacheIdle;
                g_bCacheReady552D68 = 0;
                Cache_StartCopy(&g_bCacheReady552D68);
            }
            Movie_PlayFromMemory("d:\\Media\\Videos\\MGS_Logo.xmv", 1, idle);
            Movie_PlayFromMemory("d:\\Media\\Videos\\Valve_Logo.xmv", 1, idle);
            if (idle && !g_bCacheReady552D68) {
                do {
                    Movie_Idle();
                    if (g_bRebootToDash5522E8) { Xbox_Reboot(); return ret; }
                } while (!g_bCacheReady552D68);
            } else if (g_bRebootToDash5522E8) { Xbox_Reboot(); return ret; }
            if (XGetGameRegion() == 1) Movie_PlayFromMemory("d:\\Media\\Videos\\ESRB.xmv", 1, 0);
            SoundMgr_LoadBank(g_SoundManager, "HDWeapons", 0);
            SoundMgr_LoadBank(g_SoundManager, "HDCounterStrike", 0);
            SoundMgr_LoadStreamBank(g_SoundManager, "HDStreaming", 0);
            UI_CloseAll();
            ClientUI_Command("open SuperLauncher_Root");
            MStr_Destroy(&cachetree);
            goto loop;
        }
        UI_CloseAll();
        ClientUI_Command("open SuperLauncher_MainScreen");
        switch (ld[1]) {
        case 2: ClientUI_Command("open SuperLauncher_Training"); break;
        case 3: ClientUI_Command("open SuperLauncher_SinglePlayerMatch"); break;
        case 4:
            ClientUI_Command("open SuperLauncher_SinglePlayerMatch");
            ClientUI_Command("open SuperLauncher_SinglePlayerMatchOptions");
            *(int *)(*(byte **)(UI_FindDialog("SuperLauncher_SinglePlayerMatch") + 0x380) + 0x9C) = 4;
            break;
        case 5: ClientUI_Command("!enterLive"); break;
        case 6: ClientUI_Command("!SystemLinkSetup;xbui open SuperLauncher_SystemLink"); break;
        }
    } else {
        if (live) {
            p = Live_FindSignedInUser(g_XOnline5616D0);
            if (p) Cvar_DirectSet(&cl_name, p);
        } else {
            WideCharToMultiByte(0, 0, (const WCHAR *)g_ProfileState, -1, name, 16, 0, 0);
            Cvar_DirectSet(&cl_name, name);
        }
        SoundMgr_LoadStreamBank(g_SoundManager, "HDTinnitus", 0);
    }
    SoundMgr_LoadBank(g_SoundManager, "HDWeapons", 0);
    SoundMgr_LoadBank(g_SoundManager, "HDCounterStrike", 0);
    SoundMgr_LoadStreamBank(g_SoundManager, "HDStreaming", 0);
loop:
    while (!g_bRebootToDash5522E8) {
        if (g_bXboxUILauncher && !g_bLevelSoundsLoaded5518A4 && !g_bLauncherUI && g_pszLevelName) {
            _snprintf(hd, 15, "HD%s", g_pszLevelName);
            hd[15] = 0;
            SoundMgr_LoadStreamBank(g_SoundManager, hd, 0);
            _snprintf(dvd, 15, "DVD%s", g_pszLevelName);
            dvd[15] = 0;
            SoundMgr_LoadStreamBank(g_SoundManager, dvd, 1);
            g_bLevelSoundsLoaded5518A4 = 1;
            Xbox_PlayMapAmbience(g_pszLevelName);
            Sound_LevelStart_2F420();
        }
        if (g_bAutoExportResources && g_bXboxUILauncher) {
            g_bAutoExportResources = 0;
            Cbuf_AddText("exportresources\n");
        }
        if (eng->vtbl->GetQuitting(eng)) {
            if (eng->vtbl->GetQuitting(eng) != 1) ret = 1;
            eng->vtbl->Unload(eng);
            goto game_shutdown;
        }
        eng->vtbl->Frame(eng);
    }
    Xbox_Reboot();
    return ret;
game_shutdown:
    w13_game->vtbl->Shutdown(w13_game);
vm_shutdown:
    videomode->vtbl->Shutdown(videomode);
fs_shutdown:
    CInitTracker_Shutdown(&g_InitTracker, "FileSystem_Shutdown()", 0);
    g_pFileSystem->vtbl->RemoveAllSearchPaths(g_pFileSystem);   /* +0C */
    if (g_55194C) g_55194C = 0;
    CInitTracker_Shutdown(&g_InitTracker, "Sys_ShutdownArgv()", 0);
    return ret;
}

/* 0AEDA0: CEngine_Frame (thiscall; CEngine::Frame of sys_engine.cpp): sleep while the app is inactive, measure the
 * frame time (at most 0.25 s, 0.01 if the clock went back) and run a host frame */
int CEngine_Frame(w13_CEngine *e)
{
    w13_IGameV *g = (w13_IGameV *)game;
    xreal t;
    int dummy, st;
    if (!g->vtbl->IsActiveApp(g))
        g->vtbl->SleepUntilInput(g, e->m_nDLLState != 2 ? 20 : 50);
    t = Sys_FloatTime();
    e->m_fCurTime = t;
    e->m_fFrameTime = t - e->m_fOldTime;
    if (e->m_fFrameTime > 0.25) e->m_fFrameTime = 0.25;
    if (g_bEngineBusy) e->m_fFrameTime = 0.0;
    e->m_fOldTime = t;
    if (e->m_fFrameTime < 0.0) e->m_fFrameTime = (double)0.01f;
    if (e->m_nDLLState) {
        st = Host_Frame((float)e->m_fFrameTime, e->m_nDLLState, &dummy);
        if (st != e->m_nDLLState) {
            e->vtbl->SetState(e, st);
            if (e->m_nDLLState == 3) e->vtbl->SetQuitting(e, 1);
            else if (e->m_nDLLState == 5) e->vtbl->SetQuitting(e, 2);
        }
    }
    return e->m_nDLLState;
}

#ifndef DECOMP_TEST
jmp_buf host_abortserver_native;
#endif

/* 05D5D0: Host_Frame (host.c): the session's frame, then Host_RunFrame under host_abortserver, with host_profile */
int Host_Frame(float time, int iState, int *stateInfo)
{
    static double time1, time2;
    int i, c, m;
    GameSession_Frame(g_GameSession);
    if (HOST_SETJMP(HOST_ABORTSERVER)) return giActive;
    giActive = iState;
    *stateInfo = 0;
    if (host_profile.value != 0.0f) time1 = Sys_FloatTime();
    Host_RunFrame(time);
    if (host_profile.value != 0.0f) time2 = Sys_FloatTime();
    if (giStateInfo) {
        *stateInfo = giStateInfo;
        giStateInfo = 0;
        Cbuf_Execute();
    }
    if (host_profile.value != 0.0f) {
        host_profile_timetotal = (xreal)time2 - time1 + host_profile_timetotal;
        if (++host_profile_timecount >= 1000) {
            m = Q_ftol(host_profile_timetotal * (xreal)1000.0 / host_profile_timecount);
            host_profile_timetotal = 0.0;
            host_profile_timecount = 0;
            c = 0;
            for (i = 0; i < svs_maxclients; i++)
                if (*(int *)(svs_clients + 0x5010 * i)) c++;
            Con_Printf("host_profile: %2i clients %2i msec\n", c, m);
        }
    }
    return giActive;
}

#ifndef DECOMP_TEST
jmp_buf host_enddemo_native;
#endif

/* 05D2E0: Host_RunFrame (_Host_Frame of host.c; difftest strips leading underscores from symbols): one frame of the client and the server; the Sys_FloatTime calls whose results are
 * dropped are the release build's leftovers of the host_speeds timing */
void Host_RunFrame(float time)
{
#ifdef PLATFORM_VITA
    int svt_drawn = 0;
#endif
    if (HOST_SETJMP(HOST_ENDDEMO)) return;
    g_551F94 = 0;
    X_C84D0();
    Live_Frame(g_XOnline5616D0);
    Scr_F4CD0();
    Session_F79F0(g_XObj5590A8);
    if (!Host_FilterTime(time)) return;
    PLAT_STAT_BEGIN();
    ((void (W8_THISCALL *)(w8_IFileCache *, byte))((void **)g_pFileSystemXbox->vtbl)[7])(g_pFileSystemXbox, fs_preload.value > 0.0f);
    if (g_pfn43EB50) g_pfn43EB50();
    rolling_fps = (xreal)host_frametime * 0.4 + (xreal)rolling_fps * 0.6;
    if (g_pfn5EF130) g_pfn5EF130(host_frametime);
    CL_SignonComplete();
    Cbuf_Execute();
    ClientDLL_UpdateClientData();
    if (sv_active) CL_Move();
    PLAT_STAT(PSTAGE_SERVER);
    host_times[1] = Sys_FloatTime();
#ifdef PLATFORM_VITA
    /* csx.cfg server_thread=1: SV_Frame on core 1 while the screen of the previous tick is drawn here
     * (src/platform/vita/plat_svt.c, docs/server_thread.md); the screen is then not drawn again below */
    svt_drawn = plat_svt_frame();
    if (!svt_drawn)
#endif
    SV_Frame();
    host_times[2] = Sys_FloatTime();
    PLAT_STAT(PSTAGE_CLIENT);
    Sys_FloatTime();
    Host_A1CC0();
    Sys_FloatTime();
    if (!sv_active) CL_Move();
    Sys_FloatTime();
    ClientDLL_Frame(host_frametime);
    Sys_FloatTime();
    PLAT_STAT(PSTAGE_NET);
    g_oldIncomingSequence371FF0 = cls_netchan_sequences;
    Sys_FloatTime();
    CL_ReadPackets();
    Sys_FloatTime();
    if (cls_netchan_sequences != g_oldIncomingSequence371FF0) {
        CL_PredictMove(1);
        CL_CheckPredictionError();
    }
    Sys_FloatTime();
    PLAT_STAT(PSTAGE_CLMISC);
    Voice_Idle((float)host_frametime);
    Sys_FloatTime();
    CL_264E0();
    Sys_FloatTime();
    CL_CheckForResend();
    Sys_FloatTime();
    CL_297D0();
    Sys_FloatTime();
    while (CL_2E230()) ;
    Sys_FloatTime();
    CL_UpdateFade();
    Sys_FloatTime();
    Auth_ClientFrame();
    Sys_FloatTime();
    Host_5D280();
    Sys_FloatTime();
    if (cls_state != 0 && cls_state != 1) {
        g_bClientDllCall = 1;
        if (g_pfnClientFrame7D6CE8) g_pfnClientFrame7D6CE8();
        g_bClientDllCall = 0;
    }
    Sys_FloatTime();
    S_Update_33B10();
    Sys_FloatTime();
    PLAT_STAT(PSTAGE_RENDER);
    host_times[3] = Sys_FloatTime();
#ifdef PLATFORM_VITA
    if (!svt_drawn)
#endif
    if (g_379F90 && !g_551FC8) SCR_UpdateScreen(1);
    host_times[4] = Sys_FloatTime();
    PLAT_STAT(PSTAGE_SOUND);
    CL_DecayLights_2A7F0();
    Host_5D1E0();
    PLAT_STAT(PSTAGE_POST);
    host_times[0] = host_times[5];
    host_times[5] = Sys_FloatTime();
    Host_Speeds(host_times);
    host_framecount++;
    CL_30700();
    if (sv_stats.value == 1.0f) Host_UpdateStats();
    if (host_killtime.value != 0.0f && host_killtime.value < sv_time) Host_Quit_f();
    PLAT_STAT_END();
}
