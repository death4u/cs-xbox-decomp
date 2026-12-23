/* xboxui_keyboard_c2.c - typing names with the controller: the edit box and the keyboard on the screen */
#include "xboxui_parse_c2.h"
#include "xboxui_draw_c2.h"
#include "ui_c2.h"
WString *WString_ConstructText(WString *self, const wchar16 *text);
WString *WString_Substring(const WString *self, WString *result, unsigned position, unsigned count);
wchar16 **WString_InsertAt(WString *self, wchar16 **result, wchar16 *where, wchar16 character);
wchar16 **WString_EraseAt(WString *self, wchar16 **result, wchar16 *where);
void WString_ConstructRange(WString *self, const wchar16 *first, const wchar16 *last, int unused);
int WStr_Compare(const WString *self, unsigned position, unsigned count, const wchar16 *text, unsigned length);
int Profile_ListNames(wchar16 (*names)[16], int max);
int _wtoi(const wchar16 *text);
int swprintf(wchar16 *, const wchar16 *, ...);
int atexit(void (*function)(void));
GLOBAL(wchar16, g_wszProfileName[]);            /* 552398 */
GLOBAL(WString, g_UINewPlayerName);             /* 5CFDC8: "NewPlayer" (static in UIDialog_ResetEditBox) */
GLOBAL(byte, g_bUINewPlayerNameInit);           /* 5CFDE4 */
void UINewPlayerName_Destroy(void);
void UIProfileList_MoveUp(UIProfileList *self);
void UIProfileList_MoveDown(UIProfileList *self);
GLOBAL(int, g_iUIPassCodeLength);                /* 5523EC: digits entered */
char *strchr(const char *, int);

static const float s_white[4] = { 1, 1, 1, 1 };
static inline wchar16 *WString_Buffer(WString *s) { return s->reserve < 8 ? s->buffer : s->pointer; }

/* "red green blue alpha (box) red green blue alpha (text) left top width height scale" */
static inline void UIBoxStyle_Parse(UIBoxStyle *self, const char *layout)
{
    int box[4] = { 255, 255, 255, 255 }, text[4] = { 255, 255, 255, 255 }, i;
    float width = 640, height = 480;
    sscanf(layout, "%d %d %d %d %d %d %d %d %f %f %f %f %f", &box[0], &box[1], &box[2], &box[3], &text[0], &text[1], &text[2], &text[3],
        &self->rect.left, &self->rect.top, &width, &height, &self->scale);
    self->rect.right = width + self->rect.left;
    self->rect.bottom = height + self->rect.top;
    for (i = 0; i < 4; i++) self->textColor[i] = text[i] * (1 / 255.0f);
    for (i = 0; i < 4; i++) self->boxColor[i] = box[i] * (1 / 255.0f);
}

static inline void UIBoxStyle_Construct(UIBoxStyle *self)
{
    int i;
    self->rect.left = self->rect.top = 0;
    self->rect.right = 640;
    self->rect.bottom = 480;
    for (i = 0; i < 4; i++) self->textColor[i] = 1;
    self->boxColor[0] = self->boxColor[1] = self->boxColor[2] = 0;
    self->scale = 1;
}

/* --- the edit box */

/* 0D0440: UIEditBox_Construct */
UIEditBox *UIEditBox_Construct(UIEditBox *self)
{
    UIBoxStyle_Construct(&self->style);
    self->style.boxColor[3] = 1;
    WString_Init(&self->text);
    WString_Init(&self->defaultText);
    self->untouched = TRUE;
    self->cursor = 0;
    self->blink = 0;
    return self;
}

static inline void UIEditBox_ClearDefault(UIEditBox *self)
{
    WString_Set(&self->text, u"");
    self->cursor = 0;
    self->untouched = FALSE;
}

/* 0D04A0: UIEditBox_InsertChar */
byte UIEditBox_InsertChar(UIEditBox *self, wchar16 character)
{
    wchar16 *place;
    if (self->untouched) UIEditBox_ClearDefault(self);
    if (self->text.size >= UIEDIT_LENGTH) return FALSE;
    WString_InsertAt(&self->text, &place, WString_Buffer(&self->text) + self->cursor, character);
    self->cursor++;
    self->blink = 0;
    return TRUE;
}

/* 0D0510: UIEditBox_Backspace */
byte UIEditBox_Backspace(UIEditBox *self)
{
    wchar16 *place;
    if (self->untouched) {
        UIEditBox_ClearDefault(self);
        self->blink = 0;
        return FALSE;
    }
    if (!self->cursor) return FALSE;
    WString_EraseAt(&self->text, &place, WString_Buffer(&self->text) + self->cursor - 1);
    self->cursor--;
    self->blink = 0;
    return TRUE;
}

