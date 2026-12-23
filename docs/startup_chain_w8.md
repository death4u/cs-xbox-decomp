# Start-up chain (agent w8)

The path from the C runtime to a running engine, in call order. Status: **done** = decompiled and difftest-verified
(tests/test_startup_w8.py), **done (untested)**, **lib** = XAPI/CRT/XACT, called by its native name,
**other** = another agent's range, **not yet** = still a stub (the Vita build stops there).

The Vita build (src/platform/vita/main.c) calls `CS_main(0, 0, 0)`. (w13: CS_main's own callees are now all done or lib except
Xbox_Startup108340/110280 (chat2 range); see the w13 section at the end for RunEngine and the frame.) The first stub it reaches today is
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
| 0BA550 | Lang_Init (language id -> name map<int,string> at 553850) | done (w13) |
| 0BABF0 | Lang_SetGame (edx = "cstrike"; -> 0BAD30 Lang_LoadFile, 0BAAA0 Lang_Clear, 0AE5E0 map operator[]) | done (w13); callees not yet |
| 201E35 | XGetLaunchInfo | lib (Vita native: 0x490 = none) |
| 0BEF10 | ReadReleaseMapFile | done |
| 0BF010 | GetLaunchData | done |
| 0C9F50 | Q_stristr | done |
| 0BF340 | StartupCvars_Register | done |
| 0C2710 | LinkEntityTable_Init (export table: name -> function, multimap at 5CFDE8; 0C25D0 ExportTable_Get, 0C2980 ExportTable_Insert) | done (w13); callees not yet |
| 247A2D | DirectSoundCreate | lib (Vita native: fails, so 1066A0 is skipped) |
| 1066A0 | SoundMgr_Init | lib range (XACT) |
| 0BD7E0 | Input_Init (XBInput_CreateGamepads; XInitDevices/XGetDevices/XInputOpen/GetCapabilities/GetState) | done (w13); XInput Vita stand-in src/platform/vita/xapi_input.c |
| 019820 | Profile_LoadCurrent (T:\CurrentProfile.dat) | done (w13) |
| 0191F0 | Profile_LoadData (U:\<save "Profile: name">\data.bin; ebx) | done (w13); XCreateSaveGame/XCalculateSignature*/lstrcpynW Vita stand-ins in xapi_save.c |
| 0E4980 | XboxUI_InitLauncher (54 front-end commands XUI_*, 0E18B0..0E4970) | done (w13); the XUI_* command functions not yet |
| 105550 / 0E8610 | SoundMgr_105550 / XboxUI_InitGame | lib range / not yet (not reached: launcher path) |
| 0AD8A0 | RunEngine (launcher: videomode, game->Init, eng->Load, movies, menus, frame loop) | done (w13; the reboot path 108470 untested) |

## RunEngine (0AD8A0) -> engine
Objects: `eng` = CEngine at 5535B0 (vtable 339E20: +04 Load 0AED30, +1C Frame 0AEDA0, +3C GetQuitting, +40 SetQuitting),
`game` = IGame at 5535E8 (vtable 339FBC, +04 Init 0AFAF0), videomode at 551FE8 (created by 0AF8B0, vtable 339E68).
Their constructors (0AECA0, 0AFA80) are run by the static-constructor table (23CA10, 23CA30).

| addr | function | status |
|---|---|---|
| 0AD250 | Sys_InitArgv (-> 03F1B0 COM_InitArgv: eax = argv) | done (w13); COM_InitArgv done (w20) |
| 0C2960, 0AF8B0 | Launcher_C2960 (empty) / VideoMode_Create | done (w13) |
| 0AF820 | videomode->Init (vtable 339E68 +04) | not yet: **first stop on the Vita now** (called through the original vtable in xdata) |
| 0AFAF0 | game->Init (CGame_Init) | done (w13) |
| 0AED30 | CEngine_Load | done |
| 0AD540 | Sys_InitGame | done |
| 0AD190 | Sys_Init (-> 0AC360 Sys_InitFloatTime -> 0AC240 Sys_FloatTime) | done (Sys_FloatTime not yet) |
| 0AD310 | Sys_InitMemory | done |
| 0AFC00 | Sys_CheckMMX | done (untested: cpuid + SEH) |
| 056A70 | GL_SetMode (-> 07ED30 / 093F70 / 0720E0 video) | not yet (renderer) |
| 05D9E0 | Host_Init | done |
| 0AD380 | Sys_InitAuthentication | done |
| 03B970 / 03BB50 | Cbuf_AddText / Cbuf_Execute | done / done (w14; -> 03CA10 Cmd_ExecuteString, 03C620 Cmd_TokenizeString: done) |
| 065D20 | Key_SetBinding (-> 0C8E90 Z_Malloc, 0C8690 Mem_DPrintf) | done |
| 0AEDA0 | CEngine_Frame (-> 05D5D0 Host_Frame -> 05D2E0 Host_RunFrame = _Host_Frame) | done (w13) |

