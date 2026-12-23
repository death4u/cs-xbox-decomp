/* loadscreen_c2.c - the progress of loading a map: how far is known from the last time, when the highest step was written to a file
 * (decompiled from default.xbe) */
#include "../ui/ingame_c2.h"
#include "loadscreen_c2.h"
void Sys_Error(const char *format, ...);
int strcmp(const char *a, const char *b);
int atoi(const char *text);
#include "xbox_memory_c2.h"
#include "com_loadfile_c2.h"
GLOBAL(int, loadscreen_off);                    /* 5520B4 */
GLOBAL(int, g_bLauncherUI);                     /* 551854 */
GLOBAL(int, loadscreen_count);                  /* 37A5B8 */
GLOBAL(int, loadscreen_max);                    /* 5520A8: highest step that was reached */
GLOBAL(int, g_iLoadSteps);                      /* 526AE0: steps that this map needs */
GLOBAL(int, g_bLoadStepsKnown);                 /* 5520BC */
GLOBAL(float, g_flLastProgress);                /* 37A5C4 */
GLOBAL(float, g_flLoadBarPosition);             /* 5520B8 */
GLOBAL(float, g_flLastProgressTime);            /* 5520C0, ms */
GLOBAL(int, g_bRebootToDash5522E8);             /* the disc could not be read */
GLOBAL(const char *, g_pszLevelName);           /* 55209C */
GLOBAL(cvar_t, cv_cl_exportprecaches);             /* 37A5C8 */
GLOBAL(byte, g_ExportPrecacheList[]);           /* 553E78 */
GLOBAL(byte, g_GameSession[]);                  /* 554208 */
int GameSession_Frame(void *self);
void DirtyDisc_ShowScreen(void);
void *COM_LoadFile(const char *path, int usehunk, int *length);
void COM_FreeFile(void *buffer);
char *COM_ParseFile(char *data, char *token);
void COM_CreatePath(char *path);
int Q_snprintf(char *buffer, int size, const char *format, ...);
void *ExportPrecacheList_Find(void *self, const char *name);
void LoadScreen_Progress(const char *text, int step, int param);
void LoadScreen_WriteHighPoint(void);
enum { MAX_PATH_XB = 260, DEFAULT_STEPS = 900, LAUNCHER_STEPS = 18 };

/* the number of steps from "<map>.dat", less a tenth; false: there is no such file */
static int LoadScreen_ReadHighPoint(void)
{
    char path[MAX_PATH_XB], token[128];
    char *text, *data;
    int length;
    Q_snprintf(path, sizeof path, "%s.dat", g_pszLevelName);
    text = data = COM_LoadFile(path, LOADFILE_MALLOC, &length);
    if (!text) { g_iLoadSteps = DEFAULT_STEPS; return FALSE; }
    token[0] = 0;
    while (strcmp(token, "HighPoint")) data = COM_ParseFile(data, token);    /* sic: for ever if there is none */
    COM_ParseFile(data, token);
    g_iLoadSteps = atoi(token);
    g_iLoadSteps = g_iLoadSteps - g_iLoadSteps * (xreal)0.1;
    COM_FreeFile(text);
    return TRUE;
}

/* 0C2FE0: LoadScreen_Progress - draws the bar again if it has become longer, not more often than every 35 ms (text and step are not used) */
void LoadScreen_Progress(const char *text, int step, int param)
{
    float fraction = (xreal)loadscreen_count / g_iLoadSteps;
    xreal x;
    if (loadscreen_off || fraction < g_flLastProgress) return;
    if (loadscreen_count < 0) loadscreen_count = 0;
    if (!g_iLoadSteps) fraction = 0.01f;
    if (fraction > 1.0) fraction = 1;
    if (fraction < 0.02) fraction = 0.02f;
    if (!g_bLoadScreenActive) return;
    if ((xreal)GetTickCount() - g_flLastProgressTime < 35) return;
    g_flLastProgressTime = GetTickCount();
    GameSession_Frame(g_GameSession);
    if (g_bRebootToDash5522E8) { DirtyDisc_ShowScreen(); return; }     /* never returns */
    if (!g_bLoadStepsKnown) {
        if (g_pszLevelName) {
            if (g_pszLevelName[0] != 'C') {
                int found = LoadScreen_ReadHighPoint();
                g_bLoadStepsKnown = TRUE;
                if (!found) return;
            }
        } else if (g_bLauncherUI) {
            g_iLoadSteps = LAUNCHER_STEPS;
            g_bLoadStepsKnown = TRUE;
        } else {
            g_iLoadSteps = DEFAULT_STEPS;
        }
    }
    /* the picture of the map has been loaded in the meantime */
    if (g_flLastProgress < 0.3 && fraction >= 0.3 && ExportPrecacheList_Find(g_ExportPrecacheList, "levelloadscreen")) {
        g_bLoadScreenActive = FALSE;
        LoadScreen_Draw();
        g_bLoadScreenActive = TRUE;
    }
    g_flLastProgress = fraction;
    x = (xreal)fraction * 238 + 74;
    if (!(g_flLoadBarPosition > x)) {
        g_flLoadBarPosition = x;
        LoadScreen_DrawBar((int)x, param);
    }
}

/* 0C32E0: LoadScreen_WriteHighPoint - only with the cvar cl_exportprecaches (a tool of the developers) */
void LoadScreen_WriteHighPoint(void)
{
    char path[MAX_PATH_XB], line[MAX_PATH_XB], *p;
    void *file;
    g_bLoadScreenActive = FALSE;
    if (cv_cl_exportprecaches.value == 0) return;
    if (g_pszLevelName) Q_snprintf(path, sizeof path, "%s.dat", g_pszLevelName);       /* sic: else path is not set */
    for (p = path; *p; p++) if (*p == '/') *p = '\\';
    COM_CreatePath(path);
    file = V_IFileSystem_Open(g_pFileSystem, path, "wb", NULL);
    if (!file) return;
    sprintf(line, "HighPoint %d\n", loadscreen_max);
    V_IFileSystem_Write(g_pFileSystem, line, strlen_(line), file);
    V_IFileSystem_Close(g_pFileSystem, file);
}
