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
} w8_IFileSystemVtbl;
struct w8_IFileSystem { const w8_IFileSystemVtbl *vtbl; };
GLOBAL(w8_IFileSystem *, g_pFileSystem);
GLOBAL(void *, g_pFileSystemXbox);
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
void Xbox_Startup110280(void);                                        /* 110280 */
void FUN_000bf330(void);                                             /* 0BF330 (jmp 108470) */
void Con_DPrintf(const char *fmt, ...);                               /* 1141E0 */
void Lang_Init(void);                                                 /* 0BA550 */
void Lang_SetGame(const char *game);                                  /* 0BABF0 (edx = game) */
void LinkEntityTable_Init(void);                                      /* 0C2710 */
void SoundMgr_Init(void *snd);                                       /* 1066A0 (stdcall) */
void Input_Init(void *state);                                         /* 0BD7E0 */
void Profile_LoadCurrent(void);                                       /* 019820 */
void Profile_LoadData(void *state);                                   /* 0191F0 (ebx = state) */
void SoundMgr_105550(void *snd);                                         /* 105550 (ebx = snd) */
void XboxUI_InitLauncher(void);                                       /* 0E4980 */
void XboxUI_InitGame(void);                                           /* 0E8610 */
int RunEngine(const char *basedir, const char *mapcmd, const char *cmdline, const char *launchcmd); /* 0AD8A0 (ecx = basedir) */
void Con_SafePrintf(const char *fmt, ...);                            /* 0AC190 */
void Sys_Error(const char *fmt, ...);                                 /* 0AC090 */
#endif