## Host_Init (05D9E0), in call order - src/engine/host_init_w8.c, cmd_w8.c, cvar_w8.c
| addr | function | status |
|---|---|---|
| 0C9220 | Memory_Init | done |
| 101DE0 | Host_Init_101DE0 | other |
| 0422A0 | Cvar_RegisterVariable (-> 042BA0 Cvar_LowerBound, 03DC30 Q_strncasecmp, 03C9D0 Cmd_Exists, 03DD30 Q_atof) | done (Q_strncasecmp, Q_atof: w14, common_w14.c) |
| 041F90 | Cvar_DirectSet | done (w14, cvar_w14.c) |
| 05BE30 | Host_InitLocal (-> 064D80 Host_InitCommands: not yet, ~80 commands; 0A1960 SV_SetMaxclients: done w20, -> 0951E0 SV_AllocClientFrames done w20, 0956E0 SV_ClearFrames not yet) | done (w14, init_w14.c) |
| 0421F0 | Cvar_SetValue (-> 041F20 Cvar_FindVar) | done |
| 03B900 | Cbuf_Init (-> 0C86F0 X_AddBlockToListTail) | done |
| 03C560 | Cmd_Init (-> 03C760 Cmd_AddCommand) | done |
| 0B6710 | V_Init (-> 0B56A0 BuildGammaTable: done w20; V_CheckGamma 0B5960 already rebuilds it only when v_gamma/v_texgamma/v_lightgamma/v_brightness change) | done (w14) |
| 03E0D0 | COM_Init | done (w14) |
| 05BA60 | HPAK_Init | done (w14) |
| 0662B0 | Key_Init | done (w14) |
| 040650 | Con_Init | done (w14) |
| 0433B0 | Decal_Init (-> 043050 Draw_FreeWad, 042C50 Draw_CacheWadInitFromFile: not yet) | done (w20, host_w20.c) |
| 06D530 | NET_Init (+ 06D900 NetGraph_InitColors, 06C950 NET_AllocateQueues) | done (w14, net_w14.c; no network calls here: the WinSock/XNet sockets open later in NET_Config, e.g. 06CDE0) |
| 0461F0 | DELTA_Init (-> 0456A0 DELTA_AddDefinition: done w20, -> 0C91D0 X_StrDup: done w20) | done (w14) |
| 0A2090 | SV_Init (2049 bytes) | not yet |
| 05D7B0 | Host_Version (-> 01BDE0 build_number: not yet) | done (w20) |
| 04F0C0 | R_InitTextures | done (w14) |
| client only (cls_state != 0): 03F540 COM_LoadFile, 0C8EE0 Hunk_Alloc (done), 0568E0 GL_Init, 074830 PM_Init (done, w2), 0B54B0 VGui_Startup, 01C5D0 ClientDLL_Init, 046E30 Draw_Init, 0559F0 SCR_Init, 04F640 R_Init, 101AE0 (other), 02BA10 CL_Init | not yet (renderer/sound ones are big) |
| 03B9D0 | Cbuf_InsertText | done (w14, cmd_w14.c) |
| 0B6E40 | Host_ClearState_B6E40 | done (w14) |
| 0C86F0 | X_AddBlockToListTail | done |
| 05D710 | CheckGore | done |

## The launcher path after w13 (src/engine/startup_w13.c, tests/test_startup_w13.py)
RunEngine's remaining callees, in call order (all **not yet** unless marked):
- 0AF820 videomode->Init: called through the ORIGINAL vtable 339E68 (VideoMode_Create stores &g_CVideoMode_vtbl, which on the
  Vita is the xdata copy holding Xbox addresses). Same for CFileSystem's vtable 345A58 that RunEngine stores, and for the
  CEngine/CGame vtables (339E20, 339FBC) that the static constructors set. These need C vtables before the Vita gets past here.
- 0F2CF0, 0F1770, 0F07D0 (ReadMultiplayCvars-like), 0F0640, 0F04C0: the game session object g_GameSession (554208)
- 0CA0B0 ClientUI_Init, 0CA6F0 ClientUI_Command (edx), 0D71E0 UI_FindDialog (edi)
- 20179E XGetLanguage, 2017D8 XGetGameRegion, 2012E4 XQueryDriveD, 2016D6 WideCharToMultiByte: lib, Vita natives in xapi_sys.c
- 0AE5E0 map<int,string>::operator[], 0AEBD0 MStr_ConcatCS (w12, done), 012BC0 MStr_Destroy (w12, done)
- 0C6670 Cache_NeedsCopy, 0C6490 Cache_StartCopy, 0AD870 RunEngine_CacheIdle, 0C6F70 Movie_Play (.xmv), 0C5E70 Movie_Idle
- 105CA0 SoundMgr_LoadBank, 1055D0 SoundMgr_LoadStreamBank: XACT range (lib)
- 0ACFA0 Live_FindSignedInUser: done (w13); 041F90 Cvar_DirectSet; 0BEE90 Xbox_PlayMapAmbience; 02F420; 03B970 Cbuf_AddText (done w8)
- 108470 Xbox_Reboot (jumped to, does not return; chat2 range)
- CEngine vtable: +04 CEngine_Load (done w8), +08 Unload, +0C SetState, +1C CEngine_Frame (done w13), +3C GetQuitting, +40 SetQuitting
- CGame vtable: +04 CGame_Init (done w13), +08 Shutdown, +10 SleepUntilInput, +28 IsActiveApp

