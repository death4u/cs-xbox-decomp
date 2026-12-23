/* r_w52.h - the engine renderer, continued (agent w52): the engine's player studio drawing (gait, R_StudioDrawPlayer),
 * dynamic light, gl_draw / gl_rmain leftovers.  Builds on r_w48.h. */
#ifndef R_W52_H
#define R_W52_H
#include "r_w48.h"
#include "w52_test_redirect.h"

#if defined(__i386__)
static inline xreal w52_atan2(xreal y, xreal x) { xreal r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
#else
double atan2(double, double);
#define w52_atan2 atan2
#endif
GLOBAL(float, r_gaitmovement);              /* 4C2D28: m_flGaitMovement */
GLOBAL(cvar_t, developer);                  /* 377DC0 (globals_w14.ld) */
GLOBAL(cvar_t, cv_cl_himodels);             /* 371A14 (globals_w30.ld) */
GLOBAL(cvar_t, cv_cl_gaitestimation);       /* 371A28 (globals_w30.ld) */
GLOBAL(byte, cl_playerinfo[]);              /* 7791F0: cl.players[] (player_info_t, 0x24C) */
#define W52_PLAYERINFO(i) ((w48_player_info_t *)(cl_playerinfo + 0x24C * (i)))
void R_StudioPlayerBlend(mstudioseqdesc_t *pseqdesc, int *pBlend, float *pPitch);   /* 08BA20 (esi, ebx, edi; sv_studio_w16.c) */
void *Mod_Extradata(model_t *mod);          /* 048D60 */
model_t *CL_GetModelByIndex(int index);     /* 02C200 (edi = index) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);   /* 048F30 (eax = mod) */

GLOBAL(int, r_playerindex);                 /* 4C7144: m_nPlayerIndex */
typedef struct { char name[260], modelname[260]; model_t *model; } w52_player_model_t;   /* player_model_t (r_studio_c2.h), 0x20C */
GLOBAL(w52_player_model_t, DM_PlayerState[]);   /* 6A38A0 (globals_c21.ld) */
GLOBAL(int, cl_maxclients);                 /* 778A5C */
int Q_strcmp(const char *s1, const char *s2);   /* 03DBD0 (ecx, edx; common_w20.c) */
void Q_memcpy(void *dest, const void *src, int count);   /* 03DAA0 (eax, ecx, edx) */
int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 */
int Host_IsSinglePlayerGame(void);          /* 05D790 */
/* R_StudioDynamicLightEngine */
GLOBAL(cvar_t, r_fullbright);               /* 3772E4 */
GLOBAL(cvar_t, v_direct);                   /* 37A1D4 (globals_w14.ld) */
GLOBAL(cvar_t, cv_brighten_minrange);       /* 380A20 (globals_w30.ld) */
GLOBAL(cvar_t, cv_brighten_maxrange);       /* 380A34 */
GLOBAL(cvar_t, cv_brighten_ambient);        /* 380A48 */
GLOBAL(cvar_t, cv_brighten_shade);          /* 380A5C */
GLOBAL(cvar_t, cv_brighten_maxambient);     /* 380A70 */
GLOBAL(cvar_t, cv_brighten_maxshade);       /* 380A84 */
GLOBAL(cvar_t, cv_brighten);                /* 380A98 */
GLOBAL(vec3_t, v_origin);                   /* 56D69C (globals_c21.ld): the view origin */
GLOBAL(model_t *, cl_worldmodel);           /* 778A68 */
typedef struct { float skycolor[3], skyvec[3]; } w52_movevars_sky_t;
GLOBAL(w52_movevars_sky_t, w52_movevars_sky);   /* 6A956C: movevars.skycolor_r .. skyvec_z */
msurface_t *SurfaceAtPoint(model_t *pModel, mnode_t *node, const float *start, const float *end);   /* 0770C0 */
RETAGG colorVec R_LightVec(const vec3_t start, const vec3_t end);   /* 04BE50 (edi = result) */
#define STUDIO_FORCESKYLIGHT 0x400          /* model flags (Xbox) */
#define STUDIO_AMBIENTLIGHT 0x100
#define SURF_DRAWSKY 4
#define EF_INVLIGHT 0x10
#define kRenderFxLightMultiplier 21

/* gl_draw.c sprites */
#ifndef GL_SCISSOR_TEST
#define GL_SCISSOR_TEST 0x0C11
#endif
#ifndef GL_TEXTURE_ENV_MODE
#define GL_TEXTURE_ENV_MODE 0x2200
#endif
void GL_Bind(int texnum);                   /* 046900 (ecx = texnum) */
GLOBAL(float, gl_spriteblend_value);        /* 3774F8: gl_spriteblend.value */

/* gl_rmisc.c */
GLOBAL(byte, dottexture[8][8]);             /* 3775F0: the particle dot */
GLOBAL(int, gl_texture_filter);             /* 3729B4 (model_w10.h) */
GLOBAL(int, xpr_numtextures);               /* 377788 (model_w10.h): texture_extension_number */
void R_RenderView(void);                    /* 04EF00 (gl_rview_w25.c) */
void R_Envmap_f(void);                      /* 04F330 (not in the function list, not decompiled) */
void R_ReadPointFile_f(void);               /* 083220 (not in the function list, not decompiled) */
void GL_Dump_f(void);                       /* 04F060 (not in the function list, not decompiled) */
int GL_LoadTexture(const char *identifier, int textureType, int width, int height, byte *data, int mipmap, int iType,
                   byte *pPal, int filter); /* 048880 */
void Con_Printf(const char *fmt, ...);      /* 040790 */
double Sys_FloatTime(void);                 /* 0AC240 */
void R_DecalShoot_(texture_t *ptexture, int index, int entity, int modelIndex, float *position, int flags);   /* 053A70 (ebx, eax) */
#ifndef GL_FRONT
#define GL_FRONT 0x404
#define GL_BACK 0x405
#endif

/* gl_warp.c sky box (Quake 2) */
GLOBAL(int, c_sky);                         /* 6CE0FC: sky polygons this frame */
GLOBAL(float, skymins[2][6]);               /* 6CE100 */
GLOBAL(float, skymaxs[2][6]);               /* 6CE140 */
GLOBAL(float, skyclip[6][3]);               /* 377BD8 */
GLOBAL(int, st_to_vec[6][3]);               /* 377C20 */
GLOBAL(int, vec_to_st[6][3]);               /* 377C68 */
GLOBAL(int, skytexorder[6]);                /* 377CB0: skytexnums index of each side */
GLOBAL(int, skyaxis[6]);                    /* 377CC8: the side's axis (1..3, negative: the - side) */
GLOBAL(int, bFogSkybox);                    /* 378CB0 (globals_c21.ld) */
void GL_SelectTexture(int target);          /* 046970 (esi = target) */
void Sys_Error(const char *fmt, ...);       /* 0AC090 */
#ifndef GL_FOG
#define GL_FOG 0x0B60
#endif
#define MAX_CLIP_VERTS 64

#define STUDIO_RENDER 1
#define STUDIO_EVENTS 2

/* ---- this module ---- */
void DrawSkyPolygon(int nump, float *vecs);  /* 058200 (edx = nump, eax = vecs) */
void ClipSkyPolygon(int nump, float *vecs, int stage);   /* 0584A0 */
void R_DrawSkyChain(msurface_t *s);         /* 058970 (ecx = s) */
void R_ClearSkyBox(void);                   /* 058A40 */
void MakeSkyVec(float s, float t, int axis);   /* 058B40 (ecx = axis) */
void R_DrawSkyBox(void);                    /* 058D10 */
void Mod_BuildSpriteFromFrames(model_t *mod, byte *data, int nx, int ny);   /* 04E5D0 */
model_t *Mod_LoadMapImage(const char *name);  /* 04E810 */
void R_DrawAliasModel(cl_entity_t *e);      /* 04CBD0 */
void R_InitEmptyTexture(void);              /* 04F1C0 */
void R_InitParticleTexture(void);           /* 04F250 */
void R_TimeRefresh_f(void);                 /* 04FA70 */
void R_CustomDecalShoot(texture_t *ptexture, int playernum, int entity, int modelIndex, float *position, int flags);
                                            /* 053FE0 (ebx = entity, ecx = position, eax = flags) */
void AdjustSubRect(mspriteframe_t *pFrame, float *pfLeft, float *pfRight, float *pfTop, float *pfBottom, int *pw, int *ph,
                   const w42_wrect_t *prcSubRect);           /* 0473A0 (edi = pFrame, ebx = ph, eax = prcSubRect) */
void Draw_SpriteFrame(mspriteframe_t *pFrame, const w42_wrect_t *prcSubRect, int x, int y);   /* 047470 (ecx, eax) */
void Draw_SpriteFrameHoles(mspriteframe_t *pFrame, int x, int y, const w42_wrect_t *prcSubRect);   /* 047600 */
void Draw_SpriteFrameGeneric(mspriteframe_t *pFrame, int width, int height, int x, int y, const w42_wrect_t *prcSubRect,
                             int src, int dst);              /* 047670 (esi, eax, ecx) */
void R_StudioEstimateGait(entity_state_t *pplayer);           /* 08F310 (edx = pplayer) */
void R_StudioProcessGait(entity_state_t *pplayer);            /* 08F570 */
int R_StudioWeaponHasAttachments(entity_state_t *pplayer);    /* 08F800 (eax = pplayer) */
#endif
