/* r_w25.h - the engine renderer, continued (agent w25): view set-up, scene, entities, surfaces.  Builds on r_w22.h. */
#ifndef R_W25_H
#define R_W25_H
#include "w25_test_redirect.h"
#include "r_w22.h"

#define GL_MODELVIEW 0x1700
#define GL_PROJECTION 0x1701
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_FRONT 0x0404
#define GL_BACK 0x0405
#define GL_MODELVIEW_MATRIX 0x0BA6
#define GL_PROJECTION_MATRIX 0x0BA7

typedef struct { int x, y, width, height; } vrect_t;
/* dev_overview's view (gDevOverview) */
typedef struct { vec3_t origin; float z_min, z_max, zoom; int rotated; } overview_t;

/* ---- globals of the original ---- */
GLOBAL(vrect_t, r_refdef_vrect);            /* 6E7A20 */
GLOBAL(int, glx);                           /* 6CE528 */
GLOBAL(int, gly);                           /* 6CE27C */
GLOBAL(int, envmap);                        /* 6E7ACC: rendering an environment map (gl_envmapsize square) */
GLOBAL(int, mirror);                        /* 6E7FA8 */
GLOBAL(mplane_t *, mirror_plane);           /* 6E7AB0 */
GLOBAL(float, r_projection_matrix[16]);     /* 6E87E0 */
GLOBAL(float, r_world_matrix[16]);          /* 6E7B60 */
GLOBAL(float, gWorldToScreen[16]);          /* 6E7B20: projection x world */
GLOBAL(float, gScreenToWorld[16]);          /* 6E87A0: its inverse */
GLOBAL(float, r_farclip);                   /* 6A9538: the perspective's far plane */
GLOBAL(overview_t, gDevOverview);           /* 7492A0 */
GLOBAL(int, cls_spectator);                 /* 78578C */
GLOBAL(cvar_t, gl_envmapsize);              /* 37758C */
GLOBAL(cvar_t, r_anamorphic);               /* 3773E8: 16:9 projection */
GLOBAL(cvar_t, dev_overview);               /* 371FF4 */
GLOBAL(cvar_t, gl_cull);                    /* 377438 */
GLOBAL(cvar_t, gl_flipmatrix);              /* 3775A0 */

GLOBAL(cvar_t, r_norefresh);                /* 377294 */
GLOBAL(cvar_t, r_speeds);                   /* 3772D0 */
GLOBAL(cvar_t, edgeAA);                     /* 37721C: Xbox edge antialiasing (a second, wireframe pass) */
GLOBAL(cvar_t, edgeAAShow);                 /* 377230: 1 hides, 2 shows the edges additively */
GLOBAL(int, r_edgeAA_allowed[2]);           /* 37A030: edgeAA is used only when both are 1 (video mode flags, not named yet) */
GLOBAL(int, r_onlyClientDraws);             /* 551998: set during the edge pass (name from the second chat) */
GLOBAL(int, g_bUserFogOn);                  /* 69DF9C */
GLOBAL(int, g_bClientDllCall);              /* 7D6D4C */
typedef struct { int version; void (*RenderMode)(int mode); } triangleapi_head_t;
GLOBAL(triangleapi_head_t, gTriAPI);           /* 3713F8: the engine's triangle API (RenderMode = 093D00) */
typedef void (*voidfunc_t)(void);
GLOBAL(voidfunc_t, cl_funcs_DrawNormalTriangles);   /* 7D6CF8: the client DLL's HUD_DrawNormalTriangles */
GLOBAL(int, mtexenabled);                   /* 377630 */
GLOBAL(int, gl_mtexable);                   /* 37778C */
GLOBAL(int, gl_texture0);                   /* 377790: TEXTURE0_SGIS */
GLOBAL(int, oldtarget);                     /* 3729B8 */
GLOBAL(int, currenttexture);                /* 372A24 */
GLOBAL(int, cnttextures[2]);                /* 372A28 */
typedef void (QGLAPI *qglSelectTextureSGIS_t)(int target);
GLOBAL(qglSelectTextureSGIS_t, qglSelectTextureSGIS);   /* 5519AC */
GLOBAL(byte, g_553ED8[1]);                 /* 553ED8: the sound manager (S_ExtraUpdate) */
extern unsigned int D3D__RenderState[];      /* 316FF8: the D3D library's render states (inline_d3d.h) */
#define D3D__RenderState_ZWRITEENABLE D3D__RenderState[64]   /* 3170F8: D3DRS_ZWRITEENABLE */
GLOBAL(int, c_brush_polys);                 /* 6E8824 */
GLOBAL(double, cl_oldtime);                 /* 74A298 */
GLOBAL(model_t *, r_worldentity_model);     /* 6E872C: r_worldentity.model */
GLOBAL(byte, g_frameTimer[0x1C]);           /* 552D08: a performance-counter timer (0C82E0 reads it) */
GLOBAL(float, g_frameTimerRate);            /* 371184 */
GLOBAL(int, r_frameSeq17);                  /* 55182C: elapsed time * rate, mod 17 */

