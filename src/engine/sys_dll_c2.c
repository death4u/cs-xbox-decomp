/* sys_dll_c2.c: errors, the clock, the game DLL's function tables and liblist.gam (sys_dll.cpp; decompiled from default.xbe) */
#include "sys_dll_c2.h"
GLOBAL(int, g_bDedicatedLoadingLine);            /* 551FB0: the dedicated console shows a line of dots */
GLOBAL(int, g_bFirstFloatTime);                  /* 379D44 */
GLOBAL(unsigned, sys_oldtime);                   /* 4E4C98 */
GLOBAL(int, sys_sametimecount);                  /* 4E4C9C */
GLOBAL(char, szAlertMessage[1024]);              /* 4E4CA0 */
GLOBAL(int, g_bShutdownHook);                    /* 55184C */
GLOBAL(w14_voidfn_t, g_pfnShutdownHook);         /* 7D6CC8 */
GLOBAL(int, g_nMissingFiles);                    /* 5BD974: Sys_FSWarning calls */
GLOBAL(int, g_bDedicatedRunning);                /* 551DA0 */
GLOBAL(int, g_37A5B8);                    /* 37A5B8 */
GLOBAL(char, g_progressText[]);                  /* 526AE8 */
#ifdef DECOMP_TEST            /* the original calls the kernel through its import table */
GLOBAL(void, (SYS_STDCALL *c2imp_EnterCriticalSection)(CRITICAL_SECTION *cs));   /* 3210C0 */
GLOBAL(void, (SYS_STDCALL *c2imp_LeaveCriticalSection)(CRITICAL_SECTION *cs));   /* 3210C4 */
#define EnterCriticalSection c2imp_EnterCriticalSection
#define LeaveCriticalSection c2imp_LeaveCriticalSection
int QueryPerformanceCounter_c2(int64_t *counter) __asm__("c2o_QueryPerformanceCounter");   /* the cdecl thunk of sigs_c2*.txt */
#undef QueryPerformanceCounter
#define QueryPerformanceCounter QueryPerformanceCounter_c2
#endif
typedef void (*consoleprint_t)(const char *fmt, ...);
#define g_pfnConsolePrint (*(consoleprint_t *)&g_pfnLauncher551FB8)   /* the dedicated server's console */
typedef struct IDedicatedExports { struct IDedicatedExportsVtbl { void *dtor; void (THISCALL *Sys_Printf)(struct IDedicatedExports *self, const char *text); } *vtbl; } IDedicatedExports;
GLOBAL(IDedicatedExports *, dedicated_);         /* 551FD4 */
#define NUL_TERMINATED_COPY(dest, src) (Q_strncpy_sys(dest, src, sizeof(dest) - 1), (dest)[sizeof(dest) - 1] = 0)

/* Q_strncpy, inlined by the original */
static inline void Q_strncpy_sys(char *dest, const char *src, int count)
{
    while (*src && count-- != 0) *dest++ = *src++;
    *dest = 0;
}

#ifndef __arm__        /* the Vita's own is in src/platform */
/* 0AC090: Sys_Error */
void Sys_Error(const char *error, ...)
{
    __builtin_va_list args;
    char text[1024];
    __builtin_va_start(args, error);
    vsnprintf(text, sizeof(text), error, args);
    __builtin_va_end(args);
    if (!strchr(text, '\n')) {                   /* sic: one byte too far when the text is cut off */
        char *end = text;
        while (*end) end++;
        end[0] = '\n';
        end[1] = 0;
    }
    if (svs_dll_initialized && gEntityInterface.pfnSys_Error) gEntityInterface.pfnSys_Error(text);
    Log_Printf("FATAL ERROR (shutting down): %s\n", text);
    if (g_bIsDedicatedServer) {
        if (g_pfnConsolePrint) g_pfnConsolePrint("FATAL ERROR (shutting down): %s\n", text);
        Sleep(10000);
        return;                                  /* sic: the exit() is missing, the game goes on */
    }
    Con_SafePrintf(text);
    giActive = 2;                                /* DLL_PAUSED */
    giStateInfo = 4;                             /* DLL_CLOSE: ends the frame loop */
}
#endif

