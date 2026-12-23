/* r_w22.h - the engine renderer of the Xbox build (GoldSrc gl_rmain.c, gl_rsurf.c, gl_rlight.c, gl_warp.c, r_part.c,
 * gl_screen.c, view.c ...), agent w22.  The renderer draws through the qgl* pointers (qgl_w22.h, docs/qgl_w22.tsv) and
 * a few direct D3D8 calls (docs/renderer_d3d_calls.md): the Vita GXM layer implements both. */
#ifndef R_W22_H
#define R_W22_H
#include "w22_test_redirect.h"
#include "model_w10.h"
#include "qgl_w22.h"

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

/* ---- original functions called (declared with their address; tests call the originals: tests/w22_thunks.py) ---- */
void AddLightBlend(float r, float g, float b, float a2);    /* 04B5B0 */

/* ---- this module ---- */
void R_RenderDlight(dlight_t *light);
void R_RenderDlights(void);
#endif