#define MAX_VISEDICTS 512
GLOBAL(int, cl_numvisedicts);               /* 749D20 */
GLOBAL(cl_entity_t *, g_worldEntities[MAX_VISEDICTS]);   /* 785BC0: cl_visedicts */
GLOBAL(cl_entity_t *, r_currententity);     /* 6E7FA4: currententity */
GLOBAL(cl_entity_t *, cl_entities);         /* 551890 */
GLOBAL(int, cl_parsecount);                 /* 74A060 */
GLOBAL(int, cl_update_backup);              /* 371CF0 */
GLOBAL(byte, cl_frames[]);                  /* 74A2A0: frame_t (0x1B60 each), playerstate[] (entity_state_t) at +0x18 */
#define CL_FRAME_SIZE 0x1B60
#define CL_FRAME_PLAYERSTATE 0x18
typedef struct {
    int version;
    int (*StudioDrawModel)(int flags);
    int (*StudioDrawPlayer)(int flags, entity_state_t *pplayer);
} r_studio_interface_t;
GLOBAL(r_studio_interface_t *, pStudioAPI); /* 378C90: the client DLL's studio renderer */
GLOBAL(float, r_blend);                     /* 69DFA0 */
GLOBAL(vec3_t, r_entorigin);                /* 6E8770 */
#define kRenderNormal 0
#define MOVETYPE_FOLLOW 12
#define STUDIO_RENDER 1
#define STUDIO_EVENTS 2

GLOBAL(cvar_t, r_drawviewmodel);           /* 3772BC */
GLOBAL(cl_entity_t, cl_viewent);            /* 778A78: the view model */
GLOBAL(int, cl_viewentity);                 /* 778A64 */
GLOBAL(int, cl_stats_health);               /* 74A068 */
GLOBAL(int, cl_light_level);                /* 74A278 */
GLOBAL(float, cl_weaponstarttime);          /* 7791E0 */
GLOBAL(byte, cl_weaponsequence);            /* 7791E4 */
GLOBAL(int, cl_playernum);                  /* 771224 */
GLOBAL(byte, cl_playerinfo[]);              /* 7791F0: player_info_t (0x24C; topcolor at +170, bottomcolor at +174) */
#define PLAYERINFO_SIZE 0x24C
typedef int (*intfunc_t)(void);
GLOBAL(intfunc_t, cl_funcs_CL_IsThirdPerson);   /* 7D6CDC */
typedef struct { int ambientlight, shadelight; vec3_t color; float *plightvec; } alight_t;
GLOBAL(alight_t, r_viewlighting);           /* 6E7B00: the view model's lighting (alias models) */
#define GL_MODULATE_F 8448.0f

typedef struct { float fadeSpeed, fadeEnd, fadeTotalEnd, fadeReset; byte fader, fadeg, fadeb, fadealpha; int fadeFlags; } screenfade_t;
GLOBAL(screenfade_t, cl_sf);                /* 74A244: cl.sf, the screen fade */
#define FFADE_MODULATE 2
GLOBAL(int, g_iWhiteTexture);               /* 37A5B4 */
#define GL_SRC_COLOR 0x300
#define GL_ZERO 0

/* sprites (Xbox msprite_t: the frame table starts at +1C) */
typedef struct { int width, height; float up, down, left, right; int gl_texturenum; } mspriteframe_w25_t;
typedef struct { int type; mspriteframe_w25_t *frameptr; } mspriteframedesc_w25_t;
typedef struct {
    short type, texFormat;
    int maxwidth, maxheight, numframes;   /* 04, 08, 0C */
    int beamlength;                       /* 10 */
    void *cachespot;                      /* 14 */
    int _x18;
    mspriteframedesc_w25_t frames[1];     /* 1C */
} msprite_w25_t;
#define SPR_SINGLE 0
GLOBAL(float, gl_spriteblend_value);        /* 3774F8: gl_spriteblend.value */
enum { kRenderTransColor = 1, kRenderTransTexture, kRenderGlow, kRenderTransAlpha, kRenderTransAdd };
#define GL_GREATER 0x204
#define GL_ALPHA 0x1906
#define GL_REPLACE_F 7681.0f

