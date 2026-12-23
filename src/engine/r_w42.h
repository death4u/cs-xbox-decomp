/* r_w42.h - the engine renderer, continued (agent w42): particles and beams (r_part.c / r_beam.c), client studio
 * rendering, GL_Set2D / GL_Finish2D, gl_draw and gl_rmain leftovers.
 * Builds on r_w22.h ... r_w39.h. */
#ifndef R_W42_H
#define R_W42_H
#include "w42_test_redirect.h"
#include "r_w39.h"

/* ---- particles (hlsdk particle_t, 0x38) ---- */
typedef enum { pt_static, pt_grav, pt_slowgrav, pt_fire, pt_explode, pt_explode2, pt_blob, pt_blob2, pt_vox_slowgrav,
               pt_vox_grav, pt_clientcustom } ptype_t;
typedef struct particle_s {
    vec3_t org;                             /* 00 */
    short color, packedColor;               /* 0C */
    struct particle_s *next;                /* 10 */
    vec3_t vel;                             /* 14 */
    float ramp, die;                        /* 20 */
    ptype_t type;                           /* 28 */
    void (*deathfunc)(struct particle_s *p);                    /* 2C */
    void (*callback)(struct particle_s *p, float frametime);    /* 30 */
    byte context;                           /* 34 */
} particle_t;
_Static_assert(sizeof(particle_t) == 0x38, "particle_t");
GLOBAL(particle_t *, free_particles);     /* 6A81A8 (also cl_w30.h) */
GLOBAL(particle_t *, active_particles);   /* 6A8198 (also cl_w30.h) */
GLOBAL(particle_t *, r_active_tracers);     /* 6A819C */
GLOBAL(int, r_numparticles);                /* 6A81A0: -particles N (at least 512), else 2048 */
GLOBAL(particle_t *, r_particles);          /* 6A81A4 */
GLOBAL(float, r_avelocities[162][3]);       /* 6A7A00: R_EntityParticles' angular velocities */
GLOBAL(float, r_avertexnormals[162][3]);    /* 372A30 */
GLOBAL(float, r_beamlength);                /* 378A70: R_EntityParticles' radius (16) */
GLOBAL(int, ramp1[8]);                      /* 3789C8: the explosion colours */
GLOBAL(int, ramp2[8]);                      /* 3789E8 */
GLOBAL(int, ramp_blob[]);                   /* 378A28 (8 entries; R_DrawParticles may read [8], [9]) */
GLOBAL(cvar_t, tracerlength);               /* 372030 */

/* ---- beams (hlsdk BEAM, 0x7C) ---- */
typedef struct beam_s {
    struct beam_s *next;                    /* 00 */
    int type, flags;                        /* 04 */
    vec3_t source, target, delta;           /* 0C */
    float t, freq, die, width, amplitude;   /* 30 */
    float r, g, b, brightness;              /* 44 */
    float speed, frameRate, frame;          /* 54 */
    int segments, startEntity, endEntity, modelIndex, frameCount;   /* 60 */
    model_t *pFollowModel;                  /* 74 */
    particle_t *particles;                  /* 78 */
} BEAM;
_Static_assert(sizeof(BEAM) == 0x7C, "BEAM");
#define MAX_BEAMS 128
GLOBAL(BEAM *, cl_beams);                   /* 49F680 */
GLOBAL(BEAM *, cl_free_beams);              /* 49F688 */
GLOBAL(BEAM *, cl_active_beams);            /* 49F67C */

/* ---- the network message (R_ParseParticleEffect reads it with MSG_Read* inlined) ---- */
GLOBAL(byte *, net_message_data);           /* 6BA588 */
GLOBAL(int, net_message_cursize);           /* 6BA590 */
GLOBAL(int, msg_readcount);                 /* 748404 */
GLOBAL(int, msg_badread);                   /* 748524 */

