/* r_w48.h - the engine renderer, continued (agent w48): the engine's client studio renderer (r_studio.c), gl_draw /
 * gl_rmain leftovers, QGL_Init.  Builds on r_w45.h and r_studio_w16.h. */
#ifndef R_W48_H
#define R_W48_H
#include "w48_test_redirect.h"
#include "r_w45.h"
#include "r_studio_w16.h"

GLOBAL(int, r_dointerp);                    /* 378AC4 (w26.h) */
#define MOVETYPE_STEP 4
#define STUDIO_LX 0x40
#define STUDIO_LY 0x80
#define STUDIO_LZ 0x100
#define STUDIO_LOOPING 1
/* Xbox additions to cl_entity_t (its bytes 0x730..0x74B): the box around the hit boxes, set by R_StudioCalcHitboxBounds */
#define ENT_HITBOX_MINS(e) ((float *)((byte *)(e) + 0x730))
#define ENT_HITBOX_MAXS(e) ((float *)((byte *)(e) + 0x73C))
#define ENT_HITBOX_VALID(e) (*(int *)((byte *)(e) + 0x748))

int strcmp(const char *a, const char *b);
void R_StudioFxTransform(byte *ent, float transform[3][4]);  /* 03B2A0 (ecx = ent, eax = transform; cl_tent_w41.c) */
GLOBAL(model_t *, r_model);                 /* 4D2F64: the model being drawn (m_pRenderModel) */
typedef struct {                            /* player_info_t (cl_w21.h), 0x24C (w52: more fields) */
    byte _x0[0x130];
    char model[64];                         /* 130 */
    int topcolor, bottomcolor;              /* 170 */
    int renderframe;                        /* 178 */
    int gaitsequence;                       /* 17C */
    float gaitframe, gaityaw;               /* 180 */
    vec3_t prevgaitorigin;                  /* 188 */
    byte _x194[0x24C - 0x194];
} w48_player_info_t;
GLOBAL(w48_player_info_t *, r_playerinfo);  /* 4C2F30: m_pPlayerInfo (NULL but for players) */
GLOBAL(matrix3x4_t, lighttransform[MAXSTUDIOBONES]);   /* 6A0820 */
/* R_StudioSetupBones' static bone sets */
GLOBAL(vec3_t, sb_pos[MAXSTUDIOBONES]);     /* 4A42A0 */
GLOBAL(vec4_t, sb_q[MAXSTUDIOBONES]);       /* 4C1D28 */
GLOBAL(vec3_t, sb_pos2[MAXSTUDIOBONES]);    /* 4D3768 */
GLOBAL(vec4_t, sb_q2[MAXSTUDIOBONES]);      /* 4DAD68 */
GLOBAL(vec3_t, sb_pos3[MAXSTUDIOBONES]);    /* 4C2F38 */
GLOBAL(vec4_t, sb_q3[MAXSTUDIOBONES]);      /* 4D2F68 */
GLOBAL(vec3_t, sb_pos4[MAXSTUDIOBONES]);    /* 4C0CD8 */
GLOBAL(vec4_t, sb_q4[MAXSTUDIOBONES]);      /* 4C2528 */
GLOBAL(vec3_t, sb_pos1b[MAXSTUDIOBONES]);   /* 49F698 */
GLOBAL(vec4_t, sb_q1b[MAXSTUDIOBONES]);     /* 4BEAD8 */
/* R_StudioSaveBones' cache of the last model's bones (for MOVETYPE_FOLLOW models: R_StudioMergeBones) */
GLOBAL(int, nCachedBones);                  /* 6A61D0 */
GLOBAL(char, nCachedBoneNames[MAXSTUDIOBONES][32]);   /* 69F800 */
GLOBAL(matrix3x4_t, rgCachedBoneTransform[MAXSTUDIOBONES]);    /* 6A2040 */
GLOBAL(matrix3x4_t, rgCachedLightTransform[MAXSTUDIOBONES]);   /* 69E000 */
GLOBAL(vec3_t, mb_pos[MAXSTUDIOBONES]);     /* 4CA958: R_StudioMergeBones' statics */
GLOBAL(vec4_t, mb_q[MAXSTUDIOBONES]);       /* 4D9F68 */
void *memcpy(void *d, const void *s, unsigned int n);
/* lighting (globals_c22.ld; w52: the second chat swapped its names to GoldSrc's meaning after w48, the w48 C follows):
 * r_ambientlight is the base illumination, r_shadelight the directional part */
