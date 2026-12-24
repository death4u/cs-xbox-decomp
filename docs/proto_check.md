# proto_check: declarations against definitions in the Vita build

`python3 tools/proto_check.py` checks the following against the C definition each name links to on the Vita:
- every external function's declarations (from `gcc -aux-info` of every source the Vita Makefile compiles);
- the aliases in port/gen/symbols.ld;
- the argument lists of tests/*thunks*.py and src/test/sigs_c2*.txt.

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
- **Wrong aliases from gen_skeleton (round 1):** MapIS_Index, Draw_CacheWadPreload, NameMap_EraseRange, XGIsSwizzledFormat, and CS_main's call of 110280.

## Benign (whitelist)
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
- `LiveEngine_*`: agent p2's offline UIX engine (uix_live.c). The natives are defined `(void)` and ignore their arguments. Note for p2: those with out parameters, such as LiveEngine_GetExitInfo, do not fill them.
- `XFriends_*`: p2's offline natives (uix_live.c), `(void)`. XFriends_Find and XFriends_Get do not fill their results.
- `XNet*`: p2's offline network natives (xapi_live_net.c), `(void)`, returning an error / "no link".
- `XOnline*`: as XNet*. XOnlineMatchSessionGetInfo and XOnlineStatReadGetResult do not fill their outputs.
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
