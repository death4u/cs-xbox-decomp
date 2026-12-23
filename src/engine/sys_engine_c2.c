/* sys_engine_c2.c: the engine object of the launcher and the interfaces of hw.dll (sys_engine.cpp, sys_dll2.cpp; decompiled from
 * default.xbe).  On the Xbox everything is one image; the dedicated server and the GameUI interface have no user left. */
#include "sys_dll_c2.h"
GLOBAL(void *, vtbl_IBaseInterface[]);           /* 339828 */
GLOBAL(void *, vtbl_IGameUIFuncs[]);             /* 33980C */
GLOBAL(void *, vtbl_CDedicatedServerAPI[]);      /* 33982C */
GLOBAL(void *, vtbl_IDedicatedServerAPI[]);      /* 339844 */
GLOBAL(void *, vtbl_IEngineAPI[]);               /* 33985C */
GLOBAL(void *, vtbl_CGameUIFuncs[]);             /* 339864 */
GLOBAL(void *, vtbl_CEngineAPI[]);               /* 339880 */
GLOBAL(void *, vtbl_IEngine[]);                  /* 339DD8 */
GLOBAL(void *, vtbl_CEngine[]);                  /* 339E20 */
GLOBAL(int, g_GameUIFuncs);                      /* 5531A0: the three objects (nothing but their vtable) */
GLOBAL(int, g_EngineAPI);                        /* 5531A4 */
GLOBAL(int, g_DedicatedServerAPI);               /* 5531A8 */
GLOBAL(void *, dedicated_);                      /* 551FD4 */
GLOBAL(int, g_55194C);
GLOBAL(int, giSubState);                         /* 5EF188 */
GLOBAL(int, g_bShutdownHook);                    /* 55184C: the client DLL is loaded */
typedef struct { int down[2]; int state; } kbutton_t_eng;
typedef void (*pfnMouseEvent_t)(int mstate);
typedef kbutton_t_eng *(*pfnKB_Find_t)(const char *name);
GLOBAL(pfnMouseEvent_t, cl_funcs_pfnMouseEvent); /* 7D6CCC */
GLOBAL(pfnKB_Find_t, cl_funcs_pfnKB_Find);       /* 7D6CE4 */
typedef void *(*CreateInterfaceFn)(const char *name, int *returnCode);
typedef struct { void **vtbl; } IBaseInterface;

/* 0ACF80: IBaseInterface_ScalarDeletingDestructor */
IBaseInterface *IBaseInterface_ScalarDeletingDestructor(IBaseInterface *self, int flags)
{
    self->vtbl = vtbl_IBaseInterface;
    if (flags & 1) free(self);
    return self;
}

/* 0AE450: IBaseInterface_Destruct (shared by the interface classes) */
IBaseInterface *IBaseInterface_Destruct(IBaseInterface *self)
{
    self->vtbl = vtbl_IBaseInterface;
    return self;
}

