/* xboxui_stl_c2.c - the std::vector instances of the menu tables (Visual C++ 7.1 library code, decompiled from default.xbe):
 * labels (std::wstring), values (std::string), cells and rows */
#include "xboxui_parse_c2.h"
typedef struct { WString title; WStringVector lines; } WStringList;
WString *WString_FromText(WString *self, const WString *text);      /* through "%s" */
#include "ui_c2.h"

/* 0DA1F0: WString_Free */
void WString_Free(WString *self)
{
    if (self->reserve >= 8 && self->pointer) free(self->pointer);
    WString_Init(self);
}

static inline void WString_CopyConstruct(WString *self, const WString *from)
{
    WString_Init(self);
    WString_Copy(self, from);
}

/* --- labels */
/* 0D9B80: WStringVector_PushBack */
/* 0D9C90: WStringVector_Insert */
/* 0D9D00: WStringVector_InsertN */
/* 0DA100: WStringVector_DestroyRange */
/* 0DA1A0: WStringVector_Fill */
/* 0DA1C0: WStringVector_CopyBackward */
/* 0DA220: WStringVector_UninitializedFillN */
/* 0DA2C0: WStringVector_UninitializedCopy */
/* 0DCEB0: WStringVector_CopyConstruct */
/* 0DE120: WStringVector_Assign */
/* 0DE460: WStringVector_Destroy */
/* 0DE710: WStringVector_Copy */
/* 0DE770: WStringVector_UninitializedCopyConst */
#define T WString
#define VECTOR WStringVector
#define FN(name) WStringVector_##name
#define CONSTRUCT(dest, from) WString_CopyConstruct(dest, from)
#define ASSIGN(dest, from) WString_Copy(dest, from)
#define DESTROY(p) WString_Free(p)
#include "stl_objvector_c2.inc"

/* 0DA180: WStringVector_CopyInto (vector::_Ucopy) */
WString *WStringVector_CopyInto(const WString *first, const WString *last, WString *dest) { return WStringVector_UninitializedCopy(first, last, dest); }

/* --- values; the rest of this vector is in mstring_w12.c */
unsigned VecStr_Size(const CStringVector *self);
void VecStr_InsertN(CStringVector *self, CString *pos, unsigned count, const CString *value);
void VecStr_Ufill(CString *dest, unsigned count, const CString *value);
CString *VecStr_Ucopy(const CString *first, const CString *last, CString *dest);
CString *MStr_CopyRange(const CString *first, const CString *last, CString *dest);
void MStr_DestroyRange(CString *first, CString *last);
byte VecStr_Buy(CStringVector *self, unsigned count);

/* 0DDFA0: CStringVector_CopyInto (vector::_Ucopy) */
CString *CStringVector_CopyInto(const CString *first, const CString *last, CString *dest) { return VecStr_Ucopy(first, last, dest); }

/* 0DE4A0: CStringVector_Destroy */
void CStringVector_Destroy(CStringVector *self)
{
    if (self->begin) {
        MStr_DestroyRange(self->begin, self->end);
        if (self->begin) free(self->begin);
    }
    self->begin = self->end = self->capacity = NULL;
}

/* 0DD350: CStringVector_Insert */
CString **CStringVector_Insert(CStringVector *self, CString **result, CString *pos, const CString *value)
{
    unsigned index = VecStr_Size(self) ? pos - self->begin : 0;
    VecStr_InsertN(self, pos, 1, value);
    *result = self->begin + index;
    return result;
}

/* 0DD030: CStringVector_PushBack */
void CStringVector_PushBack(CStringVector *self, const CString *value)
{
    if (self->begin && VecStr_Size(self) < (unsigned)(self->capacity - self->begin)) {
        VecStr_Ufill(self->end, 1, value);
        self->end++;
    } else {
        CString *place;
        CStringVector_Insert(self, &place, self->end, value);
    }
}

/* 0DE2C0: CStringVector_Assign */
CStringVector *CStringVector_Assign(CStringVector *self, const CStringVector *from)
{
    unsigned size;
    if (self == from) return self;
    size = VecStr_Size(from);
    if (!size) CStringVector_Destroy(self);
    else if (size <= VecStr_Size(self)) {
        MStr_DestroyRange(MStr_CopyRange(from->begin, from->end, self->begin), self->end);
        self->end = self->begin + size;
    } else if (self->begin && size <= (unsigned)(self->capacity - self->begin)) {
        const CString *middle = from->begin + VecStr_Size(self);
        MStr_CopyRange(from->begin, middle, self->begin);
        self->end = VecStr_Ucopy(middle, from->end, self->end);
    } else {
        if (self->begin) {
            MStr_DestroyRange(self->begin, self->end);
            if (self->begin) free(self->begin);
        }
        if (VecStr_Buy(self, size)) self->end = CStringVector_CopyInto(from->begin, from->end, self->begin);
    }
    return self;
}