/* alias models (Quake .mdl; the Xbox CS draws none, the code is still there) */
typedef struct { byte v[3]; byte lightnormalindex; } trivertx_t;
GLOBAL(float *, shadedots);                 /* 3771C8: r_avertexnormal_dots row for the yaw */
GLOBAL(float, r_aliasshadelight);                /* 6E7FBC: shadelight (gl_rmain.c's float) */
GLOBAL(int, lastposenum);                   /* 6E88A0 */
#define GL_TRIANGLE_STRIP 5
#define ALIAS_POSEVERTS 0x58                /* aliashdr_t offsets */
#define ALIAS_POSEDATA 0x5C
#define ALIAS_COMMANDS 0x60

/* ---- original functions called ---- */
void InvertMatrix(const float *in, float *out);   /* 066CB0 (eax = in, ebx = out): 4x4 inverse */
void D3D_UpdateViewProjInverse(void);             /* 094020 (second chat's range: D3D device's view x projection, inverted, into 553160) */

void V_RefApplyOverview(void *refdef);           /* 033C10 (ecx = &r_refdef) */
void R_MarkLeaves(void);                          /* 052380 */
void AddTEntity(cl_entity_t *e);                  /* 093340 (edi = e): sorted into the transparent list (R_AddTEntity is 093520, AppendTEntity) */
void R_DrawBrushModel(cl_entity_t *e);            /* 051900 */
void R_DrawSpriteModel(cl_entity_t *e);           /* 04C570 */
void R_SpriteColor(colorVec *color, cl_entity_t *e, int alpha);   /* 03B670 (esi = color, ecx = e) */
void R_GetSpriteAxes(cl_entity_t *e, int type, float *forward, float *right, float *up);   /* 03B3F0 (ecx = e, edi, edx, esi) */
void GL_SelectTexture(int target);                /* 046970 (esi = target) */
xreal VectorNormalize(float *v);                  /* 1BA870 (ecx = v; pm_math_w2.c) */
void R_DrawWorld(void);                           /* 0521B0 */
int V_FadeAlpha(void);                            /* 0B6630 */
void GL_Bind(int texnum);                         /* 046900 (ecx = texnum; gl_draw_w16.c) */
void R_DrawAliasModel(cl_entity_t *e);            /* 04CBD0 */
xreal Length(const float *v);                     /* 1BA770 (eax = v; pm_math_w2.c) */
void R_DrawEntitiesOnList(void);                  /* 04D0D0 */
void R_DrawViewModel(void);                       /* 04D300 */
void R_PreDrawViewModel(void);                    /* 04D650 */
void R_PolyBlend(void);                           /* 04D860 */
void R_DrawParticles(void);                       /* 0865D0 */
void R_RenderFinalFog(void);                      /* 093980 (second chat's range) */
void R_DrawTEntitiesOnList(int onlyClientDraws);  /* 093600 (second chat's range) */
void S_ExtraUpdate(void *soundmgr);               /* 1045B0 (XACT side, stdcall: the sound manager's update) */
void D3DDevice_SetRenderState_EdgeAntiAlias(int value);   /* 303900 (D3D8 library, stdcall) */
void D3DDevice_SetRenderState_Simple(int method, int value);   /* 3042E0 (D3D8 library, ecx = push-buffer method, edx = value) */
xreal Timer_GetSeconds(void *timer);              /* 0C82E0 (esi = timer; result on the x87 stack) */
void Sys_Error(const char *fmt, ...);             /* 0AC090 */
double Sys_FloatTime(void);                       /* 0AC240 */
void Con_Printf(const char *fmt, ...);            /* 040790 */

/* ---- this module ---- */
void R_SetupGL(void);
void R_RenderScene(void);
void R_RenderView(void);
void R_PolyBlend(void);
void GL_DrawAliasFrame(byte *paliashdr, int posenum);

/* GL_SelectTexture and GL_DisableMultitexture as the renderer inlines them */
static inline void GL_SelectTexture_inline(int target)
{
    if (!gl_mtexable)
        return;
    qglSelectTextureSGIS(target);
    if (target == oldtarget)
        return;
    cnttextures[oldtarget - gl_texture0] = currenttexture;
    currenttexture = cnttextures[target - gl_texture0];
    oldtarget = target;
}
static inline void GL_DisableMultitexture_inline(void)
{
    if (mtexenabled) {
        qglDisable(GL_TEXTURE_2D);
        GL_SelectTexture_inline(gl_texture0);
        mtexenabled = 0;
    }
}
#endif
