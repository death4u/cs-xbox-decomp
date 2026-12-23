/* cl_w30.h - client engine continued (events, cl_main.c, cl_ents.c, cl_tent.c), agent w30.
 * Builds on cl_w27.h (and through it cl_w24/w21/w19/w15/w11, cl_ents_w5). */
#ifndef CL_W30_H
#define CL_W30_H
#include "cl_w27.h"
#include "cl_ents_w5.h"
#include "w30_test_redirect.h"   /* after the others: its #undefs win */

/* redeclared after the redirect (the test build renames them) */
event_hook_t *CL_FindEventHook(const char *name); /* 031CC0 (ecx = name) */
void CL_QueueEvent(int flags, int index, float delay, event_args_t *pargs); /* 031390 (ebx = flags) */
void AngleVectors(const float *angles, float *forward, float *right, float *up); /* 067330 */
GLOBAL(void *, pmove);                    /* 552C34: playermove_t * */

/* events (cl_events.c) */
GLOBAL(cvar_t, cl_showevents);            /* 3719EC */
void Con_NPrintf(int idx, const char *fmt, ...); /* 040C50 */
void CL_ResetEvent(event_info_t *ei);
void CL_FireEvents(void);
void CL_GetEntityVelocity(int entindex, float *velocity);
void NormalizeAngles(float *angles);      /* 067600 (ecx = angles) */
void CL_ParseEvent(void);
void CL_ParseReliableEvent(void);
/* svc_voicedata: the voice code (voice.c, 0x101xxx, decompiled by chat2 in src/cl_dll/voice_c2.c) */
void Voice_LocalPlayerTalkingAck(void);   /* 101F40 (the caller pushes a 1 it ignores) */
int Voice_GetChannel(int nEntity);        /* 1026A0 (edx = nEntity) */
int Voice_AssignChannel(int nEntity);     /* 102620 (edi = nEntity) */
int Voice_AddIncomingData(int nChannel, const char *pchData, int nCount); /* 102760 */
#define FRAME_MSGBYTES_VOICE 0x1B56
void CL_ParseVoiceData(void);
/* PM_TraceTexture: pmove's physents (physent_t, 0xD4 each at pmove+0x244; numphysent at +0x240) */
#define PM_NUMPHYSENT 0x240
#define PM_PHYSENTS 0x244
#define PHYSENT_SIZE 0xD4
#define PE_ORIGIN 0x24                    /* vec3 */
#define PE_MODEL 0x30                     /* model_t * */
#define PE_ANGLES 0x54                    /* vec3 */
#define MOD_TYPE 0x44                     /* int: 0 = mod_brush */
#define MOD_NODES 0xA4                    /* mnode_t * (0x34 each) */
#define MOD_HULL0_FIRSTCLIPNODE 0xD8      /* int */
#define MOD_HULL0_CLIP_MINS 0xE0          /* vec3 */
void *SurfaceAtPoint(void *pModel, void *node, const float *start, const float *end); /* 0770C0 */
const char *PM_TraceTexture(int ground, float *vstart, float *vend);
/* cl_main.c: CL_SendConnectPacket */
typedef int (*w30_authdatafn_t)(byte *buf, int *len);
typedef int (*w30_uniqueidfn_t)(void);
GLOBAL(w30_authdatafn_t, g_pfnGetAuthData);  /* 5EF13C: the certificate for authprotocol 1 */
GLOBAL(w30_uniqueidfn_t, g_pfnGetUniqueId);  /* 5EF154 */
GLOBAL(double, g_connectStartTime);       /* 551898: Sys_FloatTime() at the connect (fs_startup_timings) */
GLOBAL(byte, cls_steamkey[0x400]);        /* 78579C: cls_785B9C bytes of it */
#define PROTOCOL_VERSION 46
#define PORT_SERVER "1001"
int NET_StringToAdr(const char *s, netadr_t *a); /* 06B7F0 (ecx = s) */
int Q_atoi(const char *str);              /* 03DC80 (edx = str) */
int COM_CheckParm(const char *parm);      /* 03F160 (edi = parm) */
char *COM_BinPrintf(const byte *buf, int len); /* 03DEE0 (ebx = len) */
void Info_SetValueForStarKey(char *s, const char *key, const char *value, int maxsize); /* 065760 */
char *CL_GetCDKeyHash(void);              /* 029220 */
void CL_Disconnect_f(void);               /* 0290D0 */
void CL_Disconnect(void);                 /* 028F20 */
void Host_ShutdownServer(int crash);      /* 05C9D0 */
void NET_SendPacket(int sock, int length, void *data, netadr_t to); /* 06CC70 (ebx = sock, ecx = data) */
int Q_strncasecmp(const char *s1, const char *s2, int n); /* 03DC30 (ecx, edx, eax = n) */
void CL_SendConnectPacket(void);
/* CL_CheckForResend */
GLOBAL(cvar_t, cl_resend);                /* 371ADC */
void COM_ExplainDisconnection(int print, const char *fmt, ...); /* 03DF70 */
#define cls_multicastConnect cls_td_unk[0] /* 785788: set by CL_ConnectMulticast */
void CL_CheckForResend(void);
/* CL_Rcon_f */
GLOBAL(cvar_t, rcon_address_cvar);        /* 371AB4: "rcon_address" (rcon_address is cl_w15.h's netadr_t) */
GLOBAL(cvar_t, rcon_port);                /* 371AC8 */
GLOBAL(int, net_old_config);              /* 448ABC: NET_Config's old_config */
GLOBAL(int, net_first_config);            /* 378854: NET_Config's bFirst */
GLOBAL(int, net_configured);              /* 551E6C */
GLOBAL(int, noip);                        /* 551E1C */
void NET_OpenIP(void);                    /* 06CFD0 */
void NET_GetLocalAddress(void);           /* 06D150 */
#define cmd_args_w30 g_listenAddress      /* 5518E0: Cmd_Args() */
void CL_Rcon_f(void);
/* CL_Init: the cvars it registers (names of other modules where they have one) */
GLOBAL(cvar_t, ex_interp);                 /* 371938 */
GLOBAL(cvar_t, ex_extrapmax);              /* 37194C */
GLOBAL(cvar_t, cl_fixtimerate);            /* 371960 */
GLOBAL(cvar_t, cv_cl_showmessages);        /* 371974 */
GLOBAL(cvar_t, cl_name);                   /* 371B90 */
GLOBAL(cvar_t, cv_password);               /* 371B7C */
GLOBAL(cvar_t, cv_team);                   /* 371BB8 */
GLOBAL(cvar_t, cv_model);                  /* 371BE0 */
GLOBAL(cvar_t, cv_skin);                   /* 371BCC */
GLOBAL(cvar_t, cv_topcolor);               /* 371BF4 */
GLOBAL(cvar_t, cv_bottomcolor);            /* 371C08 */
GLOBAL(cvar_t, rate_cvar);                 /* 371C1C */
GLOBAL(cvar_t, cl_updaterate);             /* 371C30 */
GLOBAL(cvar_t, cv_cl_lw);                  /* 371C44 */
GLOBAL(cvar_t, cv_cl_lc);                  /* 371C58 */
GLOBAL(cvar_t, cl_dlmax);                  /* 371C6C */
GLOBAL(cvar_t, fs_startup_timings);        /* 371CD0 */
GLOBAL(cvar_t, fs_lazy_precache);          /* 371C94 */
GLOBAL(cvar_t, fs_precache_timings);       /* 371CA8 */
GLOBAL(cvar_t, cv_fs_perf_warnings);       /* 371CBC */
GLOBAL(cvar_t, cv_cl_latency);             /* 3719B0 */
GLOBAL(cvar_t, cl_clockreset);             /* 371A00 */
GLOBAL(cvar_t, cl_showevents);             /* 3719EC */
GLOBAL(cvar_t, cv_cl_himodels);            /* 371A14 */
GLOBAL(cvar_t, cv_cl_gaitestimation);      /* 371A28 */
GLOBAL(cvar_t, cv_cl_idealpitchscale);     /* 371AA0 */
GLOBAL(cvar_t, cl_resend);                 /* 371ADC */
GLOBAL(cvar_t, cl_timeout);                /* 371A3C */
GLOBAL(cvar_t, cv_cl_cmdbackup);           /* 3719D8 */
GLOBAL(cvar_t, cl_shownet);                /* 371A50 */
GLOBAL(cvar_t, rcon_address_cvar);         /* 371AB4 */
GLOBAL(cvar_t, rcon_port);                 /* 371AC8 */
GLOBAL(cvar_t, cv_cl_solid_players);       /* 371A78 */
GLOBAL(cvar_t, cv_cl_slist);               /* 371AF0 */
GLOBAL(cvar_t, cl_download_ingame);        /* 371B40 */
GLOBAL(cvar_t, cl_allowdownload);          /* 371B04 */
GLOBAL(cvar_t, cv_cl_allowupload);         /* 371B18 */
GLOBAL(cvar_t, cl_gg);                     /* 3718F0 */
GLOBAL(cvar_t, cv_cl_cmdrate);             /* 371B2C */
GLOBAL(cvar_t, cv_cl_lightmin);            /* 371C80 */
GLOBAL(cvar_t, cv_cl_aimrate);             /* 380938 */
GLOBAL(cvar_t, cv_cl_logresources);        /* 37A5DC */
GLOBAL(cvar_t, cv_cl_hdrbloom);            /* 37A588 */
GLOBAL(cvar_t, cv_cl_hdrblur);             /* 37A59C */
GLOBAL(cvar_t, cv_cl_dynamicgamma);        /* 37A2F0 */
GLOBAL(cvar_t, cv_cl_dynamicgamma_bias);   /* 37A304 */
GLOBAL(cvar_t, cv_cl_dynamicgamma_darkclamp); /* 37A318 */
GLOBAL(cvar_t, cv_cl_dynamicgamma_lightclamp); /* 37A32C */
GLOBAL(cvar_t, cv_cl_dynamicgamma_darkadjustdt); /* 37A340 */
GLOBAL(cvar_t, cv_cl_dynamicgamma_lightadjustdt); /* 37A354 */
GLOBAL(cvar_t, cv_cl_dynamicgamma_contrastadjustdt); /* 37A368 */
GLOBAL(cvar_t, cv_cl_dynamicgamma_darkthreshold); /* 37A37C */
GLOBAL(cvar_t, cv_cl_dynamicgamma_lightthreshold); /* 37A390 */
GLOBAL(cvar_t, cv_brighten_minrange);      /* 380A20 */
GLOBAL(cvar_t, cv_brighten_maxrange);      /* 380A34 */
GLOBAL(cvar_t, cv_brighten_ambient);       /* 380A48 */
GLOBAL(cvar_t, cv_brighten_shade);         /* 380A5C */
GLOBAL(cvar_t, cv_brighten_maxambient);    /* 380A70 */
GLOBAL(cvar_t, cv_brighten_maxshade);      /* 380A84 */
GLOBAL(cvar_t, cv_brighten);               /* 380A98 */
GLOBAL(cvar_t, cv_r_shadows);              /* 3808EC */
GLOBAL(cvar_t, cv_cl_exportprecaches);     /* 37A5C8 */
GLOBAL(cvar_t, cv_cl_showfps);             /* 3719C4 */
GLOBAL(cvar_t, cv_cl_needinstanced);       /* 37199C */
GLOBAL(cvar_t, dev_overview);              /* 371FF4 */
GLOBAL(cvar_t, cv_cl_logofile);            /* 371B54 */
GLOBAL(cvar_t, cv_cl_logocolor);           /* 371B68 */
GLOBAL(cvar_t, cv_cl_smoothtime);          /* 371FD8 */
GLOBAL(cvar_t, cv_cl_nosmooth);            /* 371FC4 */
GLOBAL(cvar_t, cv_cl_showerror);           /* 371FB0 */
void Cvar_RegisterVariable(cvar_t *var);  /* 0422A0 */
void Cmd_AddCommand(const char *name, void (*fn)(void)); /* 03C760 */
#define MAX_INFO_STRING 256
GLOBAL(int, g_fOnlineGame);               /* 552084 */
GLOBAL(int, g_bLive);                     /* 552080 */
GLOBAL(int, g_iGameMode);                 /* 5259E0 */
GLOBAL(byte, g_552FA8);                   /* 552FA8: "_ah" (auto-help?) */
GLOBAL(void *, g_netapi_requests);        /* 551E0C */
GLOBAL(void *, g_netapi_responses);       /* 551E10 */
GLOBAL(int, g_bTestMode);                 /* 551EFC: cl_timeout is 300 */
GLOBAL(sizebuf_t, cls_datagram);          /* 783808 */
GLOBAL(byte, cls_datagram_buf[4000]);     /* 78381C */
void *COM_LoadFile(const char *path, int usehunk, int *pLength); /* 03F540 */
void TextMessageParse(byte *buf, int len); /* 0B0A30 */
void Sequence_ParseFile(const char *fileName, int isGlobal); /* 01B8A0 (esi = fileName) */
void XBUI_InitCommands(void);             /* 0D7710: the Xbox UI's commands and xbui_threshold */
void CL_InitTEnts(void);                  /* 033DE0: the tracer cvars, the ricochet sounds */
void ClientDLL_HudInit(void);             /* 01CB40: the client dll's HUD_Init */
void DELTA_RegisterDescription(const char *name); /* 045F70 (eax = name) */
/* the commands CL_Init adds */
void CL_Rate_f(void);                     /* 02B950 */
void CL_GameDir_f(void);                  /* 02B850 */
void CL_Connect_f(void);                  /* 029CD0 */
void CL_IncreaseSensitivity_f(void);      /* 029EA0 */
void CL_DecreaseSensitivity_f(void);      /* 029ED0 */
void CL_SetNormalJoystickMode_f(void);    /* 029F00 */
void CL_SetInvertedJoystickMode_f(void);  /* 029F10 */
void CL_FullServerinfo_f(void);           /* 02B740 */
void CL_Retry_f(void);                    /* 029170 */
void CL_Record_f(void);                   /* 0210D0 */
void CL_Stop_f(void);                     /* 020E30 */
void CL_PlayDemo_f(void);                 /* 021690 */
void CL_ViewDemo_f(void);                 /* 021C10 */
void CL_DemPlay_f(void);                  /* 021B00 */
void CL_DemPause_f(void);                 /* 021B30 */
void CL_DemSpeed_f(void);                 /* 021B60 */
void CL_DemStart_f(void);                 /* 021BF0 */
void CL_TimeDemo_f(void);                 /* 021E80 */
void CL_GG_f(void);                       /* 021EE0 */
void CL_ListDemo_f(void);                 /* 01FB60 */
void CL_AppendDemo_f(void);               /* 01E2C0 */
void CL_RemoveDemo_f(void);               /* 01F5B0 */
void CL_SwapDemo_f(void);                 /* 01E8E0 */
void CL_SetDemoInfo_f(void);              /* 01EE20 */
void CL_Listen_f(void);                   /* 027BF0 */
void CL_Commentator_f(void);              /* 027C30 */
void CL_TakeSnapshot_f(void);             /* 02A0D0 */
void CL_StartMovie_f(void);               /* 02A1C0 */
void CL_EndMovie_f(void);                 /* 02A240 */
void CL_PrintEntities_f(void);            /* 02A040 */
void CL_DumpMessageLoad_f(void);          /* 02FEA0 */
void CL_BeginUpload_f(void);              /* 02B2B0 */
void CL_Init(void);
/* small commands */
GLOBAL(cvar_t *, joypitchinvert);         /* 543A0C */
GLOBAL(double, cls_netchan_rate);         /* 781310 */
GLOBAL(char, cl_serverinfo[512]);         /* 749E58 */
/* cl_ents.c: particles (hlsdk particle_t) */
typedef struct w30_particle_s {
    float org[3];                         /* 00 */
    short color, packedColor;             /* 0C */
    struct w30_particle_s *next;          /* 10 */
    float vel[3];                         /* 14 */
    float ramp, die;                      /* 20 */
    int type;                             /* 28 */
} w30_particle_t;
GLOBAL(w30_particle_t *, free_particles);   /* 6A81A8 */
GLOBAL(w30_particle_t *, active_particles); /* 6A8198 */
void R_ParticlePoint(const float *org, short color, float life, int zoffset, int zvel);
/* the engine's efx_api_t (371448): the entries called through it */
typedef void (*w30_rockettrailfn_t)(float *start, float *end, int type);
typedef byte *(*w30_allocdlightfn_t)(int key);   /* dlight_t: origin, radius (+C), color r,g,b (+10), die (+14) */
GLOBAL(w30_rockettrailfn_t, efx_R_RocketTrail);   /* 3714C0: R_RocketTrail (085FA0) */
GLOBAL(w30_allocdlightfn_t, efx_CL_AllocDlight);  /* 371548: CL_AllocDlight (02A510) */
/* model_t flags */
#define EF_ROCKET 1
#define EF_GRENADE 2
#define EF_GIB 4
#define EF_TRACER 0x10
#define EF_ZOMGIB 0x20
#define EF_TRACER2 0x40
#define EF_TRACER3 0x80
#define MOD_FLAGS 0x50
#define ENT_PREVORIGIN 0x694                /* latched.prevorigin */
void CL_EntityTrails(int doTrail, byte *ent, int key);
/* beams (entityType ENTITY_BEAM) */
typedef int (*w30_addentityfn_t)(int type, byte *ent, const char *modelname);
GLOBAL(w30_addentityfn_t, cl_funcs_pAddEntity); /* 7D6CF0: the client dll's HUD_AddEntity */
typedef void (*w30_voidfn_t)(void);
GLOBAL(w30_voidfn_t, g_pfnHook378620);    /* 378620: an empty hook */
GLOBAL(byte *, cl_beamentities[64]);      /* 6A81C0 */
GLOBAL(int, cl_numbeamentities);          /* 6A84C4 */
GLOBAL(const char, g_szEmpty[]);             /* 329F2B: "" */
#define ET_BEAM 3
#define MOD_TYPE_SPRITE 1
#define ENT_LATCHED_PREVFRAME 0x6AC
#define ENT_PREVANGLES 0x6A0
void CL_AddBeamEntity(const byte *state, byte *ent);
/* CL_LinkPacketEntities */
int CL_InterpolateModel(byte *ent);       /* 023770 (eax = ent) */
int CL_EntityTeleported(void *ent);       /* 023200 (eax = ent) */
void CL_ResetPositions(byte *ent);        /* 026740 */
void R_ResetLatchedFull(byte *ent, int full); /* 092430 (ebx = ent, eax = full) */
int VectorCompare(const float *v1, const float *v2); /* 0677D0 (eax, ecx) */
float RandomFloat(float flLow, float flHigh); /* 07AAF0 */
int CL_AddVisibleEntity(int entityType, byte *ent); /* 01C910 (edi = type, esi = ent) */
typedef void (*w30_entfn_t)(byte *ent);
typedef void (*w30_vecfn_t)(float *org);
GLOBAL(w30_entfn_t, efx_R_EntityParticles); /* 37146C */
GLOBAL(w30_vecfn_t, efx_R_RocketFlare);     /* 3714BC */
GLOBAL(int, cl_numvisedicts);             /* 749D20 */
#define MAX_VISEDICTS 512
#define ES_ENTITYTYPE 0x00                /* int (low byte tested) */
#define ES_STATE_4 0x04                   /* byte: bit 0 clear = a beam (the packet's copy) */
#define ES_EFFECTS 0x14                   /* byte */
#define ES_AIMENT 0x16                    /* short */
#define ENT_LASTMOVE 0x6BC                /* float */
#define ENT_ATTACHMENT0 0x6D8
#define EF_BRIGHTFIELD 1
#define EF_BRIGHTLIGHT 4
#define EF_DIMLIGHT 8
#define EF_NOINTERP 0x20
#define EF_LIGHT 0x40
#define MOD_TYPE_STUDIO 3
void CL_LinkPacketEntities(void);
#endif
