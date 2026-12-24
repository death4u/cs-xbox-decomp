#ifndef PLAT_SVT_SPLIT_H
#define PLAT_SVT_SPLIT_H
/* plat_svt_split.h - per-thread copies of the engine's scratch state for the server thread (docs/server_thread.md,
 * section 10).  The trace code (pmove, the box hull, the studio hit-box hulls and their cache) and the bone code
 * (pstudiohdr, rotationmatrix, bonetransform, the bone and slerp temporaries) keep their state in globals.  The server
 * thread (core 1) and the screen (core 0, and its render/job threads) both use them during the overlap.
 *
 * Only the Vita build sees this.  In a file whose functions can run on the server thread, after the global's
 * declaration:
 *     SVT_SPLIT_EXTERN(bonetransform);            (or SVT_SPLIT_DEFINE in the one file that defines the copy)
 *     #define bonetransform SVT_SEL(bonetransform)
 * Every use of the name in the rest of the file then means the server thread's copy on the server thread and the
 * original global on every other thread.  The selection reads the thread register (TPIDRURO: one mrc, hoisted out
 * of loops by the compiler) and compares it with the server thread's, saved when that thread starts.
 * The test build does not include this header: the game C is unchanged there. */
/* (the game files include it only under PLATFORM_VITA; plat_svt.c always) */
extern void *g_svt_server_tp;                 /* the server thread's TPIDRURO (plat_svt.c); never a thread's before */
#ifdef SVT_HOST                               /* tools/svt_host_test.c: a per-thread address stands in for the register */
extern __thread char svt_host_tls;            /* plat_svt.c (one per thread, the same in every file) */
static inline void *svt_thread_pointer(void) { return &svt_host_tls; }
#else
static inline void *svt_thread_pointer(void)
{
    void *t;
    __asm__("mrc p15, 0, %0, c13, c0, 3" : "=r"(t));   /* not volatile: the same value for the whole function */
    return t;
}
#endif
#define SVT_ON_SERVER() (svt_thread_pointer() == g_svt_server_tp)
#define SVT_SEL(x) (*(SVT_ON_SERVER() ? &svt_sv_##x : &x))
#define SVT_SPLIT_EXTERN(x) extern __typeof__(x) svt_sv_##x
#define SVT_SPLIT_DEFINE(x) __typeof__(x) svt_sv_##x
#endif
