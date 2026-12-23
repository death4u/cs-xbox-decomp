/* qgl_w52.c - QGL_Init and GLimp_EnableLogging (Quake 2's qgl_win.c; agent w52).  On the Xbox QGL_Init looks every GL
 * and wgl entry point up in the engine's export table (GetEntityDispatch: none of them is there, so all stay NULL);
 * GL_SetMode never calls it (the Xbox GL layer's XGL_InitQGL 073290 sets the pointers).  The pointer lists are
 * generated (tools/gen_qgl_w52.py, docs/qgl_w22.tsv). */
#include "xgl_w49.h"
#include "qgl_log_w52.h"
#include "w52_test_redirect.h"              /* GetEntityDispatch, FS_Open, FS_Close: the originals in the test build */

void *GetEntityDispatch(const char *name);  /* 0BEF00 (eax = name; xbox_sound_c2.c) */
GLOBAL(void *, glw_hinstOpenGL);            /* 6A8E10: never set on the Xbox */
void *FS_Open(const char *path, const char *options);   /* 046870 (edx = options) */
void FS_Close(void *file);                  /* 046890 (edx = file) */
void FS_FPrintf(void *f, const char *fmt, ...);   /* 0468A0 */
struct tm;
int Q_snprintf(char *buf, int size, const char *fmt, ...);   /* 22CB64 */
GLOBAL(void *, glw_log_fp);                 /* 6A8E20 (globals_w39.ld): the gl.log file */
typedef void *(QGLAPI *qwglGetProcAddress_t)(const char *name);
GLOBAL(qwglGetProcAddress_t, qwglGetProcAddress);   /* 6CE208 (r_w39.h) */
typedef int (QGLAPI *qwglMakeCurrent_t)(int dc, int rc);
GLOBAL(qwglMakeCurrent_t, qwglMakeCurrent);         /* 6CE23C */
typedef int (QGLAPI *qwglDeleteContext_t)(int rc);
GLOBAL(qwglDeleteContext_t, qwglDeleteContext);     /* 6CE230 */
int time(int *t);
struct tm *localtime(const int *t);         /* 22D9D3 */
char *asctime(const struct tm *tm);         /* 22D8C8 */

/* 07ED30: QGL_Init: dllX = qglX = the export table's "glX" for all 336 entry points, the wgl pointers, the extension
 * pointers cleared; returns the (never loaded) OpenGL library handle */
int QGL_Init(const char *dllname, const char *cmdline)
{
    (void)dllname, (void)cmdline;
#include "qgl_init_w52.inc"
    return (int)(long)glw_hinstOpenGL;
}

/* 081140: GLimp_EnableLogging (Xbox: no argument, it toggles): without a log file, opens <root>\gl.log with the time
 * and points every qglX at its logger logX (07BEE0..); with one, closes it and points them back at dllX */
void GLimp_EnableLogging(void)
{
    char buffer[1024];
    struct tm *newtime;
    int aclock;
    int enable = glw_log_fp == 0;

    if (enable) {
        if (!glw_log_fp) {
            time(&aclock);
            newtime = localtime(&aclock);
            asctime(newtime);
            Q_snprintf(buffer, sizeof(buffer), "\\gl.log");
            glw_log_fp = FS_Open(buffer, "wt");
            FS_FPrintf(glw_log_fp, "%s\n", asctime(newtime));
        }
#define QGL_LOG_ON
#include "qgl_log_w52.inc"
#undef QGL_LOG_ON
    } else {
        if (glw_log_fp)
            FS_Close(glw_log_fp);
        glw_log_fp = 0;
#define QGL_LOG_OFF
#include "qgl_log_w52.inc"
#undef QGL_LOG_OFF
    }
}
