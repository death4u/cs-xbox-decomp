/* r_envmap_p4.c - gl_rmisc.c: the "envmap" command (agent p4).  The Xbox renders the six views of an environment map
 * from the view origin into the front buffer; the file names are still made, but nothing is written any more. */
#include "p4_test_redirect.h"   /* first: the test image calls the originals of the functions listed there */
#include "engine_w4.h"
#undef R_Envmap_f
#ifdef DECOMP_TEST
#define P4_APIENTRY __attribute__((stdcall))
#else
#define P4_APIENTRY
#endif
typedef unsigned char p4_byte;
#ifndef GLOBAL
#define GLOBAL(type, name) extern type name
#endif
typedef void (P4_APIENTRY *p4_glbuffer_fn)(unsigned mode);
typedef void (*p4_voidfn)(void);
GLOBAL(int, cl_num_entities);                          /* 778A70 */
GLOBAL(p4_byte *, cl_entities);                        /* 551890: cl_entity_t[], the world's model at +70C */
GLOBAL(p4_glbuffer_fn, qglDrawBuffer);                 /* 6A8BEC */
GLOBAL(p4_glbuffer_fn, qglReadBuffer);                 /* 6A8A9C */
GLOBAL(int, r_refdef_vrect[5]);                        /* 6E7A20: vrect_t { x, y, width, height, pnext } */
GLOBAL(float, r_refdef_viewangles[3]);                 /* 6E7A9C */
GLOBAL(int, envmap);                                   /* 6E7ACC */
GLOBAL(p4_byte, gl_envmapsize[]);                      /* 37758C: cvar_t, value at +C */
GLOBAL(int, glx);                                      /* 6CE528 */
GLOBAL(int, gly);                                      /* 6CE27C */
GLOBAL(int, glwidth);                                  /* 6CE3C8 */
GLOBAL(int, glheight);                                 /* 6CE274 */
GLOBAL(p4_voidfn, g_pfnLauncher5EF674);                /* 5EF674: GL_EndRendering of the video mode */
void COM_FileBase(const char *in, char *out);          /* 03EED0 (edi, ebx) */
void GL_BeginRendering(int *x, int *y, int *width, int *height);   /* 056A10 (esi, edx, ecx, stack) */
void R_RenderView(void);                               /* 04EF00 */
int _snprintf(char *buf, unsigned n, const char *fmt, ...);
char *strcpy(char *to, const char *from);
#define GL_FRONT 0x404
#define GL_BACK 0x405

static inline void Envmap_Side(char *name, const char *base, const char *format)
{
    GL_BeginRendering(&glx, &gly, &glwidth, &glheight);
    R_RenderView();
    _snprintf(name, 1024, format, base);
}

/* 04F330: R_Envmap_f */
void R_Envmap_f(void)
{
    char base[64], name[1024];
    int saved[5], i;
    p4_byte *model;
    if (cl_num_entities && (model = *(p4_byte **)(cl_entities + 0x70C)) != 0)
        COM_FileBase((const char *)model, base);
    else
        strcpy(base, "Env");
    qglDrawBuffer(GL_FRONT);
    qglReadBuffer(GL_FRONT);
    for (i = 0; i < 5; i++) saved[i] = r_refdef_vrect[i];
    envmap = 1;
    r_refdef_vrect[0] = r_refdef_vrect[1] = 0;
    r_refdef_vrect[2] = r_refdef_vrect[3] = Q_ftol(*(float *)(gl_envmapsize + 12));
    r_refdef_viewangles[0] = r_refdef_viewangles[1] = r_refdef_viewangles[2] = 0;
    Envmap_Side(name, base, "%srt.bmp");
    r_refdef_viewangles[1] = 90;
    Envmap_Side(name, base, "%sbk.bmp");
    r_refdef_viewangles[1] = 180;
    Envmap_Side(name, base, "%slf.bmp");
    r_refdef_viewangles[1] = 270;
    Envmap_Side(name, base, "%sft.bmp");
    r_refdef_viewangles[0] = -90;
    r_refdef_viewangles[1] = 0;
    Envmap_Side(name, base, "%sup.bmp");
    r_refdef_viewangles[0] = 90;
    r_refdef_viewangles[1] = 0;
    Envmap_Side(name, base, "%sdn.bmp");
    for (i = 0; i < 5; i++) r_refdef_vrect[i] = saved[i];
    envmap = 0;
    qglDrawBuffer(GL_BACK);
    qglReadBuffer(GL_BACK);
    g_pfnLauncher5EF674();
}