/* 0D0580: UIDialog_AddEditBox */
void UIDialog_AddEditBox(UIDialog *self, const char *layout, const char *text)
{
    CString labelText;
    WString label;
    if (self->editBox) {
        UI_ParseError("Can't do two edit boxes at once!\n");
        return;
    }
    self->editBox = UIEditBox_Construct(malloc(sizeof(UIEditBox)));
    UIBoxStyle_Parse(&self->editBox->style, layout);
    CString_Init(&labelText);
    StdString_Assign(&labelText, text, strlen_(text));
    WString_Copy(&self->editBox->defaultText, UI_LocalizeString(&label, &labelText));
    WString_Free(&label);
    CString_Free(&labelText);
}

/* is it the name of a new player with a number of three digits */
static inline int UI_IsNewPlayerName(const wchar16 *name)
{
    unsigned length = g_UINewPlayerName.size;
    WString prefix;
    int same;
    if (name[length + 3]) return FALSE;
    WString_Init(&prefix);
    WString_ConstructRange(&prefix, name, name + length, 0);
    same = !WStr_Compare(&prefix, 0, prefix.size, WString_Text(&g_UINewPlayerName), g_UINewPlayerName.size);
    WString_Free(&prefix);
    return same;
}

/* 0D07E0: UIDialog_ResetEditBox (default text "*": the name of the profile; "#": the first free name NewPlayer000 .. 999) */
void UIDialog_ResetEditBox(UIDialog *dialog)
{
    UIEditBox *self = dialog->editBox;
    if (!self) return;
    if (!WStr_Compare(&self->defaultText, 0, self->defaultText.size, u"*", wcslen(u"*"))) {
        WString_Set(&self->text, g_wszProfileName);
    } else if (!WStr_Compare(&self->defaultText, 0, self->defaultText.size, u"#", wcslen(u"#"))) {
        wchar16 (*names)[16], text[16];
        unsigned count, i, number = 0;
        if (!(g_bUINewPlayerNameInit & 1)) {
            g_bUINewPlayerNameInit |= 1;
            WString_ConstructText(&g_UINewPlayerName, u"NewPlayer");
            atexit(UINewPlayerName_Destroy);
        }
        names = malloc(50 * sizeof(names[0]));
        count = Profile_ListNames(names, 50);
        for (i = 0; i < count; i++)                         /* one more than the highest */
            if (UI_IsNewPlayerName(names[i])) {
                unsigned used = _wtoi(names[i] + 9);        /* the length of "NewPlayer" */
                if (number <= used) number = used + 1;
            }
        number %= 1000;
        if (!number)                                        /* all used up: look for a gap */
            for (;;) {
                for (i = 0; i < count; i++)
                    if (UI_IsNewPlayerName(names[i]) && _wtoi(names[i] + g_UINewPlayerName.size) == (int)number) break;
                if (i >= count || !++number) break;
            }
        swprintf(text, u"%s%03u", WString_Text(&g_UINewPlayerName), number);
        WString_Set(&self->text, text);
        if (names) free(names);
    }
    self->cursor = self->text.size;
    self->untouched = TRUE;
}

/* 0D0C20: UIDialog_DrawEditBox */
void UIDialog_DrawEditBox(UIDialog *dialog)
{
    static const UIColor black = { 0, 0, 0, 1 };
    UIEditBox *self = dialog->editBox;
    UIRect *rect;
    WString text, beforeCursor;
    float scale, left, width, middle, textWidth, textHeight;
    if (!self) return;
    rect = &self->style.rect;
    WString_Init(&text);
    WString_Copy(&text, &self->text);
    WString_Substring(&self->text, &beforeCursor, 0, self->cursor);
    scale = g_flUITextScale * self->style.scale;
    if (self->untouched) {                                  /* marked */
        float color[4];
        textWidth = textHeight = 0;
        g_pUIFont->scaleX = scale;
        g_pUIFont->scaleY = scale;
        Font_GetTextExtent(g_pUIFont, WString_Text(&text), &textWidth, &textHeight, TRUE);
        g_pUIFont->scaleX = 1;
        g_pUIFont->scaleY = 1;
        if (textWidth > (xreal)rect->right - rect->left) textWidth = rect->right - rect->left;
        color[0] = self->style.boxColor[0];
        color[1] = self->style.boxColor[1];
        color[2] = self->style.boxColor[2];
        color[3] = 1;
        UI_DrawFrame(color, rect->left, rect->top, textWidth + rect->left, rect->bottom);
    }
    left = rect->left;
    width = rect->right - rect->left;
    middle = (rect->bottom - rect->top) * 0.5f + rect->top;
    UI_DrawText(&text, g_pUIFont, left + 2, middle + 2, black, scale, scale, UIFONT_CENTER_Y, width);
    UI_DrawText(&text, g_pUIFont, left, middle, *(UIColor *)self->style.textColor, scale, scale, UIFONT_CENTER_Y, width);
    if (!(self->blink & 0x10)) {
        xreal x;
        textWidth = textHeight = 0;
        g_pUIFont->scaleX = scale;
        g_pUIFont->scaleY = scale;
        Font_GetTextExtent(g_pUIFont, WString_Text(&beforeCursor), &textWidth, &textHeight, TRUE);
        g_pUIFont->scaleX = 1;
        g_pUIFont->scaleY = 1;
        x = (xreal)textWidth + rect->left;
        if (x < rect->right) UI_DrawFrame(self->style.textColor, x - 1, rect->top, x + 1, rect->bottom);
    }
    self->blink++;
    WString_Free(&beforeCursor);
    WString_Free(&text);
}

