/* console_w47.c - agent w47: console.c of the Xbox engine (040620-040ED0).  The Xbox console is a 10-line overlay
 * (key_menuactive) over 201 lines of history; there is no notify area or chat input (messagemode is Con_DPrintf). */
#include "w47.h"
#include "plat_svt.h"

/* 040620: Con_IsVisible (cl_enginefuncs_t pfnConsoleVisible...: the console is up) */
int Con_IsVisible(void)
{
    return key_menuactive;
}

/* 040630: Con_ToggleConsole_f */
void Con_ToggleConsole_f(void)
{
    key_menuactive = !key_menuactive;
}

/* 040720: Con_DebugLog - appends the formatted text to file */
void Con_DebugLog(const char *file, const char *fmt, ...)
{
    __builtin_va_list argptr;
    int fd, len;
    __builtin_va_start(argptr, fmt);
    vsnprintf(con_debuglog_buf, sizeof(con_debuglog_buf), fmt, argptr);
    __builtin_va_end(argptr);
    fd = _open(file, W47_O_WRONLY | W47_O_APPEND | W47_O_CREAT, 0666);
    for (len = 0; con_debuglog_buf[len]; len++)
        ;
    _write(fd, con_debuglog_buf, len);
    _close(fd);
}

#ifdef DECOMP_TEST
/* the test image keeps the plain name Con_Printf on the original 040790: the tests of many modules stub it there */
#undef Con_Printf
#define Con_Printf w47_Con_Printf
#endif
/* 040790: Con_Printf */
void Con_Printf(const char *fmt, ...)
{
    __builtin_va_list argptr;
    char msg[4096];
    int len, olen;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    __builtin_va_start(argptr, fmt);
    vsnprintf(msg, sizeof(msg), fmt, argptr);
    __builtin_va_end(argptr);
    Con_SafePrintf("%s", msg);
    if (sv_redirected) {
        for (len = 0; msg[len]; len++)
            ;
        for (olen = 0; outputbuf[olen]; olen++)
            ;
        if ((unsigned)(olen + len) > sizeof(outputbuf) - 1)
            SV_FlushRedirect();
        strncat(outputbuf, msg, sizeof(outputbuf) - 1);
        return;
    }
    if (con_debuglog)
        Con_DebugLog("qconsole.log", "%s", msg);
    if (cl_inited && con_initialized && cls_state)
        Con_AddLine(msg);
}
#ifdef DECOMP_TEST
#undef Con_Printf
#endif

/* 0408A0: Con_SafePrintfEngine (GoldSrc's Con_SafePrintf: prints with screen updates off; the name Con_SafePrintf
 * is taken by 0AC190 in this decompilation) */
void Con_SafePrintfEngine(const char *fmt, ...)
{
    __builtin_va_list argptr;
    char msg[1024];
    int temp;
    __builtin_va_start(argptr, fmt);
    vsnprintf(msg, sizeof(msg), fmt, argptr);
    __builtin_va_end(argptr);
    temp = host_6CE278;
    host_6CE278 = 1;
    con_safeprinting = 1;
    Con_Printf("%s", msg);
    host_6CE278 = temp;
    con_safeprinting = 0;
}

/* 040920: Con_ConsoleUp_f - scrolls the console back one line */
void Con_ConsoleUp_f(void)
{
    if (!key_menuactive)
        return;
    con_x--;
    if (con_x - 10 < 0 && !con_wrapped) {
        con_x++;
        return;
    }
    if (con_x < 0)
        con_x = W47_CON_LINE(200)[0] ? 200 : 0;
}

/* 040970: Con_ConsoleDown_f - scrolls the console forward one line */
void Con_ConsoleDown_f(void)
{
    if (!key_menuactive)
        return;
    if (con_x > con_current) {
        if (++con_x > 200)
            con_x = 0;
    } else {
        if (++con_x > con_current)
            con_x = con_current;
    }
}

/* 0409C0: Con_AddLine (ecx = text): the next history line (78 chars); the view follows when it was at the end */
void Con_AddLine(const char *text)
{
    int atend = con_x == con_current;
    char *d = W47_CON_LINE(con_current);
    int n = 78;
    if (*text) {
        do {
            if (n-- == 0)
                break;
            *d++ = *text++;
        } while (*text);
        if (n > 0)
            *d = 0;
    } else
        *d = 0;
    if (++con_current > 200) {
        con_current = 0;
        con_wrapped = 1;
    }
    if (atend)
        con_x = con_current;
}

/* 040A40: Con_ConsoleExecute_f - runs the input line */
void Con_ConsoleExecute_f(void)
{
    if (!key_menuactive)
        return;
    if (con_inputlen < 99) {
        con_input[con_inputlen] = '\n';
        con_inputlen++;
        con_input[con_inputlen] = 0;
    }
    Cbuf_AddText(con_input);
    con_inputlen = 0;
    con_input[0] = 0;
}

