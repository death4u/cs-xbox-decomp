/* cdll_w51.h - the engine's client DLL interface (GoldSrc cdll_int.c / cl_enginefuncs of cl_game.c) (agent w51):
 * the cl_enginefunc_t entries 01BE90-01D340 and the ClientDLL_* callers 01C5D0-01CC10.
 * Each cl_enginefunc_t entry first calls its "engine destination" hook (g_engdstAddrs at 3784C0; every entry points
 * to an empty function 1141E0 by default) with pointers to its arguments. */
#ifndef CDLL_W51_H
#define CDLL_W51_H
#include "cl_demo_w5.h"
#include "w51_test_redirect.h"

typedef void (*w51_hook0_t)(void);
typedef void (*w51_hook1_t)(void *a);
typedef void (*w51_hook2_t)(void *a, void *b);
typedef void (*w51_hook3_t)(void *a, void *b, void *c);
/* g_engdstAddrs (cl_enginefunc_t of hooks, 3784C0); the Xbox table matches the PC one up to COM_FreeFile (+0x144) */
GLOBAL(w51_hook1_t, engdst_pfnGetScreenInfo);          /* 3784F0 */
GLOBAL(w51_hook3_t, engdst_pfnRegisterVariable);       /* 3784F8 */
GLOBAL(w51_hook1_t, engdst_pfnGetCvarFloat);           /* 3784FC */
GLOBAL(w51_hook1_t, engdst_pfnGetCvarString);          /* 378500 */
GLOBAL(w51_hook2_t, engdst_pfnAddCommand);             /* 378504 */
GLOBAL(w51_hook2_t, engdst_pfnHookUserMsg);            /* 378508 */
GLOBAL(w51_hook1_t, engdst_pfnServerCmd);              /* 37850C */
GLOBAL(w51_hook1_t, engdst_pfnClientCmd);              /* 378510 */
GLOBAL(w51_hook2_t, engdst_pfnGetPlayerInfo);          /* 378514 */
GLOBAL(w51_hook2_t, engdst_pfnPlaySoundByName);        /* 378518 */
GLOBAL(w51_hook2_t, engdst_pfnPlaySoundByIndex);       /* 37851C */
GLOBAL(w51_hook3_t, engdst_pfnDrawConsoleStringLen);   /* 378534 */
GLOBAL(w51_hook1_t, engdst_pfnConsolePrint);           /* 378538 (CenterPrint calls it too) */
GLOBAL(w51_hook0_t, engdst_GetWindowCenterX);          /* 378540 */
GLOBAL(w51_hook0_t, engdst_GetWindowCenterY);          /* 378544 */
GLOBAL(w51_hook1_t, engdst_GetViewAngles);             /* 378548 */
GLOBAL(w51_hook1_t, engdst_SetViewAngles);             /* 37854C */
GLOBAL(w51_hook0_t, engdst_GetMaxClients);             /* 378550 */
GLOBAL(w51_hook1_t, engdst_PhysInfo_ValueForKey);      /* 378570 */
GLOBAL(w51_hook1_t, engdst_ServerInfo_ValueForKey);    /* 378574 */
GLOBAL(w51_hook2_t, engdst_GetMousePosition);          /* 378584 */
GLOBAL(w51_hook0_t, engdst_IsNoClipping);              /* 378588 */
GLOBAL(w51_hook0_t, engdst_GetLocalPlayer);            /* 37858C */
GLOBAL(w51_hook0_t, engdst_GetViewModel);              /* 378590 */
GLOBAL(w51_hook1_t, engdst_GetEntityByIndex);          /* 378594 */
GLOBAL(w51_hook0_t, engdst_GetClientTime);             /* 378598 */
GLOBAL(w51_hook3_t, engdst_pfnPlaySoundByNameAtLocation); /* 3785BC */
GLOBAL(w51_hook2_t, engdst_COM_ParseFile);             /* 378600 */
GLOBAL(w51_hook1_t, engdst_pfnServerCmdUnreliable);    /* 378644 */
GLOBAL(w51_hook2_t, engdst_CL_LoadModel);              /* 3785B0 */
GLOBAL(w51_hook2_t, engdst_CL_CreateVisibleEntity);    /* 3785B4 */
GLOBAL(w51_hook1_t, engdst_GetSpritePointer);          /* 3785B8 */
GLOBAL(w51_hook2_t, engdst_pfnPrecacheEvent);          /* 3785C0 */
typedef void (*w51_hook12_t)(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *, void *, void *);
GLOBAL(w51_hook12_t, engdst_pfnPlaybackEvent);         /* 3785C4 */
GLOBAL(w51_hook2_t, engdst_pfnWeaponAnim);             /* 3785C8 */
GLOBAL(w51_hook0_t, engdst_GetClientMaxspeed);         /* 378578 */
GLOBAL(w51_hook2_t, engdst_CheckParm);                 /* 37857C */
GLOBAL(w51_hook0_t, engdst_pfnGetGameDirectory);       /* 3785DC */
GLOBAL(w51_hook0_t, engdst_pfnGetLevelName);           /* 3785E8 */
GLOBAL(w51_hook1_t, engdst_pfnGetScreenFade);          /* 3785EC */
GLOBAL(w51_hook1_t, engdst_pfnSetScreenFade);          /* 3785F0 */
GLOBAL(w51_hook2_t, engdst_COM_AddAppDirectoryToSearchPath); /* 378628 */
GLOBAL(w51_hook3_t, engdst_COM_ExpandFilename);        /* 37862C */
GLOBAL(w51_hook2_t, engdst_PlayerInfo_ValueForKey);    /* 378630 */
GLOBAL(w51_hook2_t, engdst_PlayerInfo_SetValueForKey); /* 378634 */
GLOBAL(w51_hook2_t, engdst_GetPlayerUniqueID);         /* 378638 */
GLOBAL(w51_hook1_t, engdst_GetTrackerIDForPlayer);     /* 37863C */
GLOBAL(w51_hook1_t, engdst_GetPlayerForTrackerID);     /* 378640 */

