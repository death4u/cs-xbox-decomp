/* w14.h - the engine subsystems Host_Init calls (agent w14): cvar.c / cmd.c / common.c and the *_Init functions.
 * Builds on w8's start-up header (w8_cvar_t, w8_sizebuf_t, cmd_function_t, the zone/hunk blocks). */
#ifndef W14_H
#define W14_H
#include "startup_w8.h"
#include "w14_test_redirect.h"

#define FCVAR_ARCHIVE      0x01
#define FCVAR_USERINFO     0x02
#define FCVAR_SERVER       0x04
#define FCVAR_EXTDLL       0x08
#define FCVAR_CLIENTDLL    0x10
#define FCVAR_PROTECTED    0x20
#define FCVAR_SPONLY       0x40
#define FCVAR_PRINTABLEONLY 0x80
#define FCVAR_UNLOGGED     0x100

/* common.c */
int Q_strncasecmp(const char *s1, const char *s2, int n);   /* 03DC30 (ecx, edx, eax = n) */
int Q_atoi(const char *str);                               /* 03DC80 (edx = str) */
xreal Q_atof(const char *str);                             /* 03DD30 (ecx = str), st0 */
char *eng_COM_Parse(char *data);                           /* 03EF80 (eax = data) */
#ifdef DECOMP_TEST
char *COM_Parse(char *data);
#else   /* the game DLL has a COM_Parse and a com_token of its own */
#define COM_Parse eng_COM_Parse
#endif
char *va(const char *fmt, ...);                            /* 03F300 */
void SZ_Print(w8_sizebuf_t *buf, const char *data);        /* 03ED90 (ecx = buf, edi = data) */
#define com_token eng_com_token
GLOBAL(char, com_token[1024]);                             /* 747DC0 */

/* cvar.c */
void Cvar_Set(const char *name, const char *value);        /* 0421D0 (eax = name) */
void Cvar_RemoveHudCvars(void);                            /* 042400 */
char *Cvar_IsMultipleTokens(const char *varname);          /* 042500 (eax = varname) */
qboolean Cvar_Command(void);                               /* 042580 */
void Cvar_WriteVariables(void *f);                         /* 0426C0 (edi = f) */
void FS_FPrintf(void *f, const char *fmt, ...);            /* 0468A0 */
char *MD5_Print(const byte *hash);                         /* 041E30 (ebx = hash) */
typedef void (*w14_cmdhook_t)(unsigned int *);
GLOBAL(w14_cmdhook_t, g_pfnCmdArgvHook);                   /* 37855C (debug hook: Con_DPrintf in the release) */
typedef void (*w14_voidfn_t)(void);
GLOBAL(w14_voidfn_t, g_pfnCmdArgcHook);                /* 378558 */
GLOBAL(char, cvar_multitoken[0x204]);                       /* 5C9668 */
GLOBAL(char, md5_szReturn[0x40]);                          /* 4349E0 */

/* cmd.c */
int Cmd_Argc(void);                                        /* 03C5D0 */
char *Cmd_Argv(unsigned int arg);                          /* 03C5E0 */
char *Cmd_Args(void);                                      /* 03C610 */
GLOBAL(unsigned int, cmd_argc);                            /* 4253E8 */
GLOBAL(char *, cmd_argv[80]);                              /* 4251A8 */
GLOBAL(char *, cmd_null_string);                           /* 3720A8 */
GLOBAL(char *, cmd_args);                                  /* 5518E0 */
typedef struct cmdalias_s { struct cmdalias_s *next; char name[32]; char *value; } cmdalias_t;
#define cmd_source g_demoCommandsAllowed                   /* 748648 (named by w5) */
GLOBAL(int, cmd_wait);                                     /* 748640 */
GLOBAL(cmdalias_t *, cmd_alias);                           /* 748644 */
GLOBAL(int, cmd_source);
void Cmd_Wait_f(void);                                     /* 03B8F0 */
void Cbuf_InsertText(const char *text);                    /* 03B9D0 (eax = text) */
void Cbuf_InsertTextLines(const char *text);               /* 03BA80 */
void Cbuf_Execute(void);                                   /* 03BB50 */
char *CopyString(const char *in);                          /* 03C1E0 */
void Cmd_TokenizeString(char *text);                       /* 03C620 (eax = text) */
void Cmd_AddMallocCommand(const char *name, void (*fn)(void), int flags); /* 03C8C0 (edi = name) */
void Cmd_AddGameCommand(const char *name, void (*fn)(void)); /* 03C970 */
void Cmd_RemoveMallocedCommands(int flag);                 /* 03C990 (ebx = flag) */
void Cmd_ExecuteString(int src, char *text);               /* 03CA10 (eax = src) */
qboolean Cmd_ForwardToServerInternal(w8_sizebuf_t *pBuf);  /* 03CB30 (ebx = pBuf) */
void Cmd_ForwardToServer(void);                            /* 03CCC0 */
void Cmd_Echo_f(void);                                     /* 03C170 */
void CL_RecordHUDCommand(const char *name);                /* 020370 (eax = name) */
GLOBAL(int, cls_demorecording);                            /* 785454 */
GLOBAL(int, cls_demoplayback);                             /* 785458 */
GLOBAL(int, cls_spectator);                                /* 78578C */
static inline void Z_Free_w14(void *p)   /* Z_Free, inlined everywhere */
{
    g_nZoneAllocs--;
    Mem_DPrintf(2, "%s(%d): ZONE free (unknown block size) - now %d zone allocation(s) \n", g_nZoneAllocs);
    free(p);
}
static inline void Q_memcpy_w14(void *dest, const void *src, int count)   /* Q_memcpy, inlined */
{
    int i;
    if ((((int)dest | (int)src | count) & 3) == 0) {
        count >>= 2;
        for (i = 0; i < count; i++) ((int *)dest)[i] = ((const int *)src)[i];
    } else
        for (i = 0; i < count; i++) ((byte *)dest)[i] = ((const byte *)src)[i];
}

