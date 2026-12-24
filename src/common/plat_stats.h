#ifndef PLAT_STATS_H
#define PLAT_STATS_H
/* plat_stats.h - frame statistics of the Vita build (src/platform/vita/plat_stats.c): stage marks in the host frame.
 * Only the Vita build (PLATFORM_VITA) sees them: in the test build they are nothing, the game C stays the original. */
enum {
    PSTAGE_PRE,         /* file cache, commands, client data, CL_Move with a local server */
    PSTAGE_SERVER,      /* SV_Frame */
    PSTAGE_CLIENT,      /* the client's input and frame: CL_Move, ClientDLL_Frame */
    PSTAGE_NET,         /* CL_ReadPackets and prediction */
    PSTAGE_CLMISC,      /* voice, resend, fade, auth, the client DLL's frame callback */
    PSTAGE_RENDER,      /* SCR_UpdateScreen: the world, the HUD, the menus and the GPU submission */
    PSTAGE_SOUND,       /* the dynamic lights, the listener and the sound manager's update */
    PSTAGE_POST,        /* host_speeds, stats */
    PSTAGE_COUNT
};
#ifdef PLATFORM_VITA
extern int g_plat_stats;
void plat_stat_frame_begin(void);
void plat_stat_mark(int stage);           /* the time since the last mark counts for the stage that ran: give the next one */
void plat_stat_frame_end(void);
#define PLAT_STAT_BEGIN() do { if (g_plat_stats) plat_stat_frame_begin(); } while (0)
#define PLAT_STAT(s) do { if (g_plat_stats) plat_stat_mark(s); } while (0)
#define PLAT_STAT_END() do { if (g_plat_stats) plat_stat_frame_end(); } while (0)
#else
#define PLAT_STAT_BEGIN() ((void)0)
#define PLAT_STAT(s) ((void)0)
#define PLAT_STAT_END() ((void)0)
#endif
#endif
