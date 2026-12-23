#ifndef STUDIO_C2_H
#define STUDIO_C2_H
/* studio_c2.h: the studio model renderer of the client DLL (hlsdk cl_dll/StudioModelRenderer.h, GameStudioModelRenderer.h) */
#include "cl_dll_c2.h"
#define MAXSTUDIOBONES 128
#define STUDIO_LOOPING 1
enum { STUDIO_RENDER = 1, STUDIO_EVENTS = 2, STUDIO_FINISH = 4 };   /* the last one is new on the Xbox */
typedef float matrix3x4_t[3][4];
typedef struct {
    int id, version; char name[64]; int length;
    vec3_t eyeposition, min, max, bbmin, bbmax;
    int flags;
    int numbones, boneindex;                    /* 8C */
    int numbonecontrollers, bonecontrollerindex, numhitboxes, hitboxindex;
    int numseq, seqindex;                       /* A4 */
    int numseqgroups, seqgroupindex, numtextures, textureindex, texturedataindex, numskinref, numskinfamilies, skinindex;
    int numbodyparts, bodypartindex;            /* CC */
    int numattachments, attachmentindex;        /* D4 */
} studiohdr_t;
typedef struct { char name[32]; int parent, flags, bonecontroller[6]; float value[6], scale[6]; } mstudiobone_t;
typedef struct {
    char label[32]; float fps; int flags, activity, actweight, numevents, eventindex;
    int numframes;                              /* 38 */
    int numpivots, pivotindex, motiontype, motionbone;
    vec3_t linearmovement;                      /* 4C */
    int automoveposindex, automoveangleindex;
    vec3_t bbmin, bbmax;
    int numblends, animindex;                   /* 78 */
    int blendtype[2]; float blendstart[2], blendend[2]; int blendparent;
    int seqgroup, entrynode, exitnode, nodeflags, nextseq;   /* 9C */
} mstudioseqdesc_t;
typedef struct { unsigned short offset[6]; } mstudioanim_t;
typedef struct { int ambientlight, shadelight; vec3_t color; float *plightvec; } alight_t;
typedef struct player_info_s {
    byte pad0[0x170];
    int topcolor, bottomcolor;                  /* 170 */
    int renderframe;                            /* 178 */
    int gaitsequence;                           /* 17C */
    float gaitframe, gaityaw;                   /* 180 */
    vec3_t prevgaitorigin;                      /* 188 */
} player_info_t;
_Static_assert(sizeof(mstudiobone_t) == 0x70 && sizeof(mstudioseqdesc_t) == 0xB0 && __builtin_offsetof(studiohdr_t, numattachments) == 0xD4 && __builtin_offsetof(player_info_t, gaityaw) == 0x184, "studio");
/* the engine's studio interface as the client DLL gets it */
typedef struct {
    void *Mem_Calloc, *Cache_Check, *LoadCacheFile, *Mod_ForName;
    void *(*Mod_Extradata)(model_t *mod);
    model_t *(*GetModelByIndex)(int index);
    cl_entity_t *(*GetCurrentEntity)(void);
    player_info_t *(*PlayerInfo)(int index);
    entity_state_t *(*GetPlayerState)(int index);
    cl_entity_t *(*GetViewEntity)(void);
    void (*GetTimes)(int *framecount, double *current, double *old);
    cvar_t *(*GetCvar)(const char *name);
    void (*GetViewInfo)(float *origin, float *upv, float *rightv, float *vpnv);
    model_t *(*GetChromeSprite)(void);
    void *GetModelCounters;
    void (*GetAliasScale)(float *x, float *y);
    void *StudioGetBoneTransform, *StudioGetLightTransform, *StudioGetAliasTransform, *StudioGetRotationMatrix, *StudioSetupModel;
    int (*StudioCheckBBox)(void);
    void (*StudioDynamicLight)(cl_entity_t *ent, alight_t *plight);
    void (*StudioEntityLight)(alight_t *plight);
    void (*StudioSetupLighting)(alight_t *plighting);
    void *StudioDrawPoints, *StudioDrawHulls, *StudioDrawAbsBBox, *StudioDrawBones, *StudioSetupSkin;
    void (*StudioSetRemapColors)(int top, int bottom);
    model_t *(*SetupPlayerModel)(int index);
    void (*StudioClientEvents)(void);
    void *GetForceFaceFlags, *SetForceFaceFlags;
    void (*StudioSetHeader)(void *header);
    void (*SetRenderModel)(model_t *model);
    void *SetupRenderer, *RestoreRenderer, *SetChromeOrigin;
    int (*IsHardware)(void);
    void *GL_StudioDrawShadow, *GL_SetRenderMode, *StudioSetRenderamt;
    void (*StudioFinish)(void);                 /* Xbox; the name is a guess */
} client_studio_api_t;
_Static_assert(sizeof(client_studio_api_t) == 0x2D * 4 && __builtin_offsetof(client_studio_api_t, IsHardware) == 0xA0 && __builtin_offsetof(client_studio_api_t, StudioCheckBBox) == 0x54, "client_studio_api_t");
GLOBAL(client_studio_api_t, IClientStudio);     /* 548E80: IEngineStudio */
#define BONE_COUNT 5
enum { BONE_HEAD, BONE_PELVIS, BONE_SPINE1, BONE_SPINE2, BONE_SPINE3 };
/* CStudioModelRenderer and, from 40B0 on, CGameStudioModelRenderer */
typedef struct {
    void **vtbl;
    double m_clTime __attribute__((aligned(8)));   /* 08 */
    double m_clOldTime;
    int m_fDoInterp, m_fGaitEstimation, m_nFrameCount;   /* 18 */
    cvar_t *m_pCvarHiModels, *m_pCvarDeveloper, *m_pCvarDrawEntities;
    cl_entity_t *m_pCurrentEntity;              /* 30 */
    model_t *m_pRenderModel;
    player_info_t *m_pPlayerInfo;               /* 38 */
    int m_nPlayerIndex;
    float m_flGaitMovement;                     /* 40 */
    studiohdr_t *m_pStudioHeader;               /* 44 */
    void *m_pBodyPart, *m_pSubModel;
    int m_nTopColor, m_nBottomColor;            /* 50 */
    model_t *m_pChromeSprite;
    int m_nCachedBones;                         /* 5C */
    char m_nCachedBoneNames[MAXSTUDIOBONES][32];
    matrix3x4_t m_rgCachedBoneTransform[MAXSTUDIOBONES], m_rgCachedLightTransform[MAXSTUDIOBONES];   /* 1060 */
    float m_fSoftwareXScale, m_fSoftwareYScale;   /* 4060 */
    vec3_t m_vUp, m_vRight, m_vNormal, m_vRenderOrigin;   /* 4068 */
    int *m_pStudioModelCount, *m_pModelsDrawn;    /* 4098 */
    matrix3x4_t *m_protationmatrix, *m_paliastransform, *m_pbonetransform, *m_plighttransform;   /* 40A0 */
    int m_nPlayerGaitSequences[17];             /* 40B0 */
    bool_t m_bLocal;                            /* 40F4 */
    int m_boneIndex[BONE_COUNT];                /* 40F8 */
    bool_t m_bBonesCached;                      /* 410C */
    int m_iGasPuffSprite;                       /* 4110 */
} CGameStudioModelRenderer;
_Static_assert(__builtin_offsetof(CGameStudioModelRenderer, m_pStudioHeader) == 0x44 && __builtin_offsetof(CGameStudioModelRenderer, m_rgCachedBoneTransform) == 0x1060 && __builtin_offsetof(CGameStudioModelRenderer, m_protationmatrix) == 0x40A0 && __builtin_offsetof(CGameStudioModelRenderer, m_iGasPuffSprite) == 0x4110, "CGameStudioModelRenderer");
GLOBAL(CGameStudioModelRenderer, g_StudioRenderer);   /* 5693D0 */
static inline mstudioseqdesc_t *SequenceDesc(const studiohdr_t *hdr, int sequence) { return (mstudioseqdesc_t *)((byte *)hdr + hdr->seqindex) + sequence; }
#endif
