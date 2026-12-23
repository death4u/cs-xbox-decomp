/* cl_w41.h - client engine continued (CL_ParseTEnt, cl_main.c, the demo editing commands), agent w41.
 * Builds on cl_w37.h (TEMPENTITY offsets, the effects of cl_tent.c). */
#ifndef CL_W41_H
#define CL_W41_H
#include "cl_w37.h"
#include "w41_test_redirect.h"   /* after the others: its #undefs win */

/* ---- CL_ParseTEnt ---- */
/* the engine's efx_api_t (371448), every entry typed (TEMPENTITY, dlight_t, cl_entity_t as byte *) */
typedef void (*w41_vecfn_t)(float *pos);
typedef struct {
    void *R_AllocParticle;
    w41_vecfn_t R_BlobExplosion;
    void (*R_Blood)(float *org, float *dir, int pcolor, int speed);
    void (*R_BloodSprite)(float *org, int colorindex, int modelIndex, int modelIndex2, float size);
    void (*R_BloodStream)(float *org, float *dir, int pcolor, int speed);
    void (*R_BreakModel)(float *pos, float *size, float *dir, float random, float life, int count, int modelIndex, char flags);
    void (*R_Bubbles)(float *mins, float *maxs, float height, int modelIndex, int count, float speed);
    void (*R_BubbleTrail)(float *start, float *end, float height, int modelIndex, int count, float speed);
    w41_vecfn_t R_BulletImpactParticles;
    void *R_EntityParticles, *R_Explosion;
    void (*R_FizzEffect)(byte *ent, int modelIndex, int density);
    void (*R_FireField)(float *org, int radius, int modelIndex, int count, int flags, float life);
    w41_vecfn_t R_FlickerParticles;
    void (*R_FunnelSprite)(float *org, int modelIndex, int reverse);
    void (*R_Implosion)(float *end, float radius, int count, float life);
    void (*R_LargeFunnel)(float *org, int reverse);
    w41_vecfn_t R_LavaSplash;
    void (*R_MultiGunshot)(float *org, float *dir, float *noise, int count, int decalCount, int *decalIndices);
    void *R_MuzzleFlash;
    void (*R_ParticleBox)(float *mins, float *maxs, byte r, byte g, byte b, float life);
    void (*R_ParticleBurst)(float *pos, int size, int color, float life);
    w41_vecfn_t R_ParticleExplosion;
    void (*R_ParticleExplosion2)(float *org, int colorStart, int colorLength);
    void (*R_ParticleLine)(float *start, float *end, byte r, byte g, byte b, float life);
    void (*R_PlayerSprites)(int client, int modelIndex, int count, int size);
    void (*R_Projectile)(float *origin, float *velocity, int modelIndex, int life, int owner, void *hitcallback);
    w41_vecfn_t R_RicochetSound;
    void (*R_RicochetSprite)(float *pos, model_t *model, float duration, float scale);
    void *R_RocketFlare, *R_RocketTrail;
    void (*R_RunParticleEffect)(float *org, float *dir, int color, int count);
    void (*R_ShowLine)(float *start, float *end);
    void (*R_SparkEffect)(float *pos, int count, int velocityMin, int velocityMax);
    void *R_SparkShower, *R_SparkStreaks;
    void (*R_Spray)(float *pos, float *dir, int modelIndex, int count, int speed, int spread, int rendermode);
    void (*R_Sprite_Explode)(byte *pTemp, float scale, int flags);
    void (*R_Sprite_Smoke)(byte *pTemp, float scale);
    void (*R_Sprite_Spray)(float *pos, float *dir, int modelIndex, int count, int speed, int iRand);
    void (*R_Sprite_Trail)(int type, float *start, float *end, int modelIndex, int count, float life, float size,
                           float amplitude, int renderamt, float speed);
    void *R_Sprite_WallPuff;
    void (*R_StreakSplash)(float *pos, float *dir, int color, int count, float speed, int velocityMin, int velocityMax);
    void (*R_TracerEffect)(float *start, float *end);
    void (*R_UserTracerParticle)(float *org, float *vel, float life, int colorIndex, float length, byte deathcontext,
                                 void *deathfunc);
    void *R_TracerParticles;
    w41_vecfn_t R_TeleportSplash;
    void (*R_TempSphereModel)(float *pos, float speed, float life, int count, int modelIndex);
    byte *(*R_TempModel)(float *pos, float *dir, float *angles, float life, int modelIndex, int soundtype);
    void *R_DefaultSprite;
    byte *(*R_TempSprite)(float *pos, float *dir, float scale, int modelIndex, int rendermode, int renderfx, float a,
                          float life, int flags);
    int (*Draw_DecalIndex)(int id);
    void *Draw_DecalIndexFromName;
    void (*R_DecalShoot)(int textureIndex, int entity, int modelIndex, float *position, int flags);
    void (*R_AttachTentToPlayer)(int client, int modelIndex, float zoffset, float life);
    void (*R_KillAttachedTents)(int client);
    void (*R_BeamCirclePoints)(int type, float *start, float *end, int modelIndex, float life, float width, float amplitude,
                               float brightness, float speed, int startFrame, float framerate, float r, float g, float b);
    void *(*R_BeamEntPoint)(int startEnt, float *end, int modelIndex, float life, float width, float amplitude,
                            float brightness, float speed, int startFrame, float framerate, float r, float g, float b);
    void *(*R_BeamEnts)(int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude,
                        float brightness, float speed, int startFrame, float framerate, float r, float g, float b);
    void *(*R_BeamFollow)(int startEnt, int modelIndex, float life, float width, float r, float g, float b, float brightness);
    void (*R_BeamKill)(int deadEntity);
    void *(*R_BeamLightning)(float *start, float *end, int modelIndex, float life, float width, float amplitude,
                             float brightness, float speed);
    void *(*R_BeamPoints)(float *start, float *end, int modelIndex, float life, float width, float amplitude,
                          float brightness, float speed, int startFrame, float framerate, float r, float g, float b);
    void *(*R_BeamRing)(int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude,
                        float brightness, float speed, int startFrame, float framerate, float r, float g, float b);
    byte *(*CL_AllocDlight)(int key);
    byte *(*CL_AllocElight)(int key);
} w41_efx_api_t;
GLOBAL(w41_efx_api_t, cl_efxapi);         /* 371448: the efx_api_t handed to the client dll */
/* dlight_t */
#define DL_RADIUS 0x0C
#define DL_COLOR 0x10                     /* byte r, g, b */
#define DL_DIE 0x14
#define DL_DECAY 0x18
/* TE_ message types (hlsdk const.h; 98 is the Xbox's shell with a first-person offset) */
enum {
    TE_BEAMPOINTS, TE_BEAMENTPOINT, TE_GUNSHOT, TE_EXPLOSION, TE_TAREXPLOSION, TE_SMOKE, TE_TRACER, TE_LIGHTNING,
    TE_BEAMENTS, TE_SPARKS, TE_LAVASPLASH, TE_TELEPORT, TE_EXPLOSION2, TE_BSPDECAL, TE_IMPLOSION, TE_SPRITETRAIL,
    TE_SPRITE = 17, TE_BEAMSPRITE, TE_BEAMTORUS, TE_BEAMDISK, TE_BEAMCYLINDER, TE_BEAMFOLLOW, TE_GLOWSPRITE, TE_BEAMRING,
    TE_STREAK_SPLASH, TE_DLIGHT = 27, TE_ELIGHT, TE_TEXTMESSAGE, TE_LINE, TE_BOX,
    TE_MODEL_OFFSET_W41 = 98, TE_KILLBEAM, TE_LARGEFUNNEL, TE_BLOODSTREAM, TE_SHOWLINE, TE_BLOOD, TE_DECAL, TE_FIZZ,
    TE_MODEL, TE_EXPLODEMODEL, TE_BREAKMODEL, TE_GUNSHOTDECAL, TE_SPRITE_SPRAY, TE_ARMOR_RICOCHET, TE_PLAYERDECAL,
    TE_BUBBLES, TE_BUBBLETRAIL, TE_BLOODSPRITE, TE_WORLDDECAL, TE_WORLDDECALHIGH, TE_DECALHIGH, TE_PROJECTILE, TE_SPRAY,
    TE_PLAYERSPRITES, TE_PARTICLEBURST, TE_FIREFIELD, TE_PLAYERATTACHMENT, TE_KILLPLAYERATTACHMENTS, TE_MULTIGUNSHOT,
    TE_USERTRACER
};
#define kRenderTransAdd_W41 5
#define FDECAL_PERMANENT_W41 1
#define FDECAL_CUSTOM_W41 4
xreal MSG_ReadCoord(void);                /* 03E8C0 (st0) */
xreal MSG_ReadAngle(void);                /* 03EB80 (st0) */
int MSG_ReadByte(void);                   /* 03E920 */
int MSG_ReadShort(void);                  /* 03E960 */
void Sys_Error(const char *fmt, ...);     /* 0AC090 */
byte *R_DefaultSprite(float *pos, int spriteIndex, float framerate);
void R_ParticleLine(float *start, float *end, int r, int g, int b, float life);
void R_ParticleBox(float *mins, float *maxs, int r, int g, int b, float life);
void CL_ParseTextMessage(void);           /* 038310 */
int CL_BloodEnabled(void);                /* 033DA0 */
int RandomLong(int lLow, int lHigh);      /* 07AB40 */
float RandomFloat(float flLow, float flHigh); /* 07AAF0 */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */
/* the player's custom decal (customization_t: resource.type +44, resource.nDownloadSize +4C, resource.ucFlags +50,
 * bTranslated +8C, nUserData1 +90, pInfo (cachewad_t, lumpCount at +14) +98, pBuffer +9C) */