/* --- the keyboard */

/* 0D0F60: UIKeyboard_Construct */
UIKeyboard *UIKeyboard_Construct(UIKeyboard *self)
{
    UIBoxStyle_Construct(&self->style);
    self->style.boxColor[3] = 0;
    self->rowCount = 5;
    self->columnCount = UIKEYBOARD_COLUMNS;
    self->done = self->shift = self->capsLock = self->symbols = self->accents = self->backspace = self->space = self->left = self->right = NULL;
    self->selected = NULL;
    self->isCapsLock = self->isShift = self->showAccents = self->showSymbols = FALSE;
    self->column = self->row = self->keyColumn = self->keyRow = 0;
    self->repeatTime = 0;
    self->wasPressed = self->wasUp = self->wasRight = self->wasDown = self->wasLeft = TRUE;
    self->editBox = NULL;
    return self;
}

/* the key under the column where the stick is; keys are up to six columns wide */
static inline int UIKeyboard_SelectRow(UIKeyboard *self)
{
    const UIKey *row = self->keys[self->row];
    self->keyColumn = self->column;
    self->keyRow = self->row;
    while (!row[self->keyColumn].label && self->keyColumn) self->keyColumn--;
    if (!row[self->keyColumn].label || row[self->column].disabled || row[self->keyColumn].width + self->keyColumn <= (unsigned)self->column) return FALSE;
    self->selected = &self->keys[self->row][self->keyColumn];
    return TRUE;
}

static inline int UIKeyboard_SelectColumn(UIKeyboard *self)
{
    UIKey *key = &self->keys[self->row][self->column];
    if (!key->label || key->disabled) return FALSE;
    self->keyColumn = self->column;
    self->keyRow = self->row;
    self->selected = key;
    return TRUE;
}

/* 0D1040: UIKeyboard_MoveUp */
void UIKeyboard_MoveUp(UIKeyboard *self)
{
    int start = self->row;
    do {
        self->row = self->row ? self->row - 1 : self->rowCount - 1;
        if (UIKeyboard_SelectRow(self)) return;
    } while (self->row != start);
}

/* 0D1120: UIKeyboard_MoveDown */
void UIKeyboard_MoveDown(UIKeyboard *self)
{
    int start = self->row;
    do {
        if (++self->row == self->rowCount) self->row = 0;
        if (UIKeyboard_SelectRow(self)) return;
    } while (self->row != start);
}

/* 0D1200: UIKeyboard_MoveLeft */
void UIKeyboard_MoveLeft(UIKeyboard *self)
{
    do self->column = self->column ? self->column - 1 : self->columnCount - 1;
    while (!UIKeyboard_SelectColumn(self));
}

/* 0D1280: UIKeyboard_MoveRight */
void UIKeyboard_MoveRight(UIKeyboard *self)
{
    do if (++self->column == self->columnCount) self->column = 0;
    while (!UIKeyboard_SelectColumn(self));
}

/* 0D12F0: UIKeyboard_Press */
byte UIKeyboard_Press(UIKeyboard *self) { return self->selected->disabled ? FALSE : self->selected->action(self); }

byte UIKeyboard_TypeKey(UIKeyboard *self);
byte UIKeyboard_ShowLetters(UIKeyboard *self);
byte UIKeyboard_ShowSymbols(UIKeyboard *self);
byte UIKeyboard_ShowAccents(UIKeyboard *self);
#define KEY_ACTION(function) ((byte (THISCALL *)(UIKeyboard *))(function))

