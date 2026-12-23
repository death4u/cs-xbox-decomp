#ifndef SYS_DLL_C2_H
#define SYS_DLL_C2_H
/* sys_dll_c2.h: the engine's system layer: errors, clock, entity DLL list, game info (sys_dll.cpp), the launcher's engine and
 * game objects (sys_engine.cpp, sys_mainwind.cpp) and its video mode (sys_getmodes.cpp) */
#include "w14.h"
#include "cbase_c2.h"
#ifdef DECOMP_TEST             /* the test build calls the original's; these are defined here */
#undef Sys_Error
#undef Con_SafePrintf
#undef Sys_FloatTime
#undef Sys_VID_FlipScreen
#undef Sys_GetSurfaceCacheSize
#undef Legacy_Sys_Printf
#undef Sys_FSWarning
void Sys_Error(const char *error, ...);
void Con_SafePrintf(const char *fmt, ...);
double Sys_FloatTime(void);
#endif
GLOBAL(int, giStateInfo);                        /* 551F98 */

/* liblist.gam: what the game directory says about itself */
typedef struct {
    int bIsMod;
    char szInfo[256], szDL[256], szHLVersion[32];
    int version, size, svonly, cldll, secure;
} modinfo_t;
_Static_assert(sizeof(modinfo_t) == 0x238, "modinfo_t");
#define eng_gmodinfo (*(modinfo_t *)gmodinfo)    /* 5EF280 */

/* the game DLLs' exported functions; the Xbox image has the game built in and leaves the tables empty */
typedef struct { unsigned int pFunction; const char *pFunctionName; } functiontable_t;
typedef struct { void *lDLLHandle; functiontable_t *functionTable; int functionCount; } extensiondll_t;
#define MAX_EXTENSION_DLL 50
GLOBAL(extensiondll_t, g_rgextdll[MAX_EXTENSION_DLL]);   /* 5EEEA0 */
GLOBAL(int, g_iextdllMac);                       /* 551FD0 */
typedef struct {                                 /* DLL_FUNCTIONS, NEW_DLL_FUNCTIONS: only what is called here */
    void *pfn0[33];
    void (*pfnSys_Error)(const char *error);     /* +84 */
    void *pfn34[16];
} dll_functions_t;
typedef struct { void (*pfnOnFreeEntPrivateData)(edict_t *); void (*pfnGameShutdown)(void); void *pfnShouldCollide; } new_dll_functions_t;
GLOBAL(dll_functions_t, gEntityInterface);       /* 5EF1A0 */
GLOBAL(dll_functions_t, gFunctionTable);         /* 37BDB0: the game's */
GLOBAL(new_dll_functions_t, gNewDLLFunctions);   /* 5EF4C0 */
GLOBAL(enginefuncs_t, g_engfuncsExportedToDlls); /* 379D48 */
GLOBAL(globalvars_t, gGlobalVariables);          /* 63B000 */
GLOBAL(int, svs_dll_initialized);                /* 636CE0 */
GLOBAL(IFileSystem *, g_pFullFileSystem);        /* 438C28 */
GLOBAL(int, svs_maxclients);                     /* 636CE8 */
GLOBAL(int, com_ignorecolons);                   /* 5518F0: COM_Parse takes ':' as part of a word */
GLOBAL(int, g_hfind);                            /* 379D40: the open FindFirst handle, -1 none */

int GetEntityAPI(void *pFunctionTable, int interfaceVersion);
void GiveFnptrsToDll(void *pengfuncsFromEngine, void *pGlobals);
void FreeAllEntPrivateData(void);
void FileSystem_AddFallbackGameDir(const char *dir);
void Host_Shutdown(void);
void Host_Error(const char *error, ...);
void NET_Config(int multiplayer);
#ifdef DECOMP_TEST
#define SYS_STDCALL __attribute__((stdcall))
#else
#define SYS_STDCALL
#endif

int Host_UpdateStatus(float *fps, int *nActive, int *nBots, int *nMaxPlayers, char *pszMap);
void Key_Event(int key, int down);
const char *Key_KeynumToString(int keynum);
int COM_TokenWaiting(const char *buffer);
int RunEngine(const char *basedir, const char *instance, const char *cmdline, const char *launchcmd);
void Sys_InitArgv(char *cmdline);
GLOBAL(CEngine *, eng);                          /* 379FA4 */
#define pgame (*(CGame **)&game)                 /* 379FAC */
GLOBAL(CVideoMode *, videomode);                 /* 551FE8 */

/* sys_dll_c2.c */
void ParseGenericGameInfo(const char *szKey, const char *szValue, modinfo_t *info);
unsigned FindNameInTable(const extensiondll_t *pDll, const char *pName);
void Sys_ShutdownGame(void);
/* sys_engine_c2.c, sys_mainwind_c2.c, sys_getmodes_c2.c: the base classes' destructors */
void *CEngine_Destruct(CEngine *self);
void *CGame_Destruct(CGame *self);
byte CVideoMode_Common_Init(CVideoMode *self, void *instance);
/* vid_d3d_c2.c */
void VID_InitD3D(void);
#endif
