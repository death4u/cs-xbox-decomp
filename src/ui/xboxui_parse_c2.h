#ifndef XBOXUI_PARSE_C2_H
#define XBOXUI_PARSE_C2_H
/* xboxui_parse_c2.h - the reader of the menu files */
#include "xboxui_c2.h"
GLOBAL(const char *, g_pszUIParse);             /* 5523C8 */
GLOBAL(int, g_iUIParseLine);                    /* 5523CC */
GLOBAL(byte, g_bUINextCellGlow);                /* 5523FA: CellGlow applies to the next cell */
GLOBAL(const char *const, g_UIAttributeNames[]);        /* 37AAA0 */
GLOBAL(const char *const, g_UIDoubleAttributeNames[]);  /* 37AB90 */
GLOBAL(float, g_UIWhite[4]);                    /* 3853D0 */
GLOBAL(float, g_UITransparent[4]);              /* 552DC0 */
GLOBAL(char *, g_pszUIValues);                  /* 5523FC: the last result of UITable_CollectValues */
int isspace(int c);
int sscanf(const char *, const char *, ...);
char *UI_CopyString(const char *text);             /* on the heap; NULL for an empty text */
void UI_ParseError(const char *format, ...);    /* 0C9EE0 (does not return) */
void UI_SkipSpace(void);
void UI_ParseName(char *name);
void UI_ParseQuotedString(char *text);
char *UI_LoadFile(const char *file);
void UI_StripComments(char *text);
int UI_LoadTexture(const char *name);
const wchar16 *UI_LocalizeText(const char *text);
const wchar16 *UI_LocalizeWide(WString text);  /* frees the text */
CString *WString_ToString(CString *result, const WString *text);
CString *MStr_AssignSub(CString *self, const CString *from, unsigned position, unsigned count);
CString *MStr_AppendSub(CString *self, const CString *from, unsigned position, unsigned count);
CString *MStr_AppendPtr(CString *self, const char *text, unsigned length);
void PtrVector_InsertN(void *self, void *pos, int count, const void *value);
WString *UI_LocalizeString(WString *result, const CString *text);
CString *StdString_Assign(CString *self, const char *text, unsigned length);
/* xboxui_data_c2.c: constructors and small functions of the data */
UIImage *UIImage_Construct(UIImage *self, const char *text);
void UIImage_Copy(UIImage *self, const UIImage *from);
UIImageBox *UIImageBox_Construct(UIImageBox *self, const char *text);
UIImageBox *UIImageBox_ConstructDefault(UIImageBox *self);
UIText *UIText_Construct(UIText *self, const char *layout, const char *text);
void UIText_Destroy(UIText *self);
float *UIPoint_Parse(float *point, const char *text);
float *UIPoint_Add(float *sum, const float *a, const float *b);
float *UIColor_Parse(float *color, const char *text);
UIPiece *UIPiece_Construct(UIPiece *self);
UIDialog *UIDialog_Construct(UIDialog *self);
UICell *UICell_Construct(UICell *self);
void UICell_Destroy(UICell *self);
UICell *UICell_ConstructLabel(UICell *self, const WString *label, UIColor foreground, UIColor background, byte localize);
UICell *UICell_CopyConstruct(UICell *self, const UICell *from);
void UICell_AddChoice(UICell *self, const WString *label, const CString *value, byte isDefault, byte localize);
UIRow *UIRow_Construct(UIRow *self);
void UIRow_Destroy(UIRow *self);
void UIRow_AppendCell(UIRow *self, const UICell *cell);
UICell *UIRow_AddLabel(UIRow *self, const float *foreground, const WString *label, const float *background);
UITable *UITable_Construct(UITable *self, const UIRect *frame, const CString *name);
void UITable_AddColumnWidth(UITable *self, float width);
void UITable_AddColumnMargin(UITable *self, float margin);
void UITable_AddColumnJustify(UITable *self, int justify);
void UITable_UpdateInner(UITable *self);
void UITable_ResetChoices(UITable *self);
UICellVector *UICellVector_Assign(UICellVector *self, const UICellVector *from);
void UICellVector_Destroy(UICellVector *self);
void UIRowVector_PushBack(UIRowVector *self, const UIRow *row);
UICell *UIRow_AddText(UIRow *self, const float *foreground, const WString *text, const float *background);
void UIRow_SetForeground(UIRow *self, const float *color);
void UIRow_SetBackground(UIRow *self, const float *color);
void UITable_Clear(UITable *self);
void UITable_GetVisibleRows(UITable *self, int fontHeight, float scale, int *last, int *count);
void UITable_NextChoice(UITable *self, int row);
void UITable_PreviousChoice(UITable *self, int row);
void UITable_RunCommands(UITable *self);
char *UITable_CollectValues(UITable *self, int column, byte all);
void UIPiece_Delete(UIPiece *self);
void UIDialog_Delete(UIDialog *self);
/* the parts of a screen */
void UIDialog_AddBackgroundImage(UIDialog *self, const char *text);
void UIDialog_AddBackgroundText(UIDialog *self, const char *layout, const char *text);
void UIDialog_AddEditBox(UIDialog *self, const char *layout, const char *text);
void UIDialog_AddSelectBox(UIDialog *self, int index, const char *text);
void UIDialog_AddKeyboard(UIDialog *self, const char *text);
void UIDialog_AddStatusBox(UIDialog *self, const char *text);
void UIDialog_ParseProfileList(UIDialog *self);
void UIDialog_ParseRowTable(UIDialog *self, UIRow *row);
void UI_LoadScreens(const char *file);
void UI_ParseScreens(const char *text);
/* xboxui_stl_c2.c */
void WString_Free(WString *self);               /* leaves an empty string */
void WStringVector_PushBack(WStringVector *self, const WString *value);
void CStringVector_PushBack(CStringVector *self, const CString *value);
void UICellVector_PushBack(UICellVector *self, const UICell *value);
void UIRowVector_Destroy(UIRowVector *self);
#endif
