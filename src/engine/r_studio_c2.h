#ifndef R_STUDIO_C2_H
#define R_STUDIO_C2_H
/* r_studio_c2.h: the client side of the engine's studio model renderer (gl_studio.c / r_studio.c: 0x0907C0-0x093160), the list of
 * transparent entities and the triangle API (tri.c).  The structures of the model files and of Direct3D come from studio_mesh_c2.h. */
#include "studio_mesh_c2.h"
#include "qgl_c2.h"
#include "xmath_c2.h"
#ifdef DECOMP_TEST
#define FSCALL __attribute__((thiscall))
#else
#define FSCALL
#endif

/* ---- OpenGL: constants and the functions that qgl_c2.h does not have */
enum {
    GL_TRIANGLE_STRIP = 5, GL_TRIANGLE_FAN = 6, GL_ONE = 1, GL_FRONT = 0x404, GL_CULL_FACE = 0xB44, GL_FOG = 0xB60,
    GL_FOG_DENSITY = 0xB62, GL_FOG_START, GL_FOG_END, GL_FOG_MODE, GL_FOG_COLOR, GL_BLEND = 0xBE2, GL_PERSPECTIVE_CORRECTION_HINT = 0xC50, GL_FOG_HINT = 0xC54,
    GL_FASTEST = 0x1101, GL_NICEST, GL_ALPHA = 0x1906, GL_FLAT = 0x1D00, GL_SMOOTH, GL_EXP2 = 0x801, GL_GREATER = 0x204, GL_NOTEQUAL,
    GL_REPLACE = 0x1E01, GL_TEXTURE_ENV_MODE = 0x2200, GL_TEXTURE_ENV = 0x2300, GL_MODULATE = 0x2100
};
typedef void (*callback_t)(void); typedef void (APIENTRY *qglVoid_t)(void); typedef void (APIENTRY *qglInt_t)(int); typedef void (APIENTRY *qglInt2_t)(int, int);
typedef void (APIENTRY *qglIntFloat_t)(int, float); typedef void (APIENTRY *qglIntFloats_t)(int, float *);
typedef void (APIENTRY *qglVertex3f_t)(float x, float y, float z); typedef void (APIENTRY *qglVertex3fv_t)(const float *v);
typedef void (APIENTRY *qglTexCoord2f_t)(float s, float t); typedef void (APIENTRY *qglColor4ub_t)(byte r, byte g, byte b, byte a);
typedef void (APIENTRY *qglTexEnvf_t)(int target, int name, float value); typedef void (APIENTRY *qglTexEnvi_t)(int target, int name, int value);
GLOBAL(qglVoid_t, qglPushMatrix); GLOBAL(qglVoid_t, qglPopMatrix); GLOBAL(qglVoid_t, qglEnd);          /* 6A88C0, 6A8CA8, 6A8990 */
GLOBAL(qglInt_t, qglBegin); GLOBAL(qglInt_t, qglShadeModel); GLOBAL(qglInt_t, qglDepthMask); GLOBAL(qglInt_t, qglCullFace);   /* 6A8C6C, 6A8534, 6A8898, 6A8BF0 */
GLOBAL(qglInt2_t, qglHint); GLOBAL(qglInt2_t, qglFogi);                         /* 6A8B54, 6A8800 */
GLOBAL(qglIntFloat_t, qglFogf); GLOBAL(qglIntFloat_t, qglAlphaFunc);            /* 6A8E24, 6A8BA4 */
GLOBAL(qglIntFloats_t, qglFogfv); GLOBAL(qglIntFloats_t, qglGetFloatv);         /* 6A863C, 6A8F08 */
GLOBAL(qglVertex3f_t, qglVertex3f); GLOBAL(qglVertex3fv_t, qglVertex3fv);       /* 6A85F0, 6A86C4 */
GLOBAL(qglTexCoord2f_t, qglTexCoord2f); GLOBAL(qglColor4ub_t, qglColor4ub);     /* 6A8870, 6A8670 */
GLOBAL(qglTexEnvf_t, qglTexEnvf); GLOBAL(qglTexEnvi_t, qglTexEnvi);             /* 6A8608, 6A8B24 */
static inline void GL_TexEnvMode(int mode) { qglTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, mode); }

