/* xboxui_soundtracks_c2.c - the soundtrack choices of the launcher's sound options (the sound manager's code at 104B60,
 * linked with XACT on the Xbox; it works on the menu tables like the rest of the menus) */
#include "xboxui_frame_c2.h"
#include "xboxui_draw_c2.h"
typedef struct { wchar16 name[32]; int songCount, builtIn, index; } Soundtrack;     /* 0x4C bytes */
typedef struct { int allocator; Soundtrack *begin, *end, *capacity; } SoundtrackList;
GLOBAL(float, g_UIWhite3A0660[4]);              /* 3A0660 */
GLOBAL(float, g_UIClear552EB8[4]);              /* 552EB8 */
UIDialog *UI_FindDialog(const char *name);
void UICellVector_Destroy(UICellVector *self);
WString *WString_Assign(WString *self, const wchar16 *text, unsigned length);
WString *WString_AppendSub(WString *self, const WString *from, unsigned position, unsigned count);
WString *WStr_Erase(WString *self, int position, int count);
WString *WString_Concat(WString *result, const WString *first, const WString *second);
CString *MStr_AssignPtr(CString *self, const char *text, unsigned length);
int Font_GetTextExtent(UIFont *font, const wchar16 *text, float *width, float *height, int firstLineOnly);

enum { SOUNDTRACK_ROW_MENU = 5, SOUNDTRACK_ROW_GAME = 6, SOUNDTRACK_NAME_WIDTH = 130 };

static void WString_SetText(WString *s, const wchar16 *text)
{
    WString_Init(s);
    WString_Assign(s, text, wcslen(text));
}

/* the row starts again with only its title */
static void UIRow_SetTitle(UIRow *row, const wchar16 *title)
{
    WString label;
    if (row->command) {
        free(row->command);
        row->command = NULL;
    }
    row->flags = 0;
    UICellVector_Destroy(&row->cells);
    WString_SetText(&label, title);
    UIRow_AddLabel(row, g_UIWhite3A0660, &label, g_UIClear552EB8);
    WString_Free(&label);
}

static void UICell_PushChoice(UICell *cell, const WString *label, const char *value)
{
    CString text;
    CString_Init(&text);
    MStr_AssignPtr(&text, value, strlen_(value));
    WStringVector_PushBack(&cell->labels, label);
    CStringVector_PushBack(&cell->values, &text);
    CString_Free(&text);
}

static int UICell_ValueCount(const UICell *cell) { return cell->values.begin ? cell->values.end - cell->values.begin : 0; }

/* 104B60: SoundSystem_ShowSoundtracks - "None" and the soundtracks after the built-in one (the launcher's own music) as the
 * choices of the menu and game soundtrack rows; a name wider than 130 pixels loses letters and ends in "..."; the choices
 * made before stay if they still exist */
void SoundSystem_ShowSoundtracks(byte *self)
{
    const SoundtrackList *soundtracks = (const SoundtrackList *)(self + 0x84);
    UITable *table;
    UIRow *menuRow, *gameRow;
    int menuChoice, gameChoice;
    unsigned i;
    UICell cell;
    WString label, none;
    if (!g_bLauncherUI) return;
    table = UI_FindDialog("SuperLauncher_Sound")->table;
    menuRow = &table->rows.begin[SOUNDTRACK_ROW_MENU];
    gameRow = &table->rows.begin[SOUNDTRACK_ROW_GAME];
    menuChoice = menuRow->cells.begin[1].choice;
    gameChoice = gameRow->cells.begin[1].choice;
    UIRow_SetTitle(menuRow, u"Single-Player Soundtrack");
    UIRow_SetTitle(gameRow, u"Multiplayer Soundtrack");
    UICell_Construct(&cell);
    WString_SetText(&none, u"None");
    WString_SetText(&label, UI_LocalizeWide(none));
    UICell_PushChoice(&cell, &label, "-1");
    WString_Free(&label);
    for (i = 1; soundtracks->begin && i < (unsigned)(soundtracks->end - soundtracks->begin); i++) {
        char number[140];
        WString dots;
        sprintf(number, "%d", i);
        WString_SetText(&label, soundtracks->begin[i].name);
        WString_SetText(&dots, u"");
        while (label.size) {
            WString both;
            float width = 0, height = 0;
            WString_Concat(&both, &label, &dots);
            g_pUIFont->scaleX = g_pUIFont->scaleY = g_flUITextScale * (xreal)table->textScale;
            Font_GetTextExtent(g_pUIFont, WString_Text(&both), &width, &height, TRUE);
            g_pUIFont->scaleX = g_pUIFont->scaleY = 1;
            WString_Free(&both);
            if (width <= (float)SOUNDTRACK_NAME_WIDTH) break;
            WString_Set(&dots, u"...");
            WStr_Erase(&label, label.size - 1, -1);
        }
        WString_AppendSub(&label, &dots, 0, ~0u);
        UICell_PushChoice(&cell, &label, number);
        WString_Free(&dots);
        WString_Free(&label);
    }
    cell.column = 1;
    UIRow_AppendCell(menuRow, &cell);
    UIRow_AppendCell(gameRow, &cell);
    if (menuChoice < UICell_ValueCount(&menuRow->cells.begin[1])) menuRow->cells.begin[1].choice = menuChoice;
    if (gameChoice < UICell_ValueCount(&gameRow->cells.begin[1])) gameRow->cells.begin[1].choice = gameChoice;
    UICell_Destroy(&cell);
}
