#ifndef REF_PARAMS_C2_H
#define REF_PARAMS_C2_H
/* ref_params_c2.h: what the engine and the client DLL exchange to set up the view (hlsdk common/ref_params.h) */
#include "cl_dll_c2.h"
typedef struct { byte _pad[0x64]; float rollangle, rollspeed; } movevars_t;      /* only what the view code reads */
typedef struct ref_params_s {
    vec3_t vieworg, viewangles;              /* 00: output */
    vec3_t forward, right, up;               /* 18 */
    float frametime, time;                   /* 3C */
    int intermission, paused, spectator, onground, waterlevel;       /* 44 */
    vec3_t simvel, simorg;                   /* 58 */
    vec3_t viewheight;                       /* 70 */
    float idealpitch;
    vec3_t cl_viewangles;                    /* 80 */
    int health;                              /* 8C */
    vec3_t crosshairangle;                   /* 90 */
    float viewsize;                          /* 9C */
    vec3_t punchangle;                       /* A0 */
    int maxclients, viewentity, playernum, max_entities, demoplayback, hardware;     /* AC */
    int smoothing;                           /* C4 */
    usercmd_t *cmd;
    movevars_t *movevars;                    /* CC */
    int viewport[4];
    int nextView, onlyClientDraw;            /* E0 */
} ref_params_t;
_Static_assert(__builtin_offsetof(ref_params_t, simvel) == 0x58 && __builtin_offsetof(ref_params_t, viewsize) == 0x9C && __builtin_offsetof(ref_params_t, smoothing) == 0xC4 && __builtin_offsetof(ref_params_t, movevars) == 0xCC, "ref_params_t");
#endif
