/* vgui_textentry_c2.c - vgui::TextEntry, a field to type in (decompiled from default.xbe) */
#include "vgui_c2.h"
typedef struct { void **vtbl; TextEntry *_textEntry; } TextEntryFocusSignal;
GLOBAL(void *, TextEntry_vtbl[]);                /* 344F6C */
GLOBAL(void *, TextEntry_inputSignal_vtbl[]);    /* 344F3C */
GLOBAL(void *, TextEntryFocusSignal_vtbl[]);     /* 344F34 */
/* TextEntry is an InputSignal too: those methods get a pointer to that part of the object */
#define TEXTENTRY(signal) ((TextEntry *)((char *)(signal) - __builtin_offsetof(TextEntry, inputSignal_vtbl)))
static inline char lineChar(const TextEntry *self, int index) { return index < 0 || index >= self->_lineDar._count ? 0 : self->_lineDar._data[index]; }
static inline void setLineCount(TextEntry *self, int count) { if (count >= 0 && count <= self->_lineDar._capacity) self->_lineDar._count = count; }
static inline Font *TextEntry_font(TextEntry *self) { return self->_font ? self->_font : V_Scheme_getFont(V_App_getScheme(V_Panel_getApp(self)), sf_primary1); }

/* 10EA50: TextEntry_Construct */
TextEntry *TextEntry_Construct(TextEntry *self, const char *text, int x, int y, int wide, int tall)
{
    TextEntryFocusSignal *signal;
    Panel_Construct(self, x, y, wide, tall);
    self->vtbl = TextEntry_vtbl;
    self->inputSignal_vtbl = TextEntry_inputSignal_vtbl;
    self->_lineDar._count = 0;
    self->_lineDar._capacity = 0;
    self->_lineDar._data = NULL;
    DarChar_ensureCapacity(&self->_lineDar, 4);
    Dar_init(&self->_actionSignalDar);
    self->_font = NULL;
    self->_hideText = FALSE;
    self->_cursorPos = 0;
    self->_cursorBlinkRate = 400;
    self->_select[0] = -1;
    self->_select[1] = -1;
    self->_cursorBlink = FALSE;
    self->_cursorNextBlinkTime = V_App_getTimeMillis(V_Panel_getApp(self)) + self->_cursorBlinkRate;
    TextEntry_setText(self, text, strlen_(text));
    V_TextEntry_selectCheck(self);
    self->_cursorPos = self->_lineDar._count;
    V_TextEntry_resetCursorBlink(self);
    V_Panel_repaint(self);
    Panel_addInputSignal((Panel *)self, (InputSignal *)&self->inputSignal_vtbl);
    signal = malloc(sizeof(TextEntryFocusSignal));
    if (signal) {
        signal->vtbl = TextEntryFocusSignal_vtbl;
        signal->_textEntry = self;
    }
    Panel_addFocusChangeSignal((Panel *)self, (FocusChangeSignal *)signal);
    return self;
}

/* 10EA30: TextEntryFocusSignal_focusChanged */
void TextEntryFocusSignal_focusChanged(TextEntryFocusSignal *self, int lost, Panel *panel)
{
    V_TextEntry_resetCursorBlink(self->_textEntry);
    V_TextEntry_doSelectNone(self->_textEntry);
}

/* 10EB90: TextEntry_setText */
void TextEntry_setText(TextEntry *self, const char *text, int textLen)
{
    int i;
    self->_lineDar._count = 0;
    if (text) {
        DarChar_ensureCapacity(&self->_lineDar, textLen);
        for (i = 0; i < textLen; i++) {
            DarChar_ensureCapacity(&self->_lineDar, self->_lineDar._count + 1);
            self->_lineDar._data[self->_lineDar._count] = text[i];
            self->_lineDar._count++;
            V_TextEntry_setCharAt(self, (byte)text[i], i);
        }
    }
    V_TextEntry_doGotoEndOfLine(self);
}

/* 10EC10: TextEntry_setCharAt */
void TextEntry_setCharAt(TextEntry *self, int ch, int index)
{
    if (index < 0) return;
    DarChar_ensureCapacity(&self->_lineDar, index + 1);
    if (index < self->_lineDar._count) self->_lineDar._data[index] = ch;
}

