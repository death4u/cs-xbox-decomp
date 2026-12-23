/* r_studio_w16.h - the server side of the engine's studio code (r_studio.c: studio hit box hulls with their cache,
 * the default bone set-up, bone positions and attachments), 0x08A210-0x08C400, agent w16.
 * Candidates for a shared engine header: studiohdr_full_t (model_w10.h's studiohdr_t only has the loader's fields),
 * the studio structures and sv_blending_interface_t. */
#ifndef R_STUDIO_W16_H
#define R_STUDIO_W16_H
#ifdef XREAL_X87
#pragma GCC optimize("excess-precision=standard")
#endif
#include "model_w10.h"
#include "w16_test_redirect.h"   /* after model_w10.h: it may re-point names model_w10.h redirects */

#include "studio_w16.h"

/* the studio hull cache */
typedef struct {
    float frame;                    /* +00 */
    int sequence;                   /* +04 */
    vec3_t angles, origin, size;    /* +08, +14, +20 */
    byte controller[4];             /* +2C */
    byte blending[2];               /* +30 */
    model_t *pModel;                /* +34 */
    int nStartHull, nStartPlane, numhulls;   /* +38 */
} r_studiocache_t;
_Static_assert(sizeof(r_studiocache_t) == 0x44, "r_studiocache_t");

/* the game DLL's blending interface (the engine has a default) */
struct edict_s;
typedef struct {
    int version;
    void (*SV_StudioSetupBones)(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                                const byte *pcontroller, const byte *pblending, int iBone, const struct edict_s *pEdict);
} sv_blending_interface_t;

/* ---- globals of the original ---- */
GLOBAL(hull_t, studio_hull[MAX_STUDIO_HULLS]);          /* 4C9558 */
GLOBAL(mplane_t, studio_planes[MAX_STUDIO_HULLS * 6]);   /* 4C3538 */
GLOBAL(dclipnode_t, studio_clipnodes[6]);               /* 4A48A0 */
GLOBAL(int, studio_hull_hitgroup[MAX_STUDIO_HULLS]);    /* 4C7148 */
GLOBAL(hull_t, cache_hull[MAX_STUDIO_HULLS]);           /* 4BCED8 */
GLOBAL(mplane_t, cache_planes[MAX_STUDIO_HULLS * 6]);   /* 4DB568 */
GLOBAL(int, cache_hull_hitgroup[MAX_STUDIO_HULLS]);     /* 4D9D68 */
GLOBAL(r_studiocache_t, rgStudioCache[STUDIO_CACHESIZE]);   /* 4C18E8 */
GLOBAL(int, r_cachecurrent);                            /* 4C12E0 */
GLOBAL(int, nCurrentHull);                              /* 4A029C */
GLOBAL(int, nCurrentPlane);                             /* 4CCF58 */
GLOBAL(float, r_cachestudio_value);                     /* 378AD4: r_cachestudio.value */
GLOBAL(studiohdr_full_t *, pstudiohdr);                 /* 4C12D8 */
GLOBAL(sv_blending_interface_t *, g_pSvBlendingAPI);    /* 378CAC */
GLOBAL(matrix3x4_t, rotationmatrix);                    /* 6A61A0 */
GLOBAL(matrix3x4_t, bonetransform[MAXSTUDIOBONES]);     /* 6A61E0 */

GLOBAL(float, r_slerp_cosom);                          /* 6A3848 */
GLOBAL(float, r_slerp_omega);                          /* 6A2020 */
GLOBAL(float, r_slerp_sinom);                          /* 6A3850 */
GLOBAL(float, r_slerp_sclp);                           /* 6A61D4 */
GLOBAL(float, r_slerp_sclq);                           /* 6A3840 */
GLOBAL(vec4_t, r_boneq[MAXSTUDIOBONES]);                 /* 4C04D8 */
GLOBAL(vec3_t, r_bonepos[MAXSTUDIOBONES]);               /* 4C12E8 */
GLOBAL(vec4_t, r_boneq2[MAXSTUDIOBONES]);                /* 4BE2D8 */
GLOBAL(vec3_t, r_bonepos2[MAXSTUDIOBONES]);              /* 4A48D0 */

/* ---- original functions called ---- */
void AngleMatrix(const float *angles, float (*matrix)[4]);                  /* 067540 (ecx = angles, eax = matrix) */
void R_ConcatTransforms(float (*in1)[4], float (*in2)[4], float (*out)[4]); /* 067AC0 (eax, ecx, edx) */
void COM_LoadCacheFile(const char *path, cache_user_t *cu);                 /* 03F7B0 */
void *Cache_Check(cache_user_t *c);                                         /* 0C9080 */
void *Mod_Extradata(model_t *mod);                          /* 048D60 */
void Q_memcpy(void *dest, const void *src, int count);      /* 03DAA0 (eax, ecx, edx) */
int VectorCompare(const float *v1, const float *v2);        /* 0677D0 (eax, ecx) */

/* ---- this module ---- */
void SV_InitStudioHull(void);
r_studiocache_t *R_CheckStudioCache(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                                    const float *size, const byte *controller, const byte *blending);
void R_AddToStudioCache(float frame, int sequence, const float *angles, const float *origin, const float *size,
                        const byte *controller, const byte *blending, model_t *pModel, hull_t *pHulls, int numhulls);
hull_t *Mod_HullForStudio(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                          const float *size, const byte *pcontroller, const byte *pblending, int *pNumHulls,
                          const struct edict_s *pEdict, int bSkipShield);
void R_StudioTransformByRotation(const float *in, float *out);
void R_AngleQuaternion(const float *angles, float *quaternion);
void R_QuaternionSlerp(const float *p, float *q, float t, float *qt);
void QuaternionMatrix(const float *q, float (*m)[4]);
void R_StudioCalcBoneAdj(float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, byte mouthopen);
void R_StudioCalcBoneQuaterion(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *q);
void R_StudioCalcBonePosition(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *pos);
void R_StudioSlerpBones(vec4_t *q1, vec3_t *pos1, vec4_t *q2, vec3_t *pos2, float s);
mstudioanim_t *R_GetAnim(model_t *psubmodel, mstudioseqdesc_t *pseqdesc);
void R_StudioSetupBones(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                         const byte *pcontroller, const byte *pblending, int iBone, const struct edict_s *pEdict);
void R_StudioTransformByRotation(const float *in, float *out);
void R_AngleQuaternion(const float *angles, float *quaternion);
void R_QuaternionSlerp(const float *p, float *q, float t, float *qt);
void QuaternionMatrix(const float *q, float (*m)[4]);
void R_StudioCalcBoneAdj(float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, byte mouthopen);
void R_StudioCalcBoneQuaterion(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *q);
void R_StudioCalcBonePosition(int frame, float s, mstudiobone_t *pbone, mstudioanim_t *panim, float *adj, float *pos);
void R_StudioSlerpBones(vec4_t *q1, vec3_t *pos1, vec4_t *q2, vec3_t *pos2, float s);
mstudioanim_t *R_GetAnim(model_t *psubmodel, mstudioseqdesc_t *pseqdesc);
void R_StudioSetupBones(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                         const byte *pcontroller, const byte *pblending, int iBone, const struct edict_s *pEdict);
#endif