Host_Frame (05D5D0, done) -> 0E9C00 GameSession_Frame (thiscall), Host_RunFrame (05D2E0, done; GoldSrc _Host_Frame), Cbuf_Execute.
Host_RunFrame's callees (GoldSrc names where the order of _Host_Frame makes them clear; all not yet unless marked):
0C84D0 X_C84D0, 0F3840 Live_Frame (ecx), 0F4CD0 Scr_F4CD0, 0F79F0 Session_F79F0 (ecx), 05CD00 Host_FilterTime (done w18),
the Xbox file cache vtable +1C (fs_preload), 0269A0 CL_SignonComplete (done, w11), 01CC10 ClientDLL_UpdateClientData, 02AC80 CL_Move,
0A1D20 SV_Frame (done w18), 0A1CC0 SV_ReadPacketsIdle (done w18), 01CBD0 ClientDLL_Frame, 028A40 CL_ReadPackets (done w18), 032EB0 CL_PredictMove, 0323B0 CL_CheckPredictionError,
101FD0 Voice_Idle (done, chat2), 0264E0, 0298F0 CL_CheckForResend, 0297D0, 02E230 (loop until 0), 0269E0 CL_UpdateFade (done, w11),
0B70D0, 05D280, the client DLL frame pointer 7D6CE8, 033B10 (S_Update?), 055E10 SCR_UpdateScreen (renderer), 02A7F0, 05D1E0,
05CFF0 Host_Speeds (esi; done w18), 030700, 05E410 Host_UpdateStats, 05E740 Host_Quit_f.
host_abortserver (6CE060) / host_enddemo (6CE000): setjmp targets. In the test image the original jmp_bufs and _setjmp3; on the Vita
native jmp_bufs host_abortserver_native / host_enddemo_native (startup_w13.h HOST_ABORTSERVER / HOST_ENDDEMO): Host_Error /
Host_EndGame must longjmp to those when decompiled.
## w14: cvar.c / cmd.c / common.c (src/engine/cvar_w14.c, cmd_w14.c, common_w14.c; tests/test_cvar_w14.py)
done: 041F90 Cvar_DirectSet, 0421D0 Cvar_Set (eax = name), 042400 Cvar_RemoveHudCvars, 042500 Cvar_IsMultipleTokens,
042580 Cvar_Command, 0426C0 Cvar_WriteVariables, 041E30 MD5_Print, 03C5D0 Cmd_Argc, 03C5E0 Cmd_Argv, 03C610 Cmd_Args,
03B8F0 Cmd_Wait_f, 03B9D0 Cbuf_InsertText, 03BA80 Cbuf_InsertTextLines, 03BB50 Cbuf_Execute, 03C1E0 CopyString,
03C620 Cmd_TokenizeString, 03C8C0 Cmd_AddMallocCommand, 03C970 Cmd_AddGameCommand, 03C990 Cmd_RemoveMallocedCommands,
03CA10 Cmd_ExecuteString, 03CB30 Cmd_ForwardToServerInternal, 03CCC0 Cmd_ForwardToServer, 03C170 Cmd_Echo_f,
03DC30 Q_strncasecmp, 03DC80 Q_atoi, 03DD30 Q_atof.
not yet: 03BCD0 Cmd_StuffCmds_f, 03BF60 Cmd_Exec_f, 03C260 Cmd_Alias_f, 03CCD0 Cmd_CmdList_f, 042700 Cvar_CvarList_f(?),
042BF0, 05D7B0 Host_Version, 0A2090 SV_Init, 0433B0 Decal_Init, 064D80 Host_InitCommands.

## w18: the host frame (src/engine/host_w18.c, sv_main_w18.c, cl_main_w18.c, net_chan_w18.c; tests/test_host_w18.py, test_sv_main_w18.py, test_cl_main_w18.py)
done (all difftest-verified):
- host: 05CD00 Host_FilterTime, 05CFF0 Host_Speeds
- server frame: 0A1D20 SV_Frame, 0A1CC0 SV_ReadPacketsIdle (drains the server socket while nothing runs), 0A1B00 SV_ConnectionlessPacketIdle
  (getchallenge / challenge / rcon only), 0A1BD0 SV_CheckCmdTimes, 09C680 SV_ReadPackets, 09C4D0 SV_FilterPacket, 09C590 SV_SendBan,
  09C860 SV_CheckTimeouts
- client frame: 028A40 CL_ReadPackets
- net_api / net_chan / net_ws: 067DA0 NetAPI_TimeoutRequest, 067E60 NetAPI_CheckTimeouts, 069730 Netchan_CanPacket, 06A160 Netchan_FindBufferById,
  06A1D0 Netchan_CheckForCompletion, 06A240 Netchan_Validate, 06A880 Netchan_FragSend, 06A8D0 Netchan_AddBufferToList,
  06AD10 Netchan_FlushIncoming, 06AD60 Netchan_CopyNormalFragments, 06B190 Netchan_IncomingReady, 06B1B0 Netchan_UpdateProgress,
  06B370 NetadrToSockadr, 06B3C0 NET_CompareAdr, 06B430 NET_CompareClassBAdr, 06B470 NET_IsReservedAdr, 06B4C0 NET_CompareBaseAdr