/* 36 keys: three rows of ten, the last row six */
static inline void UIKeyboard_SetKeys(UIKeyboard *self, const wchar16 (*labels)[2])
{
    int i;
    for (i = 0; i < 36; i++) {
        UIKey *key = &self->keys[i / 10][4 + i % 10];
        key->width = 1;
        key->offset = 0;
        key->label = labels[i];
        key->action = KEY_ACTION(UIKeyboard_TypeKey);
        key->disabled = FALSE;
        key->down = FALSE;
    }
}
#define DIGITS u"1", u"2", u"3", u"4", u"5", u"6", u"7", u"8", u"9", u"0"

/* 0D17A0: UIKeyboard_SetLowerCase */
void UIKeyboard_SetLowerCase(UIKeyboard *self)
{
    static const wchar16 labels[36][2] = { DIGITS, u"a", u"b", u"c", u"d", u"e", u"f", u"g", u"h", u"i", u"j",
        u"k", u"l", u"m", u"n", u"o", u"p", u"q", u"r", u"s", u"t", u"u", u"v", u"w", u"x", u"y", u"z" };
    UIKeyboard_SetKeys(self, labels);
}

/* 0D1D50: UIKeyboard_SetUpperCase */
void UIKeyboard_SetUpperCase(UIKeyboard *self)
{
    static const wchar16 labels[36][2] = { DIGITS, u"A", u"B", u"C", u"D", u"E", u"F", u"G", u"H", u"I", u"J",
        u"K", u"L", u"M", u"N", u"O", u"P", u"Q", u"R", u"S", u"T", u"U", u"V", u"W", u"X", u"Y", u"Z" };
    UIKeyboard_SetKeys(self, labels);
}

/* 0D2300: UIKeyboard_SetSymbols */
void UIKeyboard_SetSymbols(UIKeyboard *self)
{
    static const wchar16 labels[36][2] = { u"(", u")", u"&", u"_", u"^", u"|", u"\u00A6", u"\u00B1", u"@", u"#",
        u"[", u"]", u"$", u"\u00A3", u"\u00A5", u"\u00A2", u";", u":", u"'", u"\u00A7",
        u"<", u">", u"?", u"!", u"\u00BF", u"\u00A1", u"-", u"*", u"+", u"=", u"{", u"}", u"\u00AB", u"\u00BB", u",", u"." };
    UIKeyboard_SetKeys(self, labels);
}

/* 0D28B0: UIKeyboard_SetAccentsLowerCase */
void UIKeyboard_SetAccentsLowerCase(UIKeyboard *self)
{
    static const wchar16 labels[36][2] = { DIGITS,
        u"\u00E1", u"\u00E0", u"\u00E2", u"\u00E4", u"\u00F1", u"\u00E7", u"\u00E9", u"\u00E8", u"\u00EA", u"\u00EB",
        u"\u00ED", u"\u00EC", u"\u00EE", u"\u00EF", u"\u00DF", u"\u00F5", u"\u00F3", u"\u00F2", u"\u00F4", u"\u00F6",
        u"\u00FA", u"\u00F9", u"\u00FB", u"\u00FC", u"\u00FD", u"\u00E6" };
    UIKeyboard_SetKeys(self, labels);
}

/* 0D2E60: UIKeyboard_SetAccentsUpperCase */
void UIKeyboard_SetAccentsUpperCase(UIKeyboard *self)
{
    static const wchar16 labels[36][2] = { DIGITS,
        u"\u00C1", u"\u00C0", u"\u00C2", u"\u00C4", u"\u00D1", u"\u00C7", u"\u00C9", u"\u00C8", u"\u00CA", u"\u00CB",
        u"\u00CD", u"\u00CC", u"\u00CE", u"\u00CF", u"\u00DF", u"\u00D5", u"\u00D3", u"\u00D2", u"\u00D4", u"\u00D6",
        u"\u00DA", u"\u00D9", u"\u00DB", u"\u00DC", u"\u00DD", u"\u00C6" };
    UIKeyboard_SetKeys(self, labels);
}

/* 0D1310: UIKeyboard_UpdateKeys */
void UIKeyboard_UpdateKeys(UIKeyboard *self)
{
    if (self->showSymbols) {
        self->showAccents = FALSE;
        UIKeyboard_SetSymbols(self);
    } else if (self->showAccents) {
        if (self->isCapsLock != self->isShift) UIKeyboard_SetAccentsUpperCase(self);
        else UIKeyboard_SetAccentsLowerCase(self);
    } else {
        if (self->isCapsLock != self->isShift) UIKeyboard_SetUpperCase(self);
        else UIKeyboard_SetLowerCase(self);
    }
}

/* what the keys do */

/* 0D1370: UIKeyboard_Done */
byte UIKeyboard_Done(UIKeyboard *self)
{
    S_Play2D(g_pActiveScreen->selectSound, 0);
    if (g_pActiveScreen->commandSelect) ClientUI_Command(g_pActiveScreen->commandSelect);
    return TRUE;
}

