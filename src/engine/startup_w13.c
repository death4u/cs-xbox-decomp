/* startup_w13.c - the start-up path after w8: CS_main's remaining callees (agent w13) */
#include "startup_w13.h"

/* 0BA550: Lang_Init (the language id -> name table; ids are XGetLanguage's) */
void Lang_Init(void)
{
    int id;
    Lang_Clear();
    id = 1; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 2; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 3; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 4; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "French", 6);
    id = 5; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "Spanish", 7);
    id = 6; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "Italian", 7);
    id = 7; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "Korean", 6);
    id = 8; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
    id = 9; MStr_AssignPtr(MapIS_Index(&id, &g_LangNames), "English", 7);
}

/* 0BABF0: Lang_SetGame (edx = game): remember the game directory and load "D:\<game><suffix>" (the "T:\" string is
 * built but unused) */
int Lang_SetGame(const char *game)
{
    msvc_string t, d, p, arg;
    unsigned n = 0;
    while (game[n]) n++;
    MStr_AssignPtr(&g_LangGame, game, n);
    MSTR_INIT(&t); MStr_AssignPtr(&t, "T:\\", 3);
    MSTR_INIT(&d); MStr_AssignPtr(&d, "D:\\", 3);
    MStr_Concat(&arg, MStr_Concat(&p, &d, &g_LangGame), &g_LangFileSuffix);
    n = Lang_LoadFile(arg);
    if (p.res >= 16 && p.bx.ptr) free(p.bx.ptr);
    if (d.res >= 16 && d.bx.ptr) free(d.bx.ptr);
    if (t.res >= 16 && t.bx.ptr) free(t.bx.ptr);
    return n;
}
