/* startup_w13.c - the start-up path after w8: CS_main's remaining callees (agent w13) */
#include "startup_w13.h"

/* 0BA550: Lang_Init (the language id -> name table; ids are XGetLanguage's) */
void Lang_Init(void)
{
    int id;
    Lang_Clear();
    id = 1; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 2; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 3; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 4; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "French", 6);
    id = 5; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "Spanish", 7);
    id = 6; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "Italian", 7);
    id = 7; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "Korean", 6);
    id = 8; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 9; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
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
