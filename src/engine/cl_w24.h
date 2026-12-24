/* cl_w24.h - client engine continued (cl_parse.c 0x02CFA0.., cl_main.c, cl_ents.c, events), agent w24.
 * Builds on cl_w21.h (and through it cl_w19/w15/w11, cl_ents_w5). */
#ifndef CL_W24_H
#define CL_W24_H
#include "cl_w21.h"
#include "w24_test_redirect.h"   /* after the others: its #undefs win */
/* redeclared after the redirect (the test build renames them) */
void *SZ_GetSpace(sizebuf_t *buf, int length); /* 03ECE0 */
void Host_Error(const char *fmt, ...);    /* 05BD30 */
int Q_snprintf(char *buf, int size, const char *fmt, ...); /* 22CB64 */
void Sys_Error(const char *fmt, ...);     /* 0AC090 */
double Sys_FloatTime(void);               /* 0AC240 */
char *va(const char *fmt, ...);           /* 03F300 */
void Con_Printf(const char *fmt, ...);    /* 040790 */
void free(void *p);                       /* 22C609 */
char *strstr(const char *s, const char *sub);
void *malloc(size_t n);
void CL_RemoveFromResourceList(resource_t *p); /* 02D500 (esi = p) */
void CL_AddToResourceList(resource_t *p, resource_t *list); /* 02D490 (eax = p, ecx = list) */

