/* cmd_w14.c - the command buffer and the command line tokenizer of the engine's cmd.c (agent w14; Cbuf_Init,
 * Cbuf_AddText, Cmd_AddCommand ... are w8's, cmd_w8.c) */
#include "w14.h"
#include "plat_svt.h"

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

/* 03B8F0: Cmd_Wait_f */
void Cmd_Wait_f(void)
{
    cmd_wait = 1;
}

/* 03B9D0: Cbuf_InsertText (eax = text: in front of the buffered text) */
void Cbuf_InsertText(const char *text)
{
    int templen, l = 0;
    byte *temp;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    templen = cmd_text.cursize;
    while (text[l]) l++;
    if (l + templen >= cmd_text.maxsize) {
        Con_Printf("Cbuf_InsertText: overflow\n");
        return;
    }
    if (templen) {
        temp = Z_Malloc(templen);
        Q_memcpy(temp, cmd_text.data, templen);
        cmd_text.flags &= ~2;   /* SZ_Clear */
        cmd_text.cursize = 0;
    } else temp = 0;
    Cbuf_AddText(text);
    if (templen) {
        Q_memcpy(SZ_GetSpace(&cmd_text, templen), temp, templen);
        Z_Free_w14(temp);
    }
}

/* 03BA80: Cbuf_InsertTextLines (the text on its own line in front of the buffered text) */
void Cbuf_InsertTextLines(const char *text)
{
    int templen, l = 0;
    byte *temp;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    templen = cmd_text.cursize;
    while (text[l]) l++;
    if (l + templen + 2 >= cmd_text.maxsize) {
        Con_Printf("Cbuf_InsertTextLines: overflow\n");
        return;
    }
    if (templen) {
        temp = Z_Malloc(templen);
        Q_memcpy(temp, cmd_text.data, templen);
        cmd_text.flags &= ~2;
        cmd_text.cursize = 0;
    } else temp = 0;
    Cbuf_AddText("\n");
    Cbuf_AddText(text);
    Cbuf_AddText("\n");
    if (templen) {
        Q_memcpy(SZ_GetSpace(&cmd_text, templen), temp, templen);
        Z_Free_w14(temp);
    }
}

/* 03BB50: Cbuf_Execute */
void Cbuf_Execute(void)
{
    char line[1024];
    int i, len, quotes;
    char *text;
    while (cmd_text.cursize) {
        text = (char *)cmd_text.data;
        quotes = 0;
        for (i = 0; i < cmd_text.cursize; i++) {
            if (text[i] == '"') quotes++;
            if (!(quotes & 1) && text[i] == ';') break;
            if (text[i] == '\n') break;
        }
        len = i < 0x400 ? i : 0x3FF;
        Q_memcpy_w14(line, text, len);
        line[len] = 0;
        if (i == cmd_text.cursize) cmd_text.cursize = 0;
        else {
            i++;
            cmd_text.cursize -= i;
            Q_memcpy_w14(text, text + i, cmd_text.cursize);
        }
        Cmd_ExecuteString(1, line);
        if (cmd_wait) {
            cmd_wait = 0;
            break;
        }
    }
}

/* 03C1E0: CopyString */
char *CopyString(const char *in)
{
    int l = 0;
    char *out, *d;
    while (in[l]) l++;
    out = Z_Malloc(l + 1);
    for (d = out; *in; ) *d++ = *in++;
    *d = 0;
    return out;
}

/* 03C620: Cmd_TokenizeString (eax = text) */
void Cmd_TokenizeString(char *text)
{
    unsigned int i;
    for (i = 0; i < cmd_argc; i++) Z_Free_w14(cmd_argv[i]);
    cmd_args = 0;
    cmd_argc = 0;
    for (;;) {
        int l;
        while (*text && *(signed char *)text <= ' ') {
            if (*text == '\n') return;
            text++;
        }
        if (*text == '\n' || !*text) return;
        if (cmd_argc == 1) cmd_args = text;
        text = eng_COM_Parse(text);
        if (!text) return;
        l = 0;
        while (com_token[l]) l++;
        if (l + 1 >= 0x204) return;
        if (cmd_argc < 80) {
            char *d = Z_Malloc(l + 1);
            const char *s = com_token;
            cmd_argv[cmd_argc] = d;
            while (*s) *d++ = *s++;
            *d = 0;
            cmd_argc++;
        }
    }
}