/* 0D13A0: UIKeyboard_ToggleShift */
byte UIKeyboard_ToggleShift(UIKeyboard *self)
{
    self->isShift = !self->isShift;
    self->shift->down = self->isShift;
    UIKeyboard_UpdateKeys(self);
    return TRUE;
}

/* 0D13D0: UIKeyboard_ToggleCapsLock */
byte UIKeyboard_ToggleCapsLock(UIKeyboard *self)
{
    self->isCapsLock = !self->isCapsLock;
    self->capsLock->down = self->isCapsLock;
    UIKeyboard_UpdateKeys(self);
    return TRUE;
}

static inline const wchar16 *UI_LocalizeWideText(const wchar16 *text)
{
    WString copy;
    WString_Init(&copy);
    WString_Set(&copy, text);
    return UI_LocalizeWide(copy);
}

static inline byte UIKeyboard_ShowPage(UIKeyboard *self, byte symbols, byte accents)
{
    self->showSymbols = symbols;
    self->showAccents = accents;
    self->shift->disabled = symbols;
    self->capsLock->disabled = symbols;
    /* the key of the page that shows leads back to the letters */
    self->symbols->label = UI_LocalizeWideText(symbols ? u"Alphabet" : u"Symbols");
    self->symbols->action = symbols ? KEY_ACTION(UIKeyboard_ShowLetters) : KEY_ACTION(UIKeyboard_ShowSymbols);
    self->accents->label = UI_LocalizeWideText(accents ? u"Alphabet" : u"Accents");
    self->accents->action = accents ? KEY_ACTION(UIKeyboard_ShowLetters) : KEY_ACTION(UIKeyboard_ShowAccents);
    UIKeyboard_UpdateKeys(self);
    return TRUE;
}

/* 0D1400: UIKeyboard_ShowLetters */
byte UIKeyboard_ShowLetters(UIKeyboard *self) { return UIKeyboard_ShowPage(self, FALSE, FALSE); }

/* 0D14D0: UIKeyboard_ShowSymbols */
byte UIKeyboard_ShowSymbols(UIKeyboard *self) { return UIKeyboard_ShowPage(self, TRUE, FALSE); }

/* 0D15A0: UIKeyboard_ShowAccents */
byte UIKeyboard_ShowAccents(UIKeyboard *self) { return UIKeyboard_ShowPage(self, FALSE, TRUE); }

static inline byte UIKeyboard_Type(UIKeyboard *self, wchar16 character)
{
    byte typed = UIEditBox_InsertChar(self->editBox, character);
    if (self->shift->down) {                                /* for one letter */
        self->isShift = !self->isShift;
        self->shift->down = self->isShift;
        UIKeyboard_UpdateKeys(self);
    }
    return typed;
}

/* 0D1670: UIKeyboard_TypeSpace */
byte UIKeyboard_TypeSpace(UIKeyboard *self) { return self->editBox ? UIKeyboard_Type(self, ' ') : FALSE; }

/* 0D16C0: UIKeyboard_TypeKey */
byte UIKeyboard_TypeKey(UIKeyboard *self)
{
    if (!self->editBox || !self->selected->label[0]) return FALSE;
    return UIKeyboard_Type(self, self->selected->label[0]);
}

/* 0D1720: UIKeyboard_Backspace */
byte UIKeyboard_Backspace(UIKeyboard *self) { return self->editBox ? UIEditBox_Backspace(self->editBox) : FALSE; }

/* 0D1740: UIKeyboard_CursorLeft */
byte UIKeyboard_CursorLeft(UIKeyboard *self)
{
    UIEditBox *box = self->editBox;
    if (!box) return FALSE;
    box->untouched = FALSE;
    if (!box->cursor) return FALSE;
    box->cursor--;
    box->blink = 0;
    return TRUE;
}

/* 0D1770: UIKeyboard_CursorRight */
byte UIKeyboard_CursorRight(UIKeyboard *self)
{
    UIEditBox *box = self->editBox;
    if (!box) return FALSE;
    box->untouched = FALSE;
    if (box->cursor == (int)box->text.size) return FALSE;
    box->cursor++;
    box->blink = 0;
    return TRUE;
}

/* 0D3410: UIDialog_AddSelectBox (the image around the selected key, for keys of 0, 1, 2, 4 and 6 columns) */
void UIDialog_AddSelectBox(UIDialog *self, int index, const char *text)
{
    const char *margins = strchr(text, '|');
    UIRect *rect = &self->selectBoxRects[index];
    if (!margins) {
        UI_ParseError("SelectBox%d is missing the second half!\n", index);
        return;
    }
    do margins++;
    while (*margins == ' ' || *margins == '\t');
    if (self->selectBoxes[index]) {
        UI_ParseError("Can't do two SelectBox%d at once!\n", index);
        return;
    }
    self->selectBoxes[index] = UIImage_Construct(malloc(sizeof(UIImage)), text);
    sscanf(margins, "%f %f %f %f", &rect->left, &rect->top, &rect->right, &rect->bottom);
}

