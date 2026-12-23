/* cl_dll_int_c2.c - some entry points of the client DLL (decompiled from default.xbe; hlsdk cl_dll/cdll_int.cpp) */
#include "cbase_c2.h"
typedef struct { void **vtbl; } IParticleMan;
typedef struct { float radarflash; int radarflashon, radarflashes; char unknown[0x40]; } PlayerFlashInfo;        /* part of extra_player_info_t */
GLOBAL(IParticleMan *, g_pParticleMan);           /* 552B8C */
GLOBAL(char, gEngfuncs_cl[]);                     /* 5430E8: cl_enginefunc_t */
GLOBAL(int, (*cl_pfnGetMaxClients)(void));        /* 543178: in it */
GLOBAL(float, (*cl_pfnGetGravity)(void));         /* 543290 */
GLOBAL(vec3_t, gHUD_m_vecAngles);                 /* 562454 */
GLOBAL(float, gHUD_m_flTime);                     /* 562438 */
GLOBAL(PlayerFlashInfo, g_PlayerFlash[]);         /* 57E994, 4C bytes each: a talking player flashes on the radar */
GLOBAL(char, g_ClientVoiceMgr[]);                 /* 56D6E8 */
GLOBAL(int, g_serversThinkActive);                /* 552CA8 */
GLOBAL(void *, g_pForceFeedback);                  /* 552C70 */
void *malloc(unsigned);
IParticleMan *CParticleMan_CParticleMan(void *memory);
void ServersThink_cl(double time);
void CVoiceStatus_Frame(void *self, double time);
void ForceFeedbackSystem_Think(void *self);
void CVoiceStatus_UpdateSpeakerStatus(void *self, int entindex, int bTalking);
double fabs(double);

/* 18B690: HUD_GetHullBounds - standing, crouched, point (the sizes are the engine's) */
int HUD_GetHullBounds(int hullnumber, float *mins, float *maxs) { return hullnumber == 0 || hullnumber == 1 || hullnumber == 2; }

/* 18B6B0: HUD_ConnectionlessPacket - none is answered */
int HUD_ConnectionlessPacket(const void *net_from, const char *args, char *response_buffer, int *response_buffer_size)
{
    *response_buffer_size = 0;
    return 0;
}

/* 18B710: CL_LoadParticleMan */
void CL_LoadParticleMan(void)
{
    typedef __attribute__((thiscall)) void (*SetUpFn)(IParticleMan *, void *);
    typedef __attribute__((thiscall)) void (*SetVariablesFn)(IParticleMan *, float gravity, float x, float y, float z);
    typedef __attribute__((thiscall)) void (*AddClassSizeFn)(IParticleMan *, unsigned size);
    void *memory = malloc(12);
    g_pParticleMan = memory ? CParticleMan_CParticleMan(memory) : NULL;
    if (!g_pParticleMan) return;
    ((SetUpFn)g_pParticleMan->vtbl[1])(g_pParticleMan, gEngfuncs_cl);
    ((SetVariablesFn)g_pParticleMan->vtbl[3])(g_pParticleMan, cl_pfnGetGravity(), gHUD_m_vecAngles[0], gHUD_m_vecAngles[1], gHUD_m_vecAngles[2]);
    ((AddClassSizeFn)g_pParticleMan->vtbl[6])(g_pParticleMan, 0x140);
    ((AddClassSizeFn)g_pParticleMan->vtbl[6])(g_pParticleMan, 0x120);
}

/* 18B8A0: HUD_Frame */
void HUD_Frame(double time)
{
    if (g_serversThinkActive) ServersThink_cl(time);
    CVoiceStatus_Frame(g_ClientVoiceMgr, time);
    if (g_pForceFeedback) ForceFeedbackSystem_Think(g_pForceFeedback);
}

/* 18B8F0: HUD_VoiceStatus - a player begins or stops talking */
void HUD_VoiceStatus(int entindex, int bTalking)
{
    if (entindex >= 0 && entindex < cl_pfnGetMaxClients()) {
        PlayerFlashInfo *info = &g_PlayerFlash[entindex];
        if (bTalking) {
            info->radarflash = gHUD_m_flTime;
            info->radarflashon = 1;
            info->radarflashes = 99999;
        } else {
            info->radarflash = -1.0f;
            info->radarflashon = 0;
            info->radarflashes = 0;
        }
    }
    CVoiceStatus_UpdateSpeakerStatus(g_ClientVoiceMgr, entindex, bTalking);
}

/* 18B990: SmoothYaw - from the angle a quarter of the way to the other, by the shorter side; 0..360 */
float SmoothYaw(float from, float to)
{
    xreal yaw = from;
    if (yaw != to) {
        xreal diff = yaw - to;
        if ((diff < 0 ? -diff : diff) > 180.0) yaw += yaw < to ? 360.0 : -360.0;
        if (yaw < to && yaw < (xreal)to - 1.0) yaw += (to - yaw) * 0.25;
        else if (yaw > (xreal)to + 1.0) yaw -= (yaw - to) * 0.25;
        else yaw = to;
    }
    if (yaw < 0) return yaw + 360.0;
    if (yaw >= 360.0f) return yaw - 360.0f;
    return yaw;
}
