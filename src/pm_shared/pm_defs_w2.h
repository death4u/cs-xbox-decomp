/* pm_defs_w2.h - player movement structures as the Xbox build lays them out (checked against default.xbe).
 * Same as hlsdk pm_defs.h except: physent_t is 0xD4 bytes (the fields after movetype are not checked) and
 * playermove_t's user fields are 12 bytes shorter (numphysent at 0x240, fuser2 at 0x20C), and playermove_t has one more sound callback at 4BA6C (PM_TraceTexture moves to 4BA70). */
#ifndef PM_DEFS_W2_H
#define PM_DEFS_W2_H
#include "bspfile.h"

#define MAX_PHYSENTS 600
#define MAX_MOVEENTS 64
#define MAX_CLIP_PLANES 5
#define PM_NORMAL 0
#define PM_STUDIO_IGNORE 1
#define PM_STUDIO_BOX 2
#define PM_GLASS_IGNORE 4
#define PM_WORLD_ONLY 8
#define SOLID_NOT 0
#define SOLID_BSP 4
#define MOD_STUDIO 3
#define STUDIO_TRACE_HITBOX 0x200

typedef unsigned char byte;
/* constants exactly as the original's double/float values (gcc gives x87 constants long double precision) */
#define D(x) ((double)(x))
#define F(x) ((float)(x))
/* square root of an x87 intermediate without rounding it to double first */
#ifdef XREAL_X87
static inline xreal xsqrt(xreal x) { __asm__("fsqrt" : "+t"(x)); return x; }
#else
#define xsqrt(x) sqrt(x)
#endif
/* functions returning pmtrace_t by value: the Xbox (MSVC) caller pops the hidden return pointer */
#if defined(__i386__) && defined(__GNUC__)
#define PMRET __attribute__((callee_pop_aggregate_return(0)))
#else
#define PMRET
#endif

/* model_t: only the fields the movement code reads (GoldSrc layout) */
typedef struct model_s {
    char name[64];
    int needload;
    int type;                 /* 44 */
    int numframes, synctype;
    int flags;                /* 50 */
    vec3_t mins, maxs;        /* 54 60 */
    byte pad6c[0xd0 - 0x6c];
    hull_t hulls[4];          /* D0 */
} model_t;

typedef struct pmtrace_s {
    int allsolid, startsolid, inopen, inwater;
    float fraction;
    vec3_t endpos;
    pmplane_t plane;
    int ent;
    vec3_t deltavelocity;
    int hitgroup;
} pmtrace_t;              /* 0x44 */

typedef struct usercmd_s {
    short lerp_msec;
    byte msec;
    vec3_t viewangles;        /* 04 */
    float forwardmove, sidemove, upmove;   /* 10 14 18 */
    byte lightlevel;          /* 1C */
    unsigned short buttons;   /* 1E */
    byte impulse, weaponselect;
    int impact_index;
    vec3_t impact_position;
} usercmd_t;              /* 0x34 */

typedef struct physent_s {
    char name[32];
    int player;               /* 20 */
    vec3_t origin;            /* 24 */
    model_t *model;           /* 30 */
    model_t *studiomodel;     /* 34 */
    vec3_t mins, maxs;        /* 38 44 */
    int info;                 /* 50 */
    vec3_t angles;            /* 54 */
    int solid;                /* 60 */
    int skin;                 /* 64 */
    int rendermode;           /* 68 */
    float frame;              /* 6C */
    int sequence;             /* 70 */
    byte controller[4];       /* 74 */
    byte blending[2];         /* 78 */
    int movetype;             /* 7C */
    int takedamage, blooddecal, team, classnumber;
    int iuser1, iuser2, iuser3, iuser4;
    float fuser1, fuser2, fuser3, fuser4;
    vec3_t vuser1, vuser2, vuser3;
} physent_t;              /* 0xD4 */