/* ---- client state */
enum { RM_NORMAL, RM_TRANS_COLOR, RM_TRANS_TEXTURE, RM_GLOW, RM_TRANS_ALPHA, RM_TRANS_ADD };   /* as kRenderNormal ... */
enum { FX_NONE = 0, FX_NO_DISSIPATION = 14, FX_GLOW_SHELL = 19 };
enum { MODEL_BRUSH, MODEL_SPRITE, MODEL_ALIAS, MODEL_STUDIO };    /* model_t.type */
#define MOVETYPE_FOLLOW 12
#define EF_MUZZLEFLASH 2
typedef struct {                                /* cl.players[]: player_info_t of the engine; the client DLL's has only the end */
    int userid; char userinfo[256], name[32];
    int spectator, ping, packet_loss;           /* 124 */
    char model[64];                             /* 130 */
    int topcolor, bottomcolor;                  /* 170 */
    byte _x178[0x24C - 0x178];
} clplayer_t;
_Static_assert(sizeof(clplayer_t) == 0x24C && __builtin_offsetof(clplayer_t, model) == 0x130, "clplayer_t");
#define CL_FRAME_SIZE 0x1B60
GLOBAL(clplayer_t, cl_playerinfo[]);               /* 7791F0 */
GLOBAL(byte, cl_playerstates[][CL_FRAME_SIZE]); /* 74A2B8: cl.frames[n].playerstate */
GLOBAL(int, cl_maxclients); GLOBAL(int, cl_parsecount); GLOBAL(int, cl_parsecountmod); GLOBAL(int, cl_update_backup);   /* 778A5C, 74A060, 74A064, 371CF0 */
GLOBAL(double, cl_time); GLOBAL(double, cl_oldtime); GLOBAL(double, cl_mtime0); GLOBAL(double, host_frametime);   /* 74A290, 74A298, 74A280, 6CE0E0 */
GLOBAL(cl_entity_t, cl_viewent);                /* 778A78: cl.viewent, the weapon model */
GLOBAL(model_t *, cl_worldmodel);               /* 778A68 */
GLOBAL(const char **, cl_sound_precache[512]);  /* 772A2C: sfx_t *, which start with the name */
GLOBAL(model_t *, cl_sprite_shell); GLOBAL(model_t *, cl_sprite_white);         /* 748704, 748728 */
GLOBAL(dlight_t, cl_elights[64]);               /* 7874E0 (cl_w15.h calls the array cl_lightstyles) */
GLOBAL(int, cl_numTransObjs); GLOBAL(int, cl_maxTransObjs);                     /* 551EEC, 551EF0 */
typedef struct { cl_entity_t *pEnt; float distance; } transObjRef;
GLOBAL(transObjRef *, cl_transObjects);         /* 551EF4: sorted, the most distant first */
GLOBAL(int, g_fClientSide);                     /* 7D6D4C: the client DLL is being called */
typedef struct { int frame, event, type; char options[64]; } mstudioevent_t;
typedef void (*studioevent_t)(const mstudioevent_t *event, const cl_entity_t *entity);
GLOBAL(studioevent_t, cl_funcs_pStudioEvent); GLOBAL(callback_t, cl_funcs_pDrawTransparentTriangles);   /* 7D6D00, 7D6CFC */
typedef struct { int version; int (*StudioDrawModel)(int flags); int (*StudioDrawPlayer)(int flags, entity_state_t *player); } r_studio_interface_t;
GLOBAL(r_studio_interface_t *, g_pStudioAPI);   /* 378C90 */
GLOBAL(playermove_t *, pmove);                  /* 552C34 */
GLOBAL(triangleapi_t, tri);                     /* 3713F8: the engine's own table */
GLOBAL(int, sound_started);                     /* 5526B4 */
GLOBAL(cvar_t, nosound); GLOBAL(cvar_t, r_drawentities); GLOBAL(cvar_t, r_fullbright); GLOBAL(cvar_t, r_traceglow);   /* 37B0F4, 3772A8, 3772E4, 377398 */
GLOBAL(cvar_t, gl_affinemodels); GLOBAL(cvar_t, ati_npatch); GLOBAL(cvar_t, gl_nobind); GLOBAL(cvar_t, developer);     /* 37744C, 377258, 372948, 377DC0 */
GLOBAL(cvar_t *, r_righthand);                 /* 551ED8 */
GLOBAL(int, currenttexture); GLOBAL(int, gl_defaulttexnum);                     /* 372A24, 741F30 */

