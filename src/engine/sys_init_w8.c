/* sys_init_w8.c - engine start-up: CEngine::Load, Sys_InitGame and the Sys_* init functions (GoldSrc sys_dll.c,
 * sys_engine.cpp), Key_SetBinding, the zone allocator's Z_Malloc (agent w8) */
#include "startup_w8.h"

/* 0C8690: Mem_DPrintf (ecx = level): a memory debug message when mem_dbglevel >= level */
void Mem_DPrintf(int level, const char *fmt, ...)
{
    char buf[0x800];
    __builtin_va_list ap;
    if (mem_dbglevel < level) return;
    __builtin_va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    __builtin_va_end(ap);
    Con_Printf("%s", buf);
}

/* 0C8E90: Z_Malloc (eax = size): zeroed memory from the C heap, counted */
void *Z_Malloc(int size)
{
    byte *p;
    int i;
    g_nZoneAllocs++;
    Mem_DPrintf(2, "%s(%d): ZONE alloc (%d bytes) - now %d zone allocation(s)\n", size, g_nZoneAllocs);
    p = malloc(size);
    for (i = 0; i < (size >> 2); i++) ((int *)p)[i] = 0;
    for (i = 0; i < (size & 3); i++) p[(size & ~3) + i] = 0;
    return p;
}

/* 065D20: Key_SetBinding (ebx = keynum, eax = binding) */
void Key_SetBinding(int keynum, const char *binding)
{
    char *s;
    int l;
    if (keynum == -1) return;
    if ((s = keybindings[keynum])) {
        const char *a = s, *b = binding;
        while (*a == *b) { if (!*a) return; a++; b++; }
        g_nZoneAllocs--;
        Mem_DPrintf(2, "%s(%d): ZONE free (unknown block size) - now %d zone allocation(s) \n", g_nZoneAllocs);
        free(s);
        keybindings[keynum] = 0;
    }
    l = 0; while (binding[l]) l++;
    s = Z_Malloc(l + 1);
    { char *d = s; const char *b = binding; while (*b) *d++ = *b++; *d = 0; }
    s[l] = 0;
    keybindings[keynum] = s;
}

/* 0AC360: Sys_InitFloatTime (-starttime) */
void Sys_InitFloatTime(void)
{
    int i;
    Sys_FloatTime();
    i = COM_CheckParm("-starttime");
    if (i) curtime = startimeoffset = Q_atof(com_argv[i + 1]);
    else curtime = startimeoffset = g_w8_zero_d;
}

/* 0AD190: Sys_Init (critical section, performance counter frequency) */
void Sys_Init(void)
{
    int64_t freq;
    unsigned int lo, hi;
    if (!g_bCSInitialized) {
        InitializeCriticalSection(&g_CS);
        g_bCSInitialized = 1;
    }
    if (!QueryPerformanceFrequency(&freq)) Sys_Error("No hardware timer available");
    lo = (unsigned int)freq; hi = (unsigned int)(freq >> 32);
    lowshift = 0;
    while (hi || (double)lo > 2000000.0) {
        lowshift++;
        lo = (lo >> 1) | (hi << 31);
        hi >>= 1;
    }
    g_5EF268 = 1;
    pfreq = 1.0 / (double)lo;
    Sys_InitFloatTime();
}

/* 0AD310: Sys_InitMemory (the Xbox build keeps a fixed host_parms.memsize; -heapsize is parsed but unused) */
void Sys_InitMemory(void)
{
    MEMORYSTATUS ms;
    int i;
    ms.dwLength = sizeof ms;
    GlobalMemoryStatus(&ms);
    host_parms.memsize = 0x1800000;
    i = COM_CheckParm("-heapsize");
    if (i && i < com_argc - 1) atoi(com_argv[i + 1]);
    host_parms.memsize = 0x400;
}

/* 0AD380: Sys_InitAuthentication (WON leftovers: only the dedicated server message remains) */
void Sys_InitAuthentication(void)
{
    char commfile[260];
    int i;
    sprintf(commfile, "%s", "woncomm.lst");
    i = COM_CheckParm("-comm");
    if (i && i < com_argc - 1) {
        const char *a = com_argv[i + 1]; char *d = commfile;
        while (*a) *d++ = *a++;
        *d = 0;
    }
    if (g_bIsDedicatedServer) Con_SafePrintf("Auth Server\r\n");
}

