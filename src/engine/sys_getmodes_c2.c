/* sys_getmodes_c2.c: the video mode object: 640x480x16 is all there is (sys_getmodes.cpp; decompiled from default.xbe).
 * VideoMode_Create is in startup_w13.c. */
#include "sys_dll_c2.h"
#define MAX_MODES 32
GLOBAL(void *, vtbl_CVideoMode_Common[]);        /* 339EB0 */
GLOBAL(int, vid_width);                          /* 6CE2BC */
GLOBAL(int, vid_height);                         /* 6CE2C0 */
typedef struct { int left, top, right, bottom; } rect_t_eng;
GLOBAL(rect_t_eng, window_rect);                 /* 6CE210 */
GLOBAL(int, window_center_x);                    /* 6CE220 */
GLOBAL(int, window_center_y);                    /* 6CE204 */

/* 0AEFD0: CVideoMode_Common_ScalarDeletingDestructor */
CVideoMode *CVideoMode_Common_ScalarDeletingDestructor(CVideoMode *self, int flags)
{
    self->vtbl = vtbl_CVideoMode_Common;
    if (flags & 1) free(self);
    return self;
}

/* 0AEFF0: CVideoMode_GetInitialized */
byte CVideoMode_GetInitialized(CVideoMode *self) { return self->m_bInitialized; }

/* 0AF000: CVideoMode_SetInitialized */
void CVideoMode_SetInitialized(CVideoMode *self, byte init) { self->m_bInitialized = init; }

/* 0AF010: CVideoMode_IsWindowedMode */
byte CVideoMode_IsWindowedMode(CVideoMode *self) { return self->m_bWindowed; }

/* 0AF020: CVideoMode_AddMode */
vmode_t *CVideoMode_AddMode(CVideoMode *self)
{
    if (self->m_nNumModes >= MAX_MODES) return NULL;
    return &self->m_rgModeList[self->m_nNumModes++];
}

/* 0AF040: CVideoMode_GetMode */
vmode_t *CVideoMode_GetMode(CVideoMode *self, int num)
{
    if (num >= self->m_nNumModes || num < 0) return &self->m_safeMode;
    return &self->m_rgModeList[num];
}

/* 0AF070: CVideoMode_GetModeCount */
int CVideoMode_GetModeCount(CVideoMode *self) { return self->m_nNumModes; }

/* 0AF080: CVideoMode_MaxModesAllowed */
int CVideoMode_MaxModesAllowed(CVideoMode *self) { return MAX_MODES; }

/* 0AF090: CVideoMode_GetCurrentMode */
vmode_t *CVideoMode_GetCurrentMode(CVideoMode *self) { return V_CVideoMode_GetMode(self, self->m_nGameMode); }

/* 0AF0A0: CVideoMode_Common_Init (chooses 640x480 and creates the window and the device) */
byte CVideoMode_Common_Init(CVideoMode *self, void *instance)
{
    int i, iOK = -1;
    vmode_t *mode;
    for (i = 0; i < self->m_nNumModes; i++) {
        if (self->m_rgModeList[i].width != 640) continue;
        iOK = i;
        if (self->m_rgModeList[i].height == 480) break;
    }
    if (i >= self->m_nNumModes) i = iOK == -1 ? 0 : iOK;
    self->m_nGameMode = i;
    if (!V_CGame_CreateGameWindow(pgame)) return FALSE;
    mode = V_CVideoMode_GetCurrentMode(self);
    vid_width = mode->width;
    vid_height = mode->height;
    V_CGame_GetMainWindow(pgame);
    V_CGame_SetWindowXY(pgame, 0, 0);
    V_CGame_SetWindowSize(pgame, mode->width, mode->height);
    V_CVideoMode_UpdateWindowPosition(self);
    V_CGame_GetMainWindow(pgame);
    VID_InitD3D();
    return TRUE;
}

/* 0AF170: CVideoMode_UpdateWindowPosition */
void CVideoMode_UpdateWindowPosition(CVideoMode *self)
{
    int x, y, w, h;
    V_CGame_GetWindowRect(pgame, &x, &y, &w, &h);
    window_rect.left = x;
    window_rect.right = x + w;
    window_rect.top = y;
    window_rect.bottom = y + h;
    window_center_x = x + w / 2;
    window_center_y = y + h / 2;
}

/* 0AF7D0: CVideoMode_D3D_GetName */
const char *CVideoMode_D3D_GetName(CVideoMode *self) { return "d3d"; }

/* 0AF810: CVideoMode_D3D_Destruct */
CVideoMode *CVideoMode_D3D_Destruct(CVideoMode *self)
{
    self->vtbl = vtbl_CVideoMode_Common;
    return self;
}

/* 0AF7E0: CVideoMode_D3D_ScalarDeletingDestructor */
CVideoMode *CVideoMode_D3D_ScalarDeletingDestructor(CVideoMode *self, int flags)
{
    CVideoMode_D3D_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 0AF820: CVideoMode_D3D_Init */
byte CVideoMode_D3D_Init(CVideoMode *self, void *instance)
{
    byte ok = CVideoMode_Common_Init(self, instance) != 0;
    V_CVideoMode_SetInitialized(self, ok);
    return ok;
}

/* 0AF860: CVideoMode_D3D_RestoreVideo */
byte CVideoMode_D3D_RestoreVideo(CVideoMode *self) { return V_CVideoMode_GetInitialized(self); }

/* 0AF870: CVideoMode_Common_Shutdown */
void CVideoMode_Common_Shutdown(CVideoMode *self)
{
    V_CVideoMode_ReleaseFullScreen(self);
    if (!V_CVideoMode_GetInitialized(self)) return;
    V_CVideoMode_SetInitialized(self, FALSE);
    self->m_nGameMode = 0;
    videomode = NULL;
    V_CVideoMode_ScalarDeletingDestructor(self, 1);   /* delete this */
}
