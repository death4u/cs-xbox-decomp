/* r_w22.h - the engine renderer of the Xbox build (GoldSrc gl_rmain.c, gl_rsurf.c, gl_rlight.c, gl_warp.c, r_part.c,
 * gl_screen.c, view.c ...), agent w22.  The renderer draws through the qgl* pointers (qgl_w22.h, docs/qgl_w22.tsv) and
 * a few direct D3D8 calls (docs/renderer_d3d_calls.md): the Vita GXM layer implements both. */
#ifndef R_W22_H
#define R_W22_H
#include "w22_test_redirect.h"
#include "model_w10.h"
#include "qgl_w22.h"

#define MAXLIGHTMAPS 4
#ifndef VectorCopy
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#endif
#define GL_TEXTURE_2D 0x0DE1
#define GL_BLEND 0x0BE2
#define GL_ALPHA_TEST 0x0BC0
#define GL_DEPTH_TEST 0x0B71
#define GL_CULL_FACE 0x0B44
#define GL_FOG 0x0B60
#define GL_SMOOTH 0x1D01
#define GL_FLAT 0x1D00
#define GL_TRIANGLE_FAN 6
#define GL_QUADS 7
#define GL_POLYGON 9
#define GL_ONE 1
#define GL_SRC_ALPHA 0x302
#define GL_ONE_MINUS_SRC_ALPHA 0x303
#define GL_TEXTURE_ENV 0x2300
#define GL_TEXTURE_ENV_MODE 0x2200
#define GL_MODULATE 0x2100
#define GL_REPLACE 0x1E01