/* 03C8C0: Cmd_AddMallocCommand (edi = name; the game DLL's commands, freed by Cmd_RemoveMallocedCommands) */
void Cmd_AddMallocCommand(const char *name, void (*fn)(void), int flags)
{
    w8_cvar_t *v = Cvar_FindVar(name);
    const char *s = v ? v->string : cvar_null_string;
    cmd_function_t *cmd;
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
    cmd = malloc(sizeof(cmd_function_t));
    cmd->next = 0; cmd->name = 0; cmd->function = 0; cmd->flags = 0;
    cmd->name = name;
    cmd->function = fn;
    cmd->flags = flags;
    cmd->next = cmd_functions;
    cmd_functions = cmd;
}

/* 03C970: Cmd_AddGameCommand */
void Cmd_AddGameCommand(const char *name, void (*fn)(void))
{
    Cmd_AddMallocCommand(name, fn, 2);
}

/* 03C990: Cmd_RemoveMallocedCommands (ebx = flag; the kept commands end up in reverse order) */
void Cmd_RemoveMallocedCommands(int flag)
{
    cmd_function_t *c = cmd_functions, *next, *list = 0;
    while (c) {
        next = c->next;
        if (c->flags & flag) free(c);
        else {
            c->next = list;
            list = c;
        }
        c = next;
    }
    cmd_functions = list;
}

/* 03CA10: Cmd_ExecuteString (eax = src) */
void Cmd_ExecuteString(int src, char *text)
{
    cmd_function_t *cmd;
    cmdalias_t *a;
    cmd_source = src;
    Cmd_TokenizeString(text);
    g_pfnCmdArgcHook();
    if (!cmd_argc) return;
    for (cmd = cmd_functions; cmd; cmd = cmd->next) {
        if (!Q_strncasecmp(cmd->name, cmd_argv[0], 99999)) {
            cmd->function();
            if (cls_demorecording && (cmd->flags & 1) && !cls_spectator) CL_RecordHUDCommand(cmd->name);
            return;
        }
    }
    for (a = cmd_alias; a; a = a->next) {
        if (!Q_strncasecmp(cmd_argv[0], a->name, 99999)) {
            Cbuf_InsertText(a->value);
            return;
        }
    }
    if (!Cvar_Command() && (cls_state == 5 || cls_state == 3 || cls_state == 4))
        Cmd_ForwardToServerInternal(&cls_netchan_message);
}

/* 03CB30: Cmd_ForwardToServerInternal (ebx = pBuf) */
qboolean Cmd_ForwardToServerInternal(w8_sizebuf_t *pBuf)
{
    char tempData[4096];
    w8_sizebuf_t tempBuf;
    unsigned int i;
    tempBuf.buffername = "Cmd_ForwardToServerInternal::tempBuf";
    tempBuf.flags = 1;   /* FSB_ALLOWOVERFLOW */
    tempBuf.data = (byte *)tempData;
    tempBuf.maxsize = 0x1000;
    tempBuf.cursize = 0;
    if (cls_state != 3 && cls_state != 4 && cls_state != 5) {
        if (Q_strncasecmp("setinfo", Cmd_Argv(0), 99999)) Con_Printf("Can't \"%s\", not connected\n", Cmd_Argv(0));
        return 0;
    }
    if (cls_demoplayback || g_bIsDedicatedServer) return 0;
    *(byte *)SZ_GetSpace(&tempBuf, 1) = 3;   /* clc_stringcmd */
    i = 0;
    g_pfnCmdArgvHook(&i);
    if (Q_strncasecmp("cmd", i < cmd_argc ? cmd_argv[i] : cmd_null_string, 99999)) {
        SZ_Print(&tempBuf, Cmd_Argv(0));
        SZ_Print(&tempBuf, " ");
    }
    g_pfnCmdArgcHook();
    SZ_Print(&tempBuf, cmd_argc > 1 ? cmd_args : "\n");
    if (tempBuf.flags & 2) return 0;   /* FSB_OVERFLOWED */
    if (pBuf->cursize + tempBuf.cursize > pBuf->maxsize) return 0;
    Q_memcpy(SZ_GetSpace(pBuf, tempBuf.cursize), tempBuf.data, tempBuf.cursize);
    return 1;
}

/* 03CCC0: Cmd_ForwardToServer */
void Cmd_ForwardToServer(void)
{
    Cmd_ForwardToServerInternal(&cls_netchan_message);
}

/* 03C170: Cmd_Echo_f */
void Cmd_Echo_f(void)
{
    int i = 1;
    g_pfnCmdArgcHook();
    if ((int)cmd_argc > 1) {
        do {
            unsigned int k = i;
            g_pfnCmdArgvHook(&k);
            Con_Printf("%s ", k < cmd_argc ? cmd_argv[k] : cmd_null_string);
            i++;
            g_pfnCmdArgcHook();
        } while (i < (int)cmd_argc);
    }
    Con_Printf("\n");
}
