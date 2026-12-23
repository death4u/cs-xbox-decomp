/* sys_mainwind_c2.c: the game "window": on the Xbox the parameters of the Direct3D device (sys_mainwind.cpp; decompiled from
 * default.xbe).  CGame_Init is in startup_w13.c. */
#include "sys_dll_c2.h"
#include "../platform/xapi/xapi.h"
GLOBAL(void *, vtbl_IGame[]);                    /* 339F8C */
GLOBAL(void *, vtbl_CGame[]);                    /* 339FBC */
GLOBAL(int, g_FrameRate379FA8);                  /* 379FA8 */
GLOBAL(int, g_x37A030);                          /* 37A030, 37A034: display settings, read by the menus and the renderer */
GLOBAL(int, g_x37A034);
DWORD XGetVideoFlags(void);
enum { XC_VIDEO_FLAGS_HDTV_480p = 8, XC_VIDEO_FLAGS_PAL_60Hz = 0x40 };
enum { D3DFMT_LIN_X8R8G8B8 = 6, D3DFMT_D24S8 = 0x2A, D3DSWAPEFFECT_DISCARD = 1, D3DMULTISAMPLE_2X = 0x2012 };
enum { D3DPRESENTFLAG_INTERLACED = 0x20, D3DPRESENTFLAG_PROGRESSIVE = 0x40 };

/* 0AF9D0: IGame_ScalarDeletingDestructor */
CGame *IGame_ScalarDeletingDestructor(CGame *self, int flags)
{
    self->vtbl = vtbl_IGame;
    if (flags & 1) free(self);
    return self;
}

/* 0AF9F0: CGame_CreateGameWindow */
byte CGame_CreateGameWindow(CGame *self)
{
    DWORD flags;
    self->m_pLoadingQuad = NULL;
    memset(&self->m_nBackBufferWidth, 0, 0x44);  /* D3DPRESENT_PARAMETERS */
    self->m_nBackBufferFormat = D3DFMT_LIN_X8R8G8B8;
    self->m_nBackBufferCount = 1;
    self->m_bEnableAutoDepthStencil = TRUE;
    self->m_nAutoDepthStencilFormat = D3DFMT_D24S8;
    self->m_nSwapEffect = D3DSWAPEFFECT_DISCARD;
    self->m_nPresentationInterval = (int)0x80000001 + (g_FrameRate379FA8 != 60);   /* every or every second blank, or at once */
    self->m_nMultiSampleType = D3DMULTISAMPLE_2X;
    g_x37A030 = 2;
    g_x37A034 = 1;
    flags = XGetVideoFlags();
    self->m_nPresentFlags |= flags & XC_VIDEO_FLAGS_HDTV_480p ? D3DPRESENTFLAG_PROGRESSIVE : D3DPRESENTFLAG_INTERLACED;
    if (flags & XC_VIDEO_FLAGS_PAL_60Hz) self->m_nRefreshRate = 60;
    return TRUE;
}

/* 0AFA80: CGame_Construct */
CGame *CGame_Construct(CGame *self)
{
    self->vtbl = vtbl_CGame;
    self->m_x4 = 0;
    self->m_hWindow = NULL;
    self->m_x = self->m_y = 0;
    self->m_width = self->m_height = 0;
    self->m_bActiveApp = TRUE;
    self->m_bMultiplayer = FALSE;
    self->m_x28 = 0;
    self->m_hInstance = NULL;
    self->m_pD3D = NULL;
    self->m_pd3dDevice = NULL;
    return self;
}

/* 0AFAE0: CGame_Destruct */
void *CGame_Destruct(CGame *self)
{
    self->vtbl = vtbl_IGame;
    return self;
}

/* 0AFAB0: CGame_ScalarDeletingDestructor */
CGame *CGame_ScalarDeletingDestructor(CGame *self, int flags)
{
    CGame_Destruct(self);
    if ((flags & 1) && self) free(self);
    return self;
}

/* 0AFB20: CGame_Shutdown */
byte CGame_Shutdown(CGame *self)
{
    CloseHandle((HANDLE)self->m_hEvent);
    self->m_hInstance = NULL;
    return TRUE;
}

/* 0AFB50: CGame_GetMainWindowAddress */
void **CGame_GetMainWindowAddress(CGame *self) { return &self->m_hWindow; }

/* 0AFB60: CGame_SetWindowXY */
void CGame_SetWindowXY(CGame *self, int x, int y)
{
    self->m_x = x;
    self->m_y = y;
}

/* 0AFB80: CGame_SetWindowSize */
void CGame_SetWindowSize(CGame *self, int w, int h)
{
    self->m_width = w;
    self->m_height = h;
    self->m_nBackBufferWidth = w;
    self->m_nBackBufferHeight = h;
}

/* 0AFBA0: CGame_GetWindowRect */
void CGame_GetWindowRect(CGame *self, int *x, int *y, int *w, int *h)
{
    if (x) *x = self->m_x;
    if (y) *y = self->m_y;
    if (w) *w = self->m_width;
    if (h) *h = self->m_height;
}

/* 0AFBE0: CGame_IsActiveApp */
byte CGame_IsActiveApp(CGame *self) { return self->m_bActiveApp; }

/* 0AFBF0: CGame_IsMultiplayer */
byte CGame_IsMultiplayer(CGame *self) { return self->m_bMultiplayer; }
