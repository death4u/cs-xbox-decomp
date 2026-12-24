#ifndef SV_USER_C2_H
#define SV_USER_C2_H
/* sv_user_c2.h: messages and movement of the clients (sv_user_c2.c, sv_pmove_c2.c) */
/* sv_game_w6.h knows only the start of playermove_t */
#define playermove_s playermove_w6_s
#define playermove_t playermove_w6_t
#define pmove pmove_w6
#define g_svmove g_svmove_w6
#include "server_c2.h"
#undef playermove_s
#undef playermove_t
#undef pmove
#undef g_svmove
/* pm_defs_w2.h has its own views of the engine's model_t and usercmd_t */
#define model_s pm_model_s
#define model_t pm_model_t
#define usercmd_s pm_usercmd_s
#define usercmd_t pm_usercmd_t
#include "pm_defs_w2.h"
#undef model_s
#undef model_t
#undef usercmd_s
#undef usercmd_t
#undef D
#undef F
#undef SOLID_NOT
#undef SOLID_BSP
enum { SOLID_NOT, SOLID_TRIGGER, SOLID_BBOX, SOLID_SLIDEBOX, SOLID_BSP };
#ifndef NULL
#define NULL ((void *)0)
#endif
#define TRUE 1
#define FALSE 0
int sprintf(char *buf, const char *fmt, ...);
#define CONTENTS_LADDER (-16)
#define FL_CONVEYOR (1 << 2)
#define FL_CLIENT (1 << 3)
#define FL_ONGROUND (1 << 9)
#define FL_FROZEN (1 << 12)
#define FL_DUCKING (1 << 14)
#define FL_BASEVELOCITY (1 << 22)
#define FL_MONSTERCLIP (1 << 23)
#define FL_KILLME (1 << 30)
#define FL_DORMANT (1u << 31)
#define EF_NOINTERP 0x20
#define RES_CHECKFILE (1 << 7)
enum { t_sound, t_skin, t_model, t_decal, t_generic, t_eventscript, t_world };                   /* resourcetype_t */
enum { force_exactfile, force_model_samebounds, force_model_specifybounds, force_model_specifybounds_if_avail };   /* FORCE_TYPE */
#define CMD_MAXBACKUP 24

#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorClear(a) ((a)[0] = (a)[1] = (a)[2] = 0)
static inline xreal fabs_x(xreal x) { return x < 0 ? -x : x; }
static inline xreal Length_x(const float *v) { return xsqrt((xreal)v[0] * v[0] + (xreal)v[1] * v[1] + (xreal)v[2] * v[2]); }

typedef struct areanode_s { int axis; float dist; struct areanode_s *children[2]; link_t trigger_edicts, solid_edicts; } areanode_t;
CHECKOFF(areanode_t, solid_edicts, 0x18);
GLOBAL(areanode_t, sv_areanodes[]);              /* 5E0F80 */
GLOBAL(playermove_t *, pmove);                   /* 552C34 */
GLOBAL(playermove_t, g_svmove);                  /* 6524E0 */
GLOBAL(vec3_t, player_mins[4]);                  /* 378890 */
GLOBAL(vec3_t, player_maxs[4]);                  /* 3788C0 */
GLOBAL(edict_t *, sv_player);                    /* 5EF7A4 */
GLOBAL(double, host_frametime);                  /* 6CE0E0 */
GLOBAL(int, net_drop);                           /* 6CA720 */
GLOBAL(int, key_dest);                      /* 551DF0: 0: the game, else console, message, menu */

/* cvars */
GLOBAL(cvar_t, mp_consistency);                  /* 379BC0 */
GLOBAL(cvar_t, sv_maxspeed);                     /* 379BFC */
GLOBAL(cvar_t, sv_unlag);                        /* 379C4C */
GLOBAL(cvar_t, sv_maxunlag);                     /* 379C60 */
GLOBAL(cvar_t, sv_unlagpush);                    /* 379C74 */
GLOBAL(cvar_t, sv_unlagsamples);                 /* 379C88 */
GLOBAL(cvar_t, sv_voiceenable);                  /* 379CB0 */

