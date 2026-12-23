/* cl_w27.h - client engine continued (cl_parse.c 0x02E780.., cl_main.c, cl_ents.c, events), agent w27.
 * Builds on cl_w24.h (and through it cl_w21/w19/w15/w11, cl_ents_w5). */
#ifndef CL_W27_H
#define CL_W27_H
#include "cl_w24.h"
#include "w27_test_redirect.h"   /* after the others: its #undefs win */

/* redeclared after the redirect (the test build renames them) */
void CL_ClearState(void);                 /* 028E60 */
void CL_FreeEntities(void);               /* 02E2A0 */
void CL_ReallocateDynamicData(int nMaxClients); /* 02E2E0 (eax) */
void COM_ClearCustomizationList(customization_t *pHead, int bCleanDecals); /* 03D500 */
void CL_CheckGameDirectory(const char *gamedir); /* 02E3A0 (esi) */
int CL_BuildMapPreloadList(char **ppList, char *mapcycle, const char *curmap); /* 02E440 */
int CL_CheckCRCs(void);                   /* 02CE20 */
/* CL_ParseServerInfo */
void HPAK_CheckSize(const char *pakname);  /* 05BAB0 (ecx = pakname) */
void ClientDLL_HudVidInit(void);          /* 01CAC0: calls the client dll's HUD_VidInit (cdll_int.c) */
void Cvar_SetValue(const char *name, float value); /* 0421F0 */
void COM_UnMunge3(byte *data, int len, int seq); /* 040520 (eax = len) */
void SXWad_Load(const char *wadname);     /* 110280 (ebx = wadname): the map's D:\<map>.sxwad (startup_w8.h's Xbox_Startup110280) */
void Unk_0C3E90(const char *mapname);     /* 0C3E90 (eax = mapname): map loading screen setup */
void Q_memcpy(void *dest, const void *src, int count); /* 03DAA0 (eax, ecx, edx) */
int MSG_ReadByte(void);                   /* 03E920 */
GLOBAL(cvar_t, r_decals);                 /* 3772F8 */
GLOBAL(cvar_t, mp_decals);                /* 37730C */
GLOBAL(int, gl_servercount);              /* 551D98: the last server count (model_w10.h) */
GLOBAL(int, cl_mapCRC);                   /* 7791CC: cl.checksum, munged */
GLOBAL(byte, cl_clientdllhash[16]);       /* 7791D0 */
GLOBAL(int, cl_gametype);                 /* 778A60 */
GLOBAL(int, cl_liveReceipt);              /* 785798: the server asks for a Live receipt */
GLOBAL(byte, cl_moduleHash[16]);          /* 7493E0: sent by the server after the receipt request */
GLOBAL(int, g_43EB9C[5]);                 /* 43EB9C: the hash the module must have ([4]: nonzero when known; startup_w8.h) */
typedef int (*receiptfn_t)(const byte *in, int len, byte *out, int outsize);
GLOBAL(receiptfn_t, g_pfnMakeReceipt);    /* 5EF184 */
typedef void (FS_THISCALL *xobj_strfn_t)(xobject_t *o, const char *s);
typedef void (FS_THISCALL *fs_str2fn_t)(IFileSystem *fs, const char *s, int n);
typedef void (FS_THISCALL *fs_ptrfn_t)(IFileSystem *fs, void *p);
void CL_ParseServerInfo(void);
/* static sounds (svc_spawnstaticsound): queued until the level's sounds are loaded */
#define SND_SENTENCE 0x10
typedef struct {
    vec3_t origin;                        /* 00 */
    int sound_num;                        /* 0C */
    float vol, atten;                     /* 10 */
    int ent, pitch, flags;                /* 18 */
} queuedstatic_t;                         /* 0x24 */
GLOBAL(queuedstatic_t, cl_queuedStatic[50]); /* 749400 */
GLOBAL(int, cl_numQueuedStatic);          /* 5518B0 */
GLOBAL(int, g_bLevelSoundsLoaded5518A4);  /* 5518A4 */
static inline float MSG_ReadCoordInline(void) { return (float)((xreal)MSG_ReadShortInline() * 0.125); }
void CL_ParseStaticSound(void);
void CL_StartQueuedStaticSounds(void);
/* svc_newmovevars: movevars_t (pm_defs_w2.h's layout) */
typedef struct {
    float gravity, stopspeed, maxspeed, spectatormaxspeed, accelerate, airaccelerate, wateraccelerate, friction;
    float edgefriction, waterfriction, entgravity, bounce, stepsize, maxvelocity, zmax, waveHeight;
    int footsteps;                        /* 40 */
    char skyName[32];                     /* 44 */
    float rollangle, rollspeed;           /* 64 */
    float skycolor_r, skycolor_g, skycolor_b;
    float skyvec_x, skyvec_y, skyvec_z;
} w27_movevars_t;
GLOBAL(w27_movevars_t, movevars);         /* 6A9500 */
GLOBAL(cvar_t, gl_zmax);                  /* 377528 */
GLOBAL(cvar_t, gl_wateramp);              /* 3774C4 */
/* MSG_ReadFloat's copy, byte by byte (unaligned, little-endian) */
static inline void MSG_GetFloatInline(float *f, const byte *src) { byte *d = (byte *)f; d[0] = src[0]; d[1] = src[1]; d[2] = src[2]; d[3] = src[3]; }
void CL_ParseMovevars(void);
void CL_ParseSoundFade(void);
/* svc_deltadescription */
typedef struct { int dynamic, fieldCount; byte _pad[0x24]; void *pdd; } w27_delta_t; /* 0x30: delta_t (fields at +2C, 0x44 each) */
#define DELTA_DESCRIPTION_SIZE 0x44
void DELTA_FreeDescription(delta_t **ppdesc); /* 045670 (esi = ppdesc) */
GLOBAL(byte, g_MetaDelta[]);              /* 37244C: the delta description of delta_description_t */
void CL_ParseDeltaDescription(void);
#endif
