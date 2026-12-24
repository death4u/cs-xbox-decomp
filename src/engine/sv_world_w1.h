/* sv_world_w1.h - engine-side edict, entvars and brush model layout (from the access patterns of default.xbe; the
 * Xbox build matches GoldSrc except that mnode_t/mleaf_t keep float minmaxs).  Candidates for a shared header. */
#ifndef SV_WORLD_W1_H
#define SV_WORLD_W1_H
#include "bspfile.h"

typedef int string_t;
typedef int qboolean;
typedef struct edict_s edict_t;

typedef struct link_s { struct link_s *prev, *next; } link_t;

typedef struct entvars_s {
    string_t classname, globalname;
    vec3_t origin, oldorigin, velocity, basevelocity, clbasevelocity, movedir;
    vec3_t angles, avelocity, punchangle, v_angle;
    vec3_t endpos, startpos;
    float impacttime, starttime;
    int fixangle;
    float idealpitch, pitch_speed, ideal_yaw, yaw_speed;
    int modelindex;                 /* +0B4 */
    string_t model;                 /* +0B8 */
    int viewmodel, weaponmodel;
    vec3_t absmin, absmax;          /* +0C4, +0D0 */
    vec3_t mins, maxs, size;        /* +0DC, +0E8, +0F4 */
    float ltime, nextthink;
    int movetype, solid;            /* +108, +10C */
    int skin, body, effects;
    float gravity, friction;
    int light_level;
    int sequence, gaitsequence;
    float frame, animtime, framerate;
    unsigned char controller[4], blending[2];
    float scale;
    int rendermode;
    float renderamt;
    vec3_t rendercolor;
    int renderfx;
    float health, frags;
    int weapons;
    float takedamage;
    int deadflag;
    vec3_t view_ofs;
    int button, impulse;
    edict_t *chain, *dmg_inflictor, *enemy, *aiment, *owner, *groundentity;
    int spawnflags, flags;
    int colormap, team;
    float max_health, teleport_time, armortype, armorvalue;
    int waterlevel, watertype;
    string_t target, targetname, netname, message;
    float dmg_take, dmg_save, dmg, dmgtime;
    string_t noise, noise1, noise2, noise3;
    float speed, air_finished, pain_finished, radsuit_finished;
    edict_t *pContainingEntity;
    int playerclass;
    float maxspeed, fov;
    int weaponanim, pushmsec;
    int bInDuck, flTimeStepSound, flSwimTime, flDuckTime, iStepLeft;
    float flFallVelocity;
    int gamestate, oldbuttons, groupinfo;   /* groupinfo +240 */
    int iuser1, iuser2, iuser3, iuser4;
    float fuser1, fuser2, fuser3, fuser4;
    vec3_t vuser1, vuser2, vuser3;  /* the Xbox entvars_t is 12 bytes shorter than the SDK's (edicts are 0x318 apart):
                                     * one vec3 of the tail is missing; which one is not verified yet */
    edict_t *euser1, *euser2, *euser3, *euser4;
} entvars_t;

#define MAX_ENT_LEAFS 48
struct edict_s {
    qboolean free;
    int serialnumber;
    link_t area;
    int headnode;
    int num_leafs;
    short leafnums[MAX_ENT_LEAFS];
    float freetime;
    void *pvPrivateData;
    entvars_t v;                    /* +080 */
};

typedef struct mnode_s {
    int contents, visframe;
    float minmaxs[6];
    struct mnode_s *parent;
    mplane_t *plane;                /* +24 */
    struct mnode_s *children[2];    /* +28 */
    unsigned short firstsurface, numsurfaces;
} mnode_t;                          /* 0x34 */
typedef struct mleaf_s {
    int contents, visframe;
    float minmaxs[6];
    struct mnode_s *parent;
    unsigned char *compressed_vis;
    void *efrags;
    void **firstmarksurface;
    int nummarksurfaces, key;
    unsigned char ambient_sound_level[4];
} mleaf_t;                          /* 0x3C */

typedef enum { mod_brush, mod_sprite, mod_alias, mod_studio } modtype_t;
typedef struct model_s {
    char name[64];
    qboolean needload;
    modtype_t type;                 /* +44 */
    int numframes, synctype, flags;
    vec3_t mins, maxs;
    float radius;
    int firstmodelsurface, nummodelsurfaces;
    int numsubmodels; void *submodels;
    int numplanes; mplane_t *planes;
    int numleafs; mleaf_t *leafs;   /* +8C */
    int numvertexes; void *vertexes;
    int numedges; void *edges;
    int numnodes; mnode_t *nodes;   /* +A4 */
    int numtexinfo; void *texinfo;
    int numsurfaces; void *surfaces;
    int numsurfedges; int *surfedges;
    int numclipnodes; dclipnode_t *clipnodes;
    int nummarksurfaces; void **marksurfaces;
    hull_t hulls[4];                /* +D0 */
} model_t;

typedef struct areanode_s {
    int axis;                       /* -1 = leaf node */
    float dist;
    struct areanode_s *children[2];
    link_t trigger_edicts, solid_edicts;
} areanode_t;                       /* 0x20 */