GLOBAL(float, r_ambientlight);              /* 6A384C (globals_c22.ld) */
GLOBAL(float, r_shadelight);                /* 69DFC0 (globals_c22.ld) */
GLOBAL(vec3_t, r_plightvec);                /* 6E7AE0 (globals_c22.ld): the light direction (also of bone -1) */
GLOBAL(vec3_t, r_blightvec[MAXSTUDIOBONES]);   /* 6A5B80: the light direction in each bone's space */
GLOBAL(float, v_lambert1);                  /* 37A11C: the hemispherical lighting wrap (v_lambert) */
GLOBAL(int, lightgammatable[1024]);         /* 5E4340 (globals_w20.ld; w52: was named lineargammatable, which is 5E5340) */
GLOBAL(model_t *, cl_sprite_white);         /* 748728: sprites/white.spr */
GLOBAL(float, hullcolor[8][3]);             /* 378B70: hit box colours by group */
GLOBAL(int, boxpnt[6][4]);                  /* 378B10: the corners of the six box faces */
/* frndint + fistp of a float (the original's rounding of illum * 4) */
static inline int w48_rint(float x)
{
#if defined(__i386__)
    int i;
    __asm__("fistpl %0" : "=m"(i) : "t"(x) : "st");
    return i;
#else
    return (int)__builtin_lrintf(x);
#endif
}
#define MAXLOCALLIGHTS 3
GLOBAL(int, numlights);                     /* 6A3844 (globals_c22.ld) */
GLOBAL(const float *, locallight[MAXLOCALLIGHTS]);   /* 69DFD0 (globals_c22.ld): dlight_t *, only the origin is used */
GLOBAL(int, r_smodels_total);               /* 6A79E0: studio models drawn so far (the per-bone caches' age) */
GLOBAL(int, lightbonecache[MAXSTUDIOBONES]);   /* 4C2D30: r_smodels_total when lightbonepos[bone] was made */
GLOBAL(vec3_t, lightbonepos[MAXSTUDIOBONES][MAXLOCALLIGHTS]);   /* 4BF2D8: the local lights in each bone's space */
GLOBAL(vec3_t, g_chromeup[MAXSTUDIOBONES]);    /* 49FC98 */
GLOBAL(vec3_t, g_chromeright[MAXSTUDIOBONES]); /* 4DA768 */
xreal VectorNormalize(float *v);            /* 1BA870 (ecx = v; pm_math_w2.c) */
model_t *Mod_FindName(const char *name, int trackCRC);        /* 048E40 (eax = name; model_w10.c) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC); /* 048F30 (eax = mod; model_w10.c) */
void *Cache_Check(cache_user_t *c);                            /* 0C9080 */
void GL_Bind(int texnum);                                      /* 046900 (ecx = texnum; gl_draw_w16.c) */
GLOBAL(int, g_ForcedFaceFlags);             /* 69DFC4 (globals_c22.ld): 2 = no texture binds */
GLOBAL(vec3_t, r_colormix);                 /* 69DFE0 (globals_c22.ld): the light colour */
GLOBAL(int, r_lightcolorfixed[3]);          /* 69DFB0: colour * 49407 & 0xFF00 */
GLOBAL(int, r_lightcolorint[3]);            /* 6A3890: colour * 255 */
typedef struct { char name[64]; int nummodels, base, modelindex; } w48_mstudiobodyparts_t;   /* 0x4C */
GLOBAL(w48_mstudiobodyparts_t *, r_pbodypart);   /* 4D2F60 (globals_c22.ld) */
/* the rest of the engine's studio renderer (second chat's range 0x090000+, not decompiled here) */
void R_StudioCalcAttachments(void);         /* 090B10 */
void R_StudioClientEvents(void);            /* 090BE0 */
void R_StudioEntityLight(alight_t *plight); /* 0907C0 */
void R_StudioRenderModel(void);             /* 090D50 */
GLOBAL(int, r_amodels_drawn);               /* 6A6180 */
GLOBAL(int, r_topcolor);                    /* 4CCF5C */
GLOBAL(int, r_bottomcolor);                 /* 4C7548 */
#define kRenderFxDeadPlayer 17

/* ---- this module ---- */
void R_StudioSetUpTransform(void);                           /* 08C590 */
xreal R_StudioEstimateInterpolant(void);                     /* 08C7A0 */
void R_StudioCalcRotations(float (*pos)[3], float (*q)[4], mstudioseqdesc_t *pseqdesc, mstudioanim_t *panim,
                           float f);                         /* 08C800 (eax = panim) */
xreal R_StudioEstimateFrame(mstudioseqdesc_t *pseqdesc);     /* 08C9F0 (ecx = pseqdesc) */
xreal CL_StudioEstimateFrame(cl_entity_t *ent);              /* 08CAF0 (eax = ent) */
void R_StudioSetupBonesClient(void);                         /* 08CB50 */
void R_StudioSaveBones(void);                                /* 08D1A0 */
void R_StudioMergeBones(model_t *psubmodel);                 /* 08D310 */
void R_StudioDrawHulls(void);                                /* 08D600 */
void R_StudioCalcHitboxBounds(void);                         /* 08D920 */
void R_StudioDrawAbsBBox(void);                              /* 08DDD0 */
void R_StudioDrawBones(void);                                /* 08E060 (w52) */
void R_LightStrength(int bone, const float *vert, float (*light)[4]);   /* 08E7A0 (edi = bone) */
void R_StudioSetupChrome(int *pchrome, int bone, const float *normal);  /* 08EAE0 (eax = bone, edi = normal) */
studiohdr_full_t *R_LoadTextures(model_t *psubmodel);        /* 08ED70 (ecx = psubmodel) */
void R_StudioSetupSkin(studiohdr_full_t *ptexturehdr, int index);   /* 08EEA0 */
void R_StudioSetupLighting(alight_t *plighting);             /* 08EED0 */
void R_StudioSetupModel(int bodypart);                       /* 08F050 (eax = bodypart) */
int R_StudioDrawModelEngine(int flags);                            /* 08F0A0 */
int R_StudioDrawPlayerEngine(int flags, entity_state_t *pplayer);  /* 08F830 */
void R_StudioDynamicLightEngine(cl_entity_t *ent, alight_t *plight);   /* 08FDA0 (GoldSrc R_StudioDynamicLight; the second chat
                                             * gave that name to 0907C0, GoldSrc's R_StudioEntityLight) */
#endif
