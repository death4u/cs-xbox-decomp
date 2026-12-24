/* cl_w33.h - client engine continued (cl_ents.c players, prediction, commands, cl_tent.c), agent w33.
 * Builds on cl_w30.h (and through it cl_w27/w24/w21/w19/w15/w11, cl_ents_w5). */
#ifndef CL_W33_H
#define CL_W33_H
#include "cl_w30.h"
#include "w33_test_redirect.h"   /* after the others: its #undefs win */

/* redeclared after the redirect (the test build renames them) */
void CL_ComputePlayerOrigin(byte *ent);   /* 026920 (eax = ent) */
model_t *CL_GetModelByIndex(int index);  /* 02C200 (edi = index) */
xreal CL_LerpPoint(void);                 /* 026450 */
void CL_LinkPacketEntities(void);         /* 024FE0 */
void CL_FireEvents(void);                 /* 0312D0 */
void R_MarkLeaves(void);                  /* 052380 */
struct mleaf_s *Mod_PointInLeaf(const float *p, model_t *model); /* 048DB0 (esi = p, edi = model) */
byte *Mod_LeafPVS(struct mleaf_s *leaf, model_t *model); /* 03CF30 (eax = leaf, edx = model) */
void PVSMark(model_t *pmodel, const byte *ppvs); /* 077AA0 (edi = pmodel, ebx = ppvs) */
void CL_PushPMStates(void);               /* 033550 */
void CL_PopPMStates(void);                /* 033590 */
void CL_PredictMove(int repredicting);    /* 032EB0 */
void Cvar_Set(const char *name, const char *value); /* 0421D0 (eax = name) */
void MSG_WriteUsercmd(sizebuf_t *buf, void *to, void *from); /* 03E080 (eax = buf) */
byte COM_BlockSequenceCRCByte(byte *base, int length, int sequence); /* 041120 (edx = length, ecx = sequence) */
void CL_AddVoiceToDatagram(int bFinal);   /* 05D120 */
void CL_ComputePacketLoss(void);          /* 02A920 */
void CL_ComputeClientInterpAmount(short *lerp_msec); /* 02AB50 */
void Netchan_Transmit(void *chan, int length, byte *data); /* 0698D0 */
int Netchan_CanPacket(void *chan);        /* 069730 (ecx = chan) */
void Netchan_UpdateProgress(void *chan);  /* 06B1B0 (edi = chan) */

/* x87 helpers (the original's fptan on a double constant) */
#ifdef XREAL_X87
static inline xreal w33_tan(xreal x) { xreal r, one; __asm__("fptan" : "=t"(one), "=u"(r) : "0"(x)); (void)one; return r; }
static inline xreal R_sin_w33(xreal x) { xreal r; __asm__("fsin" : "=t"(r) : "0"(x)); return r; }
static inline xreal R_cos_w33(xreal x) { xreal r; __asm__("fcos" : "=t"(r) : "0"(x)); return r; }
#else
double tan(double); double sin(double); double cos(double);
#define w33_tan(x) tan(x)
#define R_sin_w33(x) sin(x)
#define R_cos_w33(x) cos(x)
#endif

/* pmtrace_t (pm_defs_w2.h's layout; that header is not includable next to the engine's) */
typedef struct w33_pmtrace_s {
    int allsolid, startsolid, inopen, inwater;
    float fraction;                       /* 10 */
    float endpos[3];                      /* 14 */
    float normal[3], dist;                /* 20 2C */
    int ent;                              /* 30 */
    float deltavelocity[3];               /* 34 */
    int hitgroup;                         /* 40 */
} w33_pmtrace_t;                          /* 0x44 */
#if defined(__i386__) && defined(__GNUC__)
#define W33_PMRET __attribute__((callee_pop_aggregate_return(0)))
#else
#define W33_PMRET
#endif
W33_PMRET w33_pmtrace_t PM_PlayerTrace(float *start, float *end, int traceFlags, int ignore_pe); /* 076030 */
W33_PMRET w33_pmtrace_t PM_PlayerTraceExt(float *start, float *end, int flags, int numents, void *ents, int ignore_pe, void *pmFilter); /* 0756D0 */
#define PM_STUDIO_BOX_W33 2
#define PM_USEHULL 0xBC                   /* int */
#define PE_STUDIOMODEL 0x34               /* physent_t: model_t * */
xreal VectorNormalize(float *v);          /* 1BA870 (ecx = v) */