/* hlsdk SCREENINFO (0x214) */
typedef struct { int iSize, iWidth, iHeight, iFlags, iCharHeight; short charWidths[256]; } w51_screeninfo_t;
/* hlsdk hud_player_info_t */
typedef struct {
    char *name;                 /* 00 */
    short ping;                 /* 04 */
    unsigned char thisplayer;   /* 06 */
    unsigned char spectator;    /* 07 */
    unsigned char packetloss;   /* 08 */
    char *model;                /* 0C */
    short topcolor;             /* 10 */
    short bottomcolor;          /* 12 */
} w51_hud_player_info_t;
/* the client's player_info_t (0x24C, cl.players at 7791F0) as far as used here */
typedef struct {
    int userid;                 /* 000 */
    char userinfo[0x100];       /* 004 */
    char name[0x20];            /* 104 */
    int spectator;              /* 124 */
    int ping;                   /* 128 */
    int packet_loss;            /* 12C */
    char model[0x40];           /* 130 */
    int topcolor;               /* 170 */
    int bottomcolor;            /* 174 */
    unsigned char rest[0x24C - 0x178];
} w51_player_info_t;
/* a client user message hook (malloc'ed list at 5518AC, linked through +0x18) */
typedef struct w51_usermsg_s { int number, size; char name[16]; struct w51_usermsg_s *next; void *pfn; } w51_usermsg_t;

