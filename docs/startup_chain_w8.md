# Start-up chain (agent w8)

The path from the C runtime to a running engine, in call order. Status: **done** = decompiled and difftest-verified
(tests/test_startup_w8.py), **done (untested)**, **lib** = XAPI/CRT/XACT, called by its native name,
**other** = another agent's range, **not yet** = still a stub (the Vita build stops there).

The Vita build (src/platform/vita/main.c) calls `CS_main(0, 0, 0)`. The first stub it reaches today is
**Xbox_Startup108340 (108340)**, the first call in CS_main. That function is in the 0x100000-0x1A0000 range, which belongs to the other chat.

## CS_main (0BF470) - src/engine/startup_w8.c
| addr | function | status |
|---|---|---|
| 0BF470 | CS_main (the game's main) | done |
| 108340 | Xbox_Startup108340 | other (0x10xxxx) - **first stop on the Vita** |
| 110280 | Xbox_Startup110280 | other |
| 0B10A0 | CInitTracker_Init (+ 0B1290 InitVec_Grow) | done |
| 046730 | FileSystem_Create (calls 110420 CFileSystem ctor: other) | done |
| 03FA00 | FileSystem_Init -> 03F970 COM_ParmValueByName, 03F160 COM_CheckParm, 046770 FileSystem_SetGameDirectory | done |
| 201372 | XGetDiskSectorSize | lib (Vita native: 0x800) |
| 20098D | GetSystemTimeAsFileTime | lib (Vita native) |
| 0BF290 | Xbe_GetFileTime (CreateFile/GetFileTime/CloseHandle) | done (Vita natives added) |
| 22D580 | srand | lib |
| 0BA550 | Lang_Init (language table; C++/std::string) | not yet |
| 0BABF0 | Lang_SetGame (edx = "cstrike"; C++/std::string, SEH) | not yet |
| 201E35 | XGetLaunchInfo | lib (Vita native: 0x490 = none) |
| 0BEF10 | ReadReleaseMapFile | done |
| 0BF010 | GetLaunchData | done |
| 0C9F50 | Q_stristr | done |
| 0BF340 | StartupCvars_Register | done |
| 0C2710 | LinkEntityTable_Init (entity class table) | not yet |
| 247A2D | DirectSoundCreate | lib (Vita native: fails, so 1066A0 is skipped) |
| 1066A0 | SoundMgr_Init | lib range (XACT) |
| 0BD7E0 | Input_Init (XInput/XPP 0x318xxx calls) | not yet (small glue over XInput) |
| 019820 | Profile_LoadCurrent (T:\CurrentProfile.dat) | not yet |
| 0191F0 | Profile_LoadData (data.bin; ebx) | not yet |
| 0E4980 | XboxUI_InitLauncher (UI command table, big) | not yet (launcher path: g_bLauncherUI is always 1 from CS_main) |
| 105550 / 0E8610 | SoundMgr_105550 / XboxUI_InitGame | lib range / not yet (not reached: launcher path) |
| 0AD8A0 | RunEngine (launcher: videomode, game->Init, eng->Load, frame loop; SEH + std::string) | not yet (1579 bytes) |

## RunEngine (0AD8A0) -> engine
Objects: `eng` = CEngine at 5535B0 (vtable 339E20: +04 Load 0AED30, +1C Frame 0AEDA0, +3C GetQuitting, +40 SetQuitting),
`game` = IGame at 5535E8 (vtable 339FBC, +04 Init 0AFAF0), videomode at 551FE8 (created by 0AF8B0, vtable 339E68).
Their constructors (0AECA0, 0AFA80) are run by the static-constructor table (23CA10, 23CA30).

| addr | function | status |
|---|---|---|
| 0AD250 | Sys_InitArgv | not yet |
| 0C2960, 0AF8B0 | ? / VideoMode_Create | not yet |
| 0AF820 | videomode->Init | not yet |
| 0AFAF0 | game->Init | not yet |
| 0AED30 | CEngine_Load | done |
| 0AD540 | Sys_InitGame | done |
| 0AD190 | Sys_Init (-> 0AC360 Sys_InitFloatTime -> 0AC240 Sys_FloatTime) | done (Sys_FloatTime not yet) |
| 0AD310 | Sys_InitMemory | done |
| 0AFC00 | Sys_CheckMMX | done (untested: cpuid + SEH) |
| 056A70 | GL_SetMode (-> 07ED30 / 093F70 / 0720E0 video) | not yet (renderer) |
| 05D9E0 | Host_Init | done |
| 0AD380 | Sys_InitAuthentication | done |
| 03B970 / 03BB50 | Cbuf_AddText / Cbuf_Execute | done / not yet |
| 065D20 | Key_SetBinding (-> 0C8E90 Z_Malloc, 0C8690 Mem_DPrintf) | done |
| 0AEDA0 | CEngine_Frame (-> 05D5D0 Host_Frame) | not yet |

## Host_Init (05D9E0), in call order - src/engine/host_init_w8.c, cmd_w8.c, cvar_w8.c
| addr | function | status |
|---|---|---|
| 0C9220 | Memory_Init | done |
| 101DE0 | Host_Init_101DE0 | other |
| 0422A0 | Cvar_RegisterVariable (-> 042BA0 Cvar_LowerBound, 03DC30 Q_strncasecmp, 03C9D0 Cmd_Exists, 03DD30 Q_atof) | done (Q_strncasecmp, Q_atof not yet) |
| 041F90 | Cvar_DirectSet | not yet (573 bytes) |
| 05BE30 | Host_InitLocal | not yet |
| 0421F0 | Cvar_SetValue (-> 041F20 Cvar_FindVar) | done |
| 03B900 | Cbuf_Init (-> 0C86F0 X_AddBlockToListTail) | done |
| 03C560 | Cmd_Init (-> 03C760 Cmd_AddCommand) | done |
| 0B6710 | V_Init | not yet |
| 03E0D0 | COM_Init | not yet |
| 05BA60 | HPAK_Init | not yet |
| 0662B0 | Key_Init | not yet |
| 040650 | Con_Init | not yet |
| 0433B0 | Decal_Init | not yet |
| 06D530 | NET_Init | not yet |
| 0461F0 | DELTA_Init | not yet |
| 0A2090 | SV_Init (2049 bytes) | not yet |
| 05D7B0 | Host_Version | not yet |
| 04F0C0 | R_InitTextures | not yet |
| client only (cls_state != 0): 03F540 COM_LoadFile, 0C8EE0 Hunk_Alloc (done), 0568E0 GL_Init, 074830 PM_Init (done, w2), 0B54B0 VGui_Startup, 01C5D0 ClientDLL_Init, 046E30 Draw_Init, 0559F0 SCR_Init, 04F640 R_Init, 101AE0 (other), 02BA10 CL_Init | not yet (renderer/sound ones are big) |
| 03B9D0 | Cbuf_InsertText | not yet |
| 0B6E40 | Host_ClearState_B6E40 | not yet |
| 0C86F0 | X_AddBlockToListTail | done |
| 05D710 | CheckGore | done |