/* ---- renderer */
GLOBAL(cl_entity_t *, r_currententity);         /* 6E7FA4 */
GLOBAL(int, r_framecount);                      /* 6E7FA0 */
GLOBAL(vec3_t, r_origin); GLOBAL(vec3_t, r_vup); GLOBAL(vec3_t, r_vright); GLOBAL(vec3_t, r_vpn);   /* 6E7FD0, 6E7FE0, 6E7AC0, 6E8890 */
GLOBAL(vec3_t, r_entorigin);                    /* 6E8770 */
GLOBAL(float, r_blend);                         /* 69DFA0 */
GLOBAL(int, atismoothing);                      /* 551990: the graphics card has ATI's TRUFORM (never on the Xbox) */
GLOBAL(int, lightgammatable[1024]); GLOBAL(int, lineargammatable[1024]); GLOBAL(int, screengammatable[1024]);   /* 5E4340, 5E5340, 5E3320 */

/* ---- studio renderer */
#define MAXSTUDIOVERTS 2048
#define MAXLOCALLIGHTS 3
GLOBAL(studiohdr_t *, pstudiohdr); GLOBAL(mstudiobodyparts_t *, r_pbodypart); GLOBAL(mstudiomodel_t *, r_psubmodel);   /* 4C12D8, 4D2F60, 4A0298 */
GLOBAL(model_t *, r_model);                     /* 4D2F64 */
GLOBAL(matrix3x4_t, bonetransform[MAXSTUDIOBONES]); GLOBAL(matrix3x4_t, lighttransform[MAXSTUDIOBONES]);   /* 6A61E0, 6A0820 */
GLOBAL(matrix3x4_t, rotationmatrix);            /* 6A61A0 */
GLOBAL(int, r_smodels_total); GLOBAL(int, r_amodels_drawn);     /* 6A79E0, 6A6180 */
GLOBAL(int, r_topcolor); GLOBAL(int, r_bottomcolor);            /* 4CCF5C, 4C7548 */
GLOBAL(vec3_t, g_ChromeOrigin);                 /* 4C7138 */
GLOBAL(int, g_ForcedFaceFlags);                 /* 69DFC4 */
GLOBAL(int, g_studioCullState);                 /* 551EDC: set through the interface, never read */
GLOBAL(int, r_savedRenderMode);                 /* 4C9550: SetupRenderer's argument, for RestoreRenderer */
GLOBAL(int, r_dointerp);                        /* 378AC4 */
GLOBAL(vec3_t, shadevector);                    /* 6E7FB0 */
typedef struct { char name[260], modelname[260]; model_t *model; } player_model_t;
GLOBAL(player_model_t, DM_PlayerState[]);       /* 6A38A0 */
_Static_assert(sizeof(player_model_t) == 0x20C, "player_model_t");
GLOBAL(vec3_t, auxverts[MAXSTUDIOVERTS]); GLOBAL(vec3_t *, pauxverts);          /* 4D3D68, 6A3884: transformed vertices */
GLOBAL(int, lightvalues[MAXSTUDIOVERTS]); GLOBAL(int *, pvlightvalues);         /* 4C7550, 4BCED0: 00RRGGBB per normal */
GLOBAL(int, chrome[MAXSTUDIOVERTS][2]);         /* 4A02A0 */
GLOBAL(int, g_NormalIndex[MAXSTUDIOVERTS]);     /* 4CAF58: a normal of each vertex */
GLOBAL(vec4_t, lightpos[MAXSTUDIOVERTS][MAXLOCALLIGHTS]);       /* 4A4ED0: from light to vertex; w: strength, 0 = not computed */
GLOBAL(int, r_blendalpha);                      /* 4C12DC: 0 .. 255 */
/* the light of the model (StudioSetupLighting) */
GLOBAL(float, r_ambientlight); GLOBAL(float, r_shadelight); GLOBAL(vec3_t, r_plightvec);        /* 6A384C, 69DFC0, 6E7AE0 */
GLOBAL(vec3_t, r_blightvec[MAXSTUDIOBONES]);    /* 6A5B80: r_plightvec in the space of each bone */
GLOBAL(int, r_icolormix[3]);                    /* 6A3890 */
GLOBAL(float, v_lambert1);                      /* 37A11C */
GLOBAL(int, r_studioNoFlatShade);               /* 49F690: 1: STUDIO_NF_FLATSHADE is ignored (never set) */
GLOBAL(int, numlights); GLOBAL(const float *, locallight[MAXLOCALLIGHTS]);      /* 6A3844, 69DFD0 */
GLOBAL(float, locallightR2[MAXLOCALLIGHTS]); GLOBAL(int, locallightcolor[MAXLOCALLIGHTS][3]);   /* 6A0800, 6A3860 */