GLOBAL(int, vid_width);                    /* 6CE2BC */
GLOBAL(int, vid_height);                   /* 6CE2C0 */
GLOBAL(int, window_center_x);              /* 6CE220 */
GLOBAL(int, window_center_y);              /* 6CE204 */
GLOBAL(int, g_nZoneAllocs);                /* 552318 */
GLOBAL(int, cl_maxclients);                /* 778A5C */
GLOBAL(int, cl_playernum);                 /* 771224 */
GLOBAL(int, cl_viewentity);                /* 778A64 */
GLOBAL(w51_player_info_t, w51_cl_players[32]); /* 7791F0 */
GLOBAL(void *, cl_sound_precache[0x201]);  /* 772A2C */
GLOBAL(int, sound_started);                /* 5526B4 */
GLOBAL(float, w51_cl_paused_f);            /* 37B100: a float cvar value; sounds are started only while it is 0 */
GLOBAL(float, r_origin[3]);                /* 6E7FD0 */
GLOBAL(float, cl_viewangles[3]);           /* 74A120 */
GLOBAL(char, cls_physinfo[]);              /* 785650 */
GLOBAL(char, cl_serverinfo[]);             /* 749E58 */
GLOBAL(int, cl_parsecountmod);             /* 74A064 */
GLOBAL(unsigned char, w51_cl_frames_pm[]); /* 74A2C0: cl.frames[].playerstate[].movetype, as the original indexes it */
GLOBAL(unsigned char *, cl_entities);      /* 551890 (cl_entity_t, 0x74C each) */
GLOBAL(int, cl_max_edicts);                /* 749D40 */
GLOBAL(unsigned char, cl_viewent[]);       /* 778A78 */
GLOBAL(double, cl_time);                   /* 74A290 */
GLOBAL(double, cl_oldtime);                /* 74A298 */
GLOBAL(float, w51_gravity);                /* 379A04 (sv_gravity's value) */
GLOBAL(char, eng_com_token[]);             /* 747DC0 */
GLOBAL(char, cls_netchan_message[]);       /* 781344 (sizebuf_t) */
GLOBAL(char, cls_datagram[]);              /* 783808 (sizebuf_t) */
GLOBAL(char, g_bFontsLoaded);              /* 552049 */
GLOBAL(char, g_FontMap[]);                 /* 553920 */

GLOBAL(char *, w51_cl_model_precache[]);   /* 77222C: cl.model_precache names (from slot 1), 0-terminated */
GLOBAL(char *, w51_cl_event_names);         /* 77123C: cl.event_precache[].filename, 0x10 apart */
GLOBAL(void *, g_worldEntities[0x200]);    /* 785BC0 */
GLOBAL(int, cl_numvisedicts);               /* 749D20 */
GLOBAL(void *, cl_beamentities[0x40]);      /* 6A81C0 */
GLOBAL(int, cl_numbeamentities);            /* 6A84C4 */
typedef struct { void *pSprite; char szName[64 - 4]; } w51_hudsprite_t;   /* only pSprite is used; 0xC apart */
GLOBAL(unsigned char *, gpSprites);     /* 551870 (12-byte entries) */
GLOBAL(int, nSprites);                      /* 551874 */
GLOBAL(float, cl_simvel[3]);                /* 74A150 */
GLOBAL(int, cl_usehull);                    /* 74A26C */
GLOBAL(int, cls_demorecording);             /* 785454 */
GLOBAL(int, cl_weaponstarttime);            /* 7791E0 */
GLOBAL(int, cl_weaponsequence);             /* 7791E4 */
GLOBAL(int, cl_viewent_body);               /* 778CAE */
GLOBAL(float, cl_maxspeed);                 /* 74A270 */
GLOBAL(char, com_gamedir[]);                /* 7481E0 */
GLOBAL(char, cl_levelname[]);               /* 778A34 */
GLOBAL(int, cls_state);                     /* 7812E0 */
GLOBAL(int, cl_sf[6]);                      /* 74A244 (screenfade_t) */
GLOBAL(int, com_argc);                      /* 748528 */
GLOBAL(char **, com_argv);                  /* 7482E4 */
GLOBAL(char, cls_userinfo[]);               /* 785148 */
GLOBAL(int, g_bClientDllCall);              /* 7D6D4C: set while the client DLL is being called */
GLOBAL(void *, cvar_vars);                  /* 551924 */
GLOBAL(void *, cmd_functions);              /* 5518E4 */