/* bit writing state (hlsdk bf_write, 4319C0; w14.h names the bytes bfwrite) */
typedef struct {
    int nCurOutputBit;                    /* 00 */
    byte *pOutByte;                       /* 04 */
    sizebuf_t *pbuf;                      /* 08 */
} bfwrite_t;
GLOBAL(bfwrite_t, w24_bfwrite);           /* 4319C0 (= w14's bfwrite) */
void MSG_WriteBits(unsigned int data, int numbits); /* 03E220 (eax = data, ecx = numbits) */
static inline void MSG_StartBitWritingInline(sizebuf_t *buf)
{
    w24_bfwrite.nCurOutputBit = 0;
    w24_bfwrite.pOutByte = buf->data + buf->cursize;
    w24_bfwrite.pbuf = buf;
}
#define FSB_OVERFLOWED 2
static inline void MSG_EndBitWritingInline(void)
{
    if (!(w24_bfwrite.pbuf->flags & FSB_OVERFLOWED)) {
        *w24_bfwrite.pOutByte &= 0xFF >> (8 - w24_bfwrite.nCurOutputBit);
        SZ_GetSpace(w24_bfwrite.pbuf, 1);
        w24_bfwrite.nCurOutputBit = 0;
        w24_bfwrite.pOutByte = 0;
        w24_bfwrite.pbuf = 0;
    }
}
/* file consistency (hlsdk consistency_t, Xbox 0x2C), cl.consistency_list[] at 77322C */
typedef struct {
    char *filename;                       /* 00 */
    int issound;                          /* 04 */
    int orig_index;                       /* 08 */
    int value;                            /* 0C */
    int check_type;                       /* 10: force_exactfile, force_model_samebounds, .._specifybounds, .._if_avail */
    vec3_t mins, maxs;                    /* 14 */
} consistency_t;
GLOBAL(int, cl_need_force_consistency_response); /* 749E54 */
GLOBAL(int, cl_num_consistency);          /* 778A2C */
GLOBAL(consistency_t, cl_consistency_list[512]); /* 77322C */
#define clc_fileconsistency 7
int MD5_Hash_File(byte digest[16], const char *filename, int bSeed, unsigned int seed[4]); /* 041C70 (edx = filename) */
int R_GetStudioBounds(const char *filename, float *mins, float *maxs); /* 092880 (ecx = filename) */
void COM_Munge(byte *data, int len, int seq); /* 040050 (eax = len) */
void CL_SendConsistencyInfo(sizebuf_t *msg);
/* CL_RegisterResources */
void Unk_0C3B10(void);                    /* 0C3B10 (world setup after a map's resources: decals, spawn points) */
void UI_LoadXPR(const char *name);        /* 0C4770 (edx = name): loads media/<name>.xpr */
void Unk_04F8D0(void);                    /* 04F8D0 */
void Unk_033A50(void);                    /* 033A50 */
GLOBAL(int, cl_551D9C);                   /* 551D9C */
GLOBAL(model_t *, cl_worldmodel);         /* 778A68 */
void COM_Munge2(byte *data, int len, int seq); /* 040240 (eax = len) */
void MSG_WriteString(sizebuf_t *sb, const char *s); /* 03E030 (ecx = sb, esi = s) */
void CL_RegisterResources(sizebuf_t *msg);
/* CL_BatchUploadRequest */
#define RES_REQUESTED 8
int HPAK_GetDataPointer(const char *pakname, resource_t *p, byte **pbuffer, int *bufsize); /* 0590B0 */
char *COM_BinPrintf(const byte *buf, int len); /* 03DEE0 (ebx = len) */
void Netchan_CreateFragments_(void *chan, sizebuf_t *msg); /* 06A910 (Netchan_CreateFragments without its server flag) */
void CL_BatchUploadRequest(void);
/* CL_StartResourceDownloading: cls.dl */
typedef struct { struct { int size; } info[8]; } resourceinfo_t;
int COM_SizeofResourceList(resource_t *list, resourceinfo_t *ri); /* 03D9F0 (edi = list, ebx = ri) */
GLOBAL(int, cls_dl_nTotalSize);           /* 785600 */
GLOBAL(int, cls_dl_nTotalToTransfer);     /* 785604 */
GLOBAL(int, cls_dl_nRemainingToTransfer); /* 785608 */
GLOBAL(float, cls_dl_fLastStatusUpdate);  /* 78560C */
GLOBAL(int, cls_dl_rgStats[24]);          /* 78559C: download statistics */
GLOBAL(int, cls_dl_nCurStat);             /* 7855FC */
extern double realtime;                   /* 6CE040 */
GLOBAL(int, g_551F9C);                    /* 551F9C */
void CL_StartResourceDownloading(int bCustom);
/* CL_ParseConsistencyInfo */
typedef struct { int shouldCRC, firstCRCDone; unsigned initialCRC; } w24_mod_known_info_t; /* model_w10.h's mod_known_info_t */
#define W24_SIZEOF_MODEL 0x188
extern byte mod_known[];                  /* 6E88E0: model_t[] (model_w10.h) */
extern w24_mod_known_info_t mod_known_info[]; /* 438C38 */
#define MOD_KNOWN_INDEX(m) (((byte *)(m) - mod_known) / W24_SIZEOF_MODEL)
int MSG_ReadBits(int numbits);            /* 03E560 (eax = numbits) */
model_t *Mod_FindName(const char *name, int trackCRC); /* 048E40 (eax = name) */
void COM_UnMunge(byte *data, int len, int seq); /* 040140 (eax = len) */
void CL_ParseConsistencyInfo(void);
/* MSG_ReadBitString as the compiler inlines it: 8-bit characters up to a 0, into a static buffer */
extern char msg_bitstringbuf[];           /* 425BF8 */
static inline char *MSG_ReadBitStringInline(void)
{
    char *p = msg_bitstringbuf, c;
    msg_bitstringbuf[0] = 0;
    while ((c = (char)MSG_ReadBits(8)) != 0)
        *p++ = c;
    *p = 0;
    return msg_bitstringbuf;
}
void CL_ParseResourceList(void);
/* CL_RemoveCustomization: a decal customization's pInfo is a wad cache (model_w10.h's cachewad_t) */
typedef struct { void *data; } w24_cache_user_t;
typedef struct { char name[64]; w24_cache_user_t cache; } w24_cachepic_t;   /* 0x44 */
typedef struct { char *name; w24_cachepic_t *cache; int cacheCount, cacheMax; void *lumps; } w24_cachewad_t;
void R_DecalRemoveAll(int textureIndex);  /* 053160 (esi = textureIndex) */
void *Cache_Check(w24_cache_user_t *c);   /* 0C9080 */
void Cache_Free(w24_cache_user_t *c);     /* 0C9020 (eax = c) */
#define CL_PLAYERCUSTOM(n) ((customization_t *)(cl_players + PLAYERINFO_SIZE * (n)))
void CL_RemoveCustomization(int nPlayerNum, customization_t *pRemove);
int MSG_ReadShort(void);                  /* 03E960 */
char *MSG_ReadString(void);               /* 03EA90 */
int MSG_ReadLong(void);                   /* 03E9F0 */
int COM_CreateCustomization(customization_t *pListHead, resource_t *pResource, int playernumber, int flags,
    customization_t **pCustomization, int *nLumps); /* 03D620 */
