/* studio_w16.h - studio model file structures (Half-Life studio.h) as the engine reads them, agent w16.
 * No engine types, so both model_w10.h and sv_world_w1.h users can include it.  Candidate for a shared header. */
#ifndef STUDIO_W16_H
#define STUDIO_W16_H
#include "mathlib.h"
#ifndef CHECKOFF
#define CHECKOFF(T, f, o) _Static_assert(__builtin_offsetof(T, f) == (o), #T "." #f)
#endif
typedef unsigned char byte;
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
typedef struct { char label[32], name[64]; void *cache; int data; } mstudioseqgroup_t;  /* 0x68 */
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

#endif