/* callees (original addresses; register arguments in the comments) */
void Mem_DPrintf(int level, const char *fmt, ...);                  /* 0C8690 (ecx = level) */
void *malloc(size_t n);
void *memset(void *d, int c, size_t n);
void Cvar_RegisterVariable(cvar_t *var);                            /* 0422A0 */
void Cmd_AddMallocCommand(const char *name, void (*fn)(void), int flags); /* 03C8C0 (edi = name) */
void Cmd_TokenizeString(char *text);                                /* 03C620 (eax = text) */
int Cmd_ForwardToServerInternal(void *pBuf);                        /* 03CB30 (ebx = pBuf) */
int HookServerMsg(const char *name, void *pfn);                     /* 02C690 */
int Draw_GetCharWidths(short *widths);                              /* 046A00 (edx = widths): the console font's widths, returns its height */
void *S_FindName(const char *name, int *pfInCache);                 /* 100CF0 */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */
void SCR_CenterPrint(const char *str);                              /* 055180 (esi = str) */
char *Info_ValueForKey(const char *s, const char *key);             /* 065290 */
char *eng_COM_Parse(char *data);                                    /* 03EF80 (eax) */
const unsigned short *UI_Localize(const char *text);                /* 0BB6A0 (ebx = text) */
void LoadFonts(void);                                               /* 0BC900 */
void **FontMap_Index(void *map, const int *key);                    /* 0BCD60 (ecx = map, eax = key) */
int Font_GetTextExtent(void *font, const unsigned short *text, float *width, float *height, int firstLineOnly); /* 0B96A0 (eax = text) */

void *CL_GetModelByIndex(int index);                               /* 02C200 (edi = index) */
typedef struct { int flags, entindex; float origin[3], angles[3], velocity[3]; int ducking; float fparam1, fparam2;
                 int iparam1, iparam2, bparam1, bparam2; } w51_event_args_t;   /* 0x48 */
void CL_QueueEvent(int flags, int index, float delay, w51_event_args_t *pargs);   /* 031390 (ebx = flags) */
void CL_WriteDemoEvent(int flags, int index, float delay, w51_event_args_t *pargs); /* 020950 */
void CL_WriteDemoWeaponAnim(int anim, int body);                     /* 020530 */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize);   /* 065760 */
int COM_ExpandFilename(char *filename);                              /* 03F490 (esi = filename) */
int pfnGetScreenInfo(w51_screeninfo_t *pscrinfo);                   /* 01BE90 */
cvar_t *pfnRegisterVariable(const char *name, const char *value, int flags); /* 01BEF0 */
float pfnGetCvarFloat(const char *name);                            /* 01BF70 */
char *pfnGetCvarString(const char *name);                           /* 01BFA0 */
int pfnAddCommand(const char *name, void (*fn)(void));              /* 01BFD0 */
int pfnServerCmd(const char *cmd);                                  /* 01C000 */
int pfnServerCmdUnreliable(const char *cmd);                        /* 01C070 */
int pfnClientCmd(const char *cmd);                                  /* 01C0E0 */
int pfnHookUserMsg(const char *name, void *pfn);                    /* 01C120 */
void pfnGetPlayerInfo(int ent_num, w51_hud_player_info_t *pinfo);   /* 01C180 */
void pfnPlaySoundByNameEx(const char *name, float volume, int positional);  /* 01C2A0 */
void pfnPlaySoundByIndexEx(int index, float volume, int positional);       /* 01C350 */
void pfnPlaySoundByName(const char *name, float volume);           /* 01C3E0 */
void pfnPlaySoundByIndex(int index, float volume);                 /* 01C400 */
void pfnPlaySoundByNameAtLocation(const char *name, float volume, float *origin); /* 01C420 */
void pfnDrawConsoleStringLen(const char *string, int *length, int *height); /* 01C4D0 */
void pfnConsolePrint(const char *string);                           /* 01C590 */
void pfnCenterPrint(const char *string);                            /* 01C5B0 */
char *COM_ParseFile(char *data, char *token);                       /* 01CDD0 */
int GetWindowCenterX(void);                                         /* 01D160 */
int GetWindowCenterY(void);                                         /* 01D170 */
void GetViewAngles(float *va);                                      /* 01D180 */
void SetViewAngles(float *va);                                      /* 01D1C0 */
int GetMaxClients(void);                                            /* 01D1F0 */
char *PhysInfo_ValueForKey(const char *key);                        /* 01D200 */
char *ServerInfo_ValueForKey(const char *key);                      /* 01D220 */
void GetMousePosition(int *mx, int *my);                            /* 01D240 */
int IsNoClipping(void);                                             /* 01D270 */
void *GetLocalPlayer(void);                                         /* 01D2B0 */
void *GetViewModel(void);                                           /* 01D2E0 */
void *GetEntityByIndex(int idx);                                    /* 01D2F0 */
double GetClientTime(void);                                         /* 01D320 (returns cl.time unrounded in st0) */
double hudGetClientOldTime(void);                                   /* 01D330 */
float hudGetServerGravityValue(void);                               /* 01D340 */
void *CL_LoadModel(const char *modelname, int *index);               /* 01D350 */
int CL_CreateVisibleEntity(int type, void *ent);                     /* 01D410 */
void *GetSpritePointer(int hspr);                                    /* 01D490 */
unsigned short pfnPrecacheEvent(int type, const char *name);         /* 01D4D0 */
void pfnPlaybackEvent(int flags, const void *pInvoker, unsigned short eventindex, float delay, float *origin, float *angles,
    float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);   /* 01D530 */