/* client / server state touched by the cvars */
GLOBAL(char, serverinfo[0x200]);                           /* 748420 */
GLOBAL(char, cls_userinfo[0x100]);                         /* 785148 */
GLOBAL(w8_sizebuf_t, cls_netchan_message);                 /* 781344 */
GLOBAL(int, cl_maxclients);                                /* 778A5C */
void Info_SetValueForKey(char *s, const char *key, const char *value, int maxsize); /* 0659B0 (eax = key) */
void SV_BroadcastCommand(const char *fmt, ...);            /* 09F900 */
void SV_BroadcastPrintf(const char *fmt, ...);             /* 05C460 */
void Log_Printf(const char *fmt, ...);                     /* 094090 */
void Con_DPrintf(const char *fmt, ...);                    /* 1141E0 */
int snprintf(char *b, w8_size_t n, const char *fmt, ...);
char *strncat(char *d, const char *s, w8_size_t n);

/* w8's functions this module defines (w8's header declared them under its test names) */
void Cvar_DirectSet(w8_cvar_t *var, const char *value);    /* 041F90 */
/* the *_Init functions of Host_Init (init_w14.c) */
void Host_InitLocal(void);                                 /* 05BE30 */
void V_Init(void);                                         /* 0B6710 */
void COM_Init(void);                                       /* 03E0D0 */
void HPAK_Init(void);                                      /* 05BA60 */
void Key_Init(void);                                       /* 0662B0 */
void Con_Init(void);                                       /* 040650 */
void DELTA_Init(void);                                     /* 0461F0 */
void R_InitTextures(void);                                 /* 04F0C0 */
void Host_ClearState_B6E40(void);                          /* 0B6E40 */
void Host_InitCommands(void);                              /* 064D80 */
void SV_SetMaxclients(void);                               /* 0A1960 */
void BuildGammaTable(float g);                             /* 0B56A0 */
void HPAK_List_f(void);                                    /* 05A880 */
void HPAK_Remove_f(void);                                  /* 05AFB0 */
void HPAK_Validate_f(void);                                /* 05B0F0 */
void HPAK_Extract_f(void);                                 /* 05B580 */
void Key_Bind_f(void);                                     /* 065F40 */
void Key_Unbind_f(void);                                   /* 065DC0 */
void Key_Unbindall_f(void);                                /* 065EA0 */
void Key_Escape_f(void);                                   /* 065ED0 */
void Con_ToggleConsole_f(void);                            /* 040630 */
void Con_ConsoleUp_f(void);                                /* 040920 */
void Con_ConsoleDown_f(void);                              /* 040970 */
void Con_ConsoleExecute_f(void);                           /* 040A40 */
void Con_Dump_f(void);                                     /* 040D80 */
void DELTA_DumpStats_f(void);                              /* 0461B0 */
void DELTA_ClearStats_f(void);                             /* 0460F0 */
void DELTA_AddDefinition(const char *name, void *fields, int count); /* 0456A0 */
GLOBAL(w8_cvar_t, host_killtime);    GLOBAL(w8_cvar_t, sys_ticrate);     GLOBAL(w8_cvar_t, fps_max);
GLOBAL(w8_cvar_t, fps_modem);        GLOBAL(w8_cvar_t, hostname);        GLOBAL(w8_cvar_t, host_limitlocal);
GLOBAL(w8_cvar_t, host_framerate);   GLOBAL(w8_cvar_t, host_speeds);     GLOBAL(w8_cvar_t, host_profile);
GLOBAL(w8_cvar_t, mp_logfile);       GLOBAL(w8_cvar_t, mp_logecho);      GLOBAL(w8_cvar_t, sv_stats);
GLOBAL(w8_cvar_t, developer);        GLOBAL(w8_cvar_t, deathmatch);      GLOBAL(w8_cvar_t, coop);
GLOBAL(w8_cvar_t, pausable);         GLOBAL(w8_cvar_t, skill);           GLOBAL(w8_cvar_t, sys_timescale);
GLOBAL(w8_cvar_t, v_dark);           GLOBAL(w8_cvar_t, crosshair);       GLOBAL(w8_cvar_t, v_gamma);
GLOBAL(w8_cvar_t, v_lightgamma);     GLOBAL(w8_cvar_t, v_texgamma);      GLOBAL(w8_cvar_t, v_brightness);
GLOBAL(w8_cvar_t, v_lambert);        GLOBAL(w8_cvar_t, v_direct);
GLOBAL(w8_cvar_t, con_fastmode);     GLOBAL(w8_cvar_t, con_notifytime);  GLOBAL(w8_cvar_t, con_color);
GLOBAL(byte, bfwrite[12]);           /* 4319C0 */
typedef struct { byte b[24]; } w14_bfread_t;
GLOBAL(w14_bfread_t, bfread);        /* 42FFF8 (w11's bf_read_t) */
GLOBAL(void *, hash_pak_queue);      /* 551D70 */
GLOBAL(char, con_lines[200][78]);    /* 744060 (the notify/console text lines: first byte cleared) */
GLOBAL(int, con_x);                  /* 551918 */
GLOBAL(int, con_current);            /* 55191C */
GLOBAL(int, con_initialized);        /* 551904 */
GLOBAL(int, keyshift[256]);          /* 6CA7C0 */
GLOBAL(int, key_linepos);            /* 6CABC0 */
GLOBAL(int, menubound[256]);         /* 6CB3E0 */
GLOBAL(int, consolekeys[256]);       /* 6CB7E0 */
GLOBAL(char, key_lines[32][256]);    /* 6CBBE0 */
GLOBAL(byte, g_DeltaClientData[]);   /* 372540 (delta field tables) */
GLOBAL(byte, g_DeltaWeaponData[]);   /* 372178 */
GLOBAL(byte, g_DeltaUsercmd[]);      /* 3724C0 */
GLOBAL(byte, g_DeltaEntityState[]);  /* 3726E8 */
GLOBAL(byte, g_DeltaEvent[]);        /* 372200 */
typedef struct { char name[16]; unsigned int width, height; int pad[7]; unsigned int offsets[4]; int pad2; } w14_texture_t;
GLOBAL(w14_texture_t *, r_notexture_mip);  /* 6E7FC0 */
GLOBAL(int, auth_client[14]);
GLOBAL(int, auth_clients[0x700]);
/* net_ws.c (net_w14.c).  The Xbox sockets (XNet / WinSock, 0x263xxx) are opened later by NET_Config, not here. */
void NET_Init(void);                                       /* 06D530 */
void NetGraph_InitColors(void);                            /* 06D900 */
void NET_AllocateQueues(void);                             /* 06C950 */
void MaxPlayers_f(void);                                   /* 06D440 */
DWORD WINAPI NET_ThreadMain(void *arg);                    /* 06C5D0 */
double atof(const char *s);
GLOBAL(w8_cvar_t, maxhumanplayers);  GLOBAL(w8_cvar_t, net_address);     GLOBAL(w8_cvar_t, ipname);
GLOBAL(w8_cvar_t, ip_hostport);      GLOBAL(w8_cvar_t, hostport);        GLOBAL(w8_cvar_t, defport);
GLOBAL(w8_cvar_t, ip_clientport);    GLOBAL(w8_cvar_t, clientport);      GLOBAL(w8_cvar_t, clockwindow);
GLOBAL(w8_cvar_t, fakelag);          GLOBAL(w8_cvar_t, fakebw);          GLOBAL(w8_cvar_t, fakeloss);
GLOBAL(w8_cvar_t, net_graph);        GLOBAL(w8_cvar_t, net_graphwidth);  GLOBAL(w8_cvar_t, net_scale);
GLOBAL(w8_cvar_t, net_graphpos);
GLOBAL(int, g_netThreaded);          /* 551E14 (use_thread, named by w5) */
GLOBAL(int, net_thread_initialized); /* 551E18 */
GLOBAL(int, noip);                   /* 551E1C */
GLOBAL(int, net_sleepforever);       /* 378828 */
typedef struct net_messages_s { struct net_messages_s *next; int preallocated; byte *buffer; int pad[6]; } net_messages_t;
GLOBAL(net_messages_t *, normalqueue); /* 551E64 */
GLOBAL(HANDLE, hNetThread);          /* 551E68 */
GLOBAL(DWORD, dwNetThreadId);        /* 6BA5B4 */
GLOBAL(CRITICAL_SECTION, g_netCritSec); /* 6BA5C0 (named by w5) */
typedef struct w14_packetlag_s { byte pad[0x20]; struct w14_packetlag_s *pPrev, *pNext; } w14_packetlag_t;
GLOBAL(w14_packetlag_t, g_netLagData[3]); /* 448AC8 (named by w5) */
GLOBAL(w8_sizebuf_t, net_message);   /* 6BA580 */
GLOBAL(w8_sizebuf_t, in_message);    /* 6A95A0 */
GLOBAL(byte, net_message_buffer[0x10000]); /* 6BA600 */
GLOBAL(byte, in_message_buffer[0x10000]);  /* 6AA580 */
GLOBAL(byte, netcolors[24][3]);      /* 440BB8 */
#endif
