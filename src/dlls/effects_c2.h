#ifndef EFFECTS_C2_H
#define EFFECTS_C2_H
/* effects_c2.h: beams, sprites and messages of effects.cpp */
#include "basedll_c22.h"

#define SVC_TEMPENTITY 23
enum { TE_BEAMPOINTS = 0, TE_BEAMENTPOINT = 1, TE_BEAMENTS = 8, TE_BEAMRING = 24, TE_LARGEFUNNEL = 100, TE_FIZZ = 105 };
#define FL_CUSTOMENTITY 0x20000000
#define DMG_ENERGYBEAM 0x400
#define ALLOC_STRING(s) g_engfuncs.pfnAllocString(s)

#define SF_BEAM_STARTON 0x0001
#define SF_BEAM_TOGGLE 0x0002
#define SF_BEAM_RANDOM 0x0004
#define SF_BEAM_RING 0x0008
#define SF_BEAM_SPARKSTART 0x0010
#define SF_BEAM_SPARKEND 0x0020
#define SF_BEAM_DECALS 0x0040
#define SF_BEAM_SHADEIN 0x0080
#define SF_BEAM_SHADEOUT 0x0100
#define SF_BEAM_TEMPORARY 0x8000
enum { BEAM_POINTS, BEAM_ENTPOINT, BEAM_ENTS, BEAM_HOSE };
enum { BEAM_FSINE = 0x10, BEAM_FSOLID = 0x20, BEAM_FSHADEIN = 0x40, BEAM_FSHADEOUT = 0x80 };

static inline int BeamType(CBeam *self) { return self->pev->rendermode & 0x0F; }
static inline void SetBeamType(CBeam *self, int type) { self->pev->rendermode = (self->pev->rendermode & 0xF0) | (type & 0x0F); }
static inline void SetBeamFlags(CBeam *self, int flags) { self->pev->rendermode = (self->pev->rendermode & 0x0F) | (flags & 0xF0); }
/* CBeam::GetStartPos */
static inline float *GetStartPos(CBeam *self)
{
    if (BeamType(self) == BEAM_ENTS) return g_engfuncs.pfnPEntityOfEntIndex(self->pev->sequence & 0xFFF)->v.origin;
    return self->pev->origin;
}
float *CBeam_GetEndPos(CBeam *self);
void CBeam_SetStartEntity(CBeam *self, int entityIndex);
void CBeam_SetEndEntity(CBeam *self, int entityIndex);
void CBeam_BeamInit(CBeam *self, const char *spriteName, int width);
void CBeam_PointsInit(CBeam *self, const float *start, const float *end);
void CBeam_RelinkBeam(CBeam *self);
void CBeam_Precache(CBeam *self);
void CBeam_DoSparks(CBeam *self, const float *start, const float *end);
void CBeam_BeamDamage(CBeam *self, TraceResult *ptr);
void CBeam_BeamDamageInstant(CBeam *self, TraceResult *ptr, float damage);
CBaseEntity *RandomTargetname(const char *name);
void CLightning_ToggleUse(CLightning *self, void *activator, void *caller, int useType, float value);
void CLightning_StrikeUse(CLightning *self, void *activator, void *caller, int useType, float value);
void CLightning_StrikeThink(CLightning *self);
void CLightning_DamageThink(CLightning *self);
void CLightning_RandomArea(CLightning *self);
void CLightning_RandomPoint(CLightning *self, const float *src);
void CLightning_BeamUpdateVars(CLightning *self);
void CLightning_Zap(CLightning *self, const float *src, const float *dest);
int IsPointEntity(CBaseEntity *entity);
void CBaseEntity_SetTransparency(void *entity, int rendermode, int r, int g, int b, int a, int fx);

/* sprites */
#define SF_SPRITE_STARTON 0x0001
#define SF_SPRITE_ONCE 0x0002
double fmod(double, double);
/* CSprite::TurnOff */
static inline void SpriteTurnOff(void *sprite)
{
    ((CBaseEntity *)sprite)->pev->effects = EF_NODRAW;
    ((CBaseEntity *)sprite)->pev->nextthink = 0;
}
CSprite *CSprite_SpriteCreate(const char *spriteName, const float *origin, int animate);
void CSprite_AnimateThink(CSprite *self);
void CSprite_Animate(CSprite *self, float frames);
void CSprite_TurnOn(void *sprite);
void CLaser_TurnOn(CLaser *self);
void CLaser_TurnOff(CLaser *self);

/* a random vector with components in -range..range (z first, as the original's compiler did) */
static inline void RandomVector(float *v, float range) { for (int i = 2; i >= 0; i--) v[i] = g_engfuncs.pfnRandomFloat(-range, range); }
void CGib_Spawn(CGib *self, const char *szGibModel);
void CGibShooter_ShootThink(CGibShooter *self);
void *GetClassPtr_CGib(entvars_t *pev);
void *GetClassPtr_CBeam(entvars_t *pev);
void *GetClassPtr_CSprite(entvars_t *pev);
void UTIL_BloodStream(const float *origin, const float *direction, int color, int amount);
void UTIL_BloodDrips(const float *origin, int color, int amount);
float *UTIL_RandomBloodVector(float *result);
void UTIL_BloodDecalTrace(TraceResult *pTrace, int bloodColor);
void UTIL_ScreenShake(const float *center, float amplitude, float frequency, float duration, float radius);
void UTIL_ScreenFadeAll(const float *color, float fadeTime, float fadeHold, int alpha, int flags);
void UTIL_ScreenFade(void *pEntity, const float *color, float fadeTime, float fadeHold, int alpha, int flags);
void UTIL_ShowMessage(const char *pString, void *pEntity);
void UTIL_ShowMessageAll(const char *pString);
#endif