/* 0AC190: Con_SafePrintf (Sys_Printf: only the dedicated server has a console) */
void Con_SafePrintf(const char *fmt, ...)
{
    __builtin_va_list args;
    char text[1024];
    __builtin_va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    __builtin_va_end(args);
#ifndef DECOMP_TEST
    {   /* Vita: env.txt conlog=1 copies the console to ux0:data/xita-cs/log.txt (platform addition) */
        void plat_log(const char *fmt, ...); int plat_cfg_int(const char *key, int def);
        static int on = -1;
        if (on < 0) on = plat_cfg_int("conlog", 0);
        if (on) plat_log("con: %s", text);
    }
#endif
    if (g_bIsDedicatedServer && g_pfnConsolePrint) {
        if (COM_CheckParm("-steam") && g_bDedicatedLoadingLine && text[0] != '.') {
            g_pfnConsolePrint("\n");
            g_bDedicatedLoadingLine = FALSE;
        }
        g_pfnConsolePrint("%s", text);
    }
}

/* 0AC240: Sys_FloatTime (seconds since the start) */
double Sys_FloatTime(void)
{
    if (!g_bCSInitialized) return 1.0;
    EnterCriticalSection(&g_CS);
    {
        int64_t counter;
        unsigned now;
        QueryPerformanceCounter(&counter);
        now = (unsigned)(counter >> lowshift);
        if (g_bFirstFloatTime) {
            g_bFirstFloatTime = FALSE;
            sys_oldtime = now;
        } else if (now <= sys_oldtime && sys_oldtime - now < 0x10000000) {
            sys_oldtime = now;                   /* the clock went back a little */
        } else {
            xreal time = (xreal)(now - sys_oldtime) * pfreq + curtime;
            sys_oldtime = now;
            curtime = time;
            if (time != startimeoffset) {
                sys_sametimecount = 0;
            } else if (++sys_sametimecount > 100000) {   /* stands still: push it */
                time += 1.0;
                curtime = time;
                sys_sametimecount = 0;
            }
            startimeoffset = time;               /* here: the time of the last call */
        }
    }
    LeaveCriticalSection(&g_CS);
    return curtime;
}

/* 0AC480: FindNameInTable (the address of an exported function) */
unsigned FindNameInTable(const extensiondll_t *pDll, const char *pName)
{
    for (int i = 0; i < pDll->functionCount; i++)
        if (FStrEq(pName, pDll->functionTable[i].pFunctionName)) return pDll->functionTable[i].pFunction;
    return 0;
}

/* 0AC4F0: FunctionFromName (engine function of the game DLL) */
unsigned FunctionFromName(const char *pName)
{
    int count = g_iextdllMac;
    for (int i = 0; i < count; i++) {
        unsigned function = FindNameInTable(&g_rgextdll[i], pName);
        if (function) return function;
    }
    Con_Printf("Can't find proc: %s\n", pName);
    return 0;
}

/* 0AC610: ParseGenericGameInfo (one line of liblist.gam) */
void ParseGenericGameInfo(const char *szKey, const char *szValue, modinfo_t *info)
{
    if (!Q_strncasecmp("url_info", szKey, 99999)) {
        info->bIsMod = TRUE;
        NUL_TERMINATED_COPY(info->szInfo, szValue);
    } else if (!Q_strncasecmp("url_dl", szKey, 99999)) {
        info->bIsMod = TRUE;
        NUL_TERMINATED_COPY(info->szDL, szValue);
    } else if (!Q_strncasecmp("version", szKey, 99999)) {
        info->bIsMod = TRUE;
        info->version = atoi(szValue);
    } else if (!Q_strncasecmp("size", szKey, 99999)) {
        info->bIsMod = TRUE;
        info->size = atoi(szValue);
    } else if (!Q_strncasecmp("svonly", szKey, 99999)) {
        info->bIsMod = TRUE;
        info->svonly = atoi(szValue) != 0;
    } else if (!Q_strncasecmp("cldll", szKey, 99999)) {
        info->bIsMod = TRUE;
        info->cldll = atoi(szValue) != 0;
    } else if (!Q_strncasecmp("secure", szKey, 99999)) {
        info->bIsMod = TRUE;
        info->secure = atoi(szValue) != 0;
    } else if (!Q_strncasecmp("hlversion", szKey, 99999)) {
        NUL_TERMINATED_COPY(info->szHLVersion, szValue);
    } else if (!Q_strncasecmp("fallback_dir", szKey, 99999)) {
        FileSystem_AddFallbackGameDir(szValue);
    }
}

