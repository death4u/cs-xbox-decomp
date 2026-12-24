#ifndef PLAT_SVT_H
#define PLAT_SVT_H
/* plat_svt.h - the server thread of the Vita build (src/platform/vita/plat_svt.c, docs/server_thread.md).
 * By default (csx.cfg server_thread=0 turns it off) the listen server's frame (SV_Frame) runs on core 1 while the main thread draws the
 * screen (SCR_UpdateScreen) on core 0.  The game C only carries the hooks below, inside #ifdef PLATFORM_VITA: the
 * test build never sees them and the original code stays as it was.
 *
 * Hooks:
 *   PLAT_SVT_SERVER_GATE()  at the entry of a function that touches state the screen also touches: on the server
 *                           thread it waits until the screen is drawn, so those touches keep the order of the
 *                           serial frame (the screen first).  Anywhere else it is a load and a branch.
 *   PLAT_SVT_CLIENT_GATE()  at the entry of a function the screen rarely needs but the server uses all the time:
 *                           on the main thread during the overlap it waits until the server has finished its frame
 *                           or waits at a server gate, so it never meets the server in the middle of that state.
 *   PLAT_SVT_GATE()         both: the server waits for the screen, the screen for the server's park or end; for
 *                           state either side changes only now and then (cvars, cache blocks).
 *   PLAT_SVT_SCREEN_PM()    at the entry of a function that uses pmove / the trace hulls: on the screen's side
 *                           during the overlap, a client gate, then pmove = the client's until the screen is done.
 *   PLAT_SVT_LOCK()/UNLOCK() around state whose order does not matter (the cache LRU list).
 *   plat_svt_on_server()    1 on the server thread (va() gives it its own buffers). */
#ifdef PLATFORM_VITA
extern volatile int g_plat_svt_overlap;       /* 1 while SV_Frame runs on core 1 and the screen is drawn */
void plat_svt_server_gate(void);
void plat_svt_client_gate(void);
void plat_svt_lock(void);
void plat_svt_unlock(void);
int plat_svt_on_server(void);
char *plat_svt_va(const char *fmt, __builtin_va_list ap);
int plat_svt_frame(void);                     /* Host_RunFrame: SV_Frame on core 1 + the screen here; 0: do it serially */
void *plat_svt_client_pmove(void);            /* the client's pmove of this frame */
void plat_svt_screen_pm(void);
void plat_svt_register_screen_thread(void);   /* a render worker doing part of SCR_UpdateScreen: call once on that thread */
#define PLAT_SVT_SERVER_GATE() do { if (g_plat_svt_overlap) plat_svt_server_gate(); } while (0)
#define PLAT_SVT_CLIENT_GATE() do { if (g_plat_svt_overlap) plat_svt_client_gate(); } while (0)
#define PLAT_SVT_GATE() do { if (g_plat_svt_overlap) { plat_svt_server_gate(); plat_svt_client_gate(); } } while (0)
#define PLAT_SVT_SCREEN_PM() do { if (g_plat_svt_overlap) plat_svt_screen_pm(); } while (0)
#define PLAT_SVT_LOCK() do { if (g_plat_svt_overlap) plat_svt_lock(); } while (0)
#define PLAT_SVT_UNLOCK() do { if (g_plat_svt_overlap) plat_svt_unlock(); } while (0)
#else
#define PLAT_SVT_SERVER_GATE() ((void)0)
#define PLAT_SVT_CLIENT_GATE() ((void)0)
#define PLAT_SVT_GATE() ((void)0)
#define PLAT_SVT_SCREEN_PM() ((void)0)
#define PLAT_SVT_LOCK() ((void)0)
#define PLAT_SVT_UNLOCK() ((void)0)
#endif
#endif