/* 10F670: TextEntry_getText */
void TextEntry_getText(TextEntry *self, int offset, char *buf, int bufLen)
{
    int i;
    if (!buf) return;
    for (i = offset; i < bufLen - 1; i++) {
        buf[i - offset] = 0;
        if (i >= self->_lineDar._count) break;
        buf[i - offset] = lineChar(self, i);
    }
    buf[bufLen - 1] = 0;
}

/* 10EC40: TextEntry_resetCursorBlink */
void TextEntry_resetCursorBlink(TextEntry *self)
{
    self->_cursorBlink = FALSE;
    self->_cursorNextBlinkTime = V_App_getTimeMillis(V_Panel_getApp(self)) + self->_cursorBlinkRate;
}

/* 10EC70: TextEntry_setTextHidden */
void TextEntry_setTextHidden(TextEntry *self, int bHideText)
{
    self->_hideText = bHideText;
    V_Panel_repaint(self);
}

/* 10F760: TextEntry_setFont */
void TextEntry_setFont(TextEntry *self, Font *font) { self->_font = font; }

/* 10EC90: TextEntry_cursorToPixelSpace */
int TextEntry_cursorToPixelSpace(TextEntry *self, int cursorPos)
{
    Font *font = TextEntry_font(self);
    int i, x = 0;
    for (i = 0; i < self->_lineDar._count && i != cursorPos; i++) x += Font_getCharWide(font, self->_hideText ? '*' : lineChar(self, i));
    return x;
}

/* 10ED60: TextEntry_paintBackground */
void TextEntry_paintBackground(TextEntry *self)
{
    Font *font = TextEntry_font(self);
    int fontTall = V_Font_getTall(font), cx0, cx1, i;
    if (V_TextEntry_getSelectedPixelRange(self, &cx0, &cx1)) {
        V_Panel_drawSetColor_Scheme(self, sc_white);
        V_Panel_drawFilledRect(self, 0, 0, cx0, fontTall + 1);
        V_Panel_drawFilledRect(self, cx1, 0, self->_size[0], fontTall + 1);
        V_Panel_drawSetColor_RGBA(self, 0, 0, 200, 0);
        V_Panel_drawFilledRect(self, cx0, 0, cx1, fontTall + 1);
    } else {
        V_Panel_drawSetColor_Scheme(self, sc_white);
        V_Panel_drawFilledRect(self, 0, 0, self->_size[0], self->_size[1]);
    }
    V_Panel_drawSetTextFont_Font(self, font);
    V_Panel_drawSetTextColor_Scheme(self, sc_black);
    V_Panel_drawSetTextPos(self, 3, 0);
    for (i = 0; i < self->_lineDar._count; i++) V_Panel_drawPrintChar(self, self->_hideText ? '*' : lineChar(self, i));
    if (!V_Panel_hasFocus(self)) return;
    V_Panel_drawSetColor_Scheme(self, sc_black);
    V_Panel_drawFilledRect(self, 0, 0, self->_size[0], 1);
    V_Panel_drawFilledRect(self, 0, self->_size[1] - 1, self->_size[0], self->_size[1]);
    V_Panel_drawFilledRect(self, 0, 1, 1, self->_size[1] - 1);
    V_Panel_drawFilledRect(self, self->_size[0] - 1, 1, self->_size[0], self->_size[1] - 1);
    if (!self->_cursorBlink) {
        int x = V_TextEntry_cursorToPixelSpace(self, self->_cursorPos);
        V_Panel_drawSetColor_Scheme(self, sc_black);
        V_Panel_drawFilledRect(self, x + 3, 2, x + 4, fontTall - 1);
    }
}

/* 10EF70: TextEntry_mousePressed */
void TextEntry_mousePressed(void *signal, int code, Panel *panel)
{
    TextEntry *self = TEXTENTRY(signal);
    V_TextEntry_resetCursorBlink(self);
    V_Panel_requestFocus(self);
    V_Panel_repaint(self);
}

