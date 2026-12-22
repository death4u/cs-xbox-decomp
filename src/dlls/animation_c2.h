#ifndef ANIMATION_C2_H
#define ANIMATION_C2_H
/* animation_c2.h: studio model file structures (Half-Life studio.h) */
#include "basedll_c22.h"

#define MAXSTUDIOBONES 128
#define MAXSTUDIOCONTROLLERS 8
#define EVENT_CLIENT 5000
#define STUDIO_LOOPING 0x0001
enum { STUDIO_X = 1, STUDIO_Y = 2, STUDIO_Z = 4, STUDIO_XR = 8, STUDIO_YR = 0x10, STUDIO_ZR = 0x20, STUDIO_TYPES = 0x7FFF, STUDIO_RLOOP = 0x8000 };

typedef struct {
    int id, version; char name[64]; int length;
    vec3_t eyeposition, min, max, bbmin, bbmax;
    int flags;
    int numbones, boneindex;                    /* 0x8C */
    int numbonecontrollers, bonecontrollerindex;
    int numhitboxes, hitboxindex;
    int numseq, seqindex;                       /* 0xA4 */
    int numseqgroups, seqgroupindex;
} studiohdr_t;
typedef struct { char name[32]; int parent, flags, bonecontroller[6]; float value[6], scale[6]; } mstudiobone_t;
typedef struct { int bone, type; float start, end; int rest, index; } mstudiobonecontroller_t;
typedef struct { char label[32], name[64]; void *cache; int data; } mstudioseqgroup_t;
typedef struct {
    char label[32]; float fps; int flags, activity, actweight, numevents, eventindex;
    int numframes;                              /* 0x38 */
    int numpivots, pivotindex, motiontype, motionbone;
    vec3_t linearmovement;                      /* 0x4C */
    int automoveposindex, automoveangleindex;
    vec3_t bbmin, bbmax;
    int numblends, animindex;                   /* 0x78 */
    int blendtype[2]; float blendstart[2], blendend[2]; int blendparent;
    int seqgroup;                               /* 0x9C */
    int entrynode, exitnode, nodeflags, nextseq;
} mstudioseqdesc_t;
typedef struct { int frame, event, type; char options[64]; } mstudioevent_t;
typedef struct { unsigned short offset[6]; } mstudioanim_t;
typedef union { struct { byte valid, total; } num; short value; } mstudioanimvalue_t;
typedef struct { void *data; } cache_user_t;
typedef struct { byte unknown[0x7C]; cache_user_t *submodels; } model_t;        /* the sequence groups of a studio model */
typedef struct { int event; char *options; } MonsterEvent_t;
typedef struct {
    void *(*Mem_Calloc)(int number, unsigned size);
    void *(*Cache_Check)(cache_user_t *c);
    void (*LoadCacheFile)(char *path, cache_user_t *cu);
    void *(*Mod_Extradata)(model_t *mod);
} engine_studio_api_t;
typedef float matrix3x4_t[3][4];
_Static_assert(sizeof(mstudiobone_t) == 0x70 && sizeof(mstudioseqdesc_t) == 0xB0 && sizeof(mstudioevent_t) == 0x4C && sizeof(mstudioseqgroup_t) == 0x68, "studio");
_Static_assert(__builtin_offsetof(studiohdr_t, numseq) == 0xA4 && __builtin_offsetof(mstudioseqdesc_t, seqgroup) == 0x9C && __builtin_offsetof(mstudioseqdesc_t, numblends) == 0x78, "studio");

GLOBAL(studiohdr_t *, g_pstudiohdr);              /* 527D08 */
GLOBAL(engine_studio_api_t, IEngineStudio);       /* 527CEC */
void AngleQuaternion(const float *angles, float *quaternion);
void QuaternionSlerp(const float *p, float *q, float t, float *qt);
void QuaternionMatrix(const float *quaternion, matrix3x4_t matrix);              /* the engine's */
void QuaternionMatrixZXY(const float *quaternion, matrix3x4_t matrix);
mstudioanim_t *StudioGetAnim(model_t *subModel, mstudioseqdesc_t *seqdesc);
void StudioCalcBoneAdj(float dadt, float *adj, const byte *pcontroller1, const byte *pcontroller2, int mouthopen);
void StudioCalcBoneQuaterion(int frame, float s, mstudiobone_t *bone, mstudioanim_t *anim, float *adj, float *q);
void StudioCalcBonePosition(int frame, float s, mstudiobone_t *bone, mstudioanim_t *anim, float *adj, float *pos);
void StudioSlerpBones(vec4_t *q1, vec3_t *pos1, vec4_t *q2, vec3_t *pos2, float s);
void StudioCalcRotations(mstudiobone_t *bones, int *chain, int chainlength, float *adj, vec3_t *pos, vec4_t *q, mstudioanim_t *anim, float f, float s);
void ConcatTransforms(matrix3x4_t in1, matrix3x4_t in2, matrix3x4_t out);
void AngleMatrix(const float *angles, matrix3x4_t matrix);
double acos(double);
#endif
