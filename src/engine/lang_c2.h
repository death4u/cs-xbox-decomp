/* lang_c2.h - the texts of the menus in the language of the console: std::map from the key to the text, read from two files that go
 * together line by line (startup_w13.c has Lang_Init and Lang_SetGame) */
#ifndef LANG_C2_H
#define LANG_C2_H
#include "startup_w13.h"
#include "stl_w12.h"
#undef Lang_Clear
#undef Lang_LoadFile
#ifndef NULL
#define NULL ((void *)0)
#endif
typedef mapsi_node LangNode;                 /* val: the text (wchar_t *), allocated */
typedef mapsi_map LangMap;
typedef mapsi_pair LangPair;
typedef struct { LangNode *node; byte inserted; } LangMapResult;
GLOBAL(LangMap, g_LangTexts);                /* 55385C */
#define LANG_TEXT(node) (*(unsigned short **)&(node)->val)
/* lang_map_c2.c */
LangNode *LangMap_LowerBound(const LangMap *self, const msvc_string *key);
LangNode **LangMap_Find(const LangMap *self, LangNode **result, const msvc_string *key);
unsigned short **LangMap_At(LangMap *self, const msvc_string *key);
LangMapResult *LangMap_Insert(LangMap *self, LangMapResult *result, const LangPair *value);
LangNode **LangMap_InsertHint(LangMap *self, LangNode **result, LangNode *hint, const LangPair *value);
LangNode **LangMap_EraseRange(LangMap *self, LangNode **result, LangNode *first, LangNode *last);
void LangMap_EraseSubtree(LangMap *self, LangNode *node);
void LangMap_Destruct(LangMap *self);
LangNode **AllocPlaces_InsertAt(LangMap *self, LangNode **result, int addLeft, LangNode *where, const LangPair *value);      /* 0C9540: the linker folded it with the one of alloc_places_c2.c */
LangNode **AllocPlaces_Erase(LangMap *self, LangNode **result, LangNode *node);                                              /* 0C9760, folded too */
void LanguageMap_Destruct(mapis_map *self);
mapis_node **LanguageMap_EraseRange(mapis_map *self, mapis_node **result, mapis_node *first, mapis_node *last);
mapis_node **LanguageMap_Erase(mapis_map *self, mapis_node **result, mapis_node *node);
void LanguageMap_EraseSubtree(mapis_map *self, mapis_node *node);
void LanguageMap_DestroyValue(mapis_node *node);
void MapIS_Lrotate(mapis_node *where, mapis_map *map);
mapis_node *LanguageMap_Min(mapis_node *node);
/* std::string and std::wstring */
unsigned MStr_Find(const msvc_string *self, const char *text, unsigned position, unsigned count);
unsigned WStr_Find(const msvc_wstring *self, const unsigned short *text, unsigned position, unsigned count);
unsigned short **WStr_EraseRange(msvc_wstring *self, unsigned short **result, unsigned short *first, unsigned short *last);
msvc_wstring *WString_Assign(msvc_wstring *self, const unsigned short *text, unsigned length);
msvc_wstring *WString_Substring(const msvc_wstring *self, msvc_wstring *result, unsigned position, unsigned count);
msvc_wstring *WString_AppendChars(msvc_wstring *self, unsigned count, int character);
void WString_Destroy(msvc_wstring *self);
static inline void MStr_Free(msvc_string *s) { if (s->res >= 16 && s->bx.ptr) free(s->bx.ptr); }
#endif