void pfnWeaponAnim(int sequence, int body);                          /* 01D6D0 */
float GetClientMaxspeed(void);                                       /* 01D720 */
char *pfnGetGameDirectory(void);                                     /* 01D730 */
const char *pfnGetLevelName(void);                                   /* 01D740 */
void pfnGetScreenFade(int *fade);                                    /* 01D760 */
void pfnSetScreenFade(int *fade);                                    /* 01D7B0 */
void CheckParm(const char *parm, char **ppnext);                     /* 01D800 */
void COM_AddAppDirectoryToSearchPath(const char *basedir, const char *appname); /* 01D850 */
int pfnCOM_ExpandFilename(const char *filename, char *nameOutBuffer, int nameOutBufferSize); /* 01D880 */
const char *PlayerInfo_ValueForKey(int playerNum, const char *key);  /* 01D9A0 */
void PlayerInfo_SetValueForKey(const char *key, const char *value);  /* 01DA00 */
int GetPlayerUniqueID(int iPlayer, char playerID[16]);               /* 01DA30 */
int GetTrackerIDForPlayer(int playerSlot);                           /* 01DAA0 */
int GetPlayerForTrackerID(int trackerID);                            /* 01DAE0 */
void *GetFirstCvarPtr(void);                                         /* 01DB30 */
void *GetFirstCmdFunctionHandle(void);                               /* 01DB40 */
void *GetNextCmdFunctionHandle(void *cmd);                           /* 01DB50 */

/* ---- ClientDLL_* (cdll_int.c): the engine side of the client DLL interface.  The Xbox links the client DLL
 * statically: ClientDLL_LoadFuncs fills cldll_func_t (cl_funcs, 7D6CA0, 0x2B pointers) with its functions. */
