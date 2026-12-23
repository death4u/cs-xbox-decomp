/* cmd_w26.c - cmd.c leftovers (agent w26): stuffcmds, exec, alias, cmdlist */
#include "w26.h"

/* 03BCD0: Cmd_StuffCmds_f (the +commands of the command line into the command buffer) */
void Cmd_StuffCmds_f(void)
{
    int i, j, s;
    char *text, *build, c;
    if (Cmd_Argc() != 1) {
        Con_Printf("stuffcmds : execute command line parameters\n");
        return;
    }
    s = 0;
    for (i = 1; i < com_argc; i++) {
        if (com_argv[i])
            s += strlen(com_argv[i]) + 1;
    }
    if (!s)
        return;
    text = Z_Malloc_w26(s + 1);
    text[0] = 0;
    for (i = 1; i < com_argc; i++) {
        if (!com_argv[i])
            continue;
        strncat(text, com_argv[i], s - strlen(text) - 1);
        if (i != com_argc - 1)
            Q_strcat(text, " ");   /* strcat, inlined */
    }
    build = Z_Malloc_w26(s + 1);
    build[0] = 0;
    for (i = 0; i < s - 1; i++) {
        if (text[i] == '+') {
            i++;
            for (j = i; text[j] != '+' && text[j] != '-' && text[j]; j++)
                ;
            c = text[j];
            text[j] = 0;
            strncat(build, text + i, s - strlen(build) - 2);
            Q_strcat(build, "\n");
            text[j] = c;
            i = j - 1;
        }
    }
    if (build[0])
        Cbuf_InsertText(build);
    Z_Free_w26(text);
    Z_Free_w26(build);
}

/* 03BF60: Cmd_Exec_f (exec <file.cfg|file.rc>) */
void Cmd_Exec_f(void)
{
    const char *pszFileName;
    char *f, *pszDataPtr;
    int nLen;
    if (Cmd_Argc() != 2) {
        Con_Printf("exec <filename> : execute a script file\n");
        return;
    }
    pszFileName = Cmd_Argv(1);
    if (!pszFileName)
        return;
    if (strstr(pszFileName, "\\") || strstr(pszFileName, ":") || strstr(pszFileName, "..")) {
        Con_Printf("exec %s: invalid path.\n", pszFileName);
        return;
    }
    if (strchr(pszFileName, '.') != strrchr(pszFileName, '.')) {
        Con_Printf("exec %s: invalid filename.\n", pszFileName);
        return;
    }
    if (Q_strcmp(COM_FileExtension(pszFileName), "cfg") && Q_strcmp(COM_FileExtension(pszFileName), "rc")) {
        Con_Printf("exec %s: not a .cfg or .rc file\n", pszFileName);
        return;
    }
    f = (char *)COM_LoadFileForMe(pszFileName, &nLen);
    if (!f) {
        if (!strstr(pszFileName, "autoexec.cfg") && !strstr(pszFileName, "hw/opengl.cfg") && !strstr(pszFileName, "joystick.cfg")
            && !strstr(pszFileName, "game.cfg"))
            Con_Printf("couldn't exec %s\n", pszFileName);
        return;
    }
    if (cmd_text.cursize + nLen + 2 < cmd_text.maxsize) {
        Cbuf_InsertTextLines(f);
    } else {
        pszDataPtr = f;
        for (;;) {
            Cbuf_Execute();
            pszDataPtr = COM_ParseLine(pszDataPtr);
            if (!com_token[0] || (int)strlen(com_token) < 1)
                break;
            Cbuf_InsertTextLines(com_token);
        }
    }
    free(f);
}

/* 03C260: Cmd_Alias_f (alias [name [command ...]]) */
void Cmd_Alias_f(void)
{
    cmdalias_t *a;
    char cmd[1024];
    const char *s;
    char *d;
    int i, c, count;
    if (Cmd_Argc() == 1) {
        Con_Printf("Current alias commands:\n");
        for (a = cmd_alias; a; a = a->next)
            Con_Printf("%s : %s\n", a->name, a->value);
        return;
    }
    s = Cmd_Argv(1);
    if (strlen(s) >= 32) {
        Con_Printf("Alias name is too long\n");
        return;
    }
    cmd[0] = 0;
    c = Cmd_Argc();
    for (i = 2; i < c; i++) {
        strncat(cmd, Cmd_Argv(i), sizeof cmd - 2 - strlen(cmd));
        if (i != c)
            strncat(cmd, " ", sizeof cmd - 2 - strlen(cmd));
    }
    Q_strcat(cmd, "\n");   /* strcat, inlined */
    for (a = cmd_alias; a; a = a->next) {
        if (!Q_strcmp_w26(s, a->name)) {
            if (!Q_strcmp_w26(a->value, cmd))
                return;
            Z_Free_w26(a->value);
            break;
        }
    }
    if (!a) {
        a = Z_Malloc_w26(sizeof(cmdalias_t));
        a->next = cmd_alias;
        cmd_alias = a;
    }
    d = a->name;   /* Q_strncpy(a->name, s, 31), inlined */
    count = 31;
    while (*s && count--)
        *d++ = *s++;
    if (count > 0)
        *d = 0;
    a->name[31] = 0;
    a->value = CopyString(cmd);
}

/* 03CCD0: Cmd_CmdList_f (cmdlist [log] [partial]) */
void Cmd_CmdList_f(void)
{
    cmd_function_t *cmd;
    int iCmds = 0, iArgs, ipLen = 0;
    const char *partial = 0;
    char szTemp[256];
    w20_FileHandle_t f = 0;
    qboolean bLogging = 0;
    iArgs = Cmd_Argc();
    if (iArgs > 1) {
        if (!Q_strncasecmp("?", Cmd_Argv(1), 99999)) {
            Con_Printf("CmdList           : List all commands\nCmdList [Partial] : List commands starting with 'Partial'\n"
                       "CmdList log [Partial] : Logs commands to file \"cmdlist.txt\" in the gamedir.\n");
            return;
        }
        if (!Q_strncasecmp("log", Cmd_Argv(1), 99999)) {
            Q_snprintf(szTemp, sizeof szTemp, "cmdlist.txt");
            f = FS26(Open, szTemp, "wt", 0);
            if (!f) {
                Con_Printf("Couldn't open [%s] for writing!\n", szTemp);
                return;
            }
            bLogging = 1;
            if (iArgs == 3) {
                partial = Cmd_Argv(2);
                ipLen = Q_strlen(partial);
            }
        } else {
            partial = Cmd_Argv(1);
            ipLen = strlen(partial);
        }
    }
    Con_Printf("Command List\n--------------\n");
    for (cmd = cmd_functions; cmd; cmd = cmd->next) {
        if (partial && Q_strncasecmp(partial, cmd->name, ipLen))
            continue;
        Con_Printf("%-16.16s\n", cmd->name);
        if (bLogging)
            FS_FPrintf(f, "%-16.16s\n", cmd->name);
        iCmds++;
    }
    if (iArgs == 2 && partial && *partial)
        Con_Printf("--------------\n%3i Commands for [%s]\nCmdList ? for syntax\n", iCmds, partial);
    else
        Con_Printf("--------------\n%3i Total Commands\nCmdList ? for syntax\n", iCmds);
    if (bLogging)
        FS26(Close, f);
}