/* ---- callees ---- */
int COM_CheckParm(const char *parm);        /* 03F160 (edi = parm) */
int Q_atoi(const char *str);                /* 03DC80 (edx = str) */
GLOBAL(char **, com_argv);                  /* 7482E4 */
void X_AddBlockToListTail(memblock_t *block, memlist_t *list);   /* 0C86F0 (esi = block, edi = list) */
int ran1(void);                             /* 07AA20 */
int RandomLong(int lLow, int lHigh);        /* 07AB40 */
typedef void (*w42_randhook_t)(float *lo, float *hi);
GLOBAL(w42_randhook_t, g_pfnRandomFloatHook);   /* 3785CC (an empty function) */
xreal VectorNormalize(float *v);            /* 1BA870 (ecx = v; pm_math_w2.c) */
GLOBAL(vec3_t, vec3_origin);                /* 551DFC */
void VectorVectors(const float *forward, float *right, float *up);   /* 067860 (edx = forward, ecx = right, esi = up) */
GLOBAL(int, ramp3[6]);                      /* 378A08: the rocket trail's fire colours */
GLOBAL(int, r_tracercount);                 /* 49F684 */
typedef struct { float gravity; } w42_movevars_t;   /* (the head of movevars_t) */
GLOBAL(w42_movevars_t, movevars);           /* 6A9500 */
GLOBAL(int, particletexture);               /* 6E88A4 */
GLOBAL(byte *, host_basepal);               /* 6CE0A0: 8 bytes a colour, the components at 0, 2, 4 */
#define GL_TRIANGLES 4
model_t *CL_GetModelByIndex(int index);     /* 02C200 (edi = index) */
int R_StudioBodyVariations(model_t *mod);   /* 08B9E0 (eax = mod) */
typedef cl_entity_t *(*w42_getuserentfn_t)(int index);
GLOBAL(w42_getuserentfn_t, cl_funcs_pGetUserEntity);   /* 7D6D30: the client dll's HUD_GetUserEntity */
GLOBAL(float, cl_simorg[3]);                /* 74A144 */
float RandomFloat(float flLow, float flHigh);   /* 07AAF0 (returns st0) */
/* ---- 2D drawing ---- */
typedef struct { short startoffset, charwidth; } w42_charinfo_t;
typedef struct { int width, height, rowcount, rowheight; w42_charinfo_t fontinfo[256]; } w42_qfont_t;   /* (the head of qfont_t) */
GLOBAL(w42_qfont_t *, draw_fonts[]);        /* 741EE0: the console fonts, draw_font picks one */
GLOBAL(double, con_color_lastupdate);       /* 438C30: Draw_UpdateConColor's last update (realtime) */
GLOBAL(cvar_t, con_color);                  /* 372154: "255 155 50" */
GLOBAL(int, xgl_activeTexture);             /* 45281C: the Xbox GL layer's active texture stage */
GLOBAL(void *, xgl_boundTexture[4]);        /* 45280C: its texture per stage */
GLOBAL(int, xgl_textureStagesValid);        /* 4527E4: 0 = the stages must be applied again */
void Draw_FillRGBABlend(void *texture, int x, int y, int w, int h, int r, int g, int b, int a);
typedef struct { int width, height, texnum; float sl, tl, sh, th; } w42_glpic_t;   /* qpic_t + glpic_t */
typedef struct { int left, right, top, bottom; } w42_wrect_t;
GLOBAL(w42_glpic_t *, draw_disc);           /* 551958 */
GLOBAL(int, scissor_x);                     /* 551964 */
GLOBAL(int, scissor_y);                     /* 551968 */
GLOBAL(int, scissor_width);                 /* 55196C */
GLOBAL(int, scissor_height);                /* 551970 */
GLOBAL(int, scissor_enabled);               /* 551974 */
void Draw_Pic(int x, int y, w42_glpic_t *pic);
void Draw_EnableScissor(int x, int y, int width, int height);
int IntersectWRect(const w42_wrect_t *r1, const w42_wrect_t *r2, w42_wrect_t *rOut);
void Draw_BeginDisc(void);
int sscanf(const char *s, const char *fmt, ...);
void Con_Printf(const char *fmt, ...);      /* 040790 */

/* RandomFloat as the particle code inlines it (07AAF0): the hook may change lo and hi, then ran1 scaled to [0, 1)
 * on the x87 stack; callers form (hi - lo) * f (+ base) + lo themselves (the order of the additions matters) */