#define CUST_PNEXT_W41 0xA0               /* cl.players[i].customdata.pNext: cl_players + 0xA0 */
#define RES_CUSTOM_W41 4
#define T_DECAL_W41 3
void *Draw_CustomCacheGet(void *wad, void *raw, int rawsize, int index); /* 0438C0 (ecx = index) */
void R_CustomDecalShoot(void *texture, int playernum, int entity, int modelIndex, float *position, int flags); /* 053FE0 (ebx = entity, ecx = position, eax = flags) */
GLOBAL(cvar_t *, lookspring_);            /* 551ED8: in fact cl_righthand (named by c2's launcher) */
#define cl_righthand_w41 lookspring_
void CL_ParseTEnt(void);
/* R_StudioFxTransform */
#define kRenderFxDistort_W41 15
#define kRenderFxHologram_W41 16
#define kRenderFxExplode_W41 18
#define ENT_ANIMTIME_W41 0x22E               /* float: curstate.animtime */
#ifdef DECOMP_TEST
xreal RandomFloat_x(float flLow, float flHigh); /* the original RandomFloat (w41o_, 07AAF0): its st0 result unrounded */
#else
#define RandomFloat_x RandomFloat
#endif
void R_StudioFxTransform(byte *ent, float transform[3][4]);
/* ---- cl_main.c ---- */
/* CL_ProcessFile: a finished download (custom files "!MD5<hash>" arrive in the channel's temp buffer) */
GLOBAL(byte *, cls_netchan_tempbuffer);   /* 7833D0: cls.netchan.tempbuffer */
GLOBAL(int, cls_netchan_tempbuffersize);  /* 7833D4 */
#define T_GENERIC_W41 4
void Con_Printf(const char *fmt, ...);    /* 040790 */
void free(void *p);                       /* 22C609 */
int strcmp(const char *a, const char *b);
void CL_Disconnect(void);                 /* 028F20 */
int Q_strncasecmp(const char *s1, const char *s2, int n); /* 03DC30 (ecx, edx, eax = n) */
void COM_HexConvert(const char *pszInput, int nInputLength, byte *pOutput); /* 03DE60 (ebx, edi, eax) */
void *Mem_ZeroMalloc(int size);           /* 0C9170 (eax = size) */
void Q_memcpy(void *dest, const void *src, int count); /* 03DAA0 (eax, ecx, edx) */
void Q_memset(void *dest, int fill, int count); /* 03DA50 (edx, eax, ecx) */
void MD5Init(MD5Context_t *ctx);          /* 0411F0 (eax = ctx) */
void MD5Update(MD5Context_t *ctx, const byte *data, unsigned int len); /* 041220 (eax = data) */
void MD5Final(byte digest[16], MD5Context_t *ctx); /* 041320 (eax = digest, ebx = ctx) */
char *MD5_Print(byte hash[16]);           /* 041E30 (ebx = hash) */
void HPAK_AddToQueue(const char *pakname, resource_t *pResource, void *pData, void *fpSource); /* 059500 (eax = pakname) */
void CL_AddCustomization(resource_t *p);  /* 028570 (esi = p) */
void CL_RemoveFromResourceList(resource_t *p); /* 02D500 (esi = p) */
void CL_AddToResourceList(resource_t *p, resource_t *list); /* 02D490 (eax = p, ecx = list) */
int CL_PrecacheResources(void);           /* 0282E0 */
void CL_RegisterResources(sizebuf_t *msg); /* 02D350 (eax = msg) */
void Netchan_CreateFragments_(void *chan, sizebuf_t *msg); /* 06A910 */
void Netchan_FragSend(void *chan);        /* 06A880 (eax = chan) */
void CL_ProcessFile(int successful_download, const char *filename);
/* CL_BeginUpload_f */
GLOBAL(cvar_t, cv_cl_allowupload);        /* 371B18 */
GLOBAL(cvar_t, fs_startup_timings);       /* 371CD0 */
char *Cmd_Argv(int i);                    /* 03C5E0 */
double Sys_FloatTime(void);               /* 0AC240 */
int HPAK_ResourceForHash(const char *pakname, byte *hash, resource_t *pResourceEntry); /* 05A5E0 */
void HPAK_RemoveLump(const char *pakname, resource_t *pResource); /* 059D80 */
int HPAK_GetDataPointer(const char *pakname, resource_t *p, byte **pbuffer, int *bufsize); /* 0590B0 */
void Netchan_CreateFileFragmentsFromBuffer(void *chan, const char *filename, byte *pbuf, int size); /* 06AAC0 (eax = size) */
void CL_BeginUpload_f(void);
#endif