/* ---- triangle API, fog */
GLOBAL(int, g_glPrimitives[7]);                 /* 378CB4: TRI_* -> GL_* */
GLOBAL(int, tri_rendermode);                    /* 4DF168 */
GLOBAL(float, tri_r); GLOBAL(float, tri_g); GLOBAL(float, tri_b); GLOBAL(float, tri_a);         /* 69DF6C, 69DF98, 69DF94, 69DF70 */
GLOBAL(int, r_fogOn); GLOBAL(float, flFogDensity); GLOBAL(int, bFogSkybox);    /* 69DF9C, 69DF64, 378CB0 */
GLOBAL(float, g_flFogColor[4]); GLOBAL(float, flFogStart); GLOBAL(float, flFogEnd);             /* 69DF80, 69DF90, 69DF68 */

long lrintf(float);
/* to the nearest integer */
static inline int Q_rint(float x)
{
#ifdef XREAL_X87
    int n;
    __asm__("fistpl %0" : "=m"(n) : "t"((long double)x) : "st");
    return n;
#else
    return (int)lrintf(x);
#endif
}

/* ---- functions of other modules */
typedef struct { unsigned r, g, b, a; } colorVec;
typedef struct { short type, texFormat; int maxwidth, maxheight, numframes; int paloffset; float beamlength; void *cachespot;
    struct { int type; struct { int width, height; float up, down, left, right; int gl_texturenum; } *frameptr; } frames[1]; } msprite_t;   /* model_w10.h */
#define MODEL_EXTRADATA(m) (*(void **)((byte *)(m) + 0x184))     /* model_t.cache.data */
#define MODEL_NODES(m) (*(void **)((byte *)(m) + 0xA4))
char *strstr(const char *, const char *);
#ifndef PMRET
#if defined(__i386__) && defined(__GNUC__)
#define PMRET __attribute__((callee_pop_aggregate_return(0)))    /* the caller pops the hidden pointer to the result */
#else
#define PMRET
#endif
#endif
PMRET pmtrace_t PM_PlayerTraceExt(float *start, float *end, int flags, int numents, physent_t *ents, int ignore_pe, void *pmFilter);   /* 0756D0 */
void Con_Printf(const char *format, ...); void Sys_Error(const char *format, ...);
int _snprintf(char *buffer, unsigned count, const char *format, ...);
cvar_t *Cvar_FindVar(const char *name);
model_t *CL_GetModelByIndex(int index);         /* 02C200 */
dlight_t *CL_AllocElight(int key);              /* 02A6B0 */
int CL_FxBlend(cl_entity_t *ent);               /* 03AF80 */
float *R_GetAttachmentPoint(int entity, int attachment);         /* 03B6F0 */
model_t *Mod_FindName(const char *name, int trackCRC);           /* 048E40 */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC);   /* 048F30 */
void GL_SelectPalette(int palette);             /* 048830 */
colorVec *R_LightPoint(const float *p, colorVec *out);           /* 04BF10: returns out */
void R_DrawSpriteModel(cl_entity_t *ent); void R_DrawAliasModel(cl_entity_t *ent); void R_DrawBrushModel(cl_entity_t *ent);   /* 04C570, 04CBD0, 051900 */
int PVSNode(void *node, float *mins, float *maxs);               /* 0779E0 */
int ScreenTransform(const float *point, float *screen); void WorldTransform(const float *screen, float *point);        /* 087D20, 087DD0 */
void D3D_SetStateVB(D3DDevice *device, int vertexBase);          /* 310500 */
void S_Play2D(const char *name, int isMusic); void *S_FindName(const char *name, int *pfInCache);   /* 0C5A00, 100CF0 */
void Q_memcpy(void *dest, const void *src, int count);
float VectorNormalize(float *v);
/* the studio renderer before 0907C0 */
void StudioCalcBonePosition(int frame, float s, const mstudiobone_t *bone, const mstudioanim_t *anim, float *adj, float *pos);        /* 08ACD0 */
void BuildNormalIndexTable(void); void BuildGlowShellVerts(const vec3_t *pstudioverts, vec3_t *paux);          /* 08C3A0, 08C440 */
float R_StudioEstimateFrame(mstudioseqdesc_t *pseqdesc);         /* 08C9F0 */
float CL_StudioEstimateFrame(cl_entity_t *ent);                     /* 08CAF0: the frame an entity's sequence has reached */
void R_StudioDrawHulls(void); void R_StudioDrawBones(void);      /* 08D600, 08E060 */
void R_LightStrength(int bone, const float *vert, vec4_t *light);     /* 08E7A0 */
void R_StudioChrome(int *pchrome, int bone, const float *normal);     /* 08EAE0 */
studiohdr_t *R_LoadTextures(model_t *psubmodel);                 /* 08ED70: the header with the textures: the model's own or that of its T.mdl */
void R_StudioSetupModel(int bodypart);          /* 08F050 */

