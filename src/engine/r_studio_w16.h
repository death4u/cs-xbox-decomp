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

/* ---- studio model file (studio.h) ---- */
#define MAXSTUDIOBONES 128
#define MAXSTUDIOCONTROLLERS 8
#define STUDIO_CACHESIZE 16
#define STUDIO_CACHEMASK (STUDIO_CACHESIZE - 1)
#define MAX_STUDIO_HULLS 128
typedef struct {
    int id, version;
    char name[64];
    int length;                     /* +48 */
    vec3_t eyeposition, min, max, bbmin, bbmax;   /* +4C */
    int flags;                      /* +88 */
    int numbones, boneindex;        /* +8C */
    int numbonecontrollers, bonecontrollerindex;  /* +94 */
    int numhitboxes, hitboxindex;   /* +9C */
    int numseq, seqindex;           /* +A4 */
    int numseqgroups, seqgroupindex;   /* +AC */
    int numtextures, textureindex, texturedataindex;   /* +B4 */
    int numskinref, numskinfamilies, skinindex;   /* +C0 */
    int numbodyparts, bodypartindex;   /* +CC */
    int numattachments, attachmentindex;   /* +D4 */
    int soundtable, soundindex, soundgroups, soundgroupindex;   /* +DC */
    int numtransitions, transitionindex;   /* +EC */
} studiohdr_full_t;                 /* 0xF4 */
_Static_assert(sizeof(studiohdr_full_t) == 0xF4, "studiohdr");
typedef struct { char name[32]; int parent, flags, bonecontroller[6]; float value[6], scale[6]; } mstudiobone_t;  /* 0x70 */
typedef struct { int bone, type; float start, end; int rest, index; } mstudiobonecontroller_t;   /* 0x18 */
typedef struct { int bone, group; vec3_t bbmin, bbmax; } mstudiobbox_t;                      /* 0x20 */
typedef struct { char label[32], name[64]; cache_user_t cache; int data; } mstudioseqgroup_t;  /* 0x68 */
typedef struct {
    char label[32]; float fps; int flags, activity, actweight, numevents, eventindex;
    int numframes;                  /* +38 */
    int numpivots, pivotindex, motiontype, motionbone;
    vec3_t linearmovement;          /* +4C */
    int automoveposindex, automoveangleindex;
    vec3_t bbmin, bbmax;
    int numblends, animindex;       /* +78 */
    int blendtype[2]; float blendstart[2], blendend[2]; int blendparent;
    int seqgroup;                   /* +9C */
    int entrynode, exitnode, nodeflags, nextseq;
} mstudioseqdesc_t;                 /* 0xB0 */
typedef struct { char name[32]; int type, bone; vec3_t org; vec3_t vectors[3]; } mstudioattachment_t;   /* 0x58 */
typedef struct { unsigned short offset[6]; } mstudioanim_t;
typedef union { struct { byte valid, total; } num; short value; } mstudioanimvalue_t;
_Static_assert(sizeof(mstudiobone_t) == 0x70 && sizeof(mstudioseqdesc_t) == 0xB0 && sizeof(mstudioseqgroup_t) == 0x68
               && sizeof(mstudioattachment_t) == 0x58, "studio");
enum { STUDIO_X = 1, STUDIO_Y = 2, STUDIO_Z = 4, STUDIO_XR = 8, STUDIO_YR = 0x10, STUDIO_ZR = 0x20, STUDIO_TYPES = 0x7FFF,
       STUDIO_RLOOP = 0x8000 };
typedef float matrix3x4_t[3][4];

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

/* ---- original functions called ---- */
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
#endif
