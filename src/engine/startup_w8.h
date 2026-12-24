/* startup_w8.h - the start-up chain of the Xbox build (agent w8): the game's main (0BF470), the launcher's engine
 * loop, Sys_InitGame, Host_Init and the init functions they call.  Layouts follow GoldSrc's sys_dll.c / host.c /
 * the launcher where the code agrees with them. */
#ifndef STARTUP_W8_H
#define STARTUP_W8_H
#include "w8_test_redirect.h"
#include "mathlib.h"
#include "../platform/xapi/xapi.h"
#ifdef DECOMP_TEST
#define W8_THISCALL __attribute__((thiscall))
#else
#define W8_THISCALL

#endif
typedef __SIZE_TYPE__ w8_size_t;
typedef int qboolean;
typedef unsigned char byte;

/* C runtime (the original's statically linked CRT; native on the Vita) */
void *malloc(w8_size_t n);
void *realloc(void *p, w8_size_t n);
void free(void *p);
void *memmove(void *d, const void *s, w8_size_t n);
void *memset(void *d, int c, w8_size_t n);
char *strstr(const char *s, const char *sub);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
int stricmp(const char *a, const char *b);
int strnicmp(const char *a, const char *b, w8_size_t n);
int tolower(int c);
long atol(const char *s);
int atoi(const char *s);
int sprintf(char *b, const char *fmt, ...);
void srand(unsigned seed);
typedef struct w8_FILE w8_FILE;
w8_FILE *fopen(const char *name, const char *mode);
w8_size_t fread(void *p, w8_size_t sz, w8_size_t n, w8_FILE *f);
int fclose(w8_FILE *f);

/* the init tracker (TRACEINIT of GoldSrc's sys_dll.c): who was initialised, to warn about unbalanced shutdowns */
typedef struct {
    const char *initname, *shutdownname;
    int referencecount, sequence;
    qboolean warningprinted;  /* byte */
    int _pad;
    double inittime, shutdowntime;
} initfunc_t;
typedef struct { initfunc_t **mem; int alloc, grow, size; initfunc_t **elements; } w8_initvec_t;   /* CUtlVector */
typedef struct { int numfuncs[4]; w8_initvec_t funcs[4]; } CInitTracker;
void CInitTracker_Init(CInitTracker *t, const char *init, const char *shutdown, int listnum);   /* 0B10A0 */
void CInitTracker_Shutdown(CInitTracker *t, const char *shutdown, int listnum);              /* 0B1130 */
void InitVec_Grow(w8_initvec_t *v, int num);                                                /* 0B1290 */
GLOBAL(CInitTracker, g_InitTracker);
GLOBAL(const double, g_w8_zero_d);

/* file system interface (C++ object; thiscall methods) */
typedef struct w8_IFileSystem w8_IFileSystem;
typedef struct {
    void *slot0[3];
    void (W8_THISCALL *RemoveAllSearchPaths)(w8_IFileSystem *fs);                       /* +0C */
    void (W8_THISCALL *AddSearchPath)(w8_IFileSystem *fs, const char *path, const char *id); /* +10 */
    void *slot5[33];
    void (W8_THISCALL *LogLevelLoadStarted)(w8_IFileSystem *fs, const char *name);     /* +98 */
    void *slot39[2];
    void (W8_THISCALL *PreloadList)(w8_IFileSystem *fs, const char *list, int x);      /* +A4 (reslists) */
    void *slot42[3];
    void (W8_THISCALL *SetPreloading)(w8_IFileSystem *fs, int on);                    /* +B4 */
    void *slot46[1];
    void (W8_THISCALL *SetWarningFunc)(w8_IFileSystem *fs, void (*fn)(const char *, ...)); /* +BC */
} w8_IFileSystemVtbl;
/* the second file system interface (memory cache) at 562148 */
typedef struct w8_IFileCache w8_IFileCache;
typedef struct { void *slot0[2]; void (W8_THISCALL *LoadList)(w8_IFileCache *c, const char *list); /* +08 */ } w8_IFileCacheVtbl;
struct w8_IFileCache { const w8_IFileCacheVtbl *vtbl; };
struct w8_IFileSystem { const w8_IFileSystemVtbl *vtbl; };
GLOBAL(w8_IFileSystem *, g_pFileSystem);
GLOBAL(w8_IFileCache *, g_pFileSystemXbox);
GLOBAL(byte, g_FileSystemXbox);
GLOBAL(const w8_IFileSystemVtbl, g_CFileSystem_vtbl);
void *CFileSystem_Construct(void *self);   /* 110420 (CFileSystem constructor, eax = this) */