extern vec3_t vec3_origin;                      /* 551DFC */
GLOBAL(int, g_bVideoMode); GLOBAL(int, sv_active); GLOBAL(int, svs_maxclients);          /* 551D60, 5EF7C0, 636CE8 */
#define PM_USEHULL(pm) (*(int *)((byte *)(pm) + 0xBC))           /* pmove->usehull */
enum { PM_STUDIO_IGNORE = 1, PM_GLASS_IGNORE = 4 };

/* the state that drawing a studio model needs, and the usual one again */
static inline void R_StudioBeginRender(void)
{
    pauxverts = auxverts;
    pvlightvalues = lightvalues;
    shadevector[0] = -0.219850004f;
    shadevector[1] = 0.603999972f;
    shadevector[2] = 0.766044021f;
    VectorNormalize(shadevector);
    GL_DisableMultitexture();
    qglPushMatrix();
    qglShadeModel(GL_SMOOTH);
    GL_TexEnvMode(GL_MODULATE);
    if (gl_affinemodels.value) qglHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_FASTEST);
}

static inline void R_StudioEndRender(int rendermode)
{
    if (rendermode != RM_NORMAL) qglDisable(GL_BLEND);
    GL_TexEnvMode(GL_REPLACE);
    qglShadeModel(GL_FLAT);
    if (gl_affinemodels.value) qglHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    qglPopMatrix();
}

static inline void GL_StudioSetRenderMode_inl(int rendermode)
{
    if (rendermode == RM_NORMAL) return;
    if (rendermode == RM_TRANS_COLOR) {
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ALPHA);
    } else {
        GL_TexEnvMode(GL_MODULATE);
        if (rendermode == RM_TRANS_ADD) {
            qglBlendFunc(GL_ONE, GL_ONE);
            qglColor4f(r_blend, r_blend, r_blend, 1.0f);
        } else {
            qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            qglColor4f(1.0f, 1.0f, 1.0f, r_blend);
        }
        qglDepthMask(rendermode != RM_TRANS_ADD);
    }
    qglEnable(GL_BLEND);
}

