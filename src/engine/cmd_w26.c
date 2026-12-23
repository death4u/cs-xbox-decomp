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
