/* r_w43.h - the engine renderer, continued (agent w43): tracers, beam drawing, client studio rendering,
 * gl_draw and gl_rmain leftovers.  Builds on r_w42.h. */
#ifndef R_W43_H
#define R_W43_H
#include "r_w42.h"
#include "w43_test_redirect.h"

/* the engine's triangle API (gTriAPI 3713F8, declared by r_w25.h with only its first members) */
typedef struct {
    int version;
    void (*RenderMode)(int mode);           /* 093D00 */
    void (*Begin)(int primitiveCode);       /* 093A80 */
    void (*End)(void);                      /* 093AA0 */
    void (*Color4f)(float r, float g, float b, float a);   /* 093B00 */
    void (*Color4ub)(int r, int g, int b, int a);          /* 093C20 (bytes) */
    void (*TexCoord2f)(float u, float v);   /* 093AB0 */
    void (*Vertex3fv)(const float *worldPnt);   /* 093AD0 */
    void (*Vertex3f)(float x, float y, float z);   /* 093AE0 */
    void (*Brightness)(float brightness);   /* 093CB0 */
    void (*CullFace)(int style);            /* 093E00 */
    int (*SpriteTexture)(model_t *pSpriteModel, int frame);   /* 093E30 */
    int (*WorldToScreen)(float *world, float *screen);     /* 093EB0 */
    void (*Fog)(float *flFogColor, float flStart, float flEnd, int bOn);
    void (*ScreenToWorld)(float *screen, float *world);
    void (*GetMatrix)(int pname, float *matrix);
} w43_triapi_t;
#define W43_TRI ((w43_triapi_t *)&gTriAPI)
#define TRI_TRIANGLES 0
#define TRI_TRIANGLE_FAN 1
#define TRI_QUADS 2
#define TRI_POLYGON 3
#define TRI_LINES 4
#define TRI_TRIANGLE_STRIP 5
#define TRI_QUAD_STRIP 6
#define TRI_FRONT 0
#define TRI_NONE 1
#define kRenderTransAdd 5

GLOBAL(model_t *, cl_sprite_dot);           /* 7486D4: sprites/dot.spr */
GLOBAL(byte, gTracerColors[][3]);           /* 378A4C: 0..3 fixed, 4 = tracerred/green/blue * traceralpha */
GLOBAL(float, gTracerSize[]);               /* 378A88: by particle type: 1.5, 0.5, then 1 */
GLOBAL(cvar_t, tracerred);                  /* 372044 */
GLOBAL(cvar_t, tracergreen);                /* 372058 */
GLOBAL(cvar_t, tracerblue);                 /* 37206C */
GLOBAL(cvar_t, traceralpha);                /* 372080 */

/* ---- this module ---- */
int ScreenTransform(const float *point, float *screen);   /* 087D20 (eax = point, ecx = screen) */
void ScreenToWorld(const float *screen, float *point);    /* 087DD0 (eax = screen, ecx = point) */
#endif
