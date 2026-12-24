/* sv_studio_w16.c - the studio hulls of entities for the server's traces (GoldSrc r_studio.c / sv_world.c),
 * 0x08BA20-0x08BD40, agent w16.  Uses w1's edict layout (sv_world_w1.h). */
#ifdef XREAL_X87
#pragma GCC optimize("excess-precision=standard")
#endif
#include "sv_world_w1.h"
#include "plat_svt.h"
#include "engine_w4.h"
#include "w16_test_redirect.h"
#include "studio_w16.h"

#define STUDIO_TRACE_HITBOX 0x200   /* model flags */
#define FTRACE_SIMPLEBOX 1
#define GT_CSTRIKE 1

GLOBAL(vec3_t, vec3_origin);                    /* 551DFC */
GLOBAL(float, sv_clienttrace_value);            /* 379760: sv_clienttrace.value */
GLOBAL(int, g_eGameType);                       /* 551F64 */
GLOBAL(model_t *, sv_models[512]);              /* 620110: sv.models */
GLOBAL(globalvars_t, gGlobalVariables);        /* 63B000 */
GLOBAL(studiohdr_full_t *, pstudiohdr);         /* 4C12D8 */
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_EXTERN(pstudiohdr);
#define pstudiohdr SVT_SEL(pstudiohdr)
#endif

void *Mod_Extradata(model_t *mod);              /* 048D60 */
hull_t *SV_HullForEntity(edict_t *ent, const float *mins, const float *maxs, float *offset);   /* 0B74B0 (ecx, stack, edi, eax) */
hull_t *Mod_HullForStudio(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                          const float *size, const byte *pcontroller, const byte *pblending, int *pNumHulls,
                          const edict_t *pEdict, int bSkipShield);
void R_StudioPlayerBlend(mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch);
hull_t *SV_HullForStudioModel(edict_t *ent, const float *mins, const float *maxs, float *offset, int *pNumHulls);

/* 08BA20: R_StudioPlayerBlend (esi = seqdesc, ebx = pBlend, edi = pPitch): the blend of a player's aim pitch; what
 * the blend cannot cover stays in the pitch */
void R_StudioPlayerBlend(mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch)
{
    float blend;
    *pBlend = Q_ftol((xreal)*pPitch * 3.0f);
    blend = *pBlend;
    if (blend < pseqdesc->blendstart[0]) {
        *pPitch = *pPitch - (xreal)pseqdesc->blendstart[0] * (1.0 / 3.0);
        *pBlend = 0;
    } else if (blend > pseqdesc->blendend[0]) {
        *pPitch = *pPitch - (xreal)pseqdesc->blendend[0] * (1.0 / 3.0);
        *pBlend = 255;
    } else if ((xreal)pseqdesc->blendend[0] - pseqdesc->blendstart[0] < 0.1) {   /* a .qc error */
        *pBlend = 127;
        *pPitch = 0;
    } else {
        *pBlend = Q_ftol(((xreal)blend - pseqdesc->blendstart[0]) * 255.0f / ((xreal)pseqdesc->blendend[0] - pseqdesc->blendstart[0]));
        *pPitch = 0;
    }
}

/* 08BAE0: SV_HullForStudioModel (ecx = maxs, edx = mins, eax = offset; ent, pNumHulls on the stack): hit box hulls for
 * point traces against studio models that trace hit boxes, and for clients when sv_clienttrace is set; a plain box
 * hull otherwise.  In Counter-Strike, the shield's hit box of a player holding one (gamestate 1) is left out. */