/* LoadThisDll, inlined: the game DLL is part of the image, so there is nothing to load and no function table */
static void LoadThisDll(void)
{
    GiveFnptrsToDll(&g_engfuncsExportedToDlls, &gGlobalVariables);
    if (g_iextdllMac == MAX_EXTENSION_DLL) {
        Con_Printf("Too many DLLs, ignoring remainder\n");
    } else {
        extensiondll_t *dll = &g_rgextdll[g_iextdllMac++];
        dll->lDLLHandle = NULL;
        dll->functionTable = NULL;
        dll->functionCount = 0;
    }
}

/* 0AC820: LoadEntityDLLs (reads liblist.gam and connects the engine with the game DLL) */
void LoadEntityDLLs(const char *szBaseDir)
{
    char szGameDir[64], szKey[64], szValue[256], szPath[260];
    void *file;
    int i;
    memset(&eng_gmodinfo, 0, sizeof(modinfo_t));
    memset(g_rgextdll, 0, sizeof(g_rgextdll));
    eng_gmodinfo.version = 1;
    eng_gmodinfo.svonly = TRUE;
    g_iextdllMac = 0;
    i = COM_CheckParm("-game");
    if (i && i < com_argc - 1) NUL_TERMINATED_COPY(szGameDir, com_argv[i + 1]);
    else NUL_TERMINATED_COPY(szGameDir, "valve");
    if (Q_strncasecmp("valve", szGameDir, 99999)) eng_gmodinfo.bIsMod = TRUE;
    snprintf(szPath, sizeof(szPath), "%s", "liblist.gam");
    file = V_IFileSystem_Open(g_pFullFileSystem, szPath, "rb", NULL);
    if (file) {
        int size = V_IFileSystem_Size(g_pFullFileSystem, file), read;
        char *buffer, *data;
        if (size == 0 || size > 0x40000) Sys_Error("Game listing file size is bogus [%s: size %i]", "liblist.gam", size);
        buffer = malloc(size + 1);
        if (!buffer) Sys_Error("Could not allocate space for game listing file of %i bytes", size + 1);
        read = V_IFileSystem_Read(g_pFullFileSystem, buffer, size, file);
        if (read != size) Sys_Error("Error reading in game listing file, expected %i bytes, read %i", size, read);
        buffer[size] = 0;
        com_ignorecolons = TRUE;
        for (data = buffer;;) {
            data = eng_COM_Parse(data);
            if (!com_token[0]) break;
            NUL_TERMINATED_COPY(szKey, com_token);
            data = eng_COM_Parse(data);
            NUL_TERMINATED_COPY(szValue, com_token);
            if (stricmp(szKey, "gamedll")) {
                ParseGenericGameInfo(szKey, szValue, &eng_gmodinfo);
                continue;
            }
            snprintf(szPath, sizeof(szPath), "%s\\%s\\%s", szBaseDir, szGameDir, szValue);
            if (strstr(szPath, ".dll")) LoadThisDll();
        }
        com_ignorecolons = FALSE;
        free(buffer);
        V_IFileSystem_Close(g_pFullFileSystem, file);
    } else {                                     /* no list: every DLL of valve\dlls */
        const char *name;
        snprintf(szPath, sizeof(szPath), "%s\\*.dll", "valve\\dlls");
        if (g_hfind != -1) Sys_Error("Sys_FindFirst without close");
        for (name = V_IFileSystem_FindFirst(g_pFullFileSystem, szPath, &g_hfind); name; name = V_IFileSystem_FindNext(g_pFullFileSystem, g_hfind))
            LoadThisDll();
        g_hfind = -1;                            /* sic: FindClose is never called */
    }
    memset(&gNewDLLFunctions, 0, sizeof(gNewDLLFunctions));
    gEntityInterface = gFunctionTable;           /* GetEntityAPI, inlined */
}

/* 0ACD30: ReleaseEntityDlls */
void ReleaseEntityDlls(void)
{
    extensiondll_t *dll, *end = &g_rgextdll[g_iextdllMac];
    if (!svs_dll_initialized) return;
    FreeAllEntPrivateData();
    if (gNewDLLFunctions.pfnGameShutdown) gNewDLLFunctions.pfnGameShutdown();
    for (dll = g_rgextdll; dll < end; dll++) {
        dll->lDLLHandle = NULL;
        if (dll->functionTable) free(dll->functionTable);
        dll->functionTable = NULL;
    }
    svs_dll_initialized = FALSE;
}

