/* cl_w35.h - client engine continued (cl_pred.c prediction, cl_tent.c, client commands), agent w35.
 * Builds on cl_w33.h (and through it cl_w30/w27/w24/w21/w19/w15/w11, cl_ents_w5). */
#ifndef CL_W35_H
#define CL_W35_H
#include "cl_w33.h"
#include "w35_test_redirect.h"   /* after the others: its #undefs win */

/* the address of an original function stored in a table (pmove's callbacks): the original's own address in the test
 * image, so that the tables compare equal */
#ifdef DECOMP_TEST
#define W35FN(f) w35o_##f
#else
#define W35FN(f) f
#endif

/* redeclared after the redirect (the test build renames them) */
void CL_SetUpPlayerPrediction(int bIncludeLocalClient); /* 025EC0 */
void CL_SetSolidPlayers(int playernum);   /* 026000 */
void CL_SetIdealPitch(void);              /* 032CA0 */
void CL_PushPMStates(void);               /* 033550 */
void CL_PopPMStates(void);                /* 033590 */
int PVSNode(void *node, const float *mins, const float *maxs); /* 0779E0 */
model_t *Mod_FindName(const char *name, int trackCRC); /* 048E40 (eax = name) */
model_t *Mod_LoadModel(model_t *mod, int crash, int trackCRC); /* 048F30 (eax = mod) */
void Cvar_RegisterVariable(cvar_t *var);  /* 0422A0 */
void *S_FindName(const char *name, int *pfInCache); /* 100CF0 */
void XPR_LoadBundle(const char *name);    /* 0C40B0: d:\media\textures\NAME.xpr */
void CL_WriteDemoSound(int channel, const char *sample, float volume, float attenuation, int flags, int pitch); /* 0205F0 (esi = sample) */
void ClientDLL_PostRunCmd(void *from, void *to, void *cmd, int runfuncs, double time, unsigned int random_seed); /* 01C8A0 (edx = runfuncs, ecx = random_seed) */
void S_StartDynamicSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int pitch, int positional); /* 100F10 (ecx = origin) */
void S_StartStaticSound(int entnum, int entchannel, const char *name, const float *origin, float volume, float attenuation, int flags, int pitch); /* 1011C0 (ecx = name) */
int Q_atoi(const char *str);              /* 03DC80 (edx = str) */
int Q_snprintf(char *buf, int size, const char *fmt, ...); /* 22CB64 */
#ifdef DECOMP_TEST
extern char w35o_CL_PM_PlaySound[], w35o_CL_PM_PlaySoundNoPos[], w35o_PM_TraceTexture[], w35o_CL_PlaybackEvent[];
#endif

/* pmove sounds */
#define SND_SENTENCE_W35 0x10
#define CHAN_STATIC_W35 6
GLOBAL(char *, rgpszrawsentence[]);       /* 5DF780 */
GLOBAL(float, g_pmsound_lasttime);        /* 3AEEE4: cl.time at the last predicted sound */
GLOBAL(float, g_pmsound_interval);        /* 5518C4: the time since the one before */
void CL_PM_PrepSound(const char *sample, char *name, int channel, float volume, float attenuation, int flags, int pitch);
void CL_PM_PlaySound(int channel, const char *sample, float volume, float attenuation, int flags, int pitch);
void CL_PM_PlaySoundNoPos(int channel, const char *sample, float volume, float attenuation, int flags, int pitch);

/* CL_RunUsercmd: local_state_t (0xB4C): entity_state_t playerstate (packed, 0xFB), clientdata_t client at 0xFC,
 * weapon data after it */
