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
char *COM_Parse(char *data);                               /* 03EF80 (eax = data) */
char *va(const char *fmt, ...);                            /* 03F300 */
void SZ_Print(w8_sizebuf_t *buf, const char *data);        /* 03ED90 (ecx = buf, edi = data) */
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
#endif
