/* r_w25.h - the engine renderer, continued (agent w25): view set-up, scene, entities, surfaces.  Builds on r_w22.h. */
#ifndef R_W25_H
#define R_W25_H
#include "w25_test_redirect.h"
#include "r_w22.h"

#define GL_MODELVIEW 0x1700
#define GL_PROJECTION 0x1701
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

/* ---- original functions called ---- */
void InvertMatrix(const float *in, float *out);   /* 066CB0 (eax = in, ebx = out): 4x4 inverse */
void D3D_UpdateViewProjInverse(void);             /* 094020 (second chat's range: D3D device's view x projection, inverted, into 553160) */

/* ---- this module ---- */
void R_SetupGL(void);
#endif
