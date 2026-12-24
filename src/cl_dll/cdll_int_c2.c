/* cdll_int_c2.c - the client DLL's exported entry points (hlsdk cl_dll/cdll_int.cpp, in_camera.cpp; decompiled from
 * default.xbe, agent p4).  On the Xbox the client is linked into the image; the engine reaches these through its
 * cldll_func table. */
#include "cl_dll_c2.h"
GLOBAL(int, pm_initialized552C30);                 /* 552C30: the player movement code is set up (shared with the server's PM_Init) */
GLOBAL(void *, pmove);                             /* 552C34: playermove_t * */
GLOBAL(cvar_t *, hud_bitmapfonts);                 /* 548E60 */
GLOBAL(int, g_x552B80);                            /* 552B80 */
GLOBAL(int, g_x552B84);                            /* 552B84 */
GLOBAL(void *, g_pParticleMan);                    /* 552B8C: IParticleMan */
GLOBAL(void *, g_x552B88);                         /* 552B88: cleared with the particle manager */
GLOBAL(kbutton_t, cam_pitchup);                    /* 5432D8 */
void PM_CreateStuckTable(void);                    /* 1A5850 */
void PM_InitTextureTypes(void);                    /* 1A1140 */
char PM_FindTextureType(char *name);               /* 1A1380 */
void PM_Move(void *ppmove, int server);            /* 1A5B20 */
void Game_HookEvents(void);                        /* 1DE3E0 */
void CL_LoadParticleMan(void);                     /* 18B710 */
void InitInput(void);                              /* 190690 */
void ShutdownInput(void);                          /* 190CA0 */
void CHud_Init(CHud *self);                        /* 1A65A0 (eax) */
void CHud_VidInit(CHud *self);                     /* 1A6D70 (ecx) */
int CHud_Redraw(CHud *self, float flTime, int intermission);   /* 1AE680 (edi, stack) */
int CHud_UpdateClientData(CHud *self, void *cdata);            /* 1BAF80 (eax, edi) */
void CL_VGui_Startup(void);                        /* 1BAE90 */
void IN_Commands(byte bActive);                    /* 19DFD0 */
void CHudSpectator_DirectorMessage(void *self, int iSize, void *pbuf);   /* 1A8C70 (edx, eax, ecx) */
#define gHUD_m_Spectator ((void *)((char *)&gHUD + 0x2A0))   /* 562670 */

/* 18B6C0: HUD_PlayerMoveInit (PM_Init) */
void HUD_PlayerMoveInit(void *ppmove)
{
    if (pm_initialized552C30) return;
    pmove = ppmove;
    PM_CreateStuckTable();
    PM_InitTextureTypes();
    pm_initialized552C30 = 1;
}

/* 18B6F0: HUD_PlayerMoveTexture */
char HUD_PlayerMoveTexture(char *name) { return PM_FindTextureType(name); }

/* 18B700: HUD_PlayerMove */
void HUD_PlayerMove(void *ppmove, int server) { PM_Move(ppmove, server); }

/* 18B7A0: Initialize - the engine's functions (copied twice, sic), the events, the particle manager; no version check */
int Initialize(cl_enginefunc_t *pEnginefuncs, int iVersion)
{
    memcpy(&gEngfuncs, pEnginefuncs, sizeof(cl_enginefunc_t));
    memcpy(&gEngfuncs, pEnginefuncs, sizeof(cl_enginefunc_t));
    Game_HookEvents();
    CL_LoadParticleMan();
    g_x552B84 = 0;
    g_x552B80 = 0;
    return 1;
}

/* 18B7E0: HUD_VidInit */
int HUD_VidInit(void)
{
    CHud_VidInit(&gHUD);
    CL_VGui_Startup();
    return 1;
}

/* 18B800: HUD_Init */
void HUD_Init(void)
{
    InitInput();
    CHud_Init(&gHUD);
    hud_bitmapfonts = gEngfuncs.pfnRegisterVariable("bitmapfonts", "1", 0);
}

/* 18B830: HUD_Shutdown - the input; the particle manager is dropped, not deleted */
void HUD_Shutdown(void)
{
    ShutdownInput();
    g_pParticleMan = NULL;
    g_x552B88 = NULL;
}

/* 18B850: HUD_Redraw */
int HUD_Redraw(float time, int intermission)
{
    CHud_Redraw(&gHUD, time, intermission);
    return 1;
}

/* 18B870: HUD_UpdateClientData - the controller's buttons first (IN_Commands), then the HUD's view of the client */
int HUD_UpdateClientData(void *pcldata, float flTime)
{
    IN_Commands(1);
    return CHud_UpdateClientData(&gHUD, pcldata);
}

/* 18B890: HUD_Reset */
void HUD_Reset(void) { CHud_VidInit(&gHUD); }

/* 18B970: HUD_DirectorMessage */
void HUD_DirectorMessage(int iSize, void *pbuf) { CHudSpectator_DirectorMessage(gHUD_m_Spectator, iSize, pbuf); }

/* 18BFE0: CAM_PitchUpDown */
void CAM_PitchUpDown(void) { KeyDown(&cam_pitchup); }
/* 18BFF0: CAM_PitchUpUp */
void CAM_PitchUpUp(void) { KeyUp(&cam_pitchup); }
