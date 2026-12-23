/* cmds_p4.c - engine leftovers (agent p4): maxplayers, two ClientDLL_ input calls */
#include "p4_test_redirect.h"   /* first: the test image calls the originals of the functions listed there */
#include "w32.h"
#undef MaxPlayers_f
#undef ClientDLL_DeactivateMouse
#undef ClientDLL_ClearStates
GLOBAL(void *, cl_funcs[0x2B]);               /* 7D6CA0: cldll_func_t (cdll_w51.h) */
GLOBAL(int, g_bShutdownHook);                  /* 55184C: the client DLL's functions are linked */
GLOBAL(int, g_bClientDllCall);                 /* 7D6D4C */
typedef void (*p4_hookfn_t)(void);
typedef void (*p4_argvhook_t)(unsigned *arg);
GLOBAL(p4_hookfn_t, g_pfnCmdArgcHook);         /* 378558 */
GLOBAL(p4_argvhook_t, g_pfnCmdArgvHook);       /* 37855C */
GLOBAL(unsigned, cmd_argc);                    /* 4253E8 */
GLOBAL(char *, cmd_argv[80]);                  /* 4251A8 */
GLOBAL(char *, cmd_null_string);               /* 3720A8: "" */
static inline unsigned Cmd_Argc_(void) { g_pfnCmdArgcHook(); return cmd_argc; }
static inline char *Cmd_Argv_(unsigned arg) { g_pfnCmdArgvHook(&arg); return arg >= cmd_argc ? cmd_null_string : cmd_argv[arg]; }

/* 06D440: MaxPlayers_f - "maxplayers [n]": 1 .. the limit, not while a server runs; one player = no deathmatch */
void MaxPlayers_f(void)
{
    int n;
    w8_cvar_t *var;
    if (Cmd_Argc_() != 2) {
        Con_Printf("\"maxplayers\" is \"%u\"\n", svs_maxclients);
        return;
    }
    if (sv_active) {
        Con_Printf("maxplayers cannot be changed while a server is running.\n");
        return;
    }
    n = Q_atoi(Cmd_Argv_(1));
    if (n < 1) n = 1;
    if (n > svs_maxclientslimit) {
        n = svs_maxclientslimit;
        Con_Printf("\"maxplayers\" set to \"%u\"\n", n);
    }
    svs_maxclients = n;
    if (n == 1) {
        var = Cvar_FindVar("deathmatch");
        if (var) Cvar_DirectSet(var, "0");
    } else {
        var = Cvar_FindVar("deathmatch");
        if (var) Cvar_DirectSet(var, "1");
    }
}

/* 0ACF30: ClientDLL_DeactivateMouse */
void ClientDLL_DeactivateMouse(void)
{
    if (g_bShutdownHook && cl_funcs[0x28 / 4])
        ((void (*)(void))cl_funcs[0x28 / 4])();
}

/* 0ACF50: ClientDLL_ClearStates */
void ClientDLL_ClearStates(void)
{
    if (g_bShutdownHook && cl_funcs[0x30 / 4]) {
        g_bClientDllCall = 1;
        ((void (*)(void))cl_funcs[0x30 / 4])();
        g_bClientDllCall = 0;
    }
}