SV_Frame's callees, in order (0x09xxxx-0x0Dxxxx now belongs to the second chat): 0A1BD0 SV_CheckCmdTimes (done), 09C680 SV_ReadPackets (done),
0A6470 SV_Physics (w1), 096DA0 (SV_QueryMovevarsChanged?), 0A7C50 SV_RequestMissingResourcesFromClients(?), 0B6F20 (?), 09C860 SV_CheckTimeouts (done),
0A6FF0 (?), 09E3F0 SV_SendClientMessages, then the 5-second stats stamp (551F70), 094F00 (?); a Sys_FloatTime between each (profiler remains).
SV_ReadPackets: 0ABEC0 SV_ExecuteClientMessage (esi = cl), 09BE50 SV_ConnectionlessPacket, 09C280 SV_ProcessFile.
CL_ReadPackets: 022940 CL_GetDemoMessage (w5), 027CE0 CL_ConnectionlessPacket (w15), 06A2C0 Netchan_Process, 030260 CL_ParseServerMessage,
025BF0 (?), 06AE40 Netchan_CopyFileFragments, 0285F0 CL_ProcessFile, 028F20 CL_Disconnect (w15): not yet unless marked.
not yet in w18's range: 02AC80 CL_Move (1578 bytes), 032EB0 CL_PredictMove, 0323B0 CL_CheckPredictionError, 06A2C0 Netchan_Process (1459),
0698D0 Netchan_TransmitBits (2181), 06AE40 Netchan_CopyFileFragments, 06A910/06AAC0 (fragment creation), 06C7C0 NET_GetPacket, 06CC70 NET_SendPacket,
the delta code 0x044000-0x047000. Renderer (055E10 SCR_UpdateScreen) and sound (033B10) skipped.
## w20: Host_Init callees, common.c (src/engine/host_w20.c, common_w20.c; tests/test_host_w20.py, test_common_w20.py)
done: 0433B0 Decal_Init, 05D7B0 Host_Version, 0456A0 DELTA_AddDefinition, 0C91D0 X_StrDup, 0B56A0 BuildGammaTable,
0951E0 SV_AllocClientFrames, 0A1960 SV_SetMaxclients, 03EF80 COM_Parse (named eng_COM_Parse: the game DLL has its own
COM_Parse 149F10), 03F0A0 COM_ParseLine, 03F110 COM_TokenWaiting, 03F1B0 COM_InitArgv, Q_memset 03DA50, Q_memcpy 03DAA0,
Q_memcmp 03DAF0, Q_strcpy 03DB20, Q_strncpy 03DB40, Q_strlen 03DB70, Q_strcat 03DB90, Q_strcmp 03DBD0, Q_strncmp 03DC00,
SZ_GetSpace 03ECE0, SZ_Print 03ED90, MSG_WriteLong 03E000, MSG_WriteString 03E030, MSG_WriteOneBit 03E160,
MSG_EndBitWriting 03E1D0, MSG_WriteBits 03E220, MSG_WriteSBits 03E350, MSG_WriteBitAngle 03E420, MSG_StartBitReading 03E480,
MSG_ReadOneBit 03E4D0, MSG_ReadBits 03E560, MSG_PeekBits 03E670, MSG_ReadCoord 03E8C0, MSG_ReadByte 03E920,
MSG_ReadShort 03E960, MSG_ReadWord 03E9B0, MSG_ReadLong 03E9F0, MSG_ReadBuf 03EA50, MSG_ReadString 03EA90,
MSG_ReadStringLine 03EB10, MSG_ReadAngle 03EB80, MSG_ReadHiresAngle 03EBD0.
not yet (engine range): 064D80 Host_InitCommands, 03BCD0 Cmd_StuffCmds_f, 03BF60 Cmd_Exec_f, 03C260 Cmd_Alias_f,
03CCD0 Cmd_CmdList_f, 042700, 042BF0, 03E6E0 MSG_ReadBitCoord, 03E760/03E7F0 MSG_WriteBitCoord/Vec3Coord, 03E080
MSG_WriteUsercmd, 03EC30 MSG_ReadUsercmd, 03DE60/03DEE0 hex helpers, 03DF70, 03EE10/03EE80/03EF20 COM_ path helpers,
01BDE0 build_number, 043050 Draw_FreeWad, 042C50 Draw_CacheWadInitFromFile.
Note: plain `com_token` in the test .ld files is the game DLL's (537B40, chat2's PROVIDE); w14.h now maps com_token to
eng_com_token (747DC0), which fixes test_cvar_w14.py (Cvar_IsMultipleTokens, Cvar_Command, Cmd_TokenizeString).
## w23: net_chan / net_api / net_ws (src/engine/net_chan_w23.c, net_setup_w23.c, net_api_w23.c, net_ws_w23.c, net_w23.h; tests/test_net_w23.py)
netchan_t is now a struct (w23_netchan_t, 0x2520 bytes, in net_w23.h) with the flow statistics.
done (all difftest-verified): 069770 Netchan_UpdateFlow, 06A2C0 Netchan_Process, 0698D0 Netchan_Transmit, 069390 Netchan_UnlinkFragment,
0693F0 Netchan_OutOfBand (ebx = sock, esi = length), 0694C0 Netchan_OutOfBandPrint, 069540 Netchan_ClearFragments (ecx), 069630 Netchan_Clear (esi),
0696A0 Netchan_Setup (ebx = chan), 06A910 Netchan_CreateFragments_, 06AA90 Netchan_CreateFragments (esi = chan), 06AAC0 Netchan_CreateFileFragmentsFromBuffer
(eax = size), 06AE40 Netchan_CopyFileFragments, 067C40 NetAPI_CancelAllRequests, 067C70 NetAPI_ClearResponses, 067E20 NetAPI_RemoveRequest (ebx),
069150 NetAPI_AdrToString, 069180 NetAPI_StringToAdr, 0691A0 NetAPI_InitNetworking (NET_Config(true) inlined), 0691F0 NetAPI_CompareAdr,
069250 NetAPI_Status, 069350 NetAPI_CancelRequest, 06BAF0 NET_GetLoopPacket (ecx, ebx, edi), 06BBA0 NET_SendLoopPacket (eax = sock, edi = length),
06C7C0 NET_GetPacket, 06CC70 NET_SendPacket (ebx = sock, ecx = data).
WinSock: the game's XNet copy (0x263000+) is called through ws_socket / ws_bind / ws_recvfrom / ws_sendto / ws_closesocket / ws_ioctlsocket /
ws_setsockopt / ws_htons / WSAGetLastError (xapi.h); the Vita stand-in src/platform/vita/xapi_net.c reports WSAENETDOWN for every socket call.
not yet (net_ws, in the order the offline loop needs them): 06C340 NET_QueuePacket (recvfrom; called every frame when not threaded),
06BD50 NET_AdjustLag, 06BF20 NET_LagPacket (ecx = sock, eax = data), 06CAB0 NET_SendLong (ecx = sock, edx = buf), 06B8B0 NET_ErrorString (eax),
06CDE0 NET_IPSocket, 06CFD0 NET_OpenIP, 06D150 NET_GetLocalAddress, 06D380 NET_Config(?), 06B520 NET_AdrToString, 06B610 NET_BaseAdrToString,
06B6F0 NET_StringToSockaddr, 06B7F0 NET_StringToAdr (ecx = s), 06C530 / 06C5D0 the network thread (select 2630C8), 06C740, 06C950, 06CA20.
## w26: host_cmd.c, info.c, keys.c, cmd.c / cvar.c / common.c / draw.c leftovers (src/engine/host_cmdreg_w26.c, host_cmd_w26.c, info_w26.c, keys_w26.c, cmd_w26.c, cvar_w26.c, common_w26.c, draw_w26.c; header w26.h; tests/test_host_cmd_w26.py, test_info_w26.py, test_keys_w26.py, test_cmd_w26.py, test_draw_w26.py)
done (all difftest-verified):
- 064D80 Host_InitCommands (54 commands + HostMap / voice_recordtofile / voice_inputfromfile). In the test image it registers the ORIGINAL handler
  addresses (HCMD() in the generated w26_cmdtab.h), so its test does not change as handlers get decompiled. All handlers are declared in w26.h
  with their address (the Vita skeleton stubs the ones not done).