/* host parameters (quakeparms_t) and the command line */
typedef struct { char *basedir, *cachedir; int argc; char **argv; void *membase; int memsize; } quakeparms_t;
GLOBAL(quakeparms_t, host_parms);
GLOBAL(char, g_szBaseDir[]);
GLOBAL(int, com_argc);
GLOBAL(char **, com_argv);
GLOBAL(char, com_gamedir[]);
GLOBAL(char, com_clientfallback[]);
int COM_CheckParm(const char *parm);                                 /* 03F160 */
void COM_FileBase(const char *in, char *out);                        /* 03EED0 */
void COM_ParmValueByName(const char *parm, const char *def, char *out); /* 03F970 */
void FileSystem_Init(void);                                          /* 03FA00 */
qboolean FileSystem_Create(void);                                    /* 046730 */
int FileSystem_SetGameDirectory(const char *basedir, const char *game); /* 046770 */
char *Q_stristr(const char *s, const char *sub);                     /* 0C9F50 */

/* cvars */
typedef struct cvar_s { const char *name; const char *string; int flags; float value; struct cvar_s *next; } w8_cvar_t;
void Cvar_RegisterVariable(w8_cvar_t *var);                          /* 0422A0 */
GLOBAL(w8_cvar_t, teampreference);
GLOBAL(w8_cvar_t, mp_dedicated_server);
GLOBAL(w8_cvar_t, mp_player_voting);
#define bot_quota cv_bot_quota             /* 37BF90 (named by chat2) */
#define bot_quota_match cv_bot_quota_match /* 37BFA4 */
GLOBAL(w8_cvar_t, bot_quota);
GLOBAL(w8_cvar_t, bot_quota_match);

/* the game's main and the Xbox start-up state */
int CS_main(int argc, char **argv, char **envp);                     /* 0BF470 */
void *GetLaunchData(void);                                           /* 0BF010 */
void Xbe_GetFileTime(void);                                          /* 0BF290 */
void StartupCvars_Register(void);                                    /* 0BF340 */
char *ReadReleaseMapFile(void);                                      /* 0BEF10 */
GLOBAL(int, g_bRunningFromDVD);          /* 552060 */
GLOBAL(unsigned int, g_XbeFileTime[2]);  /* 552070 */
GLOBAL(unsigned int, g_StartTSC[2]);     /* 552078 */
/* named by chat2 from their use in the game DLL; here the XGetLaunchInfo results */
#define g_dwLaunchDataType g_bLive          /* 552080 */
#define g_dwLaunchInfoResult g_fOnlineGame  /* 552084 */
#define g_LaunchData g_iGameMode            /* 5259E0 */
GLOBAL(DWORD, g_dwLaunchDataType);
GLOBAL(DWORD, g_dwLaunchInfoResult);
GLOBAL(int, g_LaunchData[0x300]);
GLOBAL(const char *, g_pszLaunchCmd);    /* 552068 */
GLOBAL(byte, g_bLaunchedFromDash);       /* 552088 */
GLOBAL(int, g_LaunchSetting0);           /* 5523B8 */
GLOBAL(int, g_LaunchSetting1);           /* 5523BC */
GLOBAL(int, g_371608);
GLOBAL(int, g_bTestMode);                /* 551EFC */
GLOBAL(byte, g_bSxwadLog);               /* 552748 */
GLOBAL(byte, g_bAutoExportResources);    /* 552089 */
GLOBAL(int, g_bLauncherUI);              /* 551854 */
GLOBAL(void *, g_pDirectSound);          /* 5522E4 */
#define g_SoundManager g_VoiceManager      /* 553ED8 */
GLOBAL(byte, g_SoundManager[]);
GLOBAL(byte, g_InputState[]);            /* 384E70 */
GLOBAL(int, g_3852F8);
GLOBAL(byte, g_552309);
GLOBAL(byte, g_552344);
GLOBAL(void *, g_pfn552CEC);
GLOBAL(int, g_552CF0);
GLOBAL(void *, g_pfn552CFC);
GLOBAL(int, g_552D00);
GLOBAL(byte, g_ProfileState[]);          /* 552F78 */
GLOBAL(unsigned int, g_SystemTime[2]);   /* 6CDFE0 */

