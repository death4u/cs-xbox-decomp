#ifndef EV_HLDM_C2_H
#define EV_HLDM_C2_H
/* ev_hldm_c2.h: what the client shows and plays when weapons fire (hlsdk cl_dll/ev_hldm.cpp, ev_common.cpp) */
#include "effects_c2.h"
#include "environment_c2.h"
typedef struct event_args_s {
    int flags;
    int entindex;                            /* 04 */
    vec3_t origin, angles, velocity;         /* 08 */
    int ducking;                             /* 2C */
    float fparam1, fparam2;                  /* 30 */
    int iparam1, iparam2;                    /* 38 */
    int bparam1, bparam2;                    /* 40 */
} event_args_t;
#define ATTN_NORM_ 0.8f
#define SND_CHANGE_PITCH_ 0x80
#define CHAN_AUTO_ 0
#define CHAN_WEAPON_ 1
#define CHAN_STATIC_ 6
GLOBAL(int, g_iUser1); GLOBAL(int, g_iUser2);
#define EVAPI gEngfuncs.pEventAPI
#define EFXAPI gEngfuncs.pEfxAPI
/* is this the player that we see through the eyes of? */
static inline int EV_IsLocal_(int idx)
{
    if (g_iUser1 == 4 || (g_iUser1 && gHUD.m_Spectator.m_pip->value == 2))
        return g_iUser2 == idx;
    return EVAPI->EV_IsLocal(idx - 1) != 0;
}
char EV_HLDM_PlayTextureSound(pmtrace_t *ptr, float *vecSrc, float *vecEnd, int iBulletType);
char *EV_HLDM_DamageDecal(physent_t *pe);
void EV_MetalSparks(float x, float y, float z, float dirX, float dirY, float dirZ);
void EV_HLDM_GunshotDecalTrace(pmtrace_t *pTrace, char *decalName, char chTextureType, int bRicochet);
void EV_HLDM_MaterialEffects(pmtrace_t *pTrace, int material, int iBulletType);
void EV_HLDM_DecalGunshot(pmtrace_t *pTrace, int material, int iBulletType, char chTextureType);
int EV_HLDM_CheckTracer(int idx, float *vecSrc, float *end, float *forward, float *right, int iTracerFreq, int *tracerCount);
void EV_HLDM_FireBullets(int idx, float *forward, float *right, float *up, int cShots, float *vecSrc, float *vecDirShooting, float *vecSpread, float flDistance, int iBulletType, int iTracerFreq, int *tracerCount, int iPenetration);
GLOBAL(int, g_iShotsFired);
extern int g_rgTracerCount[];                /* 549624: by entity number */
bool_t TimedList_Add(TimedList *self, float time);
void EV_GetGunPosition(event_args_t *args, float *pos, float *origin);
void EV_EjectBrass(int idx, float *origin, float *velocity, float rotation, int turn, int model, int soundtype);
void EV_GetDefaultShellInfo(event_args_t *args, float *origin, float *velocity, float *ShellVelocity, float *ShellOrigin, float *forward, float *right, float *up, float forwardScale, float upScale, float rightScale, int bReverseDirection);
void TempEnt_FadeAndGrow(TEMPENTITY *ent); void TempEnt_Rise(TEMPENTITY *ent); void TempEnt_SlideAlong(TEMPENTITY *ent, pmtrace_t *ptr);
void VectorRotateYaw(const float *in, int angle, float *out);
static inline void PlaySound_(int entity, float *origin, int channel, const char *sample, float attenuation, int pitch) { EVAPI->EV_PlaySound(entity, origin, channel, sample, 1, attenuation, 0, pitch); }
/* the flash at the gun in the player's hands */
static inline void EV_MuzzleFlash(void)
{
    cl_entity_t *ent = gEngfuncs.GetViewModel();

    if (ent)
        ent->curstate.effects |= 2;          /* EF_MUZZLEFLASH */
}
/* a sprite of smoke that a temporary entity shows; color: grey */
static inline TEMPENTITY *EV_SmokeSprite(float *origin, int model, float framerate) { return EFXAPI->R_DefaultSprite(origin, model, framerate); }
/* sends the smoke off, unless its start is 0 0 0 */
static inline int EV_SameVector(const float *a, const float *b) { return a[0] == b[0] || a[1] == b[1] || a[2] == b[2]; }
#define FASTSPRITES() CVAR_GET_FLOAT_CL("fastsprites")
#endif