/* other engine files */
void COM_Munge(byte *data, int len, int seq);
void COM_UnMunge(byte *data, int len, int seq);
byte COM_BlockSequenceCRCByte(const byte *base, int length, int sequence);
int MD5_Hash_File(byte *digest, const char *pszFileName, int bSeed, unsigned int seed[4]);
void SV_Impact(edict_t *e1, edict_t *e2, trace_t *ptrace);
int R_GetStudioBounds(const char *filename, float *mins, float *maxs);
void MSG_ReadUsercmd(usercmd_t *to, const usercmd_t *from);
int MSG_ReadBits(int numbits);
void Host_Error(const char *error, ...);
void SV_ClientPrintf(const char *fmt, ...);
void SV_FullClientUpdate(client_t *cl, sizebuf_t *sb);
void SetMinMaxSize(edict_t *e, const float *min, const float *max);
void eng_Q_strncpy(char *dest, const char *src, int count);
void Cbuf_InsertText(const char *text);
int Cmd_ForwardToServerInternal(sizebuf_t *pBuf);
void SV_StartSound(int recipients, edict_t *entity, int channel, const char *sample, int volume, float attenuation, int fFlags, int pitch);
void EV_SV_Playback(int flags, int clientindex, unsigned short eventindex, float delay, float *origin, float *angles, float fparam1, float fparam2,
    int iparam1, int iparam2, int bparam1, int bparam2);
const char *PF_TraceTexture(edict_t *pTextureEntity, float *v1, float *v2);

/* MSG_ReadByte, MSG_ReadShort, MSG_ReadBuf as the compiler inlines them */
static inline int MSG_ReadByte_inl(void)
{
    if (msg_readcount + 1 > net_message.cursize) {
        msg_badread = TRUE;
        return -1;
    }
    return net_message.data[msg_readcount++];
}
static inline int MSG_ReadShort_inl(void)
{
    int c;
    if (msg_readcount + 2 > net_message.cursize) {
        msg_badread = TRUE;
        return -1;
    }
    c = (short)(net_message.data[msg_readcount] | net_message.data[msg_readcount + 1] << 8);
    msg_readcount += 2;
    return c;
}
static inline void MSG_ReadBuf_inl(int size, void *buf)
{
    if (msg_readcount + size > net_message.cursize) {
        msg_badread = TRUE;
        return;
    }
    memcpy(buf, &net_message.data[msg_readcount], size);
    msg_readcount += size;
}
static inline int MSG_ReadLong_inl(void)
{
    const byte *p = &net_message.data[msg_readcount];
    if (msg_readcount + 4 > net_message.cursize) {
        msg_badread = TRUE;
        return -1;
    }
    msg_readcount += 4;
    return p[0] | p[1] << 8 | p[2] << 16 | p[3] << 24;
}

/* links of a resource_t in a circular list */
static inline void SV_RemoveFromResourceList(resource_t *pResource)
{
    pResource->pPrev->pNext = pResource->pNext;
    pResource->pNext->pPrev = pResource->pPrev;
    pResource->pPrev = NULL;
    pResource->pNext = NULL;
}
static inline void SV_AddToResourceList(resource_t *pResource, resource_t *pList)
{
    if (pResource->pPrev || pResource->pNext) {
        Con_Printf("Resource already linked\n");
        return;
    }
    pResource->pPrev = pList->pPrev;
    pList->pPrev->pNext = pResource;
    pList->pPrev = pResource;
    pResource->pNext = pList;
}

void COM_HexConvert(const char *pszInput, int nInputLength, byte *pOutput);
int COM_CreateCustomization(customization_t *pListHead, resource_t *pResource, int playernumber, int flags, customization_t **pCustomization, int *nLumps);
void COM_ClearCustomizationList(customization_t *pHead, qboolean bCleanDecals);
void SV_PropagateCustomizations(void);
void SV_FlushRedirect(void);
void SV_ReconnectClients(void);

/* sv_pmove_c2.c */
void SV_RunCmd(usercmd_t *ucmd, int random_seed);
/* sv_user_c2.c */
void SV_ForceFullClientsUpdate(void);
void SV_ParseResourceList(client_t *pSenderClient);
#endif