/* ---- this module */
/* r_studio_c2.c */
void R_StudioDynamicLight(cl_entity_t *ent, alight_t *plight);
void *CL_LookupSound(const char *name);
void R_StudioCalcAttachments(void);
void R_StudioClientEvents(void);
void R_StudioRenderModel(void); void R_StudioRenderFinal(void);
void R_StudioTransformVerts(void);
void R_StudioLightStrengths(void);
void R_StudioChromeNormals(int *lv, int flags, int count, int (*pchrome)[2], const vec3_t *normals, const byte *bones);
void R_StudioLightNormals(int flags, int *lv, int count, int (*pchrome)[2], const vec3_t *normals, const byte *bones);
void R_StudioLightMeshes(const studiohdr_t *ptexturehdr, int *lv, const short *pskinref, const vec3_t *normals, const byte *bones);
void R_StudioDrawShell(const short *cmd, float s, float t);
void R_StudioDrawChromeMesh(const short *cmd, float s, float t, const vec3_t *normals);
void R_StudioDrawMesh(const short *cmd, float s, float t, int mirrored, const vec3_t *normals);
void R_StudioDrawMeshes(const studiohdr_t *ptexturehdr, const short *pskinref);
void R_StudioDrawPoints(void);
/* r_studio_api_c2.c */
void studioapi_StudioDrawPoints(void);
void R_UpdateLatchedVars(cl_entity_t *ent); void R_ResetLatched(cl_entity_t *ent, int full_reset);
void R_StudioBoundVertex(float *mins, float *maxs, int *numVerts, const float *vertex);
void R_StudioAccumulateBoundVerts(float *mins, float *maxs, int *numVerts, float *boneMins, float *boneMaxs, int *numBoneVerts);
int R_StudioComputeBounds(const studiohdr_t *hdr, float *mins, float *maxs);
int R_GetStudioBounds(const char *filename, float *mins, float *maxs);
model_t *studioapi_GetModelByIndex(int index); cl_entity_t *studioapi_GetCurrentEntity(void); clplayer_t *studioapi_PlayerInfo(int index);
entity_state_t *studioapi_GetPlayerState(int index); cl_entity_t *studioapi_GetViewEntity(void);
void studioapi_GetTimes(int *framecount, double *current, double *old); void studioapi_StudioSetupModel(int bodypart, void **ppbodypart, void **ppsubmodel);
void studioapi_StudioSetCullState(int cull); void studioapi_SetupRenderer(int rendermode); void studioapi_RestoreRenderer(void);
void studioapi_SetChromeOrigin(void); model_t *R_SetupPlayerModel(int index);
matrix3x4_t *studioapi_StudioGetBoneTransform(void); matrix3x4_t *studioapi_StudioGetLightTransform(void); matrix3x4_t *studioapi_StudioGetRotationMatrix(void);
void studioapi_GetViewInfo(float *origin, float *upv, float *rightv, float *vpnv); cvar_t *studioapi_GetCvar(const char *name);
model_t *studioapi_GetChromeSprite(void); void studioapi_GetModelCounters(int **s, int **a); void studioapi_GetAliasScale(float *x, float *y);
void studioapi_SetRemapColors(int top, int bottom); void studioapi_StudioSetRenderamt(int renderamt);
int studioapi_GetForceFaceFlags(void); void studioapi_SetForceFaceFlags(int flags); void studioapi_StudioSetHeader(void *header);
void studioapi_SetRenderModel(model_t *model); int studioapi_IsHardware(void); void GL_StudioSetRenderMode(int rendermode);
model_t *Mod_ForName(const char *name, int crash);
/* gl_tentity_c2.c */
void AllocateTransObjects(int count); float GlowBlend(cl_entity_t *ent);
void AddTEntity(cl_entity_t *ent); void AppendTEntity(cl_entity_t *ent); void R_DrawTEntitiesOnList(int clientOnly);
/* tri_api_c2.c */
void R_RenderFog(void);
void tri_GL_FogParams(float density, int fogSkybox); void tri_GL_Fog(float *color, float start, float end, int on);
void tri_GL_RenderMode(int mode); void tri_GL_Begin(int primitive); void tri_GL_End(void);
void tri_GL_Color4f(float r, float g, float b, float a); void tri_GL_Color4fRendermode(float r, float g, float b, float a, int rendermode);
void tri_GL_Color4ub(byte r, byte g, byte b, byte a); void tri_GL_TexCoord2f(float u, float v);
void tri_GL_Vertex3fv(float *v); void tri_GL_Vertex3f(float x, float y, float z); void tri_GL_Brightness(float x); void tri_GL_CullFace(int style);
int tri_SpriteTexture(model_t *model, int frame); void tri_GetMatrix(int pname, float *matrix);
int tri_WorldToScreen(float *world, float *screen); void tri_ScreenToWorld(float *screen, float *world);
int tri_BoxInPVS(float *mins, float *maxs); void tri_LightAtPoint(float *pos, float *value);
int D3DDevice_CreateVertexShader(const DWORD *declaration, const DWORD *function, int *handle, int usage);   /* 307860 */
void *D3DXMatrixTranspose(D3DMATRIX out, const D3DMATRIX m);     /* 240344 */
void GL_CreateShaders(void); void GL_SaveViewProjection(void);
#endif