typedef struct {
    int (*pInitFunc)(void *pEnginefuncs, int iVersion);         /* 00 */
    void (*pHudInitFunc)(void);                                 /* 04 */
    int (*pHudVidInitFunc)(void);                               /* 08 */
    void *pHudRedrawFunc;                                       /* 0C */
    int (*pHudUpdateClientDataFunc)(void *cdata, float time);   /* 10 */
    void *pHudResetFunc, *pClientMove;                          /* 14 */
    void (*pClientMoveInit)(void *ppmove);                      /* 1C */
    void *pClientTextureType, *pIN_ActivateMouse, *pIN_DeactivateMouse, *pIN_MouseEvent, *pIN_ClearStates,
         *pIN_Accumulate, *pCL_CreateMove, *pCL_IsThirdPerson, *pCL_GetCameraOffsets, *pFindKey, *pCamThink,
         *pCalcRefdef;                                          /* 20 */
    int (*pAddEntity)(int type, void *ent, const char *modelname);   /* 50 */
    void *pCreateEntities, *pDrawNormalTriangles, *pDrawTransparentTriangles, *pStudioEvent; /* 54 */
    void (*pPostRunCmd)(void *from, void *to, void *cmd, int runfuncs, double time, unsigned int random_seed); /* 64 */
    void (*pShutdown)(void);                                    /* 68 */
    void *pTxferLocalOverrides, *pProcessPlayerState, *pTxferPredictionData, *pReadDemoBuffer,
         *pConnectionlessPacket, *pGetHullBounds;               /* 6C */
    void (*pHudFrame)(double time);                             /* 84 */
    void *pKeyEvent, *pTempEntUpdate, *pGetUserEntity, *pVoiceStatus, *pDirectorMessage; /* 88 */
    int (*pStudioInterface)(int version, void *ppinterface, void *pstudio);   /* 9C */
    void *pChatInputPosition, *pGetPlayerTeam, *pClientFactory; /* A0 */
} w51_cldll_func_t;
GLOBAL(w51_cldll_func_t, cl_funcs);          /* 7D6CA0 */
GLOBAL(int, g_bShutdownHook);                /* 55184C: the client DLL's functions are linked */
GLOBAL(int, w51_cldll_551850);               /* 551850 */
GLOBAL(int, w51_cldll_785794);               /* 785794 */
GLOBAL(char, cl_enginefuncs[]);              /* 371610 (cl_enginefunc_t) */
GLOBAL(char, g_clmove[]);                    /* 78A6E0 (playermove_t) */
GLOBAL(float, w51_cl_lw_value);              /* 371C50: cl_lw's value */
GLOBAL(int, cls_spectator);                  /* 78578C */
GLOBAL(unsigned char *, cl_worldmodel);      /* 778A68 */
GLOBAL(void *, pStudioAPI);                  /* 378C90 */
GLOBAL(char, w51_studioapi_default[]);       /* 378C84 */
GLOBAL(char, w51_studio_engine_api[]);       /* 378BD0 */
GLOBAL(void *, r_righthand);                 /* 551ED8 */
GLOBAL(w51_usermsg_t *, gClientUserMsgs);    /* 5518AC */
GLOBAL(int, g_bLauncherUI);                  /* 551854 */
GLOBAL(int, cls_demoplayback);               /* 785458 */
GLOBAL(int, cl_weapons);                     /* 74A0E8 */
GLOBAL(float, scr_fov_value);                /* 377668 */
GLOBAL(void *, gpSprite);                    /* 551878 */
GLOBAL(int, gCrosshair);                     /* 7D6170 */
typedef void (*w51_hook378620_t)(void);
GLOBAL(w51_hook378620_t, g_pfnHook378620);   /* 378620 */
void NetAPI_CancelAllRequests(void);         /* 067C40 */
void NetAPI_ClearResponses(void);            /* 067C70 */
void SPR_Shutdown(void);                     /* 022C50 */
void Cvar_RemoveHudCvars(void);              /* 042400 */
void Cmd_RemoveMallocedCommands(int flag);   /* 03C990 (ebx = flag) */
void CL_InitPlayerHulls(void);               /* 02B910 */
int CL_IsDevOverviewMode(void);              /* 0335F0 */
int PVSNode(void *node, const float *mins, const float *maxs);   /* 0779E0 */
void CL_WriteDemoClientData(void *cdata);    /* 020490 */
void Cvar_SetValue(const char *name, float value);               /* 0421F0 */
int V_ScreenShake(const char *pszName, int iSize, void *pbuf);   /* 0B6460 */
int V_ScreenFade(const char *pszName, int iSize, void *pbuf);    /* 0B6500 */
/* the client DLL functions cl_funcs gets (cl_dll; addresses of the originals) */
int Initialize(void *pEnginefuncs, int iVersion);                 /* 18B7A0 */
int HUD_VidInit(void);                                            /* 18B7E0 */
void HUD_Init(void);                                              /* 18B800 */
int HUD_Redraw(float time, int intermission);                     /* 18B850 */
int HUD_UpdateClientData(void *cdata, float time);                /* 18B870 */
void HUD_Reset(void);                                             /* 18B890 */
void HUD_PlayerMove(void *ppmove, int server);                    /* 18B700 */
void HUD_PlayerMoveInit(void *ppmove);                            /* 18B6C0 */
char HUD_PlayerMoveTexture(char *name);                           /* 18B6F0 */
void ClientDLL_DeactivateMouse(void);                             /* 0ACF30 */
void ClientDLL_ClearStates(void);                                 /* 0ACF50 */
void CAM_Think(void);                                             /* 18BA60 */
void HUD_Shutdown(void);                                          /* 18B830 */
void HUD_DirectorMessage(int iSize, void *pbuf);                  /* 18B970 */
void XUI_InGameDoNothing(void);   /* 1141E0 (every empty function) */
void CL_CreateMove(float frametime, void *cmd, int active);
int CL_IsThirdPerson(void);
void CL_CameraOffset(float *ofs);
void *KB_Find(const char *name);
void V_CalcRefdef(void *pparams);
int HUD_AddEntity(int type, void *ent, const char *modelname);
void HUD_CreateEntities(void);
void HUD_DrawNormalTriangles(void);
void HUD_DrawTransparentTriangles(void);
void HUD_StudioEvent(const void *event, const void *entity);
void HUD_PostRunCmd(void *from, void *to, void *cmd, int runfuncs, double time, unsigned int random_seed);
void HUD_TxferLocalOverrides(void *state, const void *client);
void HUD_ProcessPlayerState(void *dst, const void *src);
void HUD_TxferPredictionData(void *ps, const void *pps, void *pcd, const void *ppcd, void *wd, const void *pwd);
void Demo_ReadBuffer(int size, unsigned char *buffer);
int HUD_ConnectionlessPacket(const void *net_from, const char *args, char *response_buffer, int *response_buffer_size);
int HUD_GetHullBounds(int hullnumber, float *mins, float *maxs);
void HUD_Frame(double time);
int HUD_Key_Event(int down, int keynum, const char *pszCurrentBinding);
void HUD_TempEntUpdate(double frametime, double client_time, double cl_gravity, void *ppTempEntFree, void *ppTempEntActive,
    int (*Callback_AddVisibleEntity)(void *pEntity), void (*Callback_TempEntPlaySound)(void *pTemp, float damp));
