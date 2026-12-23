/* wstring_base_c2.c - the basic methods of std::wstring, and searches in std::string and std::wstring (Visual C++ 7.1 library code,
 * decompiled from default.xbe; more in wstring_c2.c and src/xfile/stl_w12.c).  The out_of_range and length_error exceptions are left out. */
#include "xboxui_c2.h"
#include "ui_c2.h"
#define WSTRING_NPOS (~0u)
#define WSTRING_MAX 0x7FFFFFFE
void WString_Reallocate(WString *self, unsigned size, unsigned oldLength);
void WString_Tidy(WString *self, int built, unsigned newSize);
WString *WStr_Erase(WString *self, unsigned position, unsigned count);
void *memchr(const void *memory, int c, unsigned count);
static inline int SameText(const char *a, const char *b, unsigned count) { while (count > 0 && *a == *b) a++, b++, count--; return count == 0; }
typedef struct { int allocator; union { char buffer[16]; char *pointer; }; unsigned size, reserve; } AString;      /* std::string */
static inline wchar16 *WString_Buffer(WString *s) { return s->reserve < 8 ? s->buffer : s->pointer; }
static inline void WString_SetSize(WString *s, unsigned size) { s->size = size; WString_Buffer(s)[size] = 0; }
/* make room for size characters; false if there is nothing to store */
static inline int WString_Reserve(WString *self, unsigned size)
{
    if (self->reserve < size) WString_Reallocate(self, size, self->size);
    else if (!size) WString_SetSize(self, 0);
    return size > 0;
}
static inline void WString_InitEmpty(WString *self)
{
    self->reserve = 7;
    self->size = 0;
    self->buffer[0] = 0;
}

/* 0BBA30: WString_ConstructText */
WString *WString_ConstructText(WString *self, const wchar16 *text)
{
    WString_InitEmpty(self);
    WString_Assign(self, text, wcslen(text));
    return self;
}

/* 0BBA60: WString_Destroy */
void WString_Destroy(WString *self)
{
    if (self->reserve >= 8 && self->pointer) free(self->pointer);
    WString_InitEmpty(self);
}

/* 0BBA90: WString_Substring */
WString *WString_Substring(const WString *self, WString *result, unsigned position, unsigned count)
{
    WString_InitEmpty(result);
    WString_AssignSub(result, self, position, count);
    return result;
}

/* 0BBAC0: MStr_Find - std::string::find */
unsigned MStr_Find(const AString *self, const char *text, unsigned position, unsigned count)
{
    const char *begin = self->reserve < 16 ? self->buffer : self->pointer, *from, *found;
    unsigned rest;
    if (count == 0 && position <= self->size) return position;
    if (position >= self->size || count > self->size - position) return WSTRING_NPOS;
    rest = self->size - position + 1 - count;
    for (from = begin + position; (found = memchr(from, text[0], rest)); from = found + 1) {
        if (SameText(found, text, count)) return found - begin;
        rest -= found + 1 - from;
    }
    return WSTRING_NPOS;
}

/* 0BBDD0: WStr_EraseRange - erase(first, last); *result: where the next character is now */
wchar16 **WStr_EraseRange(WString *self, wchar16 **result, wchar16 *first, wchar16 *last)
{
    unsigned position = first ? first - WString_Buffer(self) : 0;
    WStr_Erase(self, position, last ? last - first : 0);
    *result = WString_Buffer(self) + position;
    return result;
}

/* 0BBE30: WStr_Find - std::wstring::find */
unsigned WStr_Find(const WString *self, const wchar16 *text, unsigned position, unsigned count)
{
    const wchar16 *begin = self->reserve < 8 ? self->buffer : self->pointer;
    if (count == 0 && position <= self->size) return position;
    if (position >= self->size || count > self->size - position) return WSTRING_NPOS;
    for (; position + count <= self->size; position++) {
        unsigned i;
        for (i = 0; i < count; i++)
            if (begin[position + i] != text[i]) break;
        if (i == count) return position;
    }
    return WSTRING_NPOS;
}

/* 0BBF10: WString_Tidy - back into the buffer of the object, with the first newSize characters */
void WString_Tidy(WString *self, int built, unsigned newSize)
{
    if ((byte)built && self->reserve >= 8) {
        wchar16 *old = self->pointer;
        if (newSize > 0) memcpy(self->buffer, old, newSize * sizeof(wchar16));
        if (old) free(old);
    }
    self->reserve = 7;
    self->size = newSize;
    self->buffer[newSize] = 0;
}

/* 0BC0C0: WString_AppendChars */
WString *WString_AppendChars(WString *self, unsigned count, wchar16 character)
{
    if (count > 0) {
        unsigned size = self->size + count;
        if (WString_Reserve(self, size)) {
            wchar16 *end = WString_Buffer(self) + self->size;
            for (unsigned i = 0; i < count; i++) end[i] = character;
            WString_SetSize(self, size);
        }
    }
    return self;
}

/* 0BC180: WString_AssignSub - a part of another string, or of the same */
WString *WString_AssignSub(WString *self, const WString *from, unsigned position, unsigned count)
{
    unsigned size = from->size - position;
    if (count < size) size = count;
    if (self == from) {
        WStr_Erase(self, position + size, WSTRING_NPOS);
        WStr_Erase(self, 0, position);
    } else if (WString_Reserve(self, size)) {
        memcpy(WString_Buffer(self), WString_Buffer((WString *)from) + position, size * sizeof(wchar16));
        WString_SetSize(self, size);
    }
    return self;
}

/* 0BC290: WString_Assign */
WString *WString_Assign(WString *self, const wchar16 *text, unsigned length)
{
    wchar16 *own = WString_Buffer(self);
    if (text >= own && text < own + self->size) return WString_AssignSub(self, self, text - own, length);
    if (WString_Reserve(self, length)) {
        memcpy(WString_Buffer(self), text, length * sizeof(wchar16));
        WString_SetSize(self, length);
    }
    return self;
}

/* 0BC6E0: WString_Grow - room for size characters; trim: give a big buffer back.  False if there is nothing to store */
byte WString_Grow(WString *self, unsigned size, byte trim)
{
    if (self->reserve < size) WString_Reallocate(self, size, self->size);
    else if (trim && size < 8) WString_Tidy(self, TRUE, size < self->size ? size : self->size);
    else if (size == 0) WString_SetSize(self, 0);
    return size > 0;
}

/* 0BC7C0: WString_Reallocate - a new buffer, at least half as big again; the first oldLength characters stay */
void WString_Reallocate(WString *self, unsigned size, unsigned oldLength)
{
    unsigned reserve = size | 7;
    wchar16 *text;
    if (reserve > WSTRING_MAX) reserve = size;
    else if (reserve / 3 < self->reserve / 2 && self->reserve <= WSTRING_MAX - self->reserve / 2) reserve = self->reserve / 2 + self->reserve;
    text = malloc((reserve + 1) * sizeof(wchar16));
    if (oldLength > 0) memcpy(text, WString_Buffer(self), oldLength * sizeof(wchar16));
    if (self->reserve >= 8 && self->pointer) free(self->pointer);
    self->buffer[0] = 0;
    self->pointer = text;
    self->reserve = reserve;
    WString_SetSize(self, oldLength);
}