/* original functions called from here, not decompiled yet (other ranges / not reached yet) */
void Xbox_Startup108340(void);                                        /* 108340 */
void Xbox_Startup110280(const char *name);                            /* 110280 (ebx = name): FileSystem_SetLanguageFile */
void FUN_000bf330(void);                                             /* 0BF330 (jmp 108470) */
void Con_DPrintf(const char *fmt, ...);                               /* 1141E0 */
void Lang_Init(void);                                                 /* 0BA550 */
int Lang_SetGame(const char *game);                                   /* 0BABF0 (edx = game) */
void LinkEntityTable_Init(void);                                      /* 0C2710 */
void SoundMgr_Init(void *snd);                                       /* 1066A0 (stdcall) */
void Input_Init(void *state);                                         /* 0BD7E0 */
int Profile_LoadCurrent(void);                                        /* 019820 */
int Profile_LoadData(byte *state);                                     /* 0191F0 (ebx = state) */
void SoundMgr_105550(void *snd);                                         /* 105550 (ebx = snd) */
void XboxUI_InitLauncher(void);                                       /* 0E4980 */
void XboxUI_InitGame(void);                                           /* 0E8610 */
int RunEngine(const char *basedir, const char *mapcmd, const char *cmdline, const char *launchcmd); /* 0AD8A0 (ecx = basedir) */
void Con_SafePrintf(const char *fmt, ...);                            /* 0AC190 */
void Sys_Error(const char *fmt, ...);                                 /* 0AC090 */

