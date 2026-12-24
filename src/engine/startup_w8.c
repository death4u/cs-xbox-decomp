/* startup_w8.c - the game's main (0BF470) and the Xbox start-up around it (agent w8) */
#include "startup_w8.h"

/* 0C9F50: Q_stristr (case-insensitive strstr; eax = s, ebx = sub) */
char *Q_stristr(const char *s, const char *sub)
{
    int first = tolower(*sub);
    w8_size_t len = 0;
    while (sub[len]) len++;
    for (; s; s++) {
        while (*s) {
            if (tolower(*s) == first) break;
            s++;
        }
        if (!*s) return 0;
        if (!strnicmp(s, sub, len)) return (char *)s;
    }
    return 0;
}

/* 0BF010: GetLaunchData (the dashboard's launch data block, when the game was started with one) */
void *GetLaunchData(void)
{
    if (g_dwLaunchInfoResult == 0 && g_dwLaunchDataType == 0) return g_LaunchData;
    return 0;
}

/* 0B1290: InitVec_Grow (CUtlVector::GrowVector; esi = v, edi = num) */
void InitVec_Grow(w8_initvec_t *v, int num)
{
    while (num + v->size - 1 >= v->alloc) {
        if (v->grow) v->alloc += v->grow;
        else v->alloc += v->alloc ? v->alloc : 1;
        if (v->mem) v->mem = realloc(v->mem, v->alloc * 4);
        else v->mem = malloc(v->alloc * 4);
    }
    v->size += num;
}

/* 0B10A0: CInitTracker_Init (stdcall) */
void CInitTracker_Init(CInitTracker *t, const char *init, const char *shutdown, int listnum)
{
    initfunc_t *f = malloc(sizeof(initfunc_t));
    w8_initvec_t *v;
    f->initname = init;
    f->shutdownname = shutdown;
    f->inittime = g_w8_zero_d;
    f->shutdowntime = g_w8_zero_d;
    v = &t->funcs[listnum];
    f->sequence = t->numfuncs[listnum];
    f->referencecount = 1;
    *(byte *)&f->warningprinted = 0;
    InitVec_Grow(v, 1);
    if (v->size - 1 > 0) memmove(v->mem + 1, v->mem, (v->size - 1) * 4);
    if (v->mem) v->mem[0] = f;
    t->numfuncs[listnum]++;
}

/* 0B1130: CInitTracker_Shutdown (stdcall; ebx = listnum) */
void CInitTracker_Shutdown(CInitTracker *t, const char *shutdown, int listnum)
{
    int n = t->numfuncs[listnum], i;
    initfunc_t *f = 0;
    if (!n) {
        Con_SafePrintf("Mismatched shutdown function %s\n", shutdown);
        return;
    }
    for (i = 0; i < n; i++) {
        f = t->funcs[listnum].mem[i];
        if (f->referencecount) break;
    }
    if (f->referencecount && stricmp(f->shutdownname, shutdown) && !*(byte *)&f->warningprinted)
        *(byte *)&f->warningprinted = 1;
    for (i = 0; i < t->numfuncs[listnum]; i++) {
        f = t->funcs[listnum].mem[i];
        if (!stricmp(f->shutdownname, shutdown)) {
            f->referencecount--;
            return;
        }
    }
    Con_SafePrintf("Shutdown function %s not in list!!!\n", shutdown);
}

/* 046730: FileSystem_Create (the CFileSystem object behind g_pFileSystem) */
qboolean FileSystem_Create(void)
{
    void *p = malloc(0x60);
    if (p) {
        p = CFileSystem_Construct(p);
        *(const void **)p = &g_CFileSystem_vtbl;
    }
    g_pFileSystem = p;
    g_pFileSystemXbox = (w8_IFileCache *)&g_FileSystemXbox;
    return g_pFileSystem != 0;
}

/* 03F160: COM_CheckParm (edi = parm) */
int COM_CheckParm(const char *parm)
{
    int i;
    for (i = 1; i < com_argc; i++) {
        const char *a = com_argv[i], *p = parm;
        if (!a || *p != *a) continue;
        for (;;) {
            if (!*p) return i;
            p++; a++;
            if (*p != *a) break;
        }
    }
    return 0;
}

/* 03EED0: COM_FileBase (edi = in, ebx = out): the file name without directory and extension */
void COM_FileBase(const char *in, char *out)
{
    const char *s = strrchr(in, '/'), *b = strrchr(in, '\\');
    char *d = out, *dot;
    if (s < b) s = b;
    if (s) in = s + 1;
    while ((*d++ = *in++)) ;
    dot = strrchr(out, '.');
    if (dot) *dot = 0;
}

/* 03F970: COM_ParmValueByName (edi = parm, esi = default, ebx = out): the argument after parm unless it is an
 * option, else the default; a trailing slash is removed */
