/* cmd_w14.c - the command buffer and the command line tokenizer of the engine's cmd.c (agent w14; Cbuf_Init,
 * Cbuf_AddText, Cmd_AddCommand ... are w8's, cmd_w8.c) */
#include "w14.h"

/* 03C5D0: Cmd_Argc */
int Cmd_Argc(void)
{
    g_pfnCmdArgcHook();
    return cmd_argc;
}

/* 03C5E0: Cmd_Argv */
char *Cmd_Argv(unsigned int arg)
{
    g_pfnCmdArgvHook(&arg);
    if (arg >= cmd_argc) return cmd_null_string;
    return cmd_argv[arg];
}

/* 03C610: Cmd_Args */
char *Cmd_Args(void)
{
    return cmd_args;
}
