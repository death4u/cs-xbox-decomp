/* r_w43.h - the engine renderer, continued (agent w43): tracers, beam drawing, client studio rendering,
 * gl_draw and gl_rmain leftovers.  Builds on r_w42.h. */
#ifndef R_W43_H
#define R_W43_H
#include "w43_test_redirect.h"
#include "r_w42.h"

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

GLOBAL(byte *, cl_beamentities[64]);      /* 6A81C0: cl_entity_t pointers (custom beam entities of this frame) */
GLOBAL(int, cl_numbeamentities);          /* 6A84C4 */
int CL_FxBlend(byte *e);                  /* 03AF80 (eax = e) */
#define FBEAM_STARTENTITY 0x00000001
#define FBEAM_ENDENTITY 0x00000002
#define FBEAM_FADEIN 0x00000004
#define FBEAM_FADEOUT 0x00000008
#define FBEAM_SINENOISE 0x00000010
#define FBEAM_SOLID 0x00000020
#define FBEAM_SHADEIN 0x00000040
#define FBEAM_SHADEOUT 0x00000080
#define FBEAM_STARTVISIBLE 0x10000000
#define FBEAM_ENDVISIBLE 0x20000000
#define FBEAM_ISACTIVE 0x40000000
#define FBEAM_FOREVER 0x80000000

int PVSNode(void *node, const float *mins, const float *maxs);   /* 0779E0 */
GLOBAL(int, r_shadowSpriteFrame);         /* 551ED4: never written (0) */
GLOBAL(int, r_shadowRenderMode);          /* 378AB0: kRenderTransAlpha */
GLOBAL(float, r_shadowColor[4]);          /* 378AB4: 0, 0, 0, 1 */

GLOBAL(float, rgNoise[129]);              /* 6A82C0: the beam noise (NOISE_DIVISIONS + 1) */
#define NOISE_DIVISIONS 128
GLOBAL(cvar_t, egon_amplitude);           /* 372094: sparks along sine-noise beams (0.5) */
xreal Length(const float *v);             /* 1BA770 (eax = v; pm_math_w2.c) */
#define TE_BEAMPOINTS 0
#define TE_BEAMTORUS 19
#define TE_BEAMDISK 20
#define TE_BEAMCYLINDER 21
#define TE_BEAMFOLLOW 22
#define TE_BEAMRING 24

/* ---- this module ---- */
particle_t *R_AllocParticle(void (*callback)(particle_t *p, float frametime));   /* 089D70 */
void R_GetPackedColor(short *packed, short color);   /* 089E00 */
int R_LookupColor(byte r, byte g, byte b);           /* 089E20 */
void R_DrawSegs(const float *source, const float *delta, float width, float scale, float freq, float speed, int segments,
                int flags);                                  /* 087EA0 (edi = source) */
void R_DrawTorus(const float *source, const float *delta, float width, float scale, float freq, float speed,
                 int segments);                              /* 0884B0 (ebx = source) */
void R_DrawDisk(const float *source, const float *delta, float freq, float speed, int segments);
                                                             /* 0887D0 (esi = source, ecx = delta, eax = segments) */
void R_DrawCylinder(const float *source, const float *delta, float width, float freq, float speed, int segments);
                                                             /* 088950 (esi = source) */
void R_DrawBeamFollow(BEAM *pbeam);                          /* 088B00 (edi = pbeam) */
void R_DrawRing(const float *source, const float *delta, float width, float scale, float freq, float speed,
                int segments);                               /* 088F70 (ecx = source, eax = delta) */
void R_DrawShadowQuad(const float *p1, const float *p2, const float *p3, const float *p4, int modelindex);   /* 089600 (eax = modelindex) */
void R_DrawBeam(BEAM *pbeam, float frametime);   /* 0896E0 */
void R_DrawCustomBeams(float frametime);         /* 0871D0 */
int ScreenTransform(const float *point, float *screen);   /* 087D20 (eax = point, ecx = screen) */
void ScreenToWorld(const float *screen, float *point);    /* 087DD0 (eax = screen, ecx = point) */
#endif
