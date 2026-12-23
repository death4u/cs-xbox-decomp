#ifndef UI_C2_H
#define UI_C2_H
/* ui_c2.h - the Xbox menus ("superlauncher" in front of the game, "in game" over it): dialogs are found by name */
#include "xboxui_c2.h"
UIDialog *UI_FindDialog(const char *name);
const wchar16 *UI_Localize(const char *text);           /* a translated text, or the text itself widened; in a static buffer */
WString *WString_Assign(WString *self, const wchar16 *text, unsigned length);
WString *WString_AssignSub(WString *self, const WString *from, unsigned position, unsigned count);
unsigned wcslen(const wchar16 *text);
void ClientUI_Command(const char *command);
static inline void WString_Set(WString *self, const wchar16 *text) { WString_Assign(self, text, wcslen(text)); }
static inline WString *WString_Copy(WString *self, const WString *from) { return WString_AssignSub(self, from, 0, ~0u); }
#endif
