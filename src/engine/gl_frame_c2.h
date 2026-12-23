#ifndef GL_FRAME_C2_H
#define GL_FRAME_C2_H
/* gl_frame_c2.h - beginning and end of a picture (Quake's gl_vidnt.c) */
typedef struct { int left, top, right, bottom; } WindowRect;
GLOBAL(WindowRect, window_rect);                /* 6CE210 */
GLOBAL(int, glx); GLOBAL(int, gly); GLOBAL(int, glwidth); GLOBAL(int, glheight);     /* 6CE27C, 6CE528, 6CE3C8, 6CE274 */
GLOBAL(int, vid_width); GLOBAL(int, vid_height);                                     /* 6CE2BC, 6CE2C0 */
GLOBAL(int, vid_conwidth); GLOBAL(int, vid_conheight);                               /* 6CE2D8, 6CE2DC */
typedef void (STDCALL *qglViewport_t)(int x, int y, int width, int height);
GLOBAL(qglViewport_t, qglViewport);             /* 6A8D3C */
typedef void (*EndRenderingFn)(void);
GLOBAL(EndRenderingFn, g_pfnLauncher5EF674);    /* 5EF674: GL_EndRendering of the video mode */
void GLimp_LogNewFrame(void);
static inline void GL_BeginRendering(void)
{
    vid_width = window_rect.right - window_rect.left;
    vid_height = window_rect.bottom - window_rect.top;
    glx = gly = 0;
    glheight = vid_conheight = vid_height;
    glwidth = vid_conwidth = vid_width;
    qglViewport(0, 0, vid_width, vid_height);
}
#endif