/* engine start-up: sys_dll.c / sys_engine.cpp / keys.c / zone.c */
typedef struct w8_IGame w8_IGame;
typedef struct { void *slot0[6]; void *(W8_THISCALL *GetMainWindowAddress)(w8_IGame *g); /* +18 */ } w8_IGameVtbl;
struct w8_IGame { const w8_IGameVtbl *vtbl; };
GLOBAL(w8_IGame *, game);                 /* 379FAC */
typedef struct w8_CEngine w8_CEngine;
typedef struct { void *slot0[3]; void (W8_THISCALL *SetState)(w8_CEngine *e, int state); /* +0C */ } w8_CEngineVtbl;
struct w8_CEngine { const w8_CEngineVtbl *vtbl; };
qboolean CEngine_Load(w8_CEngine *eng, qboolean dedicated, char *basedir, char *cmdline);   /* 0AED30 (thiscall) */
int Sys_InitGame(int bIsDedicated, char *lpOrgCmdLine, void *pwnd);  /* 0AD540 (ecx = bIsDedicated) */
void Sys_Init(void);                                                 /* 0AD190 */
void Sys_InitFloatTime(void);                                        /* 0AC360 */
void Sys_InitMemory(void);                                           /* 0AD310 */
void Sys_InitAuthentication(void);                                   /* 0AD380 */
int Sys_CheckMMX(void);                                              /* 0AFC00 */
void Key_SetBinding(int keynum, const char *binding);                /* 065D20 (ebx = keynum, eax = binding) */
void *Z_Malloc(int size);                                            /* 0C8E90 (eax = size) */
void Mem_DPrintf(int level, const char *fmt, ...);                   /* 0C8690 (ecx = level) */
int vsnprintf(char *b, w8_size_t n, const char *fmt, __builtin_va_list ap);
long time(long *t);
GLOBAL(void *, pmainwindow);              /* 5255C8 */
#define g_bIsDedicatedServer isDedicated   /* 5EF670 (named by w5) */
#define host_initialized cl_inited         /* 551D7C: host_initialized (Host_Init sets it last); named cl_inited by another agent */
GLOBAL(int, g_bIsDedicatedServer);
GLOBAL(qboolean, host_initialized);
GLOBAL(byte, gmodinfo[0x238]);            /* 5EF280 */
GLOBAL(int, idum);                        /* 551EC0 */
GLOBAL(int, g_bMMX);                      /* 5EF0F8 */
GLOBAL(void *, g_pfnLauncher5EF674);
GLOBAL(void *, g_pfnLauncher4E50AC);
GLOBAL(void *, g_pfnLauncher551FB8);
GLOBAL(int, maindc);                      /* 4E50A0 */
GLOBAL(int, baseRC);                      /* 4E50A8 */
GLOBAL(int, g_bVideoMode);                /* 551D60 (set by the video mode object) */
GLOBAL(w8_cvar_t, fs_preload);            /* 377E38 */
GLOBAL(char *, keybindings[256]);         /* 6CABE0 */
GLOBAL(int, g_nZoneAllocs);               /* 552318 */
GLOBAL(int, mem_dbglevel);                /* 552314 */
GLOBAL(int, g_bCSInitialized);            /* 551FC0 */
GLOBAL(CRITICAL_SECTION, g_CS);           /* 5EF680 */
GLOBAL(int, lowshift);                    /* 5EF108 */
GLOBAL(double, pfreq);                    /* 5EF100 */
GLOBAL(int, g_5EF268);
GLOBAL(double, curtime);                  /* 551FA0 */
GLOBAL(double, startimeoffset);           /* 551FA8 */
void Sys_VID_FlipScreen(void);                                   /* 0ACFE0 */
int Sys_GetSurfaceCacheSize(int width, int height);                                          /* 0AD0E0 */
void Legacy_Sys_Printf(const char *fmt, ...);                                            /* 0AD130 */
void Sys_FSWarning(const char *fmt, ...);                       /* 0AD420 */
int GL_SetMode(int vid, int *pmaindc, int *pbaseRC, const char *driver, const char *cmdline); /* 056A70 (eax, ebx, edi, esi, s0) */
int Host_Init(quakeparms_t *parms);                                   /* 05D9E0 (eax = parms) */
void Cvar_DirectSet(w8_cvar_t *var, const char *value);              /* 041F90 */
void Cbuf_AddText(const char *text);                                  /* 03B970 (edi = text) */
void Cbuf_Execute(void);                                              /* 03BB50 */
double Sys_FloatTime(void);                                           /* 0AC240 */
xreal Q_atof(const char *s);                                          /* 03DD30 (ecx = s) */
void Con_Printf(const char *fmt, ...);                                /* 040790 */