- host_cmd.c: 05C3E0 SV_ClientPrintf, 05E740 Host_Quit_f, 05E7A0 Host_Quit_Restart_f, 05F120 Host_God_f, 05F190 Host_Notarget_f,
  05F200 FindPassableSpace, 05F280 Host_Noclip_f, 05F440 Host_Fly_f, 063B20 Host_Kill_f, 063B80 Host_TogglePause_f, 063C30 Host_Pause_f,
  063CA0 Host_Unpause_f, 0641C0 FindViewthing, 064230 Host_Viewmodel_f, 064300 Host_Viewframe_f, 064380 PrintFrameName, 0643E0 Host_Viewnext_f,
  064450 Host_Viewprev_f, 0644B0 Host_Interp_f, 0644E0 Host_NextDemo, 0645A0 Host_Startdemos_f, 0646C0 Host_Demos_f, 064700 Host_Stopdemo_f,
  0649D0 Host_VoiceRecordStart_f, 064A20 Host_VoiceRecordStop_f, 064B90 Host_GetCertificate_f, 064BD0 Host_SetRenderer_f, 064D00 Host_SetVideoMode_f,
  0647F0 Host_SoundFade_f, 064980 Host_ShutdownServer_f, 063500 Host_Version_f, 05E1E0 Host_Motd_f, 05E2D0 Host_Motd_Write_f, 05F4B0 Host_Ping_f,
  0639A0 Host_Tell_f (builds the text and finds the client, sends nothing)
- info.c: 065290 Info_ValueForKey, 065390 Info_RemoveKey, 0654B0 Info_RemovePrefixedKeys, 065540 Info_IsKeyImportant, 065630 Info_FindLargestKey,
  065760 Info_SetValueForStarKey, 0659B0 Info_SetValueForKey, 0659E0 Info_Print