hull_t *SV_HullForStudioModel(edict_t *ent, const float *mins, const float *maxs, float *offset, int *pNumHulls)
{
    xreal factor = 0.5f;
    vec3_t size, angles;
    int useComplexHull = 0, bSkipShield = 0, i, iBlend;
    byte controller[4], blending[2];
    model_t *pModel;

    size[0] = maxs[0] - mins[0];
    size[1] = maxs[1] - mins[1];
    size[2] = maxs[2] - mins[2];
    for (i = 0; i < 3; i++)
        if (vec3_origin[i] != size[i]) break;
    if (i == 3 && !(gGlobalVariables.trace_flags & FTRACE_SIMPLEBOX)) {
        useComplexHull = 1;
        if (ent->v.flags & FL_CLIENT) {
            if (sv_clienttrace_value == 0.0f) useComplexHull = 0;
            else {
                size[2] = size[1] = size[0] = 1.0f;
                factor = sv_clienttrace_value * 0.5;
            }
        }
    }
    if (ent->v.gamestate == 1 && g_eGameType == GT_CSTRIKE) bSkipShield = 1;

    pModel = sv_models[ent->v.modelindex];
    if (!(pModel->flags & STUDIO_TRACE_HITBOX) && !useComplexHull) {
        *pNumHulls = 1;
        return SV_HullForEntity(ent, mins, maxs, offset);
    }
    size[0] = size[0] * factor;
    offset[0] = offset[1] = offset[2] = 0;
    size[1] = size[1] * factor;
    size[2] = size[2] * factor;
    if (!(ent->v.flags & FL_CLIENT))
        return Mod_HullForStudio(pModel, ent->v.frame, ent->v.sequence, ent->v.angles, ent->v.origin, size,
                                 ent->v.controller, ent->v.blending, pNumHulls, ent, bSkipShield);

    pstudiohdr = Mod_Extradata(sv_models[ent->v.modelindex]);
    for (i = 0; i < 3; i++) ((int *)angles)[i] = ((int *)ent->v.angles)[i];
    R_StudioPlayerBlend((mstudioseqdesc_t *)((byte *)pstudiohdr + pstudiohdr->seqindex) + ent->v.sequence, &iBlend, angles);
    controller[0] = controller[1] = controller[2] = controller[3] = 0x7F;
    blending[0] = (byte)iBlend;
    blending[1] = 0;
    return Mod_HullForStudio(sv_models[ent->v.modelindex], ent->v.frame, ent->v.sequence, angles, ent->v.origin, size,
                             controller, blending, pNumHulls, ent, bSkipShield);
}

typedef struct {
    int version;
    void (*SV_StudioSetupBones)(model_t *pModel, float frame, int sequence, const float *angles, const float *origin,
                                const byte *pcontroller, const byte *pblending, int iBone, const edict_t *pEdict);
} sv_blending_interface_t;
GLOBAL(sv_blending_interface_t *, g_pSvBlendingAPI);    /* 378CAC */
GLOBAL(float, bonetransform[128][3][4]);                /* 6A61E0 */
#ifdef PLATFORM_VITA                 /* the server thread's own copies (src/common/plat_svt_split.h, docs/server_thread.md 10) */
#include "plat_svt_split.h"
SVT_SPLIT_EXTERN(bonetransform);
#define bonetransform SVT_SEL(bonetransform)
#endif
void VectorTransform(const float *in1, const float in2[3][4], float *out);   /* 067780 (ecx, eax, edx) */
void GetBonePosition(edict_t *pEdict, int iBone, float *rgflOrigin, float *rgflAngles);
void GetAttachment(edict_t *pEdict, int iAttachment, float *rgflOrigin, float *rgflAngles);

/* 08BD40: GetBonePosition (engine function for the game DLL; Mod_Extradata inlined): the world position of a bone */
void GetBonePosition(edict_t *pEdict, int iBone, float *rgflOrigin, float *rgflAngles)
{
    pstudiohdr = Mod_Extradata(sv_models[pEdict->v.modelindex]);
    g_pSvBlendingAPI->SV_StudioSetupBones(sv_models[pEdict->v.modelindex], pEdict->v.frame, pEdict->v.sequence,
                                          pEdict->v.angles, pEdict->v.origin, pEdict->v.controller, pEdict->v.blending,
                                          iBone, pEdict);
    if (rgflOrigin) {
        rgflOrigin[0] = bonetransform[iBone][0][3];
        rgflOrigin[1] = bonetransform[iBone][1][3];
        rgflOrigin[2] = bonetransform[iBone][2][3];
    }
}

/* 08BE20: GetAttachment (engine function for the game DLL; Mod_Extradata inlined): the world position of an
 * attachment, with the bones set up for the entity's angles with the pitch negated */
void GetAttachment(edict_t *pEdict, int iAttachment, float *rgflOrigin, float *rgflAngles)
{
    vec3_t angles;
    studiohdr_full_t *hdr = Mod_Extradata(sv_models[pEdict->v.modelindex]);
    mstudioattachment_t *pattachment = (mstudioattachment_t *)((byte *)hdr + hdr->attachmentindex) + iAttachment;
    pstudiohdr = hdr;
    angles[0] = -pEdict->v.angles[0];
    ((int *)angles)[1] = ((int *)pEdict->v.angles)[1];
    ((int *)angles)[2] = ((int *)pEdict->v.angles)[2];
    g_pSvBlendingAPI->SV_StudioSetupBones(sv_models[pEdict->v.modelindex], pEdict->v.frame, pEdict->v.sequence, angles,
                                          pEdict->v.origin, pEdict->v.controller, pEdict->v.blending, pattachment->bone,
                                          pEdict);
    if (rgflOrigin) VectorTransform(pattachment->org, bonetransform[pattachment->bone], rgflOrigin);
}