/* 0ACDD0: eng_AlertMessage (engine function of the game DLL) */
void eng_AlertMessage(int atype, const char *szFmt, ...)
{
    enum { at_notice, at_console, at_aiconsole, at_warning, at_error, at_logged };
    __builtin_va_list args;
    __builtin_va_start(args, szFmt);
    if (atype == at_logged && svs_maxclients > 1) {
        vsnprintf(szAlertMessage, sizeof(szAlertMessage), szFmt, args);
        Log_Printf("%s", szAlertMessage);
    } else if (developer.value != 0) {
        unsigned length;
        switch (atype) {
        case at_notice: strcpy_(szAlertMessage, "NOTE:  "); break;
        case at_aiconsole:
            if (developer.value < 2) return;
            /* fall through */
        case at_console: szAlertMessage[0] = 0; break;
        case at_warning: strcpy_(szAlertMessage, "WARNING:  "); break;
        case at_error: strcpy_(szAlertMessage, "ERROR:  "); break;
        }                                        /* sic: at_logged without players appends to the last message */
        length = strlen_(szAlertMessage);
        vsnprintf(szAlertMessage + length, sizeof(szAlertMessage) - length, szFmt, args);
        Con_Printf("%s", szAlertMessage);
    }
    __builtin_va_end(args);
}

/* 0ACDB0: EngineFprintf (engine function of the game DLL) */
void EngineFprintf(void *pfile, const char *szFmt, ...)
{
    eng_AlertMessage(1, "EngineFprintf:  Obsolete API\n");
}

/* 0AD0E0: Sys_GetSurfaceCacheSize (the launcher's D_SurfaceCacheForRes) */
int Sys_GetSurfaceCacheSize(int width, int height)
{
    int size, pix, i = COM_CheckParm("-surfcachesize");
    if (i) return atoi(com_argv[i + 1]) * 1024;
    size = 3 * 1024 * 1024;
    pix = width * height * 2;
    if (pix > 64000) size += (pix - 64000) * 3;
    return size;
}

/* 0AD130: Legacy_Sys_Printf (the launcher's Launcher_ConsolePrintf: to the console of the dedicated server) */
void Legacy_Sys_Printf(const char *fmt, ...)
{
    __builtin_va_list args;
    char text[1024];
    __builtin_va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    __builtin_va_end(args);
    if (dedicated_) dedicated_->vtbl->Sys_Printf(dedicated_, text);
}

/* 0AD420: Sys_FSWarning (the file system's warning hook: shows that Steam is fetching files) */
void Sys_FSWarning(const char *fmt, ...)
{
    if (!COM_CheckParm("-steam")) return;
    g_nMissingFiles++;
    if (g_bIsDedicatedServer) {
        if (g_bDedicatedRunning) {
            g_bDedicatedLoadingLine = TRUE;
            Con_SafePrintf(".");
        }
    } else {
        char text[512] = "Updating game resources";
        int dots = g_nMissingFiles % 5 + 1, length = strlen_(text);
        for (; dots > 0; dots--) {
            text[length++] = '.';
            text[length] = 0;
        }
        if (g_37A5B8 < 0) g_37A5B8 = 0;
        sprintf(g_progressText, "PROGRESS BAR: changed status text to %s\n", text);
    }
}

/* 0AD7B0: Sys_ShutdownGame */
void Sys_ShutdownGame(void)
{
    if (!g_bIsDedicatedServer && g_bShutdownHook && g_pfnShutdownHook) g_pfnShutdownHook();
    CInitTracker_Shutdown(&g_InitTracker, "Sys_ShutdownAuthentication()", 0);
    CInitTracker_Shutdown(&g_InitTracker, "Host_Shutdown()", 0);
    Host_Shutdown();
    if (g_bIsDedicatedServer) NET_Config(FALSE);
    CInitTracker_Shutdown(&g_InitTracker, "Sys_ShutdownLauncherInterface()", 0);
    CInitTracker_Shutdown(&g_InitTracker, "Sys_ShutdownMemory()", 0);
    host_parms.membase = NULL;
    host_parms.memsize = 0;
    CInitTracker_Shutdown(&g_InitTracker, "Sys_Shutdown()", 0);
    startimeoffset = 0;
    curtime = 0;
    g_bCSInitialized = FALSE;
}