/* 0AE5A0: CEngineAPI_ScalarDeletingDestructor (shared by all interface classes) */
IBaseInterface *CEngineAPI_ScalarDeletingDestructor(IBaseInterface *self, int flags)
{
    IBaseInterface_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* ---- IEngineAPI: starts the engine */
/* 0ADF00: IEngineAPI_Construct */
IBaseInterface *IEngineAPI_Construct(IBaseInterface *self)
{
    self->vtbl = vtbl_IEngineAPI;
    return self;
}

/* 0ADEF0: CEngineAPI_Construct */
IBaseInterface *CEngineAPI_Construct(IBaseInterface *self)
{
    IEngineAPI_Construct(self);
    self->vtbl = vtbl_CEngineAPI;
    return self;
}

/* 0ADF10: CreateCEngineAPI (the interface factory's instance) */
void *CreateCEngineAPI(void) { return &g_EngineAPI; }

/* 0ADED0: CEngineAPI_Run */
int CEngineAPI_Run(void *self, void *instance, const char *basedir, const char *cmdline, const char *postRestartCmdLineArgs, void *launcherFactory)
{
    return RunEngine(basedir, instance, cmdline, postRestartCmdLineArgs);
}

/* ---- IDedicatedServerAPI */
/* strcat to a string in the C heap, inlined twice by the original */
static inline char *AppendToHints(char *hints, const char *text)
{
    unsigned length = strlen_(hints);
    hints = realloc(hints, length + strlen_(text) + 2);
    if (hints) strcpy_(hints + length, text);
    return hints;
}

/* 0ADF20: BuildMapCycleListHints (the resource lists of the maps in mapcycle.txt, for Steam) */
int BuildMapCycleListHints(char **hints)
{
    char szMod[260], szCycle[264], szMap[264], szLine[264];
    void *file;
    int size;
    COM_FileBase(com_gamedir, szMod);
    sprintf(szCycle, "%s\\mapcycle.txt", szMod);
    file = V_IFileSystem_Open(g_pFullFileSystem, szCycle, "rb", NULL);
    if (!file) {
        Con_Printf("Unable to open %s", szCycle);
        return FALSE;
    }
    sprintf(szMap, "%s\\%s\\%s%s\r\n", "reslists", szMod, "multiplayer_preloads", ".lst");
    *hints = malloc(strlen_(szMap) + 1);
    if (!*hints) {
        Con_Printf("Unable to allocate memory for map cycle hints list");
        return FALSE;
    }
    strcpy_(*hints, szMap);
    size = V_IFileSystem_Size(g_pFullFileSystem, file);
    if (size) {
        char *data = malloc(size);
        if (data) {
            if (V_IFileSystem_Read(g_pFullFileSystem, data, size, file) == 1) {   /* sic: only for a file of one byte */
                data = eng_COM_Parse(data);
                while (com_token[0]) {
                    strncpy(szMap, com_token, 261);
                    szMap[261] = 0;
                    if (COM_TokenWaiting(data)) data = eng_COM_Parse(data);
                    snprintf(szLine, 262, "%s\\%s\\%s%s\r\n", "reslists", szMod, szMap, ".lst");
                    *hints = AppendToHints(*hints, szLine);
                    if (!*hints) {
                        Con_Printf("Unable to reallocate memory for map cycle hints list");
                        return FALSE;
                    }
                    data = eng_COM_Parse(data);
                }
            }
            free(data);                          /* sic: not the start of the block after COM_Parse */
        }
    }
    V_IFileSystem_Close(g_pFullFileSystem, file);
    sprintf(szMap, "%s\\%s\\mp_maps.txt\r\n", "reslists", szMod);
    *hints = AppendToHints(*hints, szMap);
    return TRUE;
}

/* 0AE290: CDedicatedServerAPI_Init */
byte CDedicatedServerAPI_Init(CDedicatedServerAPI *self, const char *basedir, const char *cmdline, CreateInterfaceFn launcherFactory)
{
    dedicated_ = launcherFactory("VENGINE_DEDICATEDEXPORTS_API_VERSION001", NULL);
    if (!dedicated_) return FALSE;
    strcpy_(self->m_OrigCmd, cmdline);
    CInitTracker_Init(&g_InitTracker, "Sys_InitArgv( m_OrigCmd )", "Sys_ShutdownArgv()", 0);
    Sys_InitArgv(self->m_OrigCmd);
    V_CEngine_SetQuitting(eng, 0);
    if (!V_CGame_Init(pgame, NULL)) return FALSE;
    if (!V_CEngine_Load(eng, TRUE, basedir, cmdline)) return FALSE;
    if (COM_CheckParm("-steam")) {
        char *hints = NULL;                      /* uninitialized in the original: free() of garbage without a mapcycle.txt */
        if (BuildMapCycleListHints(&hints)) V_IFileSystem_HintResourceNeed(g_pFullFileSystem, hints, TRUE);
        if (hints) free(hints);
    }
    return TRUE;
}

/* 0AE370: CDedicatedServerAPI_Shutdown */
int CDedicatedServerAPI_Shutdown(CDedicatedServerAPI *self)
{
    V_CEngine_Unload(eng);
    V_CGame_Shutdown(pgame);
    CInitTracker_Shutdown(&g_InitTracker, "FileSystem_Shutdown()", 0);
    V_IFileSystem_RemoveAllSearchPaths(g_pFullFileSystem);
    if (g_55194C) g_55194C = 0;
    CInitTracker_Shutdown(&g_InitTracker, "Sys_ShutdownArgv()", 0);
    return giActive;
}

/* 0AE3D0: CDedicatedServerAPI_RunFrame */
byte CDedicatedServerAPI_RunFrame(CDedicatedServerAPI *self)
{
    if (V_CEngine_GetQuitting(eng)) return FALSE;
    V_CEngine_Frame(eng);
    return TRUE;
}

/* 0AE3F0: CDedicatedServerAPI_AddConsoleText */
void CDedicatedServerAPI_AddConsoleText(CDedicatedServerAPI *self, const char *text) { Cbuf_AddText(text); }

/* 0AE400: CDedicatedServerAPI_UpdateStatus */
void CDedicatedServerAPI_UpdateStatus(CDedicatedServerAPI *self, float *fps, int *nActive, int *nMaxPlayers, char *pszMap)
{
    Host_UpdateStatus(fps, nActive, NULL, nMaxPlayers, pszMap);
}

/* 0AE440: IDedicatedServerAPI_Construct */
IBaseInterface *IDedicatedServerAPI_Construct(IBaseInterface *self)
{
    self->vtbl = vtbl_IDedicatedServerAPI;
    return self;
}

/* 0AE430: CDedicatedServerAPI_Construct */
IBaseInterface *CDedicatedServerAPI_Construct(IBaseInterface *self)
{
    IDedicatedServerAPI_Construct(self);
    self->vtbl = vtbl_CDedicatedServerAPI;
    return self;
}

/* 0AE460: CreateCDedicatedServerAPI */
void *CreateCDedicatedServerAPI(void) { return &g_DedicatedServerAPI; }

/* ---- IGameUIFuncs: what GameUI asks the engine */
/* 0AE470: CGameUIFuncs_IsKeyDown */
byte CGameUIFuncs_IsKeyDown(void *self, const char *keyname, byte *isdown)
{
    kbutton_t_eng *key = cl_funcs_pfnKB_Find ? cl_funcs_pfnKB_Find(keyname) : NULL;
    if (!key) return FALSE;
    *isdown = key->state & 1;
    return TRUE;
}

/* 0AE4A0: CGameUIFuncs_Key_NameForKey */
const char *CGameUIFuncs_Key_NameForKey(void *self, int keynum) { return Key_KeynumToString(keynum); }

/* 0AE4B0: CGameUIFuncs_Key_BindingForKey */
const char *CGameUIFuncs_Key_BindingForKey(void *self, int keynum)
{
    return keynum >= 0 && keynum <= 255 ? keybindings[keynum] : NULL;
}

/* 0AE4D0: CGameUIFuncs_GetVideoModes */
void CGameUIFuncs_GetVideoModes(void *self, vmode_t **liststart, int *count)
{
    *count = V_CVideoMode_GetModeCount(videomode);
    *liststart = V_CVideoMode_GetMode(videomode, 0);
}

/* 0AE500: CGameUIFuncs_GetCurrentVideoMode */
void CGameUIFuncs_GetCurrentVideoMode(void *self, int *wide, int *tall, int *bpp)
{
    vmode_t *mode = V_CVideoMode_GetCurrentMode(videomode);
    if (!mode) return;
    if (wide) *wide = mode->width;
    if (tall) *tall = mode->height;
    if (bpp) *bpp = mode->bpp;
}

/* 0AE540: CGameUIFuncs_GetCurrentRenderer */
void CGameUIFuncs_GetCurrentRenderer(void *self, char *name, int namelen, int *windowed)
{
    strncpy(name, V_CVideoMode_GetName(videomode), namelen);
    if (windowed) *windowed = V_CVideoMode_IsWindowedMode(videomode) != 0;
}

/* 0AE590: IGameUIFuncs_Construct */
IBaseInterface *IGameUIFuncs_Construct(IBaseInterface *self)
{
    self->vtbl = vtbl_IGameUIFuncs;
    return self;
}

/* 0AE580: CGameUIFuncs_Construct */
IBaseInterface *CGameUIFuncs_Construct(IBaseInterface *self)
{
    IGameUIFuncs_Construct(self);
    self->vtbl = vtbl_CGameUIFuncs;
    return self;
}

/* 0AE5D0: CreateCGameUIFuncs */
void *CreateCGameUIFuncs(void) { return &g_GameUIFuncs; }

/* ---- CEngine */
/* 0AEC80: IEngine_ScalarDeletingDestructor */
CEngine *IEngine_ScalarDeletingDestructor(CEngine *self, int flags)
{
    self->vtbl = vtbl_IEngine;
    if (flags & 1) free(self);
    return self;
}

/* 0AECA0: CEngine_Construct */
CEngine *CEngine_Construct(CEngine *self)
{
    self->vtbl = vtbl_CEngine;
    self->m_fFrameTime = 0;
    self->m_fOldTime = 0;
    self->m_nSubState = 0;
    self->m_nDLLState = 0;
    self->m_bTrapMode = FALSE;
    self->m_bDoneTrapping = FALSE;
    self->m_nTrapKey = 0;
    self->m_nTrapButtons = 0;
    self->m_nQuitting = 0;
    return self;
}

/* 0AED00: CEngine_Destruct */
void *CEngine_Destruct(CEngine *self)
{
    self->vtbl = vtbl_IEngine;
    return self;
}

/* 0AECD0: CEngine_ScalarDeletingDestructor */
CEngine *CEngine_ScalarDeletingDestructor(CEngine *self, int flags)
{
    CEngine_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 0AED10: CEngine_Unload */
void CEngine_Unload(CEngine *self)
{
    Sys_ShutdownGame();
    self->m_nDLLState = 0;
}

/* 0AEE80: CEngine_SetSubState */
void CEngine_SetSubState(CEngine *self, int iSubState)
{
    if (iSubState == 1) return;                  /* ENG_NORMAL */
    giSubState = iSubState & 2 ? 1 : iSubState;
}

/* 0AEEA0: CEngine_SetState */
void CEngine_SetState(CEngine *self, int iState)
{
    self->m_nDLLState = iState;
    giActive = iState;
}

/* 0AEEB0: CEngine_GetState */
int CEngine_GetState(CEngine *self) { return self->m_nDLLState; }

/* 0AEEC0: CEngine_GetFrameTime */
double CEngine_GetFrameTime(CEngine *self) { return self->m_fFrameTime; }

/* 0AEED0: CEngine_GetCurTime */
double CEngine_GetCurTime(CEngine *self) { return self->m_fCurTime; }

/* 0AEEE0: CEngine_TrapKey_Event */
void CEngine_TrapKey_Event(CEngine *self, int key, byte down)
{
    if (self->m_bTrapMode && down) {
        self->m_bTrapMode = FALSE;
        self->m_bDoneTrapping = TRUE;
        self->m_nTrapKey = key;
        self->m_nTrapButtons = 0;
        return;
    }
    Key_Event(key, down != 0);
}

/* 0AEF20: CEngine_TrapMouse_Event */
void CEngine_TrapMouse_Event(CEngine *self, int buttons, byte down)
{
    if (self->m_bTrapMode && buttons && !down) {
        self->m_bTrapMode = FALSE;
        self->m_bDoneTrapping = TRUE;
        self->m_nTrapKey = 0;
        self->m_nTrapButtons = buttons;
        return;
    }
    if (g_bShutdownHook && cl_funcs_pfnMouseEvent) cl_funcs_pfnMouseEvent(buttons);
}

/* 0AEF60: CEngine_StartTrapMode */
void CEngine_StartTrapMode(CEngine *self)
{
    if (self->m_bTrapMode) return;
    self->m_bDoneTrapping = FALSE;
    self->m_bTrapMode = TRUE;
}

/* 0AEF70: CEngine_IsTrapping */
byte CEngine_IsTrapping(CEngine *self) { return self->m_bTrapMode; }

/* 0AEF80: CEngine_CheckDoneTrapping */
byte CEngine_CheckDoneTrapping(CEngine *self, int *buttons, int *key)
{
    if (self->m_bTrapMode || !self->m_bDoneTrapping) return FALSE;
    *key = self->m_nTrapKey;
    *buttons = self->m_nTrapButtons;
    self->m_bDoneTrapping = FALSE;
    return TRUE;
}

/* 0AEFB0: CEngine_SetQuitting */
void CEngine_SetQuitting(CEngine *self, int quittype) { self->m_nQuitting = quittype; }

/* 0AEFC0: CEngine_GetQuitting (shared with other classes: returns the member at 4) */
int CEngine_GetQuitting(CEngine *self) { return self->m_nQuitting; }

/* 0AFB40: CEngine_GetSubState (shared with CGame::GetMainWindow and other classes: returns the member at C) */
int CEngine_GetSubState(CEngine *self) { return self->m_nSubState; }