typedef struct movevars_s {
    float gravity, stopspeed, maxspeed, spectatormaxspeed, accelerate, airaccelerate, wateraccelerate, friction;
    float edgefriction, waterfriction, entgravity, bounce, stepsize, maxvelocity, zmax, waveHeight;
    int footsteps;            /* 40 */
    char skyName[32];
    float rollangle, rollspeed;
    float skycolor_r, skycolor_g, skycolor_b;
    float skyvec_x, skyvec_y, skyvec_z;
} movevars_t;
typedef struct playermove_s {
    int player_index;
    int server, multiplayer;
    float time, frametime;
    vec3_t forward, right, up;
    vec3_t origin;            /* 38 */
    vec3_t angles, oldangles, velocity, movedir, basevelocity;   /* 44 50 5C 68 74 */
    vec3_t view_ofs;          /* 80 */
    float flDuckTime;         /* 8C */
    int bInDuck;
    int flTimeStepSound, iStepLeft;
    float flFallVelocity;     /* 9C */
    vec3_t punchangle;        /* A0 */
    float flSwimTime, flNextPrimaryAttack;
    int effects, flags;       /* B4 B8 */
    int usehull;              /* BC */
    float gravity, friction;
    int oldbuttons;
    float waterjumptime;
    int dead, deadflag, spectator, movetype;   /* D0 .. DC */
    int onground, waterlevel, watertype, oldwaterlevel;   /* E0 .. EC */
    char sztexturename[256];  /* F0 */
    char chtexturetype;       /* 1F0 */
    float maxspeed, clientmaxspeed;
    int iuser1, iuser2, iuser3;   /* 1FC: observer mode, observer target, ... */
    int user_208;             /* 208: iuser4 or fuser1 (one of them is missing on the Xbox) */
    float fuser2;             /* 20C: stamina after a jump */
    float fuser3, fuser4;     /* 210 214: (not checked) */
    vec3_t vuser1, vuser2, vuser3;   /* 218 .. (not checked) */
    int user_23c;
    int numphysent;           /* 240 */
    physent_t physents[MAX_PHYSENTS];   /* 244 */
    int nummoveent;
    physent_t moveents[MAX_MOVEENTS];
    int numvisent;
    physent_t visents[MAX_PHYSENTS];
    usercmd_t cmd;            /* 4190C */
    int numtouch;
    pmtrace_t touchindex[MAX_PHYSENTS];
    char physinfo[256];
    struct movevars_s *movevars;   /* 4B9A4 */
    vec3_t player_mins[4];    /* 4B9A8 */
    vec3_t player_maxs[4];    /* 4B9D8 */
    const char *(*PM_Info_ValueForKey)(const char *s, const char *key);   /* 4BA08 */
    void (*PM_Particle)(float *origin, int color, float life, int zpos, int zvel);
    int (*PM_TestPlayerPosition)(float *pos, pmtrace_t *ptrace);
    void (*Con_NPrintf)(int idx, char *fmt, ...);
    void (*Con_DPrintf)(char *fmt, ...);
    void (*Con_Printf)(char *fmt, ...);
    double (*Sys_FloatTime)(void);
    void (*PM_StuckTouch)(int hitent, pmtrace_t *ptraceresult);
    int (*PM_PointContents)(float *p, int *truecontents);
    int (*PM_TruePointContents)(float *p);
    int (*PM_HullPointContents)(hull_t *hull, int num, float *p);     /* 4BA30 */
    pmtrace_t (PMRET *PM_PlayerTrace)(float *start, float *end, int traceFlags, int ignore_pe);
    pmtrace_t *(*PM_TraceLine)(float *start, float *end, int flags, int usehull, int ignore_pe);
    int (*RandomLong)(int lLow, int lHigh);
    float (*RandomFloat)(float flLow, float flHigh);
    int (*PM_GetModelType)(model_t *mod);
    void (*PM_GetModelBounds)(model_t *mod, float *mins, float *maxs);
    hull_t *(*PM_HullForBsp)(physent_t *pe, float *offset);
    float (*PM_TraceModel)(physent_t *pEnt, float *start, float *end, trace_t *trace);   /* 4BA50 */
    int (*COM_FileSize)(char *filename);
    byte *(*COM_LoadFile)(char *path, int usehunk, int *pLength);
    void (*COM_FreeFile)(void *buffer);
    char *(*memfgets)(byte *pMemFile, int fileSize, int *pFilePos, char *pBuffer, int bufferSize);   /* 4BA60 */
    int runfuncs;
    void (*PM_PlaySound)(int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch);
    void (*PM_PlaySoundAlt)(int channel, const char *sample, float volume, float attenuation, int fFlags, int pitch);   /* 4BA6C, Xbox only */
    const char *(*PM_TraceTexture)(int ground, float *vstart, float *vend);
    void (*PM_PlaybackEventFull)(int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2, int iparam1, int iparam2, int bparam1, int bparam2);
    pmtrace_t (PMRET *PM_PlayerTraceEx)(float *start, float *end, int traceFlags, int (*pfnIgnore)(physent_t *pe));   /* 4BA78 */
    int (*PM_TestPlayerPositionEx)(float *pos, pmtrace_t *ptrace, int (*pfnIgnore)(physent_t *pe));
    pmtrace_t *(*PM_TraceLineEx)(float *start, float *end, int flags, int usehull, int (*pfnIgnore)(physent_t *pe));
} playermove_t;

typedef int (*pfnIgnore)(physent_t *pe);

_Static_assert(sizeof(physent_t) == 0xD4, "physent_t");
_Static_assert(__builtin_offsetof(playermove_t, numphysent) == 0x240, "numphysent");
_Static_assert(__builtin_offsetof(playermove_t, cmd) == 0x4190C, "cmd");
_Static_assert(__builtin_offsetof(playermove_t, movevars) == 0x4B9A4, "movevars");
_Static_assert(__builtin_offsetof(playermove_t, PM_HullPointContents) == 0x4BA30, "fn");
_Static_assert(__builtin_offsetof(playermove_t, PM_PlayerTraceEx) == 0x4BA78, "fn2");
_Static_assert(__builtin_offsetof(playermove_t, PM_TraceTexture) == 0x4BA70, "fn3");
_Static_assert(__builtin_offsetof(model_t, hulls) == 0xD0, "hulls");
#endif
