/* cl_w37.h - client engine continued (cl_tent.c effects, CL_ParseTEnt, client commands), agent w37.
 * Builds on cl_w35.h (TEMPENTITY offsets, the temp entity pool, cl_tentres[]). */
#ifndef CL_W37_H
#define CL_W37_H
#include "cl_w35.h"
#include "w37_test_redirect.h"   /* after the others: its #undefs win */

#ifdef DECOMP_TEST
#define W37FN(f) w37o_##f
#else
#define W37FN(f) f
#endif

/* TEMPENTITY fields (the cl_entity_t at TE_ENTITY) used by the effects */
#define TE_VEL (TE_ENTITY + ENT_BASEVEL)  /* entity.baseline.origin: the velocity */
#define TE_RENDERAMT 0x249                /* byte: entity.curstate.renderamt */
#define TE_FRAME 0x262                    /* float: entity.curstate.frame */
#define TE_SCALE 0x266                    /* float: entity.curstate.scale */
#define TE_RENDERMODE 0x26A               /* int: entity.curstate.rendermode */
#define TE_ORIGIN (TE_ENTITY + ENT_ORIGIN_W35)
#define TE_ANGLES (TE_ENTITY + ENT_ANGLES_W35)
#define FTENT_SINEWAVE 0x1
#define kRenderTransAlpha_W37 4

/* efx_api_t (371448) entries called through the table */
typedef byte *(*w37_tentallocfn_t)(const float *org, model_t *model);
GLOBAL(w37_tentallocfn_t, efx_CL_TempEntAlloc); /* 371550: CL_TempEntAlloc (03A950) */

model_t *CL_GetModelByIndex(int index);   /* 02C200 (edi = index) */
float RandomFloat(float flLow, float flHigh); /* 07AAF0 */

void R_FizzEffect(byte *ent, int modelIndex, int density);
/* RandomFloat, inlined by the original (07AAF0): the hook, then ran1 scaled into [lo, hi) on the x87 stack */
typedef void (*w37_randhook_t)(float *, float *);
GLOBAL(w37_randhook_t, g_pfnRandomFloatHook); /* 3785CC (an empty function) */
int ran1(void);                           /* 07AA20 */
int R_StudioBodyVariations(model_t *mod); /* 08B9E0 (eax = mod) */
#define MOD_TYPE_W37 0x44
#define MOD_CACHE_W37 0x184               /* cache.data: the msprite_t (numframes at +0xC) */
void R_Bubbles(const float *mins, const float *maxs, float height, int modelIndex, int count, float speed);
void R_BubbleTrail(const float *start, const float *end, float height, int modelIndex, int count, float speed);
/* R_Projectile */
GLOBAL(w37_tentallocfn_t, efx_CL_TempEntAllocHigh); /* 371558: CL_TempEntAllocHigh (03AA30) */
#define TE_ENTMODEL (TE_ENTITY + ENT_MODEL_W35)
#define TE_BASERENDERAMT 0x53             /* byte: entity.baseline.renderamt */
#define TE_RENDERFX 0x26E                 /* int: entity.curstate.renderfx */
#define TE_FRAMERATE 0x276                /* float: entity.curstate.framerate */
#define TE_CURSTATE_27A 0x27A             /* int: cleared by R_Projectile */
#define TE_RENDERCOLOR 0x29E              /* byte[3]: entity.curstate.rendercolor */
#define FTENT_SPRANIMATE 0x100
#define FTENT_SPRANIMATELOOP 0x10000
#define FTENT_COLLIDEALL 0x1000
#define FTENT_PERSIST 0x2000
#define FTENT_COLLIDEKILL 0x4000
void VectorAngles(const float *forward, float *angles); /* 067910 (ecx, edx) */
void R_Projectile(float *origin, float *velocity, int modelIndex, int life, int owner, void *hitcallback);
/* R_Sprite_Trail */
#define FTENT_COLLIDEWORLD 0x20
#define FTENT_FADEOUT 0x80
#define FTENT_SPRCYCLE 0x800
#define FTENT_SLOWGRAVITY 0x8
#define kRenderGlow_W37 3
#define kRenderFxNoDissipation_W37 14
void R_Sprite_Trail(int type, float *start, float *end, int modelIndex, int count, float life, float size, float amp,
                    int renderamt, float speed);