/* 10EFA0: TextEntry_keyTyped */
void TextEntry_keyTyped(void *signal, int code, Panel *panel)
{
    TextEntry *self = TEXTENTRY(signal);
    int shift = V_Panel_isKeyDown(self, KEY_LSHIFT) || V_Panel_isKeyDown(self, KEY_RSHIFT);
    if (V_Panel_isKeyDown(self, KEY_LCONTROL) || V_Panel_isKeyDown(self, KEY_RCONTROL)) {
        if (code == KEY_C) V_TextEntry_doCopySelected(self);
        else if (code == KEY_V) V_TextEntry_doPaste(self);
    } else {
        switch (code) {
        case KEY_ENTER: case KEY_TAB: case KEY_LSHIFT: case KEY_RSHIFT: break;
        case KEY_INSERT: if (shift) V_TextEntry_doPaste(self); break;
        case KEY_DELETE: if (shift) V_TextEntry_doDeleteSelected(self); else V_TextEntry_doDelete(self); break;
        case KEY_LEFT: V_TextEntry_doGotoLeft(self); break;
        case KEY_RIGHT: V_TextEntry_doGotoRight(self); break;
        case KEY_HOME: V_TextEntry_doGotoFirstOfLine(self); break;
        case KEY_END: V_TextEntry_doGotoEndOfLine(self); break;
        case KEY_BACKSPACE: V_TextEntry_doBackspace(self); break;
        default: {
            char ch;
            shift = V_Panel_isKeyDown(self, KEY_LSHIFT) || V_Panel_isKeyDown(self, KEY_RSHIFT);
            ch = V_App_getKeyCodeChar(V_Panel_getApp(self), code, shift);
            if (ch) V_TextEntry_doInsertChar(self, ch);
            break;
        }
        }
    }
    self->_select[1] = self->_cursorPos;
    if (code == KEY_ENTER) V_TextEntry_fireActionSignal(self);
}

/* 10F160: TextEntry_keyFocusTicked */
void TextEntry_keyFocusTicked(void *signal, Panel *panel)
{
    TextEntry *self = TEXTENTRY(signal);
    int time = V_App_getTimeMillis(V_Panel_getApp(self));
    if (time <= self->_cursorNextBlinkTime) return;
    self->_cursorBlink = !self->_cursorBlink;
    self->_cursorNextBlinkTime = time + self->_cursorBlinkRate;
    V_Panel_repaint(self);
}

/* 10F1B0: TextEntry_selectCheck - moving the cursor with the shift key selects */
void TextEntry_selectCheck(TextEntry *self)
{
    if (!V_Panel_isKeyDown(self, KEY_LSHIFT) && !V_Panel_isKeyDown(self, KEY_RSHIFT)) self->_select[0] = -1;
    else if (self->_select[0] == -1) self->_select[0] = self->_cursorPos;
}

static inline void TextEntry_cursorMovedTo(TextEntry *self)
{
    V_TextEntry_resetCursorBlink(self);
    V_Panel_repaint(self);
}

/* 10F1F0: TextEntry_doGotoLeft */
void TextEntry_doGotoLeft(TextEntry *self)
{
    V_TextEntry_selectCheck(self);
    if (--self->_cursorPos < 0) self->_cursorPos = 0;
    TextEntry_cursorMovedTo(self);
}

/* 10F220: TextEntry_doGotoRight */
void TextEntry_doGotoRight(TextEntry *self)
{
    V_TextEntry_selectCheck(self);
    if (++self->_cursorPos > self->_lineDar._count) self->_cursorPos = self->_lineDar._count;
    TextEntry_cursorMovedTo(self);
}

/* 10F260: TextEntry_doGotoFirstOfLine */
void TextEntry_doGotoFirstOfLine(TextEntry *self)
{
    V_TextEntry_selectCheck(self);
    self->_cursorPos = 0;
    TextEntry_cursorMovedTo(self);
}

/* 10F290: TextEntry_doGotoEndOfLine */
void TextEntry_doGotoEndOfLine(TextEntry *self)
{
    V_TextEntry_selectCheck(self);
    self->_cursorPos = self->_lineDar._count;
    TextEntry_cursorMovedTo(self);
}