/* 0D3520: UIDialog_AddKeyboard */
void UIDialog_AddKeyboard(UIDialog *self, const char *text)
{
    if (self->keyboard) {
        UI_ParseError("Can't do two virtual keyboards at once!\n");
        return;
    }
    self->keyboard = UIKeyboard_Construct(malloc(sizeof(UIKeyboard)));
    UIBoxStyle_Parse(&self->keyboard->style, text);
}

static inline UIKey *UIKeyboard_SetWideKey(UIKeyboard *self, int row, int column, int width, float offset, const wchar16 *label, byte (THISCALL *action)(UIKeyboard *), byte disabled)
{
    UIKey *key = &self->keys[row][column];
    key->width = width;
    key->offset = offset;
    key->label = label;
    key->action = action;
    key->disabled = disabled || !label[0];
    key->down = FALSE;
    return key;
}

/* 0D36B0: UIDialog_ResetKeyboard */
void UIDialog_ResetKeyboard(UIDialog *dialog)
{
    UIKeyboard *self = dialog->keyboard;
    byte noLetters;
    if (!self) return;
    memset(self->keys, 0, sizeof(self->keys));
    self->isCapsLock = self->isShift = self->showAccents = self->showSymbols = FALSE;
    noLetters = GetLanguage_xb() == 7;                      /* no symbols and accents in Korean */
    self->done = UIKeyboard_SetWideKey(self, 0, 0, 4, 0.5f, UI_LocalizeWideText(u"Done"), KEY_ACTION(UIKeyboard_Done), FALSE);
    self->shift = UIKeyboard_SetWideKey(self, 1, 0, 4, 0.5f, UI_LocalizeWideText(u"Shift"), KEY_ACTION(UIKeyboard_ToggleShift), FALSE);
    self->capsLock = UIKeyboard_SetWideKey(self, 2, 0, 4, 0.5f, UI_LocalizeWideText(u"Caps Lock"), KEY_ACTION(UIKeyboard_ToggleCapsLock), FALSE);
    self->symbols = UIKeyboard_SetWideKey(self, 3, 0, 4, 0.5f, UI_LocalizeWideText(u"Symbols"), KEY_ACTION(UIKeyboard_ShowSymbols), noLetters);
    self->accents = UIKeyboard_SetWideKey(self, 4, 0, 4, 0.5f, UI_LocalizeWideText(u"Accents"), KEY_ACTION(UIKeyboard_ShowAccents), noLetters);
    self->backspace = UIKeyboard_SetWideKey(self, 3, 10, 4, 0, UI_LocalizeWideText(u"Backspace"), KEY_ACTION(UIKeyboard_Backspace), FALSE);
    self->space = UIKeyboard_SetWideKey(self, 4, 4, 6, 0, UI_LocalizeWideText(u"Space"), KEY_ACTION(UIKeyboard_TypeSpace), FALSE);
    self->left = UIKeyboard_SetWideKey(self, 4, 10, 2, 0, u"<-", KEY_ACTION(UIKeyboard_CursorLeft), FALSE);
    self->right = UIKeyboard_SetWideKey(self, 4, 12, 2, 0, u"->", KEY_ACTION(UIKeyboard_CursorRight), FALSE);
    UIKeyboard_UpdateKeys(self);
    self->column = self->row = self->keyColumn = self->keyRow = 0;
    self->selected = &self->keys[0][0];
    self->repeatTime = 0;
    self->wasPressed = self->wasUp = self->wasRight = self->wasDown = self->wasLeft = TRUE;
    self->editBox = dialog->editBox;
}

static inline UIColor UIKey_TextColor(const UIKey *key, const float *color)
{
    UIColor c = *(const UIColor *)color;
    if (key->disabled) {
        c.red *= 0.6f;
        c.green *= 0.6f;
        c.blue *= 0.6f;
    } else if (key->down) {
        c.red *= 0.8f;
        c.green *= 0.8f;
        c.blue *= 0.4f;
    }
    return c;
}