/* host.c */
typedef w8_cvar_t cvar_t_w8;
typedef struct xblock_s { int size; void *data; struct xblock_s *next, *prev; } xblock_t;   /* the Xbox zone/hunk block lists */
typedef struct { xblock_t *head, *tail; } xblocklist_t;
GLOBAL(xblocklist_t, g_xblocks[4]);       /* 55231C (the hunk list is [1]) */
void X_AddBlockToListTail(xblock_t *block, xblocklist_t *list);      /* 0C86F0 (esi = block, edi = list) */
GLOBAL(double, realtime);                 /* 6CE040 */
GLOBAL(w8_cvar_t, console);               /* 372118 */
GLOBAL(int, g_bLockScoreboard);           /* 551D90 */
GLOBAL(w8_cvar_t, chase_back);
GLOBAL(w8_cvar_t, chase_up);
GLOBAL(w8_cvar_t, chase_right);
GLOBAL(w8_cvar_t, chase_active);          /* 3718D8 */
GLOBAL(w8_cvar_t, com_filewarning);       /* 3720D0 */
GLOBAL(int, g_4253F0[0x100]);
GLOBAL(w8_cvar_t, net_log);
GLOBAL(w8_cvar_t, net_showpackets);
GLOBAL(w8_cvar_t, net_showdrop);
GLOBAL(w8_cvar_t, net_chokeloop);
GLOBAL(w8_cvar_t, net_drawslider);
GLOBAL(int, g_43EB9C[5]);
GLOBAL(int, cls_state);                   /* 7812E0 */
GLOBAL(byte *, host_basepal);             /* 6CE0A0 */
GLOBAL(byte, g_clmove[]);                 /* 78A6E0 (the client's playermove_t) */
GLOBAL(int, g_5518C0);
GLOBAL(w8_cvar_t, gl_ztrick);
GLOBAL(w8_cvar_t, vid_d3d);
GLOBAL(w8_cvar_t, gl_d3dflip);
GLOBAL(int, g_37B0EC);
GLOBAL(int, g_5526B4);
GLOBAL(void *, g_5DD740);
GLOBAL(int, g_5DD744);
GLOBAL(int, g_5D8F40[0x1200]);
#define g_438A20 g_demoPlayerActive       /* 438A20 (named by w4/w5) */
GLOBAL(int, g_438A20);
GLOBAL(w8_cvar_t, suitvolume);            /* 377D58 */
GLOBAL(int, host_hunklevel);              /* 6CE0D8 */
GLOBAL(int, giActive);                    /* 5EF7A0 */
GLOBAL(int, scr_skipupdate);              /* 6CE234 */
void Memory_Init(void);                                               /* 0C9220 */
void Host_Init_101DE0(void);                                          /* 101DE0 */
void Cvar_SetValue(const char *name, float value);                    /* 0421F0 */
w8_cvar_t *Cvar_FindVar(const char *name);                            /* 041F20 */
void Host_InitLocal(void);                                            /* 05BE30 */
void Cbuf_Init(void);                                                 /* 03B900 */
void Cmd_Init(void);                                                  /* 03C560 */
void Cmd_AddCommand(const char *name, void (*fn)(void));              /* 03C760 */
void Cvar_CvarList_f(void);                                           /* 042890 */
void V_Init(void);                                                    /* 0B6710 */
void COM_Init(void);                                                  /* 03E0D0 */
void HPAK_Init(void);                                                 /* 05BA60 */
void Key_Init(void);                                                  /* 0662B0 */
void Con_Init(void);                                                  /* 040650 */
void Decal_Init(void);                                                /* 0433B0 */
void NET_Init(void);                                                  /* 06D530 */
void DELTA_Init(void);                                                /* 0461F0 */
void SV_Init(void);                                                   /* 0A2090 */
void Host_Version(void);                                              /* 05D7B0 */
void R_InitTextures(void);                                           /* 04F0C0 */
byte *COM_LoadFile(const char *path, int usehunk, int *pLength);      /* 03F540 */
void *Hunk_Alloc(int size);                                           /* 0C8EE0 (eax = size) */
void GL_Init(void);                                                   /* 0568E0 */
void PM_Init(void *pm);                                               /* 074830 */
void VGui_Startup(void);                                              /* 0B54B0 */
void ClientDLL_Init(void);                                            /* 01C5D0 */
void GL_Log_f(void);                                                  /* 081140 */
void Draw_Init(void);                                                 /* 046E30 */
void SCR_Init(void);                                                  /* 0559F0 */
void R_Init(void);                                                    /* 04F640 */
void Host_Init_101AE0(void);                                          /* 101AE0 */
void CL_Init(void);                                                   /* 02BA10 */
void Cbuf_InsertText(const char *text);                               /* 03B9D0 (eax = text) */
void Host_ClearState_B6E40(void);                                    /* 0B6E40 */
void CheckGore(void);                                                 /* 05D710 */