#define FCUST_FROMHPAK 1
void CL_ParseCustomization(void);
void CL_AllocEntityBuffer551EF4(int maxEdicts); /* 093180 (ebx = maxEdicts): allocates cl_551EF4 (8 bytes an entity) */
void CL_ReallocateDynamicData(int nMaxClients);
GLOBAL(char, com_gamedir[]);              /* 7481E0 */
extern int sv_active;                     /* 5EF7C0 */
void COM_FileBase(const char *in, char *out); /* 03EED0 (edi = in, ebx = out) */
int Q_strncasecmp(const char *s1, const char *s2, int n); /* 03DC30 (ecx, edx, eax) */
void CL_Disconnect(void);                 /* 028F20 */
void Host_ShutdownServer(int crash);      /* 05C9D0 */
void CL_CheckGameDirectory(const char *gamedir);
/* CL_BuildMapPreloadList */
GLOBAL(const char *, g_szPreloadsName);   /* 371FA4: "multiplayer_preloads" */
GLOBAL(const char *, g_szReslistsDir);    /* 371FA8: "reslists" */
GLOBAL(const char *, g_szReslistExt);     /* 371FAC: ".lst" */
extern char eng_com_token[];              /* 747DC0: the engine's com_token (w10's name) */
#ifndef DECOMP_TEST
/* the engine's COM_Parse is eng_COM_Parse (03EF80); the name COM_Parse belongs to the game DLL's (149F10, its own token
 * buffer): the Vita build linked these calls to that one (Mod_LoadEntities read the engine's token, found nothing) */
#define COM_Parse eng_COM_Parse
#endif
char *COM_Parse(char *data);              /* 03EF80 (eax = data) */
int COM_TokenWaiting(const char *buffer); /* 03F110 (eax = buffer) */
int CL_MapFileExists(const char *mapname); /* 0790D0: maps/<name>.bsp is in the file system */
int sprintf(char *buf, const char *fmt, ...);
void *realloc(void *p, size_t n);
size_t strlen(const char *s);
char *strcpy(char *d, const char *s);
int strcmp(const char *a, const char *b);
char *strncpy(char *d, const char *s, size_t n);
int CL_BuildMapPreloadList(char **ppList, char *mapcycle, const char *curmap);
/* CL_ParseBaseline */
delta_t **DELTA_LookupRegistration(const char *name);  /* 046070 (ecx = name) */
int DELTA_ParseDelta(byte *from, byte *to, delta_t *pFields); /* 0448F0 */
int MSG_PeekBits(int numbits);            /* 03E670 */
GLOBAL(int, cl_highentity);               /* 778A30: the highest entity number of the baseline */
#define ENTITY_BEAM 2
#define ES_ENTITYTYPE 0x04                /* byte (Xbox) */
void CL_ParseBaseline(void);
/* the small svc_ handlers (cl_parsefuncs[] at 371CF8: opcode, name, handler) */
#define PROTOCOL_VERSION 46
GLOBAL(int, cl_viewentity);               /* 778A64 */
GLOBAL(int, cl_paused);                   /* 74A25C */
GLOBAL(int, cl_intermission);             /* 74A27C */
GLOBAL(int, vid_recalc_refdef);           /* 6CE2CC */
GLOBAL(byte, g_bShotFired);               /* 552B9D (c22's name) */
GLOBAL(float, cl_viewangles[3]);          /* 74A120 */
GLOBAL(int, host_6CE240);                 /* 6CE240 */
GLOBAL(int, host_6CE278);                 /* 6CE278 */
GLOBAL(int, host_6CE288);                 /* 6CE288 */
GLOBAL(int, cls_playerbits);              /* 785628: zeroed before packet entities are parsed */
void COM_ExplainDisconnection(int print, const char *fmt, ...); /* 03DF70 */
void Host_EndGame(const char *fmt, ...);  /* 05BC40 */
void SCR_CenterPrint(const char *str);    /* 055180 (esi = str) */
void Cbuf_AddText(const char *text);      /* 03B970 (edi = text) */
xreal MSG_ReadHiresAngle(void);           /* 03EBD0 */
void CL_ParseServerInfo(void);            /* 02E780 */
void CL_ParsePacketEntities(int delta, int *playerbits); /* 0242F0 */
void CL_25BF0(void);                      /* 025BF0 */
void CL_Restore(const char *filename);    /* 02FCC0 (edx = filename) */
void CL_Parse_Disconnect(void);
void CL_Parse_Version(void);
void CL_Parse_SetView(void);
void CL_Parse_Print(void);
void CL_Parse_CenterPrint(void);
void CL_Parse_StuffText(void);
void CL_Parse_ServerInfo(void);
void CL_Parse_AddAngle(void);
void CL_Parse_StopSound(void);
void CL_Parse_SetPause(void);
void CL_Parse_Intermission(void);
void CL_Parse_Finale(void);
void CL_Parse_Cutscene(void);
void CL_Parse_PacketEntities(void);
void CL_Parse_DeltaPacketEntities(void);
void CL_Parse_Choke(void);
void CL_Parse_Restore(void);
#endif