/* 0D3AC0: UIDialog_DrawKeyboard */
void UIDialog_DrawKeyboard(UIDialog *dialog)
{
    static const UIColor black = { 0, 0, 0, 1 };
    UIKeyboard *self = dialog->keyboard;
    float cellWidth, cellHeight, scale;
    unsigned row, column;
    if (!self) return;
    cellWidth = (self->style.rect.right - self->style.rect.left) / (xreal)(unsigned)self->columnCount;
    cellHeight = (self->style.rect.bottom - self->style.rect.top) / (xreal)(unsigned)self->rowCount;
    scale = g_flUITextScale * self->style.scale;
    for (row = 0; row < (unsigned)self->rowCount; row++)
        for (column = 0; column < (unsigned)self->columnCount; column++) {
            UIKey *key = &self->keys[row][column];
            int box, isSelected = column == (unsigned)self->keyColumn && row == (unsigned)self->keyRow;
            float x, y;
            if (!key->label) continue;
            x = column * (xreal)cellWidth + self->style.rect.left;
            y = row * (xreal)cellHeight + self->style.rect.top;
            box = !column ? 0 : key->width == 1 ? 1 : key->width == 2 ? 2 : key->width == 4 ? 3 : 4;
            if (dialog->selectBoxes[box]) {
                const UIRect *margin = &dialog->selectBoxRects[box];
                float topLeft[2], bottomRight[2];
                bottomRight[1] = (xreal)y + margin->bottom + cellHeight;
                bottomRight[0] = key->width * (xreal)cellWidth + margin->right + x;
                topLeft[1] = y - margin->top;
                topLeft[0] = x - margin->left;
                if (isSelected) UI_DrawImage(dialog->selectBoxes[box], s_white, topLeft, bottomRight);
                else if (key->down && !key->disabled) {
                    UIColor color = UIKey_TextColor(key, self->style.textColor);
                    UI_DrawImage(dialog->selectBoxes[box], &color.red, topLeft, bottomRight);
                }
            } else if (isSelected || (key->down && !key->disabled)) {
                float color[4];
                memcpy(color, isSelected ? s_white : self->style.boxColor, sizeof(color));
                color[3] = 1;
                UI_DrawFrame(color, x + 1, y + 1, key->width * (xreal)cellWidth + x - 1, (xreal)y + cellHeight - 1);
            }
            if (key->label[0]) {
                WString text;
                UIColor color;
                float textX, textY;
                WString_Init(&text);
                WString_Set(&text, key->label);
                color = UIKey_TextColor(key, self->style.textColor);
                textX = (key->width + (xreal)key->offset) * cellWidth * 0.5f + x;
                textY = (xreal)cellHeight * 0.5f + y;
                UI_DrawText(&text, g_pUIFont, textX + 2, textY + 2, black, scale, scale, UIFONT_CENTER_X | UIFONT_CENTER_Y, key->width * (xreal)cellWidth);
                UI_DrawText(&text, g_pUIFont, textX, textY, color, scale, scale, UIFONT_CENTER_X | UIFONT_CENTER_Y, key->width * (xreal)cellWidth);
                WString_Free(&text);
            }
        }
}

/* 0D40F0: UIDialog_KeyboardInput (once a frame) */
void UIDialog_KeyboardInput(UIDialog *dialog)
{
    UIKeyboard *self = dialog->keyboard;
    byte pressed, idle, up, right, down, left;
    float angle;
    xreal a;
    if (!self) return;
    self->editBox = dialog->editBox;
    self->repeatTime += g_bUITimeRuns ? g_iUIFrameTime : 0;
    pressed = g_iUIButtons & UIPAD_A;
    idle = !((xreal)g_UIStick.deadZone * g_UIStick.deadZone < (xreal)g_UIStick.length * g_UIStick.length);
    if (!pressed && idle) {
        self->wasPressed = self->wasUp = self->wasRight = self->wasDown = self->wasLeft = FALSE;
        self->repeatTime = 0;
        return;
    }
    angle = g_UIStick.angle;
    UI_NormalizeAngle(&angle);
    a = (xreal)g_flTwoPi * 0.125f + angle;                  /* quarters around the four directions */
    right = !idle && (a < (xreal)g_flTwoPi * 0.25f || !(a < g_flTwoPi));
    up = !idle && !(a < (xreal)g_flTwoPi * 0.25f) && a < (xreal)g_flTwoPi * 0.5f;
    left = !idle && !(a < (xreal)g_flTwoPi * 0.5f) && a < (xreal)g_flTwoPi * 0.75f;
    down = !idle && !(a < (xreal)g_flTwoPi * 0.75f) && a < g_flTwoPi;
    if (self->wasPressed != pressed) {
        if (pressed) S_Play2D(UIKeyboard_Press(self) ? dialog->highlightSound : dialog->errorSound, 0);
        self->wasPressed = pressed;
        self->repeatTime = 0;
    } else if (self->wasUp != up) {
        if (up) {
            UIKeyboard_MoveUp(self);
            S_Play2D(dialog->highlightSound, 0);
        }
        self->wasUp = up;
        self->repeatTime = 0;
    } else if (self->wasRight != right) {
        if (right) {
            UIKeyboard_MoveRight(self);
            S_Play2D(dialog->highlightSound, 0);
        }
        self->wasRight = right;
        self->repeatTime = 0;
    } else if (self->wasDown != down) {
        if (down) {
            UIKeyboard_MoveDown(self);
            S_Play2D(dialog->highlightSound, 0);
        }
        self->wasDown = down;
        self->repeatTime = 0;
    } else if (self->wasLeft != left) {
        if (left) {
            UIKeyboard_MoveLeft(self);
            S_Play2D(dialog->highlightSound, 0);
        }
        self->wasLeft = left;
        self->repeatTime = 0;
    } else if (self->repeatTime > UI_REPEAT_FIRST) {
        if (pressed) S_Play2D(UIKeyboard_Press(self) ? dialog->highlightSound : dialog->errorSound, 0);
        else if (up || right || down || left) {
            if (up) UIKeyboard_MoveUp(self);
            else if (right) UIKeyboard_MoveRight(self);
            else if (down) UIKeyboard_MoveDown(self);
            else UIKeyboard_MoveLeft(self);
            S_Play2D(dialog->highlightSound, 0);
        }
        self->repeatTime = UI_REPEAT_NEXT;
    }
}