static inline xreal w42_frac(float *lo, float *hi)
{
    xreal fl;
    g_pfnRandomFloatHook(lo, hi);
    fl = ran1() * (xreal)(double)(1.0 / 2147483647.0);
    if (fl > (xreal)(double)0.99999988)
        fl = (float)0.99999988;
    return fl;
}
/* lo + (hi - lo) * f in the original's order: ((hi - lo) * f + lo) */
#define W42_RAND(var, lo_, hi_) do { float _lo = (lo_), _hi = (hi_); xreal _f = w42_frac(&_lo, &_hi); \
    (var) = ((xreal)_hi - _lo) * _f + _lo; } while (0)
/* random + base in the original's order: (((hi - lo) * f + lo) + base) */
#define W42_RANDPLUS(var, lo_, hi_, base) do { float _lo = (lo_), _hi = (hi_); xreal _f = w42_frac(&_lo, &_hi); \
    (var) = ((xreal)_hi - _lo) * _f + _lo + (base); } while (0)
/* base + random in the original's order: ((hi - lo) * f + base + lo) */
#define W42_RANDADD(var, base, lo_, hi_) do { float _lo = (lo_), _hi = (hi_); xreal _f = w42_frac(&_lo, &_hi); \
    (var) = ((xreal)_hi - _lo) * _f + (base) + _lo; } while (0)

/* ---- this module ---- */
void R_InitBeams(void);
void R_InitParticles(void);
void R_EntityParticles(cl_entity_t *ent);
void R_ClearParticles(void);
void R_FreeDeadParticles(particle_t **ppparticles);
void R_RunParticleEffect(const float *org, const float *dir, int color, int count);
void R_ParseParticleEffect(void);
void R_ParticleExplosion(const float *org);
void R_ParticleExplosion2(const float *org, int colorStart, int colorLength);
void R_BlobExplosion(const float *org);
particle_t *R_TracerParticles(const float *org, const float *vel, float life);
void R_UserTracerParticle(const float *org, const float *vel, float life, int colorIndex, float length, byte deathcontext,
                          void (*deathfunc)(particle_t *p));
void R_SparkStreaks(const float *pos, int count, int velocityMin, int velocityMax);
void R_BulletImpactParticles(const float *pos);
void R_FlickerParticles(const float *org);
void R_StreakSplash(const float *pos, const float *dir, int color, int count, float speed, int velocityMin, int velocityMax);
void R_ParticleBurst(const float *org, int size, int color, float life);
void R_LavaSplash(const float *org);
void R_LargeFunnel(const float *org, int reverse);
void R_TeleportSplash(const float *org);
void R_ShowLine(float *start, const float *end);
void R_BloodStream(const float *org, float *ndir, int pcolor, int speed);
void R_Blood(const float *org, float *ndir, int pcolor, int speed);
void R_RocketTrail(float *start, const float *end, int type);
void R_DrawTracers(void);                   /* 086AD0 */
void R_DrawBeams(void);                     /* 089C60 */
void R_BeamSetup(BEAM *pbeam, int modelIndex, const float *end, const float *start, float life, float width, float amplitude,
                 float brightness, float speed);
BEAM *R_BeamLightning(const float *start, const float *end, int modelIndex, float life, float width, float amplitude,
                      float brightness, float speed);
cl_entity_t *R_BeamGetEntity(int index);
float *R_BeamEntityPosition(int index, cl_entity_t *ent);
int R_BeamCull(const float *start, const float *end, int pvsOnly);   /* 0894C0 (edx = start, ecx = end) */
BEAM *R_BeamPoints(const float *start, const float *end, int modelIndex, float life, float width, float amplitude,
                   float brightness, float speed, int startFrame, float framerate, float r, float g, float b);
BEAM *R_BeamCirclePoints(int type, const float *start, const float *end, int modelIndex, float life, float width,
                         float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g,
                         float b);
BEAM *R_BeamFollow(int startEnt, int modelIndex, float life, float width, float r, float g, float b, float brightness);
BEAM *R_BeamEnts(int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness,
                 float speed, int startFrame, float framerate, float r, float g, float b);
BEAM *R_BeamEntPoint(int startEnt, const float *end, int modelIndex, float life, float width, float amplitude,
                     float brightness, float speed, int startFrame, float framerate, float r, float g, float b);
BEAM *R_BeamRing(int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness,
                 float speed, int startFrame, float framerate, float r, float g, float b);
void R_KillDeadBeams(int deadEntity);
void R_BeamKill(int deadEntity);
void R_Implosion(const float *end, float radius, int count, float life);
void FracNoise(float *noise, int divs);
#endif