/* 10F2C0: TextEntry_doInsertChar */
void TextEntry_doInsertChar(TextEntry *self, int ch)
{
    int i;
    setLineCount(self, self->_lineDar._count + 1);
    for (i = self->_lineDar._count - 1; i >= self->_cursorPos; i--) V_TextEntry_setCharAt(self, lineChar(self, i), i + 1);
    V_TextEntry_setCharAt(self, ch, self->_cursorPos);
    self->_cursorPos++;
    TextEntry_cursorMovedTo(self);
}

/* 10F370: TextEntry_doBackspace */
void TextEntry_doBackspace(TextEntry *self)
{
    int i;
    if (self->_cursorPos == 0 || self->_lineDar._count == 0) return;
    for (i = self->_cursorPos; i < self->_lineDar._count; i++) V_TextEntry_setCharAt(self, lineChar(self, i), i - 1);
    setLineCount(self, self->_lineDar._count - 1);
    self->_cursorPos--;
    TextEntry_cursorMovedTo(self);
}

/* 10F410: TextEntry_doDelete */
void TextEntry_doDelete(TextEntry *self)
{
    int i;
    if (self->_lineDar._count == 0 || self->_cursorPos == self->_lineDar._count) return;
    for (i = self->_cursorPos + 1; i < self->_lineDar._count; i++) V_TextEntry_setCharAt(self, lineChar(self, i), i - 1);
    setLineCount(self, self->_lineDar._count - 1);
    TextEntry_cursorMovedTo(self);
}

/* 10F4A0: TextEntry_doSelectNone */
void TextEntry_doSelectNone(TextEntry *self)
{
    self->_select[0] = -1;
    V_Panel_repaint(self);
}

/* 10F4B0: TextEntry_getSelectedRange */
byte TextEntry_getSelectedRange(TextEntry *self, int *cx0, int *cx1)
{
    if (self->_select[0] == -1) return FALSE;
    *cx0 = self->_select[0];
    *cx1 = self->_select[1];
    if (*cx1 < *cx0) {
        int temp = *cx0;
        *cx0 = *cx1;
        *cx1 = temp;
    }
    return TRUE;
}

/* 10F4F0: TextEntry_getSelectedPixelRange */
byte TextEntry_getSelectedPixelRange(TextEntry *self, int *cx0, int *cx1)
{
    if (!V_TextEntry_getSelectedRange(self, cx0, cx1)) return FALSE;
    *cx0 = V_TextEntry_cursorToPixelSpace(self, *cx0);
    *cx1 = V_TextEntry_cursorToPixelSpace(self, *cx1);
    return TRUE;
}

/* 10F540: TextEntry_doCopySelected */
void TextEntry_doCopySelected(TextEntry *self)
{
    char buf[256];
    int x0, x1, i, count = 0;
    if (!V_TextEntry_getSelectedRange(self, &x0, &x1)) return;
    for (i = x0; i < x1 && count < 199; i++) buf[count++] = lineChar(self, i);
    buf[count] = 0;
    V_App_setClipboardText(V_Panel_getApp(self), buf, count);
}

/* 10F5E0: TextEntry_doPaste */
void TextEntry_doPaste(TextEntry *self)
{
    char buf[256];
    int i, length = V_App_getClipboardText(V_Panel_getApp(self), 0, buf, sizeof(buf));
    for (i = 0; i < length - 1; i++) V_TextEntry_doInsertChar(self, (byte)buf[i]);
}

/* 10F650: TextEntry_doPasteSelected */
void TextEntry_doPasteSelected(TextEntry *self)
{
    V_TextEntry_doDeleteSelected(self);
    V_TextEntry_doPaste(self);
}

/* 10F6D0: TextEntry_addActionSignal */
void TextEntry_addActionSignal(TextEntry *self, ActionSignal *s) { Dar_putElement_(&self->_actionSignalDar, s); }

/* 10F720: TextEntry_fireActionSignal */
void TextEntry_fireActionSignal(TextEntry *self)
{
    int i;
    for (i = 0; i < self->_actionSignalDar._count; i++) V_ActionSignal_actionPerformed(Dar_get(&self->_actionSignalDar, i), self);
}