void COM_ParmValueByName(const char *parm, const char *def, char *out)
{
    int i = COM_CheckParm(parm);
    int n;
    if (i && i < com_argc - 1 && com_argv[i + 1][0] != '-' && com_argv[i + 1][0] != '+') {
        const char *a = com_argv[i + 1]; char *d = out;
        while ((*d++ = *a++)) ;
    } else if (!def) {
        *out = 0;
    } else {
        char *d = out;
        while ((*d++ = *def++)) ;
    }
    n = 0; while (out[n]) n++;
    if (n > 0 && (out[n - 1] == '\\' || out[n - 1] == '/')) out[n - 1] = 0;
}

/* 046770: FileSystem_SetGameDirectory (edi = basedir, esi = game): the Xbox search paths */
int FileSystem_SetGameDirectory(const char *basedir, const char *game)
{
    char path[512];
    g_pFileSystem->vtbl->RemoveAllSearchPaths(g_pFileSystem);
    g_pFileSystem->vtbl->AddSearchPath(g_pFileSystem, "t:/", "XBX_WRITE");
    g_pFileSystem->vtbl->AddSearchPath(g_pFileSystem, "z:/", "HDCACHE");
    g_pFileSystem->vtbl->AddSearchPath(g_pFileSystem, "d:/media", "MEDIADIR");
    g_pFileSystem->vtbl->AddSearchPath(g_pFileSystem, "d:/shared", "SHARED");
    if (game && stricmp(game, basedir)) {
        sprintf(path, "%s/%s", g_szBaseDir, game);
        g_pFileSystem->vtbl->AddSearchPath(g_pFileSystem, path, "GAME");
    }
    sprintf(path, "%s/%s", g_szBaseDir, basedir);
    g_pFileSystem->vtbl->AddSearchPath(g_pFileSystem, path, "GAME");
    return 1;
}

/* 03FA00: FileSystem_Init (-basedir, -game; the search paths) */
void FileSystem_Init(void)
{
    char basedir[512];
    com_clientfallback[0] = 0;
    com_gamedir[0] = 0;
    COM_ParmValueByName("-basedir", "valve", basedir);
    COM_ParmValueByName("-game", basedir, com_gamedir);
    FileSystem_SetGameDirectory(basedir, "cstrike");
}

/* 0BF290: Xbe_GetFileTime (the time stamp of the running .xbe) */
void Xbe_GetFileTime(void)
{
    const char *name;
    HANDLE h;
    unsigned int ft[2];
    if (g_bRunningFromDVD) name = "d:\\default.xbe";
    else name = GetFileAttributesA("d:\\-xbox_cs-f.xbe") == (DWORD)-1 ? "d:\\default.xbe" : "d:\\-xbox_cs-f.xbe";
    h = CreateFile(name, GENERIC_READ, 0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0);
    GetFileTime(h, 0, 0, ft);
    g_XbeFileTime[0] = ft[0];
    g_XbeFileTime[1] = ft[1];
    CloseHandle(h);
}

/* 0BF340: StartupCvars_Register (cvars that the launch command line can set: "name value") */
void StartupCvars_Register(void)
{
    char *p;
    Cvar_RegisterVariable(&teampreference);
    if ((p = strstr(g_pszLaunchCmd, "teampreference"))) teampreference.value = (float)atoi(p + 14);
    Cvar_RegisterVariable(&mp_dedicated_server);
    if ((p = strstr(g_pszLaunchCmd, "mp_dedicated_server"))) mp_dedicated_server.value = (float)atoi(p + 19);
    Cvar_RegisterVariable(&mp_player_voting);
    if ((p = strstr(g_pszLaunchCmd, "mp_player_voting"))) mp_player_voting.value = (float)atoi(p + 16);
    Cvar_RegisterVariable(&bot_quota);
    if ((p = strstr(g_pszLaunchCmd, "bot_quota"))) bot_quota.value = (float)atoi(p + 9);
    Cvar_RegisterVariable(&bot_quota_match);
    if ((p = strstr(g_pszLaunchCmd, "bot_quota_match"))) bot_quota_match.value = (float)atoi(p + 15);
}

/* 0BEF10: ReadReleaseMapFile (the first line of T:\releasemap.txt or Z:\releasemap.txt, malloc'd) */
char *ReadReleaseMapFile(void)
{
    char buf[4096];
    w8_FILE *f = fopen("T:\\releasemap.txt", "rb");
    w8_size_t n;
    char *p, *r;
    if (!f && !(f = fopen("Z:\\releasemap.txt", "rb"))) return 0;
    n = fread(buf, 1, 0xFFF, f);
    fclose(f);
    buf[n] = 0;
    p = strchr(buf, '\n');
    if (p) {
        *p = 0;
        if (p[-1] == '\r') p[-1] = 0;
    }
    n = 0; while (buf[n]) n++;
    if (!n) return 0;
    r = malloc(n + 1);
    if (!r) return 0;
    memmove(r, buf, n + 1);
    return r;
}

