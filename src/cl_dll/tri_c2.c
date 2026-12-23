/* tri_c2.c: custom triangles of the client DLL (hlsdk cl_dll/tri.cpp) */
#include "cl_dll_c2.h"
typedef struct { float fogEnd; float density, fogStart; int affectsSkyBox; float color[3]; } fog_params_t;
GLOBAL(fog_params_t, g_FogParameters);       /* 548E64 */
GLOBAL(byte, g_bFogOn);                      /* 552CAC */
GLOBAL(int, g_iWaterLevel);                  /* 543630: of the local player */
GLOBAL(void *, g_pParticleMan);
GLOBAL(char, g_Environment[]);               /* 57EEF0: rain and snow */
void CHudSpectator_DrawOverview(CHudSpectator *self); void CEnvironment_Update(void *self);

/* 18F570: RenderFog */
void RenderFog(void)
{
    if (g_iWaterLevel < 2 && g_FogParameters.density >= 0) {
        gEngfuncs.pTriAPI->FogParams(g_FogParameters.density, g_FogParameters.affectsSkyBox);
        gEngfuncs.pTriAPI->Fog(g_FogParameters.color, g_FogParameters.fogStart, g_FogParameters.fogEnd, g_bFogOn);
    }
}

/* 18F5D0: HUD_DrawNormalTriangles (non-transparent triangles) */
void HUD_DrawNormalTriangles(void) { CHudSpectator_DrawOverview(&gHUD.m_Spectator); }

/* 18F5E0: HUD_DrawTransparentTriangles */
void HUD_DrawTransparentTriangles(void)
{
    if (g_pParticleMan)
        V_ParticleManApi_Update(g_pParticleMan);
    RenderFog();
    CEnvironment_Update(g_Environment);
}
