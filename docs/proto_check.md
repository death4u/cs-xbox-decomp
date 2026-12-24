# proto_check: declarations against definitions in the Vita build

`python3 tools/proto_check.py` checks the following against the C definition each name links to on the Vita:
- every external function's declarations (from `gcc -aux-info` of every source the Vita Makefile compiles);
- the aliases in port/gen/symbols.ld;
- the argument lists of tests/*thunks*.py and src/test/sigs_c2*.txt;
- moved arguments: prototypes of one function with the same argument count where a named argument type (struct or typedef, agent prefixes such as `w34_` dropped) or an int/pointer pair sits at different positions. This is p1's same-count-different-kind check folded in; it is the only stage that sees two swapped *pointer* arguments (Draw_CacheReload). Without a definition in the tree the declarations are compared with each other;
- with `--lto`: gcc's own link-time check. Every source is compiled with `-flto -O0` and linked relocatably with `-Wlto-type-mismatch` (objects in build/proto/lto, cached by mtime; a cold run takes about 7 minutes at -j2). It sees what the kind check treats as alike: an int and a pointer that changed places, different structs, char/short against int. If every differing pair is two integer types (byte/short/bool/wchar16 vs int), the mismatch is benign by rule: the callers' values fit and AAPCS widens them. Global variables (array bounds) are skipped.

- with `--tables` (stage 6, tools/proto_tables.py): calls through function-pointer tables. gcc compiles every source with `-g -O0` (build/proto/dbg, cached), and pyelftools reads the result (`pip install pyelftools`; capstone is needed too). Each global that a source declares under the name of an xdata symbol is a root, with the struct or array type that source gives it. Every function-pointer slot in it is compared with the C definition of the function placed in that slot:
  - for tables in the data image, the function comes from relocs.c;
  - for tables the original code fills (cl_funcs ...), it comes from a `mov [slot], offset fn` in the original code (build/proto/code_stores.json);
  - for gEngfuncs / g_engfuncs, which are copies, it comes from cl_enginefuncs / g_engfuncsExportedToDlls.
  Pointers to further tables (pEventAPI, pEfxAPI, ...) are followed through the image. The slot-number wrappers (V_Class_Method in classes_c2.h, VFN macros) are compared with each vtable of a class derived from the wrapper's class (fields_c2*.txt) that holds a function of that method's name in that slot. A cold run takes about 5 minutes.

Usage: `python3 tools/proto_check.py [-j N] [--lto] [--tables] [--all]`

## tools/call_args.py: argument order against the original's code (review aid)
Types cannot show two swapped arguments of the same kind. `python3 tools/call_args.py [--all] [NAME ...]` handles that case: for every decompiled function it disassembles the original and lists each call to a function with a C name, with the words the original passes. The registers come from the callee's thunk or sig list. Next to them it shows the C calls of the same callee in the C body. Constants are then compared mechanically:
- immediates, `#define` / enum values, strings (the pushed address of a string in the image) and floats (their bits);
- a constant the original passes at argument i, but the C passes only at j != i, is flagged;
- calls whose stack words are not all pushes (floats stored with fstp / mov [esp+n]), or which have a struct or 64-bit argument, are listed with `--all` but not compared.

Current run: 14473 original calls have a C counterpart, 7250 are compared word by word, and 1 is flagged. That one is a false positive: SXWad_Warning takes `w` in esi, and a variadic callee has no register list. The round 2 and 3 order fixes (EMIT_SOUND_DYN, Netchan_Setup, Draw_CacheReload, S_Start*Sound) were made before this tool existed. Checked: run on wpn_knife.c as it was before the EMIT_SOUND_DYN fix, it flags each of the knife calls. (`--all` also prints the whitelisted findings with their reason). Run it after changing a prototype; aux-info output is cached in build/proto and redone when a source or any header is newer.

It compares the number of arguments, their order and their kinds: pointer, int, 64-bit, float, double, struct by value. It also compares the result. A difftest cannot see these mismatches: it stubs the callee, and in the test image the call goes to the original. It prints the findings that are not listed below and exits 1 when any remain.

Calling-convention attributes (stdcall, thiscall, regparm) exist only in the test image (DECOMP_TEST). On the Vita every call is AAPCS (hard float), so the check compares kinds, not conventions.

## Fixed (agent p4, 2026-12-23)
- **VectorNormalize, Length, R_StudioEstimateFrame, CL_StudioEstimateFrame, MSG_ReadHiresAngle:** callers declared a float result, but the C returns xreal (double on the Vita). The callers read s0, the low half of d0. All declarations are now xreal.
- **LoadScreen_Progress:** the third argument is an int (it is stored as g_iLoadBarParam). gl_draw / gl_sky passed 1.0f, in s0. They now pass the bits as an int.
- **D3DDevice_SetRenderState_LineWidth:** declared with a float in world_mesh_c2.h; it takes the float's bits as an int.
- **R_DecalShoot / R_DecalShoot_:** cl_parse_w27 declared 053A70 (R_DecalShoot_) as R_DecalShoot, which links to 053D30, with another argument order. It now calls R_DecalShoot_ in its C's order; w27_thunks follows.
- **R_LightPoint:** tri_api_c2 declared `(p, out)`. The C returns the struct, so the hidden result pointer goes in r0 and p in r1, which swapped them. On the Vita the call is now by value (R_LIGHTPOINT).
- **R_ResetLatched / R_UpdateLatchedVars:** cl_ents_w5 called 092350 (R_UpdateLatchedVars) as R_ResetLatched, which links to 092430.
- **SetFilePointerEx:** copy_files_c2 passed the 64-bit distance as two ints. The high half went to r2 and the result pointer to r3.
- **LiveSearch_Start:** XLiveMatch_QueryStandard passed long longs, which are 8-aligned (r2:r3). The C takes 8-byte, 4-aligned structs (r1:r2).
- **EMIT_SOUND_DYN:** cs_weapons.h (wpn_shared: knife, xm1014 and every EMIT_SOUND) declared `(entity, channel, sample, ...)`; the C (sound_sentence_c2) takes `(sample, entity, channel, ...)`. Declaration, EMIT_SOUND macro, calls and w3_thunks are now in the C order.
- **Netchan_Setup:** netchan_c2.h declared `(sock, chan, ...)`, so SV_ConnectClient passed NS_SERVER as the channel pointer. Now `(chan, sock, ...)`, sig reordered.
- **S_StartStaticSound / S_StartDynamicSound in CL_DemoPlaySound (cl_demo_w4):** declared in the thunk's register order (`sfx, entnum, ...` / `origin, entnum, ...`). The dynamic call passed (flags, pitch) where the original passes (pitch, 1). Both now use the C order.
- **Draw_CacheReload in Draw_CacheGet (draw_w16):** called `(wad, file, pic, pic, pLump)`; the C (draw_w34) is `(wad, pLump, file, pic, name)`. Every argument but the first was in the wrong place on the Vita. Fixed, w16_thunks follows.
- **MD5_Hash_File, ExportPrecacheList_Load:** declarations with `int` where the C has a seed array / a buffer. Every caller passed 0, so only the declarations changed.
- **Cmd_ExecuteString:** fixed by p1 in the c2 callers ((src, text) as in the C). p4's opposite fix (the C changed to (text, src)) was dropped in the merge.
- **GetClientTime (cl_enginefunc_t) and pfnTime (enginefuncs_t)** (stage 6): the slots are declared `float (*)(void)`, but the engine's C returns double. Every client / game call (77 call sites) read s0 instead of d0. Outside DECOMP_TEST the slots are now `double (*)(void)`; the x87 test image keeps float, where the two cannot differ.
- **V_CStudioModelRenderer_StudioEstimateFrame** (stage 6): the virtual-slot wrapper returned float, but the C (CStudioModelRenderer_StudioEstimateFrame) returns xreal. Its return letter in fields_c23.txt is now `x`, a new gen_c2 letter (`C2_XRET`): float in the x87 test image (st0, as the test expects; c2lib treats `x` as `f`) and double (d0) on the Vita. Plain `d` broke test_studio_c23 (StudioSetupBones), because the fake virtual then returned nothing in st0.
- **Wrong aliases from gen_skeleton (round 1):** MapIS_Index, Draw_CacheWadPreload, NameMap_EraseRange, XGIsSwizzledFormat, and CS_main's call of 110280.

## p1's list (docs/p1_proto_check.txt), status
- Fixed: EMIT_SOUND_DYN, ExportPrecacheList_Load, S_StartStaticSound / S_StartDynamicSound (cl_demo_w4), Draw_CacheReload, MD5_Hash_File, LoadScreen_Progress, Cmd_ExecuteString (p1).
- NET_AdrToString / NET_CompareAdr in net_api_w23.c: not a mismatch. Those lines are calls (`NET_AdrToString(*a)`, by value), which p1's regex read as declarations.
- HPAK_AddToQueue: the fourth argument is a file handle (void*) in every declaration. Its callers pass 0/NULL.
- Benign HANDLE int/void* differences (one 32-bit register either way): CloseHandle_xb, CreateFileA (template handle), CreateThread_xb, FS_Close, FindNextFile_xb, FlushFileBuffers_xb, GetExitCodeThread, GetFileSize, GetFileTime, GetOverlappedResult, ReadFile, SetEndOfFile_xb, SetFileTime, SetThreadPriority_xb, WriteFile_xb, XCalculateSignature*, XFindClose, XFindNext*, XInputSetState.
- vfprintf_xb / vsnprintf_xb: on ARM a va_list is a one-pointer struct, passed like a `void *`; fs_*_c2 pass VA_AS_PTR.
- HookServerMsg, Live_StartLogon, PM_PlayerTraceExt: see the whitelist.

## Benign (whitelist)
- `CFileSystem_Stdio_Mount`: the shared empty function (a bare `ret`, 1141E0). The original puts it in many table slots and hook defaults (engdst_* hooks, pfnAnimationAutomove, EV_StopAllSounds, ...). Whatever the arguments, it does nothing.
- `GameSession_VoiceMailDataReady`: 0E8AE0 returns E_NOTIMPL and ignores its arguments. The linker folded other no-op slots into it (LiveVisual_vtbl.SetText) as well as the IXHVEngineCallbacks slots.
- `GameSession_LocalChatDataReady`: an IXHVEngineCallbacks slot (GameSessionVtbl.Slot0, typed `int (*)(void)` only as a placeholder). The C never calls it through the table: only the voice library would, and the Vita has none.
- `GameSession_CommunicatorStatusUpdate`: as GameSession_LocalChatDataReady.
- `GameSession_VoiceMailStopped`: as GameSession_LocalChatDataReady.
- `_purecall`: the pure-virtual slots of abstract vtables. Reaching one is an error (Sys_Error) whatever the arguments.
- `*_TraceAttack`: VFN TraceAttack in cs_weapons_w7.h passes the direction as a Vector by value, a homogeneous float aggregate. Together with flDamage it goes in s0-s3, exactly like the definitions' four floats.
- `Live_StartLogon`: the third argument is declared int by the UI caller and void* by the C; the caller passes 0 and the C only stores it (one register either way).
- `lstrcpyW_xb`: the c2 declaration says int result, the native returns wchar16* (r0 either way; callers ignore it).
- `lstrcpynW`: WCHAR (uint16_t) vs wchar16 (unsigned short): the same type under two names.
- `SV_TestEntityPosition`: edict_t* vs int result (r0); callers test it for non-zero.
- `PVSNode`: mnode_t* vs int result (r0).
- `HookServerMsg`: returns the old hook (a function pointer), declared int by cdll_w51.h (r0).
- `GL_FillTransparentTexel`: pointer arguments to differently named pixel types (byte vs unsigned *): only the pointee type differs.
- `GL_ResampleTexture8`: as GL_FillTransparentTexel.
- `GL_MipMap`: as GL_FillTransparentTexel.
- `PM_PlayerTrace`: pmtrace_t and w33_pmtrace_t are the same 0x44-byte layout, returned through the hidden pointer in r0.
- `PM_PlayerTraceExt`: as PM_PlayerTrace.
- `FindFirstFile_xb`: HANDLE as int vs void* (one register).
- `FindNextFile_xb`: as FindFirstFile_xb.
- `CloseHandle_xb`: as FindFirstFile_xb.
- `vfprintf_xb`: va_list (a one-pointer struct on ARM, passed in one register) vs void*.
- `vsnprintf_xb`: as vfprintf_xb.
- `D3DDevice_SetPixelShader`: the shader handle as DWORD vs void* (one register).
- `CBaseEntity_SUB_DoNothing`: declared `(void)` where only its address is taken (think / engine function tables); the function ignores its argument.
- `HUD_GetStudioModelInterface`: declared `(void)` only to take its address (the client export table).
- `Server_GetBlendingInterface`: declared `(void)` only to take its address.
- `ammo_9mm`: an entity export declared `(void)` only to take its address (startup_w13.h).
- `cycler_sprite`: as ammo_9mm.
- `env_lightning`: as ammo_9mm.
- `func_door`: as ammo_9mm.
- `info_target`: as ammo_9mm.
- `item_suit`: as ammo_9mm.
- `light`: as ammo_9mm.
- `CKnife_Smack`: folded with the empty CFileSystem_Stdio_Mount (1141E0); the body ignores its argument.
- `HUD_NullCommand`: as CKnife_Smack.
- `XUI_Nop`: as CKnife_Smack.
- `MSG_EndBitWriting`: the definition does not use its argument; callers declare `(void)`.
- `R_StudioEntityLight`: alias of R_StudioDynamicLight (0907C0); that function ignores both arguments ("sic: the arguments are not used").
- `TexMem_Untrack`: alias of X_GpuMemTextureFree. The first argument (the texture) matches; the two extra trailing arguments are not read.
- `TEXTURETYPE_PlaySound`: Vector3 is {float x, y, z} by value, a homogeneous float aggregate. Two of them go in s0-s5, exactly like the definition's six floats.
- `UI_DrawText`: UIColor is {float r, g, b, a} by value, a homogeneous float aggregate. It goes in four s registers, like the four float arguments of the other declaration.
- `LiveEngine_*`: agent p2's offline UIX engine (uix_live.c). The natives are defined `(void)` and ignore their arguments. LiveEngine_GetExitInfo is now prototyped and fills the info with "cancelled" (p4 round 3).
- `XFriends_*`: p2's offline natives (uix_live.c), `(void)`. XFriends_Find and XFriends_Get now take their real arguments and zero the friend record (p4 round 3).
- `XNet*`: p2's offline network natives (xapi_live_net.c), `(void)`, returning an error / "no link".
- `XOnline*`: as XNet*. XOnlineMatchSessionGetInfo zeroes the id and key, and XOnlineStatReadGetResult sets every requested stat to int 0 (p4 round 3).
- `WSAStartup_xb`: as XNet* (WinSock off).
- `socket_xb`: as WSAStartup_xb.
- `closesocket_xb`: as WSAStartup_xb.
- `ioctlsocket_xb`: as WSAStartup_xb.
- `setsockopt_xb`: as WSAStartup_xb.
- `bind_xb`: as WSAStartup_xb.
- `connect_xb`: as WSAStartup_xb.
- `listen_xb`: as WSAStartup_xb.
- `accept_xb`: as WSAStartup_xb.
- `recv_xb`: as WSAStartup_xb.
- `recvfrom_xb`: as WSAStartup_xb.
- `send_xb`: as WSAStartup_xb.
- `sendto_xb`: as WSAStartup_xb.
- `select_xb`: as WSAStartup_xb.

## Dual names (stage 7: tools/dual_names.py, `proto_check.py --dual`)
A name that stands for two original addresses can link a Vita caller to the wrong C. Examples: the engine's and the
game DLL's COM_Parse, or two agents' names for neighbouring functions. Both sides have the same signature, so the
type stages see nothing. dual_names.py compares each decompiled function's Vita relocations (the symbols it calls and
reads in port/vita/build) with the original function's disassembly (the addresses it calls and touches). A finding is
a call (or read) whose linked C is at A when the original never calls A but calls another address the name is given
somewhere (declaration comments, GLOBAL comments, thunk tables, sigs, test .ld files).

Fixed:
- **Mod_LoadEntities and cl_parse_w24: COM_Parse.** The engine's 03EF80 was linked to the game DLL's 149F10, which
  writes the game's com_token, so Mod_LoadEntities read address 0. This is p1's de_aztec fault.
- **R_DrawEntitiesOnList: R_AddTEntity.** The original calls 093340 (AddTEntity, sorted into the transparent list),
  but the alias R_AddTEntity = AppendTEntity (093520, unsorted) is what got linked, so transparent entities were drawn
  in no order. gl_rmain_w25 now calls AddTEntity and the w25 thunk is renamed. cl_tent_w37's R_AddTEntity calls really
  are 093520.
- **CL_ParseSendExtraInfo: COM_AddDefaultDir.** Found by the declaration-address scan that preceded this tool;
  docs/v3k_load_findings.md has the details.
- **The weapon code: UTIL_VecToAngles.** Same scan; arguments swapped (docs/v3k_load_findings.md).

Benign (the two originals compute the same; tests/test_dual_names_p4.py runs the original the callers called against
the C they reach, 2000 cases each, bit for bit):
- `VectorAngles`: the engine's 067910 (PF_vectoangles_I, R_MultiGunshot, R_Projectile) and the client's 1BA790 (the C) give identical results.
- `CrossProduct`: the engine's 067830 (R_DecalNode) and the bot code's 17ADE0 (the C) give identical results.