int stub_PrecacheModel(const char *s);   /* 1A7550 (its code is HUD_GetUserEntity's) */
void HUD_VoiceStatus(int entindex, int bTalking);
int HUD_GetStudioModelInterface(int version, void *ppinterface, void *pstudio);
void ClientDLL_Init(void);                                        /* 01C5D0 */
void ClientDLL_LoadFuncs(void);                                   /* 01C6F0 */
void ClientDLL_PostRunCmd(void *from, void *to, void *cmd, int runfuncs, double time, unsigned int random_seed); /* 01C8A0 (edx = runfuncs, ecx = random_seed) */
int ClientDLL_AddEntity(int type, void *ent);                     /* 01C910 (edi = type, esi = ent) */
void ClientDLL_Shutdown(void);                                    /* 01CA40 */
void ClientDLL_HudVidInit(void);                                  /* 01CAC0 */
void ClientDLL_HudInit(void);                                     /* 01CB40 */
void ClientDLL_Frame(double time);                                /* 01CBD0 */
void ClientDLL_UpdateClientData(void);                            /* 01CC10 */

/* ---- SPR_GetList */
GLOBAL(w51_hook2_t, engdst_pfnSPR_GetList);  /* 3784E8 */
GLOBAL(w51_hook3_t, g_pfnLoadFileHook);      /* 3785FC (COM_LoadFile's hook) */
GLOBAL(void *, loadcache);                   /* 747DA0 */
GLOBAL(int, loadsize);                       /* 74852C */
GLOBAL(void *, loadbuf);                     /* 748520 */
typedef struct { char szName[64], szSprite[64]; int hspr, iRes; int left, right, top, bottom; } w51_client_sprite_t; /* 0x98 */
long atol(const char *s);
void *Hunk_Alloc(int size);                  /* 0C8EE0 (eax = size) */
void *Hunk_TempAlloc(int size);              /* 0C8FA0 */
void *Z_Malloc(int size);                    /* 0C8E90 (eax = size) */
void *Cache_Alloc(void *c, int size);        /* 0C9130 (ebx = c, eax = size) */
w51_client_sprite_t *SPR_GetList(char *psz, int *piCount);       /* 01CE10 */

/* ---- LoadBMP8 (an 8-bit Windows bitmap from an open file) */
void *memmove(void *d, const void *s, size_t n);
void LoadBMP8(FileHandle_t file, unsigned char **ppbPalette, unsigned char **ppbBits, int *width, int *height); /* 01BBC0 (eax = ppbPalette) */
#endif