/* CL_LinkPlayers */
#define MAX_CLIENTS_W33 17                /* cl.frames[].playerstate[] */
#define ES_EFFECTS_W33 0x14
#define ES_FRAME 0x05                     /* byte */
#define ENT_LATCHED_PREVANIMTIME 0x688
#define ET_PLAYER 1
#define EF_MUZZLEFLASH 2
typedef int (*w33_intfn_t)(void);
GLOBAL(w33_intfn_t, cl_funcs_CL_IsThirdPerson); /* 7D6CDC */
GLOBAL(cvar_t, chase_active);             /* 3718D8 */
GLOBAL(float, cl_simorg[3]);              /* 74A144 */
GLOBAL(float, cl_viewheight[3]);          /* 74A238: cl.viewheight */
GLOBAL(float, vpn[3]);                    /* 6E8890 */
GLOBAL(dlight_t *, cl_flashlight);            /* 7791EC: the local player's flashlight dlight */
GLOBAL(byte, cl_viewent_effects);         /* 778C8A: cl.viewent.curstate.effects (low byte) */
void CL_PlayerFlashlight(void);
void CL_LinkPlayers(void);
/* CL_SetSolidEntities: the client's playermove_t (g_clmove) and its entity lists */
#ifdef XREAL_X87
static inline xreal w33_sqrt(xreal x) { __asm__("fsqrt" : "+t"(x)); return x; }
#else
double sqrt(double);
#define w33_sqrt(x) sqrt(x)
#endif
GLOBAL(byte, g_clmove[]);                 /* 78A6E0: playermove_t (0x4BA7C bytes) */
#define PM_NUMVISENT 0x1F324
#define PM_VISENTS 0x1F328
#define PM_NUMMOVEENT 0x22828
#define PM_MOVEENTS 0x2282C
#define MAX_MOVEENTS_W33 64
#define MAX_PHYSENTS_W33 600
/* physent_t (0xD4) */
#define PE_NAME 0x00                      /* char[32] */
#define PE_PLAYER 0x20
#define PE_MINS 0x38
#define PE_MAXS 0x44
#define PE_INFO 0x50
#define PE_SOLID 0x60
#define PE_SKIN 0x64
#define PE_RENDERMODE 0x68
#define PE_FRAME 0x6C
#define PE_SEQUENCE 0x70
#define PE_CONTROLLER 0x74                /* byte[4] */
#define PE_BLENDING 0x78                  /* byte[2] */
#define PE_MOVETYPE 0x7C
#define PE_TAKEDAMAGE 0x80
#define PE_BLOODDECAL 0x84
#define PE_TEAM 0x88
#define PE_CLASSNUMBER 0x8C
#define PE_IUSER1 0x90                    /* iuser1..4, fuser1..4, vuser1..3: 0x44 bytes */
/* entity_state_t (packed, 0xFB) fields used here */
#define ES_SEQUENCE 0x05                  /* byte */
#define ES_SOLID 0x06                     /* byte */
#define ES_OWNER 0x09                     /* byte: owner + 1 */
#define ES_SKIN 0x12                      /* short */
#define ES_FRAME_W33 0x20                 /* float */
#define ES_RENDERMODE 0x28
#define ES_CONTROLLER 0x5F
#define ES_BLENDING 0x63
#define ES_MINS 0x73
#define ES_MAXS 0x7F
#define ES_TEAM 0x97                      /* byte */
#define ES_PLAYERCLASS 0x98               /* byte */
#define ES_IUSER1 0xB7
#define SOLID_TRIGGER_W33 1
#define SOLID_BBOX_W33 2
#define SOLID_BSP_W33 4
#define MOD_STUDIO_W33 3
#define MOD_HULL1_CLIPNODES 0x100         /* model_t: nonzero for a model with clipping hulls */
#define MOD_STUDIO_TRACE_HITBOX 0x200     /* model_t flags */
#define CONTENTS_LADDER_W33 -16
void CL_AddStateToPhysEnt(const byte *state, byte *pe);
void CL_SetSolidEntities(void);
/* CL_SetUpPlayerPrediction */
typedef struct {
    int movetype, solid, usehull, active; /* 00 04 08 0C */
    float origin[3], angles[3];           /* 10 1C */
} predicted_player_t;                     /* 0x28 */
GLOBAL(predicted_player_t, predicted_players[MAX_CLIENTS_W33]); /* 3AE3D0 */
#define ES_USEHULL 0x8F                   /* int */
void CL_SetUpPlayerPrediction(int bIncludeLocalClient);
/* CL_SetSolidPlayers */
GLOBAL(cvar_t, cv_cl_solid_players);      /* 371A78 */
GLOBAL(vec3_t, player_mins[4]);           /* 378890 */
GLOBAL(vec3_t, player_maxs[4]);           /* 3788C0 */
void CL_SetSolidPlayers(int playernum);
/* CL_MoveAiments, CL_EmitEntities */
#define MOVETYPE_FOLLOW_W33 12
GLOBAL(byte *, g_worldEntities[MAX_VISEDICTS]); /* 785BC0: cl_visedicts */
GLOBAL(int, cl_numvisedicts);             /* 749D20 */
GLOBAL(int, g_fClientSide);               /* 7D6D4C: the client dll's code is running (prediction, events) */
#include "plat_clientside.h"   /* Vita: the server thread has its own copy */
GLOBAL(void *, r_oldviewleaf);            /* 6E7FF0 */
#define cls_outgoing_sequence cls_netchan_sequences[4] /* 781330 */
#define CMD_FRAME_LERP 0x4C               /* float (offset from cl_commands, as w11's CMD_SENTTIME) */
#define ca_active 5
GLOBAL(w30_voidfn_t, cl_funcs_pCreateEntities); /* 7D6CF4: the client dll's HUD_CreateEntities */
void CL_TempEntUpdate(void);              /* 03AF20 */
void CL_MoveAiments(void);
void CL_EmitEntities(void);
/* CL_Move: cl.commands[] (cmd_t, 0x4C: usercmd_t, then the fields below) */
#define CL_CMD(i) (cl_commands + 0x10 + (i) * CMD_SIZE)
#define CMDT_SENTTIME 0x34                /* float */
#define CMDT_RECEIVEDTIME 0x38            /* float */
#define CMDT_FRAME_LERP 0x3C              /* float */
#define CMDT_PROCESSEDFUNCS 0x40
#define CMDT_HELDBACK 0x44
#define CMDT_SENDSIZE 0x48
#define UCMD_MSEC 0x02                    /* byte */
#define UCMD_LIGHTLEVEL 0x1C              /* byte */
#define UCMD_SIZE 0x34
#define clc_move 2
#define clc_delta 4
#define MAX_BACKUP_COMMANDS 8
#define MAX_TOTAL_CMDS 16
#define NA_LOOPBACK_W33 1
typedef void (*w33_createmovefn_t)(float frametime, void *cmd, int active);
GLOBAL(w33_createmovefn_t, cl_funcs_pCL_CreateMove); /* 7D6CD8: the client dll's CL_CreateMove */
GLOBAL(byte, cl_cmd[UCMD_SIZE]);          /* 74A0EC: cl.cmd, the last command built */
GLOBAL(int, g_bLauncherUI);               /* 551854 */
GLOBAL(int, cls_signon);                  /* 784800 */
GLOBAL(float, cl_packet_loss);            /* 785618 */
GLOBAL(int, cl_light_level);              /* 74A278 */
GLOBAL(cvar_t, voice_loopback);           /* 37B194 */
GLOBAL(cvar_t, host_limitlocal);          /* 377DD4 */
GLOBAL(cvar_t, cl_nodelta);               /* 371A8C */
GLOBAL(int, cls_demorecording);           /* 785454 */
GLOBAL(int, cls_demowaiting);             /* 785474 */
GLOBAL(float, cls_netchan_last_received); /* 781304 */
#define cls_nextcmdtime cls_demoplaystart /* 785248 (w15's name) */
#define cls_lastoutgoingcommand cls_demoplayframe /* 78524C (w15's name) */
#define cl_delta_sequence cl_771220       /* 771220 */
void CL_Move(void);
/* cl_pred.c */
GLOBAL(int, g_pmstates_pushed);           /* 5518DC: CL_PushPMStates' stack depth */
GLOBAL(int, g_saved_numphysent);          /* 3AEEF4 */
GLOBAL(int, g_saved_nummoveent);          /* 3AEEF8 */
GLOBAL(int, g_638198);                    /* 638198: a cheat flag (r_allow_drawentities_cheat) */
GLOBAL(cvar_t, dev_overview);             /* 371FF4 */
int CL_IsSpectateOnly(void);
int CL_IsDevOverviewMode(void);
void InterpolateVector(float frac, const float *src, const float *dest, float *output);
/* CL_CheckPredictionError */
GLOBAL(float, cl_predicted_origins[64][3]); /* 74A168: cl.predicted_origins */
GLOBAL(float, cl_prediction_error[3]);    /* 74A228 */
GLOBAL(int, g_prederror_pos);             /* 5518D8: the Con_NPrintf line of the last error shown */
GLOBAL(double, cl_predsmoothtime);        /* 5518D0: cl_smoothtime when the last error was big enough to smooth */
void CL_CheckPredictionError(void);
/* CL_SetIdealPitch */
#define cl_onground g_interpSkipEntity     /* 74A260: cl.onground (-1 in the air; another module's name) */
GLOBAL(int, g_interpSkipEntity);
GLOBAL(float, cl_simangles[3]);           /* 74A15C */
GLOBAL(float, cl_idealpitch);             /* 74A234 */
#define MAX_FORWARD 6
void CL_SetIdealPitch(void);
#endif
