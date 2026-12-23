/* cvarlist_p4.c - cvar.c: the "cvarlist" command (agent p4) */
#include "p4_test_redirect.h"   /* first: the test image calls the originals of the functions listed there */
#include "w26.h"
#undef Cvar_CvarList_f
#ifdef DECOMP_TEST
#define P4_THISCALL __attribute__((thiscall))
#else
#define P4_THISCALL
#endif
typedef struct p4_fs_s p4_fs_t;
typedef struct {
    void *pad0[11];
    void *(P4_THISCALL *Open)(p4_fs_t *fs, const char *name, const char *mode, const char *pathID);   /* +2C */
    void (P4_THISCALL *Close)(p4_fs_t *fs, void *file);                                            /* +30 */
} p4_fs_vtbl_t;
struct p4_fs_s { const p4_fs_vtbl_t *vtbl; };
#define P4FS ((p4_fs_t *)g_pFileSystem)          /* 438C28: IFileSystem (filesystem_w4.h), with Open at +2C */
GLOBAL(w8_cvar_t *, cvar_vars);                /* 551924 */
typedef void (*p4_hookfn_t)(void);
typedef void (*p4_argvhook_t)(unsigned *arg);
GLOBAL(p4_hookfn_t, g_pfnCmdArgcHook);         /* 378558 */
GLOBAL(p4_argvhook_t, g_pfnCmdArgvHook);       /* 37855C */
GLOBAL(unsigned, cmd_argc);                    /* 4253E8 */
GLOBAL(char *, cmd_argv[80]);                  /* 4251A8 */
GLOBAL(char *, cmd_null_string);               /* 3720A8: "" */
static inline unsigned Cmd_Argc_(void) { g_pfnCmdArgcHook(); return cmd_argc; }
static inline char *Cmd_Argv_(unsigned arg) { g_pfnCmdArgvHook(&arg); return arg >= cmd_argc ? cmd_null_string : cmd_argv[arg]; }
int _snprintf(char *buf, unsigned n, const char *fmt, ...);
#define FCVAR_ARCHIVE 1
#define FCVAR_SERVER 4

/* 042890: Cvar_CvarList_f - "cvarlist [?|log [partial]|-a|-s|partial]": the cvars, optionally only the archived or
 * server ones or those starting with partial; "log" also writes them to the first free cvarlist<nn>.txt */
void Cvar_CvarList_f(void)
{
    w8_cvar_t *var;
    int iCvars = 0, iArgs, ipLen = 0, i;
    const char *partial = 0;
    int bAOnly = 0, bSOnly = 0, bLogging = 0;
    void *f = 0;
    char szTemp[256], *s;
    iArgs = Cmd_Argc_();
    if (iArgs > 1) {
        if (!Q_strncasecmp("?", Cmd_Argv_(1), 99999)) {
            Con_Printf("CvarList           : List all cvars\nCvarList [Partial] : List cvars starting with 'Partial'\n"
                       "CvarList log [Partial] : Logs cvars to file \"cvarlist.txt\" in the gamedir.\n");
            return;
        }
        if (!Q_strncasecmp("log", Cmd_Argv_(1), 99999)) {
            for (i = 0; i < 100; i++) {
                _snprintf(szTemp, sizeof(szTemp), "cvarlist%02d.txt", i);
                for (s = szTemp; *s; s++)
                    if (*s == '/') *s = '\\';
                f = P4FS->vtbl->Open(P4FS, szTemp, "r", 0);
                if (!f) break;
                P4FS->vtbl->Close(P4FS, f);
            }
            if (i >= 100) {
                Con_Printf("Can't cvarlist! Too many existing cvarlist output files in the gamedir!\n");
                return;
            }
            f = P4FS->vtbl->Open(P4FS, szTemp, "wt", 0);
            if (!f) {
                Con_Printf("Couldn't open [%s] for writing!\n", szTemp);
                return;
            }
            bLogging = 1;
            if (iArgs == 3) {
                partial = Cmd_Argv(2);
                ipLen = strlen(partial);
            }
        } else if (!Q_strncasecmp("-a", Cmd_Argv(1), 99999))
            bAOnly = 1;
        else if (!Q_strncasecmp("-s", Cmd_Argv(1), 99999))
            bSOnly = 1;
        else {
            partial = Cmd_Argv(1);
            ipLen = Q_strlen(partial);
        }
    }
    Con_Printf("CVar List\n--------------\n");
    for (var = cvar_vars; var; var = var->next) {
        if (bAOnly && !(var->flags & FCVAR_ARCHIVE)) continue;
        if (bSOnly && !(var->flags & FCVAR_SERVER)) continue;
        if (partial && Q_strncasecmp(partial, var->name, ipLen)) continue;
        Cvar_PrintCvar(var, f);
        iCvars++;
    }
    if (iArgs == 2 && partial && *partial)
        Con_Printf("--------------\n%3i CVars for [%s]\nCvarList ? for syntax\n", iCvars, partial);
    else
        Con_Printf("--------------\n%3i Total CVars\nCvarList ? for syntax\n", iCvars);
    if (bLogging) {
        P4FS->vtbl->Close(P4FS, f);
        Con_Printf("cvarlist logged to %s\n", szTemp);
    }
}