/* 0BF470: CS_main (the game's main, called as main(0, 0, 0) by the C runtime start-up) */
int CS_main(int argc, char **argv, char **envp)
{
    char cmdline[4096];
    const char *cmd;
    int *ld, dev = 1;
    unsigned long long tsc;
    Xbox_Startup108340();
    g_pfn552CEC = (void *)FUN_000bf330;
    g_552CF0 = 0;
    Xbox_Startup110280("D:\\FrontEnd.sxwad");   /* the language's archive of the front end's files */
    CInitTracker_Init(&g_InitTracker, "FileSystem_Init(basedir)", "FileSystem_Shutdown()", 0);
    { const char *s = "d:"; char *d = g_szBaseDir; while ((*d++ = *s++)) ; }
    host_parms.basedir = g_szBaseDir;
    if (FileSystem_Create()) FileSystem_Init();
    if (XGetDiskSectorSize("D:\\") == 0x800) g_bRunningFromDVD = 1;
    GetSystemTimeAsFileTime(g_SystemTime);
    Xbe_GetFileTime();
#ifdef DECOMP_TEST
    __asm__ volatile("rdtsc" : "=A"(tsc));
#else
    {   /* the Vita has no TSC: the RTC's microseconds seed the C runtime's rand() as the Xbox's cycle counter did, so
         * rand() differs from start to start (p3, docs/xapi_audit.md; with 0 every start drew the same numbers) */
        extern int sceRtcGetCurrentTick(unsigned long long *tick);
        unsigned long long t = 0;
        sceRtcGetCurrentTick(&t);
        tsc = t;
    }
#endif
    g_StartTSC[0] = (unsigned int)tsc;
    g_StartTSC[1] = (unsigned int)(tsc >> 32);
    srand(g_StartTSC[0]);
    Lang_Init();
    Lang_SetGame("cstrike");
    memset(g_LaunchData, 0, sizeof(int) * 0x300);
    g_dwLaunchDataType = 0;
    g_dwLaunchInfoResult = XGetLaunchInfo(&g_dwLaunchDataType, g_LaunchData);
    cmd = ReadReleaseMapFile();
    if (!cmd) cmd = " ";
    g_pszLaunchCmd = cmd;
    if (g_dwLaunchInfoResult == 0x490) goto check_test;
    if (g_dwLaunchInfoResult != 0) goto parse;
    switch (g_dwLaunchDataType) {
    case 0:
        ld = GetLaunchData();
        if (!ld) goto parse;
        if (ld[0] == 0x646C3031) {   /* "10ld": a launch block from the game's own front end */
            g_bLaunchedFromDash = 1;
            memmove(g_LaunchData, ld + 0x81, 0x9FC);
        }
        if (ld[0x81]) {
            g_LaunchSetting0 = ((byte *)ld)[0x33E];
            g_LaunchSetting1 = ((byte *)ld)[0x33F];
        }
        if (ld[0] == 1) { g_371608 = 0; goto no_cmd; }
        if (ld[0] >= 2 && ld[0] <= 5) goto parse;
        g_dwLaunchInfoResult = 0x490;
        goto check_test;
    case 2: goto no_cmd;
    case 3: goto check_test;
    default: goto parse;
    }
check_test:
    if (strstr(cmd, "+test")) goto parse;
no_cmd:
    cmd = " ";
parse:
    if (strstr(cmd, "+test")) g_bTestMode = 1;
    if (cmd) {
        if (Q_stristr(cmd, "+sxwadlog")) g_bSxwadLog = 1;
        if (Q_stristr(cmd, "+autoexportresources")) g_bAutoExportResources = 1;
        if (strstr(cmd, "+map") || strstr(cmd, "+connect")) {
            sprintf(cmdline, "-dev -console +set developer 1 -game cstrike -maxplayers 17 +maxplayers 17 +hideradar +hostname XBOX %s", cmd);
            goto started;
        }
    }
    sprintf(cmdline, "-dev -console +set developer 1 -game launcher -maxplayers 17 +maxplayers 17 +hideradar +hostname XBOX %s", cmd);
    g_bLauncherUI = dev;
started:
    StartupCvars_Register();
    LinkEntityTable_Init();
    if (DirectSoundCreate(0, &g_pDirectSound, 0) >= 0) SoundMgr_Init(g_SoundManager);
    Input_Init(g_InputState);
    g_pfn552CFC = (void *)Con_DPrintf;
    g_552D00 = 0;
    if (g_dwLaunchInfoResult == 0 && g_dwLaunchDataType == 0) {
        g_3852F8 = g_LaunchData[2];
        g_552309 = (byte)dev;
    }
    Profile_LoadCurrent();
    Profile_LoadData(g_ProfileState);
    if (g_bLauncherUI) XboxUI_InitLauncher();
    else {
        SoundMgr_105550(g_SoundManager);
        g_552344 = 1;
        XboxUI_InitGame();
    }
    return RunEngine("d:", 0, cmdline, cmd);
}
