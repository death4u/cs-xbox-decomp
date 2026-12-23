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
#endif