/* 0AFC00: Sys_CheckMMX (untested: cpuid and an SEH frame around emms) */
int Sys_CheckMMX(void)
{
#ifdef DECOMP_TEST
    unsigned int a = 1, b, c = 0, d;
    __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "+c"(c), "=d"(d));
    if (!(d & 0x800000)) return 0;
    __asm__ volatile("emms");
#endif
    return 1;
}

/* 0AD540: Sys_InitGame (ecx = bIsDedicated) */
int Sys_InitGame(int bIsDedicated, char *lpOrgCmdLine, void *pwnd)
{
    char mod[260], list[512];
    int i;
    pmainwindow = pwnd;
    g_bIsDedicatedServer = bIsDedicated;
    host_initialized = 0;
    memset(gmodinfo, 0, sizeof gmodinfo);
    CInitTracker_Init(&g_InitTracker, "Sys_Init()", "Sys_Shutdown()", 0);
    Sys_Init();
    g_pFileSystem->vtbl->LogLevelLoadStarted(g_pFileSystem, "Launcher");
    /* SeedRandomNumberGenerator */
    idum = -(int)time(0);
    if (idum > 1000) idum = -idum;
    else if (idum > -1000) idum -= 22261048;
    CInitTracker_Init(&g_InitTracker, "Sys_InitMemory()", "Sys_ShutdownMemory()", 0);
    Sys_InitMemory();
    CInitTracker_Init(&g_InitTracker, "Sys_InitLauncherInterface()", "Sys_ShutdownLauncherInterface()", 0);
    /* Sys_InitLauncherInterface */
    g_bMMX = Sys_CheckMMX();
    g_pfnLauncher5EF674 = (void *)Sys_VID_FlipScreen;
    g_pfnLauncher4E50AC = (void *)Sys_GetSurfaceCacheSize;
    g_pfnLauncher551FB8 = (void *)Legacy_Sys_Printf;
    if (!GL_SetMode(g_bVideoMode, &maindc, &baseRC, "opengl32.dll", lpOrgCmdLine)) return 0;
    CInitTracker_Init(&g_InitTracker, "Host_Init( &host_parms )", "Host_Shutdown()", 0);
    Host_Init(&host_parms);
    if (!host_initialized) return 0;
    COM_FileBase(com_gamedir, mod);
    if (COM_CheckParm("-steam")) {
        g_pFileSystem->vtbl->SetWarningFunc(g_pFileSystem, Sys_FSWarning);
        g_pFileSystem->vtbl->SetPreloading(g_pFileSystem, 1);
        sprintf(list, "reslists\\%s\\internal_preloads.lst", mod);
        g_pFileSystem->vtbl->PreloadList(g_pFileSystem, list, 1);
    }
    CInitTracker_Init(&g_InitTracker, "Sys_InitAuthentication()", "Sys_ShutdownAuthentication()", 0);
    Sys_InitAuthentication();
    i = COM_CheckParm("+fs_preload");
    if (i && i < com_argc - 1) Cvar_DirectSet(&fs_preload, com_argv[i + 1]);
    if (fs_preload.value != 0.0f) {
        sprintf(list, "reslists\\%s\\memcache_preloads.lst", com_gamedir);
        g_pFileSystemXbox->vtbl->LoadList(g_pFileSystemXbox, list);
    }
    return 1;
}

/* 0AED30: CEngine_Load (thiscall; the IEngine of the launcher) */
qboolean CEngine_Load(w8_CEngine *eng, qboolean dedicated, char *basedir, char *cmdline)
{
    byte success = 0;
    eng->vtbl->SetState(eng, 1);
    if (Sys_InitGame((byte)dedicated, cmdline, game->vtbl->GetMainWindowAddress(game))) {
        success = 1;
        Cbuf_AddText("exec config.cfg\n");
        Cbuf_Execute();
        Key_SetBinding(27, "cancelselect");
    }
    return success;
}
