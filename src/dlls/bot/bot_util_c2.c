/* bot_util_c2.c - utilities shared by the bots (decompiled from default.xbe; ReGameDLL bot_util.cpp) */
#include "bot_c2.h"

GLOBAL(char, s_echoBuffer[1024]);                 /* 5BE1A0 */

/* 160EF0: CONSOLE_ECHO */
void CONSOLE_ECHO(const char *format, ...)
{
    __builtin_va_list args;
    __builtin_va_start(args, format);
    vsprintf(s_echoBuffer, format, args);
    __builtin_va_end(args);
    g_engfuncs.pfnServerPrint(s_echoBuffer);
}