/* --- cells */
UICell *UICell_Assign(UICell *self, const UICell *from);
/* 0D9790: UICellVector_Size */
/* 0DD0C0: UICellVector_Assign */
/* 0DD250: UICellVector_PushBack */
/* 0DD400: UICellVector_Insert */
/* 0DD4B0: UICellVector_DestroyRange */
/* 0DD4D0: UICellVector_Destroy */
/* 0DD8B0: UICellVector_InsertN */
/* 0DDEB0: UICellVector_CopyConstruct */
/* 0DDF70: UICellVector_Copy */
/* 0DE010: UICellVector_Fill */
/* 0DE030: UICellVector_CopyBackward */
/* 0DE580: UICellVector_UninitializedFillN */
/* 0DE8B0: UICellVector_UninitializedCopy */
/* 0DEA90: UICellVector_UninitializedCopyConst */
#define T UICell
#define VECTOR UICellVector
#define FN(name) UICellVector_##name
#define CONSTRUCT(dest, from) UICell_CopyConstruct(dest, from)
#define ASSIGN(dest, from) UICell_Assign(dest, from)
#define DESTROY(p) UICell_Destroy(p)
#include "stl_objvector_c2.inc"

/* 0DE0A0: UICell_Assign */
UICell *UICell_Assign(UICell *self, const UICell *from)
{
    self->choice = from->choice;
    self->defaultChoice = from->defaultChoice;
    WStringVector_Assign(&self->labels, &from->labels);
    CStringVector_Assign(&self->values, &from->values);
    self->glow = from->glow;
    memcpy(self->enabled, from->enabled, sizeof(self->enabled));
    memcpy(self->foreground, from->foreground, sizeof(self->foreground));
    memcpy(self->background, from->background, sizeof(self->background));
    self->column = from->column;
    return self;
}

CStringVector *VecStr_CopyConstruct(CStringVector *self, const CStringVector *from);

/* 0DC380: UICell_CopyConstruct */
UICell *UICell_CopyConstruct(UICell *self, const UICell *from)
{
    self->choice = from->choice;
    self->defaultChoice = from->defaultChoice;
    WStringVector_CopyConstruct(&self->labels, &from->labels);
    VecStr_CopyConstruct(&self->values, &from->values);
    self->glow = from->glow;
    memcpy(self->enabled, from->enabled, sizeof(self->enabled));
    memcpy(self->foreground, from->foreground, sizeof(self->foreground));
    memcpy(self->background, from->background, sizeof(self->background));
    self->column = from->column;
    return self;
}

/* 0D5550: UICell_Destroy */
void UICell_Destroy(UICell *self)
{
    CStringVector_Destroy(&self->values);
    WStringVector_Destroy(&self->labels);
}

/* --- rows */
static inline void UIRow_CopyConstruct(UIRow *self, const UIRow *from)
{
    self->command = from->command;
    self->flags = from->flags;
    UICellVector_CopyConstruct(&self->cells, &from->cells);
    self->table = from->table;
    self->highlightImage = from->highlightImage;
}

static inline void UIRow_Assign(UIRow *self, const UIRow *from)
{
    self->command = from->command;
    self->flags = from->flags;
    UICellVector_Assign(&self->cells, &from->cells);
    self->table = from->table;
    self->highlightImage = from->highlightImage;
}

/* 0DC2D0: UIRow_Destroy */
void UIRow_Destroy(UIRow *self) { UICellVector_Destroy(&self->cells); }

/* 0DD2F0: UIRowVector_PushBack */
/* 0DD520: UIRowVector_Destroy */
/* 0DDBF0: UIRowVector_DestroyRange */
/* 0DDC10: UIRowVector_InsertN */
/* 0DE060: UIRowVector_Fill */
/* 0DE610: UIRowVector_UninitializedFillN */
/* 0DE6C0: UIRowVector_CopyBackward */
/* 0DE9E0: UIRowVector_UninitializedCopy */
#define T UIRow
#define VECTOR UIRowVector
#define FN(name) UIRowVector_##name
#define CONSTRUCT(dest, from) UIRow_CopyConstruct(dest, from)
#define ASSIGN(dest, from) UIRow_Assign(dest, from)
#define DESTROY(p) UIRow_Destroy(p)
#include "stl_objvector_c2.inc"

/* 0D99C0: WStringList_Append (a line for the statistics; returns the list, so that calls can be chained) */
WStringList *WStringList_Append(WStringList *self, const WString *text)
{
    WString copy;
    WStringVector_PushBack(&self->lines, WString_FromText(&copy, text));
    WString_Free(&copy);
    return self;
}