#define SOLID_NOT 0
#define SOLID_TRIGGER 1
#define SOLID_BBOX 2
#define SOLID_SLIDEBOX 3
#define SOLID_BSP 4
#define MOVETYPE_PUSH 7
#define MOVETYPE_FOLLOW 12
#define MOVETYPE_PUSHSTEP 13

_Static_assert(__builtin_offsetof(edict_t, v) == 0x80 && sizeof(edict_t) == 0x318, "edict");
_Static_assert(__builtin_offsetof(entvars_t, modelindex) == 0xB4, "modelindex");
_Static_assert(__builtin_offsetof(entvars_t, solid) == 0x10C, "solid");
_Static_assert(__builtin_offsetof(entvars_t, aiment) == 0x194, "aiment");
_Static_assert(__builtin_offsetof(entvars_t, groupinfo) == 0x240, "groupinfo");
_Static_assert(__builtin_offsetof(model_t, hulls) == 0xD0, "hulls");
_Static_assert(sizeof(mnode_t) == 0x34 && sizeof(mleaf_t) == 0x3C, "bsp nodes");

typedef struct moveclip_s {
    vec3_t boxmins, boxmaxs;        /* enclose the test object along the entire move */
    float *mins, *maxs;             /* size of the moving object */
    vec3_t mins2, maxs2;            /* size when clipping against monsters */
    const float *start, *end;
    trace_t trace;                  /* +40 */
    short type, ignoretrans;        /* +78 */
    edict_t *passedict;             /* +7C */
    qboolean monsterClipBrush;      /* +80 */
} moveclip_t;
_Static_assert(sizeof(moveclip_t) == 0x84, "moveclip");
/* SV_Move_r (world_w1.c): a reentrant SV_Move with the caller's scratch (docs/jobs.md "Bot vision") */
typedef struct {
    hull_t box;                     /* the box hull of a non-BSP solid (SV_HullForEntity's box_hull) */
    mplane_t planes[6];             /* its planes (box_planes) */
    int on_worker;                  /* 1: give up (bail) on what needs shared state: studio hulls, ShouldCollide */
    int bail;                       /* out: gave up, run the real SV_Move */
    int wrote_trace_ent;            /* out: SV_Move would have stored gGlobalVariables.trace_ent = trace_ent */
    edict_t *trace_ent;
} sv_trace_scratch_t;
trace_t SV_Move_r(const float *start, float *mins, float *maxs, const float *end, int type, edict_t *passedict, int monsterClipBrush, sv_trace_scratch_t *s);

#define MOVE_NORMAL 0
#define MOVE_NOMONSTERS 1
#define MOVE_MISSILE 2
#define FL_MONSTER (1 << 5)
#define FL_MONSTERCLIP (1 << 23)
#define FL_FLY (1 << 0)
#define FL_SWIM (1 << 1)
#define FL_CLIENT (1 << 3)
#define FL_ONGROUND (1 << 9)
#define FL_PARTIALGROUND (1 << 10)
#define FL_KILLME (1 << 30)
#define FL_WORLDBRUSH (1 << 25)

typedef struct globalvars_s {
    float time, frametime, force_retouch;
    string_t mapname, startspot;
    float deathmatch, coop, teamplay, serverflags, found_secrets;
    vec3_t v_forward, v_up, v_right;
    float trace_allsolid, trace_startsolid, trace_fraction;     /* +4C */
    vec3_t trace_endpos, trace_plane_normal;
    float trace_plane_dist;
    edict_t *trace_ent;                                         /* +74 */
    float trace_inopen, trace_inwater;
    int trace_hitgroup, trace_flags;
    int msg_entity, cdAudioTrack, maxClients, maxEntities;
    const char *pStringBase;
    void *pSaveData;
    vec3_t vecLandmarkOffset;
} globalvars_t;
_Static_assert(__builtin_offsetof(globalvars_t, trace_ent) == 0x74, "globalvars");

typedef struct cvar_s { const char *name; const char *string; int flags; float value; struct cvar_s *next; } cvar_t;

/* the game DLL's exports (DLL_FUNCTIONS) */
typedef struct {
    void (*pfnGameInit)(void);
    int (*pfnSpawn)(edict_t *);
    void (*pfnThink)(edict_t *);
    void (*pfnUse)(edict_t *, edict_t *);
    void (*pfnTouch)(edict_t *, edict_t *);
    void (*pfnBlocked)(edict_t *, edict_t *);
    void (*pfnKeyValue)(edict_t *, void *);
    void (*pfnSave)(edict_t *, void *);
    int (*pfnRestore)(edict_t *, void *, int);
    void (*pfnSetAbsBox)(edict_t *);
    void *pfnSaveWriteFields, *pfnSaveReadFields, *pfnSaveGlobalState, *pfnRestoreGlobalState, *pfnResetGlobalState;
    void *pfnClientConnect, *pfnClientDisconnect, *pfnClientKill, *pfnClientPutInServer, *pfnClientCommand;
    void *pfnClientUserInfoChanged, *pfnServerActivate, *pfnServerDeactivate, *pfnPlayerPreThink, *pfnPlayerPostThink;
    void (*pfnStartFrame)(void);    /* +64 */
} DLL_FUNCTIONS_w1;

/* utilities of the original (common.c), register calls there */
int Q_strlen(const char *s);
void Q_memcpy(void *dst, const void *src, int n);
void Q_memset(void *dst, int c, int n);
#endif