/* --- the list of profiles and the pass code */

/* 0D02A0: UIDialog_ProfileListInput */
void UIDialog_ProfileListInput(UIDialog *dialog)
{
    UIProfileList *self = dialog->profileList;
    float angle;
    byte up, down;
    if (!self) return;
    self->repeatTime += g_bUITimeRuns ? g_iUIFrameTime : 0;
    if (!((xreal)g_UIStick.deadZone * g_UIStick.deadZone < (xreal)g_UIStick.length * g_UIStick.length)) {
        self->repeatTime = 0;
        self->wasUp = FALSE;
        self->wasDown = FALSE;
        return;
    }
    angle = g_UIStick.angle;
    UI_NormalizeAngle(&angle);
    up = angle < 2.3561945f && !(angle < 0.78539819f);
    down = !(angle < 3.926991f) && (xreal)g_flTwoPi - 0.78539819f > angle;
    if (self->wasUp != up) {
        if (up) {
            UIProfileList_MoveUp(self);
            S_Play2D(dialog->highlightSound, 0);
        }
        self->wasUp = up;
        self->repeatTime = 0;
    } else if (self->wasDown != down) {
        if (down) {
            UIProfileList_MoveDown(self);
            S_Play2D(dialog->highlightSound, 0);
        }
        self->wasDown = down;
        self->repeatTime = 0;
    } else if (self->repeatTime > UI_REPEAT_FIRST) {
        if (up) UIProfileList_MoveUp(self);
        else if (down) UIProfileList_MoveDown(self);
        self->repeatTime = UI_REPEAT_NEXT;
        S_Play2D(dialog->highlightSound, 0);
    }
}

/* 0D9560: UI_DrawPassCodeBox (the first cached image of the screen, 40 x 40) */
void UI_DrawPassCodeBox(byte isNext, byte isEntered, float left, float top)
{
    float color[4] = { 0, 0, 0, 1 }, topLeft[2], bottomRight[2];
    if (!g_pActiveScreen || g_pActiveScreen->cachedImageCount <= 0 || !g_pActiveScreen->cachedImages[0]) return;
    if (isNext) color[0] = color[1] = color[2] = 1;
    if (isEntered) color[0] = color[1] = color[2] = 0.5f;
    topLeft[0] = left;
    topLeft[1] = top;
    bottomRight[0] = left + 40;
    bottomRight[1] = top + 40;
    UI_DrawImage(g_pActiveScreen->cachedImages[0], color, topLeft, bottomRight);
}

/* 0D9650: UI_DrawPassCode (four digits of an Xbox Live pass code) */
void UI_DrawPassCode(void)
{
    float left = 300;
    int i;
    for (i = 1; i <= 4; i++, left += 50) UI_DrawPassCodeBox(g_iUIPassCodeLength == i, g_iUIPassCodeLength > i, left, 40);
}

/* 23FCF0: UINewPlayerName_Destroy (agent p4) - ~wstring() of g_UINewPlayerName, registered with atexit */
void UINewPlayerName_Destroy(void)
{
    if (g_UINewPlayerName.reserve >= 8 && g_UINewPlayerName.pointer) free(g_UINewPlayerName.pointer);
    g_UINewPlayerName.reserve = 7;
    g_UINewPlayerName.size = 0;
    g_UINewPlayerName.buffer[0] = 0;
}
