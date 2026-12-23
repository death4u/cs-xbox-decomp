/* wstring_c2.c - std::wstring methods that only the menus use (Visual C++ 7.1 library code, decompiled from default.xbe); the others are
 * in src/xfile/stl_w12.c.  The out_of_range and length_error exceptions are left out. */
#include "xboxui_c2.h"
#include "ui_c2.h"
void WString_Reallocate(WString *self, unsigned size, unsigned oldLength);
byte WString_Grow(WString *self, unsigned size, byte trim);
WString *WString_AppendChars(WString *self, unsigned count, wchar16 character);
WString *WStr_Erase(WString *self, unsigned position, unsigned count);
WString *WString_InsertChars(WString *self, unsigned position, unsigned count, wchar16 character);
WString *WString_AppendSub(WString *self, const WString *from, unsigned position, unsigned count);
void WString_Free(WString *self);
static inline wchar16 *WString_Buffer(WString *s) { return s->reserve < 8 ? s->buffer : s->pointer; }
static inline void WString_SetSize(WString *s, unsigned size) { s->size = size; WString_Buffer(s)[size] = 0; }

/* make room for size characters; false if there is nothing to store */
static inline int WString_Reserve(WString *self, unsigned size)
{
    if (self->reserve < size) WString_Reallocate(self, size, self->size);
    else if (!size) WString_SetSize(self, 0);
    return size > 0;
}

/* 0D96A0: WString_AssignText */
WString *WString_AssignText(WString *self, const wchar16 *text) { return WString_Assign(self, text, wcslen(text)); }

/* the iterators are plain pointers; NULL stands for the beginning */
static inline unsigned WString_IndexOf(WString *self, const wchar16 *where) { return where ? where - WString_Buffer(self) : 0; }

/* 0D96C0: WString_InsertAt */
wchar16 **WString_InsertAt(WString *self, wchar16 **result, wchar16 *where, wchar16 character)
{
    unsigned index = WString_IndexOf(self, where);
    WString_InsertChars(self, index, 1, character);
    *result = WString_Buffer(self) + index;
    return result;
}

/* 0D9710: WString_EraseAt */
wchar16 **WString_EraseAt(WString *self, wchar16 **result, wchar16 *where)
{
    unsigned index = WString_IndexOf(self, where);
    WStr_Erase(self, index, 1);
    *result = WString_Buffer(self) + index;
    return result;
}

/* 0D97C0: WString_InsertChars */
WString *WString_InsertChars(WString *self, unsigned position, unsigned count, wchar16 character)
{
    unsigned size = self->size + count, i;
    if (count > 0 && WString_Reserve(self, size)) {
        wchar16 *text = WString_Buffer(self);
        memmove(text + position + count, text + position, (self->size - position) * sizeof(wchar16));
        for (i = 0; i < count; i++) text[position + i] = character;
        WString_SetSize(self, size);
    }
    return self;
}

/* 0D98D0: WString_AppendSub (a part of another string) */
WString *WString_AppendSub(WString *self, const WString *from, unsigned position, unsigned count)
{
    unsigned size;
    if (count > from->size - position) count = from->size - position;
    size = self->size + count;
    if (count > 0 && WString_Reserve(self, size)) {
        memcpy(WString_Buffer(self) + self->size, WString_Text(from) + position, count * sizeof(wchar16));
        WString_SetSize(self, size);
    }
    return self;
}

/* 0D9A30: WString_Concat (operator +) */
WString *WString_Concat(WString *result, const WString *first, const WString *second)
{
    WString text;
    WString_Init(&text);
    WString_Copy(&text, first);
    WString_AppendSub(&text, second, 0, ~0u);
    WString_Init(result);
    WString_Copy(result, &text);
    WString_Free(&text);
    return result;
}

/* 0D9AD0: WString_ConcatText (operator +) */
WString *WString_ConcatText(WString *result, const wchar16 *first, const WString *second)
{
    WString text;
    WString_Init(&text);
    WString_Set(&text, first);
    WString_AppendSub(&text, second, 0, ~0u);
    WString_Init(result);
    WString_Copy(result, &text);
    WString_Free(&text);
    return result;
}

/* 0DA040: WString_ConstructRange (from a pair of iterators) */
void WString_ConstructRange(WString *self, const wchar16 *first, const wchar16 *last, int unused)
{
    unsigned length = last - first, size = self->size;
    if (size <= length && self->reserve != length && WString_Grow(self, length, TRUE)) WString_SetSize(self, size);
    for (; first != last; first++) WString_AppendChars(self, 1, *first);
}
