/* keys_p4.c - keys.c console commands (agent p4): bind, unbind, unbindall, escape */
#include "p4_test_redirect.h"   /* first: the test image calls the originals of the functions listed there */
#include "w32.h"
#include "startup_w8.h"
#undef Key_Bind_f          /* w14's test redirects point these names at the originals: this file defines them */
#undef Key_Unbind_f
#undef Key_Unbindall_f
#undef Key_Escape_f
typedef void (*p4_hookfn_t)(void);
typedef void (*p4_argvhook_t)(unsigned *arg);
GLOBAL(p4_hookfn_t, g_pfnCmdArgcHook);         /* 378558: an empty hook the inlined Cmd_Argc calls first */
GLOBAL(p4_argvhook_t, g_pfnCmdArgvHook);       /* 37855C: an empty hook the inlined Cmd_Argv calls with the index */
GLOBAL(unsigned, cmd_argc);                    /* 4253E8 */
GLOBAL(char *, cmd_argv[80]);                  /* 4251A8 */
GLOBAL(char *, cmd_null_string);               /* 3720A8: "" */
#define K_ESCAPE 27

/* Cmd_Argc / Cmd_Argv as the original inlines them */
static inline unsigned Cmd_Argc_(void) { g_pfnCmdArgcHook(); return cmd_argc; }
static inline char *Cmd_Argv_(unsigned arg)
{
    g_pfnCmdArgvHook(&arg);
    return arg >= cmd_argc ? cmd_null_string : cmd_argv[arg];
}

/* 065DC0: Key_Unbind_f */
void Key_Unbind_f(void)
{
    int b;
    if (Cmd_Argc_() != 2) {
        Con_Printf("unbind <key> : remove commands from a key\n");
        return;
    }
    b = Key_StringToKeynum(Cmd_Argv_(1));
    if (b == -1) {
        Con_Printf("\"%s\" isn't a valid key\n", Cmd_Argv_(1));
        return;
    }
    if (b == K_ESCAPE) {
        Con_Printf("Can't unbind ESCAPE key\n");
        return;
    }
    Key_SetBinding(b, "");
}

/* 065EA0: Key_Unbindall_f - every key but ESCAPE */
void Key_Unbindall_f(void)
{
    int i;
    for (i = 0; i < 256; i++)
        if (keybindings[i] && i != K_ESCAPE)
            Key_SetBinding(i, "");
}

/* 065ED0: Key_Escape_f - leaves a connection being set up, else the console / chat line */
void Key_Escape_f(void)
{
    if (giSubState5EF188 & 0x10) {
        Cbuf_AddText("disconnect\n");
        giActive = 2;
        giStateInfo = 2;
        giSubState5EF188 = 1;
        Cbuf_Execute();
        return;
    }
    switch (key_dest) {
    case 0:   /* key_game */
        giActive = 2;
        return;
    case 1:   /* key_message */
        key_dest = 0;
        chat_bufferlen = 0;
        chat_buffer[0] = 0;
        return;
    default:
        Sys_Error("Bad key_dest");
    }
}

/* 065F40: Key_Bind_f - "bind <key> [command]": shows or sets a binding; ESCAPE always gets "cancelselect" */
void Key_Bind_f(void)
{
    int i, c, b;
    char cmd[1024];
    c = Cmd_Argc_();
    if (c != 2 && c != 3) {
        Con_Printf("bind <key> [command] : attach a command to a key\n");
        return;
    }
    b = Key_StringToKeynum(Cmd_Argv_(1));
    if (b == -1) {
        Con_Printf("\"%s\" isn't a valid key\n", Cmd_Argv_(1));
        return;
    }
    if (c == 2) {
        if (keybindings[b])
            Con_Printf("\"%s\" = \"%s\"\n", Cmd_Argv(1), keybindings[b]);
        else
            Con_Printf("\"%s\" is not bound\n", Cmd_Argv(1));
        return;
    }
    if (b == K_ESCAPE)
        strcpy(cmd, "cancelselect");
    else {
        cmd[0] = 0;
        for (i = 2; i < c; i++) {
            if (i > 2)
                strncat(cmd, " ", sizeof(cmd) - 1 - strlen(cmd));
            strncat(cmd, Cmd_Argv_(i), sizeof(cmd) - 1 - strlen(cmd));
        }
    }
    Key_SetBinding(b, cmd);
}
