#ifndef LIVE_ROWS_C2_H
#define LIVE_ROWS_C2_H
/* live_rows_c2.h - the rows of the lists of Xbox Live (sessions, leaderboards) */
#include "live_browser_c2.h"
static inline UIRow *UIRow_New(void)
{
    UIRow *row = malloc(sizeof *row);
    if (row) UIRow_Construct(row);
    return row;
}
static inline void LiveBrowse_AddLabel(UIRow *row, const wchar16 *text)
{
    WString s;
    WString_ConstructText(&s, text);
    UIRow_AddLabel(row, g_LiveBrowseText, &s, g_LiveBrowseBack);
    WString_Destroy(&s);
}
/* the next cell; the text goes into the same string object as that of the cell before */
static inline void LiveBrowse_AddAscii(UIRow *row, WString *cell, const char *text)
{
    CString s;
    WString wide;
    CString_Init(&s);
    StdString_Assign(&s, text, strlen_(text));
    UI_LocalizeString(&wide, &s);
    WString_Copy(cell, &wide);
    WString_Destroy(&wide);
    CString_Free(&s);
    UIRow_AddLabel(row, g_LiveBrowseText, cell, g_LiveBrowseBack);
}
#endif