- keys.c: 065B90 Key_Message, 065C70 Key_StringToKeynum, 065CD0 Key_KeynumToString; 065B10 CreateInterface (the engine's interface registry)
- cmd.c: 03BCD0 Cmd_StuffCmds_f, 03BF60 Cmd_Exec_f, 03C260 Cmd_Alias_f, 03CCD0 Cmd_CmdList_f; cvar.c: 042700 Cvar_PrintCvar
- common.c: 03DE60 COM_HexConvert, 03DEE0 COM_BinPrintf, 03DF70 COM_ExplainDisconnection, 03EDF0 COM_SkipPath, 03EE10 COM_StripExtension,
  03EE80 COM_FileExtension, 03EF20 COM_DefaultExtension, 03E6E0 MSG_ReadBitCoord, 03E760 MSG_WriteBitCoord (the fraction is computed from the
  integer part: always 0), 03E7F0 MSG_WriteBitVec3Coord, 03E080 MSG_WriteUsercmd, 03EC30 MSG_ReadUsercmd
- draw.c: 042BF0 Draw_AllocateCacheSpace, 042C50 Draw_CacheWadInitFromFile, 043050 Draw_FreeWad (w20_cachewad_t.numpaths is tempWad)
(01BDE0 build_number was already done by w4, build_w4.c.)
not yet (host_cmd.c handlers): 05E880 Host_Status_f, 05ED30 Host_Status_Formatted_f, 05E530 Host_Stats_f, 05FD50 Host_Map_f, 060200 Host_Maps_f,
0604E0 Host_Restart_f, 0605D0 Host_Reload_f, 060270 Host_Changelevel_f, 063290 Host_Changelevel2_f, 060680 Host_Reconnect_f, 063990 Host_Say_f
(jmp 063800 Host_Say), 063D10 Host_Kick_f, 063F70 Host_BotKick_f, 0613E0 Host_Loadgame_f, 061140 Host_Savegame_f, 0611E0 Host_AutoSave_f,
05C1D0 Host_WriteCustomConfig, 063700 Host_SetInfo_f, 063530 Host_FullInfo_f, 064A50 Host_BGetMod_f; the save game code 0x060290-0x063220,
HPAK 0x0590B0-0x05BC40, Host_EndGame 05BC40, Host_Error 05BD30, Host_ShutdownServer 05C9D0, SV_DropClient 05C600, SV_BroadcastPrintf 05C460,
05D120 CL_AddVoiceToDatagram; draw.c 043970 Draw_CacheReload; 03D040 CM_CalcPAS.
## w29: net_ws.c / delta.c (src/engine/net_ws_w29.c, net_lag_w29.c, delta_w29.c, net_w29.h, delta_w29.h; tests/test_net_w29.py)
done (difftest-verified): 06B8B0 NET_ErrorString, 06B520 NET_AdrToString, 06B610 NET_BaseAdrToString, 06B6F0 NET_StringToSockaddr (ecx, ebx),
06B7F0 NET_StringToAdr (ecx), 06BC20 NET_ClearLagData (ebx; own file: w5 declares it with a W5O label), 06BC80 NET_AddToLagged (ecx = list,
eax = packet, edi = from; sizebuf_t by value), 06BD50 NET_AdjustLag (fakelag + fakebw), 06BF20 NET_LagPacket, 06C1A0 NET_GetLong, 06C340 NET_QueuePacket,
06C530 NET_Sleep (select), 06C740 NET_AllocMsg (ebx), 06CA20 NET_FlushQueues, 06CAB0 NET_SendLong, 06CDE0 NET_IPSocket, 06CFD0 NET_OpenIP,
06D150 NET_GetLocalAddress, 06D380 NET_Config (edi), 06D710 NET_Shutdown; 044200 DELTA_CountSendFields (edx), 044230 DELTA_MarkSendFields,
0444B0 DELTA_SetSendFlagBits (ebx), 044530 DELTA_WriteMarkedFields (to, pFields), 044800 DELTA_CheckDelta (esi), 044840 DELTA_WriteDelta (esi = pFields,
eax = callback), 0448F0 DELTA_ParseDelta, 046070 DELTA_LookupRegistration (ecx). untested: 06C5D0 NET_ThreadMain (endless loop).
New natives (xapi.h, Vita stand-ins in xapi_net.c): XNetGetTitleXnAddr 26304B (Vita: NONE, so NET_GetLocalAddress does not spin), ws_getsockname 263091,
ws_select 2630C8, ws_inet_addr 263E18. On the Vita NET_Config(1) -> NET_OpenIP: every socket fails (WSAENETDOWN, a warning each), then
NET_GetLocalAddress sets noip = 1; the loopback path stays the only one.
not yet in delta.c: 044F60, 044FA0, 045020 (BuildFromLinks?), 045140 DELTA_FindOffset, 0451E0 DELTA_ParseType, 045440 DELTA_ParseField, 045670,
045770, 0457B0, 045840 DELTA_SkipDescription, 0458D0 DELTA_ParseOneField, 0459F0 DELTA_ParseDescription, 045DA0 DELTA_Load, 045F70 DELTA_RegisterDescription,
046000 DELTA_ClearRegistrations, 046150 DELTA_PrintStats. Prediction (02AC80 CL_Move, 032EB0 CL_PredictMove, 0323B0 CL_CheckPredictionError): not started.
## w32: host.c / host_cmd.c continued (src/engine/host_w32.c, host_cmd_w32.c; header w32.h; tests/test_host_w32.py, test_host2_w32.py)
done (all difftest-verified):
- host.c: 05BC40 Host_EndGame, 05BD30 Host_Error (both longjmp through HOST_LONGJMP to HOST_ENDDEMO / HOST_ABORTSERVER: the test image calls the
  CRT's longjmp 22D498, which the tests stub with emu_stop; the Vita uses longjmp on the native jmp_bufs), 05C600 SV_DropClient, 05C7C0 Host_ClearClients,
  05CBB0 SV_ClearClientStates, 05C9D0 Host_ShutdownServer, 05CC10 Host_ClearClientFrames, 05CC60 Host_ClearMemory, 05CF10 Host_IsLanGame,
  05CF50 Host_GetHostInfo (ecx/edi/ebx/esi), 05D120 CL_AddVoiceToDatagram, 05D1E0 Host_UpdateSounds, 05D280 Host_CheckConnectionFailure,
  05D790 Host_IsSinglePlayerGame, 05E060 SV_InitPlayerHulls, 05E0A0 Host_InitializeGameDLL, 0650D0 SV_CheckBlendingInterface, 05E410 Host_UpdateStats,
  05BF00 Info_WriteVars (edi), 05BFF0 Host_WriteConfiguration
- host_cmd.c: 05E530 Host_Stats_f, 05E7C0 Host_Status_Printf, 05E880 Host_Status_f, 05ED30 Host_Status_Formatted_f, 05F520 Host_Map (eax = mapstring),
  05F750 Host_WriteReleaseMap (ecx; "+map" in Z:\releasemap.txt + relaunch), 05F830 Map_IndexForName (esi), 05FA20 Map_NameForIndex (eax, ecx),
  05FCE0 Map_PickRandom (eax), 05FD50 Host_Map_f, 060200 Host_Maps_f, 060270 Host_Changelevel_f, 0604E0 Host_Restart_f, 0605D0 Host_Reload_f,
  060680 Host_Reconnect_f, 063290 Host_Changelevel2_f, 063530 Host_FullInfo_f, 063700 Host_SetInfo_f, 063800 Host_SayEngine (GoldSrc's Host_Say:
  renamed, the game DLL has a Host_Say), 063990 Host_Say_f, 063D10 Host_Kick_f, 063F70 Host_BotKick_f, 064A50 Host_BGetMod_f, 05C1D0 Host_WriteCustomConfig
Test isolation: globals_w5.ld bound Host_EndGame / Host_ShutdownServer and globals_w6.ld Host_Error to the originals by their plain names (a linker
script assignment overrides the C definition silently): now w5o_ / w6o_ (cl_demo_w5.h uses W5O(), w6's redirect maps Host_Error).
not yet (w32's range): the save game code 0x060290-0x063220 (060290 Host_FindRecentSave, 060CE0 SaveExit (esi), 061140 Host_Savegame_f, 0611E0
Host_AutoSave_f, 0613E0 Host_Loadgame_f, 061450 Host_Load (ecx), 061680 SaveGamestate, 0625A0 LoadGamestate (ecx), 062C30 LoadAdjacentEntities ...),
HPAK 0x0590B0-0x05BC40 (0596E0 HPAK_FlushHostQueue ...), 05BAB0, 05DDA0, 0645C6, 064720, 065130, 043970 Draw_CacheReload, 03D040 CM_CalcPAS,
then 0x012000-0x024000 / 0x03B000-0x047000.
## w34: the save game code, hashpak.c, leftovers (src/engine/save_w34.c, hashpak_w34.c, draw_w34.c; header w34.h; tests/test_save_w34.py, test_hashpak_w34.py, test_draw_w34.py; helpers tests/w34util.py)
done (all difftest-verified):
- save game (all of 0x060290-0x063220 + 063220): 0607A0 Host_SaveGameDirectory ("SAVE/" in 43E110), 060290 Host_FindRecentSave, 0607D0 Host_SavegameComment,
  060930 Host_SaveAgeList (ebx = name, ecx = count), 060AF0 Host_ValidSave, 060BB0 SaveInit, 060CE0 SaveExit (esi), 060D20 SaveGameSlot (ecx = comment!),
  061140 Host_Savegame_f, 0611E0 Host_AutoSave_f, 061220 SaveReadHeader (ebx = file), 0613E0 Host_Loadgame_f, 061450 Host_Load (ecx; "_<n>" = SAVE/Half-Life-<n>),
  061680 SaveGamestate, 061CA0 CL_Save (decals, .HL2), 061DC0 EntityInit (ecx = edict, eax = classname), 061E50 LoadSaveData, 062110 ParseSaveTables (esi),
  062340 EntityPatchWrite (ebx), 062490 EntityPatchRead, 0625A0 LoadGamestate (ecx), 062870 EntryInTable (eax, ebx, ecx), 0628D0 LandmarkOrigin (edx = name),
  062960 EntityInSolid (eax), 062A30 CreateEntityList (edi), 062C30 LoadAdjacentEntities, 062EA0 FileCopy (ebx = in, ecx = size), 062F20 DirectoryCopy,
  063100 DirectoryExtract (ecx), 063220 DirectoryCount; 064720 Host_EndSection.
  The Xbox build inlines Sys_FindFirst/Next/Close (handle 379D40; FindClose never calls the file system), COM_FixSlashes and FS_CreateDirHierarchy;
  all files go through g_pFileSystem (slots +18 RemoveFile, +1C CreateDirHierarchy, +2C Open, +30 Close, +34 Seek, +38 Tell, +3C Size, +40 GetFileTime,
  +54 Read, +58 Write, +6C FindFirst, +70 FindNext) except rename()/remove() of the CRT. On the Vita "SAVE/" must map to ux0:data/csx/save in the FS layer.
- hashpak.c: 059490 HPAK_FindResource (eax = dir, edx = hash), 059500 HPAK_AddToQueue (eax = pakname), 0596E0 HPAK_FlushHostQueue (HPAK_AddLump inlined),
  05BAB0 HPAK_CheckSize (ecx). draw.c: 043970 Draw_CacheReload (ebx = lump; args wad, hFile, pic, name).
- 0645C6 is no function: the second half of w26's 0645A0 Host_Startdemos_f.
not yet: hashpak.c 0590B0 HPAK_GetDataPointer, 059D80 HPAK_RemoveLump, 05A380 HPAK_ResourceForIndex, 05A5E0 HPAK_ResourceForHash, 05A880 HPAK_List_f,
05ABA0 HPAK_CreatePak, 05AFB0 HPAK_Remove_f, 05B0F0 HPAK_Validate_f, 05B580 HPAK_Extract_f; 05DDA0 Host_Shutdown, 065130, 03D040 CM_CalcPAS; then 0x012000-0x024000 /
0x03B000-0x047000.
Test helpers (tests/w34util.py): FakeFS (a fake IFileSystem over a dict, writes recorded in WBUF), Heap (bump allocator for 22D86A/22C609 away from the
scratch log: w4's heap at 0C00C000 overlaps the log).
## w38: rest of hashpak.c, Host_Shutdown, CM_CalcPAS, leftovers (src/engine/hashpak_w38.c, host_w38.c, cmodel_w38.c, delta_w38.c, crc_w38.c, md5_w38.c, common_w38.c, cl_events_w38.c; header w38.h (includes w34.h); tests/test_{hashpak,host,cmodel,delta,common,cl_events}_w38.py; helpers tests/w38util.py (Heap38: w34's heap, malloc fails above a size); thunks tests/w38_thunks.py)
done (all difftest-verified):
- hashpak.c: 0590B0 HPAK_GetDataPointer, 059D80 HPAK_RemoveLump (the Xbox build takes the pak name from Cmd_Argv(1), pakname is only checked; temp file "w+b"),
  05A380 HPAK_ResourceForIndex (ecx = index; cmd_source must be src_command), 05A5E0 HPAK_ResourceForHash, 05A880 HPAK_List_f, 05ABA0 HPAK_CreatePak (fp leaks on an MD5
  mismatch), 05AFB0 HPAK_Remove_f, 05B0F0 HPAK_Validate_f, 05B580 HPAK_Extract_f ("Unable to extract data, size invalid:  %s" gets an int: sic).
  An empty Cmd_Argv(1) makes the original COM_DefaultExtension (03EF20) walk backwards off the buffer: the tests always give a name.
- host.c: 05DDA0 Host_Shutdown (SV_ServerShutdown, Cmd/Cvar_Shutdown, SV_DeallocateDynamicData, CM_FreePAS, Draw_Shutdown, Draw_DecalShutdown, W_Shutdown, Log_Close,
  DELTA_Shutdown, Key_Shutdown inlined; 5EF138 = the auth-state hook, called for 5E13A0 and 128 states at 5E13E0; 5EF12C called on a dedicated server),
  065130 V_DrawCrosshair (VGui_ViewportPaintBackground: the crosshair where viewangles + cl_crosshairangle point; ScreenTransform 087D20 eax/ecx, DrawCrosshair 022AB0).
- cmodel.c: 03D040 CM_CalcPAS (first tries D:\cstrike\<model name>.pas in the language archive *g_pLangFile: SXWad_EntrySize/OpenEntry/Read (callee-pop!), then
  SXWad_CloseEntry inlined; else the GoldSrc PVS/PAS computation).
- delta.c: 044F60 DELTA_ClearEncoders, 045770 DELTA_ClearDefinitions, 046000 DELTA_ClearRegistrations (DELTA_FreeDescription inlined), 043DA0 DELTA_FindField (eax),
  043F00 DELTA_SetField, 043F20 DELTA_UnsetField, 043F40 DELTA_SetFieldByIndex, 043F60 DELTA_UnsetFieldByIndex.
- crc.c: 040EE0 CRC32_Init, 040EF0 CRC32_Final, 040F00 CRC32_ProcessByte (crc32table 328BD8). md5.c: 0411F0 MD5Init (eax). common.c: 03F430 COM_FixSlashes (eax),
  03F450 COM_CreatePath (edi).
- event API (event_api_t): 046360 EV_StopSound, 046390 EV_FindModelIndex, 0463E0 EV_LocalPlayerDucking, 0463F0 EV_LocalPlayerViewheight, 046410 EV_LocalPlayerBounds,
  046470 EV_IndexFromTrace, 046490 EV_GetPhysent, 0464C0 EV_SetUpPlayerPrediction, 0464D0 EV_SetTraceHull, 046550 EV_IsLocalEngine (renamed: the client dll has a
  free function EV_IsLocal 1BBA20 and the Vita build links both), 046570 EV_WeaponAnimation.
Test isolation: Host_Shutdown's test stubs w38's own DELTA_Clear* by symbol too (W8Stubs.own).
not yet: 046290 EV_PlaySound (next in the event API), 0465E0.. rest of the event API, 040330/040240 CRC32_ProcessBuffer, 041220 MD5Update, 041320 MD5Final,
041400 MD5Transform, 041C70, DELTA 044FA0-0459F0/045DA0/045F70/046150, then 0x012000-0x024000 (DetailTexture 014040.., NewWater, R_DrawSurfaceVerticesUP 015BC0,
profile save, sequence.c, STL) and the console area 040650.
## w40: event API rest, crc.c / md5.c, delta.c rest, common.c file helpers (src/engine/cl_events_w40.c (ev_w40.h, client chain), common_w40.c, crc_w40.c, md5_w40.c (common_w40.h), delta_w40.c, filesys_w40.c (delta_w40.h; both on w38.h); tests/test_{cl_events,common,crc,delta}_w40.py; thunks tests/w40_thunks.py)
done (all difftest-verified):
- event API: 046290 EV_PlaySound (S_StartStaticSound ecx = name / S_StartDynamicSound ecx = origin), 0465E0 EV_PlaybackEvent (sic: args.entindex = flags, args.flags 0),
  0466E0 EV_KillEvents, 0464F0 EV_PlayerTrace, 046590 EV_PrecacheEvent (returns ax only).
- common.c: 040050 COM_Munge, 040140 COM_UnMunge, 040240 COM_Munge2, 040330 COM_UnMunge2, 040430 COM_Munge3, 040520 COM_UnMunge3 (eax = len; tables 3720E8/F8/372108;
  byte-wise word access: callers pass unaligned buffers). w24 had COM_Munge/COM_Munge2 swapped (040050 is COM_Munge): fixed in cl_w24.h, cl_parse_w24.c, cl_main_w33.c,
  w24_thunks.py (CL_Move and CL_SendConsistencyInfo use 040050, CL_RegisterResources 040240).
  03F540 COM_LoadFile (hook 3785FC; inlined as COM_LoadFile_w40 by DELTA_Load, COM_LoadCacheFile 03F7B0, COM_LoadFileForMe 03FD30), 03F6D0 COM_FreeFile (hook 378604),
  03F6F0 COM_CopyFileChunk, 03F300 va (sic: the 16 buffers are 16 bytes apart), 03F340 COM_WriteFile, 03F490 COM_ExpandFilename (esi), 03F500 COM_FileSize,
  03FED0 COM_CompareFileTime, 03FF30 COM_GetGameDir, 03FF60 Auth_Init, 03FCA0 COM_Log (ecx = file, varargs), 03D9F0 COM_SizeofResourceList (edi, ebx; Xbox resource_t: pNext at +80),
  03FA70 COM_ListMaps, 046870 FS_Open (edx = options), 046890 FS_Close (edx), 0468A0 FS_FPrintf (IFileSystem +60 is a cdecl varargs member; the text is passed as format, sic).
- crc.c: 040F20 CRC32_ProcessBuffer, 041120 COM_BlockSequenceCRCByte (edx = length, ecx = sequence). md5.c: 041220 MD5Update (eax = data), 041320 MD5Final (eax, ebx;
  clears only 4 bytes of ctx, sic), 041400 MD5Transform (eax = in), 041C70 MD5_Hash_File (edx = name; ends with the file cache's slot +24).
- delta.c: 043E50 DELTA_FindFieldIndex, 043F80 DELTA_TestDelta, 044FA0 DELTA_LookupEncoder (ecx), 045020 DELTA_BuildFromLinks, 045140 DELTA_FindOffset,
  0451E0 DELTA_ParseType (ebx), 045440 DELTA_ParseField (eax = link, esi = pstream), 045670 DELTA_FreeDescription (esi), 0457B0 DELTA_FindDefinition (ecx),
  045840 DELTA_SkipDescription (edi), 0458D0 DELTA_ParseOneField (eax), 0459F0 DELTA_ParseDescription, 045DA0 DELTA_Load, 045F70 DELTA_RegisterDescription (eax; the Xbox build
  registers only the name), 046150 DELTA_PrintStats (eax, edi); 0460F0 DELTA_ClearStats_f and 0461B0 DELTA_DumpStats_f (not in functions.tsv: Ghidra missed them).
Not functions: 03D950 (SEH funclet of 03D620), 03E570 (the body of MSG_ReadBits 03E560), 046830 (tail of 046770), 040310/04033C/040620 (pieces of the munge code).
not yet in w40's range: the console 040720-040CE0 (040790 Con_Printf ...), draw/wad 042DC0-043BA0, 03B2A0-03B8A0, 03D470-03D620, 046970-046F40 (VGui?/key binding?),
then 0x012000-0x024000 (DetailTexture 014040.., NewWater, 015BC0 R_DrawSurfaceVerticesUP, profile save, sequence.c, STL, client callbacks) and 0x058000-0x066000.