#define LS_SIZE 0xB4C
#define LS_CD 0xFC                        /* clientdata_t */
#define PM_PLAYER_INDEX 0x00
#define PM_SERVER 0x04
#define PM_MULTIPLAYER 0x08
#define PM_TIME 0x0C
#define PM_FRAMETIME 0x10
#define PM_ORIGIN 0x38
#define PM_ONGROUND 0xE0
#define PM_MAXSPEED 0x1F4
#define PM_CMD 0x4190C                    /* usercmd_t */
#define PM_PHYSINFO 0x4B8A4               /* char[256] */
#define PM_RUNFUNCS 0x4BA64
#define PM_PLAYSOUND 0x4BA68
#define PM_PLAYSOUNDNOPOS 0x4BA6C
#define PM_TRACETEXTURE 0x4BA70
#define PM_PLAYBACKEVENT 0x4BA74
#define PE_SIZE 0xD4
typedef void (*w35_clientmovefn_t)(void *pmove, int server);
GLOBAL(w35_clientmovefn_t, cl_funcs_pClientMove); /* 7D6CB8: the client dll's HUD_PlayerMove */
GLOBAL(int, g_lastground);                /* 371FEC: the physent info of what the predicted player stands on */
void CL_RunUsercmd(byte *from, byte *to, byte *ucmd, int runfuncs, double *pfElapsed, unsigned int random_seed);
/* CL_PredictMove */
#define FRAME_SIZE_W35 0x1B60
#define FRAME_INVALID_W35 0x10
#define FRAME_CLIENTDATA 0x10D0
#define FRAME_WEAPONDATA 0x12A0
#define FRAME_TIME_W35 0x10C8              /* double */
#define FRAME_PLAYERSTATE_W35 0x18
#define ES_SIZE_W35 0xFB
#define LS_WEAPONDATA 0x2CC
#define CMD_SIZE_W35 0x4C
#define CL_CMDS_W35 (cl_commands + 0x10)   /* 7658A0: cl.commands[] */
#define FL_ONGROUND_W35 0x200
xreal Length(const float *v);             /* 1BA770 (eax = v) */
void Q_memcpy(void *dest, const void *src, int count); /* 03DAA0 (eax, ecx, edx) */
void Cvar_DirectSet(cvar_t *var, const char *value); /* 041F90 */
GLOBAL(double, realtime);                 /* 6CE040 */
GLOBAL(int, cl_intermission);             /* 74A27C */
GLOBAL(float, cl_simvel[3]);              /* 74A150 */
GLOBAL(float, cl_punchangle_w35[3]);      /* 74A12C: cl.punchangle */
GLOBAL(int, cl_usehull);                  /* 74A26C */
GLOBAL(int, cl_stats_weapon);             /* 74A070: cl.stats[STAT_WEAPON] (the view model) */
#define cl_moving g_interpSkipActive      /* 74A264: cl.moving */
GLOBAL(int, cl_waterlevel);               /* 74A268 */
GLOBAL(int, g_predict_count);             /* 5518CC: commands predicted in the last CL_PredictMove */
GLOBAL(float, g_lastorigin[3]);           /* 3AEEE8: cl.simorg after the last prediction (smoothing) */
void CL_PredictMove(int repredicting);
/* the overview (dev_overview) and the spectator's own state */
typedef struct { float origin[3]; float z_min, z_max, zoom; int rotated; } w35_overview_t;
GLOBAL(w35_overview_t, gDevOverview);     /* 7492A0 */
GLOBAL(byte, cl_spec_playerstate[]);      /* 748740: local_state_t of the free spectator */
#define MOVETYPE_NOCLIP_W35 8
void CL_InitOverviewBounds(void);
void CL_InitSpectator(void);
/* CL_PredictSpectator, V_RefApplyOverview */
GLOBAL(cvar_t, violence_hblood);          /* 3796C8 */
GLOBAL(cvar_t, violence_ablood);          /* 3796DC */
#define IN_ATTACK_W35 1
#define IN_JUMP_W35 2
#define IN_DUCK_W35 4
#define IN_ATTACK2_W35 0x800
void CL_PredictSpectator(void);
void V_RefApplyOverview(void *refdef);
int CL_BloodEnabled(void);