/* 040A90: Con_HandleButtons (Xbox cl_enginefuncs_t extension): A executes the input line, B closes the console */
void Con_HandleButtons(int buttons)
{
    if (!key_menuactive)
        return;
    if (buttons & 1) {
        Con_ConsoleExecute_f();
        return;
    }
    if (buttons & 0x10)
        key_menuactive = 0;
}

/* 040AC0: Con_HandleJoystick (Xbox cl_enginefuncs_t extension): the stick scrolls the console */
void Con_HandleJoystick(float x, float y)
{
    if (!key_menuactive)
        return;
    if (x <= -0.5f || y >= 0.5f)
        Con_ConsoleUp_f();
    else if (x >= 0.5f || y <= -0.5f)
        Con_ConsoleDown_f();
}

/* 040B20: Con_DrawConsole - the 10 lines ending at con_x, then the input line after ">>>" */
void Con_DrawConsole(void)
{
    static const w47_wchar16 prompt[] = { '>', '>', '>', 0 };   /* 32DE58 */
    int n, line, y, i;
    n = (con_wrapped || con_current >= 10) ? 10 : con_current;
    line = con_x - n;
    y = 30;
    if (!key_menuactive)
        return;
    if (line < 0)
        line = con_wrapped ? line + 200 : 0;
    for (i = n; i > 0; i--) {
        XFont_DrawText(UI_Localize(W47_CON_LINE(line)), 8, 30.0f, (float)y, 255, 200, 100, 255, 640, 2);
        y += 18;
        if (++line > 200)
            line = 0;
    }
    XFont_DrawText(prompt, 8, 30.0f, 240.0f, 255, 255, 255, 255, 640, 2);
    XFont_DrawText(UI_Localize(con_input), 8, 80.0f, 240.0f, 255, 255, 255, 255, 640, 2);
}

/* 040C50: Con_NPrintf - notify line idx (0..31) for 4 seconds */
void Con_NPrintf(int idx, const char *fmt, ...)
{
    __builtin_va_list argptr;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    g_pfnConNPrintfHook(&idx, &fmt);
    if (idx < 0 || idx >= 32)
        return;
    __builtin_va_start(argptr, fmt);
    vsnprintf(con_notify[idx].text, sizeof(con_notify[idx].text), fmt, argptr);
    __builtin_va_end(argptr);
    con_notify[idx].expire = realtime + 4.0;
    con_notify[idx].color[0] = con_nprint_color[0];
    con_notify[idx].color[1] = con_nprint_color[1];
    con_notify[idx].color[2] = con_nprint_color[2];
}

/* 040CE0: Con_NXPrintf - notify line info->index with its time to live and colour */
void Con_NXPrintf(w47_con_nprint_t *info, const char *fmt, ...)
{
    __builtin_va_list argptr;
    PLAT_SVT_SERVER_GATE();          /* server thread: after the screen (docs/server_thread.md) */
    g_pfnConNXPrintfHook(&info, &fmt);
    if (!info || info->index < 0 || info->index >= 32)
        return;
    __builtin_va_start(argptr, fmt);
    vsnprintf(con_notify[info->index].text, sizeof(con_notify[0].text), fmt, argptr);
    __builtin_va_end(argptr);
    con_notify[info->index].expire = info->time_to_live + realtime;
    con_notify[info->index].color[0] = info->color[0];
    con_notify[info->index].color[1] = info->color[1];
    con_notify[info->index].color[2] = info->color[2];
}

/* 040D80: Con_Dump_f - writes the history to the first free condumpNNN.txt (sic: line con_current, con_current + 1
 * times) */
void Con_Dump_f(void)
{
    char name[260];
    w20_FileHandle_t f;
    char *p;
    int i;
    for (i = 0; i < 1000; i++) {
        Q_snprintf(name, sizeof(name), "condump%03d.txt", i);
        for (p = name; *p; p++)
            if (*p == '/')
                *p = '\\';
        f = FS34_Open(name, "r");
        if (!f)
            break;
        FS34_Close(f);
    }
    if (i == 1000) {
        Con_Printf("Can't condump! Too many existing condump output files in the gamedir!\n");
        return;
    }
    f = FS34_Open(name, "wb");
    if (!f) {
        Con_Printf("Unable to condump to %s\n", name);
        return;
    }
    for (i = 0; i <= con_current; i++) {
        FS34_Write(W47_CON_LINE(con_current), 78, f);
        FS34_Write("\r\n", 2, f);
    }
    FS34_Close(f);
    Con_Printf("console dumped to %s\n", name);
}
