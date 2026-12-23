/* r_w45.h - the engine renderer, continued (agent w45): beam shapes, client studio rendering, gl_draw / gl_rmain
 * leftovers.  Builds on r_w43.h. */
#ifndef R_W45_H
#define R_W45_H
#include "w45_test_redirect.h"
#include "r_w43.h"

double fmod(double x, double y);

/* ---- client studio rendering ---- */
GLOBAL(float, r_studio_defaultbox[6]);      /* 378AF0: -16 -16 -16, 16 16 16 */
GLOBAL(cvar_t, r_cullsequencebox);          /* 378ADC */
GLOBAL(int, sv_active);                     /* 5EF7C0 */
GLOBAL(int, svs_maxclients);                /* 636CE8 */
int R_StudioCheckBBox(void);                /* 08BF60 */
typedef struct {
    char name[64];
    int type;
    float boundingradius;
    int nummesh, meshindex;         /* +48 */
    int numverts, vertinfoindex, vertindex;   /* +50 */
    int numnorms, norminfoindex, normindex;   /* +5C */
    int numgroups, groupindex;      /* +68 */
} w45_mstudiomodel_t;               /* 0x70 (hlsdk mstudiomodel_t) */
typedef struct { int numtris, triindex, skinref, numnorms, normindex; } w45_mstudiomesh_t;   /* 0x14 */
#define W45_MAXSTUDIOVERTS 2048
GLOBAL(w45_mstudiomodel_t *, r_psubmodel);  /* 4A0298: m_pSubModel */
GLOBAL(int, g_normaltable[W45_MAXSTUDIOVERTS]);   /* 4CAF58: the first normal of each vertex */
GLOBAL(int, g_chromeage[128]);              /* 4C7348: MAXSTUDIOBONES */
GLOBAL(vec3_t, g_chromeorigin);             /* 4C7138 */
GLOBAL(cvar_t, r_glowshellfreq);            /* 3773C0 */
void R_StudioBuildNormalTable(void);        /* 08C3A0 */
void R_StudioGlowShell(const float (*pstudioverts)[3], float (*pxformverts)[3]);   /* 08C440 (eax = pstudioverts) */
void R_StudioTransformVertex(int bone, const float *in, float *out);   /* 08E720 (eax = bone, ecx = in, edx = out) */
#endif