/* R_TempSphereModel */
#define TE_EFFECTS 0x256                  /* short: entity.curstate.effects */
#define TE_BODY 0x27A                     /* int: entity.curstate.body */
#define TE_AVEL (TE_ENTITY + 0x58)        /* entity.baseline.angles: the angular velocity */
#define FTENT_GRAVITY 0x2
#define FTENT_ROTATE 0x4
#define FTENT_SMOKETRAIL 0x10
#define FTENT_FLICKER 0x40
void R_TempSphereModel(float *pos, float speed, float life, int count, int modelIndex);
/* R_BreakModel: the BREAK_* flags of TE_BREAKMODEL */
#define BREAK_TYPEMASK_W37 0x4F
#define BREAK_GLASS_W37 0x01
#define BREAK_SMOKE_W37 0x10
#define BREAK_TRANS_W37 0x20
#define kRenderTransTexture_W37 2
void R_BreakModel(float *pos, float *size, float *dir, float random, float life, int count, int modelIndex, char flags);
/* R_TempModel, R_SparkShower, R_TempSprite */
typedef byte *(*w37_tentallocnmfn_t)(const float *org);
GLOBAL(w37_tentallocnmfn_t, efx_CL_TempEntAllocNoModel); /* 371554: CL_TempEntAllocNoModel (03A9C0) */
#define TE_BOUNCE_SHELL_W37 1
#define TE_BOUNCE_SHOTSHELL_W37 2
#define BOUNCE_SHELL_W37 0x20
#define BOUNCE_SHOTSHELL_W37 0x80
#define FTENT_SPARKSHOWER 0x20000
byte *R_TempModel(float *pos, float *dir, float *angles, float life, int modelIndex, int soundtype);
void R_SparkShower(float *pos);
byte *R_TempSprite(float *pos, float *dir, float scale, int modelIndex, int rendermode, int renderfx, float a, float life,
                   int flags);
/* R_Sprite_Spray, R_Spray */
void R_Sprite_Spray(float *pos, float *dir, int modelIndex, int count, int speed, int spread);
void R_Spray(float *pos, float *dir, int modelIndex, int count, int speed, int spread, int rendermode);
/* R_PlayerSprites */
#define FTENT_PLYRATTACHMENT 0x8000
void R_PlayerSprites(int client, int modelIndex, int count, int size);
/* R_FireField: TEFIRE_FLAG_* */
#define TEFIRE_FLAG_ALLFLOAT 0x01
#define TEFIRE_FLAG_SOMEFLOAT 0x02
#define TEFIRE_FLAG_LOOP 0x04
#define TEFIRE_FLAG_ALPHA 0x08
#define TEFIRE_FLAG_PLANAR 0x10
#define TEFIRE_FLAG_ADDITIVE 0x20
#define kRenderTransAdd_W37 5
void R_FireField(float *org, int radius, int modelIndex, int count, int flags, float life);
/* R_AttachTentToPlayer, R_KillAttachedTents, R_SparkEffect, R_RicochetSprite */
#define ENT_MESSAGENUM_W37 0x21A          /* curstate.messagenum */
typedef void (*w37_sparkstreaksfn_t)(float *pos, int count, int velocityMin, int velocityMax);
typedef void (*w37_ricochetspritefn_t)(float *pos, model_t *model, float duration, float scale);
GLOBAL(w37_sparkstreaksfn_t, efx_R_SparkStreaks);         /* 3714D4: R_SparkStreaks (083FE0) */
GLOBAL(w37_ricochetspritefn_t, efx_R_RicochetSprite);     /* 3714B8: R_RicochetSprite (0372F0) */
void R_AttachTentToPlayer2(int client, model_t *model, float zoffset, float life);
void R_AttachTentToPlayer(int client, int modelIndex, float zoffset, float life);
void R_KillAttachedTents(int client);
void R_SparkEffect(float *pos, int count, int velocityMin, int velocityMax);
void R_RicochetSprite(float *pos, model_t *model, float duration, float scale);
/* R_FunnelSprite, R_RocketFlare */
void R_FunnelSprite(float *org, int modelIndex, int reverse);
void R_RocketFlare(float *pos);
/* R_BloodSprite */
GLOBAL(byte *, host_basepal);             /* 6CE0A0: 8 bytes a color, the components at 0, 2, 4 */
#define kRenderFxClampMinScale_W37 20
void R_BloodSprite(float *org, int colorIndex, int modelIndex, int modelIndex2, float size);
/* R_DefaultSprite, R_Sprite_Smoke, R_Sprite_Explode, R_Sprite_WallPuff */
#define TE_EXPLFLAG_NOADDITIVE_W37 1
byte *R_DefaultSprite(float *pos, int spriteIndex, float framerate);
void R_Sprite_Smoke(byte *pTemp, float scale);
void R_Sprite_Explode(byte *pTemp, float scale, int flags);
void R_Sprite_WallPuff(byte *pTemp, float scale);
/* R_MultiGunshot */
typedef void (*w37_vecfn_t)(float *pos);
typedef int (*w37_decalindexfn_t)(int id);
typedef void (*w37_decalshootfn_t)(int textureIndex, int entity, int modelIndex, float *pos, int flags);
GLOBAL(w37_vecfn_t, efx_R_RicochetSound);           /* 3714B4: R_RicochetSound (034740) */
GLOBAL(w37_vecfn_t, efx_R_BulletImpactParticles);   /* 371468: R_BulletImpactParticles (084150) */
GLOBAL(w37_decalindexfn_t, efx_Draw_DecalIndex);    /* 371514: Draw_DecalIndex (043110) */
GLOBAL(w37_decalshootfn_t, efx_R_DecalShoot);       /* 37151C: R_DecalShoot (053D30) */
GLOBAL(cvar_t, r_decals);                 /* 3772F8 */
void AngleVectors(const float *angles, float *forward, float *right, float *up); /* 067330 */
#define PM_NUMPHYSENT_W37 0x240
#define PM_PHYSENTS_W37 0x244
#define PE_INFO_W37 0x50
void R_MultiGunshot(float *org, float *dir, float *noise, int count, int decalCount, int *decalIndices);
/* R_MuzzleFlash */
void R_AddTEntity(byte *ent);             /* 093520 (esi = ent): into the sorted transparent entity list */
void R_MuzzleFlash(float *pos, int type);
/* R_ParticleLine, R_ParticleBox */
short R_LookupColor(int r, int g, int b); /* 089E20 (the palette index nearest r, g, b) */
void PM_ParticleLine(float *start, float *end, int pcolor, float life, float vert); /* 074A70 (esi = start, eax = end) */
void PM_DrawBBox(float *mins, float *maxs, float *origin, int pcolor, float life); /* 074B30 (edx = mins, ecx = maxs, eax = origin) */
void R_ParticleLine(float *start, float *end, int r, int g, int b, float life);
void R_ParticleBox(float *mins, float *maxs, int r, int g, int b, float life);
/* CL_ParseTEnt's messages */
int MSG_ReadWord(void);                   /* 03E9B0 */
char *MSG_ReadString(void);               /* 03EA90 */
int DispatchDirectUserMsg(const char *name, int size, void *buf); /* 02C5E0 */
/* CL_FxBlend: cl_entity_t fields */
#define ENT_RENDERAMT_W37 0x205           /* byte: curstate.renderamt */
#define ENT_NUMBER_W37 0x208              /* short: curstate.number */
#define ENT_RENDERFX_W37 0x22A            /* int: curstate.renderfx */
GLOBAL(float, r_origin[3]);               /* 6E7FD0 */
GLOBAL(float, vpn[3]);                    /* 6E8890 */
int CL_FxBlend(byte *e);

