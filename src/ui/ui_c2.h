#ifndef UI_C2_H
#define UI_C2_H
/* ui_c2.h - the Xbox menus ("superlauncher" in front of the game, "in game" over it): dialogs are found by name */
#include "cbase_c2.h"
typedef unsigned short wchar16;
/* std::wstring of Visual C++ 7.1 */
typedef struct { int allocator; union { wchar16 buffer[8]; wchar16 *pointer; }; unsigned size, reserve; } WString;
typedef struct { char m_x0[0x20]; WString text; } UIText;
typedef struct { int m_x0; WString text; } UIString;
typedef struct { int m_x0[3]; WString *text; } UIItemLabel;
enum { UIITEM_DISABLED = 1, UIITEM_HIDDEN = 2 };
typedef struct { int m_x0; int flags; int m_x8; UIItemLabel *label; int m_x10[4]; } UIListItem;
typedef struct { char m_x0[0x60]; UIListItem *items; char m_x64[0x9C - 0x64]; int selection; } UIList;
typedef struct UIDialog_s {
    const char *name;
    char m_x4[0x10C - 4];
    UIText *title, *message;
    char m_x114[0x378 - 0x114];
    struct UIDialog_s *next;
    int m_x37C;
    UIList *list;
} UIDialog;
_Static_assert(__builtin_offsetof(UIDialog, list) == 0x380 && sizeof(WString) == 28 && sizeof(UIListItem) == 32, "menu structures");
UIDialog *UI_FindDialog(const char *name);
const wchar16 *UI_Localize(const char *text);           /* a translated text, or the text itself widened; in a static buffer */
WString *WString_Assign(WString *self, const wchar16 *text, unsigned length);
WString *WString_AssignSub(WString *self, const WString *from, unsigned position, unsigned count);
unsigned wcslen(const wchar16 *text);
void ClientUI_Command(const char *command);
static inline void WString_Set(WString *self, const wchar16 *text) { WString_Assign(self, text, wcslen(text)); }
static inline WString *WString_Copy(WString *self, const WString *from) { return WString_AssignSub(self, from, 0, ~0u); }
#endif
