#!/usr/bin/env python3
"""Generate src/test/thunks_w13.c (cdecl entry points for register-argument / callee-pops originals that w13's code
calls), src/test/funcs_w13.ld (w13o_NAME = address for plain cdecl originals) and src/engine/w13_test_redirect.h
(in the test image w13's C calls the ORIGINAL of every function below, so the tests' stubs see the calls, even after
another module decompiles it).  Functions w13 defines itself are not redirected (and w8's redirect of them is undone:
w13's header includes startup_w8.h first)."""
import os, sys, re, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from w3_thunks import thunk
# name, address, argument locations, callee pops
T = [
    ('MapIS_Index', 0x0AE5E0, ['ecx', 'edx'], False),
    ('MStr_AssignPtr', 0x012FB0, ['ecx', 's', 's'], True),
    ('MStr_Concat', 0x014CF0, ['esi', 's', 's'], False),
    ('ExportTable_Insert', 0x0C2980, ['eax', 'ebx', 's'], True),
    ('Sys_InitArgv', 0x0AD250, ['eax'], False), ('COM_InitArgv', 0x03F1B0, ['eax', 's'], False),
    ('Live_FindSignedInUser', 0x0ACFA0, ['edx'], False), ('GameSession_F1770', 0x0F1770, ['eax', 'esi', 's'], True),
    ('GameSession_ReadCvars', 0x0F07D0, ['s'], True), ('GameSession_F0640', 0x0F0640, ['s'], True),
    ('GameSession_F04C0', 0x0F04C0, ['s'], True), ('ClientUI_Command', 0x0CA6F0, ['edx'], False),
    ('UI_FindDialog', 0x0D71E0, ['edi'], False), ('Cache_NeedsCopy', 0x0C6670, ['s'], True),
    ('Cache_StartCopy', 0x0C6490, ['esi'], False), ('Movie_PlayFromMemory', 0x0C6F70, ['eax', 's', 's'], False),
    ('MStr_ConcatCS', 0x0AEBD0, ['esi', 'ecx', 's'], False), ('MStr_Destroy', 0x012BC0, ['ecx'], False),
    ('SoundMgr_LoadBank', 0x105CA0, ['s', 's', 's'], True), ('SoundMgr_LoadStreamBank', 0x1055D0, ['s', 's', 's'], True),
    ('CGame_Init', 0x0AFAF0, ['ecx', 's'], True), ('GameSession_Frame', 0x0E9C00, ['ecx'], False),
    ('Live_Frame', 0x0F3840, ['ecx'], False), ('Session_F79F0', 0x0F79F0, ['ecx'], False), ('Host_Speeds', 0x05CFF0, ['esi'], False),
    # w8's C, called as the originals in the tests
    ('CInitTracker_Init', 0x0B10A0, ['s', 's', 's', 's'], True), ('CInitTracker_Shutdown', 0x0B1130, ['s', 's', 'ebx'], True),
    ('Cbuf_AddText', 0x03B970, ['edi'], False),
]
# plain cdecl originals
C = [
    ('Lang_Clear', 0x0BAAA0), ('Lang_LoadFile', 0x0BAD30), ('ExportTable_Get', 0x0C25D0),
    # XAPI (stdcall): chat2's test thunks define cdecl wrappers under these names, so w13 calls the originals by address
    ('CreateFileA', 0x1FE8E5), ('ReadFile', 0x1FED71), ('CloseHandle', 0x1FF2F2), ('GetFileSize', 0x1FF2B7),
    ('SetFilePointer', 0x1FEFB8), ('lstrcpynW', 0x1FFCB5), ('XCreateSaveGame', 0x1FF75E),
    ('XCalculateSignatureBegin', 0x200046), ('XCalculateSignatureUpdate', 0x20005A), ('XCalculateSignatureEnd', 0x2000A8),
    ('FileSystem_Init', 0x03FA00), ('Host_RunFrame', 0x05D2E0),
     ('GetLaunchData', 0x0BF010),
    ('GameSession_F2CF0', 0x0F2CF0), ('UI_CloseAll', 0x0CA0B0), ('Movie_Idle', 0x0C5E70), ('RunEngine_CacheIdle', 0x0AD870),
    ('Xbox_PlayMapAmbience', 0x0BEE90), ('Sound_LevelStart_2F420', 0x02F420), ('Xbox_Reboot', 0x108470),
    ('Launcher_C2960', 0x0C2960), ('VideoMode_Create', 0x0AF8B0),
    ('XGetLanguage', 0x20179E), ('XGetGameRegion', 0x2017D8), ('XQueryDriveD', 0x2012E4), ('GetFileAttributesA', 0x200193),
    ('WideCharToMultiByte', 0x2016D6), ('CreateEventA', 0x2009BD),
    ('X_C84D0', 0x0C84D0), ('Scr_F4CD0', 0x0F4CD0), ('Host_FilterTime', 0x05CD00),
    ('CL_SignonComplete', 0x0269A0), ('ClientDLL_UpdateClientData', 0x01CC10), ('CL_Move', 0x02AC80),
    ('SV_Frame', 0x0A1D20), ('Host_A1CC0', 0x0A1CC0), ('ClientDLL_Frame', 0x01CBD0),
    ('CL_ReadPackets', 0x028A40), ('CL_PredictMove', 0x032EB0), ('CL_CheckPredictionError', 0x0323B0),
    ('Voice_Idle', 0x101FD0), ('CL_264E0', 0x0264E0), ('CL_CheckForResend', 0x0298F0), ('CL_297D0', 0x0297D0),
    ('CL_2E230', 0x02E230), ('CL_UpdateFade', 0x0269E0), ('Auth_ClientFrame', 0x0B70D0), ('Host_5D280', 0x05D280),
    ('S_Update_33B10', 0x033B10), ('SCR_UpdateScreen', 0x055E10), ('CL_DecayLights_2A7F0', 0x02A7F0),
    ('Host_5D1E0', 0x05D1E0), ('CL_30700', 0x030700), ('Host_UpdateStats', 0x05E410), ('Host_Quit_f', 0x05E740),
    # the launcher UI's commands, and Cmd_AddCommand (w8's C, stubbed in the tests)
    ('Cmd_AddCommand', 0x03C760),
    ('XUI_StartScreenSimulate', 0x0E1A70), ('XUI_MainMenuSimulate', 0x0E1BC0),
    ('XUI_PrintProfileName', 0x0E1AC0), ('XUI_PlayCredits', 0x0E1BF0), ('XUI_LaunchTrainingMap', 0x0E18B0),
    ('XUI_Nop', 0x1141E0), ('XUI_SinglePlayerMatchOptionsAccept', 0x0E1C70),
    ('XUI_SinglePlayerMatchOptionsReset', 0x0E1CC0), ('XUI_SinglePlayerMatchOptionsSimulate', 0x0E1D10),
    ('XUI_SinglePlayerMatchCustomOptionsReset', 0x0E1D90),
    ('XUI_SinglePlayerMatchCustomOptionsSimulate', 0x0E1DE0),
    ('XUI_SinglePlayerMatchBotOptionsRecord', 0x0E1FB0), ('XUI_SinglePlayerMatchBotOptionsRestore', 0x0E2000),
    ('XUI_SinglePlayerMatchBotOptionsReset', 0x0E2050), ('XUI_SetCurrentOnlineOptions', 0x0E6170),
    ('XUI_ControllerSetupSimulate', 0x0E20A0), ('XUI_ControllerOptionsSimulate', 0x0E45E0),
    ('XUI_SinglePlayerStartSession', 0x0E2270), ('XUI_LocalServerOptionsAccept', 0x0E2620),
    ('XUI_LocalServerOptionsReset', 0x0E2670), ('XUI_LocalServerOptionsSimulate', 0x0E26C0),
    ('XUI_LocalServerCustomOptionsReset', 0x0E2900), ('XUI_LocalServerCustomOptionsSimulate', 0x0E2950),
    ('XUI_SystemLinkStartSession', 0x0E2D20), ('XUI_SystemLinkEndSession', 0x0E6370),
    ('XUI_LocalServerBrowseServersSimulate', 0x0E3040), ('XUI_LiveMainScreenSimulate', 0x0E3930),
    ('XUI_LiveServerOptionsInit', 0x0E3960), ('XUI_LiveServerOptionsAccept', 0x0E3A50),
    ('XUI_LiveServerOptionsReset', 0x0E3AA0), ('XUI_LiveServerOptionsSimulate', 0x0E3B00),
    ('XUI_LiveServerQOSSimulate', 0x0E3EA0), ('XUI_LiveServerCustomOptionsReset', 0x0E3EC0),
    ('XUI_LiveServerCustomOptionsSimulate', 0x0E3F10), ('XUI_LiveOptiMatchOptionsInit', 0x0E4340),
    ('XUI_LiveOptiMatchOptionsAccept', 0x0E41E0), ('XUI_LiveOptiMatchOptionsReset', 0x0E4350),
    ('XUI_LiveOptiMatchOptionsSimulate', 0x0E43F0), ('XUI_LivePlayersListSimulate', 0x0E44D0),
    ('XUI_LiveLeaderboardOptionsInit', 0x0E4570), ('XUI_LiveLeaderboardOptionsAccept', 0x0E4580),
    ('XUI_LiveLeaderboardDisplayInit', 0x0E4650), ('XUI_LiveLeaderboardDisplayTop', 0x0E48B0),
    ('XUI_LiveLeaderboardDisplayFindMe', 0x0E48D0), ('XUI_LiveLeaderboardDisplayDetails', 0x0E48F0),
    ('XUI_LiveLeaderboardDisplayStop', 0x0E4910), ('XUI_LiveLeaderboardDisplayPageUp', 0x0E4930),
    ('XUI_LiveLeaderboardDisplayPageDown', 0x0E4950), ('XUI_LiveLeaderboardDisplaySimulate', 0x0E4970),
    ('XUI_LiveBrowseServersSimulate', 0x0E40E0),
    # the functions LinkEntityTable_Init enters (their original addresses go into the table in the test image)
    ('HUD_GetStudioModelInterface', 0x193BF0), ('Server_GetBlendingInterface', 0x131B20), ('light', 0x133D10),
    ('ammo_9mm', 0x133310), ('item_suit', 0x12AF50), ('func_door', 0x134880), ('cycler_sprite', 0x130D40),
    ('info_target', 0x16CE90), ('env_lightning', 0x12C4E0),
]
if __name__ == '__main__':
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    own = set()
    for c in glob.glob(root + '/src/*/*_w13.c'):
        own |= set(re.findall(r'^[A-Za-z_][\w \*]*?\b(\w+)\s*\([^;]*?\)\s*\{', open(c).read(), re.M))
    with open(root + '/src/test/thunks_w13.c', 'w') as f:
        f.write('/* thunks_w13.c: generated by tests/w13_thunks.py: C entry points for original functions (test image) */\n')
        f.write('#ifdef DECOMP_TEST\n__asm__(\n')
        for t in T: f.write(''.join('"%s\\n"\n' % l for l in thunk(*t).split('\n')).replace('w3o_', 'w13o_'))
        f.write(');\n#endif\n')
    with open(root + '/src/test/funcs_w13.ld', 'w') as f:
        f.write('/* generated by tests/w13_thunks.py: originals w13 calls (cdecl) */\n')
        for n, a in C: f.write('w13o_%s = 0x%06X;\n' % (n, a))
    with open(root + '/src/engine/w13_test_redirect.h', 'w') as f:
        f.write('/* generated by tests/w13_thunks.py */\n#ifdef DECOMP_TEST\n')
        for n in sorted(own): f.write('#undef %s\n' % n)
        for n in [t[0] for t in T] + [c[0] for c in C]:
            if n not in own: f.write('#undef %s\n#define %s w13o_%s\n' % (n, n, n))
        f.write('#endif\n')