/* ---- client commands (cl_main.c) ---- */
GLOBAL(char, cl_connect_address[]);       /* 554334: the server connect goes to (unless "local") */
void CL_StopPlayback(void);               /* 020C70 */
void CL_Disconnect(void);                 /* 028F20 */
void NET_OpenIP(void);                    /* 06CFD0 */
void NET_GetLocalAddress(void);           /* 06D150 */
void Q_memset(void *dest, int fill, int count); /* 03DA50 (edx, eax, ecx) */
int Q_strncasecmp(const char *s1, const char *s2, int n); /* 03DC30 (ecx, edx, eax = n) */
void CL_Connect_f(void);
/* CL_PrintEntities_f, CL_TakeSnapshot_f, CL_StartMovie_f, CL_EndMovie_f */
GLOBAL(int, cl_movie_active);             /* 7863C0: startmovie: recording a movie of the demo */
GLOBAL(float, cl_movie_frametime);        /* 377D90: 1 / its fps */
GLOBAL(int, g_demoCommandsAllowed);       /* 748648: cmd_source (1: from the console) */
char *Cmd_Argv(int i);                    /* 03C5E0 */
double Q_atof(const char *s);             /* 03DD30 (ecx = s), returns in st0 */
void COM_FileBase(const char *in, char *out); /* 03EED0 (edi = in, ebx = out) */
void VID_TakeSnapshot(const char *name);  /* 056B30 (edx = name): the screen as a .bmp */
typedef void (FS_THISCALL *w37_fsclose_t)(IFileSystem *fs, FileHandle_t file);
void CL_PrintEntities_f(void);
void CL_TakeSnapshot_f(void);
void CL_StartMovie_f(void);
void CL_EndMovie_f(void);
#endif
