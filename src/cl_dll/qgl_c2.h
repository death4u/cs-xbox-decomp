#ifndef QGL_C2_H
#define QGL_C2_H
/* qgl_c2.h - the few OpenGL functions (of the game's own GL layer on Direct3D) that the HUD calls */
#ifndef APIENTRY
#if defined(DECOMP_TEST) && defined(__i386__)
#define APIENTRY __attribute__((stdcall))
#else
#define APIENTRY
#endif
#endif
#define GL_TEXTURE_2D 0x0DE1
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
typedef void (APIENTRY *qglBlendFunc_t)(int sfactor, int dfactor);
typedef void (APIENTRY *qglBindTexture_t)(int target, int texture);
typedef void (APIENTRY *qglColor4f_t)(float r, float g, float b, float a);
GLOBAL(qglBlendFunc_t, qglBlendFunc);        /* 6A86D8 */
GLOBAL(qglBindTexture_t, qglBindTexture);    /* 6A8AA0 */
GLOBAL(qglColor4f_t, qglColor4f);            /* 6A8DE0 */
/* used by the engine (src/engine/vgui_*_c2.c and others) */
typedef void (APIENTRY *qglcap_t)(int cap);
typedef void (APIENTRY *qglvoid_t)(void);
typedef void (APIENTRY *qglVertex2f_t)(float x, float y);
GLOBAL(void, (APIENTRY *qglTexEnvf)(int target, int pname, float param));                      /* 6A8608 */
GLOBAL(void, (APIENTRY *qglColor4ub)(int r, int g, int b, int a));                             /* 6A8670 */
GLOBAL(void, (APIENTRY *qglColor3f)(float r, float g, float b));                               /* 6A8A84 */
GLOBAL(qglcap_t, qglBegin); GLOBAL(qglvoid_t, qglEnd);                                         /* 6A8C6C, 6A8990 */
GLOBAL(qglVertex2f_t, qglVertex2f); GLOBAL(qglVertex2f_t, qglTexCoord2f);                      /* 6A8B28, 6A8870 */
GLOBAL(qglcap_t, qglEnableClientState);                                                        /* 6A85B4 */
GLOBAL(void, (APIENTRY *qglTexCoordPointer)(int size, int type, int stride, const void *p));   /* 6A85F8 */
GLOBAL(void, (APIENTRY *qglVertexPointer)(int size, int type, int stride, const void *p));     /* 6A8D88 */
GLOBAL(void, (APIENTRY *qglDrawArrays)(int mode, int first, int count));                       /* 6A8A6C */
GLOBAL(qglcap_t, qglMatrixMode);                                                               /* 6A889C */
GLOBAL(qglvoid_t, qglPushMatrix); GLOBAL(qglvoid_t, qglPopMatrix);                             /* 6A88C0, 6A8CA8 */
GLOBAL(qglvoid_t, qglLoadIdentity);                                                            /* 6A84CC */
GLOBAL(void, (APIENTRY *qglLoadMatrixf)(const float *m));                                      /* 6A8854 */
GLOBAL(void, (APIENTRY *qglGetFloatv)(int pname, float *params));                              /* 6A8F08 */
GLOBAL(void, (APIENTRY *qglOrtho)(double l, double r, double b, double t, double n, double f)); /* 6A86C0 */
GLOBAL(void, (APIENTRY *qglTranslatef)(float x, float y, float z));                            /* 6A8BC4 */
GLOBAL(void, (APIENTRY *qglTexParameterf)(int target, int pname, float param));                /* 6A8F30 */
GLOBAL(void, (APIENTRY *qglTexImage2D)(int target, int level, int internalformat, int width, int height, int border, int format, int type, const void *pixels));   /* 6A882C */
GLOBAL(void, (APIENTRY *qglTexSubImage2D)(int target, int level, int x, int y, int width, int height, int format, int type, const void *pixels));   /* 6A8924 */
enum {
    GL_ONE = 1, GL_LINES = 1, GL_QUADS = 7, GL_BLEND = 0xBE2, GL_CULL_FACE = 0xB44, GL_DEPTH_TEST = 0xB71, GL_PROJECTION_MATRIX = 0xBA7, GL_UNSIGNED_BYTE = 0x1401, GL_FLOAT = 0x1406,
    GL_MODELVIEW = 0x1700, GL_PROJECTION, GL_RGBA = 0x1908, GL_MODULATE = 0x2100, GL_TEXTURE_ENV_MODE = 0x2200, GL_TEXTURE_ENV = 0x2300, GL_NEAREST = 0x2600, GL_LINEAR,
    GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_MIN_FILTER, GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_REPEAT = 0x2901, GL_VERTEX_ARRAY = 0x8074, GL_TEXTURE_COORD_ARRAY = 0x8078
};
#endif