#ifdef XREAL_X87
/* fsin, fcos, fsqrt on the 80-bit stack as the original does (libm's double arguments would round first) */
static inline xreal R_sin(xreal x) { xreal r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
static inline xreal R_cos(xreal x) { xreal r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
static inline xreal R_sqrt(xreal x) { xreal r; __asm__("fsqrt" : "=t"(r) : "0"(x)); return r; }
static inline xreal R_tan(xreal x) { xreal r, one; __asm__("fptan" : "=t"(one), "=u"(r) : "0"(x)); (void)one; return r; }
static inline xreal R_atan(xreal y) { xreal r; __asm__("fld1\n\tfpatan" : "=t"(r) : "0"(y)); return r; }
#else
double tan(double); double atan(double);
#define R_tan tan
#define R_atan atan
#define R_sin sin
#define R_cos cos
#define R_sqrt sqrt
#endif

/* ---- dynamic lights (client state) ---- */
#define MAX_DLIGHTS 32
typedef struct { vec3_t origin; float radius; byte color[4]; float die, decay, minlight; int key, dark; } dlight_t;   /* 0x28 */
_Static_assert(sizeof(dlight_t) == 0x28, "dlight_t");

/* a light sample: colour 0..255 per channel (the 4th is carried along, never computed) */
typedef struct { unsigned r, g, b, a; } colorVec;
typedef struct { byte r, g, b; } color24;
/* struct results: the original's caller pops the hidden result pointer (MSVC); gcc's i386 callee would pop it */
#ifdef DECOMP_TEST
#define RETAGG __attribute__((callee_pop_aggregate_return(0)))
#else
#define RETAGG
#endif

/* ---- the client's entities (Xbox layout: entity_state_t packed, 0xFB bytes; as netstate_c2.h and cl_ents_w5.h) ---- */
#pragma pack(push, 1)
typedef struct {
    int eflags;                      /* 00 */
    byte entityType, sequence, solid, renderamt, movetype, owner;   /* 04 */
    short number;                    /* 0A */
    int modelindex;                  /* 0C */
    short colormap, skin, effects, aiment;   /* 10 */
    float msg_time; int messagenum;  /* 18 */
    float frame, scale;              /* 20 */
    int rendermode, renderfx;        /* 28 */
    float animtime, framerate;       /* 30 */
    int body;                        /* 38 */
    float friction, gravity;         /* 3C */
    vec3_t origin, angles;           /* 44 */
    byte rendercolor[3], controller[4], blending[4];   /* 5C */
    vec3_t velocity;                 /* 67 */
    vec3_t mins, maxs;               /* 73 */
    int spectator, usehull;          /* 8B */
    int iStepLeft;                   /* 93 */
    byte team, playerclass, gaitsequence, pad9A;   /* 97 */
    short health, weaponmodel;       /* 9B */
    short oldbuttons, onground;      /* 9F */
    float flFallVelocity, fov;       /* A3 */
    vec3_t basevelocity;             /* AB */
    int iuser1, iuser2, iuser3, iuser4;   /* B7 */
    float fuser1;                    /* C7 */
    vec3_t vuser1;                   /* CB */
    byte padD7[36];
} entity_state_t;
#pragma pack(pop)
_Static_assert(sizeof(entity_state_t) == 0xFB, "entity_state_t");
typedef struct { float animtime; vec3_t origin, angles; } position_history_t;   /* 0x1C */
typedef struct { byte mouthopen, sndcount; int sndavg; } mouth_t;
typedef struct {
    float prevanimtime, sequencetime;   /* 688 */
    byte prevseqblending[2];
    vec3_t prevorigin, prevangles;   /* 694, 6A0 */
    int prevsequence;
    float prevframe;
    byte prevcontroller[4], prevblending[2];
} latched_t;                         /* 0x34 */
#define HISTORY_MAX 32
typedef struct cl_entity_s {
    int index;
    int player;                      /* 004 */
    entity_state_t baseline;         /* 008 */
    entity_state_t prevstate;        /* 103 */
    entity_state_t curstate;         /* 1FE */
    int current_position;            /* 2FC */
    position_history_t ph[HISTORY_MAX];   /* 300 */
    mouth_t mouth;                   /* 680 */
    latched_t latched;               /* 688 */
    float lastmove;                  /* 6BC */
    vec3_t origin, angles;           /* 6C0, 6CC */
    vec3_t attachment[4];            /* 6D8 */
    int trivial_accept;              /* 708 */
    model_t *model;                  /* 70C */
    void *efrag;                     /* 710 */
    mnode_t *topnode;                /* 714 */
    float syncbase;                  /* 718 */
    int visframe;                    /* 71C */
    colorVec cvFloorColor;           /* 720 */
    byte _x730[0x74C - 0x730];
} cl_entity_t;
CHECKOFF(cl_entity_t, curstate, 0x1FE); CHECKOFF(cl_entity_t, ph, 0x300); CHECKOFF(cl_entity_t, latched, 0x688);
CHECKOFF(cl_entity_t, origin, 0x6C0); CHECKOFF(cl_entity_t, model, 0x70C); CHECKOFF(cl_entity_t, cvFloorColor, 0x720);
_Static_assert(sizeof(cl_entity_t) == 0x74C, "cl_entity_t");

#ifndef CVAR_T_DEFINED_W22
#define CVAR_T_DEFINED_W22
typedef struct cvar_s { const char *name; char *string; int flags; float value; struct cvar_s *next; } cvar_t;
#endif

/* ---- globals of the original ---- */
GLOBAL(vec3_t, r_origin);                   /* 6E7FD0 */
GLOBAL(vec3_t, vpn);                        /* 6E8890 */
GLOBAL(vec3_t, vright);                     /* 6E7AC0 */
GLOBAL(vec3_t, vup);                        /* 6E7FE0 */
GLOBAL(int, r_framecount);                  /* 6E7FA0 */
GLOBAL(int, r_dlightframecount);            /* 6E88AC */
GLOBAL(dlight_t, cl_dlights[MAX_DLIGHTS]);  /* 780DE0 */
GLOBAL(double, cl_time);                    /* 74A290: cl.time */
GLOBAL(float, gl_flashblend_value);         /* 37746C */
GLOBAL(mplane_t, frustum[4]);               /* 6E8840 */
GLOBAL(float, scr_fov_value);               /* 377668: scr_fov.value */
GLOBAL(int, glwidth);                       /* 6CE3C8 */
GLOBAL(int, glheight);                      /* 6CE274 */
/* cvars (cvar_t of the original) */
GLOBAL(cvar_t, r_lightmap);                 /* 377320 */
GLOBAL(cvar_t, gl_clear);                   /* 377424 */
GLOBAL(cvar_t, r_novis);                    /* 377370 */
GLOBAL(cvar_t, r_fullbright);               /* 3772E4 */
GLOBAL(cvar_t, chase_active);               /* 3718D8 */
GLOBAL(cvar_t, v_lambert);                  /* 37A15C */
GLOBAL(cvar_t, gl_monolights);              /* 3775B4 */
GLOBAL(cvar_t, gl_wireframe);               /* 3775C8 */
GLOBAL(cvar_t, r_dynamic);                  /* 37735C */
GLOBAL(cvar_t, gl_alphamin);                /* 37753C */
GLOBAL(cvar_t, r_drawentities);             /* 3772A8 */
GLOBAL(cvar_t, r_mirroralpha);              /* 377334 */
GLOBAL(cvar_t, gl_ztrick);                  /* 377748 */
GLOBAL(cvar_t, gl_round_down);              /* 372970 */
GLOBAL(cvar_t, gl_picmip);                  /* 372984 */
GLOBAL(cvar_t, gl_max_size);                /* 37295C */
/* frame state */
GLOBAL(int, cl_maxclients);                 /* 778A5C: cl.maxclients */
GLOBAL(int, cl_waterlevel);                 /* 74A268: cl.waterlevel of the local player */
GLOBAL(int, r_allow_drawentities_cheat);    /* 638198: r_drawentities may be changed in multiplayer */
GLOBAL(vec3_t, r_refdef_vieworg);           /* 6E7A90 */
GLOBAL(vec3_t, r_refdef_viewangles);        /* 6E7A9C */
GLOBAL(int, r_refdef_onlyClientDraws);      /* 6E7AAC */
GLOBAL(mleaf_t *, r_viewleaf);              /* 6E7FEC */
GLOBAL(mleaf_t *, r_oldviewleaf);           /* 6E7FF0 */
typedef struct { int destcolor[3]; int percent; } cshift_t;
GLOBAL(cshift_t, cshift_water);             /* 6CE170 */
GLOBAL(int, r_speeds_counters[13]);         /* 551E78: brush/alias/studio polygon and texel counters cleared per frame */
GLOBAL(int, c_polys);                       /* 6E7AD0 */
GLOBAL(int, r_mirror_count[2]);             /* 6E8820 */
GLOBAL(float, v_blend[4]);                  /* 5E4320 */
GLOBAL(float, gldepthmin);                  /* 6CE1F8 */
GLOBAL(float, gldepthmax);                  /* 6CE200 */
GLOBAL(int, r_trickframe);                  /* 43A8EC: R_Clear's static trickframe */
GLOBAL(model_t *, cl_worldmodel);           /* 778A68: cl.worldmodel */
GLOBAL(vec3_t, lightspot);                  /* 6E88B0: where R_LightPoint's ray hit the world */
GLOBAL(mplane_t *, lightplane);             /* 6E88A8: the plane it hit */
GLOBAL(int, d_lightstylevalue[256]);        /* 6E7BA0 */
GLOBAL(color24, r_refdef_ambientlight);            /* 6E7AA8: added to every light sample (r_refdef.ambientlight) */

/* ---- original functions called (declared with their address; tests call the originals: tests/w22_thunks.py) ---- */
void AddLightBlend(float r, float g, float b, float a2);    /* 04B5B0 */
void R_MarkLights(dlight_t *light, int bit, mnode_t *node); /* 04B870 */
void R_ConcatRotations(float in1[3][3], float in2[3][3], float out[3][3]);   /* 0679E0 (ecx, eax, edx) */
void R_AnimateLight(void);                                   /* 04B550 */
void AngleVectors(const float *angles, float *forward, float *right, float *up);   /* 067330 */
mleaf_t *Mod_PointInLeaf(const float *p, model_t *model);    /* 048DB0 (esi = p, edi = model) */
void Cvar_DirectSet(cvar_t *var, const char *value);         /* 041F90 */

/* ---- this module ---- */
void R_RenderDlight(dlight_t *light);
void R_RenderDlights(void);
void R_PushDlights(void);
RETAGG colorVec RecursiveLightPoint(mnode_t *node, const vec3_t start, const vec3_t end);
RETAGG colorVec R_LightVec(const vec3_t start, const vec3_t end);
RETAGG colorVec R_LightPoint(const vec3_t p);
void PerpendicularVector(vec3_t dst, const vec3_t src);
void RotatePointAroundVector(vec3_t dst, const vec3_t dir, const vec3_t point, float degrees);
int R_CullBox(const vec3_t mins, const vec3_t maxs);
void R_RotateForEntity(const vec3_t origin, cl_entity_t *e);
void MYgluPerspective(double fovy, double aspect, double zNear, double zFar);
xreal CalcFov(float fov_x, float width, float height);
void R_SetFrustum(void);
void R_SetupFrame(void);
void R_Clear(void);
void GL_ComputeScaledSize(int width, int height, int *scaled_width, int *scaled_height);
void GL_MipMap(byte *in, int width, int height);
void GL_FillTransparentTexel(byte *texel, byte *data, int height, int row, int col, int width);
void GL_ResampleTexture(unsigned *in, int inwidth, int inheight, unsigned *out, int outwidth, int outheight);
void GL_ResampleTexture8(byte *in, int inwidth, int inheight, byte *out, int outwidth, int outheight);
#endif
