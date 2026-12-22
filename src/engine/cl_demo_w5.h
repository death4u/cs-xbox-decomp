/* cl_demo_w5.h - demo types shared by cl_demo_w4.c / cl_demo_w5.c (same layout as the w4 file's own typedefs) */
#ifndef CL_DEMO_W5_H
#define CL_DEMO_W5_H
#include "engine_w4.h"
#include "filesystem_w4.h"
/* a float variable the original keeps in memory: gcc (x87, excess precision) would otherwise keep it unrounded */
#ifdef XREAL_X87
static inline float F32(xreal x) { volatile float f = x; return f; }
#else
#define F32(x) ((float)(x))
#endif
typedef struct cvar_s { const char *name; char *string; int flags; float value; struct cvar_s *next; } cvar_t;
/* hlsdk ref_params.h (0xE8) */
typedef struct {
    float vieworg[3];                     /* 00 */
    float viewangles[3];                  /* 0C */
    float forward[3], right[3], up[3];    /* 18 */
    float frametime, time;                /* 3C */
    int intermission, paused, spectator, onground, waterlevel; /* 44 */
    float simvel[3];                      /* 58 */
    float simorg[3];                      /* 64 */
    float viewheight[3];                  /* 70 */
    float idealpitch;                     /* 7C */
    float cl_viewangles[3];               /* 80 */
    int health;                           /* 8C */
    float crosshairangle[3];              /* 90 */
    float viewsize;                       /* 9C */
    float punchangle[3];                  /* A0 */
    int maxclients, viewentity, playernum, max_entities, demoplayback, hardware, smoothing; /* AC */
    void *cmd;                            /* C8 */
    void *movevars;                       /* CC */
    int viewport[4];                      /* D0 */
    int nextView, onlyClientDraw;         /* E0 */
} ref_params_t;
typedef struct {
    float time;
    ref_params_t rp;                      /* +04 */
    unsigned char cmd[0x34];              /* +EC: usercmd_t */
    unsigned char movevars[0x84];         /* +120: movevars_t (Xbox layout) */
    float view[3];                        /* +1A4 */
    int viewmodel;                        /* +1B0 */
} demo_info_t;
typedef struct sizebuf_s { const char *buffername; int flags; unsigned char *data; int maxsize; int cursize; } sizebuf_t;
#endif
