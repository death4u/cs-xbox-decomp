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
#else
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
GLOBAL(model_t *, cl_worldmodel);           /* 778A68: cl.worldmodel */
GLOBAL(vec3_t, lightspot);                  /* 6E88B0: where R_LightPoint's ray hit the world */
GLOBAL(mplane_t *, lightplane);             /* 6E88A8: the plane it hit */
GLOBAL(int, d_lightstylevalue[256]);        /* 6E7BA0 */
GLOBAL(color24, r_refdef_ambientlight);            /* 6E7AA8: added to every light sample (r_refdef.ambientlight) */

/* ---- original functions called (declared with their address; tests call the originals: tests/w22_thunks.py) ---- */
void AddLightBlend(float r, float g, float b, float a2);    /* 04B5B0 */
void R_MarkLights(dlight_t *light, int bit, mnode_t *node); /* 04B870 */

/* ---- this module ---- */
void R_RenderDlight(dlight_t *light);
void R_RenderDlights(void);
void R_PushDlights(void);
RETAGG colorVec RecursiveLightPoint(mnode_t *node, const vec3_t start, const vec3_t end);
RETAGG colorVec R_LightVec(const vec3_t start, const vec3_t end);
RETAGG colorVec R_LightPoint(const vec3_t p);
#endif
