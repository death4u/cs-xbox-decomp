/* cmd_w8.c - command buffer / command registration (cmd.c) and Memory_Init (zone.c) of the Xbox engine (agent w8) */
#include "startup_w8.h"
#include "plat_svt.h"

/* 03B900: Cbuf_Init (the 16 KB command text buffer, a block on the hunk list) */
void Cbuf_Init(void)
{
    xblock_t *blk;
    int i;
    cmd_text.buffername = "cmd_text";
    blk = malloc(sizeof(xblock_t) + 0x4000);
    if (blk) { blk->prev = 0; blk->next = 0; blk->size = 0x4000; blk->data = 0; }
    for (i = 0; i < 0x1000; i++) ((int *)(blk + 1))[i] = 0;
    X_AddBlockToListTail(blk, &g_xblocks[1]);
    cmd_text.cursize = 0;
    cmd_text.flags = 0;
    cmd_text.data = (byte *)(blk + 1);
    cmd_text.maxsize = 0x4000;
}

/* 03C9D0: Cmd_Exists (edi = name) */
int Cmd_Exists(const char *name)
{
    cmd_function_t *cmd;
    for (cmd = cmd_functions; cmd; cmd = cmd->next) {
        const char *a = name, *b = cmd->name;
        if (*a != *b) continue;
        for (;;) {
            if (!*a) return 1;
            a++; b++;
            if (*a != *b) break;
        }
    }
    return 0;
}

/* 03C760: Cmd_AddCommand (the list stays sorted by name) */
void Cmd_AddCommand(const char *name, void (*fn)(void))
{
    w8_cvar_t *v;
    const char *s;
    cmd_function_t *cmd, fake, *p;
    xblock_t *blk;
    if (host_initialized) Sys_Error("Cmd_AddCommand after host_initialized");
    v = Cvar_FindVar(name);
    s = v ? v->string : cvar_null_string;   /* Cvar_VariableString */
    if (*s) {
        Con_Printf("Cmd_AddCommand: %s already defined as a var\n", name);
        return;
    }
    for (cmd = cmd_functions; cmd; cmd = cmd->next) {
        const char *a = name, *b = cmd->name;
        if (*a != *b) continue;
        for (;;) {
            if (!*a) {
                Con_Printf("Cmd_AddCommand: %s already defined\n", name);
                return;
            }
            a++; b++;
            if (*a != *b) break;
        }
    }
    blk = malloc(sizeof(xblock_t) + sizeof(cmd_function_t));
    if (blk) { blk->prev = 0; blk->next = 0; blk->size = sizeof(cmd_function_t); blk->data = 0; }
    cmd = (cmd_function_t *)(blk + 1);
    cmd->next = 0; cmd->name = 0; cmd->function = 0; cmd->flags = 0;
    X_AddBlockToListTail(blk, &g_xblocks[1]);
    cmd->name = name;
    cmd->function = fn;
    cmd->flags = 0;
    fake.next = cmd_functions;
    fake.name = " ";
    p = &fake;
    if (fake.next) {
        do {
            if (stricmp(p->next->name, cmd->name) > 0) {
                cmd->next = p->next;
                p->next = cmd;
                cmd_functions = fake.next;
                return;
            }
            p = p->next;
        } while (p->next);
    }
    p->next = cmd;
    cmd->next = 0;
    cmd_functions = fake.next;
}

/* 03C560: Cmd_Init */
void Cmd_Init(void)
{
    Cmd_AddCommand("stuffcmds", Cmd_StuffCmds_f);
    Cmd_AddCommand("exec", Cmd_Exec_f);
    Cmd_AddCommand("echo", Cmd_Echo_f);
    Cmd_AddCommand("alias", Cmd_Alias_f);
    Cmd_AddCommand("cmd", Cmd_ForwardToServer);
    Cmd_AddCommand("wait", Cmd_Wait_f);
    Cmd_AddCommand("cmdlist", Cmd_CmdList_f);
}

/* 0C9220: Memory_Init (the Xbox's zone is the C heap: only the memory debug commands remain) */
void Memory_Init(void)
{
    int i;
    Cmd_AddCommand("flush", Cache_Flush_f);
    i = COM_CheckParm("-zone");
    if (i && i >= com_argc - 1) Sys_Error("Memory_Init: you must specify a size in KB after -zone");
    Cmd_AddCommand("x_memprintstats", X_MemPrintStats_f);
    Cmd_AddCommand("x_cachebytesize", X_CacheByteSize_f);
    Cmd_AddCommand("x_cacheitemcount", X_CacheItemCount_f);
    Cmd_AddCommand("x_expensivechecks", X_ExpensiveChecks_f);
    Cmd_AddCommand("x_alloclocations", X_AllocLocations_f);
    Cmd_AddCommand("x_gpumemreport", X_GpuMemReport_f);
}

/* 03B970: Cbuf_AddText (edi = text) */
void Cbuf_AddText(const char *text)
{
    int l = 0;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    while (text[l]) l++;
    if (cmd_text.cursize + l >= cmd_text.maxsize) {
        Con_Printf("Cbuf_AddText: overflow\n");
        return;
    }
    Q_memcpy(SZ_GetSpace(&cmd_text, l), text, l);
}