/* ---- cl_tent.c ---- */
/* TEMPENTITY (0x790): the HL SDK's, with the Xbox's cl_entity_t (0x74C) */
#define TE_FLAGS 0x00
#define TE_DIE 0x04                       /* float */
#define TE_FRAMEMAX 0x08
#define TE_X 0x0C
#define TE_Y 0x10
#define TE_Z 0x14
#define TE_FADESPEED 0x18
#define TE_BOUNCEFACTOR 0x1C
#define TE_HITSOUND 0x20
#define TE_HITCALLBACK 0x24
#define TE_CALLBACK 0x28
#define TE_NEXT 0x2C
#define TE_PRIORITY 0x30
#define TE_CLIENTINDEX 0x34               /* short */
#define TE_TENTOFFSET 0x38
#define TE_ENTITY 0x44                    /* cl_entity_t */
#define TE_SIZE 0x790
#define MAX_TEMP_ENTITIES_W35 250
/* cl_entity_t (0x74C) fields used here */
#define ENT_SIZE_W35 0x74C
#define ENT_BASEVEL 0x4C                  /* baseline.origin: the temp entity velocity */
#define ENT_CURANGLES 0x24E               /* curstate.angles */
#define ENT_PREVANGLES 0x6A0              /* latched.prevangles */
#define ENT_ORIGIN_W35 0x6C0
#define ENT_ANGLES_W35 0x6CC
#define ENT_MODEL_W35 0x70C
#define MOD_MINS_W35 0x54
#define MOD_MAXS_W35 0x60
#define MOD_NODES_W35 0xA4
#define FTENT_NOMODEL 0x40000
#define TENTPRIORITY_HIGH 1
#define ET_TEMPENTITY 2
GLOBAL(byte, gTempEnts[MAX_TEMP_ENTITIES_W35 * TE_SIZE]); /* 3AEF00 */
GLOBAL(byte *, gpTempEntFree);            /* 4251A0 */
GLOBAL(byte *, gpTempEntActive);          /* 4251A4 */
/* the temp entities' sounds and models (CL_InitTEnts) */
GLOBAL(void *, cl_tentres[49]);           /* 748674 */
#define TRES(a) cl_tentres[((a) - 0x748674) / 4]
typedef int (*w35_tempentupdatefn_t)(double frametime, double client_time, double cl_gravity, byte **ppTempEntFree,
                                     byte **ppTempEntActive, int (*addvisible)(byte *), void (*playsound)(byte *, float));
GLOBAL(w35_tempentupdatefn_t, cl_funcs_pTempEntUpdate); /* 7D6D2C: the client dll's HUD_TempEntUpdate */
GLOBAL(double, cl_oldtime);               /* 74A298 */
int RandomLong(int lLow, int lHigh);      /* 07AB40 */
#ifdef DECOMP_TEST
extern char w35o_CL_TEntAddVisible[], w35o_CL_TempEntPlaySound[];
#endif
void CL_TempEntInit(void);
void CL_PrepareTEnt(byte *ent, model_t *model);
byte *CL_TempEntAlloc(const float *org, model_t *model);
byte *CL_TempEntAllocNoModel(const float *org);
byte *CL_TempEntAllocHigh(const float *org, model_t *model);
void CL_TempEntPlaySound(byte *pTemp, float damp);
int CL_TEntAddVisible(byte *ent);
/* CL_InitTEnts */
GLOBAL(int, sound_started);               /* 5526B4 */
GLOBAL(cvar_t, nosound);                  /* 37B0F4 */
GLOBAL(cvar_t, tracerspeed);              /* 372008 */
GLOBAL(cvar_t, traceroffset);             /* 37201C */
GLOBAL(cvar_t, tracerlength);             /* 372030 */
GLOBAL(cvar_t, tracerred);                /* 372044 */
GLOBAL(cvar_t, tracergreen);              /* 372058 */
GLOBAL(cvar_t, tracerblue);               /* 37206C */
GLOBAL(cvar_t, traceralpha);              /* 372080 */
void CL_InitTEnts(void);
/* effects (efx_api_t entries, 371448) */
typedef void *(*w35_tracerparticlesfn_t)(float *org, float *vel, float life);
GLOBAL(w35_tracerparticlesfn_t, efx_R_TracerParticles); /* 3714FC: R_TracerParticles (083EB0) */
void R_RicochetSound(float *pos);
void R_TracerEffect(float *start, float *end);
#endif