/* cvar.c */
GLOBAL(w8_cvar_t *, cvar_sorted[0x1000]);  /* 434A20 */
GLOBAL(unsigned int, cvar_count);          /* 551928 */
GLOBAL(w8_cvar_t *, cvar_vars);            /* 551924 */
typedef void (*w8_cvarfindhook_t)(const char **);
typedef void (*w8_cvarsethook_t)(const char **, float *);
GLOBAL(w8_cvarfindhook_t, g_pfnCvarFindHook);           /* 3785E0 (debug hook, Con_DPrintf in the release) */
GLOBAL(w8_cvarsethook_t, g_pfnCvarSetHook);   /* 378554 */
w8_cvar_t **Cvar_LowerBound(w8_cvar_t **first, w8_cvar_t **last, const char *const *key, int unused); /* 042BA0 (ecx, eax, s0, s1) */
int Q_strncasecmp(const char *a, const char *b, int n);       /* 03DC30 (ecx, edx, eax) */
int Cmd_Exists(const char *name);                             /* 03C9D0 (edi = name) */
int snprintf(char *b, w8_size_t n, const char *fmt, ...);
#ifdef XREAL_X87
static inline int Q_ftol(xreal x)
{
    long long n;
    __asm__("fistpll %0" : "=m"(n) : "t"(x) : "st");
    if (x >= 0 ? (xreal)n > x : (xreal)n < x) n += x >= 0 ? -1 : 1;
    return (int)n;
}
#else
#define Q_ftol(x) ((int)(x))
#endif

/* cmd.c */
typedef struct { const char *buffername; unsigned short flags; byte *data; int maxsize, cursize; } w8_sizebuf_t;
typedef struct cmd_function_s { struct cmd_function_s *next; const char *name; void (*function)(void); int flags; } cmd_function_t;
GLOBAL(w8_sizebuf_t, cmd_text);           /* 748660 */
GLOBAL(cmd_function_t *, cmd_functions);  /* 5518E4 */
#define cvar_null_string g_pszCvarNull    /* 372174 (named by another agent) */
GLOBAL(const char *, cvar_null_string);
void Cmd_StuffCmds_f(void);    /* 03BCD0 */
void Cmd_Exec_f(void);         /* 03BF60 */
void Cmd_Echo_f(void);         /* 03C170 */
void Cmd_Alias_f(void);        /* 03C260 */
void Cmd_ForwardToServer(void);/* 03CCC0 */
void Cmd_Wait_f(void);         /* 03B8F0 */
void Cmd_CmdList_f(void);      /* 03CCD0 */
void Cache_Flush_f(void);      /* 0C8FF0 */
void X_MemPrintStats_f(void);  /* 0C8C40 */
void X_CacheByteSize_f(void);  /* 0C8CA0 */
void X_CacheItemCount_f(void); /* 0C8D40 */
void X_ExpensiveChecks_f(void);/* 0C8DC0 */
void X_AllocLocations_f(void); /* 0C8C70 */
void X_GpuMemReport_f(void);   /* 0B1710 */
GLOBAL(const char *, gamename);           /* 3720AC ("Half-Life") */
void *SZ_GetSpace(w8_sizebuf_t *buf, int length);                    /* 03ECE0 */
void Q_memcpy(void *dest, const void *src, int count);              /* 03DAA0 (eax = dest, ecx = src, edx = count) */
#endif
